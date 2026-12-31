// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/DesolderToolsActor.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

ADesolderToolsActor::ADesolderToolsActor()
{
	PrimaryActorTick.bCanEverTick = true;

	ToolsRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ToolsRoot"));
	ToolsRoot->SetMobility(EComponentMobility::Movable);
	SetRootComponent(ToolsRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	CubeMesh = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
	CylinderMesh = CylFinder.Succeeded() ? CylFinder.Object : nullptr;
	ConeMesh = ConeFinder.Succeeded() ? ConeFinder.Object : nullptr;
	SphereMesh = SphereFinder.Succeeded() ? SphereFinder.Object : nullptr;
	PlaneMesh = PlaneFinder.Succeeded() ? PlaneFinder.Object : nullptr;
	FallbackBaseMaterial = BasicMatFinder.Succeeded() ? BasicMatFinder.Object : nullptr;

	// --- Tool 3: Soldering Iron (tip origin at local 0,0,0; handle extends +Z) ---
	IronRoot = CreateDefaultSubobject<USceneComponent>(TEXT("IronRoot"));
	IronRoot->SetupAttachment(ToolsRoot);
	IronRoot->SetMobility(EComponentMobility::Movable);
	IronTipMesh = AddPart(IronRoot, TEXT("Iron_Tip"), ConeMesh, FVector(0.0f, 0.0f, 1.35f), FVector(0.42f, 0.42f, 2.7f), FRotator(180.0f, 0.0f, 0.0f));
	IronTipBeadMesh = AddPart(IronRoot, TEXT("Iron_TipBead"), SphereMesh, FVector(0.0f, 0.0f, 0.08f), FVector(0.14f, 0.14f, 0.14f), FRotator::ZeroRotator, false);
	if (IronTipBeadMesh) IronTipBeadMesh->SetVisibility(false);
	SolderWireFeedMesh = AddPart(IronRoot, TEXT("Iron_SolderWireFeed"), CylinderMesh, FVector::ZeroVector, FVector(0.08f, 0.08f, 4.2f), FRotator::ZeroRotator, false);
	if (SolderWireFeedMesh) SolderWireFeedMesh->SetVisibility(false);
	IronBarrelMesh = AddPart(IronRoot, TEXT("Iron_Barrel"), CylinderMesh, FVector(0.0f, 0.0f, 4.7f), FVector(0.68f, 0.68f, 4.5f));
	IronCollarMesh = AddPart(IronRoot, TEXT("Iron_Collar"), CylinderMesh, FVector(0.0f, 0.0f, 7.25f), FVector(1.55f, 1.55f, 0.85f), FRotator::ZeroRotator, false);
	IronHandleMesh = AddPart(IronRoot, TEXT("Iron_Handle"), CylinderMesh, FVector(0.0f, 0.0f, 12.2f), FVector(1.55f, 1.55f, 9.4f));

	constexpr int32 SmoothCordSegs = 12;
	for (int32 i = 0; i < SmoothCordSegs; ++i)
	{
		UStaticMeshComponent* Seg = AddPart(ToolsRoot, *FString::Printf(TEXT("IronCord_%d"), i), CylinderMesh, FVector::ZeroVector, FVector(0.38f, 0.38f, 2.0f), FRotator::ZeroRotator, false);
		IronCordSegments.Add(Seg);
	}

	// --- Tool 4: Hot Air Gun (nozzle face at local 0,0,0; body extends +Z) ---
	HotAirRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HotAirRoot"));
	HotAirRoot->SetupAttachment(ToolsRoot);
	HotAirRoot->SetMobility(EComponentMobility::Movable);
	HotAirNozzleMesh = AddPart(HotAirRoot, TEXT("HotAir_Nozzle"), CylinderMesh, FVector(0.0f, 0.0f, 1.8f), FVector(1.1f, 1.1f, 3.6f));
	HotAirHeaterCoreMesh = AddPart(HotAirRoot, TEXT("HotAir_HeaterCore"), CylinderMesh, FVector(0.0f, 0.0f, 0.25f), FVector(0.75f, 0.75f, 0.35f), FRotator::ZeroRotator, false);
	HotAirGripRingMesh = AddPart(HotAirRoot, TEXT("HotAir_GripRing"), CylinderMesh, FVector(0.0f, 0.0f, 4.1f), FVector(2.85f, 2.85f, 0.85f), FRotator::ZeroRotator, false);
	HotAirBodyMesh = AddPart(HotAirRoot, TEXT("HotAir_Body"), CylinderMesh, FVector(0.0f, 0.0f, 10.6f), FVector(3.1f, 3.1f, 12.4f));

	HotAirFootprintRing = AddPart(ToolsRoot, TEXT("HotAir_FootprintRing"), PlaneMesh ? PlaneMesh.Get() : CylinderMesh.Get(), FVector::ZeroVector, FVector(3.7f, 3.7f, 100.0f), FRotator::ZeroRotator, false);
	if (HotAirFootprintRing)
	{
		HotAirFootprintRing->SetTranslucentSortPriority(10);
		HotAirFootprintRing->SetVisibility(false);
	}

	for (int32 i = 0; i < SmoothCordSegs; ++i)
	{
		UStaticMeshComponent* Seg = AddPart(ToolsRoot, *FString::Printf(TEXT("HotAirHose_%d"), i), CylinderMesh, FVector::ZeroVector, FVector(0.78f, 0.78f, 2.0f), FRotator::ZeroRotator, false);
		HotAirHoseSegments.Add(Seg);
	}

	// --- Tool 5: Desoldering Pump (solder sucker) ---
	PumpRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PumpRoot"));
	PumpRoot->SetupAttachment(ToolsRoot);
	PumpRoot->SetMobility(EComponentMobility::Movable);
	PumpNozzleMesh = AddPart(PumpRoot, TEXT("Pump_Nozzle"), ConeMesh, FVector(0.0f, 0.0f, 1.3f), FVector(0.85f, 0.85f, 2.6f), FRotator(180.0f, 0.0f, 0.0f), false);
	PumpBarrelMesh = AddPart(PumpRoot, TEXT("Pump_Barrel"), CylinderMesh, FVector(0.0f, 0.0f, 7.6f), FVector(1.75f, 1.75f, 10.2f));
	PumpPlungerMesh = AddPart(PumpRoot, TEXT("Pump_Plunger"), CylinderMesh, FVector(0.0f, 0.0f, 13.4f), FVector(1.1f, 1.1f, 3.8f), FRotator::ZeroRotator, false);

	// --- Tool 6: Copper Desoldering Wick (braid + companion iron chisel) ---
	WickRoot = CreateDefaultSubobject<USceneComponent>(TEXT("WickRoot"));
	WickRoot->SetupAttachment(ToolsRoot);
	WickRoot->SetMobility(EComponentMobility::Movable);
	WickTipMesh = AddPart(WickRoot, TEXT("Wick_Tip"), CubeMesh, FVector(0.0f, 0.0f, 0.12f), FVector(0.45f, 1.25f, 0.14f), FRotator::ZeroRotator, false);
	WickRibbonMesh = AddPart(WickRoot, TEXT("Wick_Ribbon"), CubeMesh, FVector(0.0f, -2.4f, 0.65f), FVector(0.42f, 4.6f, 0.10f), FRotator(16.0f, 0.0f, 0.0f), false);
	WickSpoolMesh = AddPart(WickRoot, TEXT("Wick_Spool"), CylinderMesh, FVector(0.0f, -5.2f, 1.55f), FVector(3.8f, 3.8f, 1.1f), FRotator(0.0f, 0.0f, 90.0f));
	WickIronAssistMesh = AddPart(WickRoot, TEXT("Wick_IronAssist"), ConeMesh, FVector(0.0f, 1.2f, 3.1f), FVector(0.55f, 0.55f, 4.8f), FRotator(-158.0f, 0.0f, 0.0f), false);

	// --- Tool 7: Flux Syringe (amber rosin dispenser) ---
	FluxRoot = CreateDefaultSubobject<USceneComponent>(TEXT("FluxRoot"));
	FluxRoot->SetupAttachment(ToolsRoot);
	FluxRoot->SetMobility(EComponentMobility::Movable);
	FluxDropMesh = AddPart(FluxRoot, TEXT("Flux_Drop"), SphereMesh, FVector(0.0f, 0.0f, 0.06f), FVector(0.28f, 0.28f, 0.28f), FRotator::ZeroRotator, false);
	FluxNeedleMesh = AddPart(FluxRoot, TEXT("Flux_Needle"), CylinderMesh, FVector(0.0f, 0.0f, 1.0f), FVector(0.20f, 0.20f, 2.0f), FRotator::ZeroRotator, false);
	FluxBarrelMesh = AddPart(FluxRoot, TEXT("Flux_Barrel"), CylinderMesh, FVector(0.0f, 0.0f, 5.5f), FVector(1.08f, 1.08f, 7.2f), FRotator::ZeroRotator, false);
	FluxPlungerMesh = AddPart(FluxRoot, TEXT("Flux_Plunger"), CylinderMesh, FVector(0.0f, 0.0f, 10.6f), FVector(0.66f, 0.66f, 3.4f), FRotator::ZeroRotator, false);

	// --- Tool 8: Precision ESD Tweezers (matte-black twin angled blades) ---
	TweezersRoot = CreateDefaultSubobject<USceneComponent>(TEXT("TweezersRoot"));
	TweezersRoot->SetupAttachment(ToolsRoot);
	TweezersRoot->SetMobility(EComponentMobility::Movable);
	TweezerArmL = AddPart(TweezersRoot, TEXT("Tweezer_ArmL"), CubeMesh, FVector(-0.34f, 0.0f, 4.4f), FVector(0.26f, 0.28f, 9.2f), FRotator(0.0f, 0.0f, -3.5f), false);
	TweezerArmR = AddPart(TweezersRoot, TEXT("Tweezer_ArmR"), CubeMesh, FVector(0.34f, 0.0f, 4.4f), FVector(0.26f, 0.28f, 9.2f), FRotator(0.0f, 0.0f, 3.5f), false);

	// --- Procedural Audio Components ---
	SizzleAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("SizzleAudioComp"));
	SizzleAudioComp->SetupAttachment(ToolsRoot);
	SizzleAudioComp->bAutoActivate = false;
	SizzleAudioComp->SetVolumeMultiplier(0.24f);

	AirflowAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("AirflowAudioComp"));
	AirflowAudioComp->SetupAttachment(ToolsRoot);
	AirflowAudioComp->bAutoActivate = false;
	AirflowAudioComp->SetVolumeMultiplier(0.20f);

	OneShotAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("OneShotAudioComp"));
	OneShotAudioComp->SetupAttachment(ToolsRoot);
	OneShotAudioComp->bAutoActivate = false;
	OneShotAudioComp->SetVolumeMultiplier(0.38f);
}

