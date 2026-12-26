#include "DoubleTakeCharacter.h"
#include "DoubleTakePlayerController.h"
#include "Cast/PartyFigure.h"
#include "Props/DTProps.h"
#include "Audio/DTAudio.h"
#include "Network/DTGameInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"

ADoubleTakeCharacter::ADoubleTakeCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    bReplicates = true;
    bAlwaysRelevant = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(22.f);
    SetMinNetUpdateFrequency(8.f);
    bUseControllerRotationYaw = false;
    bUseControllerRotationPitch = false;
    GetCapsuleComponent()->InitCapsuleSize(30,92);
    // Guests can squeeze past each other on the two narrow promenades.
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    GetCapsuleComponent()->SetGenerateOverlapEvents(false);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetComponentTickEnabled(false);
    GetMesh()->SetHiddenInGame(true);
    BaseEyeHeight = 74.f;
    CrouchedEyeHeight = 52.f;
    auto* Move = GetCharacterMovement();
    Move->GetNavAgentPropertiesRef().bCanCrouch = true;
    Move->SetCrouchedHalfHeight(60);
    Move->MaxWalkSpeed = 235;
    Move->MaxWalkSpeedCrouched = 115;
    Move->JumpZVelocity = 320;
    Move->MaxAcceleration = 1310;
    Move->BrakingDecelerationWalking = 1460;
    Move->GroundFriction = 5.8f;
    Move->AirControl = .24f;
    Move->MaxStepHeight = 31.f;
    Move->SetWalkableFloorAngle(42);
    Move->bUseControllerDesiredRotation = true;
    Move->RotationRate = FRotator(0,440,0);
    Move->bEnablePhysicsInteraction = false;
    Move->bCanWalkOffLedgesWhenCrouching = true;
    Move->NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
}

void ADoubleTakeCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADoubleTakeCharacter, PartyId);
    DOREPLIFETIME(ADoubleTakeCharacter, Look);
    DOREPLIFETIME(ADoubleTakeCharacter, Outfit);
    DOREPLIFETIME(ADoubleTakeCharacter, Gesture);
    DOREPLIFETIME(ADoubleTakeCharacter, Carry);
    DOREPLIFETIME(ADoubleTakeCharacter, bRestrained);
    DOREPLIFETIME(ADoubleTakeCharacter, bGroundedSeat);
    DOREPLIFETIME(ADoubleTakeCharacter, bCanWalk);
    DOREPLIFETIME_CONDITION(ADoubleTakeCharacter, Lean, COND_SkipOwner);
    DOREPLIFETIME_CONDITION(ADoubleTakeCharacter, bExamining, COND_SkipOwner);
    DOREPLIFETIME_CONDITION(ADoubleTakeCharacter, Pace, COND_SkipOwner);
}

FVector ADoubleTakeCharacter::Feet() const
{
    return GetActorLocation() - FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

FVector ADoubleTakeCharacter::GetPawnViewLocation() const
{
    const float H = bGroundedSeat ? 119.f : bIsCrouched ? 112.f : 166.f;
    const FRotator Yaw(0, GetControlRotation().Yaw, 0);
    return Feet() + FVector(0,0,H) + Yaw.Vector() * 10;
}

void ADoubleTakeCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& Out)
{
    Out.Location = GetPawnViewLocation();
    Out.Rotation = GetControlRotation();
    Out.FOV = 93;
}

void ADoubleTakeCharacter::Landed(const FHitResult& Hit)
{
    Landing = FMath::Clamp(-GetVelocity().Z / 700.f, 0.f, 1.f);
    Super::Landed(Hit);
    if (GetNetMode() != NM_DedicatedServer && IsLocallyControlled())
        DT::PlaySoundAt(GetWorld(), EDTNoise::Step, Feet(), .3f + .45f*Landing);
}

void ADoubleTakeCharacter::SetPace(uint8 InPace)
{
    Pace = FMath::Min<uint8>(InPace, 2);
    LastPace = Pace;
    GetCharacterMovement()->MaxWalkSpeed = Pace == 2 ? 465.f : Pace == 1 ? 105.f : 235.f;
}

