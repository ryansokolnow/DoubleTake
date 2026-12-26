#include "DoubleTakeCameraManager.h"
#include "DoubleTakePlayerController.h"
#include "DoubleTakeCharacter.h"
#include "Network/DTGameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Scene.h"

ADoubleTakeCameraManager::ADoubleTakeCameraManager()
{
    ViewPitchMin = -86.f;
    ViewPitchMax = 83.f;
    DefaultFOV = 93.f;
}

void ADoubleTakeCameraManager::UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime)
{
    Super::UpdateViewTargetInternal(OutVT,DeltaTime);
    if (!PCOwner || !PCOwner->IsLocalController() || !GetWorld()) return;
    auto* PC = Cast<ADoubleTakePlayerController>(PCOwner);
    if (!PC) return;
    auto& POV = OutVT.POV;
    const auto* GI = GetGameInstance<UDTGameInstance>();
    const float Amount = GI ? GI->Options.Motion : .6f;
    const float Dt = FMath::Clamp(DeltaTime, .0001f, .1f);
    auto* Body = Cast<ADoubleTakeCharacter>(PC->GetPawn());
    if (!PC->InWorld() || !Body)
    {
        const double Time = GetWorld()->GetRealTimeSeconds();
        const double Drift = FMath::Sin(Time*.064) * Amount;
        POV.Location = FVector(-2325., -487.+Drift*25., 182.+Drift*4.);
        POV.Rotation = FRotator(-3.4, 19.0 + Drift*4., 0);
        POV.FOV = 78.f;
        PriorBody.Reset();
    }
    else
    {
        const FRotator Gaze = PC->GetControlRotation().GetNormalized();
        const FVector V = Body->GetVelocity();
        const float Speed = V.Size2D();
        const float GroundSpeed = Body->GetCharacterMovement()->IsMovingOnGround() ? Speed : 0.f;
        const float EyeHeight = Body->bGroundedSeat ? 119.f : Body->bIsCrouched ? 112.f : 166.f;
        if (PriorBody.Get() != Body)
        {
            PriorBody = Body;
            Prior = Gaze;
            Velocity = V;
            Height = EyeHeight;
            HeadTurn = Nod = Motion = Side = Zoom = Run = 0.f;
        }

        // The lens follows the eyes immediately. A bounded residual lags by only a fraction of a degree.
        const float TurnSpeed = (Gaze-Prior).GetNormalized().Yaw / Dt;
        const float ForwardDelta = FVector::DotProduct(V-Velocity, Body->GetActorForwardVector()) / Dt;
        auto Track = [Dt](float From, float To, float Rate)
        {
            return FMath::Lerp(From, To, 1.f - FMath::Exp(-Rate*Dt));
        };
        HeadTurn = Track(HeadTurn, FMath::Clamp(TurnSpeed*.0024f,-.84f,.84f), 14);
        Nod = Track(Nod, FMath::Clamp(ForwardDelta*.00021f,-.47f,.45f), 9);
        Prior = Gaze;
        Velocity = V;
        Motion = Track(Motion, FMath::Clamp(GroundSpeed/300.f,0.f,1.f), 11);
        Run = Track(Run, FMath::Clamp((Speed-250.f)/215.f,0.f,1.f), 7);
        Side = Track(Side, Body->CanMove() ? float(Body->Lean) : 0.f, 14);
        Zoom = Track(Zoom, PC->Focused() ? 1.f : 0.f, 14);
        Height = Track(Height, EyeHeight, Body->bGroundedSeat ? 8 : 13);
        Stride = FMath::Fmod(Stride + GroundSpeed * Dt * (Speed > 320 ? .0264 : .03927), 2.*UE_DOUBLE_PI);
        const float Gain = Amount * (1.f - .7f*Zoom);
        const float Sway = Motion * Gain;
        FRotator View = Gaze;
        View.Yaw -= HeadTurn*Gain;
        View.Pitch += (Nod - Body->Landing*.85f)*Gain + Sway*.095f*FMath::Sin(2*Stride);
        View.Roll = -Side*5.4f*Amount + Sway*.24f*FMath::Sin(Stride) + HeadTurn*Gain*.53f;
        const FRotator Flat(0,Gaze.Yaw,0);
        const FVector Origin = Body->Feet() + FVector(0,0,Height);
        const FVector Across = FRotationMatrix(Flat).GetUnitAxis(EAxis::Y);
        const float Down = FMath::Clamp(float(-Gaze.Pitch)/76.f,0.f,1.f);
        const FVector Target = Origin + Flat.Vector()*(10.+6.*Down-Nod*Gain*1.1)
            + Across*(Side*32.f + Sway*.65f*FMath::Cos(Stride) - 1.1f)
            + FVector(0,0, Sway*(.95+Run*.45)*FMath::Sin(2*Stride) - Gain*Body->Landing*2.2 - 3*FMath::Abs(Side));
        FHitResult Hit;
        const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Origin, Target, FQuat::Identity, ECC_Camera,
            FCollisionShape::MakeSphere(5.f), FCollisionQueryParams(SCENE_QUERY_STAT(DTEye), false, Body));
        POV.Location = bBlocked ? Hit.Location : Target;
        POV.Rotation = View;
        POV.FOV = 93.f + Run*3.2f*Gain - Zoom*(Body->Carry == EDTItem::Camera ? 32.f : 18.f);
    }
    auto& Post = POV.PostProcessSettings;
    POV.PostProcessBlendWeight = 1;
    Post.bOverride_AutoExposureMinBrightness = Post.bOverride_AutoExposureMaxBrightness = true;
    Post.AutoExposureMinBrightness = -1.f;
    Post.AutoExposureMaxBrightness = 3.5f;
    Post.bOverride_AutoExposureBias = true;
    Post.AutoExposureBias = .1f;
    Post.bOverride_AutoExposureSpeedUp = Post.bOverride_AutoExposureSpeedDown = true;
    Post.AutoExposureSpeedUp = 3.6f;
    Post.AutoExposureSpeedDown = 2.0f;
    Post.bOverride_VignetteIntensity = true;
    Post.VignetteIntensity = .19f;
    Post.bOverride_SceneFringeIntensity = true;
    Post.SceneFringeIntensity = .07f;
    Post.bOverride_FilmGrainIntensity = true;
    Post.FilmGrainIntensity = .032f;
    Post.bOverride_BloomIntensity = true;
    Post.BloomIntensity = .31f;
    Post.bOverride_MotionBlurAmount = true;
    Post.MotionBlurAmount = 0.f;
}
