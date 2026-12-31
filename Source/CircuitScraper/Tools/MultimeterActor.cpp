// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/MultimeterActor.h"
#include "Circuit/CircuitGraphComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Motherboard/MotherboardActor.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FVector2D GetDefaultRedLeanXY()
	{
		const FVector N = FVector(0.46f, 0.26f, 1.0f).GetSafeNormal();
		return FVector2D(N.X, N.Y);
	}

	FVector2D GetDefaultBlackLeanXY()
	{
		const FVector N = FVector(-0.46f, 0.26f, 1.0f).GetSafeNormal();
		return FVector2D(N.X, N.Y);
	}

	bool RaySegmentCapsuleHit(
		const FVector& RayOrigin,
		const FVector& RayDir,
		const FVector& SegA,
		const FVector& SegB,
		float Radius,
		float& OutEntryT)
	{
		const FVector V = SegB - SegA;
		const FVector W0 = RayOrigin - SegA;
		const float B = FVector::DotProduct(RayDir, V);
		const float C = FVector::DotProduct(V, V);
		const float D = FVector::DotProduct(W0, RayDir);
		const float E = FVector::DotProduct(W0, V);
		const float Denom = C - B * B;

		auto EvalAtS = [&](float S, float& OutT, float& OutDistSq)
		{
			S = FMath::Clamp(S, 0.0f, 1.0f);
			float T = FMath::Max(0.0f, S * B - D);
			if (T == 0.0f && C > 1e-6f)
			{
				S = FMath::Clamp(E / C, 0.0f, 1.0f);
			}
			const FVector P = RayOrigin + RayDir * T;
			const FVector Q = SegA + V * S;
			OutT = T;
			OutDistSq = FVector::DistSquared(P, Q);
		};

		float BestT = 0.0f;
		float BestDistSq = TNumericLimits<float>::Max();

		if (C < 1e-6f)
		{
			EvalAtS(0.0f, BestT, BestDistSq);
		}
		else if (Denom < 1e-6f)
		{
			float T0 = 0.0f, D0 = 0.0f;
			float T1 = 0.0f, D1 = 0.0f;
			EvalAtS(0.0f, T0, D0);
			EvalAtS(1.0f, T1, D1);
			if (D0 <= D1)
			{
				BestT = T0;
				BestDistSq = D0;
			}
			else
			{
				BestT = T1;
				BestDistSq = D1;
			}
		}
		else
		{
			const float S = FMath::Clamp((E - B * D) / Denom, 0.0f, 1.0f);
			EvalAtS(S, BestT, BestDistSq);
		}

		const float RadiusSq = Radius * Radius;
		if (BestDistSq > RadiusSq)
		{
			return false;
		}
		OutEntryT = FMath::Max(0.0f, BestT - FMath::Sqrt(FMath::Max(0.0f, RadiusSq - BestDistSq)));
		return true;
	}
}

AMultimeterActor::AMultimeterActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RedProbeLeanXY = GetDefaultRedLeanXY();
	BlackProbeLeanXY = GetDefaultBlackLeanXY();

	MeterRoot = CreateDefaultSubobject<USceneComponent>(TEXT("MeterRoot"));
	MeterRoot->SetMobility(EComponentMobility::Movable);
	SetRootComponent(MeterRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	FallbackCube = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
	FallbackCylinder = CylFinder.Succeeded() ? CylFinder.Object : nullptr;
	FallbackBaseMaterial = BasicMatFinder.Succeeded() ? BasicMatFinder.Object : nullptr;

	// Rear kickstand wedge
	UStaticMeshComponent* Stand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DMM_Stand"));
	Stand->SetupAttachment(MeterRoot);
	Stand->SetStaticMesh(FallbackCube);
	Stand->SetMobility(EComponentMobility::Movable);
	Stand->SetRelativeLocation(FVector(0.0f, -4.5f, 2.2f));
	Stand->SetRelativeRotation(FRotator(24.0f, 0.0f, 0.0f));
	Stand->SetRelativeScale3D(FVector(0.068f, 0.008f, 0.048f));
	Stand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stand->SetVisibility(false);

	// Tilted body pivot (SM_DMM_Body bottom sits at local Z=0, faceplate top at Z=4.01 cm)
	MeterTiltPivot = CreateDefaultSubobject<USceneComponent>(TEXT("DMM_TiltPivot"));
	MeterTiltPivot->SetupAttachment(MeterRoot);
	MeterTiltPivot->SetMobility(EComponentMobility::Movable);
	MeterTiltPivot->SetRelativeLocation(FVector(0.0f, 0.2f, 3.8f));
	MeterTiltPivot->SetRelativeRotation(FRotator(24.0f, 0.0f, 0.0f));

	MeterBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeterBodyMesh"));
	MeterBodyMesh->SetupAttachment(MeterTiltPivot);
	MeterBodyMesh->SetMobility(EComponentMobility::Movable);
	MeterBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Live 3D LCD Text aligned directly inside the recessed LCD pocket of T_DMMFace_D.png!
	const FMatrix LCDTextBasis(
		FVector(0.0f, 0.0f, 1.0f),
		FVector(-1.0f, 0.0f, 0.0f),
		FVector(0.0f, -1.0f, 0.0f),
		FVector::ZeroVector);
	const FRotator LCDTextRot = LCDTextBasis.Rotator();

	LCDValueText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LCDValueText"));
	LCDValueText->SetupAttachment(MeterTiltPivot);
	LCDValueText->SetMobility(EComponentMobility::Movable);
	LCDValueText->SetRelativeLocation(FVector(0.0f, -5.35f, 4.10f));
	LCDValueText->SetRelativeRotation(LCDTextRot);
	LCDValueText->SetHorizontalAlignment(EHTA_Center);
	LCDValueText->SetVerticalAlignment(EVRTA_TextCenter);
	LCDValueText->SetWorldSize(2.05f);
	LCDValueText->SetTextRenderColor(FColor(45, 255, 135, 255));
	LCDValueText->SetText(FText::FromString(TEXT("0.00 V")));

	LCDModeText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LCDModeText"));
	LCDModeText->SetupAttachment(MeterTiltPivot);
	LCDModeText->SetMobility(EComponentMobility::Movable);
	LCDModeText->SetRelativeLocation(FVector(0.0f, -6.65f, 4.10f));
	LCDModeText->SetRelativeRotation(LCDTextRot);
	LCDModeText->SetHorizontalAlignment(EHTA_Center);
	LCDModeText->SetVerticalAlignment(EVRTA_TextCenter);
	LCDModeText->SetWorldSize(0.85f);
	LCDModeText->SetTextRenderColor(FColor(255, 135, 25, 255));
	LCDModeText->SetText(FText::FromString(TEXT("V DC")));

	// Rotating Range Dial aligned with the dial arc center in T_DMMFace_D.png (Y = +1.53 cm)
	DialMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DialMesh"));
	DialMesh->SetupAttachment(MeterTiltPivot);
	DialMesh->SetMobility(EComponentMobility::Movable);
	DialMesh->SetRelativeLocation(FVector(0.0f, 1.53f, 4.02f));
	DialMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Contoured Blender Probes (origin = exact needle tip pointing -Z!)
	RedProbeRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RedProbeRoot"));
	RedProbeRoot->SetupAttachment(MeterRoot);
	RedProbeRoot->SetMobility(EComponentMobility::Movable);

	RedProbeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RedProbeMesh"));
	RedProbeMesh->SetupAttachment(RedProbeRoot);
	RedProbeMesh->SetMobility(EComponentMobility::Movable);
	RedProbeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BlackProbeRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BlackProbeRoot"));
	BlackProbeRoot->SetupAttachment(MeterRoot);
	BlackProbeRoot->SetMobility(EComponentMobility::Movable);

	BlackProbeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlackProbeMesh"));
	BlackProbeMesh->SetupAttachment(BlackProbeRoot);
	BlackProbeMesh->SetMobility(EComponentMobility::Movable);
	BlackProbeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Flexible 12-segment lead wires connecting banana jacks to probe strain-relief boots
	constexpr int32 SmoothWireSegs = 12;
	for (int32 i = 0; i < SmoothWireSegs; ++i)
	{
		UStaticMeshComponent* RW = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("RedWire_%d"), i));
		RW->SetupAttachment(MeterRoot);
		RW->SetStaticMesh(FallbackCylinder);
		RW->SetMobility(EComponentMobility::Movable);
		RW->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RW->SetCastShadow(false);
		RedWireSegments.Add(RW);

		UStaticMeshComponent* BW = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("BlackWire_%d"), i));
		BW->SetupAttachment(MeterRoot);
		BW->SetStaticMesh(FallbackCylinder);
		BW->SetMobility(EComponentMobility::Movable);
		BW->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BW->SetCastShadow(false);
		BlackWireSegments.Add(BW);
	}

	BeepAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("BeepAudioComponent"));
	BeepAudioComponent->SetupAttachment(MeterRoot);
	BeepAudioComponent->bAutoActivate = false;
	BeepAudioComponent->SetVolumeMultiplier(0.32f);
}

void AMultimeterActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMeshesAndMaterials();
	UpdateLCDVisuals();
	SetRestProbePoses();
	if (DialMesh)
	{
		const float ModeIdx = static_cast<float>(static_cast<uint8>(CurrentMode));
		CurrentDialYaw = 120.0f + (ModeIdx * 20.0f);
		DialMesh->SetRelativeRotation(FRotator(0.0f, CurrentDialYaw, 0.0f));
	}

	// Render neat resting wire arcs in Editor view
	const FVector RedJackWorld = MeterTiltPivot->GetComponentTransform().TransformPosition(FVector(2.57f, 6.81f, 4.05f));
	const FVector BlkJackWorld = MeterTiltPivot->GetComponentTransform().TransformPosition(FVector(0.0f, 6.81f, 4.05f));
	const FVector RedTailWorld = RedProbeRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 15.0f));
	const FVector BlkTailWorld = BlackProbeRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 15.0f));
	UpdateWireArc(RedWireSegments, RedJackWorld, RedTailWorld, 4.0f);
	UpdateWireArc(BlackWireSegments, BlkJackWorld, BlkTailWorld, -3.5f);
}

void AMultimeterActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyMeshesAndMaterials();
	InitializeContinuityBeep();
	UpdateLCDVisuals();
	SetRestProbePoses();
}

void AMultimeterActor::SetRestProbePoses()
{
	if (RedProbeRoot)
	{
		RedProbeRoot->SetRelativeLocationAndRotation(FVector(-8.8f, 9.8f, 0.8f), FRotator(90.0f, 16.0f, 0.0f));
	}
	if (BlackProbeRoot)
	{
		BlackProbeRoot->SetRelativeLocationAndRotation(FVector(-5.6f, 10.6f, 0.8f), FRotator(90.0f, 12.0f, 0.0f));
	}
}

void AMultimeterActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float TargetDialYaw = 120.0f + (static_cast<float>(static_cast<uint8>(CurrentMode)) * 20.0f);
	CurrentDialYaw = FMath::FInterpTo(CurrentDialYaw, TargetDialYaw, DeltaTime, 14.0f);
	if (DialMesh)
	{
		DialMesh->SetRelativeRotation(FRotator(0.0f, CurrentDialYaw, 0.0f));
	}

	const FTransform RootXform = GetActorTransform();
	const bool bRedActiveMove = bIsToolActive && (bRedProbePlaced || (ActiveLead == EMultimeterActiveLead::Red && bHasRedWorldTarget));
	const bool bBlkActiveMove = bIsToolActive && (bBlackProbePlaced || (ActiveLead == EMultimeterActiveLead::Black && bHasBlackWorldTarget));

	const FVector RedUpDir = ComputeProbeUpDir(EMultimeterActiveLead::Red, bRedActiveMove, bBlkActiveMove);
	const FVector BlkUpDir = ComputeProbeUpDir(EMultimeterActiveLead::Black, bRedActiveMove, bBlkActiveMove);

	if (RedProbeRoot)
	{
		const FVector RestWorld = RootXform.TransformPosition(FVector(-8.8f, 9.8f, 0.8f));
		const FQuat RestQuat = RootXform.TransformRotation(FRotator(90.0f, 16.0f, 0.0f).Quaternion());
		const FVector TargetWorld = bRedActiveMove
			? (RedTargetWorldPos + (bRedProbeInContact ? FVector::ZeroVector : FVector(0.0f, 0.0f, 1.4f)))
			: RestWorld;
		const FQuat TargetQuat = bRedActiveMove
			? FQuat::FindBetweenNormals(FVector::UpVector, RedUpDir)
			: RestQuat;

		RedProbeRoot->SetWorldLocation(FMath::VInterpTo(RedProbeRoot->GetComponentLocation(), TargetWorld, DeltaTime, 36.0f));
		RedProbeRoot->SetWorldRotation(FMath::QInterpTo(RedProbeRoot->GetComponentQuat(), TargetQuat, DeltaTime, 28.0f));
	}

	if (BlackProbeRoot)
	{
		const FVector RestWorld = RootXform.TransformPosition(FVector(-5.6f, 10.6f, 0.8f));
		const FQuat RestQuat = RootXform.TransformRotation(FRotator(90.0f, 12.0f, 0.0f).Quaternion());
		const FVector TargetWorld = bBlkActiveMove
			? (BlackTargetWorldPos + (bBlackProbeInContact ? FVector::ZeroVector : FVector(0.0f, 0.0f, 1.4f)))
			: RestWorld;
		const FQuat TargetQuat = bBlkActiveMove
			? FQuat::FindBetweenNormals(FVector::UpVector, BlkUpDir)
			: RestQuat;

		BlackProbeRoot->SetWorldLocation(FMath::VInterpTo(BlackProbeRoot->GetComponentLocation(), TargetWorld, DeltaTime, 36.0f));
		BlackProbeRoot->SetWorldRotation(FMath::QInterpTo(BlackProbeRoot->GetComponentQuat(), TargetQuat, DeltaTime, 28.0f));
	}

	// Update flexible catenary lead wires every tick
	const FVector RedJackWorld = MeterTiltPivot->GetComponentTransform().TransformPosition(FVector(2.57f, 6.81f, 4.05f));
	const FVector BlkJackWorld = MeterTiltPivot->GetComponentTransform().TransformPosition(FVector(0.0f, 6.81f, 4.05f));
	if (RedProbeRoot)
	{
		const FVector RedTailWorld = RedProbeRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 15.0f));
		UpdateWireArc(RedWireSegments, RedJackWorld, RedTailWorld, 4.5f);
	}
	if (BlackProbeRoot)
	{
		const FVector BlkTailWorld = BlackProbeRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 15.0f));
		UpdateWireArc(BlackWireSegments, BlkJackWorld, BlkTailWorld, -4.0f);
	}

	UpdateBeepAudio();
}