UStaticMeshComponent* ADesolderToolsActor::AddPart(
	USceneComponent* Parent,
	FName PartName,
	UStaticMesh* Mesh,
	const FVector& RelLoc,
	const FVector& SizeCm,
	const FRotator& RelRot,
	bool bCastShadow)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	Comp->SetupAttachment(Parent);
	Comp->SetStaticMesh(Mesh);
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeRotation(RelRot);
	Comp->SetRelativeScale3D(SizeCm / 100.0f);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(bCastShadow);
	return Comp;
}

void ADesolderToolsActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMaterials();

	// Place all 6 tools cleanly at their resting bench stations in the editor preview
	if (IronRoot) IronRoot->SetRelativeLocationAndRotation(FVector(-35.5f, 14.0f, 1.45f), FRotator(32.0f, 22.0f, 0.0f));
	if (HotAirRoot) HotAirRoot->SetRelativeLocationAndRotation(FVector(-39.0f, 21.5f, 1.55f), FRotator(88.0f, -12.0f, 0.0f));
	if (PumpRoot) PumpRoot->SetRelativeLocationAndRotation(FVector(-23.0f, -9.5f, 0.92f), FRotator(90.0f, 6.0f, 0.0f));
	if (WickRoot) WickRoot->SetRelativeLocationAndRotation(FVector(-21.0f, 17.0f, 0.05f), FRotator(0.0f, 14.0f, 0.0f));
	if (FluxRoot) FluxRoot->SetRelativeLocationAndRotation(FVector(-29.2f, 4.5f, 0.62f), FRotator(90.0f, 4.0f, 90.0f));
	if (TweezersRoot) TweezersRoot->SetRelativeLocationAndRotation(FVector(-26.5f, -1.8f, 0.28f), FRotator(90.0f, -4.0f, 0.0f));
	if (WickIronAssistMesh) WickIronAssistMesh->SetVisibility(false);

	if (IronRoot)
	{
		const FVector IronTail = IronRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 16.9f));
		UpdateWireArc(IronCordSegments, GetActorTransform().TransformPosition(FVector(-44.0f, 8.5f, 4.2f)), IronTail, -3.0f, 4.0f);
	}
	if (HotAirRoot)
	{
		const FVector HotAirTail = HotAirRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 16.8f));
		UpdateWireArc(HotAirHoseSegments, GetActorTransform().TransformPosition(FVector(-44.0f, 12.0f, 4.2f)), HotAirTail, -4.5f, 5.5f);
	}
}

void ADesolderToolsActor::BeginPlay()
{
	Super::BeginPlay();
	if (!SmokeMaterial)
	{
		SmokeMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_BurnSmoke.M_BurnSmoke"));
	}
	if (!SolderDropletMaterial)
	{
		SolderDropletMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SolderDroplet.M_SolderDroplet"));
	}
	if (!ToolReticleMaterial)
	{
		ToolReticleMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_ToolReticleRing.M_ToolReticleRing"));
	}
	CurrentIronTipTempC = GetIronTargetTempC();
	ApplyMaterials();
	InitializeSmokePool();
	InitializeProceduralAudio();
}

void ADesolderToolsActor::SetActiveToolMode(EWorkbenchToolMode Mode)
{
	if (ActiveToolMode != Mode)
	{
		ActiveToolMode = Mode;
		if (Mode == EWorkbenchToolMode::DesolderPump) CockPump();
		bActionActive = false;
		bFeedingSolderWire = false;
		bEmitSmoke = false;
		bAbsorbingSolder = false;
	}
}

void ADesolderToolsActor::SetTargetWorld(const FVector& WorldPos, bool bOnBoard, bool bInActionActive, bool bInEmitSmoke, bool bInAbsorbingSolder)
{
	TargetWorldPos = WorldPos;
	bTargetOnBoard = bOnBoard;
	bActionActive = bInActionActive;
	bEmitSmoke = bInEmitSmoke;
	bAbsorbingSolder = bInAbsorbingSolder;
}

void ADesolderToolsActor::SetTargetClearanceHeight(float ClearanceCm)
{
	TargetClearanceHeightCm = FMath::Max(0.0f, ClearanceCm);
}

void ADesolderToolsActor::CycleHeatPreset()
{
	const uint8 Next = (static_cast<uint8>(HeatPreset) + 1) % 3;
	HeatPreset = static_cast<EReworkHeatPreset>(Next);
}

float ADesolderToolsActor::GetIronTargetTempC() const
{
	switch (HeatPreset)
	{
	case EReworkHeatPreset::Low: return 300.0f;
	case EReworkHeatPreset::High: return 410.0f;
	case EReworkHeatPreset::Medium:
	default: return 350.0f;
	}
}

float ADesolderToolsActor::GetHotAirTargetTempC() const
{
	switch (HeatPreset)
	{
	case EReworkHeatPreset::Low: return 320.0f;
	case EReworkHeatPreset::High: return 430.0f;
	case EReworkHeatPreset::Medium:
	default: return 380.0f;
	}
}

float ADesolderToolsActor::GetHotAirNozzleRadiusCm() const
{
	switch (HeatPreset)
	{
	case EReworkHeatPreset::Low: return 0.20f;
	case EReworkHeatPreset::High: return 0.60f;
	case EReworkHeatPreset::Medium:
	default: return 0.40f;
	}
}

FString ADesolderToolsActor::GetActivePresetLabel(EWorkbenchToolMode Mode) const
{
	if (Mode == EWorkbenchToolMode::SolderingIron)
	{
		return FString::Printf(TEXT("%.0fC"), GetIronTargetTempC());
	}
	if (Mode == EWorkbenchToolMode::HotAir)
	{
		return FString::Printf(TEXT("%.0fmm • %.0fC"), GetHotAirNozzleRadiusCm() * 20.0f, GetHotAirTargetTempC());
	}
	return TEXT("");
}

void ADesolderToolsActor::ApplyIronTipHeatDraw(float DrawC)
{
	CurrentIronTipTempC = FMath::Max(160.0f, CurrentIronTipTempC - FMath::Max(0.0f, DrawC));
}

void ADesolderToolsActor::SetIronTipWetness(float Wetness01)
{
	IronTipSolderLoad = FMath::Clamp(Wetness01, 0.0f, 1.0f);
}

void ADesolderToolsActor::SetFeedingSolderWire(bool bFeeding)
{
	bFeedingSolderWire = bFeeding;
}

void ADesolderToolsActor::CockPump()
{
	if (!bPumpCocked)
	{
		bPumpCocked = true;
		PumpPlungerPos01 = 0.0f;
		PlayOneShotPCM(PumpCockPCM);
	}
}

void ADesolderToolsActor::NotifyPumpFired(bool bSuccess)
{
	if (!bSuccess)
	{
		PlayOneShotPCM(SolidRattlePCM);
		return;
	}
	bPumpCocked = false;
	PumpPlungerPos01 = 1.0f;
	PumpRecoilAnim = 1.0f;
	PumpPlungerAnim = 1.0f;
	PlayOneShotPCM(PumpThwackPCM);
}

