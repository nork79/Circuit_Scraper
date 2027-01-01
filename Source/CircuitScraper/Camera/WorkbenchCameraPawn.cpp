// Copyright Epic Games, Inc. All Rights Reserved.

#include "Camera/WorkbenchCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/App.h"
#include "Workbench/WorkbenchBenchActor.h"

AWorkbenchCameraPawn::AWorkbenchCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	FocusPivot = CreateDefaultSubobject<USceneComponent>(TEXT("FocusPivot"));
	SetRootComponent(FocusPivot);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(FocusPivot);
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bUsePawnControlRotation = false;
	// Inspection is smoothed once in Tick. First-person look must track the mouse directly.
	CameraBoom->bEnableCameraLag = false;
	CameraBoom->bEnableCameraRotationLag = false;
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

	for (TActorIterator<AWorkbenchBenchActor> It(GetWorld()); It; ++It)
	{
		Bench = *It;
		break;
	}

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

	if (bWalking)
	{
		// A workspace change can put the previous walking position inside a wall.
		if (WalkRoomOffset != GetRoomOffset())
		{
			SetRoomOverviewView();
			return;
		}
		ApplyCameraTransform();
		return;
	}

	CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaTime, InterpSpeed);
	CurrentPitch = FMath::FInterpTo(CurrentPitch, TargetPitch, DeltaTime, InterpSpeed);
	CurrentArmLength = FMath::FInterpTo(CurrentArmLength, TargetArmLength, DeltaTime, InterpSpeed);
	CurrentPivotLocation = FMath::VInterpTo(CurrentPivotLocation, TargetPivotLocation, DeltaTime, InterpSpeed);

	ApplyCameraTransform();
}

void AWorkbenchCameraPawn::AddOrbitDelta(float DeltaYawDeg, float DeltaPitchDeg)
{
	if (bWalking)
	{
		CurrentYaw = FRotator::NormalizeAxis(CurrentYaw + DeltaYawDeg);
		CurrentPitch = FMath::Clamp(CurrentPitch + DeltaPitchDeg, -89.0f, 89.0f);
		return;
	}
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
	ReturnToBench();
	TargetYaw = DefaultYaw;
	TargetPitch = FMath::Clamp(DefaultPitch, MinPitch, MaxPitch);
	TargetArmLength = FMath::Clamp(DefaultArmLength, MinArmLength, MaxArmLength);
	TargetPivotLocation = DefaultPivot;
}

void AWorkbenchCameraPawn::SetTopDownInspectionView()
{
	ReturnToBench();
	TargetYaw = DefaultYaw;
	TargetPitch = FMath::Clamp(-85.0f, MinPitch, MaxPitch);
	TargetArmLength = FMath::Clamp(42.0f, MinArmLength, MaxArmLength);
	TargetPivotLocation = DefaultPivot;
}

FVector AWorkbenchCameraPawn::GetRoomOffset() const
{
	return Bench.IsValid() ? AWorkbenchBenchActor::RoomOffset(Bench->GetWorkspace()) : FVector::ZeroVector;
}

void AWorkbenchCameraPawn::SetRoomOverviewView()
{
	// Leave the inspection targets untouched so V restores the exact board framing.
	bWalking = true;
	WalkRoomOffset = GetRoomOffset();
	const bool bApartment = Bench.IsValid() && Bench->GetWorkspace() == EWorkbenchWorkspace::Lviv;
	CurrentYaw = -90.0f;
	CurrentPitch = bApartment ? -21.0f : -12.0f;
	CurrentArmLength = 0.0f;
	CurrentPivotLocation = WalkRoomOffset + (bApartment ? FVector(0, 132, 87) : FVector(0, 132, 87));
	WorkbenchCamera->SetFieldOfView(bApartment ? 100.0f : 85.0f);
	MagnifierCapture->bCaptureEveryFrame = false;
	ApplyCameraTransform();
}

void AWorkbenchCameraPawn::ReturnToBench()
{
	if (!bWalking)
	{
		return;
	}
	bWalking = false;
	CurrentYaw = TargetYaw;
	CurrentPitch = TargetPitch;
	CurrentArmLength = TargetArmLength;
	CurrentPivotLocation = TargetPivotLocation;
	WorkbenchCamera->SetFieldOfView(45.0f);
	MagnifierCapture->bCaptureEveryFrame = MagnifierRenderTarget != nullptr;
	ApplyCameraTransform();
}

void AWorkbenchCameraPawn::Walk(const FVector2D& Axis, float DeltaTime, const AActor* Board)
{
	if (!bWalking || Axis.IsNearlyZero())
	{
		return;
	}

	const FVector LocalMove = FVector(Axis.Y, Axis.X, 0).GetClampedToMaxSize(1.0);
	FVector Move = FRotator(0, CurrentYaw, 0).RotateVector(LocalMove) * (150.0f * DeltaTime);

	// Sweep from just above the floor to head height. Slide along the first obstacle,
	// then stop at a second one so even a long frame cannot carry us through a corner.
	const FCollisionShape Body = FCollisionShape::MakeCapsule(24.0f, 79.0f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WorkbenchWalk), false, this);
	// Imported board components have picking volumes that can extend beyond the desk.
	Params.AddIgnoredActor(Board);
	for (int32 Pass = 0; Pass < 2 && !Move.IsNearlyZero(); ++Pass)
	{
		const FVector Centre = CurrentPivotLocation - FVector(0, 0, 74);
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByChannel(Hit, Centre, Centre + Move, FQuat::Identity, ECC_Pawn, Body, Params))
		{
			CurrentPivotLocation += Move;
			break;
		}
		// Leave a millimetre of clearance so a tangent sweep can leave the contact.
		const FVector Normal = Hit.Normal.GetSafeNormal2D();
		CurrentPivotLocation += Move * Hit.Time + Normal * (Hit.PenetrationDepth + 0.1f);
		Move = FVector::VectorPlaneProject(Move * (1.0 - Hit.Time), Normal);
	}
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
		const FRotator Rotation(CurrentPitch, CurrentYaw, 0);
		// Bound the inspection boom to the room even when panning at maximum zoom-out.
		const FVector Offset = -Rotation.Vector() * CurrentArmLength;
		const FBox Room = FBox(FVector(-186, -155, -70), FVector(186, 155, 152)).ShiftBy(GetRoomOffset());
		double Fraction = 1.0;
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			if (!FMath::IsNearlyZero(Offset[Axis]))
			{
				const double Limit = Offset[Axis] > 0 ? Room.Max[Axis] : Room.Min[Axis];
				Fraction = FMath::Min(Fraction, (Limit - CurrentPivotLocation[Axis]) / Offset[Axis]);
			}
		}
		CameraBoom->TargetArmLength = CurrentArmLength * FMath::Max(0.0, Fraction);
		CameraBoom->SetRelativeRotation(Rotation);
	}
}