void AMultimeterActor::UpdateWireArc(TArray<TObjectPtr<UStaticMeshComponent>>& Segments, const FVector& StartWorld, const FVector& EndWorld, float BowSide)
{
	if (Segments.Num() == 0)
	{
		return;
	}
	const FVector Mid = (StartWorld + EndWorld) * 0.5f + FVector(BowSide, 5.5f, 8.5f);
	auto EvalBezier = [&](float T) -> FVector
	{
		const float U = 1.0f - T;
		return (U * U * StartWorld) + (2.0f * U * T * Mid) + (T * T * EndWorld);
	};

	const int32 N = Segments.Num();
	for (int32 i = 0; i < N; ++i)
	{
		UStaticMeshComponent* Seg = Segments[i];
		if (!Seg) continue;
		const FVector A = EvalBezier(static_cast<float>(i) / static_cast<float>(N));
		const FVector B = EvalBezier(static_cast<float>(i + 1) / static_cast<float>(N));
		const FVector Delta = B - A;
		const float Len = FMath::Max(Delta.Size(), 0.05f);
		Seg->SetWorldLocation((A + B) * 0.5f);
		Seg->SetWorldRotation(FRotationMatrix::MakeFromZ(Delta.GetSafeNormal()).Rotator());
		Seg->SetWorldScale3D(FVector(0.0038f, 0.0038f, Len / 100.0f));
	}
}

void AMultimeterActor::SetToolActive(bool bActive, AMotherboardActor* Board, bool bAutoClipBlackToGround)
{
	bIsToolActive = bActive;
	if (Board)
	{
		CachedBoard = Board;
		if (bActive && bAutoClipBlackToGround && !bBlackProbePlaced && !bHasBlackWorldTarget)
		{
			ClipBlackProbeToGround(Board);
		}
	}
	if (!bActive && BeepAudioComponent && BeepAudioComponent->IsPlaying())
	{
		BeepAudioComponent->Stop();
	}
	UpdateLCDVisuals();
}

void AMultimeterActor::SetMultimeterMode(EMultimeterMode NewMode)
{
	CurrentMode = NewMode;
	if (CachedBoard.IsValid())
	{
		EvaluateMeasurement(CachedBoard.Get());
	}
	else
	{
		UpdateLCDVisuals();
	}
}

void AMultimeterActor::CycleMultimeterMode()
{
	switch (CurrentMode)
	{
	case EMultimeterMode::DCVolts:
		SetMultimeterMode(EMultimeterMode::ACVolts);
		break;
	case EMultimeterMode::ACVolts:
		SetMultimeterMode(EMultimeterMode::Resistance);
		break;
	case EMultimeterMode::Resistance:
		SetMultimeterMode(EMultimeterMode::Continuity);
		break;
	case EMultimeterMode::Continuity:
		SetMultimeterMode(EMultimeterMode::Diode);
		break;
	case EMultimeterMode::Diode:
		SetMultimeterMode(EMultimeterMode::Capacitance);
		break;
	case EMultimeterMode::Capacitance:
		SetMultimeterMode(EMultimeterMode::Frequency);
		break;
	case EMultimeterMode::Frequency:
	default:
		SetMultimeterMode(EMultimeterMode::DCVolts);
		break;
	}
}

void AMultimeterActor::SetActiveLead(EMultimeterActiveLead Lead)
{
	ActiveLead = Lead;
}

void AMultimeterActor::SwapActiveLead()
{
	ActiveLead = (ActiveLead == EMultimeterActiveLead::Red)
		? EMultimeterActiveLead::Black
		: EMultimeterActiveLead::Red;
}

void AMultimeterActor::SetBlackProbeTarget(FName NetName, FName Designator, const FVector& WorldPos, bool bInContact, EProbeContactKind ContactKind, const FString& SurfaceLabel)
{
	if (ContactKind == EProbeContactKind::ComponentPin && NetName.IsNone())
	{
		ContactKind = bInContact ? EProbeContactKind::SolderMask : EProbeContactKind::None;
	}
	BlackNetName = NetName;
	BlackDesignator = Designator;
	BlackTargetWorldPos = WorldPos;
	bBlackProbePlaced = bInContact || !NetName.IsNone();
	bBlackProbeInContact = bInContact;
	bHasBlackWorldTarget = true;
	BlackContactKind = ContactKind;
	BlackSurfaceLabel = SurfaceLabel;
	if (CachedBoard.IsValid())
	{
		EvaluateMeasurement(CachedBoard.Get());
	}
}

void AMultimeterActor::SetRedProbeTarget(FName NetName, FName Designator, const FVector& WorldPos, bool bInContact, EProbeContactKind ContactKind, const FString& SurfaceLabel)
{
	if (ContactKind == EProbeContactKind::ComponentPin && NetName.IsNone())
	{
		ContactKind = bInContact ? EProbeContactKind::SolderMask : EProbeContactKind::None;
	}
	RedNetName = NetName;
	RedDesignator = Designator;
	RedTargetWorldPos = WorldPos;
	bRedProbePlaced = bInContact || !NetName.IsNone();
	bRedProbeInContact = bInContact;
	bHasRedWorldTarget = true;
	RedContactKind = ContactKind;
	RedSurfaceLabel = SurfaceLabel;
	if (CachedBoard.IsValid())
	{
		EvaluateMeasurement(CachedBoard.Get());
	}
}

bool AMultimeterActor::ClipBlackProbeToGround(AMotherboardActor* Board)
{
	if (!Board)
	{
		return false;
	}
	CachedBoard = Board;
	const FMotherboardInfo Info = Board->GetActiveBoardInfo();
	FVector PadLoc = FVector::ZeroVector;
	if (Info.Profile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		if (Board->GetPadWorldLocation(TEXT("TP_GND.1"), PadLoc))
		{
			SetBlackProbeTarget(TEXT("GND"), TEXT("TP_GND.1"), PadLoc, true, EProbeContactKind::ComponentPin, TEXT("GND Test Pad"));
			return true;
		}
		if (Board->GetPadWorldLocation(TEXT("J_ATX24.3"), PadLoc))
		{
			SetBlackProbeTarget(TEXT("GND"), TEXT("J_ATX24.3"), PadLoc, true, EProbeContactKind::ComponentPin, TEXT("ATX GND Pin"));
			return true;
		}
		if (Board->GetPadWorldLocation(TEXT("PC14.2"), PadLoc))
		{
			SetBlackProbeTarget(TEXT("GND"), TEXT("PC14.2"), PadLoc, true, EProbeContactKind::ComponentPin, TEXT("PC14 GND Pad"));
			return true;
		}
		return false;
	}

	if (Board->GetPadWorldLocation(TEXT("P3.6"), PadLoc) || Board->GetPadWorldLocation(TEXT("C1.2"), PadLoc))
	{
		SetBlackProbeTarget(TEXT("/GND"), TEXT("P3.6"), PadLoc, true, EProbeContactKind::ComponentPin, TEXT("Ground Pad"));
		return true;
	}
	return false;
}