void ADesolderToolsActor::AddWickSaturation(float Delta)
{
	WickSaturation = FMath::Clamp(WickSaturation + FMath::Max(0.0f, Delta), 0.0f, 1.0f);
}

void ADesolderToolsActor::AdvanceFreshWick()
{
	WickSaturation = 0.0f;
	PlayOneShotPCM(FluxClickPCM);
}

void ADesolderToolsActor::NotifyFluxDispensed()
{
	FluxPlungerAnim = 1.0f;
	PlayOneShotPCM(FluxClickPCM);
}

void ADesolderToolsActor::NotifyTweezersAction(bool bExtracted)
{
	TweezerPinchAnim = 1.0f;
	if (bExtracted)
	{
		PlayOneShotPCM(ExtractChimePCM);
	}
	else
	{
		TweezerRattleAnim = 1.0f;
		PlayOneShotPCM(SolidRattlePCM);
	}
}

void ADesolderToolsActor::SetTweezersPhysicsState(bool bClamped, float ClampWidthCm, float Tension01, bool bCarrying)
{
	bTweezersClamped = bClamped;
	TweezerClampWidthCm = FMath::Clamp(ClampWidthCm, 0.14f, 1.4f);
	TweezerTension01 = FMath::Clamp(Tension01, 0.0f, 1.0f);
	bTweezersCarrying = bCarrying;
}

FVector ADesolderToolsActor::GetTweezerTipWorldLocation() const
{
	return TweezersRoot ? TweezersRoot->GetComponentLocation() : TargetWorldPos;
}

void ADesolderToolsActor::NotifyPadRipped()
{
	TweezerRattleAnim = 1.0f;
	PlayOneShotPCM(PadRipPCM);
}

void ADesolderToolsActor::NotifyCapillarySnap()
{
	PlayOneShotPCM(SolderPopPCM);
}

void ADesolderToolsActor::NotifyBenchDropClink()
{
	PlayOneShotPCM(BenchClinkPCM);
}

void ADesolderToolsActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	VFXElapsedTime += DeltaTime;

	const FTransform RootXF = GetActorTransform();

	// Unit barrel axes so every tilted tool hovers along its own pointing axis directly at TargetWorldPos
	const FVector IronAxis = FVector(-0.42f, 0.28f, 1.0f).GetSafeNormal();
	const FVector HotAirAxis = FVector(-0.34f, 0.24f, 1.0f).GetSafeNormal();
	const FVector PumpAxis = FVector(-0.12f, 0.08f, 1.0f).GetSafeNormal();
	const FVector FluxAxis = FVector(-0.34f, 0.22f, 1.0f).GetSafeNormal();
	const FVector TweezerAxis = FVector(0.32f, 0.20f, 1.0f).GetSafeNormal();

	const float HoverLift = bActionActive ? 0.02f : 1.05f;
	const FVector AimPos = TargetWorldPos + IronAxis * HoverLift;

	// Decay animation pulses & PID iron tip temperature recovery
	PumpPlungerAnim = FMath::FInterpTo(PumpPlungerAnim, 0.0f, DeltaTime, 6.5f);
	PumpRecoilAnim = FMath::FInterpTo(PumpRecoilAnim, 0.0f, DeltaTime, 10.0f);
	FluxPlungerAnim = FMath::FInterpTo(FluxPlungerAnim, 0.0f, DeltaTime, 5.5f);
	TweezerPinchAnim = FMath::FInterpTo(TweezerPinchAnim, 0.0f, DeltaTime, 7.0f);
	TweezerRattleAnim = FMath::FInterpTo(TweezerRattleAnim, 0.0f, DeltaTime, 9.0f);
	IronTipSolderLoad = FMath::Max(0.0f, IronTipSolderLoad - 0.06f * DeltaTime);

	const float IronTarget = GetIronTargetTempC();
	CurrentIronTipTempC = FMath::FInterpConstantTo(CurrentIronTipTempC, IronTarget, DeltaTime, 85.0f);

	auto MoveTool = [&](USceneComponent* Root, bool bActive, const FVector& RestLocalLoc, const FRotator& RestLocalRot, const FVector& ActiveWorldLoc, const FQuat& ActiveWorldQuat)
	{
		if (!Root) return;
		if (bActive && bTargetOnBoard)
		{
			Root->SetWorldLocationAndRotation(ActiveWorldLoc, ActiveWorldQuat);
			return;
		}
		const FVector DstLoc = bActive ? ActiveWorldLoc : RootXF.TransformPosition(RestLocalLoc);
		const FQuat DstQuat = bActive ? ActiveWorldQuat : RootXF.TransformRotation(RestLocalRot.Quaternion());
		Root->SetWorldLocation(FMath::VInterpTo(Root->GetComponentLocation(), DstLoc, DeltaTime, 24.0f));
		Root->SetWorldRotation(FMath::QInterpTo(Root->GetComponentQuat(), DstQuat, DeltaTime, 22.0f));
	};

	const FQuat IronAimQuat = FQuat::FindBetweenNormals(FVector::UpVector, IronAxis);
	const FQuat HotAirAimQuat = FQuat::FindBetweenNormals(FVector::UpVector, HotAirAxis);
	const FQuat PumpAimQuat = FQuat::FindBetweenNormals(FVector::UpVector, PumpAxis);
	const FQuat FluxAimQuat = FQuat::FindBetweenNormals(FVector::UpVector, FluxAxis);
	const FQuat TweezerAimQuat = FQuat::FindBetweenNormals(FVector::UpVector, TweezerAxis);

	// 1. Soldering Iron
	MoveTool(IronRoot, ActiveToolMode == EWorkbenchToolMode::SolderingIron,
		FVector(-35.5f, 14.0f, 1.45f), FRotator(32.0f, 22.0f, 0.0f),
		AimPos, IronAimQuat);

	if (IronTipMID)
	{
		const float TempNorm = FMath::Clamp((CurrentIronTipTempC - 250.0f) / 180.0f, 0.0f, 1.0f);
		const FLinearColor Em = (ActiveToolMode == EWorkbenchToolMode::SolderingIron)
			? FLinearColor(1.4f * TempNorm + (bActionActive ? 1.8f : 0.0f), 0.30f * TempNorm + (bActionActive ? 0.42f : 0.0f), 0.04f)
			: FLinearColor::Black;
		IronTipMID->SetVectorParameterValue(TEXT("EmissiveColor"), Em);
	}
	if (IronTipBeadMesh)
	{
		const bool bShowBead = (ActiveToolMode == EWorkbenchToolMode::SolderingIron && IronTipSolderLoad > 0.05f);
		IronTipBeadMesh->SetVisibility(bShowBead);
		if (bShowBead)
		{
			const float BeadCm = FMath::Lerp(0.07f, 0.21f, IronTipSolderLoad);
			IronTipBeadMesh->SetRelativeScale3D(FVector(BeadCm / 100.0f));
		}
	}
	if (SolderWireFeedMesh)
	{
		const bool bShowWire = ActiveToolMode == EWorkbenchToolMode::SolderingIron && bTargetOnBoard && bActionActive && bFeedingSolderWire;
		SolderWireFeedMesh->SetVisibility(bShowWire);
		if (bShowWire)
		{
			// Pivot the free end while the melting end stays against the tip.
			const FVector FeedAxis = FVector(1.0, 0.04 * FMath::Sin(VFXElapsedTime * 5.0), 0.16).GetSafeNormal();
			const FVector Contact(0.0, 0.0, 0.04);
			SolderWireFeedMesh->SetRelativeLocationAndRotation(Contact + FeedAxis * 2.1,
				FQuat::FindBetweenNormals(FVector::UpVector, FeedAxis));
		}
	}

	if (IronRoot)
	{
		const FVector IronTail = IronRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 17.0f));
		UpdateWireArc(IronCordSegments, RootXF.TransformPosition(FVector(-44.0f, 8.5f, 4.2f)), IronTail, -3.0f, 4.0f);
	}

	// 2. Hot Air Gun + Thermal Footprint Ring
	const bool bHotAirActive = (ActiveToolMode == EWorkbenchToolMode::HotAir);
	const float BaseHoverDist = bActionActive ? 2.20f : 3.20f;
	const float HotAirHoverDist = FMath::Max(BaseHoverDist, (TargetClearanceHeightCm + 1.55f) / HotAirAxis.Z);
	const FVector NozzlePos = TargetWorldPos + HotAirAxis * HotAirHoverDist;
	MoveTool(HotAirRoot, bHotAirActive,
		FVector(-39.0f, 21.5f, 1.55f), FRotator(88.0f, -12.0f, 0.0f),
		NozzlePos, HotAirAimQuat);

	const float RadiusCm = GetHotAirNozzleRadiusCm();
	const float NozzleScale = RadiusCm / 0.39f; // Inner bore in build_hotair_nozzle().
	if (HotAirNozzleMesh)
	{
		const bool bCustomNozzle = (HotAirNozzleMesh->GetStaticMesh() && HotAirNozzleMesh->GetStaticMesh() != CylinderMesh);
		HotAirNozzleMesh->SetRelativeScale3D(bCustomNozzle
			? FVector(NozzleScale, NozzleScale, 1.0f)
			: FVector(RadiusCm * 0.02f, RadiusCm * 0.02f, 0.036f));
		if (bCustomNozzle && HotAirHeaterCoreMesh && HotAirHeaterCoreMesh->GetStaticMesh() != CylinderMesh)
		{
			HotAirHeaterCoreMesh->SetRelativeScale3D(FVector(NozzleScale, NozzleScale, 1.0f));
		}
	}
	if (HotAirCoreMID)
	{
		const float Pulse = 0.85f + 0.15f * FMath::Sin(VFXElapsedTime * 18.0f);
		HotAirCoreMID->SetVectorParameterValue(
			TEXT("EmissiveColor"),
			(bHotAirActive && bActionActive) ? FLinearColor(7.5f * Pulse, 1.8f * Pulse, 0.18f) : (bHotAirActive ? FLinearColor(1.4f, 0.25f, 0.03f) : FLinearColor::Black));
	}
	if (HotAirFootprintRing)
	{
		const bool bShowRing = bHotAirActive && bTargetOnBoard;
		HotAirFootprintRing->SetVisibility(bShowRing);
		if (bShowRing)
		{
			const float DiamCm = RadiusCm * 2.0f;
			const bool bUsingReticlePlane = (HotAirFootprintRing->GetStaticMesh() == PlaneMesh && ToolReticleMaterial != nullptr);
			HotAirFootprintRing->SetWorldLocationAndRotation(TargetWorldPos + FVector(0.0f, 0.0f, 0.035f), FRotator::ZeroRotator);
			HotAirFootprintRing->SetWorldScale3D(FVector(DiamCm / 100.0f, DiamCm / 100.0f, bUsingReticlePlane ? 1.0f : 0.04f));
			if (HotAirRingMID)
			{
				if (bUsingReticlePlane)
				{
					const FLinearColor YellowCol = bActionActive ? FLinearColor(1.0f, 0.92f, 0.22f, 1.0f) : FLinearColor(1.0f, 0.85f, 0.12f, 1.0f);
					HotAirRingMID->SetVectorParameterValue(TEXT("RingColor"), YellowCol);
					HotAirRingMID->SetScalarParameterValue(TEXT("BorderFraction"), FMath::Clamp(0.055f / FMath::Max(RadiusCm, 0.25f), 0.018f, 0.08f));
					HotAirRingMID->SetScalarParameterValue(TEXT("Opacity"), bActionActive ? 0.98f : 0.88f);
					HotAirRingMID->SetScalarParameterValue(TEXT("EmissiveBoost"), bActionActive ? 3.2f : 2.2f);
				}
				else
				{
					const FLinearColor RingCol = bActionActive ? FLinearColor(1.0f, 0.32f, 0.04f, 1.0f) : FLinearColor(1.0f, 0.56f, 0.08f, 1.0f);
					HotAirRingMID->SetVectorParameterValue(TEXT("BaseColor"), RingCol);
					HotAirRingMID->SetVectorParameterValue(TEXT("Color"), RingCol);
					HotAirRingMID->SetVectorParameterValue(
						TEXT("EmissiveColor"),
						bActionActive ? FLinearColor(3.6f, 0.95f, 0.12f) : FLinearColor(1.4f, 0.52f, 0.06f));
				}
			}
		}
	}
	if (HotAirRoot)
	{
		const FVector HotAirTail = HotAirRoot->GetComponentTransform().TransformPosition(FVector(0.0f, 0.0f, 17.1f));
		UpdateWireArc(HotAirHoseSegments, RootXF.TransformPosition(FVector(-44.0f, 12.0f, 4.2f)), HotAirTail, -4.5f, 5.5f);
	}

	// 3. Desoldering Pump (cocked depressed plunger vs fired extended plunger + recoil kick)
	MoveTool(PumpRoot, ActiveToolMode == EWorkbenchToolMode::DesolderPump,
		FVector(-23.0f, -9.5f, 0.92f), FRotator(90.0f, 6.0f, 0.0f),
		TargetWorldPos + PumpAxis * (0.15f + PumpRecoilAnim * 0.65f), PumpAimQuat);
	if (PumpPlungerMesh)
	{
		const bool bCustomPlunger = (PumpPlungerMesh->GetStaticMesh() && PumpPlungerMesh->GetStaticMesh() != CylinderMesh);
		const float BaseZ = bCustomPlunger ? 12.6f : 13.4f;
		// Cocked (0.0) = plunger pushed down -2.4cm into barrel; Fired (1.0) = snapped up +1.2cm
		const float TargetOffset = FMath::Lerp(-2.4f, 1.2f, PumpPlungerPos01);
		const float CurZ = FMath::FInterpTo(PumpPlungerMesh->GetRelativeLocation().Z, BaseZ + TargetOffset, DeltaTime, 22.0f);
		PumpPlungerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, CurZ));
	}

	// 4. Copper Desoldering Wick + companion iron chisel (progressive copper -> tinned silver saturation!)
	const bool bWickActive = (ActiveToolMode == EWorkbenchToolMode::DesolderWick);
	MoveTool(WickRoot, bWickActive,
		FVector(-21.0f, 17.0f, 0.05f), FRotator(0.0f, 14.0f, 0.0f),
		TargetWorldPos + FVector(0.0f, 0.0f, bActionActive ? 0.04f : 0.75f), FQuat::Identity);
	if (WickIronAssistMesh)
	{
		WickIronAssistMesh->SetVisibility(bWickActive && bActionActive);
	}
	if (WickTipMID)
	{
		const float TinAlpha = FMath::Clamp(FMath::Max(WickSaturation, bAbsorbingSolder ? 0.65f : 0.0f), 0.0f, 1.0f);
		WickTipMID->SetVectorParameterValue(
			TEXT("BaseColorTint"),
			FLinearColor::LerpUsingHSV(FLinearColor::White, FLinearColor(1.48f, 1.56f, 1.72f), TinAlpha));
		WickTipMID->SetScalarParameterValue(TEXT("RoughnessMult"), FMath::Lerp(1.0f, 0.48f, TinAlpha));
		WickTipMID->SetVectorParameterValue(
			TEXT("Color"),
			FMath::Lerp(FLinearColor(0.82f, 0.48f, 0.22f), FLinearColor(0.86f, 0.88f, 0.92f), TinAlpha));
		WickTipMID->SetScalarParameterValue(TEXT("Metallic"), FMath::Lerp(0.88f, 0.98f, TinAlpha));
		WickTipMID->SetVectorParameterValue(
			TEXT("EmissiveColor"),
			bAbsorbingSolder ? FLinearColor(0.35f, 0.24f, 0.12f) : FLinearColor::Black);
	}

	// 5. Flux Syringe
	MoveTool(FluxRoot, ActiveToolMode == EWorkbenchToolMode::FluxSyringe,
		FVector(-29.2f, 4.5f, 0.62f), FRotator(90.0f, 4.0f, 90.0f),
		TargetWorldPos + FluxAxis * 0.25f, FluxAimQuat);
	if (FluxPlungerMesh)
	{
		const bool bCustomFluxPlunger = (FluxPlungerMesh->GetStaticMesh() && FluxPlungerMesh->GetStaticMesh() != CylinderMesh);
		FluxPlungerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, (bCustomFluxPlunger ? 9.35f : 10.6f) - FluxPlungerAnim * 1.4f));
	}

	// 6. Precision ESD Tweezers (dynamic clamp width matching part + tension micro-jitter)
	const float JitterAmp = FMath::Max(TweezerRattleAnim * 0.22f, TweezerTension01 * 0.10f);
	const float RattleX = FMath::Sin(VFXElapsedTime * 68.0f) * JitterAmp;
	const float RattleY = FMath::Cos(VFXElapsedTime * 54.0f) * JitterAmp * 0.45f;
	const float LiftZ = bTweezersCarrying ? 0.0f : (0.35f + TweezerPinchAnim * 0.45f + TweezerTension01 * 0.18f);
	MoveTool(TweezersRoot, ActiveToolMode == EWorkbenchToolMode::Tweezers,
		FVector(-26.5f, -1.8f, 0.28f), FRotator(90.0f, -4.0f, 0.0f),
		TargetWorldPos + TweezerAxis * LiftZ + FVector(RattleX, RattleY, 0.0f), TweezerAimQuat);
	const bool bCustomTweezers = (TweezerArmL && TweezerArmL->GetStaticMesh() && TweezerArmL->GetStaticMesh() != CubeMesh);
	const float WidthAngleDeg = bTweezersClamped
		? FMath::Clamp(TweezerClampWidthCm * 3.8f, 0.35f, 6.2f)
		: FMath::Lerp(2.4f, 0.45f, TweezerPinchAnim);
	if (bCustomTweezers)
	{
		TweezerArmL->SetRelativeRotation(FRotator(-WidthAngleDeg, 0.0f, 0.0f));
		TweezerArmR->SetRelativeRotation(FRotator(WidthAngleDeg, 0.0f, 0.0f));
	}
	else
	{
		const float PinchDeg = bTweezersClamped ? WidthAngleDeg : FMath::Lerp(3.5f, 0.6f, TweezerPinchAnim);
		if (TweezerArmL) TweezerArmL->SetRelativeRotation(FRotator(0.0f, 0.0f, -PinchDeg));
		if (TweezerArmR) TweezerArmR->SetRelativeRotation(FRotator(0.0f, 0.0f, PinchDeg));
	}

	// Smoke plume emitted directly from the heated board impact point
	const FVector SmokeOrigin = TargetWorldPos + FVector(0.0f, 0.0f, 0.22f);
	TickSmoke(DeltaTime, SmokeOrigin);
	UpdateLoopAudio();
}

