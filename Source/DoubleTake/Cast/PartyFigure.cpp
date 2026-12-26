#include "Cast/PartyFigure.h"
#include "Cast/PartyRig.h"
#include "DoubleTakeCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace DoubleTakeCast
{
    static FVector ToVector(V Value)
    {
        return FVector(Value.x, Value.y, Value.z);
    }

    static V LocalVector(const FVector& Value)
    {
        return V(float(Value.X), float(Value.Y), float(Value.Z));
    }

    static FTransform ToTransform(const Frame& Value)
    {
        return FTransform(FRotationMatrix::MakeFromXY(ToVector(Value.x), ToVector(Value.y)).ToQuat(),
                          ToVector(Value.p));
    }

    static UProceduralMeshComponent* Part(ACharacter* Owner, UPrimitiveComponent* Parent,
                                           UMaterialInterface* Material, const Geometry& Shape,
                                           const Rig* Body, bool bMirrorOnly)
    {
        UProceduralMeshComponent* PartMesh = NewObject<UProceduralMeshComponent>(Owner, NAME_None, RF_Transient);
        PartMesh->SetupAttachment(Parent);
        PartMesh->SetCanEverAffectNavigation(false);
        PartMesh->SetGenerateOverlapEvents(false);
        PartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PartMesh->SetCastShadow(true);
        PartMesh->SetVisibleInSceneCaptureOnly(bMirrorOnly);
        PartMesh->SetCastHiddenShadow(bMirrorOnly);
        PartMesh->SetMaterial(0, Material);

        FProcMeshSection Section;
        Section.ProcVertexBuffer.Reserve(static_cast<int32>(Shape.vertices.size()));
        Section.ProcIndexBuffer.Reserve(static_cast<int32>(Shape.triangles.size()));
        for (Index I : Shape.triangles) Section.ProcIndexBuffer.Add(I);
        for (const Vertex& Source : Shape.vertices)
        {
            V P = Source.p, N = Source.n;
            if (Body) Body->skin(Source, P, N);
            FProcMeshVertex& Dest = Section.ProcVertexBuffer.AddDefaulted_GetRef();
            Dest.Position = ToVector(P);
            Dest.Normal = ToVector(N);
            Dest.Tangent = FProcMeshTangent(ToVector((std::abs(N.z) < .99f ? Up : Right).cross(N).unit()),false);
            const FColor Raw(uint8(Source.color >> 16), uint8(Source.color >> 8), uint8(Source.color), 255);
            Dest.Color = FLinearColor::FromSRGBColor(Raw).ToFColor(false);
            Section.SectionLocalBox += Dest.Position;
        }
        PartMesh->SetProcMeshSection(0, Section);
        PartMesh->RegisterComponent();
        return PartMesh;
    }
}

struct FPartyFigureState
{
    TWeakObjectPtr<ACharacter> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> Face;
    DoubleTakeCast::Rig Model;
    TArray<FVector> Positions;
    TArray<FVector> Normals;
    TArray<FVector> Expression;
    float Blink = 0;
    float Speech = 0;
    FTransform Socket = FTransform::Identity;
    float Pending = 0;
    EDTGesture LastGesture = EDTGesture::Idle;
    EDTItem LastItem = EDTItem::None;
    bool bFresh = true;
    bool bLastFocus = false;
    bool bLastCrouch = false;

    explicit FPartyFigureState(const DoubleTakeCast::Profile& Style) : Model(Style) {}