void AMultimeterActor::ResetForBoardSwitch(AMotherboardActor* NewBoard)
{
	CachedBoard = NewBoard;
	Checklist.Reset();

	bRedProbePlaced = false;
	bRedProbeInContact = false;
	bHasRedWorldTarget = false;
	RedNetName = NAME_None;
	RedDesignator = NAME_None;
	RedContactKind = EProbeContactKind::None;
	RedSurfaceLabel.Empty();

	bBlackProbePlaced = false;
	bBlackProbeInContact = false;
	bHasBlackWorldTarget = false;
	BlackNetName = NAME_None;
	BlackDesignator = NAME_None;
	BlackContactKind = EProbeContactKind::None;
	BlackSurfaceLabel.Empty();

	if (bIsToolActive && NewBoard)
	{
		ClipBlackProbeToGround(NewBoard);
	}

	EvaluateMeasurement(NewBoard);
	UpdateLCDVisuals();
}

FMultimeterReading AMultimeterActor::EvaluateMeasurement(AMotherboardActor* Board)
{
	FMultimeterReading R;
	R.Mode = CurrentMode;
	R.RedNet = RedNetName;
	R.BlackNet = BlackNetName;
	R.RedTargetDesignator = RedDesignator;
	R.BlackTargetDesignator = BlackDesignator;
	R.RedContactKind = RedContactKind;
	R.BlackContactKind = BlackContactKind;
	R.RedSurfaceLabel = RedSurfaceLabel;
	R.BlackSurfaceLabel = BlackSurfaceLabel;

	auto OpenDisplayForMode = [](EMultimeterMode Mode) -> FString
	{
		if (Mode == EMultimeterMode::DCVolts || Mode == EMultimeterMode::ACVolts) return TEXT("0.00 V");
		if (Mode == EMultimeterMode::Frequency) return TEXT("0.0 Hz");
		return TEXT("OL");
	};

	const bool bIsVoltOrFreq = (CurrentMode == EMultimeterMode::DCVolts || CurrentMode == EMultimeterMode::ACVolts || CurrentMode == EMultimeterMode::Frequency);

	UCircuitGraphComponent* Graph = Board ? Board->CircuitGraph.Get() : nullptr;
	if (!Graph || !bBlackProbePlaced || !bBlackProbeInContact || !bRedProbeInContact)
	{
		R.bValid = false;
		R.bOpenLoop = !bIsVoltOrFreq;
		R.FormattedDisplay = OpenDisplayForMode(CurrentMode);
		R.DiagnosticHint = !bBlackProbePlaced ? TEXT("PLACE COM LEAD [X / C / G]") : TEXT("TOUCH BOTH LEADS TO BOARD");
		CurrentReading = R;
		UpdateLCDVisuals();
		return R;
	}

	// Both leads touch the board, but at least one is on an insulated or NC surface
	if (RedNetName.IsNone() || BlackNetName.IsNone())
	{
		R.bValid = false;
		R.bOpenLoop = !bIsVoltOrFreq;
		R.bContinuityBeep = false;
		R.NumericValue = bIsVoltOrFreq ? 0.0f : 1.0e9f;
		R.FormattedDisplay = OpenDisplayForMode(CurrentMode);

		EProbeContactKind OpenKind = EProbeContactKind::None;
		if (RedNetName.IsNone() && BlackNetName.IsNone())
		{
			OpenKind = (ActiveLead == EMultimeterActiveLead::Black) ? BlackContactKind : RedContactKind;
		}
		else
		{
			OpenKind = RedNetName.IsNone() ? RedContactKind : BlackContactKind;
		}

		switch (OpenKind)
		{
		case EProbeContactKind::CopperTrace:
			R.DiagnosticHint = TEXT("SOLDER MASK OVER TRACE — INSULATED");
			break;
		case EProbeContactKind::SolderMask:
			R.DiagnosticHint = TEXT("PCB SOLDER MASK — INSULATED (OPEN)");
			break;
		case EProbeContactKind::InsulatedBody:
			R.DiagnosticHint = TEXT("INSULATED BODY — PROBE PIN/LEAD");
			break;
		case EProbeContactKind::NoConnectPin:
			R.DiagnosticHint = TEXT("NC / FLOATING PIN — OPEN CIRCUIT");
			break;
		default:
			R.DiagnosticHint = TEXT("NO ELECTRICAL CONTACT (OPEN)");
			break;
		}

		CurrentReading = R;
		UpdateLCDVisuals();
		return R;
	}

	R.bValid = true;
	const bool bPowered = Graph->IsBoardPowered();
	const bool bIsASUS = (Graph->GetActiveBoardProfile() == EMotherboardProfile::ASUS_ROG_Z790);
	const FName GndNet = Graph->GetGroundNetName();

	if (CurrentMode == EMultimeterMode::DCVolts)
	{
		const float Volts = Graph->MeasureVoltageBetweenNets(RedNetName, BlackNetName);
		R.NumericValue = Volts;
		R.FormattedDisplay = FString::Printf(TEXT("%.2f V"), Volts);

		if (bIsASUS)
		{
			if (RedNetName == BlackNetName)
			{
				R.DiagnosticHint = FString::Printf(TEXT("SAME NET (%s)"), *RedNetName.ToString());
			}
			else if (RedNetName == TEXT("VBAT_3V") && BlackNetName == GndNet)
			{
				R.DiagnosticHint = Volts > 2.6f ? TEXT("CR2032 CMOS OK (ALWAYS LIVE)") : TEXT("LOW CMOS BATTERY");
			}
			else if (!bPowered)
			{
				R.DiagnosticHint = TEXT("ATX PSU STANDBY [P]");
			}
			else if (RedNetName == TEXT("+12V_ATX") && BlackNetName == GndNet && Volts > 11.0f)
			{
				R.DiagnosticHint = TEXT("+12V ATX RAIL OK");
				Checklist.bChecked12VInput = true;
			}
			else if (RedNetName == TEXT("+3V3_MAIN") && BlackNetName == GndNet && Volts < 0.5f)
			{
				R.DiagnosticHint = Graph->IsNetShortedToGround(TEXT("+3V3_MAIN")) ? TEXT("+3V3_MAIN SHORTED TO GND!") : TEXT("+3V3_MAIN RAIL DEAD");
				Checklist.bChecked3V3Collapse = true;
			}
			else if (RedNetName == TEXT("+3V3_MAIN") && BlackNetName == GndNet && FMath::Abs(Volts - 3.31f) < 0.25f)
			{
				R.DiagnosticHint = TEXT("+3.3V MAIN RAIL OK");
			}
			else if (RedNetName == TEXT("VCORE") && BlackNetName == GndNet)
			{
				R.DiagnosticHint = Volts > 0.8f ? TEXT("CPU VCORE 12-PH OK") : TEXT("VCORE OFF (NO PWR_OK)");
			}
			else
			{
				const FString SigDesc = Graph->GetNetSignalDescription(RedNetName);
				R.DiagnosticHint = SigDesc.IsEmpty()
					? FString::Printf(TEXT("%s -> %s"), *RedNetName.ToString(), *BlackNetName.ToString())
					: SigDesc;
			}
		}
		else if (!bPowered)
		{
			R.DiagnosticHint = TEXT("BOARD POWER OFF [P]");
		}
		else if (RedNetName == BlackNetName)
		{
			R.DiagnosticHint = FString::Printf(TEXT("SAME NET (%s)"), *RedNetName.ToString());
		}
		else if (RedNetName == TEXT("/+9V") && BlackNetName == GndNet && Volts > 7.5f)
		{
			R.DiagnosticHint = TEXT("+9V INPUT OK");
			Checklist.bChecked9VInput = true;
		}
		else if (RedNetName == TEXT("/VCC") && BlackNetName == GndNet && Volts < 0.5f)
		{
			R.DiagnosticHint = Graph->IsNetShortedToGround(TEXT("/VCC")) ? TEXT("/VCC SHORTED TO /GND!") : TEXT("/VCC RAIL DEAD");
			Checklist.bChecked5VCollapse = true;
		}
		else if (RedNetName == TEXT("/VCC") && BlackNetName == GndNet && FMath::Abs(Volts - 5.0f) < 0.4f)
		{
			R.DiagnosticHint = TEXT("7805 +5V RAIL OK");
		}
		else if (RedNetName == TEXT("/VIDEO") && BlackNetName == GndNet)
		{
			R.DiagnosticHint = Volts > 0.5f ? TEXT("COMPOSITE VIDEO BIAS OK") : TEXT("NO VIDEO BIAS");
		}
		else if (RedNetName == TEXT("/SYSTEM-CLK") && BlackNetName == GndNet)
		{
			R.DiagnosticHint = Volts > 1.0f ? TEXT("21.477MHz CLK OK") : TEXT("CLK DEAD");
		}
		else
		{
			const FString SigDesc = Graph->GetNetSignalDescription(RedNetName);
			R.DiagnosticHint = SigDesc.IsEmpty()
				? FString::Printf(TEXT("%s -> %s"), *RedNetName.ToString(), *BlackNetName.ToString())
				: SigDesc;
		}
	}
	else if (CurrentMode == EMultimeterMode::ACVolts)
	{
		const float ACV = Graph->MeasureACVoltageBetweenNets(RedNetName, BlackNetName);
		R.NumericValue = ACV;
		R.FormattedDisplay = FString::Printf(TEXT("%.2f V AC"), ACV);
		if (!bPowered)
		{
			R.DiagnosticHint = TEXT("BOARD POWER OFF [P]");
		}
		else if (ACV > 0.01f)
		{
			const FString SigDesc = Graph->GetNetSignalDescription(RedNetName);
			R.DiagnosticHint = SigDesc.IsEmpty() ? Graph->GetNetSignalDescription(BlackNetName) : SigDesc;
			if (R.DiagnosticHint.IsEmpty()) R.DiagnosticHint = TEXT("AC SIGNAL PRESENT");
		}
		else
		{
			R.DiagnosticHint = TEXT("DC ONLY (0V AC)");
		}
	}
	else if (CurrentMode == EMultimeterMode::Frequency)
	{
		const float FreqHz = Graph->MeasureFrequencyBetweenNets(RedNetName, BlackNetName);
		R.NumericValue = FreqHz;
		if (FreqHz >= 1.0e6f)
		{
			R.FormattedDisplay = FString::Printf(TEXT("%.3f MHz"), FreqHz / 1.0e6f);
		}
		else if (FreqHz >= 1.0e3f)
		{
			R.FormattedDisplay = FString::Printf(TEXT("%.2f kHz"), FreqHz / 1.0e3f);
		}
		else if (FreqHz > 0.0f)
		{
			R.FormattedDisplay = FString::Printf(TEXT("%.1f Hz"), FreqHz);
		}
		else
		{
			R.FormattedDisplay = TEXT("0.0 Hz");
		}

		if (!bPowered)
		{
			R.DiagnosticHint = TEXT("BOARD POWER OFF [P]");
		}
		else if (FreqHz > 0.0f)
		{
			const FString SigDesc = Graph->GetNetSignalDescription(RedNetName);
			R.DiagnosticHint = SigDesc.IsEmpty() ? Graph->GetNetSignalDescription(BlackNetName) : SigDesc;
			if (R.DiagnosticHint.IsEmpty()) R.DiagnosticHint = TEXT("ACTIVE OSCILLATION");
		}
		else
		{
			R.DiagnosticHint = TEXT("NO AC SIGNAL (DC)");
		}
	}
	else if (CurrentMode == EMultimeterMode::Diode)
	{
		const float LiveV = bPowered ? FMath::Abs(Graph->MeasureVoltageBetweenNets(RedNetName, BlackNetName)) : 0.0f;
		if (bPowered && LiveV > 0.5f)
		{
			R.bPoweredWarning = true;
			R.bOpenLoop = true;
			R.FormattedDisplay = TEXT("ERR: PWR");
			R.DiagnosticHint = TEXT("POWER OFF [P] FOR DIODE!");
		}
		else
		{
			const float Vf = Graph->MeasureDiodeDropBetweenNets(RedNetName, BlackNetName);
			if (Vf < 0.0f)
			{
				R.bOpenLoop = true;
				R.NumericValue = 1.0e9f;
				R.FormattedDisplay = TEXT("OL");
				R.DiagnosticHint = TEXT("REVERSE BIASED / OPEN");
			}
			else if (Vf < 0.05f)
			{
				R.NumericValue = Vf;
				R.bContinuityBeep = true;
				R.FormattedDisplay = FString::Printf(TEXT("%.3f V"), Vf);
				R.DiagnosticHint = TEXT("DEAD SHORT [BEEP]");
			}
			else
			{
				R.NumericValue = Vf;
				R.FormattedDisplay = FString::Printf(TEXT("%.3f V"), Vf);
				R.DiagnosticHint = (Vf >= 0.45f && Vf <= 0.85f) ? TEXT("SI JUNCTION OK") : TEXT("FORWARD PATH");
			}
		}
	}
	else if (CurrentMode == EMultimeterMode::Capacitance)
	{
		const float LiveV = bPowered ? FMath::Abs(Graph->MeasureVoltageBetweenNets(RedNetName, BlackNetName)) : 0.0f;
		if (bPowered && LiveV > 0.5f)
		{
			R.bPoweredWarning = true;
			R.bOpenLoop = true;
			R.FormattedDisplay = TEXT("ERR: PWR");
			R.DiagnosticHint = TEXT("POWER OFF [P] FOR CAP!");
		}
		else
		{
			const float CapF = Graph->MeasureCapacitanceBetweenNets(RedNetName, BlackNetName);
			if (CapF < 0.0f)
			{
				R.bOpenLoop = true;
				R.NumericValue = 0.0f;
				R.FormattedDisplay = TEXT("OL");
				R.DiagnosticHint = (Graph->MeasureResistanceBetweenNets(RedNetName, BlackNetName) < 20.0f)
					? TEXT("RAIL SHORTED — CANNOT MEASURE")
					: TEXT("NO CAPACITANCE");
			}
			else
			{
				R.NumericValue = CapF;
				if (CapF >= 1.0e-6f)
				{
					R.FormattedDisplay = FString::Printf(TEXT("%.2f uF"), CapF * 1.0e6f);
				}
				else if (CapF >= 1.0e-9f)
				{
					R.FormattedDisplay = FString::Printf(TEXT("%.2f nF"), CapF * 1.0e9f);
				}
				else
				{
					R.FormattedDisplay = FString::Printf(TEXT("%.1f pF"), CapF * 1.0e12f);
				}
				R.DiagnosticHint = TEXT("IN-CIRCUIT CAPACITANCE");
			}
		}
	}
	else
	{
		const float LiveV = bPowered ? FMath::Abs(Graph->MeasureVoltageBetweenNets(RedNetName, BlackNetName)) : 0.0f;
		if (bPowered && LiveV > 0.5f)
		{
			R.bPoweredWarning = true;
			R.bOpenLoop = true;
			R.bContinuityBeep = false;
			R.NumericValue = 1.0e9f;
			R.FormattedDisplay = TEXT("ERR: PWR");
			R.DiagnosticHint = TEXT("POWER OFF [P] FOR OHMS!");
		}
		else
		{
			R.bPoweredWarning = bPowered;
			const float Ohms = Graph->MeasureResistanceBetweenNets(RedNetName, BlackNetName);
			R.NumericValue = Ohms;
			R.bOpenLoop = (Ohms >= 1e6f);
			R.bContinuityBeep = (CurrentMode == EMultimeterMode::Continuity) && Graph->TestContinuityBetweenNets(RedNetName, BlackNetName, 50.0f);

			if (R.bOpenLoop)
			{
				R.FormattedDisplay = TEXT("OL");
				R.DiagnosticHint = bPowered ? TEXT("WARN: POWER ON!") : TEXT("OPEN CIRCUIT");
			}
			else if (Ohms >= 1000.0f)
			{
				R.FormattedDisplay = FString::Printf(TEXT("%.2f k"), Ohms / 1000.0f);
				R.DiagnosticHint = bPowered ? TEXT("WARN: POWER ON!") : TEXT("RESISTIVE PATH");
			}
			else
			{
				R.FormattedDisplay = FString::Printf(TEXT("%.2f OHM"), Ohms);
				if (R.bContinuityBeep)
				{
					if (RedNetName == BlackNetName)
					{
						R.DiagnosticHint = bPowered ? TEXT("BEEP / POWER ON!") : TEXT("CONTINUITY — SAME NET");
					}
					else
					{
						R.DiagnosticHint = bPowered ? TEXT("BEEP / POWER ON!") : TEXT("SHORT [BEEP]");
					}
				}
				else
				{
					R.DiagnosticHint = bPowered ? TEXT("WARN: POWER ON!") : TEXT("LOW RESISTANCE");
				}
			}

			if (bIsASUS)
			{
				const bool bTargetIsPC14Short =
					((RedDesignator == TEXT("PC14") || RedNetName == TEXT("+3V3_MAIN")) && BlackNetName == GndNet) ||
					((BlackDesignator == TEXT("PC14") || BlackNetName == TEXT("+3V3_MAIN")) && RedNetName == GndNet);
				if (bTargetIsPC14Short && Ohms < 5.0f)
				{
					Checklist.bConfirmedPC14Short = true;
				}
			}
			else
			{
				const bool bTargetIsC1Short =
					((RedDesignator == TEXT("C1") || RedNetName == TEXT("/VCC")) && BlackNetName == GndNet) ||
					((BlackDesignator == TEXT("C1") || BlackNetName == TEXT("/VCC")) && RedNetName == GndNet);
				if (bTargetIsC1Short && Ohms < 5.0f)
				{
					Checklist.bConfirmedC1Short = true;
				}
			}
		}
	}

	// Dynamic checklist tracking for any active randomly-generated problem
	if (Graph)
	{
		const FBoardProblem& ActiveProb = Graph->GetActiveProblem();
		if (ActiveProb.IsValid())
		{
			auto MatchesRefOrPin = [](FName Target, FName Ref) -> bool
			{
				if (Target.IsNone() || Ref.IsNone()) return false;
				if (Target == Ref) return true;
				const FString TStr = Target.ToString();
				return TStr.StartsWith(Ref.ToString() + TEXT("."));
			};

			const bool bRefHit = (!ActiveProb.ReferenceNet.IsNone())
				&& ((RedNetName == ActiveProb.ReferenceNet && BlackNetName == GndNet)
					|| (BlackNetName == ActiveProb.ReferenceNet && RedNetName == GndNet));
			const bool bStdRefHit = ((RedNetName == TEXT("/+9V") || RedNetName == TEXT("+12V_ATX") || RedNetName == TEXT("+5V_SB") || RedNetName == TEXT("VBAT_3V")) && BlackNetName == GndNet);
			if (CurrentMode == EMultimeterMode::DCVolts && (bRefHit || bStdRefHit))
			{
				Checklist.bCheckedReferenceRail = true;
			}

			if (!ActiveProb.AffectedNet.IsNone() && (RedNetName == ActiveProb.AffectedNet || BlackNetName == ActiveProb.AffectedNet))
			{
				Checklist.bDetectedFaultSymptom = true;
			}

			if (MatchesRefOrPin(RedDesignator, ActiveProb.FaultDesignator) || MatchesRefOrPin(BlackDesignator, ActiveProb.FaultDesignator))
			{
				Checklist.bConfirmedFaultComponent = true;
			}
		}
	}

	CurrentReading = R;
	UpdateLCDVisuals();
	return R;
}

