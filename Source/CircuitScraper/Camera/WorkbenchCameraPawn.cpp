// Copyright Epic Games, Inc. All Rights Reserved.

#include "Camera/WorkbenchCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/App.h"

AWorkbenchCameraPawn::AWorkbenchCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	FocusPivot = CreateDefaultSubobject<USceneComponent>(TEXT("FocusPivot"));
	SetRootComponent(FocusPivot);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(FocusPivot);
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.0f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 16.0f;
	CameraBoom->TargetArmLength = DefaultArmLength;
	CameraBoom->SetRelativeRotation(FRotator(DefaultPitch, DefaultYaw, 0.0f));

	WorkbenchCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("WorkbenchCamera"));
	WorkbenchCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	WorkbenchCamera->FieldOfView = 45.0f;
	WorkbenchCamera->bUsePawnControlRotation = false;

	MagnifierCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("MagnifierCapture"));
	MagnifierCapture->SetupAttachment(FocusPivot);
	MagnifierCapture->SetUsingAbsoluteLocation(true);
	MagnifierCapture->SetUsingAbsoluteRotation(true);
	MagnifierCapture->ProjectionType = ECameraProjectionMode::Perspective;
	MagnifierCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	MagnifierCapture->bCaptureEveryFrame = false;
	MagnifierCapture->bCaptureOnMovement = false;
	MagnifierCapture->bAlwaysPersistRenderingState = true;
	MagnifierCapture->FOVAngle = 7.0f;
	MagnifierCapture->PostProcessBlendWeight = 1.0f;
	MagnifierCapture->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	MagnifierCapture->PostProcessSettings.AutoExposureMinBrightness = 1.0f;
	MagnifierCapture->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	MagnifierCapture->PostProcessSettings.AutoExposureMaxBrightness = 1.0f;
	MagnifierCapture->PostProcessSettings.bOverride_AutoExposureBias = true;
	MagnifierCapture->PostProcessSettings.AutoExposureBias = -0.55f;
	MagnifierCapture->PostProcessSettings.bOverride_MotionBlurAmount = true;
	MagnifierCapture->PostProcessSettings.MotionBlurAmount = 0.0f;
	MagnifierCapture->PostProcessSettings.bOverride_VignetteIntensity = true;
	MagnifierCapture->PostProcessSettings.VignetteIntensity = 0.12f;
}

void AWorkbenchCameraPawn::BeginPlay()
{
	Super::BeginPlay();

	TargetYaw = DefaultYaw;
	TargetPitch = FMath::Clamp(DefaultPitch, MinPitch, MaxPitch);
	TargetArmLength = FMath::Clamp(DefaultArmLength, MinArmLength, MaxArmLength);
	TargetPivotLocation = DefaultPivot;

	CurrentYaw = TargetYaw;
	CurrentPitch = TargetPitch;
	CurrentArmLength = TargetArmLength;
	CurrentPivotLocation = TargetPivotLocation;

	ApplyCameraTransform();

	if (FApp::CanEverRender() && !IsRunningCommandlet() && MagnifierCapture)
	{
		MagnifierRenderTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("RT_CursorMagnifier"));
		MagnifierRenderTarget->bAutoGenerateMips = false;
		MagnifierRenderTarget->InitCustomFormat(512, 512, PF_B8G8R8A8, /*bInForceLinearGamma=*/false);
		MagnifierRenderTarget->UpdateResourceImmediate(false);
		MagnifierCapture->TextureTarget = MagnifierRenderTarget;
		MagnifierCapture->bCaptureEveryFrame = true;
		UpdateMagnifierTarget(DefaultPivot + FVector(2.0f, 2.5f, 0.35f));
	}
}

void AWorkbenchCameraPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaTime, InterpSpeed);
	CurrentPitch = FMath::FInterpTo(CurrentPitch, TargetPitch, DeltaTime, InterpSpeed);
	CurrentArmLength = FMath::FInterpTo(CurrentArmLength, TargetArmLength, DeltaTime, InterpSpeed);
	CurrentPivotLocation = FMath::VInterpTo(CurrentPivotLocation, TargetPivotLocation, DeltaTime, InterpSpeed);

	ApplyCameraTransform();
}

void AWorkbenchCameraPawn::AddOrbitDelta(float DeltaYawDeg, float DeltaPitchDeg)
{
	TargetYaw += DeltaYawDeg;
	TargetPitch = FMath::Clamp(TargetPitch + DeltaPitchDeg, MinPitch, MaxPitch);
}

void AWorkbenchCameraPawn::AddPanScreenDelta(float RightDelta, float ForwardDelta)
{
	const FRotationMatrix YawMatrix(FRotator(0.0f, CurrentYaw, 0.0f));
	const FVector HorizontalForward = YawMatrix.GetUnitAxis(EAxis::X);
	const FVector HorizontalRight = YawMatrix.GetUnitAxis(EAxis::Y);

	TargetPivotLocation += (HorizontalRight * RightDelta) + (HorizontalForward * ForwardDelta);
	TargetPivotLocation.X = FMath::Clamp(TargetPivotLocation.X, PanBoundsMin.X, PanBoundsMax.X);
	TargetPivotLocation.Y = FMath::Clamp(TargetPivotLocation.Y, PanBoundsMin.Y, PanBoundsMax.Y);
	TargetPivotLocation.Z = FMath::Clamp(TargetPivotLocation.Z, DefaultPivot.Z, 45.0f);
}