    // Lazily allocate a single position stream for close conversation. At long
    // range the head stays rigid and neither vertices nor normals are streamed.
    void AnimateFace(UProceduralMeshComponent* Component, bool bClose)
    {
        using namespace DoubleTakeCast;
        const float NewBlink = bClose && !Model.style.shades ? Model.blink : 0.f;
        const float NewSpeech = bClose ? Model.speech : 0.f;
        if (FMath::Abs(NewBlink-Blink) < .021f && FMath::Abs(NewSpeech-Speech) < .04f &&
            (NewBlink != 0 || Blink == 0) && (NewSpeech != 0 || Speech == 0))
        {
            return;
        }
        if (Expression.IsEmpty())
        {
            const FProcMeshSection* Section = Component->GetProcMeshSection(0);
            if (!Section) return;
            Expression.Reserve(Section->ProcVertexBuffer.Num());
            for (const FProcMeshVertex& Vtx : Section->ProcVertexBuffer) Expression.Add(Vtx.Position);
        }
        for (const auto& Point : Model.eyelids) Expression[Point.index] = ToVector(Point.sample(NewBlink));
        for (const auto& Point : Model.lips) Expression[Point.index] = ToVector(Point.sample(NewSpeech));
        Component->UpdateMeshSection(0,Expression,{}, {}, {}, {});
        Blink = NewBlink;
        Speech = NewSpeech;
    }
};