FString AMultimeterActor::GetModeDisplayString() const
{
	switch (CurrentMode)
	{
	case EMultimeterMode::ACVolts:
		return TEXT("AC VOLTS (Vrms)");
	case EMultimeterMode::Resistance:
		return TEXT("RESISTANCE (OHM)");
	case EMultimeterMode::Continuity:
		return TEXT("CONTINUITY (BEEP)");
	case EMultimeterMode::Diode:
		return TEXT("DIODE TEST (Vf)");
	case EMultimeterMode::Capacitance:
		return TEXT("CAPACITANCE (F)");
	case EMultimeterMode::Frequency:
		return TEXT("FREQUENCY (Hz)");
	case EMultimeterMode::DCVolts:
	default:
		return TEXT("DC VOLTS (V)");
	}
}

FVector2D AMultimeterActor::ClampLeanXY(const FVector2D& LeanXY)
{
	const float MaxLean = FMath::Sin(FMath::DegreesToRadians(MaxProbeTiltDeg));
	const float LenSq = LeanXY.SizeSquared();
	if (LenSq > MaxLean * MaxLean)
	{
		return LeanXY.GetSafeNormal() * MaxLean;
	}
	return LeanXY;
}

FVector AMultimeterActor::LeanXYToUpDir(const FVector2D& LeanXY)
{
	const FVector2D Clamped = ClampLeanXY(LeanXY);
	const float Z = FMath::Sqrt(FMath::Max(0.0f, 1.0f - Clamped.SizeSquared()));
	return FVector(Clamped.X, Clamped.Y, Z).GetSafeNormal();
}