void ADoubleTakeCharacter::Locomotion(bool bPlayer)
{
    auto* Move = GetCharacterMovement();
    Move->StopMovementImmediately();
    Move->bUseControllerDesiredRotation = bPlayer;
    Move->SetMovementMode(!CanMove() ? MOVE_None : bPlayer ? MOVE_Walking : MOVE_Flying);
    SetNetUpdateFrequency(bPlayer ? 32.f : 15.f);
}

void ADoubleTakeCharacter::Place(FVector Ground, float Heading, bool bHuman)
{
    const FRotator Turn(0,Heading,0);
    StopJumping();
    UnCrouch();
    SetPace(0);
    Lean = 0;
    bExamining = false;
    Gesture = EDTGesture::Idle;
    SetActorLocationAndRotation(Ground + FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2),
        Turn, false, nullptr, ETeleportType::TeleportPhysics);
    Locomotion(bHuman);
    if (auto* PC = Cast<APlayerController>(GetController()))
    {
        PC->SetControlRotation(Turn);
        PC->ClientSetRotation(Turn, true);
        PC->ClientSetLocation(GetActorLocation(), Turn);
    }
    ForceNetUpdate();
}

FString ADoubleTakeCharacter::Describe() const
{
    return FPartyFigure::Description(Look, Outfit);
}

void ADoubleTakeCharacter::CarryFromHands(const FTransform& Grip, EDTItem Item)
{
    if (Drawn != Item)
    {
        if (IsValid(Held)) Held->DestroyComponent();
        Held = nullptr;
        Drawn = Item;
        if (Item != EDTItem::None) Held = DTProps::Held(this, Item);
    }
    if (IsValid(Held)) Held->SetWorldTransform(Grip, false, nullptr, ETeleportType::TeleportPhysics);
}

void ADoubleTakeCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (Pace != LastPace) SetPace(Pace);
    Landing = FMath::FInterpTo(Landing, 0.f, DeltaTime, 10.f);
    if (GetNetMode() == NM_DedicatedServer || PartyId <= 0) return;
    ADoubleTakePlayerController* Local = Cast<ADoubleTakePlayerController>(GetWorld()->GetFirstPlayerController());
    if (!Local || !Local->IsLocalController() || !Local->PlayerCameraManager) return;
    const bool bFirstPerson = Local->GetPawn() == this && Local->InWorld();
    const FVector Eye = Local->PlayerCameraManager->GetCameraLocation();
    const float Distance = FVector::Dist(Eye, GetActorLocation());
    const float Speed = GetVelocity().Size2D();
    if (Distance < 920 && Speed > 34.f && !bGroundedSeat && !GetCharacterMovement()->IsFalling())
    {
        Walked += DeltaTime*Speed;
        StepDelay -= DeltaTime;
        if (Walked > (Speed > 320 ? 119.f : 80.f) && StepDelay < 0)
        {
            Walked = 0;
            StepDelay = .19f;
            DT::PlaySoundAt(GetWorld(), EDTNoise::Step, Feet(), (bFirstPerson ? .38f : .13f) * (Speed > 335 ? 1.65f : 1.f));
        }
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("nullrhi"))) return;
    if (!Figure || DrawnLook != Look || DrawnOutfit != Outfit || bSelf != bFirstPerson)
    {
        if (Figure) Figure->Clear();
        Figure = MakeShared<FPartyFigure>();
        bSelf = bFirstPerson;
        DrawnLook = Look;
        DrawnOutfit = Outfit;
        Figure->Build(this, Look, Outfit, bSelf);
    }
    const FTransform Camera(Local->PlayerCameraManager->GetCameraRotation(), Eye);
    const auto* GI = GetGameInstance<UDTGameInstance>();
    Figure->Update(DeltaTime, Camera, bGroundedSeat ? EDTGesture::Sit : Gesture, Carry,
                   bSelf ? Local->Focused() : bExamining, bSelf && GI ? GI->Options.Motion : 1.f);
    CarryFromHands(Figure->Grip(), Carry);
    if (IsValid(Held)) Held->SetHiddenInGame(bFirstPerson && Local->bShotPending);
}

void ADoubleTakeCharacter::EndPlay(EEndPlayReason::Type Reason)
{
    if (Figure) Figure->Clear();
    Figure.Reset();
    Super::EndPlay(Reason);
}