void ADesolderToolsActor::UpdateWireArc(TArray<TObjectPtr<UStaticMeshComponent>>& Segments, const FVector& StartWorld, const FVector& EndWorld, float BowSide, float ArchZ)
{
	if (Segments.Num() == 0)
	{
		return;
	}
	const FVector Mid = (StartWorld + EndWorld) * 0.5f + FVector(BowSide, 4.0f, ArchZ);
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
		const float Len = Delta.Size();
		if (Len < 0.01f) continue;
		const FVector Thick = Seg->GetRelativeScale3D();
		Seg->SetWorldLocation((A + B) * 0.5f);
		Seg->SetWorldRotation(FRotationMatrix::MakeFromZ(Delta / Len).Rotator());
		Seg->SetWorldScale3D(FVector(Thick.X, Thick.Y, Len / 100.0f));
	}
}

void ADesolderToolsActor::InitializeSmokePool()
{
	if (bSmokePoolInitialized || !GetWorld() || !PlaneMesh)
	{
		return;
	}
	bSmokePoolInitialized = true;
	UMaterialInterface* Base = SmokeMaterial ? SmokeMaterial.Get() : FallbackBaseMaterial.Get();
	SmokeMeshPool.Reset();
	SmokeMIDPool.Reset();
	SmokeStates.Reset();

	for (int32 i = 0; i < NumSmokePuffs; ++i)
	{
		UStaticMeshComponent* Puff = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("ToolSmoke_%d"), i));
		if (!Puff) continue;
		Puff->SetupAttachment(ToolsRoot);
		Puff->SetMobility(EComponentMobility::Movable);
		Puff->SetStaticMesh(PlaneMesh.Get());
		Puff->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Puff->SetCastShadow(false);
		Puff->SetVisibility(false);
		Puff->RegisterComponent();

		UMaterialInstanceDynamic* MID = Base ? Puff->CreateAndSetMaterialInstanceDynamicFromMaterial(0, Base) : nullptr;
		SmokeMeshPool.Add(Puff);
		SmokeMIDPool.Add(MID);

		FToolSmokePuff St;
		St.Mesh = Puff;
		St.MID = MID;
		SmokeStates.Add(St);
	}
}

void ADesolderToolsActor::ResetSmokePuff(int32 Index, const FVector& OriginWorld, bool bStaggerAge)
{
	if (!SmokeStates.IsValidIndex(Index))
	{
		return;
	}
	FToolSmokePuff& P = SmokeStates[Index];
	P.bActive = true;
	P.Lifetime = FMath::FRandRange(1.0f, 1.8f);
	P.Age = bStaggerAge ? FMath::FRandRange(0.0f, P.Lifetime * 0.6f) : 0.0f;
	P.OriginWorld = OriginWorld + FVector(FMath::FRandRange(-0.22f, 0.22f), FMath::FRandRange(-0.22f, 0.22f), FMath::FRandRange(0.02f, 0.14f));
	P.VelWorld = FVector(FMath::FRandRange(-0.8f, 0.8f), FMath::FRandRange(-0.8f, 0.8f), FMath::FRandRange(3.2f, 5.4f));
	P.DriftPhase = FMath::FRandRange(0.0f, TWO_PI);
	P.MaxScale = FMath::FRandRange(0.015f, 0.026f);
}

void ADesolderToolsActor::TickSmoke(float DeltaTime, const FVector& EmitOriginWorld)
{
	if (!bSmokePoolInitialized)
	{
		return;
	}

	if (bEmitSmoke)
	{
		SmokeSpawnTimer -= DeltaTime;
		if (SmokeSpawnTimer <= 0.0f)
		{
			for (int32 i = 0; i < SmokeStates.Num(); ++i)
			{
				if (!SmokeStates[i].bActive)
				{
					ResetSmokePuff(i, EmitOriginWorld, false);
					break;
				}
			}
			SmokeSpawnTimer = 0.09f;
		}
	}

	FVector CamLoc = EmitOriginWorld + FVector(0.0f, 30.0f, 25.0f);
	if (const UWorld* World = GetWorld())
	{
		if (const APlayerController* PC = World->GetFirstPlayerController())
		{
			FRotator CamRot;
			PC->GetPlayerViewPoint(CamLoc, CamRot);
		}
	}

	for (int32 i = 0; i < SmokeStates.Num(); ++i)
	{
		FToolSmokePuff& P = SmokeStates[i];
		if (!P.bActive || !P.Mesh) continue;
		P.Age += DeltaTime;
		if (P.Age >= P.Lifetime)
		{
			P.bActive = false;
			P.Mesh->SetVisibility(false);
			continue;
		}
		const float T = P.Age / FMath::Max(0.01f, P.Lifetime);
		const float CurlX = FMath::Sin(VFXElapsedTime * 2.4f + P.DriftPhase + T * 4.0f) * (0.2f + 0.7f * T);
		const float CurlY = FMath::Cos(VFXElapsedTime * 2.0f + P.DriftPhase + T * 3.5f) * (0.2f + 0.6f * T);
		const FVector Pos = P.OriginWorld + P.VelWorld * P.Age + FVector(CurlX, CurlY, 0.0f);
		const float Scale = FMath::Lerp(0.004f, P.MaxScale, FMath::Pow(T, 0.7f));
		const float Alpha = FMath::Sin(T * PI) * 0.42f;
		const FVector ToCam = (CamLoc - Pos).GetSafeNormal();
		FRotator BillRot = FRotationMatrix::MakeFromZ(ToCam).Rotator();
		BillRot.Roll += P.DriftPhase * 57.3f + VFXElapsedTime * 18.0f;

		P.Mesh->SetVisibility(true);
		P.Mesh->SetWorldLocationAndRotation(Pos, BillRot);
		P.Mesh->SetWorldScale3D(FVector(Scale, Scale, Scale));
		if (P.MID)
		{
			P.MID->SetScalarParameterValue(TEXT("Opacity"), Alpha);
		}
	}
}