FVector AMultimeterActor::ComputeProbeUpDir(EMultimeterActiveLead Lead, bool bRedActiveMove, bool bBlkActiveMove) const
{
	const bool bIsRed = (Lead == EMultimeterActiveLead::Red);
	const bool bCustom = bIsRed ? bRedCustomAngle : bBlackCustomAngle;
	FVector UpDir = LeanXYToUpDir(bIsRed ? RedProbeLeanXY : BlackProbeLeanXY);

	if (!bCustom && bRedActiveMove && bBlkActiveMove)
	{
		const FVector DeltaXY(RedTargetWorldPos.X - BlackTargetWorldPos.X, RedTargetWorldPos.Y - BlackTargetWorldPos.Y, 0.0f);
		const float DistXY = DeltaXY.Size();
		if (DistXY < 5.0f)
		{
			const FVector SepDir = (DistXY > 0.05f) ? (DeltaXY / DistXY) : FVector(1.0f, 0.0f, 0.0f);
			const float Bias = FMath::Lerp(0.45f, 0.0f, DistXY / 5.0f);
			UpDir += bIsRed ? (SepDir * Bias) : (-SepDir * Bias);
			UpDir = UpDir.GetSafeNormal();
		}
	}
	return UpDir;
}

void AMultimeterActor::ReturnProbeToRest(EMultimeterActiveLead Lead)
{
	if (Lead == EMultimeterActiveLead::Red)
	{
		bRedProbePlaced = false;
		bRedProbeInContact = false;
		bHasRedWorldTarget = false;
		RedNetName = NAME_None;
		RedDesignator = NAME_None;
		RedContactKind = EProbeContactKind::None;
		RedSurfaceLabel.Empty();
	}
	else
	{
		bBlackProbePlaced = false;
		bBlackProbeInContact = false;
		bHasBlackWorldTarget = false;
		BlackNetName = NAME_None;
		BlackDesignator = NAME_None;
		BlackContactKind = EProbeContactKind::None;
		BlackSurfaceLabel.Empty();
	}

	if (CachedBoard.IsValid())
	{
		EvaluateMeasurement(CachedBoard.Get());
	}
}