void FPartyFigure::Build(ACharacter* Owner, int32 Look, EDTOutfit Outfit, bool bFirstPerson)
{
    using namespace DoubleTakeCast;
    Clear();
    if (!IsValid(Owner) || !Owner->GetCapsuleComponent()) return;
    auto* Material = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nadine/M_Vertex.M_Vertex"));
    if (!Material)
    {
        UE_LOG(LogTemp, Error, TEXT("Missing party character material /Game/Nadine/M_Vertex"));
        return;
    }
    State = MakeShared<FPartyFigureState>(Profile(Look,Outfit,bFirstPerson));
    State->Owner = Owner;
    Rig& Model = State->Model;
    Model.advance(Input{});
    Model.initialized = false;

    // The head never enters the local lens, but remains visible in a mirror.
    State->Body = Part(Owner, Owner->GetCapsuleComponent(), Material, Model.body, &Model, false);
    State->Face = Part(Owner, State->Body.Get(), Material, Model.head, nullptr, bFirstPerson);
    Model.head = Geometry{}; // The initial geometry now lives on the render component.
    State->Positions.SetNumUninitialized(static_cast<int32>(Model.body.vertices.size()));
    State->Normals.SetNumUninitialized(State->Positions.Num());
    State->Body->SetRelativeLocation(FVector(0,0,-Owner->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    State->Face->SetRelativeTransform(ToTransform(Model.headPose));
    State->Socket = ToTransform(Model.grip) * State->Body->GetComponentTransform();
}

void FPartyFigure::Update(float DeltaTime, const FTransform& Camera, EDTGesture Gesture,
                          EDTItem Item, bool bFocus, float MotionScale)
{
    using namespace DoubleTakeCast;
    if (!State) return;
    auto& S = *State;
    ACharacter* Owner = S.Owner.Get();
    auto* Body = S.Body.Get();
    auto* Face = S.Face.Get();
    if (!Owner || !Body || !Face) return;

    const bool bSelf = S.Model.style.firstPerson;
    FVector Origin(0,0,-Owner->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - 1.85);
    FQuat Smoothed = FQuat::Identity;
    if (bSelf)
    {
        // A hard turn can move the view faster than character movement turns
        // the capsule. Let the visible shoulders trail the gaze by at most 9°.
        const float Difference = FMath::UnwindDegrees(float(Camera.Rotator().Yaw-Owner->GetActorRotation().Yaw));
        Smoothed = FRotator(0,Difference-FMath::Clamp(Difference,-9.f,9.f),0).Quaternion();
    }
    if (!bSelf && Owner->GetMesh() && Owner->GetLocalRole() == ROLE_SimulatedProxy)
    {
        // Follow the same network interpolation as the default character mesh.
        const auto* Carrier = Owner->GetMesh();
        Origin += Carrier->GetRelativeLocation() - Owner->GetBaseTranslationOffset();
        Smoothed = Carrier->GetRelativeRotation().Quaternion() * Owner->GetBaseRotationOffset().Inverse();
    }
    Body->SetRelativeTransform(FTransform(Smoothed,Origin,FVector(S.Model.style.size)));
    const FTransform ModelWorld = Body->GetComponentTransform();

    // The render component tracks the owner's position every frame. Re-skin
    // more sparsely for distant people, and immediately on a public state edge.
    S.Pending += DeltaTime;
    const float RangeSquared = float(FVector::DistSquared(Camera.GetLocation(),Owner->GetActorLocation()));
    const bool bChange = S.bFresh || Gesture != S.LastGesture || Item != S.LastItem ||
                         bFocus != S.bLastFocus || Owner->bIsCrouched != S.bLastCrouch;
    float Period = 0;
    if (!bSelf)
    {
        if (!Body->WasRecentlyRendered(.28f)) Period = .25f;
        else if (RangeSquared > 1750.f*1750.f) Period = .147f;
        else if (RangeSquared > 880.f*880.f) Period = .088f;
        else if (RangeSquared > 405.f*405.f) Period = .052f;
        else Period = .024f;
    }
    if (bChange || S.Pending >= Period)
    {
        Input In;
        In.dt = S.Pending;
        In.motion = FMath::Clamp(MotionScale,0.f,1.5f);
        In.velocity = LocalVector(ModelWorld.InverseTransformVectorNoScale(Owner->GetVelocity()));
        if (bSelf)
        {
            const FTransform Local = Camera.GetRelativeTransform(ModelWorld);
            In.eye = {LocalVector(Local.GetLocation()), LocalVector(Local.GetUnitAxis(EAxis::X)),
                      LocalVector(Local.GetUnitAxis(EAxis::Y)), LocalVector(Local.GetUnitAxis(EAxis::Z))};
        }
        if (const auto* Attendee = Cast<ADoubleTakeCharacter>(Owner))
        {
            In.lean = Attendee->CanMove() ? float(Attendee->Lean) : 0.f;
        }
        In.gesture = Gesture;
        In.held = Item;
        In.focus = bFocus;
        In.crouching = Owner->bIsCrouched;
        In.airborne = Owner->GetCharacterMovement() && Owner->GetCharacterMovement()->IsFalling();
        S.Model.advance(In);
        Face->SetRelativeTransform(ToTransform(S.Model.headPose));
        S.AnimateFace(Face, !bSelf && RangeSquared < 530.f*530.f && Face->WasRecentlyRendered(.24f));
        for (int32 I=0; I<S.Positions.Num(); ++I)
        {
            V P, N;
            S.Model.skin(S.Model.body.vertices[I],P,N);
            S.Positions[I] = ToVector(P);
            S.Normals[I] = ToVector(N);
        }
        Body->UpdateMeshSection(0,S.Positions,S.Normals,{}, {}, {});
        S.LastGesture = Gesture;
        S.LastItem = Item;
        S.bLastCrouch = Owner->bIsCrouched;
        S.bLastFocus = bFocus;
        S.bFresh = false;
        S.Pending = 0;
    }
    S.Socket = ToTransform(S.Model.grip) * ModelWorld;
    S.Socket.SetScale3D(FVector::OneVector);
}

FTransform FPartyFigure::Grip() const
{
    return State ? State->Socket : FTransform::Identity;
}

void FPartyFigure::Clear()
{
    if (!State) return;
    if (auto* Face = State->Face.Get()) Face->DestroyComponent();
    if (auto* Body = State->Body.Get()) Body->DestroyComponent();
    State.Reset();
}

FString FPartyFigure::Description(int32 Look, EDTOutfit Outfit)
{
    const DoubleTakeCast::Profile S(Look,Outfit,false);
    return FString::Printf(TEXT("%s %s, %s"), ANSI_TO_TCHAR(S.colour),
                           ANSI_TO_TCHAR(S.garment), ANSI_TO_TCHAR(S.accessory));
}