void AWorkbenchCameraPawn::AddZoomDelta(float WheelDelta)
{
	if (FMath::IsNearlyZero(WheelDelta))
	{
		return;
	}
	const float Factor = FMath::Pow(ZoomStepFactor, WheelDelta);
	TargetArmLength = FMath::Clamp(TargetArmLength * Factor, MinArmLength, MaxArmLength);
}

void AWorkbenchCameraPawn::ResetView()
{
	TargetYaw = DefaultYaw;
	TargetPitch = FMath::Clamp(DefaultPitch, MinPitch, MaxPitch);
	TargetArmLength = FMath::Clamp(DefaultArmLength, MinArmLength, MaxArmLength);
	TargetPivotLocation = DefaultPivot;
}

void AWorkbenchCameraPawn::SetTopDownInspectionView()
{
	TargetYaw = DefaultYaw;
	TargetPitch = FMath::Clamp(-85.0f, MinPitch, MaxPitch);
	TargetArmLength = FMath::Clamp(42.0f, MinArmLength, MaxArmLength);
	TargetPivotLocation = DefaultPivot;
}

void AWorkbenchCameraPawn::SetRoomOverviewView()
{
	TargetYaw = -90.0f;
	TargetPitch = FMath::Clamp(-16.0f, MinPitch, MaxPitch);
	TargetArmLength = FMath::Clamp(175.0f, MinArmLength, MaxArmLength);
	TargetPivotLocation = FVector(0.0f, 15.0f, 22.0f);
}

void AWorkbenchCameraPawn::FocusOnPoint(const FVector& WorldPoint, float OptionalArmLength)
{
	TargetPivotLocation.X = FMath::Clamp(WorldPoint.X, PanBoundsMin.X, PanBoundsMax.X);
	TargetPivotLocation.Y = FMath::Clamp(WorldPoint.Y, PanBoundsMin.Y, PanBoundsMax.Y);
	TargetPivotLocation.Z = DefaultPivot.Z;

	if (OptionalArmLength > 0.0f)
	{
		TargetArmLength = FMath::Clamp(OptionalArmLength, MinArmLength, MaxArmLength);
	}
}

void AWorkbenchCameraPawn::UpdateMagnifierTarget(const FVector& WorldFocusPoint)
{
	if (!MagnifierCapture || !WorkbenchCamera)
	{
		return;
	}

	const FVector CamLoc = WorkbenchCamera->GetComponentLocation();
	const FVector CamUp = WorkbenchCamera->GetUpVector();
	const FVector ToCam = CamLoc - WorldFocusPoint;
	const float DistToCam = ToCam.Size();
	const FVector DirToCam = (DistToCam > 1.0f) ? (ToCam / DistToCam) : FVector(0.0f, 0.7f, 0.714f).GetSafeNormal();

	const float CaptureDist = FMath::Clamp(DistToCam, 12.0f, 28.0f);
	FVector CaptureLoc = WorldFocusPoint + (DirToCam * CaptureDist);
	CaptureLoc.Z = FMath::Max(CaptureLoc.Z, WorldFocusPoint.Z + 5.0f);

	const float ActualDist = FMath::Max(FVector::Dist(CaptureLoc, WorldFocusPoint), 6.0f);
	const float MainSpanCm = 2.0f * FMath::Max(DistToCam, 8.0f) * FMath::Tan(FMath::DegreesToRadians(WorkbenchCamera->FieldOfView * 0.5f));
	const float TargetSpanCm = FMath::Clamp(MainSpanCm * 0.15f, 1.5f, 3.6f);

	CurrentMagnifierZoom = FMath::Clamp(MainSpanCm / TargetSpanCm, 2.0f, 20.0f);
	MagnifierCapture->FOVAngle = FMath::Clamp(FMath::RadiansToDegrees(2.0f * FMath::Atan((TargetSpanCm * 0.5f) / ActualDist)), 2.5f, 35.0f);

	const FVector LookDir = (WorldFocusPoint - CaptureLoc).GetSafeNormal();
	const FRotator CaptureRot = FRotationMatrix::MakeFromXZ(LookDir, CamUp).Rotator();
	MagnifierCapture->SetWorldLocationAndRotation(CaptureLoc, CaptureRot);
}

void AWorkbenchCameraPawn::SetMagnifierExposureBias(float ExposureBias)
{
	if (!MagnifierCapture)
	{
		return;
	}
	MagnifierCapture->PostProcessSettings.bOverride_AutoExposureBias = true;
	MagnifierCapture->PostProcessSettings.AutoExposureBias = ExposureBias;
}

void AWorkbenchCameraPawn::ApplyCameraTransform()
{
	SetActorLocation(CurrentPivotLocation);

	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = CurrentArmLength;
		CameraBoom->SetRelativeRotation(FRotator(CurrentPitch, CurrentYaw, 0.0f));
	}
}