void AMultimeterActor::AdjustProbeAngleWorldDelta(EMultimeterActiveLead Lead, const FVector2D& DeltaLeanXY)
{
	const bool bIsRed = (Lead == EMultimeterActiveLead::Red);
	FVector2D& LeanXY = bIsRed ? RedProbeLeanXY : BlackProbeLeanXY;
	bool& bCustom = bIsRed ? bRedCustomAngle : bBlackCustomAngle;

	if (!bCustom)
	{
		const FVector CurrentUp = GetProbeUpDirection(Lead);
		LeanXY = ClampLeanXY(FVector2D(CurrentUp.X, CurrentUp.Y));
		bCustom = true;
	}

	LeanXY = ClampLeanXY(LeanXY + DeltaLeanXY);
}

void AMultimeterActor::ResetProbeAngle(EMultimeterActiveLead Lead)
{
	if (Lead == EMultimeterActiveLead::Red)
	{
		RedProbeLeanXY = GetDefaultRedLeanXY();
		bRedCustomAngle = false;
	}
	else
	{
		BlackProbeLeanXY = GetDefaultBlackLeanXY();
		bBlackCustomAngle = false;
	}
}

FVector AMultimeterActor::GetProbeUpDirection(EMultimeterActiveLead Lead) const
{
	const bool bRedActiveMove = bIsToolActive && (bRedProbePlaced || (ActiveLead == EMultimeterActiveLead::Red && bHasRedWorldTarget));
	const bool bBlkActiveMove = bIsToolActive && (bBlackProbePlaced || (ActiveLead == EMultimeterActiveLead::Black && bHasBlackWorldTarget));
	return ComputeProbeUpDir(Lead, bRedActiveMove, bBlkActiveMove);
}

float AMultimeterActor::GetProbeTiltDegrees(EMultimeterActiveLead Lead) const
{
	const FVector UpDir = GetProbeUpDirection(Lead);
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(UpDir.Z, -1.0f, 1.0f)));
}

bool AMultimeterActor::IsProbeInContact(EMultimeterActiveLead Lead) const
{
	return (Lead == EMultimeterActiveLead::Red) ? bRedProbeInContact : bBlackProbeInContact;
}

void AMultimeterActor::SetHoveredProbe(bool bHovered, EMultimeterActiveLead Lead)
{
	const bool bRed = bHovered && (Lead == EMultimeterActiveLead::Red);
	const bool bBlk = bHovered && (Lead == EMultimeterActiveLead::Black);

	if (bRed != bLastRedHovered)
	{
		bLastRedHovered = bRed;
		if (RedProbeRubberMID)
		{
			RedProbeRubberMID->SetVectorParameterValue(
				TEXT("EmissiveColor"),
				bRed ? FLinearColor(0.55f, 0.08f, 0.02f, 1.0f) : FLinearColor::Black);
		}
	}

	if (bBlk != bLastBlackHovered)
	{
		bLastBlackHovered = bBlk;
		if (BlackProbeRubberMID)
		{
			BlackProbeRubberMID->SetVectorParameterValue(
				TEXT("EmissiveColor"),
				bBlk ? FLinearColor(0.06f, 0.38f, 0.45f, 1.0f) : FLinearColor::Black);
		}
	}
}

bool AMultimeterActor::HitTestProbeRay(
	const FVector& RayOrigin,
	const FVector& RayDir,
	float MaxDistance,
	bool bIgnoreHeldLead,
	EMultimeterActiveLead HeldLead,
	EMultimeterActiveLead& OutHitLead) const
{
	const FVector Dir = RayDir.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		return false;
	}

	const float HandleRadius = bIgnoreHeldLead ? 0.85f : 1.05f;
	const float NeedleRadius = bIgnoreHeldLead ? 0.25f : 0.55f;
	const float MaxAllowedT = MaxDistance + 1.0f;

	float BestEntryT = TNumericLimits<float>::Max();
	bool bFoundHit = false;

	auto TestProbe = [&](USceneComponent* ProbeRoot, EMultimeterActiveLead Lead)
	{
		if (!ProbeRoot || (bIgnoreHeldLead && Lead == HeldLead))
		{
			return;
		}
		const FTransform XF = ProbeRoot->GetComponentTransform();
		const FVector Tip = XF.TransformPosition(FVector(0.0f, 0.0f, 0.0f));
		const FVector Collar = XF.TransformPosition(FVector(0.0f, 0.0f, 2.65f));
		const FVector Boot = XF.TransformPosition(FVector(0.0f, 0.0f, 15.25f));

		float EntryT = 0.0f;
		if (RaySegmentCapsuleHit(RayOrigin, Dir, Collar, Boot, HandleRadius, EntryT))
		{
			if (EntryT <= MaxAllowedT && EntryT < BestEntryT)
			{
				BestEntryT = EntryT;
				OutHitLead = Lead;
				bFoundHit = true;
			}
		}
		if (RaySegmentCapsuleHit(RayOrigin, Dir, Tip, Collar, NeedleRadius, EntryT))
		{
			if (EntryT <= MaxAllowedT && EntryT < BestEntryT)
			{
				BestEntryT = EntryT;
				OutHitLead = Lead;
				bFoundHit = true;
			}
		}
	};

	TestProbe(RedProbeRoot, EMultimeterActiveLead::Red);
	TestProbe(BlackProbeRoot, EMultimeterActiveLead::Black);
	return bFoundHit;
}

void AMultimeterActor::InitializeContinuityBeep()
{
	if (!GEngine || !GEngine->UseSound() || !BeepAudioComponent)
	{
		return;
	}

	constexpr int32 SampleRate = 22050;
	constexpr float FreqHz = 2400.0f;
	constexpr float ChunkSeconds = 0.25f;
	const int32 NumSamples = static_cast<int32>(SampleRate * ChunkSeconds);

	BeepPCMBuffer.SetNumUninitialized(NumSamples * sizeof(int16));
	int16* Samples = reinterpret_cast<int16*>(BeepPCMBuffer.GetData());
	for (int32 i = 0; i < NumSamples; ++i)
	{
		const float Phase = (2.0f * PI * FreqHz * static_cast<float>(i)) / static_cast<float>(SampleRate);
		Samples[i] = static_cast<int16>(FMath::Sin(Phase) * 8000.0f);
	}

	BeepSoundWave = NewObject<USoundWaveProcedural>(this);
	BeepSoundWave->SetSampleRate(SampleRate);
	BeepSoundWave->NumChannels = 1;
	BeepSoundWave->Duration = INDEFINITELY_LOOPING_DURATION;
	BeepSoundWave->bLooping = true;
	BeepSoundWave->SoundGroup = SOUNDGROUP_Effects;
	BeepAudioComponent->SetSound(BeepSoundWave);
}