void ADesolderToolsActor::InitializeProceduralAudio()
{
	if (bAudioInitialized || !GEngine || !GEngine->UseSound())
	{
		return;
	}
	bAudioInitialized = true;
	constexpr int32 SampleRate = 22050;

	// Sizzle (filtered noise crackle for iron/wick on molten/fluxed solder)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.35f);
		SizzlePCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(SizzlePCM.GetData());
		float Prev = 0.0f;
		for (int32 i = 0; i < N; ++i)
		{
			const float W = FMath::FRandRange(-1.0f, 1.0f);
			const float HP = W - Prev * 0.85f;
			Prev = W;
			const float Crackle = (FMath::FRand() > 0.992f) ? 1.8f : 0.42f;
			Samples[i] = static_cast<int16>(FMath::Clamp(HP * Crackle * 3800.0f, -18000.0f, 18000.0f));
		}
		SizzleWave = NewObject<USoundWaveProcedural>(this);
		SizzleWave->SetSampleRate(SampleRate);
		SizzleWave->NumChannels = 1;
		SizzleWave->Duration = INDEFINITELY_LOOPING_DURATION;
		SizzleWave->bLooping = true;
		SizzleWave->SoundGroup = SOUNDGROUP_Effects;
		if (SizzleAudioComp) SizzleAudioComp->SetSound(SizzleWave);
	}

	// Airflow (low-passed soft whoosh for hot air gun)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.4f);
		AirflowPCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(AirflowPCM.GetData());
		float LP = 0.0f;
		for (int32 i = 0; i < N; ++i)
		{
			const float W = FMath::FRandRange(-1.0f, 1.0f);
			LP = LP * 0.92f + W * 0.08f;
			Samples[i] = static_cast<int16>(FMath::Clamp(LP * 9200.0f, -16000.0f, 16000.0f));
		}
		AirflowWave = NewObject<USoundWaveProcedural>(this);
		AirflowWave->SetSampleRate(SampleRate);
		AirflowWave->NumChannels = 1;
		AirflowWave->Duration = INDEFINITELY_LOOPING_DURATION;
		AirflowWave->bLooping = true;
		AirflowWave->SoundGroup = SOUNDGROUP_Effects;
		if (AirflowAudioComp) AirflowAudioComp->SetSound(AirflowWave);
	}

	// One-shot: Pump thwack (decaying pitch-dropping pop)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.14f);
		PumpThwackPCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(PumpThwackPCM.GetData());
		float Phase = 0.0f;
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Freq = FMath::Lerp(420.0f, 95.0f, T);
			Phase += 2.0f * PI * Freq / SampleRate;
			const float Env = FMath::Exp(-T * 18.0f);
			Samples[i] = static_cast<int16>(FMath::Clamp((FMath::Sin(Phase) + FMath::FRandRange(-0.35f, 0.35f)) * Env * 14000.0f, -24000.0f, 24000.0f));
		}
	}

	// One-shot: Flux dispenser soft click
	{
		const int32 N = static_cast<int32>(SampleRate * 0.08f);
		FluxClickPCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(FluxClickPCM.GetData());
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Env = FMath::Exp(-T * 28.0f);
			const float S = FMath::Sin(2.0f * PI * 980.0f * T * 0.08f);
			Samples[i] = static_cast<int16>(S * Env * 9000.0f);
		}
	}

	// One-shot: Clean component extract chime
	{
		const int32 N = static_cast<int32>(SampleRate * 0.22f);
		ExtractChimePCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(ExtractChimePCM.GetData());
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Freq = (T < 0.45f) ? 660.0f : 990.0f;
			const float Env = FMath::Exp(-((T < 0.45f) ? T : (T - 0.45f)) * 9.5f);
			const float S = FMath::Sin(2.0f * PI * Freq * static_cast<float>(i) / SampleRate);
			Samples[i] = static_cast<int16>(S * Env * 10500.0f);
		}
	}

	// One-shot: Solid joint rattle / buzz
	{
		const int32 N = static_cast<int32>(SampleRate * 0.16f);
		SolidRattlePCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(SolidRattlePCM.GetData());
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Env = FMath::Exp(-T * 10.0f);
			const float S = FMath::Sin(2.0f * PI * 145.0f * static_cast<float>(i) / SampleRate) * (FMath::Sin(2.0f * PI * 28.0f * T) > 0.0f ? 1.0f : 0.35f);
			Samples[i] = static_cast<int16>(S * Env * 11000.0f);
		}
	}

	// One-shot: Pump cock ratchet click
	{
		const int32 N = static_cast<int32>(SampleRate * 0.09f);
		PumpCockPCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(PumpCockPCM.GetData());
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Click = (T < 0.25f) ? FMath::Exp(-T * 45.0f) : ((T > 0.55f) ? FMath::Exp(-(T - 0.55f) * 55.0f) * 0.85f : 0.0f);
			const float S = FMath::Sin(2.0f * PI * 1450.0f * T * 0.09f) * 0.6f + FMath::FRandRange(-0.4f, 0.4f);
			Samples[i] = static_cast<int16>(FMath::Clamp(S * Click * 14000.0f, -20000.0f, 20000.0f));
		}
	}

	// One-shot: Copper pad peel/rip crunch
	{
		const int32 N = static_cast<int32>(SampleRate * 0.22f);
		PadRipPCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(PadRipPCM.GetData());
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Env = FMath::Exp(-T * 11.0f);
			const float Crunch = (FMath::FRand() > 0.88f ? 1.7f : 0.55f) * FMath::FRandRange(-1.0f, 1.0f);
			const float Tear = FMath::Sin(2.0f * PI * FMath::Lerp(620.0f, 140.0f, T) * T * 0.22f);
			Samples[i] = static_cast<int16>(FMath::Clamp((Crunch * 0.65f + Tear * 0.35f) * Env * 16000.0f, -24000.0f, 24000.0f));
		}
	}

	// One-shot: Molten capillary snap pop
	{
		const int32 N = static_cast<int32>(SampleRate * 0.06f);
		SolderPopPCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(SolderPopPCM.GetData());
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Env = FMath::Exp(-T * 38.0f);
			const float S = FMath::Sin(2.0f * PI * FMath::Lerp(1100.0f, 320.0f, T) * T * 0.06f);
			Samples[i] = static_cast<int16>(FMath::Clamp(S * Env * 11000.0f, -18000.0f, 18000.0f));
		}
	}

	// One-shot: Light component clink on ESD mat
	{
		const int32 N = static_cast<int32>(SampleRate * 0.11f);
		BenchClinkPCM.SetNumUninitialized(N * sizeof(int16));
		int16* Samples = reinterpret_cast<int16*>(BenchClinkPCM.GetData());
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(N);
			const float Env = FMath::Exp(-T * 24.0f);
			const float S = FMath::Sin(2.0f * PI * 1820.0f * static_cast<float>(i) / SampleRate) * 0.55f
				+ FMath::Sin(2.0f * PI * 2640.0f * static_cast<float>(i) / SampleRate) * 0.35f;
			Samples[i] = static_cast<int16>(FMath::Clamp(S * Env * 9000.0f, -16000.0f, 16000.0f));
		}
	}

	OneShotWave = NewObject<USoundWaveProcedural>(this);
	OneShotWave->SetSampleRate(SampleRate);
	OneShotWave->NumChannels = 1;
	OneShotWave->Duration = INDEFINITELY_LOOPING_DURATION;
	OneShotWave->bLooping = false;
	OneShotWave->SoundGroup = SOUNDGROUP_Effects;
	if (OneShotAudioComp) OneShotAudioComp->SetSound(OneShotWave);
}

void ADesolderToolsActor::UpdateLoopAudio()
{
	if (!bAudioInitialized || !GEngine || !GEngine->UseSound())
	{
		return;
	}

	const bool bPlaySizzle = bActionActive && bTargetOnBoard && bEmitSmoke && (ActiveToolMode == EWorkbenchToolMode::SolderingIron || ActiveToolMode == EWorkbenchToolMode::DesolderWick);
	if (SizzleAudioComp && SizzleWave)
	{
		if (bPlaySizzle)
		{
			if (SizzleWave->GetAvailableAudioByteCount() < 4096 && SizzlePCM.Num() > 0)
			{
				SizzleWave->QueueAudio(SizzlePCM.GetData(), SizzlePCM.Num());
			}
			if (!SizzleAudioComp->IsPlaying()) SizzleAudioComp->Play();
		}
		else if (SizzleAudioComp->IsPlaying())
		{
			SizzleAudioComp->Stop();
		}
	}

	const bool bPlayAir = bActionActive && (ActiveToolMode == EWorkbenchToolMode::HotAir);
	if (AirflowAudioComp && AirflowWave)
	{
		if (bPlayAir)
		{
			if (AirflowWave->GetAvailableAudioByteCount() < 4096 && AirflowPCM.Num() > 0)
			{
				AirflowWave->QueueAudio(AirflowPCM.GetData(), AirflowPCM.Num());
			}
			if (!AirflowAudioComp->IsPlaying()) AirflowAudioComp->Play();
		}
		else if (AirflowAudioComp->IsPlaying())
		{
			AirflowAudioComp->Stop();
		}
	}
}

void ADesolderToolsActor::PlayOneShotPCM(const TArray<uint8>& Buffer)
{
	if (!bAudioInitialized || !GEngine || !GEngine->UseSound() || !OneShotAudioComp || !OneShotWave || Buffer.Num() == 0)
	{
		return;
	}
	OneShotWave->ResetAudio();
	OneShotWave->QueueAudio(Buffer.GetData(), Buffer.Num());
	OneShotAudioComp->Play();
}

void ADesolderToolsActor::ApplyMaterials()
{
	auto LoadToolMesh = [](const TCHAR* Name) -> UStaticMesh*
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Meshes/Tools/%s.%s"), Name, Name));
	};
	auto LoadToolMat = [](const TCHAR* Name) -> UMaterialInterface*
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materials/%s.%s"), Name, Name));
	};

	UMaterialInterface* MatBase = LoadToolMat(TEXT("M_WorkbenchBase"));
	UMaterialInterface* MatPolymer = LoadToolMat(TEXT("MI_Tool_PolymerDark"));
	UMaterialInterface* MatGrip = LoadToolMat(TEXT("MI_Tool_GripRubber"));
	UMaterialInterface* MatRubber = LoadToolMat(TEXT("MI_Tool_MatteRubber"));
	UMaterialInterface* MatSteel = LoadToolMat(TEXT("MI_Tool_StainlessSteel"));
	UMaterialInterface* MatBlued = LoadToolMat(TEXT("MI_Tool_HeatBluedSteel"));
	UMaterialInterface* MatTip = LoadToolMat(TEXT("MI_Tool_SolderTip"));
	UMaterialInterface* MatTeal = LoadToolMat(TEXT("MI_Tool_AnodizedTeal"));
	UMaterialInterface* MatPTFE = LoadToolMat(TEXT("MI_Tool_PTFEWhite"));
	UMaterialInterface* MatBraid = LoadToolMat(TEXT("MI_Tool_CopperBraid"));
	UMaterialInterface* MatSyringe = LoadToolMat(TEXT("MI_Tool_SyringePoly"));
	UMaterialInterface* MatFlux = LoadToolMat(TEXT("MI_Tool_FluxRosin"));
	UMaterialInterface* MatESD = LoadToolMat(TEXT("MI_Tool_ESDCoat"));
	UMaterialInterface* MatBrass = LoadToolMat(TEXT("MI_Tool_Brass"));
	UMaterialInterface* MatLEDAmber = LoadToolMat(TEXT("MI_Tool_LEDAmber"));
	UMaterialInterface* MatLEDRed = LoadToolMat(TEXT("MI_Tool_LEDRed"));

	auto ApplySlotMat = [&](UStaticMeshComponent* Comp, int32 Slot, UMaterialInterface* Mat)
	{
		if (Comp && Mat)
		{
			Comp->SetMaterial(Slot, Mat);
		}
	};

	auto SwapMesh = [&](UStaticMeshComponent* Comp, const TCHAR* MeshName, const FVector& Loc, const FRotator& Rot) -> bool
	{
		if (!Comp) return false;
		if (UStaticMesh* Mesh = LoadToolMesh(MeshName))
		{
			Comp->SetStaticMesh(Mesh);
			Comp->SetRelativeLocationAndRotation(Loc, Rot);
			Comp->SetRelativeScale3D(FVector::OneVector);
			Comp->SetVisibility(true);
			return true;
		}
		return false;
	};

	// --- Tool 3: Soldering Iron ---
	const bool bHasIronTip = SwapMesh(IronTipMesh, TEXT("SM_Tool_Iron_Tip"), FVector::ZeroVector, FRotator::ZeroRotator);
	const bool bHasIronBody = SwapMesh(IronHandleMesh, TEXT("SM_Tool_Iron_Body"), FVector::ZeroVector, FRotator::ZeroRotator);
	if (bHasIronBody)
	{
		if (IronCollarMesh) IronCollarMesh->SetVisibility(false);
		if (IronBarrelMesh) IronBarrelMesh->SetVisibility(false);
		ApplySlotMat(IronHandleMesh, 0, MatPolymer);
		ApplySlotMat(IronHandleMesh, 1, MatGrip);
		ApplySlotMat(IronHandleMesh, 2, MatSteel);
		ApplySlotMat(IronHandleMesh, 3, MatLEDAmber);
	}
	else
	{
		AssignMatOrFallback(IronHandleMesh, MatPolymer ? MatPolymer : ChassisDarkMaterial.Get(), FLinearColor(0.025f, 0.028f, 0.032f), 0.48f, 0.05f);
		AssignMatOrFallback(IronCollarMesh, MatLEDAmber ? MatLEDAmber : AmberAccentMaterial.Get(), FLinearColor(0.95f, 0.44f, 0.04f), 0.20f, 0.0f);
		AssignMatOrFallback(IronBarrelMesh, MatSteel ? MatSteel : MetalMaterial.Get(), FLinearColor(0.66f, 0.69f, 0.74f), 0.24f, 0.96f);
	}
	if (IronTipMesh)
	{
		UMaterialInterface* TipParent = MatTip ? MatTip : (MatBase ? MatBase : (MetalMaterial ? MetalMaterial.Get() : FallbackBaseMaterial.Get()));
		if (TipParent)
		{
			IronTipMID = IronTipMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, TipParent);
			if (IronTipMID && !bHasIronTip && !MetalMaterial)
			{
				IronTipMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.76f, 0.78f, 0.82f));
				IronTipMID->SetScalarParameterValue(TEXT("Roughness"), 0.20f);
				IronTipMID->SetScalarParameterValue(TEXT("Metallic"), 0.96f);
			}
		}
	}
	if (IronTipBeadMesh)
	{
		if (UMaterialInterface* DropMat = SolderDropletMaterial ? SolderDropletMaterial.Get() : MatSteel)
		{
			IronTipBeadMesh->SetMaterial(0, DropMat);
		}
		else
		{
			AssignMatOrFallback(IronTipBeadMesh, nullptr, FLinearColor(0.92f, 0.94f, 0.97f), 0.02f, 1.0f);
		}
	}
	if (SolderWireFeedMesh)
	{
		AssignMatOrFallback(SolderWireFeedMesh, MatSteel ? MatSteel : MetalMaterial.Get(), FLinearColor(0.84f, 0.86f, 0.90f), 0.16f, 0.96f);
	}
	for (UStaticMeshComponent* Seg : IronCordSegments)
	{
		AssignMatOrFallback(Seg, MatRubber ? MatRubber : ChassisDarkMaterial.Get(), FLinearColor(0.022f, 0.024f, 0.028f), 0.78f, 0.0f);
	}

	// --- Tool 4: Hot Air Gun ---
	const bool bHasHotAirBody = SwapMesh(HotAirBodyMesh, TEXT("SM_Tool_HotAir_Body"), FVector::ZeroVector, FRotator::ZeroRotator);
	SwapMesh(HotAirNozzleMesh, TEXT("SM_Tool_HotAir_Nozzle"), FVector::ZeroVector, FRotator::ZeroRotator);
	SwapMesh(HotAirHeaterCoreMesh, TEXT("SM_Tool_HotAir_HeaterCore"), FVector::ZeroVector, FRotator::ZeroRotator);
	if (!ToolReticleMaterial)
	{
		ToolReticleMaterial = LoadToolMat(TEXT("M_ToolReticleRing"));
	}
	if (HotAirFootprintRing)
	{
		if (ToolReticleMaterial && PlaneMesh)
		{
			HotAirFootprintRing->SetStaticMesh(PlaneMesh);
			HotAirFootprintRing->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
			HotAirFootprintRing->SetTranslucentSortPriority(10);
			HotAirRingMID = HotAirFootprintRing->CreateAndSetMaterialInstanceDynamicFromMaterial(0, ToolReticleMaterial);
			if (HotAirRingMID)
			{
				HotAirRingMID->SetVectorParameterValue(TEXT("RingColor"), FLinearColor(1.0f, 0.86f, 0.12f, 1.0f));
				HotAirRingMID->SetScalarParameterValue(TEXT("BorderFraction"), 0.03f);
				HotAirRingMID->SetScalarParameterValue(TEXT("Opacity"), 0.90f);
				HotAirRingMID->SetScalarParameterValue(TEXT("EmissiveBoost"), 2.2f);
			}
		}
		else
		{
			SwapMesh(HotAirFootprintRing, TEXT("SM_Tool_HotAir_Ring"), FVector::ZeroVector, FRotator::ZeroRotator);
			if (MatBase || FallbackBaseMaterial)
			{
				HotAirRingMID = HotAirFootprintRing->CreateAndSetMaterialInstanceDynamicFromMaterial(0, MatBase ? MatBase : FallbackBaseMaterial.Get());
				if (HotAirRingMID)
				{
					HotAirRingMID->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(1.0f, 0.48f, 0.06f));
					HotAirRingMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.48f, 0.06f));
					HotAirRingMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(2.0f, 0.65f, 0.08f));
				}
			}
		}
		HotAirFootprintRing->SetVisibility(false);
	}
	if (bHasHotAirBody)
	{
		if (HotAirGripRingMesh) HotAirGripRingMesh->SetVisibility(false);
		ApplySlotMat(HotAirBodyMesh, 0, MatPolymer);
		ApplySlotMat(HotAirBodyMesh, 1, MatGrip);
		ApplySlotMat(HotAirBodyMesh, 2, MatSteel);
		ApplySlotMat(HotAirBodyMesh, 3, MatLEDRed);
	}
	else
	{
		AssignMatOrFallback(HotAirBodyMesh, MatPolymer ? MatPolymer : ChassisDarkMaterial.Get(), FLinearColor(0.025f, 0.028f, 0.032f), 0.45f, 0.08f);
		AssignMatOrFallback(HotAirGripRingMesh, MatLEDRed ? MatLEDRed : RedAccentMaterial.Get(), FLinearColor(0.85f, 0.08f, 0.04f), 0.24f, 0.0f);
	}
	AssignMatOrFallback(HotAirNozzleMesh, MatBlued ? MatBlued : (MatSteel ? MatSteel : MetalMaterial.Get()), FLinearColor(0.42f, 0.40f, 0.47f), 0.28f, 0.94f);
	if (HotAirHeaterCoreMesh && (MatBase || FallbackBaseMaterial))
	{
		HotAirCoreMID = HotAirHeaterCoreMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, MatBase ? MatBase : FallbackBaseMaterial.Get());
		if (HotAirCoreMID)
		{
			HotAirCoreMID->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.32f, 0.14f, 0.08f));
			HotAirCoreMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.32f, 0.14f, 0.08f));
			HotAirCoreMID->SetScalarParameterValue(TEXT("Roughness"), 0.42f);
			HotAirCoreMID->SetScalarParameterValue(TEXT("Metallic"), 0.65f);
		}
	}
	for (UStaticMeshComponent* Seg : HotAirHoseSegments)
	{
		AssignMatOrFallback(Seg, MatRubber ? MatRubber : ChassisDarkMaterial.Get(), FLinearColor(0.022f, 0.024f, 0.028f), 0.78f, 0.0f);
	}

	// --- Tool 5: Desoldering Pump ---
	if (SwapMesh(PumpNozzleMesh, TEXT("SM_Tool_Pump_Nozzle"), FVector::ZeroVector, FRotator::ZeroRotator))
	{
		ApplySlotMat(PumpNozzleMesh, 0, MatPTFE);
		ApplySlotMat(PumpNozzleMesh, 1, MatSteel);
	}
	else
	{
		AssignMatOrFallback(PumpNozzleMesh, MatPTFE, FLinearColor(0.86f, 0.85f, 0.80f), 0.38f, 0.0f);
	}
	if (SwapMesh(PumpBarrelMesh, TEXT("SM_Tool_Pump_Body"), FVector::ZeroVector, FRotator::ZeroRotator))
	{
		ApplySlotMat(PumpBarrelMesh, 0, MatTeal);
		ApplySlotMat(PumpBarrelMesh, 1, MatPolymer);
		ApplySlotMat(PumpBarrelMesh, 2, MatSteel);
	}
	else
	{
		AssignMatOrFallback(PumpBarrelMesh, MatTeal, FLinearColor(0.035f, 0.32f, 0.42f), 0.30f, 0.86f);
	}
	if (SwapMesh(PumpPlungerMesh, TEXT("SM_Tool_Pump_Plunger"), FVector(0.0f, 0.0f, 12.6f), FRotator::ZeroRotator))
	{
		ApplySlotMat(PumpPlungerMesh, 0, MatSteel);
		ApplySlotMat(PumpPlungerMesh, 1, MatPolymer);
	}
	else
	{
		AssignMatOrFallback(PumpPlungerMesh, MatSteel ? MatSteel : MetalMaterial.Get(), FLinearColor(0.66f, 0.69f, 0.74f), 0.24f, 0.96f);
	}

	// --- Tool 6: Copper Desoldering Wick ---
	SwapMesh(WickTipMesh, TEXT("SM_Tool_Wick_Tip"), FVector::ZeroVector, FRotator::ZeroRotator);
	SwapMesh(WickRibbonMesh, TEXT("SM_Tool_Wick_Ribbon"), FVector::ZeroVector, FRotator::ZeroRotator);
	if (SwapMesh(WickSpoolMesh, TEXT("SM_Tool_Wick_Spool"), FVector(0.0f, -5.2f, 1.55f), FRotator::ZeroRotator))
	{
		ApplySlotMat(WickSpoolMesh, 0, MatPolymer);
		ApplySlotMat(WickSpoolMesh, 1, MatBraid);
		ApplySlotMat(WickSpoolMesh, 2, MatBrass ? MatBrass : MatPolymer);
	}
	else
	{
		AssignMatOrFallback(WickSpoolMesh, MatBraid ? MatBraid : CopperMaterial.Get(), FLinearColor(0.78f, 0.50f, 0.20f), 0.28f, 0.92f);
	}
	if (SwapMesh(WickIronAssistMesh, TEXT("SM_Tool_Wick_IronAssist"), FVector(0.0f, 0.1f, 0.12f), FRotator(0.0f, 0.0f, -32.0f)))
	{
		ApplySlotMat(WickIronAssistMesh, 0, MatTip);
		ApplySlotMat(WickIronAssistMesh, 1, MatSteel);
	}
	else
	{
		AssignMatOrFallback(WickIronAssistMesh, MatSteel ? MatSteel : MetalMaterial.Get(), FLinearColor(0.72f, 0.74f, 0.78f), 0.22f, 0.94f);
	}
	AssignMatOrFallback(WickRibbonMesh, MatBraid ? MatBraid : CopperMaterial.Get(), FLinearColor(0.84f, 0.48f, 0.22f), 0.34f, 0.88f);
	if (WickTipMesh)
	{
		UMaterialInterface* BraidParent = MatBraid ? MatBraid : (CopperMaterial ? CopperMaterial.Get() : FallbackBaseMaterial.Get());
		if (BraidParent)
		{
			WickTipMID = WickTipMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BraidParent);
		}
	}

	// --- Tool 7: Rosin Flux Syringe ---
	if (SwapMesh(FluxNeedleMesh, TEXT("SM_Tool_Flux_Needle"), FVector::ZeroVector, FRotator::ZeroRotator))
	{
		ApplySlotMat(FluxNeedleMesh, 0, MatSteel);
		ApplySlotMat(FluxNeedleMesh, 1, MatTeal);
	}
	else
	{
		AssignMatOrFallback(FluxNeedleMesh, MatSteel ? MatSteel : MetalMaterial.Get(), FLinearColor(0.78f, 0.80f, 0.84f), 0.20f, 0.95f);
	}
	if (SwapMesh(FluxBarrelMesh, TEXT("SM_Tool_Flux_Body"), FVector::ZeroVector, FRotator::ZeroRotator))
	{
		ApplySlotMat(FluxBarrelMesh, 0, MatSyringe);
		ApplySlotMat(FluxBarrelMesh, 1, MatPolymer);
		ApplySlotMat(FluxBarrelMesh, 2, MatPolymer);
	}
	else
	{
		AssignMatOrFallback(FluxBarrelMesh, MatFlux, FLinearColor(0.58f, 0.24f, 0.02f), 0.14f, 0.0f);
	}
	if (SwapMesh(FluxPlungerMesh, TEXT("SM_Tool_Flux_Plunger"), FVector(0.0f, 0.0f, 9.35f), FRotator::ZeroRotator))
	{
		ApplySlotMat(FluxPlungerMesh, 0, MatPolymer);
		ApplySlotMat(FluxPlungerMesh, 1, MatRubber);
	}
	else
	{
		AssignMatOrFallback(FluxPlungerMesh, MatPolymer ? MatPolymer : ChassisDarkMaterial.Get(), FLinearColor(0.03f, 0.032f, 0.038f), 0.46f, 0.05f);
	}
	SwapMesh(FluxDropMesh, TEXT("SM_Tool_Flux_Drop"), FVector::ZeroVector, FRotator::ZeroRotator);
	AssignMatOrFallback(FluxDropMesh, MatFlux, FLinearColor(0.58f, 0.24f, 0.02f), 0.14f, 0.0f);

	// --- Tool 8: Precision ESD Tweezers ---
	if (SwapMesh(TweezerArmL, TEXT("SM_Tool_Tweezer_ArmL"), FVector(0.0f, 0.0f, 10.6f), FRotator(-1.6f, 0.0f, 0.0f)))
	{
		ApplySlotMat(TweezerArmL, 0, MatESD);
		ApplySlotMat(TweezerArmL, 1, MatSteel);
	}
	else
	{
		AssignMatOrFallback(TweezerArmL, MatESD ? MatESD : ChassisDarkMaterial.Get(), FLinearColor(0.022f, 0.024f, 0.028f), 0.56f, 0.42f);
	}
	if (SwapMesh(TweezerArmR, TEXT("SM_Tool_Tweezer_ArmR"), FVector(0.0f, 0.0f, 10.6f), FRotator(1.6f, 0.0f, 0.0f)))
	{
		ApplySlotMat(TweezerArmR, 0, MatESD);
		ApplySlotMat(TweezerArmR, 1, MatSteel);
	}
	else
	{
		AssignMatOrFallback(TweezerArmR, MatESD ? MatESD : ChassisDarkMaterial.Get(), FLinearColor(0.022f, 0.024f, 0.028f), 0.56f, 0.42f);
	}
}

void ADesolderToolsActor::AssignMatOrFallback(
	UStaticMeshComponent* Comp,
	UMaterialInterface* Assigned,
	const FLinearColor& Color,
	float Roughness,
	float Metallic,
	const FLinearColor& Emissive)
{
	if (!Comp)
	{
		return;
	}
	if (Assigned)
	{
		Comp->SetMaterial(0, Assigned);
		return;
	}
	if (FallbackBaseMaterial)
	{
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Comp->GetMaterial(0));
		if (!MID)
		{
			MID = Comp->CreateAndSetMaterialInstanceDynamicFromMaterial(0, FallbackBaseMaterial);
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