void AMultimeterActor::UpdateBeepAudio()
{
	if (!GEngine || !GEngine->UseSound() || !BeepAudioComponent || !BeepSoundWave)
	{
		return;
	}
	const bool bShouldBeep = bIsToolActive && CurrentReading.bValid && CurrentReading.bContinuityBeep;
	if (bShouldBeep)
	{
		if (BeepSoundWave->GetAvailableAudioByteCount() < 4096 && BeepPCMBuffer.Num() > 0)
		{
			BeepSoundWave->QueueAudio(BeepPCMBuffer.GetData(), BeepPCMBuffer.Num());
		}
		if (!BeepAudioComponent->IsPlaying())
		{
			BeepAudioComponent->Play();
		}
	}
	else if (BeepAudioComponent->IsPlaying())
	{
		BeepAudioComponent->Stop();
	}
}

void AMultimeterActor::UpdateLCDVisuals()
{
	if (LCDValueText)
	{
		LCDValueText->SetText(FText::FromString(CurrentReading.FormattedDisplay));
		LCDValueText->SetTextRenderColor(CurrentReading.bContinuityBeep ? FColor(255, 65, 45, 255) : FColor(45, 255, 135, 255));
	}
	if (LCDModeText)
	{
		FString ModeStr = TEXT("V DC");
		switch (CurrentMode)
		{
		case EMultimeterMode::ACVolts: ModeStr = TEXT("V AC"); break;
		case EMultimeterMode::Resistance: ModeStr = TEXT("OHM"); break;
		case EMultimeterMode::Continuity: ModeStr = TEXT("CONT"); break;
		case EMultimeterMode::Diode: ModeStr = TEXT("DIODE"); break;
		case EMultimeterMode::Capacitance: ModeStr = TEXT("CAP"); break;
		case EMultimeterMode::Frequency: ModeStr = TEXT("FREQ"); break;
		default: ModeStr = TEXT("V DC"); break;
		}
		LCDModeText->SetText(FText::FromString(ModeStr));
	}
}

void AMultimeterActor::ApplyMeshesAndMaterials()
{
	UMaterialInterface* MatMatteRubber = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Tool_MatteRubber.MI_Tool_MatteRubber"));
	UMaterialInterface* MatBrass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Tool_Brass.MI_Tool_Brass"));
	UMaterialInterface* MatPolymerDark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Tool_PolymerDark.MI_Tool_PolymerDark"));
	UMaterialInterface* MatLEDAmber = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Tool_LEDAmber.MI_Tool_LEDAmber"));
	UMaterialInterface* MatStainless = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Tool_StainlessSteel.MI_Tool_StainlessSteel"));

	if (MeterBodyMesh)
	{
		MeterBodyMesh->SetStaticMesh(MeshDMMBody ? MeshDMMBody.Get() : FallbackCube.Get());
		AssignMatOrFallback(MeterBodyMesh, 0, FaceplateMaterial, FLinearColor(0.03f, 0.035f, 0.04f), 0.45f, 0.08f);
		AssignMatOrFallback(MeterBodyMesh, 1, MatMatteRubber ? MatMatteRubber : ChassisDarkMaterial.Get(), FLinearColor(0.022f, 0.024f, 0.028f), 0.78f, 0.0f);
		AssignMatOrFallback(MeterBodyMesh, 2, MatBrass ? MatBrass : MetalMaterial.Get(), FLinearColor(0.78f, 0.58f, 0.20f), 0.26f, 0.94f);
	}
	if (DialMesh)
	{
		DialMesh->SetStaticMesh(MeshDMMDial ? MeshDMMDial.Get() : FallbackCylinder.Get());
		AssignMatOrFallback(DialMesh, 0, MatPolymerDark ? MatPolymerDark : ChassisDarkMaterial.Get(), FLinearColor(0.030f, 0.034f, 0.040f), 0.48f, 0.04f);
		AssignMatOrFallback(DialMesh, 1, MatLEDAmber ? MatLEDAmber : AmberAccentMaterial.Get(), FLinearColor(0.95f, 0.44f, 0.04f), 0.18f, 0.0f, FLinearColor(2.4f, 0.75f, 0.05f));
	}
	if (RedProbeMesh)
	{
		RedProbeMesh->SetStaticMesh(MeshProbeHandle ? MeshProbeHandle.Get() : FallbackCylinder.Get());
		UMaterialInterface* RedBase = RedRubberMaterial ? RedRubberMaterial.Get() : FallbackBaseMaterial.Get();
		if (RedBase)
		{
			RedProbeRubberMID = RedProbeMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, RedBase);
			if (RedProbeRubberMID)
			{
				if (!RedRubberMaterial)
				{
					RedProbeRubberMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.75f, 0.04f, 0.03f));
					RedProbeRubberMID->SetScalarParameterValue(TEXT("Roughness"), 0.62f);
					RedProbeRubberMID->SetScalarParameterValue(TEXT("Metallic"), 0.0f);
				}
				RedProbeRubberMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor::Black);
			}
		}
		AssignMatOrFallback(RedProbeMesh, 1, MatStainless ? MatStainless : MetalMaterial.Get(), FLinearColor(0.66f, 0.69f, 0.74f), 0.24f, 0.96f);
	}
	if (BlackProbeMesh)
	{
		BlackProbeMesh->SetStaticMesh(MeshProbeHandle ? MeshProbeHandle.Get() : FallbackCylinder.Get());
		UMaterialInterface* BlackBase = BlackRubberMaterial ? BlackRubberMaterial.Get() : FallbackBaseMaterial.Get();
		if (BlackBase)
		{
			BlackProbeRubberMID = BlackProbeMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BlackBase);
			if (BlackProbeRubberMID)
			{
				if (!BlackRubberMaterial)
				{
					BlackProbeRubberMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.016f, 0.018f, 0.022f));
					BlackProbeRubberMID->SetScalarParameterValue(TEXT("Roughness"), 0.65f);
					BlackProbeRubberMID->SetScalarParameterValue(TEXT("Metallic"), 0.0f);
				}
				BlackProbeRubberMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor::Black);
			}
		}
		AssignMatOrFallback(BlackProbeMesh, 1, MatStainless ? MatStainless : MetalMaterial.Get(), FLinearColor(0.66f, 0.69f, 0.74f), 0.24f, 0.96f);
	}
	bLastRedHovered = false;
	bLastBlackHovered = false;
	for (UStaticMeshComponent* RW : RedWireSegments)
	{
		AssignMatOrFallback(RW, 0, RedRubberMaterial, FLinearColor(0.75f, 0.04f, 0.03f), 0.62f, 0.0f);
	}
	for (UStaticMeshComponent* BW : BlackWireSegments)
	{
		AssignMatOrFallback(BW, 0, BlackRubberMaterial, FLinearColor(0.016f, 0.018f, 0.022f), 0.65f, 0.0f);
	}
}

void AMultimeterActor::AssignMatOrFallback(UStaticMeshComponent* Comp, int32 Slot, UMaterialInterface* Assigned, const FLinearColor& Color, float Roughness, float Metallic, const FLinearColor& Emissive)
{
	if (!Comp)
	{
		return;
	}
	if (Assigned)
	{
		Comp->SetMaterial(Slot, Assigned);
		return;
	}
	if (FallbackBaseMaterial)
	{
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Comp->GetMaterial(Slot));
		if (!MID)
		{
			MID = Comp->CreateAndSetMaterialInstanceDynamicFromMaterial(Slot, FallbackBaseMaterial);
		}
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
			MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
			MID->SetVectorParameterValue(TEXT("EmissiveColor"), Emissive);
		}
	}
}
