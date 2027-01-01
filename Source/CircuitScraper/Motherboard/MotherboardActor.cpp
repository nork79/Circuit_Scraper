// Copyright Epic Games, Inc. All Rights Reserved.

#include "Motherboard/MotherboardActor.h"
#include "Circuit/CircuitGraphComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshResources.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FLinearColor EiaDigitColor(int32 Digit)
	{
		switch (Digit)
		{
		case 0: return FLinearColor(0.02f, 0.02f, 0.02f, 1.0f);  // Black
		case 1: return FLinearColor(0.28f, 0.11f, 0.03f, 1.0f);  // Brown
		case 2: return FLinearColor(0.78f, 0.04f, 0.03f, 1.0f);  // Red
		case 3: return FLinearColor(0.95f, 0.32f, 0.02f, 1.0f);  // Orange
		case 4: return FLinearColor(0.95f, 0.80f, 0.04f, 1.0f);  // Yellow
		case 5: return FLinearColor(0.04f, 0.45f, 0.12f, 1.0f);  // Green
		case 6: return FLinearColor(0.04f, 0.18f, 0.72f, 1.0f);  // Blue
		case 7: return FLinearColor(0.36f, 0.06f, 0.56f, 1.0f);  // Violet
		case 8: return FLinearColor(0.38f, 0.38f, 0.40f, 1.0f);  // Grey
		case 9: return FLinearColor(0.90f, 0.90f, 0.90f, 1.0f);  // White
		default: return FLinearColor(0.76f, 0.58f, 0.16f, 1.0f); // Gold
		}
	}
}

AMotherboardActor::AMotherboardActor()
{
	PrimaryActorTick.bCanEverTick = true;

	BoardRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BoardRoot"));
	SetRootComponent(BoardRoot);

	CircuitGraph = CreateDefaultSubobject<UCircuitGraphComponent>(TEXT("CircuitGraph"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	FallbackCube = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
	FallbackCylinder = CylFinder.Succeeded() ? CylFinder.Object : nullptr;
	FallbackSphere = SphereFinder.Succeeded() ? SphereFinder.Object : nullptr;
	FallbackPlane = PlaneFinder.Succeeded() ? PlaneFinder.Object : nullptr;
	FallbackBaseMaterial = BasicMatFinder.Succeeded() ? BasicMatFinder.Object : nullptr;

	// 4 brass standoffs near NES board corners (~24.5 x 14.8 cm) resting flush on ESD mat (Z = 0.0 cm)
	const FVector2D Standoffs[] = {
		FVector2D(-10.8f, -6.2f), FVector2D(10.8f, -6.2f),
		FVector2D(-10.8f,  6.2f), FVector2D(10.8f,  6.2f)
	};
	for (int32 i = 0; i < 4; ++i)
	{
		UStaticMeshComponent* St = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Standoff_%d"), i));
		St->SetupAttachment(BoardRoot);
		St->SetStaticMesh(FallbackCylinder);
		St->SetRelativeLocation(FVector(Standoffs[i].X, Standoffs[i].Y, StandoffHeightZ * 0.5f));
		St->SetRelativeScale3D(FVector(0.0085f, 0.0085f, StandoffHeightZ / 100.0f));
		St->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StandoffMeshes.Add(St);
	}

	PCBSubstrateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PCBSubstrate"));
	PCBSubstrateMesh->SetupAttachment(BoardRoot);
	PCBSubstrateMesh->SetRelativeLocation(FVector(0.0f, 0.0f, StandoffHeightZ));
	PCBSubstrateMesh->SetMobility(EComponentMobility::Movable);
	PCBSubstrateMesh->SetCollisionProfileName(TEXT("BlockAll"));

	THTPadCircleISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("THTPadCircleISM"));
	THTPadCircleISM->SetupAttachment(BoardRoot);
	THTPadCircleISM->SetMobility(EComponentMobility::Movable);
	THTPadCircleISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	THTPadCircleISM->SetCastShadow(false);
	THTPadCircleISM->NumCustomDataFloats = 10;

	THTPadRectISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("THTPadRectISM"));
	THTPadRectISM->SetupAttachment(BoardRoot);
	THTPadRectISM->SetMobility(EComponentMobility::Movable);
	THTPadRectISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	THTPadRectISM->SetCastShadow(false);
	THTPadRectISM->NumCustomDataFloats = 10;

	THTComponentLeadISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("THTComponentLeadISM"));
	THTComponentLeadISM->SetupAttachment(BoardRoot);
	THTComponentLeadISM->SetMobility(EComponentMobility::Movable);
	THTComponentLeadISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	THTComponentLeadISM->SetCastShadow(true);

	C1ScorchMarkMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("C1_ScorchMark"));
	C1ScorchMarkMesh->SetupAttachment(BoardRoot);
	C1ScorchMarkMesh->SetStaticMesh(FallbackPlane ? FallbackPlane.Get() : FallbackCylinder.Get());
	C1ScorchMarkMesh->SetRelativeLocation(FVector(6.9f, 4.1f, PCBTopZ + 0.015f));
	C1ScorchMarkMesh->SetRelativeScale3D(FVector(0.024f, 0.024f, 1.0f));
	C1ScorchMarkMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C1ScorchMarkMesh->SetCastShadow(false);

	BurnScorchBottomMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BurnScorchBottom"));
	BurnScorchBottomMesh->SetupAttachment(BoardRoot);
	BurnScorchBottomMesh->SetStaticMesh(FallbackPlane ? FallbackPlane.Get() : FallbackCylinder.Get());
	BurnScorchBottomMesh->SetRelativeLocation(FVector(6.9f, 4.1f, StandoffHeightZ - 0.015f));
	BurnScorchBottomMesh->SetRelativeRotation(FRotator(180.0f, 0.0f, 0.0f));
	BurnScorchBottomMesh->SetRelativeScale3D(FVector(0.020f, 0.020f, 1.0f));
	BurnScorchBottomMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BurnScorchBottomMesh->SetCastShadow(false);
	BurnScorchBottomMesh->SetVisibility(false);

	BurnEmberCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BurnEmberCore"));
	BurnEmberCoreMesh->SetupAttachment(BoardRoot);
	BurnEmberCoreMesh->SetStaticMesh(FallbackSphere ? FallbackSphere.Get() : FallbackCylinder.Get());
	BurnEmberCoreMesh->SetRelativeScale3D(FVector(0.0045f, 0.0045f, 0.0022f));
	BurnEmberCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BurnEmberCoreMesh->SetCastShadow(false);
	BurnEmberCoreMesh->SetVisibility(false);

	BurnEmberLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BurnEmberLight"));
	BurnEmberLight->SetupAttachment(BurnEmberCoreMesh);
	BurnEmberLight->SetRelativeLocation(FVector(0.0f, 0.0f, 0.55f));
	BurnEmberLight->SetMobility(EComponentMobility::Movable);
	BurnEmberLight->SetIntensityUnits(ELightUnits::Lumens);
	BurnEmberLight->SetIntensity(0.0f);
	BurnEmberLight->SetAttenuationRadius(6.5f);
	BurnEmberLight->SetLightColor(FLinearColor(1.0f, 0.34f, 0.06f));
	BurnEmberLight->SetCastShadows(false);
	BurnEmberLight->SetVisibility(false);

	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* Blister = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("BurnBlister_%d"), i));
		Blister->SetupAttachment(BoardRoot);
		Blister->SetStaticMesh(FallbackSphere ? FallbackSphere.Get() : FallbackCube.Get());
		Blister->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Blister->SetCastShadow(false);
		Blister->SetVisibility(false);
		BurnBlisterMeshes.Add(Blister);
	}

	StatusLEDMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StatusLED"));
	StatusLEDMesh->SetupAttachment(BoardRoot);
	StatusLEDMesh->SetStaticMesh(FallbackCylinder);
	StatusLEDMesh->SetRelativeLocation(FVector(-9.5f, 5.2f, PCBTopZ + 0.14f));
	StatusLEDMesh->SetRelativeScale3D(FVector(0.0052f, 0.0052f, 0.0028f));
	StatusLEDMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	StatusLEDLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLEDLight"));
	StatusLEDLight->SetupAttachment(StatusLEDMesh);
	StatusLEDLight->SetRelativeLocation(FVector(0.0f, 0.0f, 1.2f));
	StatusLEDLight->SetMobility(EComponentMobility::Movable);
	StatusLEDLight->SetIntensityUnits(ELightUnits::Lumens);
	StatusLEDLight->SetIntensity(8.0f);
	StatusLEDLight->SetAttenuationRadius(18.0f);
	StatusLEDLight->SetCastShadows(false);

	HoverRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HoverRing"));
	HoverRingMesh->SetupAttachment(BoardRoot);
	HoverRingMesh->SetStaticMesh(FallbackPlane ? FallbackPlane.Get() : FallbackCylinder.Get());
	HoverRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HoverRingMesh->SetCastShadow(false);
	HoverRingMesh->SetTranslucentSortPriority(10);
	HoverRingMesh->SetVisibility(false);
}

void AMotherboardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildBoardFromJson();
	UpdateBoardVisualState();
}

void AMotherboardActor::BeginPlay()
{
	Super::BeginPlay();
	BaseActorLocation = GetActorLocation();
	bHasBaseLocation = true;
	// PIE duplicates the placed meshes and array lengths, but not the native pad
	// coordinates or lookup maps populated by OnConstruction. Restore them together.
	if (DynamicPartMeshes.IsEmpty() || PadsByComponent.IsEmpty())
	{
		RebuildBoardFromJson();
	}
	if (PadVisualBindings.Num() != AllPads.Num())
	{
		RebuildThroughHolePadVisuals();
	}
	EnsureBurnVFXAssetsLoaded();
	InitializeBurnVFXPools();
	InitializeDesolderVisualPools();
	UpdateBoardVisualState();
}

FMotherboardInfo AMotherboardActor::GetBoardInfoForProfile(EMotherboardProfile Profile)
{
	FMotherboardInfo Info;
	Info.SymptomBrief = TEXT("Opens powered off • No faults");
	if (Profile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		Info.Profile = EMotherboardProfile::ASUS_ROG_Z790;
		Info.BoardId = TEXT("ASUS_ROG_Z790");
		Info.ShortCode = TEXT("02");
		Info.DisplayName = TEXT("ASUS ROG STRIX Z790-E GAMING");
		Info.Subtitle = TEXT("ATX // LGA1700 // DDR5 // 12-PH VRM");
		Info.EraBadge = TEXT("MODERN SMD");
		Info.DimensionsLabel = TEXT("300x240mm ATX");
		Info.PartsSummary = TEXT("139 Parts • 432 Pins");
		Info.GroundNetName = TEXT("GND");
		Info.GroundPadRef = TEXT("TP_GND.1");
		Info.PrimaryFaultRef = TEXT("PC14");
		Info.AccentColor = FLinearColor(0.92f, 0.14f, 0.20f, 1.0f);
		Info.JsonRelativePath = TEXT("Data/ASUS_ROG_Z790.json");
		return Info;
	}

	Info.Profile = EMotherboardProfile::NES_CPU_07;
	Info.BoardId = TEXT("NES_CPU_07");
	Info.ShortCode = TEXT("01");
	Info.DisplayName = TEXT("NES-001 (NES-CPU-07)");
	Info.Subtitle = TEXT("OPENTENDO // RP2A03 // RP2C02");
	Info.EraBadge = TEXT("RETRO THT");
	Info.DimensionsLabel = TEXT("245x148mm L-PCB");
	Info.PartsSummary = TEXT("99 Parts • 607 Pins");
	Info.GroundNetName = TEXT("/GND");
	Info.GroundPadRef = TEXT("P3.6");
	Info.PrimaryFaultRef = TEXT("C1");
	Info.AccentColor = FLinearColor(0.14f, 0.90f, 0.45f, 1.0f);
	Info.JsonRelativePath = TEXT("Data/NES_CPU_07.json");
	return Info;
}

TArray<FMotherboardInfo> AMotherboardActor::GetAvailableMotherboards()
{
	return {
		GetBoardInfoForProfile(EMotherboardProfile::NES_CPU_07),
		GetBoardInfoForProfile(EMotherboardProfile::ASUS_ROG_Z790)
	};
}

FMotherboardInfo AMotherboardActor::GetActiveBoardInfo() const
{
	return GetBoardInfoForProfile(ActiveBoardProfile);
}

bool AMotherboardActor::SwitchMotherboard(EMotherboardProfile NewProfile)
{
	if (!bHasBaseLocation)
	{
		BaseActorLocation = GetActorLocation();
		bHasBaseLocation = true;
	}

	SetBoardFlipped(false, true);
	ActiveBoardProfile = NewProfile;

	if (CircuitGraph)
	{
		CircuitGraph->LoadBoardProfile(NewProfile);
	}

	RebuildBoardFromJson();
	UpdateBoardVisualState();

#if WITH_EDITOR
	FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	FlushRenderingCommands();

	return DynamicPartMeshes.Num() > 0;
}

void AMotherboardActor::EnsureASUSAssetsLoaded()
{
	auto LoadMeshIfNull = [](TObjectPtr<UStaticMesh>& Slot, const TCHAR* Name)
	{
		if (!Slot)
		{
			const FString Path = FString::Printf(TEXT("/Game/Meshes/ASUS/%s.%s"), Name, Name);
			Slot = LoadObject<UStaticMesh>(nullptr, *Path);
		}
	};
	auto LoadMatIfNull = [](TObjectPtr<UMaterialInterface>& Slot, const TCHAR* Name)
	{
		if (!Slot)
		{
			const FString Path = FString::Printf(TEXT("/Game/Materials/%s.%s"), Name, Name);
			Slot = LoadObject<UMaterialInterface>(nullptr, *Path);
		}
	};

	LoadMeshIfNull(MeshASUSPCB, TEXT("SM_ASUS_PCB"));
	LoadMeshIfNull(MeshASUSLGA1700, TEXT("SM_ASUS_LGA1700"));
	LoadMeshIfNull(MeshASUSVRMIOShroud, TEXT("SM_ASUS_VRM_IO_Shroud"));
	LoadMeshIfNull(MeshASUSVRMTopHeatsink, TEXT("SM_ASUS_VRM_TopHeatsink"));
	LoadMeshIfNull(MeshASUSPCHArmor, TEXT("SM_ASUS_PCH_Armor"));
	LoadMeshIfNull(MeshASUSM2Heatsink, TEXT("SM_ASUS_M2_Heatsink"));
	LoadMeshIfNull(MeshASUSDDR5Slot, TEXT("SM_ASUS_DDR5_Slot"));
	LoadMeshIfNull(MeshASUSPCIeSafeSlot, TEXT("SM_ASUS_PCIe_SafeSlot"));
	LoadMeshIfNull(MeshASUSPCIex1, TEXT("SM_ASUS_PCIe_x1"));
	LoadMeshIfNull(MeshASUSATX24, TEXT("SM_ASUS_ATX24"));
	LoadMeshIfNull(MeshASUSEPS8, TEXT("SM_ASUS_EPS8"));
	LoadMeshIfNull(MeshASUSVRMChoke, TEXT("SM_ASUS_VRM_Choke"));
	LoadMeshIfNull(MeshASUSDrMOS, TEXT("SM_ASUS_DrMOS"));
	LoadMeshIfNull(MeshASUSSolidCap, TEXT("SM_ASUS_SolidCap"));
	LoadMeshIfNull(MeshASUSSolidCapFault, TEXT("SM_ASUS_SolidCap_Fault"));
	LoadMeshIfNull(MeshASUSICQFP, TEXT("SM_ASUS_IC_QFP"));
	LoadMeshIfNull(MeshASUSICSOIC8, TEXT("SM_ASUS_IC_SOIC8"));
	LoadMeshIfNull(MeshASUSSMDResistor, TEXT("SM_ASUS_SMD_Resistor"));
	LoadMeshIfNull(MeshASUSSMDCap, TEXT("SM_ASUS_SMD_Cap"));
	LoadMeshIfNull(MeshASUSSMDFuse, TEXT("SM_ASUS_SMD_Fuse"));
	LoadMeshIfNull(MeshASUSCMOSBattery, TEXT("SM_ASUS_CMOS_Battery"));
	LoadMeshIfNull(MeshASUSSATAPort, TEXT("SM_ASUS_SATA_Port"));
	LoadMeshIfNull(MeshASUSUSBHeader, TEXT("SM_ASUS_USB_Header"));
	LoadMeshIfNull(MeshASUSCrystalSMD, TEXT("SM_ASUS_Crystal_SMD"));
	LoadMeshIfNull(MeshASUSTestPad, TEXT("SM_ASUS_TestPad"));

	LoadMatIfNull(ASUSPCBMaterial, TEXT("MI_ASUS_PCB"));
	LoadMatIfNull(ASUSHeatsinkMaterial, TEXT("MI_ASUS_Heatsink"));
	LoadMatIfNull(ASUSSolidCapMaterial, TEXT("MI_ASUS_SolidCap"));
	LoadMatIfNull(ASUSSolidCapFaultMaterial, TEXT("MI_ASUS_SolidCapFault"));
	LoadMatIfNull(ASUSICTopMaterial, TEXT("MI_ASUS_IC_Top"));
	LoadMatIfNull(ASUSChokeMaterial, TEXT("MI_ASUS_Choke"));
	LoadMatIfNull(ASUSScorchMarkMaterial, TEXT("MI_ASUS_ScorchMark"));
	LoadMatIfNull(ASUSROGAccentMaterial, TEXT("MI_ASUS_ROGAccent"));
	LoadMatIfNull(ASUSPolymerMaterial, TEXT("MI_ASUS_Polymer"));
	LoadMatIfNull(ASUSCeramicTanMaterial, TEXT("MI_ASUS_CeramicTan"));
}

void AMotherboardActor::EnsureBurnVFXAssetsLoaded()
{
	auto LoadMatIfNull = [](TObjectPtr<UMaterialInterface>& Slot, const TCHAR* Name)
	{
		if (!Slot)
		{
			const FString Path = FString::Printf(TEXT("/Game/Materials/%s.%s"), Name, Name);
			Slot = LoadObject<UMaterialInterface>(nullptr, *Path);
		}
	};
	LoadMatIfNull(BurnScorchMaterial, TEXT("M_BurnScorch"));
	LoadMatIfNull(BurnSmokeMaterial, TEXT("M_BurnSmoke"));
	LoadMatIfNull(BurnSparkMaterial, TEXT("M_BurnSpark"));
	LoadMatIfNull(CharredComponentMaterial, TEXT("M_CharredComponent"));
}

void AMotherboardActor::EnsureDesolderAssetsLoaded()
{
	auto LoadMatIfNull = [](TObjectPtr<UMaterialInterface>& Slot, const TCHAR* Name)
	{
		if (!Slot)
		{
			const FString Path = FString::Printf(TEXT("/Game/Materials/%s.%s"), Name, Name);
			Slot = LoadObject<UMaterialInterface>(nullptr, *Path);
		}
	};
	LoadMatIfNull(SolderJointMaterial, TEXT("M_SolderJoint"));
	LoadMatIfNull(FluxPuddleMaterial, TEXT("M_FluxPuddle"));
	LoadMatIfNull(SolderDropletMaterial, TEXT("M_SolderDroplet"));
	LoadMatIfNull(ToolReticleMaterial, TEXT("M_ToolReticleRing"));
}

void AMotherboardActor::EnsureThroughHoleAssetsLoaded()
{
	auto LoadMeshIfNull = [](TObjectPtr<UStaticMesh>& Slot, const TCHAR* Path)
	{
		if (!Slot)
		{
			Slot = LoadObject<UStaticMesh>(nullptr, Path);
		}
	};
	auto LoadMatIfNull = [](TObjectPtr<UMaterialInterface>& Slot, const TCHAR* Path)
	{
		if (!Slot)
		{
			Slot = LoadObject<UMaterialInterface>(nullptr, Path);
		}
	};
	LoadMeshIfNull(MeshCeramicDiscP5, TEXT("/Game/Meshes/NES/SM_NES_CeramicDisc_P5.SM_NES_CeramicDisc_P5"));
	LoadMeshIfNull(MeshTHTPadCircle, TEXT("/Game/Meshes/Pads/SM_THT_Pad_Circle.SM_THT_Pad_Circle"));
	LoadMeshIfNull(MeshTHTPadRect, TEXT("/Game/Meshes/Pads/SM_THT_Pad_Rect.SM_THT_Pad_Rect"));
	LoadMeshIfNull(MeshTHTLead, TEXT("/Game/Meshes/Pads/SM_THT_Lead.SM_THT_Lead"));
	LoadMatIfNull(ThroughHolePadMaterial, TEXT("/Game/Materials/M_ThroughHolePad.M_ThroughHolePad"));
	LoadMatIfNull(THTLeadMaterial, TEXT("/Game/Materials/M_THTLead.M_THTLead"));
}

void AMotherboardActor::InitializeBurnVFXPools()
{
	if (bVFXPoolsInitialized || !GetWorld())
	{
		return;
	}
	bVFXPoolsInitialized = true;
	EnsureBurnVFXAssetsLoaded();

	UMaterialInterface* SmokeBase = BurnSmokeMaterial ? BurnSmokeMaterial.Get() : FallbackBaseMaterial.Get();
	UMaterialInterface* SparkBase = BurnSparkMaterial ? BurnSparkMaterial.Get() : FallbackBaseMaterial.Get();

	SmokePuffs.Reset();
	for (int32 i = 0; i < 12; ++i)
	{
		UStaticMeshComponent* PuffMesh = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("BurnSmokePuff_%d"), i));
		if (!PuffMesh) continue;
		PuffMesh->SetupAttachment(BoardRoot);
		PuffMesh->SetMobility(EComponentMobility::Movable);
		PuffMesh->SetStaticMesh(FallbackPlane ? FallbackPlane.Get() : FallbackSphere.Get());
		PuffMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PuffMesh->SetCastShadow(false);
		PuffMesh->SetVisibility(false);
		PuffMesh->RegisterComponent();

		FSmokePuffState State;
		State.Mesh = PuffMesh;
		if (SmokeBase)
		{
			State.MID = PuffMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, SmokeBase);
		}
		SmokePuffs.Add(State);
		ResetSmokePuff(i, true);
	}

	SparkPool.Reset();
	for (int32 i = 0; i < 6; ++i)
	{
		UStaticMeshComponent* SparkMesh = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("BurnSpark_%d"), i));
		if (!SparkMesh) continue;
		SparkMesh->SetupAttachment(BoardRoot);
		SparkMesh->SetMobility(EComponentMobility::Movable);
		SparkMesh->SetStaticMesh(FallbackCube ? FallbackCube.Get() : FallbackSphere.Get());
		SparkMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SparkMesh->SetCastShadow(false);
		SparkMesh->SetVisibility(false);
		SparkMesh->RegisterComponent();

		FSparkState State;
		State.Mesh = SparkMesh;
		if (SparkBase)
		{
			State.MID = SparkMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, SparkBase);
		}
		SparkPool.Add(State);
	}
}

void AMotherboardActor::ResetSmokePuff(int32 Index, bool bStaggerAge)
{
	if (!SmokePuffs.IsValidIndex(Index))
	{
		return;
	}
	FSmokePuffState& P = SmokePuffs[Index];
	P.Lifetime = FMath::FRandRange(1.5f, 2.7f);
	P.Age = bStaggerAge ? (P.Lifetime * (static_cast<float>(Index) / FMath::Max(1, SmokePuffs.Num()))) : 0.0f;
	P.StartOffset = FVector(FMath::FRandRange(-0.35f, 0.35f), FMath::FRandRange(-0.35f, 0.35f), FMath::FRandRange(0.05f, 0.25f));
	P.Velocity = FVector(FMath::FRandRange(-0.65f, 0.65f), FMath::FRandRange(-0.65f, 0.65f), FMath::FRandRange(2.2f, 3.8f));
	P.DriftPhase = FMath::FRandRange(0.0f, TWO_PI);
	P.MaxScale = FMath::FRandRange(0.016f, 0.028f);
}

void AMotherboardActor::SpawnSparkBurst(const FVector& BurnWorldPos)
{
	const int32 BurstCount = FMath::RandRange(3, FMath::Min(6, SparkPool.Num()));
	int32 Spawned = 0;
	for (FSparkState& S : SparkPool)
	{
		if (Spawned >= BurstCount) break;
		S.bActive = true;
		S.Age = 0.0f;
		S.Lifetime = FMath::FRandRange(0.22f, 0.40f);
		S.PosWorld = BurnWorldPos + FVector(FMath::FRandRange(-0.18f, 0.18f), FMath::FRandRange(-0.18f, 0.18f), 0.10f);
		const float Angle = FMath::FRandRange(0.0f, TWO_PI);
		const float HorizSpeed = FMath::FRandRange(6.0f, 16.0f);
		S.VelWorld = FVector(FMath::Cos(Angle) * HorizSpeed, FMath::Sin(Angle) * HorizSpeed, FMath::FRandRange(12.0f, 26.0f));
		if (S.Mesh)
		{
			S.Mesh->SetVisibility(true);
		}
		++Spawned;
	}
	SparkFlashBoost = 6.5f * ActiveBurnIntensity;
}

void AMotherboardActor::TickBurnVFX(float DeltaTime)
{
	VFXElapsedTime += DeltaTime;
	SparkFlashBoost = FMath::FInterpTo(SparkFlashBoost, 0.0f, DeltaTime, 10.0f);

	const bool bPowered = IsBoardPowered();
	if (ActiveBurnIntensity <= 0.05f)
	{
		for (FSmokePuffState& P : SmokePuffs)
		{
			if (P.Mesh && P.Mesh->IsVisible()) P.Mesh->SetVisibility(false);
		}
		for (FSparkState& S : SparkPool)
		{
			S.bActive = false;
			if (S.Mesh && S.Mesh->IsVisible()) S.Mesh->SetVisibility(false);
		}
		if (BurnEmberLight && BurnEmberLight->IsVisible())
		{
			BurnEmberLight->SetIntensity(0.0f);
			BurnEmberLight->SetVisibility(false);
		}
		return;
	}

	const FVector BurnWorldPos = GetActorTransform().TransformPosition(ActiveBurnLocalPos);

	// 1. Flickering thermal ember light & core
	const float Flicker = 0.65f + 0.35f * (FMath::Sin(VFXElapsedTime * 11.3f) * 0.55f + FMath::Sin(VFXElapsedTime * 27.1f) * 0.45f);
	if (BurnEmberLight)
	{
		const float TargetIntensity = ((bPowered ? (2.6f + 1.5f * Flicker) : 0.15f) * ActiveBurnIntensity) + SparkFlashBoost;
		BurnEmberLight->SetVisibility(bPowered || SparkFlashBoost > 0.1f || ActiveBurnIntensity > 0.7f);
		BurnEmberLight->SetIntensity(TargetIntensity);
	}
	if (BurnEmberCoreMesh)
	{
		BurnEmberCoreMesh->SetVisibility(bPowered && ActiveBurnIntensity >= 0.45f);
		if (bPowered && ActiveBurnIntensity >= 0.45f)
		{
			const float CoreScale = (0.0038f + 0.0012f * Flicker) * FMath::Lerp(0.65f, 1.0f, ActiveBurnIntensity);
			BurnEmberCoreMesh->SetRelativeScale3D(FVector(CoreScale, CoreScale, CoreScale * 0.45f));
			if (UMaterialInstanceDynamic* CoreMID = Cast<UMaterialInstanceDynamic>(BurnEmberCoreMesh->GetMaterial(0)))
			{
				const float EmScale = (3.5f + 2.5f * Flicker) * ActiveBurnIntensity + SparkFlashBoost * 1.4f;
				CoreMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(EmScale * 1.8f, EmScale * 0.42f, EmScale * 0.05f));
			}
		}
	}

	// 2. World-up rising translucent smoke plumes (billboarded softly toward player camera when available)
	FVector CamLoc = BurnWorldPos + FVector(0.0f, 30.0f, 25.0f);
	if (const UWorld* World = GetWorld())
	{
		if (const APlayerController* PC = World->GetFirstPlayerController())
		{
			FRotator CamRot;
			PC->GetPlayerViewPoint(CamLoc, CamRot);
		}
	}

	const float BaseOpacity = (bPowered ? 0.36f : 0.14f) * ActiveBurnIntensity;
	for (int32 i = 0; i < SmokePuffs.Num(); ++i)
	{
		FSmokePuffState& P = SmokePuffs[i];
		if (!P.Mesh) continue;
		P.Age += DeltaTime;
		if (P.Age >= P.Lifetime)
		{
			ResetSmokePuff(i, false);
		}
		const float T = FMath::Clamp(P.Age / FMath::Max(0.01f, P.Lifetime), 0.0f, 1.0f);
		const float CurlX = FMath::Sin(VFXElapsedTime * 1.7f + P.DriftPhase + T * 3.8f) * (0.28f + 0.95f * T);
		const float CurlY = FMath::Cos(VFXElapsedTime * 1.3f + P.DriftPhase + T * 3.1f) * (0.28f + 0.85f * T);
		// Always rise along world +Z so smoke goes up even when PCB is flipped
		const FVector PuffWorld = BurnWorldPos + P.StartOffset + P.Velocity * P.Age + FVector(CurlX, CurlY, 0.0f);
		const float Scale = FMath::Lerp(0.0045f, P.MaxScale * FMath::Lerp(0.6f, 1.15f, ActiveBurnIntensity), FMath::Pow(T, 0.72f));
		const float BellAlpha = FMath::Sin(T * PI) * (1.0f - T * 0.25f);

		const FVector ToCam = (CamLoc - PuffWorld).GetSafeNormal();
		FRotator BillRot = FRotationMatrix::MakeFromZ(ToCam).Rotator();
		BillRot.Roll += VFXElapsedTime * 12.0f + P.DriftPhase * 57.3f;

		P.Mesh->SetVisibility(true);
		P.Mesh->SetWorldLocationAndRotation(PuffWorld, BillRot);
		P.Mesh->SetWorldScale3D(FVector(Scale, Scale, Scale));
		if (P.MID)
		{
			P.MID->SetScalarParameterValue(TEXT("Opacity"), BaseOpacity * BellAlpha);
		}
	}

	// 3. Intermittent electrical micro-sparks (only when powered & active burn)
	if (bPowered && ActiveBurnIntensity >= 0.45f)
	{
		NextSparkBurstTimer -= DeltaTime;
		if (NextSparkBurstTimer <= 0.0f)
		{
			SpawnSparkBurst(BurnWorldPos);
			NextSparkBurstTimer = FMath::Lerp(2.4f, 0.85f, ActiveBurnIntensity) * FMath::FRandRange(0.7f, 1.4f);
		}
	}

	for (FSparkState& S : SparkPool)
	{
		if (!S.bActive || !S.Mesh) continue;
		S.Age += DeltaTime;
		if (S.Age >= S.Lifetime)
		{
			S.bActive = false;
			S.Mesh->SetVisibility(false);
			continue;
		}
		S.VelWorld.Z -= 95.0f * DeltaTime;
		S.PosWorld += S.VelWorld * DeltaTime;
		const float T = S.Age / FMath::Max(0.01f, S.Lifetime);
		const FVector Dir = S.VelWorld.GetSafeNormal();
		const float StreakLen = FMath::Lerp(0.0085f, 0.0025f, T);
		const float Thick = FMath::Lerp(0.0014f, 0.0005f, T);
		S.Mesh->SetWorldLocationAndRotation(S.PosWorld, FRotationMatrix::MakeFromX(Dir).Rotator());
		S.Mesh->SetWorldScale3D(FVector(StreakLen, Thick, Thick));
		if (S.MID)
		{
			S.MID->SetScalarParameterValue(TEXT("EmissiveBoost"), (1.0f - T) * 1.4f * ActiveBurnIntensity);
		}
	}
}

void AMotherboardActor::RestoreCharredComponent()
{
	if (CurrentlyCharredDesignator.IsNone())
	{
		return;
	}
	if (TObjectPtr<UStaticMeshComponent>* MeshCompPtr = NamedComponentMeshes.Find(CurrentlyCharredDesignator))
	{
		if (const FOriginalComponentVisual* Orig = OriginalComponentVisuals.Find(CurrentlyCharredDesignator))
		{
			if (Orig->Mesh)
			{
				(*MeshCompPtr)->SetStaticMesh(Orig->Mesh);
			}
			for (int32 Slot = 0; Slot < Orig->Materials.Num(); ++Slot)
			{
				(*MeshCompPtr)->SetMaterial(Slot, Orig->Materials[Slot]);
			}
		}
	}
	CurrentlyCharredDesignator = NAME_None;
}

FBoardProblem AMotherboardActor::GenerateRandomProblem(EProblemDifficultyFilter DifficultyFilter, int32 Seed)
{
	if (!CircuitGraph)
	{
		return FBoardProblem();
	}
	RestoreAllRemovedComponentsSilent();
	ResetAllDesolderStates();
	const FBoardProblem Prob = CircuitGraph->GenerateRandomProblem(DifficultyFilter, Seed);
	UpdateBoardVisualState();
	return Prob;
}

bool AMotherboardActor::RepairActiveProblem()
{
	if (!CircuitGraph)
	{
		return false;
	}
	RestoreAllRemovedComponentsSilent();
	ResetAllDesolderStates();
	const bool bOk = CircuitGraph->RepairActiveProblem();
	UpdateBoardVisualState();
	return bOk;
}

bool AMotherboardActor::ResetBoardToWorkingCondition()
{
	if (!CircuitGraph)
	{
		return false;
	}

	SetBoardFlipped(false, /*bInstant=*/true);

	for (FSolderDropletAnim& D : ActiveDroplets)
	{
		D.bActive = false;
		D.bIsBridge = false;
		if (D.Mesh)
		{
			D.Mesh->SetVisibility(false);
		}
	}

	RestoreAllRemovedComponentsSilent();

	for (const auto& Pair : NamedComponentMeshes)
	{
		const FName Designator = Pair.Key;
		UStaticMeshComponent* Comp = Pair.Value.Get();
		if (!Comp)
		{
			continue;
		}
		Comp->AttachToComponent(BoardRoot, FAttachmentTransformRules::KeepWorldTransform);
		if (const FVector* OrigLoc = OriginalComponentRelLocations.Find(Designator))
		{
			Comp->SetRelativeLocation(*OrigLoc);
		}
		if (const FRotator* OrigRot = OriginalComponentRelRotations.Find(Designator))
		{
			Comp->SetRelativeRotation(*OrigRot);
		}
		Comp->SetVisibility(true, true);
		Comp->SetCollisionProfileName(TEXT("BlockAll"));
	}

	ActiveReworkHighlightComp = NAME_None;
	ResetAllDesolderStates();
	SetHoveredPrimitive(nullptr);

	SparkFlashBoost = 0.0f;
	ActiveBurnIntensity = 0.0f;

	CircuitGraph->ResetToWorkingCondition();
	UpdateBoardVisualState();
	return true;
}

bool AMotherboardActor::SubmitProblemDiagnosis(FName GuessedDesignator)
{
	if (!CircuitGraph)
	{
		return false;
	}
	const bool bCorrect = CircuitGraph->SubmitDiagnosis(GuessedDesignator);
	UpdateBoardVisualState();
	return bCorrect;
}

void AMotherboardActor::SetProblemSolutionRevealed(bool bRevealed)
{
	if (CircuitGraph)
	{
		CircuitGraph->SetSolutionRevealed(bRevealed);
	}
}

FBoardProblem AMotherboardActor::GetActiveProblem() const
{
	return CircuitGraph ? CircuitGraph->GetActiveProblem() : FBoardProblem();
}

bool AMotherboardActor::GetActiveFaultWorldLocation(FVector& OutLocation) const
{
	if (!CircuitGraph)
	{
		return false;
	}
	const FName FaultRef = CircuitGraph->GetActiveProblem().FaultDesignator;
	if (FaultRef.IsNone())
	{
		return false;
	}
	if (const TObjectPtr<UStaticMeshComponent>* CompPtr = NamedComponentMeshes.Find(FaultRef))
	{
		if (*CompPtr)
		{
			OutLocation = (*CompPtr)->GetComponentLocation();
			return true;
		}
	}
	return GetPadWorldLocation(FaultRef, OutLocation);
}

void AMotherboardActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TickBurnVFX(DeltaTime);
	TickDesolderSimulation(DeltaTime);

	if (FMath::IsNearlyEqual(CurrentFlipRoll, TargetFlipRoll, 0.05f))
	{
		if (CurrentFlipRoll != TargetFlipRoll)
		{
			CurrentFlipRoll = TargetFlipRoll;
			const float Alpha = CurrentFlipRoll / 180.0f;
			SetActorLocationAndRotation(
				BaseActorLocation + FVector(0.0f, 0.0f, Alpha * 2.75f),
				FRotator(0.0f, 0.0f, CurrentFlipRoll));
		}
		return;
	}

	CurrentFlipRoll = FMath::FInterpTo(CurrentFlipRoll, TargetFlipRoll, DeltaTime, 14.0f);
	if (FMath::IsNearlyEqual(CurrentFlipRoll, TargetFlipRoll, 0.1f))
	{
		CurrentFlipRoll = TargetFlipRoll;
	}
	const float Alpha = FMath::Clamp(CurrentFlipRoll / 180.0f, 0.0f, 1.0f);
	const float LiftZ = Alpha * 2.75f + FMath::Sin(Alpha * PI) * 2.5f;
	SetActorLocationAndRotation(
		BaseActorLocation + FVector(0.0f, 0.0f, LiftZ),
		FRotator(0.0f, 0.0f, CurrentFlipRoll));
}

void AMotherboardActor::ToggleFlipBoard()
{
	SetBoardFlipped(!bIsFlipped, false);
}

void AMotherboardActor::SetBoardFlipped(bool bFlipped, bool bInstant)
{
	if (!bHasBaseLocation)
	{
		BaseActorLocation = GetActorLocation();
		bHasBaseLocation = true;
	}
	bIsFlipped = bFlipped;
	TargetFlipRoll = bFlipped ? 180.0f : 0.0f;
	if (bInstant)
	{
		CurrentFlipRoll = TargetFlipRoll;
		SetActorLocationAndRotation(
			BaseActorLocation + FVector(0.0f, 0.0f, bFlipped ? 2.75f : 0.0f),
			FRotator(0.0f, 0.0f, CurrentFlipRoll));
	}
}

void AMotherboardActor::ClearDynamicComponents()
{
	for (UStaticMeshComponent* Comp : DynamicPartMeshes)
	{
		if (Comp)
		{
			Comp->DestroyComponent();
		}
	}
	DynamicPartMeshes.Empty();
	NamedComponentMeshes.Empty();
	OriginalComponentVisuals.Empty();
	CurrentlyCharredDesignator = NAME_None;
	InteractiveLookup.Empty();
	InteractiveDesignators.Empty();
	AllPads.Empty();
	PadSolderStates.Empty();
	PadVisualBindings.Empty();
	if (THTPadCircleISM) THTPadCircleISM->ClearInstances();
	if (THTPadRectISM) THTPadRectISM->ClearInstances();
	if (THTComponentLeadISM) THTComponentLeadISM->ClearInstances();
	RemovedComponents.Empty();
	ActiveComponentAnims.Empty();
	BenchDroppedComponents.Empty();
	PendingSolderComponents.Empty();
	TweezerGrabState = FTweezerGrabState();
	ClearCapillaryBridges();
	for (FSolderDropletAnim& D : ActiveDroplets)
	{
		D.bActive = false;
		D.bIsBridge = false;
		if (D.Mesh) D.Mesh->SetVisibility(false);
	}
	OriginalComponentRelLocations.Empty();
	OriginalComponentRelRotations.Empty();
	ActiveReworkHighlightComp = NAME_None;
	FocusedReworkPad = INDEX_NONE;
	ComponentPadCount = 0;
	TopTraces.Empty();
	BottomTraces.Empty();
	ComponentCategories.Empty();
	PadsByComponent.Empty();
}

UStaticMesh* AMotherboardActor::GetMeshForCategory(const FString& Category, FName Ref) const
{
	// ASUS ROG Z790 modern gaming motherboard meshes
	if (Category == TEXT("asus_lga1700")) return MeshASUSLGA1700.Get();
	if (Category == TEXT("asus_vrm_io")) return MeshASUSVRMIOShroud.Get();
	if (Category == TEXT("asus_vrm_top")) return MeshASUSVRMTopHeatsink.Get();
	if (Category == TEXT("asus_pch_armor")) return MeshASUSPCHArmor.Get();
	if (Category == TEXT("asus_m2_heatsink")) return MeshASUSM2Heatsink.Get();
	if (Category == TEXT("asus_ddr5")) return MeshASUSDDR5Slot.Get();
	if (Category == TEXT("asus_pcie_x16")) return MeshASUSPCIeSafeSlot.Get();
	if (Category == TEXT("asus_pcie_x1")) return MeshASUSPCIex1.Get();
	if (Category == TEXT("asus_atx24")) return MeshASUSATX24.Get();
	if (Category == TEXT("asus_eps8")) return MeshASUSEPS8.Get();
	if (Category == TEXT("asus_choke")) return MeshASUSVRMChoke.Get();
	if (Category == TEXT("asus_drmos")) return MeshASUSDrMOS.Get();
	if (Category == TEXT("asus_solid_cap")) return MeshASUSSolidCap.Get();
	if (Category == TEXT("asus_ic_qfp")) return MeshASUSICQFP.Get();
	if (Category == TEXT("asus_ic_soic8")) return MeshASUSICSOIC8.Get();
	if (Category == TEXT("asus_smd_resistor")) return MeshASUSSMDResistor.Get();
	if (Category == TEXT("asus_smd_cap")) return MeshASUSSMDCap.Get();
	if (Category == TEXT("asus_smd_fuse")) return MeshASUSSMDFuse.Get();
	if (Category == TEXT("asus_cmos_bat")) return MeshASUSCMOSBattery.Get();
	if (Category == TEXT("asus_sata")) return MeshASUSSATAPort.Get();
	if (Category == TEXT("asus_usb_header")) return MeshASUSUSBHeader.Get();
	if (Category == TEXT("asus_crystal_smd")) return MeshASUSCrystalSMD.Get();
	if (Category == TEXT("asus_test_pad")) return MeshASUSTestPad.Get();

	// Authentic NES-001 through-hole meshes
	if (Category == TEXT("ic_dip40")) return MeshDIP40.Get();
	if (Category == TEXT("ic_dip24")) return MeshDIP24.Get();
	if (Category == TEXT("ic_dip20")) return MeshDIP20.Get();
	if (Category == TEXT("ic_dip16")) return MeshDIP16.Get();
	if (Category == TEXT("ic_dip14")) return MeshDIP14.Get();
	if (Category == TEXT("resistor")) return MeshAxialResistor.Get();
	if (Category == TEXT("cap_electrolytic")) return MeshRadialCap.Get();
	if (Category == TEXT("cap_ceramic")) return MeshCeramicDisc.Get();
	if (Category == TEXT("cap_trimmer")) return MeshTrimmerCap.Get();
	if (Category == TEXT("diode")) return MeshAxialDiode.Get();
	if (Category == TEXT("inductor")) return MeshAxialInductor.Get();
	if (Category == TEXT("transistor")) return MeshTransistorTO92.Get();
	if (Category == TEXT("crystal")) return MeshCrystalHC49.Get();
	if (Category == TEXT("resonator")) return MeshResonator3Pin.Get();
	if (Category == TEXT("conn_cart72")) return MeshCartEdge72.Get();
	if (Category == TEXT("conn_exp48")) return MeshExpPort48.Get();
	if (Category == TEXT("conn_rf_mod")) return MeshRFModule.Get();
	if (Category == TEXT("conn_jst7")) return MeshJST7.Get();
	if (Category == TEXT("conn_pwrrst5")) return MeshPwrRst5.Get();
	if (Ref == TEXT("RA1")) return MeshSIP13.Get();
	if (Ref == TEXT("RA2")) return MeshSIP5.Get();
	if (Category == TEXT("diode_array")) return MeshSIP7.Get();
	return MeshCeramicDisc.Get();
}

void AMotherboardActor::ApplyResistorColorBands(UStaticMeshComponent* Comp, float Ohms)
{
	if (!Comp || Ohms <= 0.0f) return;
	if (!AxialResistorMaterial)
	{
		AssignMatOrFallback(Comp, 0, nullptr, FLinearColor(0.68f, 0.50f, 0.30f), 0.42f, 0.04f);
		return;
	}

	// Standard 4-band EIA carbon-film color code
	int32 Exp = 0;
	double Mant = static_cast<double>(Ohms);
	while (Mant >= 100.0 && Exp < 9) { Mant /= 10.0; ++Exp; }
	while (Mant < 10.0 && Exp > -1) { Mant *= 10.0; --Exp; }
	const int32 ValInt = FMath::Clamp(FMath::RoundToInt(Mant), 10, 99);
	const int32 D1 = ValInt / 10;
	const int32 D2 = ValInt % 10;

	UMaterialInstanceDynamic* MID = Comp->CreateAndSetMaterialInstanceDynamicFromMaterial(0, AxialResistorMaterial);
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("BodyColor"), FLinearColor(0.72f, 0.52f, 0.30f, 1.0f));
		MID->SetVectorParameterValue(TEXT("Band1Color"), EiaDigitColor(D1));
		MID->SetVectorParameterValue(TEXT("Band2Color"), EiaDigitColor(D2));
		MID->SetVectorParameterValue(TEXT("Band3Color"), EiaDigitColor(FMath::Clamp(Exp, 0, 9)));
		MID->SetVectorParameterValue(TEXT("Band4Color"), FLinearColor(0.80f, 0.62f, 0.18f, 1.0f)); // Gold 5%
	}
}

void AMotherboardActor::RebuildBoardFromJson()
{
	ClearDynamicComponents();

	const bool bIsASUS = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790);
	const FMotherboardInfo Info = GetActiveBoardInfo();
	if (bIsASUS)
	{
		EnsureASUSAssetsLoaded();
	}
	EnsureThroughHoleAssetsLoaded();

	if (PCBSubstrateMesh)
	{
		UStaticMesh* PCBMesh = bIsASUS ? MeshASUSPCB.Get() : MeshNESPCB.Get();
		UMaterialInterface* PCBMat = bIsASUS ? ASUSPCBMaterial.Get() : PCBMaterial.Get();
		PCBSubstrateMesh->SetStaticMesh(PCBMesh ? PCBMesh : FallbackCube.Get());
		AssignMatOrFallback(PCBSubstrateMesh, 0, PCBMat,
			bIsASUS ? FLinearColor(0.03f, 0.035f, 0.045f) : FLinearColor(0.05f, 0.28f, 0.18f),
			bIsASUS ? 0.52f : 0.48f, bIsASUS ? 0.10f : 0.06f);
	}
	for (UStaticMeshComponent* St : StandoffMeshes)
	{
		AssignMatOrFallback(St, 0, GoldMetalMaterial, FLinearColor(0.92f, 0.72f, 0.22f), 0.20f, 0.94f);
	}
	if (HoverRingMesh)
	{
		EnsureDesolderAssetsLoaded();
		if (ToolReticleMaterial && FallbackPlane)
		{
			HoverRingMesh->SetStaticMesh(FallbackPlane);
			HoverRingMesh->SetTranslucentSortPriority(10);
			if (UMaterialInstanceDynamic* MID = HoverRingMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, ToolReticleMaterial))
			{
				MID->SetVectorParameterValue(TEXT("RingColor"), FLinearColor(1.0f, 0.86f, 0.12f, 1.0f));
				MID->SetScalarParameterValue(TEXT("BorderFraction"), 0.08f);
				MID->SetScalarParameterValue(TEXT("Opacity"), 0.94f);
				MID->SetScalarParameterValue(TEXT("EmissiveBoost"), 2.3f);
			}
		}
		else
		{
			if (UStaticMesh* RingMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/Tools/SM_Tool_HotAir_Ring.SM_Tool_HotAir_Ring")))
			{
				HoverRingMesh->SetStaticMesh(RingMesh);
			}
			AssignMatOrFallback(HoverRingMesh, 0, AccentAmberMaterial, FLinearColor(1.0f, 0.86f, 0.12f), 0.15f, 0.0f, FLinearColor(2.8f, 2.2f, 0.15f));
		}
	}

	const FString JsonPath = FPaths::ProjectContentDir() / Info.JsonRelativePath;
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *JsonPath))
	{
		UE_LOG(LogTemp, Warning, TEXT("[MotherboardActor] Missing board JSON at %s"), *JsonPath);
		return;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return;
	}

	PCBThicknessZ = static_cast<float>(Root->GetNumberField(TEXT("pcb_thickness_cm")));
	StandoffHeightZ = static_cast<float>(Root->GetNumberField(TEXT("standoff_height_cm")));
	PCBTopZ = StandoffHeightZ + PCBThicknessZ;

	// Dynamically align the 4 corner brass standoffs to the active board bounds
	const TSharedPtr<FJsonObject>* BoundsObj = nullptr;
	if (Root->TryGetObjectField(TEXT("bounds_cm"), BoundsObj) && BoundsObj && (*BoundsObj).IsValid() && StandoffMeshes.Num() == 4)
	{
		const float XMin = static_cast<float>((*BoundsObj)->GetNumberField(TEXT("xmin"))) + 1.4f;
		const float XMax = static_cast<float>((*BoundsObj)->GetNumberField(TEXT("xmax"))) - 1.4f;
		const float YMin = static_cast<float>((*BoundsObj)->GetNumberField(TEXT("ymin"))) + 1.2f;
		const float YMax = static_cast<float>((*BoundsObj)->GetNumberField(TEXT("ymax"))) - 1.2f;
		const FVector2D Corners[4] = {
			FVector2D(XMin, YMin), FVector2D(XMax, YMin),
			FVector2D(XMin, YMax), FVector2D(XMax, YMax)
		};
		for (int32 i = 0; i < 4; ++i)
		{
			if (StandoffMeshes[i])
			{
				StandoffMeshes[i]->SetRelativeLocation(FVector(Corners[i].X, Corners[i].Y, StandoffHeightZ * 0.5f));
				StandoffMeshes[i]->SetRelativeScale3D(FVector(0.0085f, 0.0085f, StandoffHeightZ / 100.0f));
			}
		}
	}

	if (PCBSubstrateMesh)
	{
		PCBSubstrateMesh->SetRelativeLocation(FVector(0.0f, 0.0f, StandoffHeightZ));
	}

	if (StatusLEDMesh)
	{
		StatusLEDMesh->SetRelativeLocation(bIsASUS
			? FVector(11.8f, -9.6f, PCBTopZ + 0.14f)
			: FVector(-9.5f, 5.2f, PCBTopZ + 0.14f));
	}

	const TArray<TSharedPtr<FJsonValue>>* CompsArr = nullptr;
	if (!Root->TryGetArrayField(TEXT("components"), CompsArr) || !CompsArr)
	{
		return;
	}

	for (const TSharedPtr<FJsonValue>& Val : *CompsArr)
	{
		const TSharedPtr<FJsonObject> Obj = Val->AsObject();
		if (!Obj.IsValid()) continue;

		const FString RefStr = Obj->GetStringField(TEXT("ref"));
		const FString ValStr = Obj->GetStringField(TEXT("value"));
		const FString CatStr = Obj->GetStringField(TEXT("category"));
		const float CentX = static_cast<float>(Obj->GetNumberField(TEXT("centroid_x_cm")));
		const float CentY = static_cast<float>(Obj->GetNumberField(TEXT("centroid_y_cm")));
		const float ResOhm = static_cast<float>(Obj->GetNumberField(TEXT("resistance_ohms")));
		const float JsonRotDeg = static_cast<float>(Obj->GetNumberField(TEXT("rot_deg")));
		bool bUseJsonRot = false;
		Obj->TryGetBoolField(TEXT("use_json_rot"), bUseJsonRot);
		const FName Ref(*RefStr);

		TArray<FNESPadRecord> CompPads;
		const TArray<TSharedPtr<FJsonValue>>* PinsArr = nullptr;
		if (Obj->TryGetArrayField(TEXT("pins"), PinsArr) && PinsArr)
		{
			for (const TSharedPtr<FJsonValue>& PV : *PinsArr)
			{
				const TSharedPtr<FJsonObject> PO = PV->AsObject();
				if (!PO.IsValid()) continue;
				FNESPadRecord Rec;
				Rec.CompRef = Ref;
				Rec.PinName = FName(*PO->GetStringField(TEXT("pin")));
				const FString NetStr = PO->GetStringField(TEXT("net"));
				Rec.NetName = NetStr.IsEmpty() ? NAME_None : FName(*NetStr);
				Rec.LocalPos = FVector(
					static_cast<float>(PO->GetNumberField(TEXT("x_cm"))),
					static_cast<float>(PO->GetNumberField(TEXT("y_cm"))),
					PCBTopZ);
				double WVal = 0.0;
				double HVal = 0.0;
				Rec.HalfW = (PO->TryGetNumberField(TEXT("w_cm"), WVal) && WVal > 0.0) ? static_cast<float>(WVal) * 0.5f : 0.10f;
				Rec.HalfH = (PO->TryGetNumberField(TEXT("h_cm"), HVal) && HVal > 0.0) ? static_cast<float>(HVal) * 0.5f : 0.10f;

				FString PadTypeStr;
				if (PO->TryGetStringField(TEXT("pad_type"), PadTypeStr))
				{
					Rec.bHasPlatedThroughHole = (PadTypeStr == TEXT("thru_hole"));
				}
				else
				{
					Rec.bHasPlatedThroughHole = IsThroughHoleComponent(Ref);
				}

				FString PadShapeStr;
				if (PO->TryGetStringField(TEXT("pad_shape"), PadShapeStr))
				{
					Rec.bIsRectPad = (PadShapeStr == TEXT("rect") || PadShapeStr == TEXT("roundrect"));
				}

				double PadRotDeg = 0.0;
				if (PO->TryGetNumberField(TEXT("pad_rot_deg"), PadRotDeg))
				{
					Rec.PadYawDeg = static_cast<float>(-PadRotDeg);
				}

				double DWVal = 0.0;
				double DHVal = 0.0;
				const bool bHasDrillW = PO->TryGetNumberField(TEXT("drill_w_cm"), DWVal) && DWVal > 0.0;
				const bool bHasDrillH = PO->TryGetNumberField(TEXT("drill_h_cm"), DHVal) && DHVal > 0.0;
				if (Rec.bHasPlatedThroughHole)
				{
					if (bHasDrillW && bHasDrillH)
					{
						Rec.DrillHalfW = static_cast<float>(DWVal) * 0.5f;
						Rec.DrillHalfH = static_cast<float>(DHVal) * 0.5f;
					}
					else
					{
						const float FallbackDrillR = FMath::Min(Rec.HalfW, Rec.HalfH) * 0.5f;
						Rec.DrillHalfW = FallbackDrillR;
						Rec.DrillHalfH = FallbackDrillR;
					}
				}
				Rec.bIsVia = false;

				if (Ref == TEXT("P1"))
				{
					const int32 PinNum = FCString::Atoi(*Rec.PinName.ToString());
					if (PinNum >= 1 && PinNum <= 36)
					{
						Rec.bTopSideOnly = true;
					}
					else if (PinNum >= 37 && PinNum <= 72)
					{
						Rec.bBottomSideOnly = true;
					}
				}
				CompPads.Add(Rec);
			}
		}

		// Record all real pins for exact hit-testing & multimeter probing
		TArray<int32>& Indices = PadsByComponent.FindOrAdd(Ref);
		for (const FNESPadRecord& Rec : CompPads)
		{
			Indices.Add(AllPads.Add(Rec));
		}

		// Compute orientation straight from JSON when requested (ASUS ATX parts) or pad vectors (NES)
		float PosX = CentX;
		float PosY = CentY;
		float YawDeg = 0.0f;
		if (bUseJsonRot)
		{
			YawDeg = JsonRotDeg;
		}
		else if (CatStr.StartsWith(TEXT("ic_dip")) && CompPads.Num() >= 4)
		{
			// Center on the bounding box midpoint of all pins (fixes 36-pad dual-width U1/U4 skew!)
			float MinX = CompPads[0].LocalPos.X, MaxX = MinX;
			float MinY = CompPads[0].LocalPos.Y, MaxY = MinY;
			for (const FNESPadRecord& P : CompPads)
			{
				MinX = FMath::Min(MinX, P.LocalPos.X); MaxX = FMath::Max(MaxX, P.LocalPos.X);
				MinY = FMath::Min(MinY, P.LocalPos.Y); MaxY = FMath::Max(MaxY, P.LocalPos.Y);
			}
			PosX = (MinX + MaxX) * 0.5f;
			PosY = (MinY + MaxY) * 0.5f;

			// Orient along true Pin 1 -> Pin N/2 outer row (works for standard DIPs AND 36-pad U1/U4!)
			FName EndPinName(TEXT("8"));
			if (CatStr == TEXT("ic_dip40")) EndPinName = TEXT("20");
			else if (CatStr == TEXT("ic_dip24")) EndPinName = TEXT("12");
			else if (CatStr == TEXT("ic_dip20")) EndPinName = TEXT("10");
			else if (CatStr == TEXT("ic_dip16")) EndPinName = TEXT("8");
			else if (CatStr == TEXT("ic_dip14")) EndPinName = TEXT("7");

			const FNESPadRecord* Pin1 = nullptr;
			const FNESPadRecord* PinEnd = nullptr;
			for (const FNESPadRecord& P : CompPads)
			{
				if (!Pin1 && P.PinName == TEXT("1")) Pin1 = &P;
				if (!PinEnd && P.PinName == EndPinName) PinEnd = &P;
			}
			if (Pin1 && PinEnd)
			{
				const FVector Dir = (PinEnd->LocalPos - Pin1->LocalPos).GetSafeNormal2D();
				if (!Dir.IsNearlyZero()) YawDeg = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
			}
		}
		else if (CatStr == TEXT("conn_rf_mod"))
		{
			YawDeg = 0.0f;
		}
		else if (CompPads.Num() >= 2)
		{
			// Find farthest pair of pads on the component to align its long X axis dead-on
			float BestD2 = -1.0f;
			FVector BestDir(1.0f, 0.0f, 0.0f);
			for (int32 i = 0; i < CompPads.Num(); ++i)
			{
				for (int32 j = i + 1; j < CompPads.Num(); ++j)
				{
					const FVector Delta = CompPads[j].LocalPos - CompPads[i].LocalPos;
					const float D2 = Delta.SizeSquared2D();
					if (D2 > BestD2)
					{
						BestD2 = D2;
						BestDir = Delta.GetSafeNormal2D();
					}
				}
			}
			YawDeg = FMath::RadiansToDegrees(FMath::Atan2(BestDir.Y, BestDir.X));
		}

		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("NES_%s"), *RefStr));
		if (!Comp) continue;
		Comp->SetupAttachment(BoardRoot);
		Comp->SetMobility(EComponentMobility::Movable);
		Comp->SetRelativeLocation(FVector(PosX, PosY, PCBTopZ));
		Comp->SetRelativeRotation(FRotator(0.0f, YawDeg, 0.0f));
		Comp->SetCollisionProfileName(TEXT("BlockAll"));
		UStaticMesh* MeshAsset = GetMeshForCategory(CatStr, Ref);
		if (CatStr == TEXT("cap_ceramic") && CompPads.Num() >= 2 && MeshCeramicDiscP5)
		{
			if (FVector::Dist2D(CompPads[0].LocalPos, CompPads[1].LocalPos) > 0.45f)
			{
				MeshAsset = MeshCeramicDiscP5.Get();
			}
		}
		Comp->SetStaticMesh(MeshAsset ? MeshAsset : FallbackCube.Get());
		Comp->RegisterComponent();

		// Assign authentic materials per component class
		if (CatStr.StartsWith(TEXT("asus_")))
		{
			if (CatStr == TEXT("asus_vrm_io") || CatStr == TEXT("asus_vrm_top") || CatStr == TEXT("asus_pch_armor") || CatStr == TEXT("asus_m2_heatsink"))
			{
				AssignMatOrFallback(Comp, 0, ASUSHeatsinkMaterial, FLinearColor(0.05f, 0.055f, 0.065f), 0.34f, 0.85f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.68f, 0.70f, 0.74f), 0.24f, 0.94f);
				AssignMatOrFallback(Comp, 2, ASUSROGAccentMaterial, FLinearColor(0.88f, 0.12f, 0.18f), 0.18f, 0.0f, FLinearColor(3.6f, 0.22f, 0.30f));
			}
			else if (CatStr == TEXT("asus_lga1700"))
			{
				AssignMatOrFallback(Comp, 0, ASUSPolymerMaterial, FLinearColor(0.025f, 0.028f, 0.032f), 0.48f, 0.06f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.22f, 0.96f);
				AssignMatOrFallback(Comp, 2, ASUSROGAccentMaterial, FLinearColor(0.88f, 0.12f, 0.18f), 0.20f, 0.0f, FLinearColor(2.4f, 0.15f, 0.20f));
			}
			else if (CatStr == TEXT("asus_ddr5"))
			{
				AssignMatOrFallback(Comp, 0, ASUSPolymerMaterial, FLinearColor(0.025f, 0.028f, 0.032f), 0.48f, 0.05f);
				AssignMatOrFallback(Comp, 1, GoldMetalMaterial, FLinearColor(0.92f, 0.72f, 0.22f), 0.18f, 0.96f);
				AssignMatOrFallback(Comp, 2, ASUSROGAccentMaterial, FLinearColor(0.88f, 0.12f, 0.18f), 0.22f, 0.0f, FLinearColor(1.4f, 0.10f, 0.14f));
			}
			else if (CatStr == TEXT("asus_pcie_x16"))
			{
				AssignMatOrFallback(Comp, 0, ASUSPolymerMaterial, FLinearColor(0.025f, 0.028f, 0.032f), 0.48f, 0.05f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.78f, 0.80f, 0.84f), 0.20f, 0.96f);
			}
			else if (CatStr == TEXT("asus_pcie_x1") || CatStr == TEXT("asus_atx24") || CatStr == TEXT("asus_eps8") || CatStr == TEXT("asus_sata") || CatStr == TEXT("asus_usb_header"))
			{
				AssignMatOrFallback(Comp, 0, ASUSPolymerMaterial, FLinearColor(0.025f, 0.028f, 0.032f), 0.48f, 0.05f);
				AssignMatOrFallback(Comp, 1, GoldMetalMaterial, FLinearColor(0.92f, 0.72f, 0.22f), 0.18f, 0.96f);
			}
			else if (CatStr == TEXT("asus_choke"))
			{
				AssignMatOrFallback(Comp, 0, ASUSChokeMaterial, FLinearColor(0.16f, 0.17f, 0.19f), 0.56f, 0.30f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
			}
			else if (CatStr == TEXT("asus_solid_cap"))
			{
				AssignMatOrFallback(Comp, 0, ASUSSolidCapMaterial.Get(), FLinearColor(0.04f, 0.045f, 0.055f), 0.34f, 0.25f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.78f, 0.80f, 0.84f), 0.20f, 0.94f);
			}
			else if (CatStr == TEXT("asus_ic_qfp") || CatStr == TEXT("asus_ic_soic8") || CatStr == TEXT("asus_drmos"))
			{
				AssignMatOrFallback(Comp, 0, ASUSICTopMaterial, FLinearColor(0.03f, 0.035f, 0.04f), 0.48f, 0.08f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
			}
			else if (CatStr == TEXT("asus_smd_resistor"))
			{
				AssignMatOrFallback(Comp, 0, ASUSPolymerMaterial, FLinearColor(0.04f, 0.042f, 0.048f), 0.45f, 0.05f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
			}
			else if (CatStr == TEXT("asus_smd_cap"))
			{
				AssignMatOrFallback(Comp, 0, ASUSCeramicTanMaterial, FLinearColor(0.62f, 0.44f, 0.26f), 0.38f, 0.05f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
			}
			else if (CatStr == TEXT("asus_smd_fuse"))
			{
				AssignMatOrFallback(Comp, 0, HeaderWhiteMaterial, FLinearColor(0.86f, 0.86f, 0.82f), 0.42f, 0.04f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
			}
			else if (CatStr == TEXT("asus_cmos_bat") || CatStr == TEXT("asus_crystal_smd"))
			{
				AssignMatOrFallback(Comp, 0, ASUSPolymerMaterial, FLinearColor(0.03f, 0.035f, 0.04f), 0.48f, 0.05f);
				AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.82f, 0.84f, 0.88f), 0.18f, 0.96f);
			}
			else if (CatStr == TEXT("asus_test_pad"))
			{
				AssignMatOrFallback(Comp, 0, ASUSPolymerMaterial, FLinearColor(0.03f, 0.035f, 0.04f), 0.48f, 0.05f);
				AssignMatOrFallback(Comp, 1, GoldMetalMaterial, FLinearColor(0.94f, 0.74f, 0.22f), 0.16f, 0.98f);
			}
		}
		else if (CatStr == TEXT("resistor"))
		{
			ApplyResistorColorBands(Comp, ResOhm);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr.StartsWith(TEXT("ic_dip")))
		{
			AssignMatOrFallback(Comp, 0, DIPBodyMaterial, FLinearColor(0.03f, 0.035f, 0.04f), 0.48f, 0.08f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr == TEXT("cap_electrolytic"))
		{
			AssignMatOrFallback(Comp, 0, CapHealthyMaterial.Get(), FLinearColor(0.06f, 0.16f, 0.34f), 0.34f, 0.25f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.22f, 0.94f);
		}
		else if (CatStr == TEXT("cap_ceramic"))
		{
			AssignMatOrFallback(Comp, 0, CeramicDiscMaterial, FLinearColor(0.76f, 0.42f, 0.16f), 0.38f, 0.04f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr == TEXT("cap_trimmer"))
		{
			AssignMatOrFallback(Comp, 0, HeaderWhiteMaterial, FLinearColor(0.86f, 0.85f, 0.80f), 0.44f, 0.04f);
			AssignMatOrFallback(Comp, 1, GoldMetalMaterial, FLinearColor(0.92f, 0.72f, 0.22f), 0.20f, 0.94f);
		}
		else if (CatStr == TEXT("diode"))
		{
			AssignMatOrFallback(Comp, 0, DiodeGlassMaterial, FLinearColor(0.82f, 0.26f, 0.08f), 0.18f, 0.10f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr == TEXT("resistor_array") || CatStr == TEXT("diode_array"))
		{
			AssignMatOrFallback(Comp, 0, SIPYellowMaterial, FLinearColor(0.86f, 0.66f, 0.16f), 0.38f, 0.05f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr == TEXT("inductor"))
		{
			AssignMatOrFallback(Comp, 0, InductorGreenMaterial, FLinearColor(0.12f, 0.46f, 0.22f), 0.44f, 0.08f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr == TEXT("transistor"))
		{
			AssignMatOrFallback(Comp, 0, DIPBodyMaterial, FLinearColor(0.03f, 0.035f, 0.04f), 0.46f, 0.08f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr == TEXT("crystal"))
		{
			AssignMatOrFallback(Comp, 0, SilverMetalMaterial, FLinearColor(0.78f, 0.80f, 0.84f), 0.22f, 0.96f);
		}
		else if (CatStr == TEXT("resonator"))
		{
			AssignMatOrFallback(Comp, 0, ResonatorBlueMaterial, FLinearColor(0.12f, 0.34f, 0.78f), 0.34f, 0.06f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}
		else if (CatStr == TEXT("conn_cart72") || CatStr == TEXT("conn_exp48"))
		{
			AssignMatOrFallback(Comp, 0, SlotPlasticMaterial, FLinearColor(0.04f, 0.045f, 0.05f), 0.48f, 0.06f);
			AssignMatOrFallback(Comp, 1, GoldMetalMaterial, FLinearColor(0.92f, 0.72f, 0.22f), 0.18f, 0.96f);
		}
		else if (CatStr == TEXT("conn_rf_mod"))
		{
			AssignMatOrFallback(Comp, 0, RFBoxMaterial, FLinearColor(0.62f, 0.64f, 0.66f), 0.34f, 0.88f);
			AssignMatOrFallback(Comp, 1, SlotPlasticMaterial, FLinearColor(0.04f, 0.045f, 0.05f), 0.45f, 0.08f);
			AssignMatOrFallback(Comp, 2, GoldMetalMaterial, FLinearColor(0.92f, 0.72f, 0.16f), 0.22f, 0.80f);
		}
		else if (CatStr == TEXT("conn_jst7") || CatStr == TEXT("conn_pwrrst5"))
		{
			AssignMatOrFallback(Comp, 0, HeaderWhiteMaterial, FLinearColor(0.86f, 0.86f, 0.82f), 0.46f, 0.04f);
			AssignMatOrFallback(Comp, 1, SilverMetalMaterial, FLinearColor(0.76f, 0.78f, 0.82f), 0.24f, 0.94f);
		}

		// Align scorch mark directly under active fault capacitor (C1 on NES, PC14 on ASUS)
		if (Ref == Info.PrimaryFaultRef && C1ScorchMarkMesh)
		{
			C1ScorchMarkMesh->SetRelativeLocation(FVector(CentX, CentY, PCBTopZ + 0.01f));
		}

		FBoardInspectionInfo BaseInfo;
		BaseInfo.bValid = true;
		BaseInfo.Designator = Ref;
		BaseInfo.ValueString = ValStr;
		BaseInfo.DisplayName = FString::Printf(TEXT("%s (%s)"), *RefStr, *ValStr);
		BaseInfo.WorldLocation = Comp->GetComponentLocation();
		if (CompPads.Num() > 0)
		{
			BaseInfo.PrimaryNet = CompPads[0].NetName;
			BaseInfo.SecondaryNet = CompPads.Num() > 1 ? CompPads[1].NetName : CompPads[0].NetName;
		}
		BaseInfo.VisualCondition = TEXT("Nominal");

		InteractiveLookup.Add(Comp, BaseInfo);
		NamedComponentMeshes.Add(Ref, Comp);
		DynamicPartMeshes.Add(Comp);
		OriginalComponentRelLocations.Add(Ref, Comp->GetRelativeLocation());
		OriginalComponentRelRotations.Add(Ref, Comp->GetRelativeRotation());
		InteractiveDesignators.Add(Ref);
		ComponentCategories.Add(Ref, CatStr);

		FOriginalComponentVisual Snap;
		Snap.Mesh = Comp->GetStaticMesh();
		const int32 NumMats = FMath::Max(1, Comp->GetNumMaterials());
		for (int32 Slot = 0; Slot < NumMats; ++Slot)
		{
			Snap.Materials.Add(Comp->GetMaterial(Slot));
		}
		OriginalComponentVisuals.Add(Ref, Snap);
	}

	// A through via shares its solder and temperature between the two faces.
	ComponentPadCount = AllPads.Num();
	const TArray<TSharedPtr<FJsonValue>>* ViasArr = nullptr;
	if (Root->TryGetArrayField(TEXT("vias"), ViasArr) && ViasArr)
	{
		AllPads.Reserve(ComponentPadCount + ViasArr->Num());
		for (const TSharedPtr<FJsonValue>& VV : *ViasArr)
		{
			const TSharedPtr<FJsonObject> VO = VV->AsObject();
			if (!VO.IsValid()) continue;
			FNESPadRecord Rec;
			Rec.CompRef = FName(*FString::Printf(TEXT("VIA%d"), GetTotalViaCount() + 1));
			Rec.LocalPos = FVector(
				static_cast<float>(VO->GetNumberField(TEXT("x"))),
				static_cast<float>(VO->GetNumberField(TEXT("y"))),
				PCBTopZ);
			double SizeVal = 0.0;
			Rec.HalfW = Rec.HalfH = (VO->TryGetNumberField(TEXT("size"), SizeVal) && SizeVal > 0.0) ? static_cast<float>(SizeVal) * 0.5f : 0.05f;
			double DrillVal = 0.0;
			const float ViaDrillR = (VO->TryGetNumberField(TEXT("drill"), DrillVal) && DrillVal > 0.0) ? static_cast<float>(DrillVal) * 0.5f : Rec.HalfW * 0.5f;
			Rec.DrillHalfW = ViaDrillR;
			Rec.DrillHalfH = ViaDrillR;
			Rec.bHasPlatedThroughHole = true;
			Rec.bIsRectPad = false;
			Rec.bIsVia = true;
			FString NetStr;
			VO->TryGetStringField(TEXT("net"), NetStr);
			Rec.NetName = NetStr.IsEmpty() ? NAME_None : FName(*NetStr);
			AllPads.Add(Rec);
		}
	}

	// Load top-layer F.Cu copper trace segments for solder-mask/trace surface identification
	const TArray<TSharedPtr<FJsonValue>>* SegsArr = nullptr;
	if (Root->TryGetArrayField(TEXT("segments"), SegsArr) && SegsArr)
	{
		for (const TSharedPtr<FJsonValue>& SV : *SegsArr)
		{
			const TSharedPtr<FJsonObject> SO = SV->AsObject();
			if (!SO.IsValid()) continue;
			FString LayerStr;
			if (!SO->TryGetStringField(TEXT("layer"), LayerStr))
			{
				continue;
			}
			const bool bIsTop = (LayerStr == TEXT("F.Cu"));
			const bool bIsBottom = (LayerStr == TEXT("B.Cu"));
			if (!bIsTop && !bIsBottom)
			{
				continue;
			}
			FNESTraceRecord Rec;
			Rec.Start2D = FVector2D(
				static_cast<float>(SO->GetNumberField(TEXT("x1"))),
				static_cast<float>(SO->GetNumberField(TEXT("y1"))));
			Rec.End2D = FVector2D(
				static_cast<float>(SO->GetNumberField(TEXT("x2"))),
				static_cast<float>(SO->GetNumberField(TEXT("y2"))));
			double WVal = 0.0;
			Rec.HalfWidth = (SO->TryGetNumberField(TEXT("w"), WVal) && WVal > 0.0) ? static_cast<float>(WVal) * 0.5f : 0.02f;
			FString NetNameStr;
			SO->TryGetStringField(TEXT("net_name"), NetNameStr);
			Rec.NetName = NetNameStr.IsEmpty() ? NAME_None : FName(*NetNameStr);
			Rec.MinX = FMath::Min(Rec.Start2D.X, Rec.End2D.X);
			Rec.MaxX = FMath::Max(Rec.Start2D.X, Rec.End2D.X);
			Rec.MinY = FMath::Min(Rec.Start2D.Y, Rec.End2D.Y);
			Rec.MaxY = FMath::Max(Rec.Start2D.Y, Rec.End2D.Y);
			if (bIsTop)
			{
				TopTraces.Add(Rec);
			}
			else
			{
				BottomTraces.Add(Rec);
			}
		}
	}

	if (C1ScorchMarkMesh)
	{
		AssignMatOrFallback(C1ScorchMarkMesh, 0, bIsASUS ? ASUSScorchMarkMaterial.Get() : ScorchMarkMaterial.Get(),
			FLinearColor(0.05f, 0.03f, 0.02f), 0.96f, 0.0f);
	}

	InitializePadPhysicalProperties();
	RebuildThroughHolePadVisuals();
	if (bDesolderPoolsInitialized)
	{
		UpdateDesolderOverlays();
	}
}

bool AMotherboardActor::IsUnconnectedNet(FName NetName)
{
	return NetName.IsNone() || NetName.ToString().StartsWith(TEXT("unconnected-"));
}

int32 AMotherboardActor::ResolveHitMaterialSlot(UPrimitiveComponent* HitComp, int32 FaceIndex)
{
	if (FaceIndex < 0)
	{
		return INDEX_NONE;
	}
	UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(HitComp);
	if (!SMC)
	{
		return INDEX_NONE;
	}
	int32 SectionIdx = 0;
	if (!SMC->GetMaterialFromCollisionFaceIndex(FaceIndex, SectionIdx))
	{
		return INDEX_NONE;
	}
	UStaticMesh* SM = SMC->GetStaticMesh();
	if (!SM || !SM->GetRenderData())
	{
		return INDEX_NONE;
	}
	const int32 LODIndex = SM->LODForCollision;
	if (!SM->GetRenderData()->LODResources.IsValidIndex(LODIndex))
	{
		return INDEX_NONE;
	}
	const FStaticMeshLODResources& LODRes = SM->GetRenderData()->LODResources[LODIndex];
	if (!LODRes.Sections.IsValidIndex(SectionIdx))
	{
		return INDEX_NONE;
	}
	return LODRes.Sections[SectionIdx].MaterialIndex;
}

float AMotherboardActor::DistPointToSegmentSq2D(const FVector2D& P, const FVector2D& A, const FVector2D& B)
{
	const FVector2D AB = B - A;
	const float LenSq = AB.SizeSquared();
	if (LenSq <= KINDA_SMALL_NUMBER)
	{
		return FVector2D::DistSquared(P, A);
	}
	const float T = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / LenSq, 0.0f, 1.0f);
	const FVector2D Proj = A + AB * T;
	return FVector2D::DistSquared(P, Proj);
}

bool AMotherboardActor::PopulatePinInfo(FName CompRef, const FVector& WorldImpactPoint, FBoardInspectionInfo& OutInfo) const
{
	const TArray<int32>* Idxs = PadsByComponent.Find(CompRef);
	if (!Idxs || Idxs->Num() == 0)
	{
		return false;
	}

	const FTransform BoardXform = GetActorTransform();
	const FVector LocalHit = BoardXform.InverseTransformPosition(WorldImpactPoint);
	const bool bBottomSide = bIsFlipped || (LocalHit.Z < StandoffHeightZ + PCBThicknessZ * 0.5f);

	int32 BestIdx = -1;
	float BestDistSq = FLT_MAX;
	for (int32 idx : *Idxs)
	{
		const FNESPadRecord& Pad = AllPads[idx];
		if ((bBottomSide && Pad.bTopSideOnly) || (!bBottomSide && Pad.bBottomSideOnly))
		{
			continue;
		}
		const float D2 = FVector::DistSquared2D(LocalHit, Pad.LocalPos);
		if (D2 < BestDistSq)
		{
			BestDistSq = D2;
			BestIdx = idx;
		}
	}
	if (BestIdx < 0)
	{
		BestIdx = (*Idxs)[0];
	}

	const FNESPadRecord& BestPad = AllPads[BestIdx];
	FVector PadLocal = BestPad.LocalPos;
	PadLocal.Z = bBottomSide ? StandoffHeightZ : PCBTopZ;
	OutInfo.bValid = true;
	OutInfo.bIsTestPad = (CompRef == TEXT("P1") || CompRef == TEXT("P3"));
	OutInfo.Designator = BestPad.CompRef;
	OutInfo.PinLabel = FString::Printf(TEXT("Pin %s"), *BestPad.PinName.ToString());
	OutInfo.PrimaryNet = BestPad.NetName;
	OutInfo.PinWorldLocation = BoardXform.TransformPosition(PadLocal);
	OutInfo.WorldLocation = OutInfo.PinWorldLocation;

	if (CircuitGraph)
	{
		FBoardComponentSpec Spec;
		if (CircuitGraph->FindComponentSpec(CompRef, Spec))
		{
			const FBoardProblem& ActiveProb = CircuitGraph->GetActiveProblem();
			const bool bRevealed = ActiveProb.bSolutionRevealed && (CompRef == ActiveProb.FaultDesignator);
			OutInfo.ValueString = Spec.ValueString;
			OutInfo.DisplayName = Spec.DisplayName;
			OutInfo.SecondaryNet = (Spec.NetA == BestPad.NetName) ? Spec.NetB : Spec.NetA;
			OutInfo.bIsFaulted = (Spec.ActiveFault != EFaultMode::None);
			OutInfo.bSuspectFault = Spec.bVisuallyDamaged || bRevealed;
			OutInfo.VisualCondition = Spec.VisualNotes;
		}
	}
	return true;
}

bool AMotherboardActor::InspectPrimitive(UPrimitiveComponent* HitComp, FBoardInspectionInfo& OutInfo) const
{
	if (!HitComp) return false;
	if (const FBoardInspectionInfo* Found = InteractiveLookup.Find(HitComp))
	{
		OutInfo = *Found;
		OutInfo.WorldLocation = HitComp->GetComponentLocation();
		OutInfo.PinWorldLocation = OutInfo.WorldLocation;
		if (CircuitGraph)
		{
			FBoardComponentSpec Spec;
			if (CircuitGraph->FindComponentSpec(Found->Designator, Spec))
			{
				const FBoardProblem& ActiveProb = CircuitGraph->GetActiveProblem();
				const bool bRevealed = ActiveProb.bSolutionRevealed && (Found->Designator == ActiveProb.FaultDesignator);
				OutInfo.bIsFaulted = (Spec.ActiveFault != EFaultMode::None);
				OutInfo.bSuspectFault = Spec.bVisuallyDamaged || bRevealed;
				OutInfo.VisualCondition = Spec.VisualNotes;
			}
		}
		return true;
	}
	return false;
}

bool AMotherboardActor::InspectBoardHit(UPrimitiveComponent* HitComp, const FVector& WorldImpactPoint, FBoardInspectionInfo& OutInfo) const
{
	return ProbeBoardSurface(HitComp, WorldImpactPoint, INDEX_NONE, OutInfo);
}

bool AMotherboardActor::ProbeBoardSurface(UPrimitiveComponent* HitComp, const FVector& WorldImpactPoint, int32 FaceIndex, FBoardInspectionInfo& OutInfo) const
{
	OutInfo = FBoardInspectionInfo();
	OutInfo.ExactWorldLocation = WorldImpactPoint;
	OutInfo.WorldLocation = WorldImpactPoint;

	if (!HitComp)
	{
		return false;
	}

	const FTransform BoardXform = GetActorTransform();
	const FVector LocalHit = BoardXform.InverseTransformPosition(WorldImpactPoint);

	// Case A: Hit one of the 99 physical component meshes
	if (const FBoardInspectionInfo* Found = InteractiveLookup.Find(HitComp))
	{
		OutInfo = *Found;
		OutInfo.bValid = true;
		OutInfo.ExactWorldLocation = WorldImpactPoint;
		OutInfo.WorldLocation = WorldImpactPoint;
		OutInfo.PinWorldLocation = WorldImpactPoint;

		const FName CompRef = Found->Designator;
		const FString* CatPtr = ComponentCategories.Find(CompRef);
		const FString CatStr = CatPtr ? *CatPtr : FString();
		const int32 HitSlot = ResolveHitMaterialSlot(HitComp, FaceIndex);

		if (CircuitGraph)
		{
			FBoardComponentSpec Spec;
			if (CircuitGraph->FindComponentSpec(CompRef, Spec))
			{
				const FBoardProblem& ActiveProb = CircuitGraph->GetActiveProblem();
				const bool bRevealed = ActiveProb.bSolutionRevealed && (CompRef == ActiveProb.FaultDesignator);
				OutInfo.ValueString = Spec.ValueString;
				OutInfo.DisplayName = Spec.DisplayName;
				OutInfo.bIsFaulted = (Spec.ActiveFault != EFaultMode::None);
				OutInfo.bSuspectFault = Spec.bVisuallyDamaged || bRevealed;
				OutInfo.VisualCondition = Spec.VisualNotes;
			}
		}

		// Sub-case: Alps RF modulator metal shield box (P3)
		if (CatStr == TEXT("conn_rf_mod"))
		{
			OutInfo.bIsTestPad = true;
			if (HitSlot == 2)
			{
				OutInfo.ContactKind = EProbeContactKind::ComponentPin;
				OutInfo.bIsConductive = true;
				OutInfo.PrimaryNet = TEXT("/VIDEO");
				OutInfo.PinLabel = TEXT("RCA Video");
				OutInfo.SurfaceLabel = TEXT("Composite Video Jack (/VIDEO)");
			}
			else if (HitSlot == 1)
			{
				OutInfo.ContactKind = EProbeContactKind::InsulatedBody;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.PinLabel = TEXT("Body");
				OutInfo.SurfaceLabel = TEXT("Plastic Housing (Insulated)");
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::GroundShield;
				OutInfo.bIsConductive = true;
				OutInfo.PrimaryNet = TEXT("/GND");
				OutInfo.PinLabel = TEXT("RF Shield");
				OutInfo.SurfaceLabel = TEXT("RF Metal Shield (/GND)");
			}
			return true;
		}

		// Sub-case: HC-49/U quartz crystal (X1) — floating metal can except connected pins
		if (CatStr == TEXT("crystal"))
		{
			bool bNearConnectedPin = false;
			if (const TArray<int32>* Idxs = PadsByComponent.Find(CompRef))
			{
				for (int32 idx : *Idxs)
				{
					const FNESPadRecord& Pad = AllPads[idx];
					if (!IsUnconnectedNet(Pad.NetName) && FVector::DistSquared2D(LocalHit, Pad.LocalPos) <= FMath::Square(0.22f))
					{
						bNearConnectedPin = true;
						break;
					}
				}
			}
			if (bNearConnectedPin)
			{
				PopulatePinInfo(CompRef, WorldImpactPoint, OutInfo);
				OutInfo.ExactWorldLocation = WorldImpactPoint;
				OutInfo.WorldLocation = WorldImpactPoint;
				OutInfo.ContactKind = EProbeContactKind::ComponentPin;
				OutInfo.bIsConductive = true;
				OutInfo.SurfaceLabel = TEXT("Crystal Lead");
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::NoConnectPin;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.PinLabel = TEXT("Metal Can (NC)");
				OutInfo.SurfaceLabel = TEXT("Crystal Metal Can (Floating / NC)");
			}
			return true;
		}

		// Sub-case: ASUS ROG heatsinks (VRM I/O shroud, top heatsink, Z790 PCH armor, M.2 shields)
		if (CatStr == TEXT("asus_vrm_io") || CatStr == TEXT("asus_vrm_top") || CatStr == TEXT("asus_pch_armor") || CatStr == TEXT("asus_m2_heatsink"))
		{
			if (HitSlot == 2)
			{
				OutInfo.ContactKind = EProbeContactKind::InsulatedBody;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.PinLabel = TEXT("RGB Diffuser");
				OutInfo.SurfaceLabel = TEXT("ROG RGB Acrylic Accent (Insulated)");
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::GroundShield;
				OutInfo.bIsConductive = true;
				OutInfo.PrimaryNet = TEXT("GND");
				OutInfo.PinLabel = TEXT("Heatsink GND");
				OutInfo.SurfaceLabel = TEXT("Anodized Heatsink Armor (GND)");
			}
			return true;
		}

		// Sub-case: ASUS LGA1700 CPU socket (steel ILM frame = grounded GND)
		if (CatStr == TEXT("asus_lga1700"))
		{
			if (HitSlot == 1)
			{
				OutInfo.ContactKind = EProbeContactKind::GroundShield;
				OutInfo.bIsConductive = true;
				OutInfo.PrimaryNet = TEXT("GND");
				OutInfo.PinLabel = TEXT("ILM Frame");
				OutInfo.SurfaceLabel = TEXT("LGA1700 Steel ILM Frame (GND)");
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::InsulatedBody;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.PinLabel = TEXT("Carrier");
				OutInfo.SurfaceLabel = TEXT("Socket Polymer Carrier (Insulated)");
			}
			return true;
		}

		// Sub-case: ASUS CR2032 CMOS coin cell battery (top steel shell = live VBAT_3V!)
		if (CatStr == TEXT("asus_cmos_bat"))
		{
			if (HitSlot == 1)
			{
				OutInfo.ContactKind = EProbeContactKind::ComponentPin;
				OutInfo.bIsConductive = true;
				OutInfo.PrimaryNet = TEXT("VBAT_3V");
				OutInfo.PinLabel = TEXT("Pin + (3V)");
				OutInfo.SurfaceLabel = TEXT("CR2032 Battery Positive (VBAT_3V)");
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::InsulatedBody;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.PinLabel = TEXT("Holder");
				OutInfo.SurfaceLabel = TEXT("CR2032 Plastic Holder (Insulated)");
			}
			return true;
		}

		// Sub-case: ASUS gold ENIG test pads
		if (CatStr == TEXT("asus_test_pad"))
		{
			PopulatePinInfo(CompRef, WorldImpactPoint, OutInfo);
			OutInfo.bIsTestPad = true;
			OutInfo.ExactWorldLocation = WorldImpactPoint;
			OutInfo.WorldLocation = WorldImpactPoint;
			OutInfo.ContactKind = EProbeContactKind::ComponentPin;
			OutInfo.bIsConductive = true;
			OutInfo.SurfaceLabel = TEXT("ENIG Gold Test Pad");
			return true;
		}

		// Sub-case: Electrolytic / solid polymer capacitors — sleeve & top vent are insulated; base leads conduct
		if (CatStr == TEXT("cap_electrolytic") || CatStr == TEXT("asus_solid_cap"))
		{
			const float HeightAbovePCB = LocalHit.Z - PCBTopZ;
			const bool bHitBaseLead = (HitSlot == 1 && HeightAbovePCB < 0.35f) || (HitSlot == INDEX_NONE && HeightAbovePCB < 0.30f);
			if (bHitBaseLead)
			{
				PopulatePinInfo(CompRef, WorldImpactPoint, OutInfo);
				OutInfo.ExactWorldLocation = WorldImpactPoint;
				OutInfo.WorldLocation = WorldImpactPoint;
				if (IsUnconnectedNet(OutInfo.PrimaryNet))
				{
					OutInfo.ContactKind = EProbeContactKind::NoConnectPin;
					OutInfo.bIsConductive = false;
					OutInfo.PrimaryNet = NAME_None;
					OutInfo.SurfaceLabel = TEXT("NC Lead (Unconnected)");
				}
				else
				{
					OutInfo.ContactKind = EProbeContactKind::ComponentPin;
					OutInfo.bIsConductive = true;
					OutInfo.SurfaceLabel = TEXT("Cap Lead");
				}
			}
			else if (HitSlot == 1)
			{
				OutInfo.ContactKind = EProbeContactKind::InsulatedBody;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.PinLabel = TEXT("Vent Top");
				OutInfo.SurfaceLabel = TEXT("Cap Vent Top — Probe base leads/pads");
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::InsulatedBody;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.PinLabel = TEXT("Sleeve");
				OutInfo.SurfaceLabel = TEXT("Cap Sleeve (Insulated) — Probe leads");
			}
			return true;
		}

		// Sub-case: All other component categories (DIP ICs, resistors, diodes, caps, headers, etc.)
		bool bHitMetalLead = (HitSlot == 1);
		if (!bHitMetalLead && HitSlot == INDEX_NONE)
		{
			if (const TArray<int32>* Idxs = PadsByComponent.Find(CompRef))
			{
				for (int32 idx : *Idxs)
				{
					const FNESPadRecord& Pad = AllPads[idx];
					const float TolX = FMath::Max(Pad.HalfW + 0.08f, 0.18f);
					const float TolY = FMath::Max(Pad.HalfH + 0.08f, 0.18f);
					if (FMath::Abs(LocalHit.X - Pad.LocalPos.X) <= TolX && FMath::Abs(LocalHit.Y - Pad.LocalPos.Y) <= TolY)
					{
						bHitMetalLead = true;
						break;
					}
				}
			}
		}

		if (bHitMetalLead)
		{
			PopulatePinInfo(CompRef, WorldImpactPoint, OutInfo);
			OutInfo.ExactWorldLocation = WorldImpactPoint;
			OutInfo.WorldLocation = WorldImpactPoint;
			if (IsUnconnectedNet(OutInfo.PrimaryNet))
			{
				OutInfo.ContactKind = EProbeContactKind::NoConnectPin;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.SurfaceLabel = TEXT("NC Pin (Unconnected)");
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::ComponentPin;
				OutInfo.bIsConductive = true;
				OutInfo.SurfaceLabel = TEXT("Metal Pin / Lead");
			}
		}
		else
		{
			OutInfo.ContactKind = EProbeContactKind::InsulatedBody;
			OutInfo.bIsConductive = false;
			OutInfo.PrimaryNet = NAME_None;
			OutInfo.PinLabel = TEXT("Body (Insulated)");
			OutInfo.SurfaceLabel = TEXT("Insulated Body — Probe metal pin/lead");
		}
		return true;
	}

	// Case B: Hit bare PCB substrate (supports both top F.Cu and flipped bottom B.Cu solder side!)
	if (HitComp == PCBSubstrateMesh)
	{
		const bool bBottomSideHit = bIsFlipped || (LocalHit.Z < StandoffHeightZ + PCBThicknessZ * 0.5f);

		// Priority 1 — Exposed component solder pads / bottom solder joints
		int32 BestPadIdx = -1;
		float BestPadDistSq = FLT_MAX;
		for (int32 i = 0; i < ComponentPadCount; ++i)
		{
			const FNESPadRecord& Pad = AllPads[i];
			if ((bBottomSideHit && Pad.bTopSideOnly) || (!bBottomSideHit && Pad.bBottomSideOnly))
			{
				continue;
			}
			const float TolX = FMath::Max(Pad.HalfW + 0.06f, 0.16f);
			const float TolY = FMath::Max(Pad.HalfH + 0.06f, 0.16f);
			if (FMath::Abs(LocalHit.X - Pad.LocalPos.X) <= TolX && FMath::Abs(LocalHit.Y - Pad.LocalPos.Y) <= TolY)
			{
				const float D2 = FVector::DistSquared2D(LocalHit, Pad.LocalPos);
				if (D2 < BestPadDistSq)
				{
					BestPadDistSq = D2;
					BestPadIdx = i;
				}
			}
		}
		if (BestPadIdx >= 0)
		{
			const FNESPadRecord& Pad = AllPads[BestPadIdx];
			OutInfo.Designator = Pad.CompRef;
			PopulatePinInfo(Pad.CompRef, WorldImpactPoint, OutInfo);
			OutInfo.ExactWorldLocation = WorldImpactPoint;
			OutInfo.WorldLocation = WorldImpactPoint;
			bool bPadCompRemoved = false;
			if (CircuitGraph)
			{
				FBoardComponentSpec Spec;
				if (CircuitGraph->FindComponentSpec(Pad.CompRef, Spec) && !Spec.bIsInstalled)
				{
					bPadCompRemoved = true;
				}
			}
			OutInfo.bIsRemoved = bPadCompRemoved;
			if (IsUnconnectedNet(OutInfo.PrimaryNet))
			{
				OutInfo.ContactKind = EProbeContactKind::NoConnectPin;
				OutInfo.bIsConductive = false;
				OutInfo.PrimaryNet = NAME_None;
				OutInfo.SurfaceLabel = bPadCompRemoved
					? FString::Printf(TEXT("Empty NC Pad (%s Removed)"), *Pad.CompRef.ToString())
					: (bBottomSideHit ? TEXT("NC Solder Joint") : TEXT("NC Solder Pad"));
			}
			else
			{
				OutInfo.ContactKind = EProbeContactKind::ComponentPin;
				OutInfo.bIsConductive = true;
				OutInfo.SurfaceLabel = bPadCompRemoved
					? FString::Printf(TEXT("Empty Pad (%s Removed)"), *Pad.CompRef.ToString())
					: (bBottomSideHit ? TEXT("Solder Joint") : TEXT("Solder Pad"));
			}
			if (bPadCompRemoved)
			{
				OutInfo.VisualCondition = TEXT("Component removed — exposed copper land");
			}
			return true;
		}

		// Priority 2 — Exposed untented tinned vias
		int32 BestViaIdx = -1;
		float BestViaDistSq = FLT_MAX;
		for (int32 i = ComponentPadCount; i < AllPads.Num(); ++i)
		{
			const FNESPadRecord& Via = AllPads[i];
			const float HitR = FMath::Max(Via.HalfW + 0.07f, 0.14f);
			const float D2 = FVector::DistSquared2D(LocalHit, Via.LocalPos);
			if (D2 <= HitR * HitR && D2 < BestViaDistSq)
			{
				BestViaDistSq = D2;
				BestViaIdx = i;
			}
		}
		if (BestViaIdx >= 0)
		{
			const FNESPadRecord& Via = AllPads[BestViaIdx];
			FVector ViaLocal = Via.LocalPos;
			ViaLocal.Z = bBottomSideHit ? StandoffHeightZ : PCBTopZ;
			const bool bConductive = !IsUnconnectedNet(Via.NetName);
			OutInfo.bValid = true;
			OutInfo.ContactKind = EProbeContactKind::Via;
			OutInfo.bIsConductive = bConductive;
			OutInfo.PrimaryNet = bConductive ? Via.NetName : NAME_None;
			OutInfo.Designator = Via.CompRef;
			OutInfo.ValueString = TEXT("VIA");
			OutInfo.PinLabel = TEXT("Tinned Via");
			OutInfo.DisplayName = FString::Printf(TEXT("PCB Via (%s)"), bConductive ? *Via.NetName.ToString() : TEXT("NC"));
			OutInfo.SurfaceLabel = TEXT("Exposed Via (Conductive)");
			OutInfo.PinWorldLocation = BoardXform.TransformPosition(ViaLocal);
			OutInfo.ExactWorldLocation = WorldImpactPoint;
			OutInfo.WorldLocation = WorldImpactPoint;
			OutInfo.VisualCondition = TEXT("Untented tinned through-hole via");
			return true;
		}

		// Priority 3 — Copper traces on the visible side (F.Cu top or B.Cu bottom)
		const TArray<FNESTraceRecord>& SideTraces = bBottomSideHit ? BottomTraces : TopTraces;
		const TCHAR* LayerLabel = bBottomSideHit ? TEXT("B.Cu") : TEXT("F.Cu");
		const FVector2D Hit2D(LocalHit.X, LocalHit.Y);
		int32 BestTraceIdx = -1;
		float BestTraceDistSq = FLT_MAX;
		for (int32 i = 0; i < SideTraces.Num(); ++i)
		{
			const FNESTraceRecord& Trace = SideTraces[i];
			const float Tol = FMath::Max(Trace.HalfWidth + 0.05f, 0.09f);
			if (Hit2D.X < Trace.MinX - Tol || Hit2D.X > Trace.MaxX + Tol || Hit2D.Y < Trace.MinY - Tol || Hit2D.Y > Trace.MaxY + Tol)
			{
				continue;
			}
			const float D2 = DistPointToSegmentSq2D(Hit2D, Trace.Start2D, Trace.End2D);
			if (D2 <= Tol * Tol && D2 < BestTraceDistSq)
			{
				BestTraceDistSq = D2;
				BestTraceIdx = i;
			}
		}
		if (BestTraceIdx >= 0)
		{
			const FNESTraceRecord& Trace = SideTraces[BestTraceIdx];
			const bool bHasNet = !IsUnconnectedNet(Trace.NetName);
			const bool bConductive = bAllowProbingMaskedTraces && bHasNet;
			OutInfo.bValid = true;
			OutInfo.ContactKind = EProbeContactKind::CopperTrace;
			OutInfo.bIsConductive = bConductive;
			OutInfo.PrimaryNet = bHasNet ? Trace.NetName : NAME_None;
			OutInfo.Designator = TEXT("TRACE");
			OutInfo.ValueString = LayerLabel;
			OutInfo.PinLabel = bHasNet ? Trace.NetName.ToString() : TEXT("Copper");
			OutInfo.DisplayName = FString::Printf(TEXT("%s Trace (%s)"), LayerLabel, bHasNet ? *Trace.NetName.ToString() : TEXT("NC"));
			OutInfo.SurfaceLabel = bConductive
				? FString::Printf(TEXT("Exposed %s Trace"), LayerLabel)
				: FString::Printf(TEXT("Solder Mask over %s Trace (Insulated)"), LayerLabel);
			OutInfo.PinWorldLocation = WorldImpactPoint;
			OutInfo.ExactWorldLocation = WorldImpactPoint;
			OutInfo.WorldLocation = WorldImpactPoint;
			OutInfo.VisualCondition = bConductive ? TEXT("Exposed copper trace") : TEXT("Protected by green solder mask");
			return true;
		}

		// Priority 4 — Bare FR4 / solder mask
		OutInfo.bValid = true;
		OutInfo.ContactKind = EProbeContactKind::SolderMask;
		OutInfo.bIsConductive = false;
		OutInfo.PrimaryNet = NAME_None;
		OutInfo.Designator = TEXT("PCB");
		OutInfo.ValueString = TEXT("FR4");
		OutInfo.DisplayName = TEXT("PCB Solder Mask");
		OutInfo.PinLabel = TEXT("Solder Mask");
		OutInfo.SurfaceLabel = TEXT("PCB Solder Mask (Insulated)");
		OutInfo.PinWorldLocation = WorldImpactPoint;
		OutInfo.ExactWorldLocation = WorldImpactPoint;
		OutInfo.WorldLocation = WorldImpactPoint;
		OutInfo.VisualCondition = TEXT("Insulated FR4 / solder mask");
		return true;
	}

	return false;
}

void AMotherboardActor::SetHoveredPrimitive(UPrimitiveComponent* HitComp)
{
	if (!HoverRingMesh) return;
	if (!HitComp || !InteractiveLookup.Contains(HitComp))
	{
		HoverRingMesh->SetVisibility(false);
		return;
	}
	SetHoveredLocation(HitComp->GetComponentLocation(), 1.6f);
}

void AMotherboardActor::SetHoveredLocation(const FVector& WorldPos, float RingDiameterCm)
{
	SetHoverRingState(WorldPos, RingDiameterCm, false);
}

float AMotherboardActor::GetVisibleSurfaceWorldZ() const
{
	const float SideZ = bIsFlipped ? StandoffHeightZ : PCBTopZ;
	return GetActorTransform().TransformPosition(FVector(0.0f, 0.0f, SideZ)).Z;
}

void AMotherboardActor::SetHoverRingState(const FVector& WorldPos, float RingDiameterCm, bool bConductive)
{
	if (!HoverRingMesh) return;
	if (!ToolReticleMaterial)
	{
		ToolReticleMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_ToolReticleRing.M_ToolReticleRing"));
	}
	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(HoverRingMesh->GetMaterial(0));
	if (ToolReticleMaterial && FallbackPlane && HoverRingMesh->GetStaticMesh() != FallbackPlane)
	{
		HoverRingMesh->SetStaticMesh(FallbackPlane);
		HoverRingMesh->SetTranslucentSortPriority(10);
		MID = HoverRingMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, ToolReticleMaterial);
	}
	else if (!MID)
	{
		UMaterialInterface* ParentMat = ToolReticleMaterial ? ToolReticleMaterial.Get() : FallbackBaseMaterial.Get();
		if (ParentMat)
		{
			MID = HoverRingMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, ParentMat);
		}
	}

	const FVector LocalPos = GetActorTransform().InverseTransformPosition(WorldPos);
	const float RingZ = bIsFlipped
		? (FMath::Min(LocalPos.Z, StandoffHeightZ) - 0.030f)
		: (FMath::Max(LocalPos.Z, PCBTopZ) + 0.030f);
	const bool bUsingReticlePlane = (HoverRingMesh->GetStaticMesh() == FallbackPlane && ToolReticleMaterial != nullptr);
	HoverRingMesh->SetRelativeLocationAndRotation(FVector(LocalPos.X, LocalPos.Y, RingZ), FRotator::ZeroRotator);
	HoverRingMesh->SetRelativeScale3D(FVector(RingDiameterCm / 100.0f, RingDiameterCm / 100.0f, bUsingReticlePlane ? 1.0f : 0.025f));
	HoverRingMesh->SetVisibility(true);

	const FLinearColor Color = bConductive ? FLinearColor(0.14f, 1.0f, 0.45f, 1.0f) : FLinearColor(1.0f, 0.86f, 0.12f, 1.0f);
	if (MID)
	{
		if (bUsingReticlePlane)
		{
			const float RadiusCm = FMath::Max(RingDiameterCm * 0.5f, 0.12f);
			MID->SetVectorParameterValue(TEXT("RingColor"), Color);
			MID->SetScalarParameterValue(TEXT("BorderFraction"), FMath::Clamp(0.038f / RadiusCm, 0.035f, 0.16f));
			MID->SetScalarParameterValue(TEXT("Opacity"), 0.94f);
			MID->SetScalarParameterValue(TEXT("EmissiveBoost"), bConductive ? 2.6f : 2.3f);
		}
		else
		{
			const FLinearColor Emissive = bConductive ? FLinearColor(0.6f, 4.2f, 1.8f) : FLinearColor(2.8f, 2.2f, 0.15f);
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
			MID->SetVectorParameterValue(TEXT("EmissiveColor"), Emissive);
			MID->SetScalarParameterValue(TEXT("Roughness"), 0.15f);
			MID->SetScalarParameterValue(TEXT("Metallic"), 0.0f);
		}
	}
}

bool AMotherboardActor::GetPadWorldLocation(FName Designator, FVector& OutLocation) const
{
	const float SideZ = bIsFlipped ? StandoffHeightZ : PCBTopZ;
	const FString Str = Designator.ToString();
	FString CompStr = Str;
	FString PinStr;
	if (Str.Split(TEXT("."), &CompStr, &PinStr))
	{
		const FName CompRef(*CompStr);
		const FName PinName(*PinStr);
		if (const TArray<int32>* Idxs = PadsByComponent.Find(CompRef))
		{
			for (int32 idx : *Idxs)
			{
				if (AllPads[idx].PinName == PinName)
				{
					FVector Local = AllPads[idx].LocalPos;
					Local.Z = SideZ;
					OutLocation = GetActorTransform().TransformPosition(Local);
					return true;
				}
			}
		}
	}

	// Fallback: first pad of component
	if (const TArray<int32>* Idxs = PadsByComponent.Find(Designator))
	{
		if (Idxs->Num() > 0)
		{
			FVector Local = AllPads[(*Idxs)[0]].LocalPos;
			Local.Z = SideZ;
			OutLocation = GetActorTransform().TransformPosition(Local);
			return true;
		}
	}
	return false;
}

void AMotherboardActor::SetBoardPowered(bool bPowered)
{
	if (CircuitGraph)
	{
		CircuitGraph->SetBoardPowered(bPowered);
	}
	UpdateBoardVisualState();
}

bool AMotherboardActor::IsBoardPowered() const
{
	return CircuitGraph ? CircuitGraph->IsBoardPowered() : false;
}

void AMotherboardActor::UpdateBoardVisualState()
{
	const bool bPowered = CircuitGraph ? CircuitGraph->IsBoardPowered() : false;
	const bool bHealthy = CircuitGraph ? CircuitGraph->IsBoardHealthy() : false;
	const bool bIsASUS = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790);

	EnsureBurnVFXAssetsLoaded();
	RestoreCharredComponent();
	ActiveBurnIntensity = 0.0f;

	// Locate the active visually damaged component (if any)
	FName VisualFaultRef = NAME_None;
	if (CircuitGraph)
	{
		const FBoardProblem& ActiveProb = CircuitGraph->GetActiveProblem();
		if (ActiveProb.IsValid())
		{
			FBoardComponentSpec ProbSpec;
			if (CircuitGraph->FindComponentSpec(ActiveProb.FaultDesignator, ProbSpec) && ProbSpec.bIsInstalled && ProbSpec.ActiveFault != EFaultMode::None)
			{
				if (ActiveProb.VisualCue != EProblemVisualCue::None && ProbSpec.bVisuallyDamaged)
				{
					VisualFaultRef = ActiveProb.FaultDesignator;
					ActiveBurnIntensity = ActiveProb.BurnIntensity;
				}
			}
		}

		// Fallback for direct SetComponentFault calls (e.g. verification script)
		if (VisualFaultRef.IsNone())
		{
			for (const FBoardComponentSpec& Spec : CircuitGraph->Components)
			{
				if (Spec.bIsInstalled && Spec.ActiveFault != EFaultMode::None && Spec.bVisuallyDamaged)
				{
					VisualFaultRef = Spec.Designator;
					ActiveBurnIntensity = 1.0f;
					break;
				}
			}
		}
	}

	UStaticMeshComponent* FaultCompMesh = nullptr;
	if (!VisualFaultRef.IsNone())
	{
		if (TObjectPtr<UStaticMeshComponent>* FoundPtr = NamedComponentMeshes.Find(VisualFaultRef))
		{
			FaultCompMesh = FoundPtr->Get();
		}
	}

	if (FaultCompMesh && ActiveBurnIntensity > 0.01f)
	{
		CurrentlyCharredDesignator = VisualFaultRef;
		const FVector CompLoc = FaultCompMesh->GetRelativeLocation();
		const FString* CatPtr = ComponentCategories.Find(VisualFaultRef);
		const FString CatStr = CatPtr ? *CatPtr : FString();
		const FBoxSphereBounds LocalBounds = FaultCompMesh->GetStaticMesh() ? FaultCompMesh->GetStaticMesh()->GetBounds() : FBoxSphereBounds(FVector::ZeroVector, FVector(0.5f), 0.5f);
		const float HalfX = FMath::Clamp(static_cast<float>(LocalBounds.BoxExtent.X), 0.25f, 1.4f);
		const float HalfY = FMath::Clamp(static_cast<float>(LocalBounds.BoxExtent.Y), 0.25f, 1.4f);
		const float TopHeight = FMath::Clamp(static_cast<float>(LocalBounds.BoxExtent.Z) * 2.0f, 0.16f, 0.85f);

		ActiveBurnLocalPos = FVector(CompLoc.X, CompLoc.Y, PCBTopZ + TopHeight * 0.65f);

		// Apply bulged cap mesh when appropriate + charred component material
		if (!bIsASUS && CatStr == TEXT("cap_electrolytic") && MeshRadialCapBulged)
		{
			FaultCompMesh->SetStaticMesh(MeshRadialCapBulged.Get());
			AssignMatOrFallback(FaultCompMesh, 0, CharredComponentMaterial ? CharredComponentMaterial.Get() : CapFaultMaterial.Get(),
				FLinearColor(0.06f, 0.03f, 0.02f), 0.92f, 0.06f);
			AssignMatOrFallback(FaultCompMesh, 1, SilverMetalMaterial, FLinearColor(0.46f, 0.44f, 0.42f), 0.48f, 0.72f);
		}
		else if (bIsASUS && CatStr == TEXT("asus_solid_cap") && MeshASUSSolidCapFault)
		{
			FaultCompMesh->SetStaticMesh(MeshASUSSolidCapFault.Get());
			AssignMatOrFallback(FaultCompMesh, 0, CharredComponentMaterial ? CharredComponentMaterial.Get() : ASUSSolidCapFaultMaterial.Get(),
				FLinearColor(0.05f, 0.028f, 0.02f), 0.92f, 0.06f);
			AssignMatOrFallback(FaultCompMesh, 1, SilverMetalMaterial, FLinearColor(0.46f, 0.44f, 0.42f), 0.48f, 0.72f);
		}
		else
		{
			UMaterialInterface* CharBase = CharredComponentMaterial ? CharredComponentMaterial.Get() : FallbackBaseMaterial.Get();
			if (CharBase)
			{
				UMaterialInstanceDynamic* CharMID = FaultCompMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, CharBase);
				if (CharMID)
				{
					CharMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.03f, 0.02f, 0.015f));
					CharMID->SetScalarParameterValue(TEXT("Roughness"), 0.94f);
					CharMID->SetScalarParameterValue(TEXT("Metallic"), 0.02f);
					CharMID->SetScalarParameterValue(TEXT("BurnIntensity"), ActiveBurnIntensity);
					CharMID->SetScalarParameterValue(TEXT("EmberGlow"), bPowered ? ActiveBurnIntensity : 0.0f);
				}
			}
		}

		if (UMaterialInstanceDynamic* Slot0MID = Cast<UMaterialInstanceDynamic>(FaultCompMesh->GetMaterial(0)))
		{
			Slot0MID->SetScalarParameterValue(TEXT("BurnIntensity"), ActiveBurnIntensity);
			Slot0MID->SetScalarParameterValue(TEXT("EmberGlow"), bPowered ? ActiveBurnIntensity : 0.0f);
		}

		// Top PCB scorch halo (organic translucent radial burn mark)
		const float ScorchDiam = FMath::Clamp(FMath::Max(HalfX, HalfY) * 4.6f, 1.8f, 3.6f) * FMath::Lerp(0.72f, 1.08f, ActiveBurnIntensity);
		if (C1ScorchMarkMesh)
		{
			C1ScorchMarkMesh->SetVisibility(true);
			C1ScorchMarkMesh->SetRelativeLocation(FVector(CompLoc.X, CompLoc.Y, PCBTopZ + 0.015f));
			C1ScorchMarkMesh->SetRelativeRotation(FRotator(0.0f, 17.0f, 0.0f));
			C1ScorchMarkMesh->SetRelativeScale3D(FVector(ScorchDiam / 100.0f, ScorchDiam / 100.0f, 1.0f));
			UMaterialInterface* ScorchBase = BurnScorchMaterial ? BurnScorchMaterial.Get() : (bIsASUS ? ASUSScorchMarkMaterial.Get() : ScorchMarkMaterial.Get());
			if (ScorchBase)
			{
				UMaterialInstanceDynamic* ScorchMID = C1ScorchMarkMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, ScorchBase);
				if (ScorchMID)
				{
					ScorchMID->SetScalarParameterValue(TEXT("BurnIntensity"), ActiveBurnIntensity);
					ScorchMID->SetScalarParameterValue(TEXT("EmberGlow"), bPowered ? ActiveBurnIntensity : 0.0f);
				}
			}
		}

		// Bottom-side PCB heat scorch mark for severe burn damage
		if (BurnScorchBottomMesh)
		{
			const bool bShowBottom = (ActiveBurnIntensity >= 0.7f);
			BurnScorchBottomMesh->SetVisibility(bShowBottom);
			if (bShowBottom)
			{
				const float BotDiam = ScorchDiam * 0.78f;
				BurnScorchBottomMesh->SetRelativeLocation(FVector(CompLoc.X, CompLoc.Y, StandoffHeightZ - 0.015f));
				BurnScorchBottomMesh->SetRelativeScale3D(FVector(BotDiam / 100.0f, BotDiam / 100.0f, 1.0f));
				UMaterialInterface* ScorchBase = BurnScorchMaterial ? BurnScorchMaterial.Get() : (bIsASUS ? ASUSScorchMarkMaterial.Get() : ScorchMarkMaterial.Get());
				if (ScorchBase)
				{
					UMaterialInstanceDynamic* BotMID = BurnScorchBottomMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, ScorchBase);
					if (BotMID)
					{
						BotMID->SetScalarParameterValue(TEXT("BurnIntensity"), ActiveBurnIntensity * 0.75f);
						BotMID->SetScalarParameterValue(TEXT("EmberGlow"), bPowered ? (ActiveBurnIntensity * 0.45f) : 0.0f);
					}
				}
			}
		}

		// 3D charred soot / blister crust bumps clustered around the damaged component base seam
		const float EdgeR = FMath::Clamp(FMath::Max(HalfX, HalfY) * 1.12f, 0.26f, 0.92f);
		const FVector BlisterOffsets[3] = {
			FVector(EdgeR * 0.95f, EdgeR * 0.35f, 0.03f),
			FVector(-EdgeR * 0.82f, EdgeR * 0.55f, 0.02f),
			FVector(EdgeR * 0.12f, -EdgeR * 0.95f, 0.025f)
		};
		static const float BlisterScales[3] = { 0.0022f, 0.0017f, 0.0019f };
		for (int32 i = 0; i < BurnBlisterMeshes.Num(); ++i)
		{
			if (!BurnBlisterMeshes[i]) continue;
			const bool bShowBlister = (ActiveBurnIntensity >= 0.45f);
			BurnBlisterMeshes[i]->SetVisibility(bShowBlister);
			if (bShowBlister)
			{
				const float S = BlisterScales[i] * FMath::Lerp(0.75f, 1.15f, ActiveBurnIntensity);
				BurnBlisterMeshes[i]->SetRelativeLocation(FVector(
					CompLoc.X + BlisterOffsets[i].X,
					CompLoc.Y + BlisterOffsets[i].Y,
					PCBTopZ + BlisterOffsets[i].Z));
				BurnBlisterMeshes[i]->SetRelativeScale3D(FVector(S, S * 0.85f, S * 0.45f));
				AssignMatOrFallback(BurnBlisterMeshes[i], 0, nullptr, FLinearColor(0.015f, 0.011f, 0.008f), 0.96f, 0.02f);
			}
		}

		// Glowing thermal ember hotspot tucked at the damaged PCB base seam
		if (BurnEmberCoreMesh)
		{
			BurnEmberCoreMesh->SetRelativeLocation(FVector(CompLoc.X + EdgeR * 0.55f, CompLoc.Y + EdgeR * 0.25f, PCBTopZ + 0.035f));
			BurnEmberCoreMesh->SetVisibility(bPowered && ActiveBurnIntensity >= 0.45f);
			AssignMatOrFallback(BurnEmberCoreMesh, 0, nullptr, FLinearColor(1.0f, 0.25f, 0.03f), 0.2f, 0.0f,
				FLinearColor(5.5f * ActiveBurnIntensity, 1.1f * ActiveBurnIntensity, 0.10f * ActiveBurnIntensity));
		}
	}
	else
	{
		if (C1ScorchMarkMesh) C1ScorchMarkMesh->SetVisibility(false);
		if (BurnScorchBottomMesh) BurnScorchBottomMesh->SetVisibility(false);
		if (BurnEmberCoreMesh) BurnEmberCoreMesh->SetVisibility(false);
		if (BurnEmberLight)
		{
			BurnEmberLight->SetIntensity(0.0f);
			BurnEmberLight->SetVisibility(false);
		}
		for (UStaticMeshComponent* Blister : BurnBlisterMeshes)
		{
			if (Blister) Blister->SetVisibility(false);
		}
		for (FSmokePuffState& P : SmokePuffs)
		{
			if (P.Mesh) P.Mesh->SetVisibility(false);
		}
		for (FSparkState& S : SparkPool)
		{
			S.bActive = false;
			if (S.Mesh) S.Mesh->SetVisibility(false);
		}
	}

	if (bIsASUS)
	{
		// Dim or light up ROG crimson RGB accent bars with board power state
		const TCHAR* RgbParts[] = { TEXT("J_IO"), TEXT("HS_VRM_TOP"), TEXT("HS_PCH"), TEXT("M2_1"), TEXT("M2_2") };
		for (const TCHAR* RgbRef : RgbParts)
		{
			if (TObjectPtr<UStaticMeshComponent>* PartPtr = NamedComponentMeshes.Find(FName(RgbRef)))
			{
				UStaticMeshComponent* Part = *PartPtr;
				if (!bPowered)
				{
					AssignMatOrFallback(Part, 2, nullptr, FLinearColor(0.18f, 0.03f, 0.04f), 0.28f, 0.0f, FLinearColor::Black);
				}
				else if (ASUSROGAccentMaterial)
				{
					Part->SetMaterial(2, ASUSROGAccentMaterial);
				}
				else
				{
					AssignMatOrFallback(Part, 2, nullptr, FLinearColor(0.92f, 0.14f, 0.20f), 0.18f, 0.0f,
						bHealthy ? FLinearColor(4.5f, 0.25f, 0.35f) : FLinearColor(1.4f, 0.10f, 0.12f));
				}
			}
		}
	}

	if (StatusLEDMesh)
	{
		if (!bPowered)
		{
			AssignMatOrFallback(StatusLEDMesh, 0, nullptr, FLinearColor(0.04f, 0.045f, 0.05f), 0.25f, 0.1f, FLinearColor::Black);
		}
		else if (bHealthy)
		{
			AssignMatOrFallback(StatusLEDMesh, 0, LEDHealthyMaterial, FLinearColor(0.14f, 1.0f, 0.45f), 0.15f, 0.0f, FLinearColor(0.8f, 12.0f, 4.0f));
		}
		else
		{
			AssignMatOrFallback(StatusLEDMesh, 0, LEDFaultMaterial, FLinearColor(1.0f, 0.08f, 0.05f), 0.15f, 0.0f, FLinearColor(12.0f, 0.6f, 0.25f));
		}
	}

	if (StatusLEDLight)
	{
		StatusLEDLight->SetVisibility(bPowered);
		StatusLEDLight->SetIntensity(bPowered ? 8.0f : 0.0f);
		StatusLEDLight->SetLightColor(bHealthy ? FLinearColor(0.14f, 1.0f, 0.45f) : FLinearColor(1.0f, 0.08f, 0.05f));
	}
	SyncAllThroughHolePadVisuals(false);
}

void AMotherboardActor::AssignMatOrFallback(UStaticMeshComponent* Comp, int32 Slot, UMaterialInterface* Assigned, const FLinearColor& Color, float Roughness, float Metallic, const FLinearColor& Emissive)
{
	if (!Comp) return;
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

// --- Desoldering & Component Removal Simulation ---

float AMotherboardActor::GetSolderSolidusC() const
{
	const bool bIsASUS = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790);
	return bIsASUS ? 214.0f : 182.5f;
}

float AMotherboardActor::GetSolderLiquidusC() const
{
	// Lead-free SAC305 on modern ASUS ROG Z790 vs Sn63/Pb37 leaded solder on retro NES-001
	return (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? 217.0f : 183.0f;
}

bool AMotherboardActor::IsThroughHoleComponent(FName Designator) const
{
	const FString* CatPtr = ComponentCategories.Find(Designator);
	const FString Cat = CatPtr ? *CatPtr : FString();
	if (ActiveBoardProfile == EMotherboardProfile::NES_CPU_07)
	{
		return (Cat != TEXT("conn_cart72") && Cat != TEXT("conn_exp48"));
	}
	return (Cat == TEXT("asus_atx24") || Cat == TEXT("asus_eps8") || Cat == TEXT("asus_ddr5") ||
		Cat == TEXT("asus_pcie_x16") || Cat == TEXT("asus_pcie_x1") || Cat == TEXT("asus_sata") ||
		Cat == TEXT("asus_usb_header") || Cat == TEXT("asus_solid_cap"));
}

void AMotherboardActor::InitializePadPhysicalProperties()
{
	const bool bIsASUS = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790);
	PadSolderStates.SetNum(AllPads.Num());
	for (int32 i = 0; i < AllPads.Num(); ++i)
	{
		const FNESPadRecord& Pad = AllPads[i];
		FPadSolderState& P = PadSolderStates[i];
		P = FPadSolderState();
		P.Oxidation = bIsASUS ? 0.10f : 0.14f;
		P.bIsThroughHole = Pad.bHasPlatedThroughHole;

		const FString NetStr = Pad.NetName.ToString();
		if (NetStr.Contains(TEXT("GND")))
		{
			P.ThermalSinkFactor = 1.85f;
		}
		else if (NetStr == TEXT("/VCC") || NetStr == TEXT("/+9V") || NetStr == TEXT("+3V3_MAIN") ||
			NetStr == TEXT("+12V") || NetStr == TEXT("+5V") || NetStr == TEXT("VCORE"))
		{
			P.ThermalSinkFactor = 1.38f;
		}
		else
		{
			P.ThermalSinkFactor = 1.0f;
		}
	}
}

void AMotherboardActor::ApplyPadThermalDelta(FPadSolderState& P, float DeltaTempEquiv, float SolidusC, float LiquidusC, float LatentSpanC)
{
	const float EffLatent = FMath::Max(6.0f, LatentSpanC * FMath::Max(0.25f, P.SolderAmount));
	const float MeltSpanC = FMath::Max(0.5f, LiquidusC - SolidusC);

	if (DeltaTempEquiv > 0.0f)
	{
		float Remaining = DeltaTempEquiv;
		if (P.TemperatureC < SolidusC)
		{
			const float Need = SolidusC - P.TemperatureC;
			const float Used = FMath::Min(Remaining, Need);
			P.TemperatureC += Used;
			Remaining -= Used;
		}
		if (Remaining > 0.0f && P.MeltFraction < 1.0f && !P.IsCleared())
		{
			const float NeedLatent = (1.0f - P.MeltFraction) * EffLatent;
			const float UsedLatent = FMath::Min(Remaining, NeedLatent);
			P.MeltFraction = FMath::Clamp(P.MeltFraction + UsedLatent / EffLatent, 0.0f, 1.0f);
			P.TemperatureC = FMath::Max(P.TemperatureC, SolidusC + P.MeltFraction * MeltSpanC);
			Remaining -= UsedLatent;
		}
		else if (P.IsCleared() && P.TemperatureC >= SolidusC)
		{
			P.MeltFraction = 0.0f;
		}
		if (Remaining > 0.0f)
		{
			P.TemperatureC += Remaining;
		}
	}
	else if (DeltaTempEquiv < 0.0f)
	{
		float Remaining = -DeltaTempEquiv;
		if (P.TemperatureC > LiquidusC)
		{
			const float Need = P.TemperatureC - LiquidusC;
			const float Used = FMath::Min(Remaining, Need);
			P.TemperatureC -= Used;
			Remaining -= Used;
		}
		if (Remaining > 0.0f && P.MeltFraction > 0.0f && !P.IsCleared())
		{
			const float NeedLatent = P.MeltFraction * EffLatent;
			const float UsedLatent = FMath::Min(Remaining, NeedLatent);
			P.MeltFraction = FMath::Clamp(P.MeltFraction - UsedLatent / EffLatent, 0.0f, 1.0f);
			P.TemperatureC = FMath::Min(P.TemperatureC, SolidusC + P.MeltFraction * MeltSpanC);
			Remaining -= UsedLatent;
			if (P.MeltFraction <= 0.001f)
			{
				P.MeltFraction = 0.0f;
				if (P.Oxidation > 0.55f && P.FluxAmount <= 0.05f)
				{
					P.bColdJoint = true;
				}
			}
		}
		if (Remaining > 0.0f)
		{
			P.TemperatureC = FMath::Max(25.0f, P.TemperatureC - Remaining);
		}
	}
}

float AMotherboardActor::GetComponentThermalMass(FName Designator) const
{
	const FString* CatPtr = ComponentCategories.Find(Designator);
	const FString Cat = CatPtr ? *CatPtr : FString();
	if (Cat == TEXT("asus_smd_resistor") || Cat == TEXT("asus_smd_cap") || Cat == TEXT("asus_smd_fuse")) return 0.65f;
	if (Cat == TEXT("asus_solid_cap") || Cat == TEXT("asus_drmos") || Cat == TEXT("asus_ic_soic8")) return 0.90f;
	if (Cat == TEXT("cap_electrolytic") || Cat == TEXT("resistor") || Cat == TEXT("diode") || Cat == TEXT("cap_ceramic")) return 0.95f;
	if (Cat == TEXT("conn_rf_mod") || Cat == TEXT("asus_lga1700") || Cat == TEXT("conn_cart72") || Cat == TEXT("conn_exp48")) return 2.25f;
	if (Cat == TEXT("asus_choke") || Cat == TEXT("asus_atx24") || Cat == TEXT("asus_eps8") || Cat == TEXT("asus_ddr5") || Cat == TEXT("asus_pcie_x16")) return 1.75f;
	if (Cat.StartsWith(TEXT("ic_dip")) || Cat == TEXT("asus_ic_qfp")) return 1.25f;
	return 1.0f;
}

bool AMotherboardActor::CanRemoveComponent(FName Designator, FString& OutReason) const
{
	OutReason.Empty();
	if (Designator.IsNone())
	{
		OutReason = TEXT("No component selected");
		return false;
	}
	if (CircuitGraph)
	{
		FBoardComponentSpec Spec;
		if (!CircuitGraph->FindComponentSpec(Designator, Spec))
		{
			OutReason = TEXT("Unknown component");
			return false;
		}
		if (!Spec.bIsInstalled)
		{
			OutReason = TEXT("Already removed");
			return false;
		}
	}
	else if (!NamedComponentMeshes.Contains(Designator))
	{
		OutReason = TEXT("Unknown component");
		return false;
	}

	const FString* CatPtr = ComponentCategories.Find(Designator);
	const FString Cat = CatPtr ? *CatPtr : FString();
	if (Cat == TEXT("asus_test_pad"))
	{
		OutReason = TEXT("Printed copper test pad");
		return false;
	}
	if (Cat == TEXT("asus_vrm_io") || Cat == TEXT("asus_vrm_top") || Cat == TEXT("asus_pch_armor") || Cat == TEXT("asus_m2_heatsink"))
	{
		OutReason = TEXT("Screwed heatsink armor — not soldered");
		return false;
	}
	return true;
}

FComponentDesolderSummary AMotherboardActor::GetComponentDesolderSummary(FName Designator) const
{
	FComponentDesolderSummary S;
	S.Designator = Designator;
	S.LiquidusTempC = GetSolderLiquidusC();
	if (Designator.IsNone())
	{
		return S;
	}
	if (CircuitGraph)
	{
		FBoardComponentSpec Spec;
		if (CircuitGraph->FindComponentSpec(Designator, Spec))
		{
			S.bValid = true;
			S.ValueString = Spec.ValueString;
			S.bIsInstalled = Spec.bIsInstalled;
		}
	}
	if (!S.bValid && NamedComponentMeshes.Contains(Designator))
	{
		S.bValid = true;
	}
	if (!S.bValid)
	{
		return S;
	}

	S.bCanBeRemoved = CanRemoveComponent(Designator, S.NonRemovableReason);

	if (const TArray<int32>* Idxs = PadsByComponent.Find(Designator))
	{
		S.TotalPins = Idxs->Num();
		float SumSolder = 0.0f;
		float SumFlux = 0.0f;
		float SumMelt = 0.0f;
		float SumOx = 0.0f;
		int32 ValidStates = 0;
		for (int32 PadIdx : *Idxs)
		{
			if (!PadSolderStates.IsValidIndex(PadIdx)) continue;
			const FPadSolderState& P = PadSolderStates[PadIdx];
			++ValidStates;
			SumSolder += P.SolderAmount;
			SumFlux += P.FluxAmount;
			SumMelt += P.MeltFraction;
			SumOx += P.Oxidation;
			S.MaxPadTempC = FMath::Max(S.MaxPadTempC, P.TemperatureC);
			if (P.bPadLifted)
			{
				++S.DamagedPads;
			}
			else if (P.IsCleared())
			{
				++S.ClearedPins;
			}
			else if (P.IsMolten(S.LiquidusTempC))
			{
				++S.MoltenPins;
			}
			else if (P.IsPasty(S.LiquidusTempC))
			{
				++S.PastyPins;
				++S.SolidPins;
			}
			else
			{
				++S.SolidPins;
			}
		}
		if (ValidStates > 0)
		{
			const float InvN = 1.0f / static_cast<float>(ValidStates);
			S.AvgSolderRemaining = SumSolder * InvN;
			S.AvgFluxAmount = SumFlux * InvN;
			S.AvgMeltFraction = SumMelt * InvN;
			S.AvgOxidation = SumOx * InvN;
		}
		S.bAwaitingSolder = PendingSolderComponents.Contains(Designator);
		S.bReadyToExtract = S.bCanBeRemoved && S.TotalPins > 0 && S.SolidPins == 0;
	}
	return S;
}

bool AMotherboardActor::GetPadSolderState(int32 PadIndex, FPadSolderState& OutState, FName& OutCompRef, FName& OutPinName) const
{
	if (!AllPads.IsValidIndex(PadIndex) || !PadSolderStates.IsValidIndex(PadIndex))
	{
		return false;
	}
	OutState = PadSolderStates[PadIndex];
	OutCompRef = AllPads[PadIndex].CompRef;
	OutPinName = AllPads[PadIndex].PinName;
	return true;
}

bool AMotherboardActor::IsPadThroughHole(int32 PadIndex) const
{
	return AllPads.IsValidIndex(PadIndex) && AllPads[PadIndex].bHasPlatedThroughHole;
}

bool AMotherboardActor::IsPadLeadPresent(int32 PadIndex) const
{
	if (!AllPads.IsValidIndex(PadIndex))
	{
		return false;
	}
	const FNESPadRecord& Pad = AllPads[PadIndex];
	if (Pad.bIsVia || !Pad.bHasPlatedThroughHole)
	{
		return false;
	}
	const FName CompRef = Pad.CompRef;
	if (TweezerGrabState.Designator == CompRef && TweezerGrabState.Phase == ETweezerGrabPhase::Carrying)
	{
		return false;
	}
	if (PendingSolderComponents.Contains(CompRef))
	{
		return true;
	}
	if (RemovedComponents.ContainsByPredicate([CompRef](const FRemovedComponentRecord& R) { return R.Designator == CompRef; }))
	{
		return false;
	}
	if (CircuitGraph)
	{
		FBoardComponentSpec Spec;
		if (CircuitGraph->FindComponentSpec(CompRef, Spec) && !Spec.bIsInstalled)
		{
			return false;
		}
	}
	return true;
}

float AMotherboardActor::GetPadDrillRadiusCm(int32 PadIndex) const
{
	if (!AllPads.IsValidIndex(PadIndex) || !AllPads[PadIndex].bHasPlatedThroughHole)
	{
		return 0.0f;
	}
	return FMath::Max(AllPads[PadIndex].DrillHalfW, AllPads[PadIndex].DrillHalfH);
}

bool AMotherboardActor::GetPadVisualMetrics(int32 PadIndex, float& OutSolderAmount, float& OutHasLead, bool& bOutHasLeadInstanceVisible) const
{
	OutSolderAmount = 0.0f;
	OutHasLead = 0.0f;
	bOutHasLeadInstanceVisible = false;
	if (!AllPads.IsValidIndex(PadIndex) || !PadSolderStates.IsValidIndex(PadIndex) || !PadVisualBindings.IsValidIndex(PadIndex))
	{
		return false;
	}
	const FTHTPadVisualBinding& B = PadVisualBindings[PadIndex];
	if (B.TopPadInstanceIdx == INDEX_NONE)
	{
		return false;
	}
	UInstancedStaticMeshComponent* TargetISM = B.bUsesRectPadISM ? THTPadRectISM.Get() : THTPadCircleISM.Get();
	if (!TargetISM || TargetISM->NumCustomDataFloats < 2)
	{
		return false;
	}
	const int32 BaseIdx = B.TopPadInstanceIdx * TargetISM->NumCustomDataFloats;
	if (!TargetISM->PerInstanceSMCustomData.IsValidIndex(BaseIdx + 1))
	{
		return false;
	}
	OutSolderAmount = TargetISM->PerInstanceSMCustomData[BaseIdx + 0];
	OutHasLead = TargetISM->PerInstanceSMCustomData[BaseIdx + 1];
	if (B.TopLeadInstanceIdx != INDEX_NONE && B.BottomLeadInstanceIdx != INDEX_NONE && THTComponentLeadISM)
	{
		FTransform TopLeadXf, BottomLeadXf;
		if (THTComponentLeadISM->GetInstanceTransform(B.TopLeadInstanceIdx, TopLeadXf, false) &&
			THTComponentLeadISM->GetInstanceTransform(B.BottomLeadInstanceIdx, BottomLeadXf, false))
		{
			bOutHasLeadInstanceVisible = (TopLeadXf.GetScale3D().Z > 0.001) && (BottomLeadXf.GetScale3D().Z > 0.001);
		}
	}
	return true;
}

void AMotherboardActor::GetThroughHoleLeadDimensions(FName CompRef, const FNESPadRecord& Pad, float& OutRxCm, float& OutRyCm, float& OutTopHeightCm, float& OutBottomHeightCm) const
{
	const float OuterRx = FMath::Max(Pad.HalfW, Pad.DrillHalfW * 1.65f);
	const float OuterRy = FMath::Max(Pad.HalfH, Pad.DrillHalfH * 1.65f);
	const float RenderDrillRx = OuterRx * 0.50f;
	const float RenderDrillRy = OuterRy * 0.50f;

	if (Pad.DrillHalfH > Pad.DrillHalfW * 2.0f)
	{
		// Elongated mounting / ground tabs (e.g. P3.6 shield lugs)
		OutRxCm = FMath::Clamp(Pad.DrillHalfW * 0.55f, 0.022f, FMath::Max(0.025f, RenderDrillRx * 0.72f));
		OutRyCm = FMath::Clamp(Pad.DrillHalfH * 0.72f, 0.032f, FMath::Max(0.035f, FMath::Min(0.22f, RenderDrillRy * 0.76f)));
	}
	else
	{
		const float LeadR = FMath::Clamp(FMath::Min(Pad.DrillHalfW, Pad.DrillHalfH) * 0.56f, 0.018f, 0.042f);
		const float MaxR = FMath::Max(0.018f, FMath::Min(RenderDrillRx, RenderDrillRy) * 0.72f);
		OutRxCm = FMath::Min(LeadR, MaxR);
		OutRyCm = OutRxCm;
	}

	const FString* CatPtr = ComponentCategories.Find(CompRef);
	const FString Cat = CatPtr ? *CatPtr : FString();
	if (Cat.StartsWith(TEXT("ic_dip")) || Cat == TEXT("resistor") || Cat == TEXT("inductor"))
	{
		OutTopHeightCm = 0.19f;
	}
	else if (Cat == TEXT("transistor"))
	{
		OutTopHeightCm = 0.24f;
	}
	else if (Cat == TEXT("resistor_array") || Cat == TEXT("diode_array"))
	{
		OutTopHeightCm = 0.16f;
	}
	else if (Cat == TEXT("diode"))
	{
		OutTopHeightCm = 0.13f;
	}
	else if (Cat == TEXT("cap_ceramic"))
	{
		OutTopHeightCm = 0.12f;
	}
	else if (Cat == TEXT("resonator"))
	{
		OutTopHeightCm = 0.10f;
	}
	else if (Cat == TEXT("cap_trimmer"))
	{
		OutTopHeightCm = 0.08f;
	}
	else if (Cat == TEXT("cap_electrolytic"))
	{
		OutTopHeightCm = 0.065f;
	}
	else
	{
		OutTopHeightCm = 0.045f;
	}

	if (CompRef == TEXT("P3") || CompRef == TEXT("P6") || CompRef == TEXT("J_ATX24") ||
		CompRef == TEXT("J_EPS1") || CompRef == TEXT("PCIEX16_1"))
	{
		OutBottomHeightCm = 0.12f;
	}
	else
	{
		OutBottomHeightCm = 0.11f;
	}
}

float AMotherboardActor::GetComponentLeadLiftCm(FName CompRef) const
{
	if (TweezerGrabState.Designator == CompRef && TweezerGrabState.Phase == ETweezerGrabPhase::Extracting)
	{
		return TweezerGrabState.CurrentLiftCm;
	}
	return 0.0f;
}

void AMotherboardActor::RebuildThroughHolePadVisuals()
{
	if (!THTPadCircleISM || !THTPadRectISM || !THTComponentLeadISM)
	{
		return;
	}
	EnsureThroughHoleAssetsLoaded();

	UStaticMesh* CircleMesh = MeshTHTPadCircle ? MeshTHTPadCircle.Get() : FallbackCylinder.Get();
	UStaticMesh* RectMesh = MeshTHTPadRect ? MeshTHTPadRect.Get() : FallbackCylinder.Get();
	UStaticMesh* LeadMesh = MeshTHTLead ? MeshTHTLead.Get() : FallbackCylinder.Get();
	UMaterialInterface* PadMat = ThroughHolePadMaterial ? ThroughHolePadMaterial.Get() : FallbackBaseMaterial.Get();
	UMaterialInterface* LeadMat = THTLeadMaterial ? THTLeadMaterial.Get() : FallbackBaseMaterial.Get();

	THTPadCircleISM->SetStaticMesh(CircleMesh);
	THTPadRectISM->SetStaticMesh(RectMesh);
	THTComponentLeadISM->SetStaticMesh(LeadMesh);
	if (PadMat)
	{
		THTPadCircleISM->SetMaterial(0, PadMat);
		THTPadRectISM->SetMaterial(0, PadMat);
	}
	if (LeadMat)
	{
		THTComponentLeadISM->SetMaterial(0, LeadMat);
	}

	THTPadCircleISM->ClearInstances();
	THTPadRectISM->ClearInstances();
	THTComponentLeadISM->ClearInstances();
	THTPadCircleISM->NumCustomDataFloats = 10;
	THTPadRectISM->NumCustomDataFloats = 10;

	PadVisualBindings.SetNum(AllPads.Num());
	for (int32 i = 0; i < AllPads.Num(); ++i)
	{
		FTHTPadVisualBinding& B = PadVisualBindings[i];
		B = FTHTPadVisualBinding();

		const FNESPadRecord& Pad = AllPads[i];
		if (!Pad.bHasPlatedThroughHole)
		{
			continue;
		}

		const float OuterRx = FMath::Max(Pad.HalfW, Pad.DrillHalfW * 1.65f);
		const float OuterRy = FMath::Max(Pad.HalfH, Pad.DrillHalfH * 1.65f);
		const FVector PadScale(OuterRx, OuterRy, 1.0f);

		UInstancedStaticMeshComponent* TargetISM = Pad.bIsRectPad ? THTPadRectISM.Get() : THTPadCircleISM.Get();
		B.bUsesRectPadISM = Pad.bIsRectPad;

		const FTransform TopXf(
			FRotator(0.0f, Pad.PadYawDeg, 0.0f),
			FVector(Pad.LocalPos.X, Pad.LocalPos.Y, PCBTopZ + 0.001f),
			PadScale);
		const FTransform BottomXf(
			FRotator(0.0f, Pad.PadYawDeg, 180.0f),
			FVector(Pad.LocalPos.X, Pad.LocalPos.Y, StandoffHeightZ - 0.001f),
			PadScale);

		B.TopPadInstanceIdx = TargetISM->AddInstance(TopXf, false);
		B.BottomPadInstanceIdx = TargetISM->AddInstance(BottomXf, false);

		if (!Pad.bIsVia)
		{
			GetThroughHoleLeadDimensions(Pad.CompRef, Pad, B.LeadRxCm, B.LeadRyCm, B.LeadTopHeightCm, B.LeadBottomHeightCm);
			const FTransform TopLeadXf(
				FRotator(0.0f, Pad.PadYawDeg, 0.0f),
				FVector(Pad.LocalPos.X, Pad.LocalPos.Y, PCBTopZ + 0.002f),
				FVector(B.LeadRxCm, B.LeadRyCm, B.LeadTopHeightCm));
			const FTransform BottomLeadXf(
				FRotator(0.0f, Pad.PadYawDeg, 180.0f),
				FVector(Pad.LocalPos.X, Pad.LocalPos.Y, StandoffHeightZ - 0.002f),
				FVector(B.LeadRxCm, B.LeadRyCm, B.LeadBottomHeightCm));
			B.TopLeadInstanceIdx = THTComponentLeadISM->AddInstance(TopLeadXf, false);
			B.BottomLeadInstanceIdx = THTComponentLeadISM->AddInstance(BottomLeadXf, false);
		}
	}

	SyncAllThroughHolePadVisuals(true);
}

void AMotherboardActor::SyncAllThroughHolePadVisuals(bool bForce)
{
	if (!THTPadCircleISM || !THTPadRectISM || !THTComponentLeadISM)
	{
		return;
	}
	if (PadVisualBindings.Num() != AllPads.Num() || PadSolderStates.Num() != AllPads.Num())
	{
		return;
	}

	const float MetalStyle = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? 1.0f : 0.0f;
	bool bCircleDirty = false;
	bool bRectDirty = false;
	bool bLeadDirty = false;

	for (int32 i = 0; i < AllPads.Num(); ++i)
	{
		FTHTPadVisualBinding& B = PadVisualBindings[i];
		if (B.TopPadInstanceIdx == INDEX_NONE)
		{
			continue;
		}
		const FNESPadRecord& Pad = AllPads[i];
		const FPadSolderState& P = PadSolderStates[i];
		const bool bHasLead = IsPadLeadPresent(i);
		const float LeadLift = bHasLead ? GetComponentLeadLiftCm(Pad.CompRef) : 0.0f;
		const float EffOxidation = P.bColdJoint ? FMath::Max(0.85f, P.Oxidation) : P.Oxidation;

		const bool bDirty = bForce || !B.bSyncedOnce
			|| !FMath::IsNearlyEqual(B.LastSolderAmount, P.SolderAmount, 0.002f)
			|| !FMath::IsNearlyEqual(B.LastMeltFraction, P.MeltFraction, 0.005f)
			|| !FMath::IsNearlyEqual(B.LastOxidation, EffOxidation, 0.005f)
			|| !FMath::IsNearlyEqual(B.LastLeadLiftCm, LeadLift, 0.002f)
			|| B.bLastHasLead != bHasLead
			|| B.bLastPadLifted != P.bPadLifted;

		if (!bDirty)
		{
			continue;
		}

		B.LastSolderAmount = P.SolderAmount;
		B.LastMeltFraction = P.MeltFraction;
		B.LastOxidation = EffOxidation;
		B.LastLeadLiftCm = LeadLift;
		B.bLastHasLead = bHasLead;
		B.bLastPadLifted = P.bPadLifted;
		B.bSyncedOnce = true;

		const float OuterRx = FMath::Max(Pad.HalfW, Pad.DrillHalfW * 1.65f);
		const float OuterRy = FMath::Max(Pad.HalfH, Pad.DrillHalfH * 1.65f);
		const float Data[10] = {
			P.SolderAmount,
			bHasLead ? 1.0f : 0.0f,
			Pad.bIsVia ? 1.0f : 0.0f,
			P.bPadLifted ? 1.0f : 0.0f,
			OuterRx * 0.50f,
			OuterRy * 0.50f,
			PCBThicknessZ,
			MetalStyle,
			P.MeltFraction,
			EffOxidation
		};

		UInstancedStaticMeshComponent* TargetISM = B.bUsesRectPadISM ? THTPadRectISM.Get() : THTPadCircleISM.Get();
		TargetISM->SetCustomData(B.TopPadInstanceIdx, MakeArrayView(Data, 10), false);
		TargetISM->SetCustomData(B.BottomPadInstanceIdx, MakeArrayView(Data, 10), false);
		if (B.bUsesRectPadISM)
		{
			bRectDirty = true;
		}
		else
		{
			bCircleDirty = true;
		}

		if (B.TopLeadInstanceIdx != INDEX_NONE && B.BottomLeadInstanceIdx != INDEX_NONE)
		{
			if (!bHasLead)
			{
				const FTransform HiddenXf(FRotator::ZeroRotator, FVector(Pad.LocalPos.X, Pad.LocalPos.Y, PCBTopZ), FVector::ZeroVector);
				THTComponentLeadISM->UpdateInstanceTransform(B.TopLeadInstanceIdx, HiddenXf, false, false, false);
				THTComponentLeadISM->UpdateInstanceTransform(B.BottomLeadInstanceIdx, HiddenXf, false, false, false);
			}
			else
			{
				const FTransform TopLeadXf(
					FRotator(0.0f, Pad.PadYawDeg, 0.0f),
					FVector(Pad.LocalPos.X, Pad.LocalPos.Y, PCBTopZ + 0.002f + LeadLift),
					FVector(B.LeadRxCm, B.LeadRyCm, B.LeadTopHeightCm));
				const float RemBottom = FMath::Max(0.0f, B.LeadBottomHeightCm - LeadLift);
				const FTransform BottomLeadXf(
					FRotator(0.0f, Pad.PadYawDeg, 180.0f),
					FVector(Pad.LocalPos.X, Pad.LocalPos.Y, StandoffHeightZ - 0.002f),
					RemBottom > 0.005f ? FVector(B.LeadRxCm, B.LeadRyCm, RemBottom) : FVector::ZeroVector);
				THTComponentLeadISM->UpdateInstanceTransform(B.TopLeadInstanceIdx, TopLeadXf, false, false, false);
				THTComponentLeadISM->UpdateInstanceTransform(B.BottomLeadInstanceIdx, BottomLeadXf, false, false, false);
			}
			bLeadDirty = true;
		}
	}

	if (bCircleDirty) THTPadCircleISM->MarkRenderStateDirty();
	if (bRectDirty) THTPadRectISM->MarkRenderStateDirty();
	if (bLeadDirty) THTComponentLeadISM->MarkRenderStateDirty();
}

FVector AMotherboardActor::GetPadSurfacePoint(int32 PadIndex) const
{
	FVector Local = AllPads[PadIndex].LocalPos;
	Local.Z = bIsFlipped ? StandoffHeightZ : PCBTopZ;
	return GetActorTransform().TransformPosition(Local);
}

int32 AMotherboardActor::FindNearestPadIndexAtWorld(const FVector& WorldPos, float MaxRadiusCm, FName FilterComponent, bool bIncludeVias) const
{
	if (MaxRadiusCm < 0.0f || PadSolderStates.Num() != AllPads.Num())
	{
		return INDEX_NONE;
	}
	const FVector LocalHit = GetActorTransform().InverseTransformPosition(WorldPos);
	const bool bBottomSide = bIsFlipped || (LocalHit.Z < StandoffHeightZ + PCBThicknessZ * 0.5f);
	const float MaxDistSq = MaxRadiusCm * MaxRadiusCm;

	int32 BestIdx = INDEX_NONE;
	float BestDistSq = MaxDistSq;

	auto TestPad = [&](int32 Idx)
	{
		const FNESPadRecord& Pad = AllPads[Idx];
		if ((bBottomSide && Pad.bTopSideOnly) || (!bBottomSide && Pad.bBottomSideOnly))
		{
			return;
		}
		const float D2 = FVector::DistSquared2D(LocalHit, Pad.LocalPos);
		if (D2 <= BestDistSq)
		{
			BestDistSq = D2;
			BestIdx = Idx;
		}
	};

	if (!FilterComponent.IsNone())
	{
		if (const TArray<int32>* Idxs = PadsByComponent.Find(FilterComponent))
		{
			for (int32 Idx : *Idxs)
			{
				TestPad(Idx);
			}
		}
		return BestIdx;
	}

	const int32 Count = bIncludeVias ? AllPads.Num() : ComponentPadCount;
	for (int32 i = 0; i < Count; ++i)
	{
		TestPad(i);
	}
	return BestIdx;
}

FName AMotherboardActor::FindComponentAtWorld(const FVector& WorldPos, float MaxRadiusCm) const
{
	const int32 PadIdx = FindNearestPadIndexAtWorld(WorldPos, MaxRadiusCm, NAME_None, false);
	if (PadIdx != INDEX_NONE)
	{
		return AllPads[PadIdx].CompRef;
	}
	const FVector LocalHit = GetActorTransform().InverseTransformPosition(WorldPos);
	FName BestRef = NAME_None;
	float BestD2 = MaxRadiusCm * MaxRadiusCm;
	for (const auto& Pair : NamedComponentMeshes)
	{
		if (!Pair.Value || !Pair.Value->IsVisible()) continue;
		const float D2 = FVector::DistSquared2D(LocalHit, Pair.Value->GetRelativeLocation());
		if (D2 <= BestD2)
		{
			BestD2 = D2;
			BestRef = Pair.Key;
		}
	}
	return BestRef;
}

bool AMotherboardActor::ApplySolderingIronHeat(const FVector& WorldPos, float TipTempC, float DeltaTime, FName& OutAffectedComp, int32& OutAffectedPadIndex)
{
	float DummyDraw = 0.0f;
	float DummyMelt = 0.0f;
	return ApplySolderingIronHeatWithDroop(WorldPos, TipTempC, DeltaTime, OutAffectedComp, OutAffectedPadIndex, DummyDraw, DummyMelt);
}

bool AMotherboardActor::ApplySolderingIronHeatWithDroop(const FVector& WorldPos, float TipTempC, float DeltaTime, FName& OutAffectedComp, int32& OutAffectedPadIndex, float& OutTipHeatDrawC, float& OutPadMeltFraction)
{
	OutAffectedComp = NAME_None;
	OutAffectedPadIndex = INDEX_NONE;
	OutTipHeatDrawC = 0.0f;
	OutPadMeltFraction = 0.0f;
	if (DeltaTime <= 0.0f || PadSolderStates.Num() != AllPads.Num())
	{
		return false;
	}

	const int32 PadIdx = FindNearestPadIndexAtWorld(WorldPos, IronRadiusCm);
	if (PadIdx == INDEX_NONE)
	{
		return false;
	}

	OutAffectedPadIndex = PadIdx;
	OutAffectedComp = AllPads[PadIdx].CompRef;

	const float SolidusC = GetSolderSolidusC();
	const float LiquidusC = GetSolderLiquidusC();
	const float LatentSpanC = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? 44.0f : 34.0f;
	const float ThermalMass = GetComponentThermalMass(OutAffectedComp);
	const bool bPowered = IsBoardPowered();

	FPadSolderState& P = PadSolderStates[PadIdx];
	const float ContactH = 1.55f * (1.0f + 0.65f * P.FluxAmount) * (1.0f + 0.35f * P.MeltFraction) * (1.0f - 0.25f * P.Oxidation);
	const float DeltaT = FMath::Max(0.0f, TipTempC - P.TemperatureC);
	const float DeltaEquiv = (ContactH * DeltaT * DeltaTime) / FMath::Max(0.45f, ThermalMass * FMath::Sqrt(P.ThermalSinkFactor));
	ApplyPadThermalDelta(P, DeltaEquiv, SolidusC, LiquidusC, LatentSpanC);
	OutTipHeatDrawC = DeltaEquiv * 0.22f * P.ThermalSinkFactor;
	OutPadMeltFraction = P.MeltFraction;

	if (P.TemperatureC >= 145.0f && P.FluxAmount > 0.0f)
	{
		// Chemical rosin flux activation strips surface oxide while boiling off
		P.Oxidation = FMath::Max(0.02f, P.Oxidation - 0.55f * DeltaTime);
		P.FluxAmount = FMath::Max(0.0f, P.FluxAmount - 0.13f * DeltaTime);
	}
	else if (P.TemperatureC >= LiquidusC && P.FluxAmount <= 0.02f)
	{
		// Unfluxed molten solder slowly oxidizes
		P.Oxidation = FMath::Min(0.95f, P.Oxidation + 0.06f * DeltaTime);
	}

	if (P.TemperatureC > LiquidusC + 140.0f)
	{
		const float StressMult = (P.FluxAmount > 0.1f ? 0.4f : 1.0f) * (bPowered ? 2.0f : 1.0f);
		P.ThermalStress = FMath::Clamp(P.ThermalStress + 0.18f * StressMult * DeltaTime, 0.0f, 1.0f);
		if (P.ThermalStress >= 0.99f)
		{
			P.bPadLifted = true;
		}
	}

	// Conduct partial heat (28%) to sibling pads of the same component within 0.45cm
	if (const TArray<int32>* Siblings = PadsByComponent.Find(OutAffectedComp))
	{
		const FVector CenterLocal = AllPads[PadIdx].LocalPos;
		for (int32 SibIdx : *Siblings)
		{
			if (SibIdx == PadIdx || !PadSolderStates.IsValidIndex(SibIdx)) continue;
			if (!AllPads[SibIdx].IsAccessibleFrom(bIsFlipped)) continue;
			if (FVector::DistSquared2D(CenterLocal, AllPads[SibIdx].LocalPos) <= FMath::Square(0.45f))
			{
				FPadSolderState& SP = PadSolderStates[SibIdx];
				const float SibDeltaT = FMath::Max(0.0f, TipTempC - SP.TemperatureC);
				const float SibEquiv = (ContactH * 0.28f * SibDeltaT * DeltaTime) / FMath::Max(0.45f, ThermalMass * FMath::Sqrt(SP.ThermalSinkFactor));
				ApplyPadThermalDelta(SP, SibEquiv, SolidusC, LiquidusC, LatentSpanC);
			}
		}
	}

	SyncAllThroughHolePadVisuals(false);
	return true;
}

bool AMotherboardActor::ApplySolderWireFeed(const FVector& WorldPos, float TipTempC, float DeltaTime, FName& OutAffectedComp, int32& OutAffectedPadIndex)
{
	float HeatDraw = 0.0f;
	float MeltFrac = 0.0f;
	if (!ApplySolderingIronHeatWithDroop(WorldPos, TipTempC, DeltaTime, OutAffectedComp, OutAffectedPadIndex, HeatDraw, MeltFrac))
	{
		return false;
	}
	return FeedSolderToHotPad(OutAffectedPadIndex, TipTempC, DeltaTime);
}

bool AMotherboardActor::FeedSolderToHotPad(int32 PadIndex, float TipTempC, float DeltaTime)
{
	if (!PadSolderStates.IsValidIndex(PadIndex) || DeltaTime <= 0.0f) return false;

	FPadSolderState& P = PadSolderStates[PadIndex];
	const float LiquidusC = GetSolderLiquidusC();
	if (P.bPadLifted || P.SolderAmount >= FPadSolderState::MaxSolderAmount ||
		TipTempC < LiquidusC || P.TemperatureC < LiquidusC)
	{
		return false;
	}

	// Only wire that actually melts contributes solder and rosin.
	const float Added = FMath::Min(0.85f * DeltaTime, FPadSolderState::MaxSolderAmount - P.SolderAmount);
	P.SolderAmount += Added;
	P.FluxAmount = FMath::Min(1.0f, P.FluxAmount + Added * (0.45f / 0.85f));
	P.MeltFraction = P.IsCleared() ? 0.0f : 1.0f;
	P.Oxidation = FMath::Max(0.02f, P.Oxidation - Added * (0.95f / 0.85f));
	P.bColdJoint = false;

	const FName Ref = AllPads[PadIndex].CompRef;
	if (PendingSolderComponents.Contains(Ref) && HasSolderOnAllPins(Ref))
	{
		PendingSolderComponents.Remove(Ref);
		RemovedComponents.RemoveAll([Ref](const FRemovedComponentRecord& R) { return R.Designator == Ref; });
		if (CircuitGraph) CircuitGraph->SetComponentInstalled(Ref, true);
		UpdateBoardVisualState();
	}
	SyncAllThroughHolePadVisuals(false);
	return true;
}

bool AMotherboardActor::HasSolderOnAllPins(FName Ref) const
{
	const TArray<int32>* Pins = PadsByComponent.Find(Ref);
	if (!Pins || Pins->IsEmpty()) return false;
	for (int32 Idx : *Pins)
	{
		const FPadSolderState& P = PadSolderStates[Idx];
		if (P.bPadLifted || P.SolderAmount < 0.25f) return false;
	}
	return true;
}

int32 AMotherboardActor::ApplyHotAirHeat(const FVector& WorldPos, float AirTempC, float NozzleRadiusCm, float DeltaTime, FName& OutPrimaryComp)
{
	OutPrimaryComp = NAME_None;
	if (DeltaTime <= 0.0f || NozzleRadiusCm <= 0.0f || PadSolderStates.Num() != AllPads.Num())
	{
		return 0;
	}

	const FVector LocalHit = GetActorTransform().InverseTransformPosition(WorldPos);
	const bool bBottomSide = bIsFlipped || (LocalHit.Z < StandoffHeightZ + PCBThicknessZ * 0.5f);
	const float SolidusC = GetSolderSolidusC();
	const float LiquidusC = GetSolderLiquidusC();
	const float LatentSpanC = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? 44.0f : 34.0f;
	const bool bPowered = IsBoardPowered();
	const float RadSq = NozzleRadiusCm * NozzleRadiusCm;
	const float Sigma = NozzleRadiusCm * 0.50f;
	const float TwoSigmaSq = 2.0f * Sigma * Sigma;

	TArray<int32, TInlineAllocator<16>> HeatedPads;
	float BestDistSq = FLT_MAX;

	for (int32 i = 0; i < AllPads.Num(); ++i)
	{
		const FNESPadRecord& Pad = AllPads[i];
		if ((bBottomSide && Pad.bTopSideOnly) || (!bBottomSide && Pad.bBottomSideOnly))
		{
			continue;
		}
		const float D2 = FVector::DistSquared2D(LocalHit, Pad.LocalPos);
		if (D2 > RadSq)
		{
			continue;
		}
		if (D2 <= BestDistSq)
		{
			BestDistSq = D2;
			OutPrimaryComp = Pad.CompRef;
		}
		const float Falloff = FMath::Exp(-D2 / TwoSigmaSq);

		FPadSolderState& P = PadSolderStates[i];
		const float ThermalMass = GetComponentThermalMass(Pad.CompRef);
		const float FluxBoost = 1.0f + 0.40f * P.FluxAmount;
		const float ConvH = (2.15f * Falloff * FluxBoost) / FMath::Max(0.45f, ThermalMass * 0.82f * FMath::Sqrt(P.ThermalSinkFactor));
		const float DeltaT = FMath::Max(0.0f, AirTempC - P.TemperatureC);
		ApplyPadThermalDelta(P, ConvH * DeltaT * DeltaTime, SolidusC, LiquidusC, LatentSpanC);

		if (P.TemperatureC >= 145.0f && P.FluxAmount > 0.0f)
		{
			P.Oxidation = FMath::Max(0.02f, P.Oxidation - 0.45f * DeltaTime);
			P.FluxAmount = FMath::Max(0.0f, P.FluxAmount - 0.11f * DeltaTime);
		}
		if (P.TemperatureC > LiquidusC + 140.0f)
		{
			const float StressMult = (P.FluxAmount > 0.1f ? 0.4f : 1.0f) * (bPowered ? 2.0f : 1.0f);
			P.ThermalStress = FMath::Clamp(P.ThermalStress + 0.11f * StressMult * DeltaTime, 0.0f, 1.0f);
			if (P.ThermalStress >= 0.99f)
			{
				P.bPadLifted = true;
			}
		}

		HeatedPads.Add(i);
	}

	// Only equalize leads hit by this nozzle pass, on this side of the board.
	float RefMax = 0.0f;
	for (int32 Idx : HeatedPads)
	{
		if (AllPads[Idx].CompRef == OutPrimaryComp)
		{
			RefMax = FMath::Max(RefMax, PadSolderStates[Idx].TemperatureC);
		}
	}
	for (int32 Idx : HeatedPads)
	{
		FPadSolderState& P = PadSolderStates[Idx];
		if (AllPads[Idx].CompRef == OutPrimaryComp && P.TemperatureC < RefMax)
		{
			const float EqDelta = (RefMax - P.TemperatureC) * FMath::Clamp(DeltaTime * 1.8f, 0.0f, 0.5f);
			ApplyPadThermalDelta(P, EqDelta, SolidusC, LiquidusC, LatentSpanC);
		}
	}

	if (HeatedPads.Num() > 0)
	{
		SyncAllThroughHolePadVisuals(false);
	}
	return HeatedPads.Num();
}

bool AMotherboardActor::TriggerDesolderPump(const FVector& WorldPos, FName& OutAffectedComp, FString& OutFeedback)
{
	OutAffectedComp = NAME_None;
	const int32 PadIdx = FindNearestPadIndexAtWorld(WorldPos, PumpRadiusCm);
	if (PadIdx == INDEX_NONE)
	{
		OutFeedback = TEXT("No pad under nozzle — aim over a solder joint.");
		return false;
	}

	OutAffectedComp = AllPads[PadIdx].CompRef;
	const FString Joint = PadIdx >= ComponentPadCount ? OutAffectedComp.ToString()
		: FString::Printf(TEXT("%s pin %s"), *OutAffectedComp.ToString(), *AllPads[PadIdx].PinName.ToString());
	FPadSolderState& P = PadSolderStates[PadIdx];
	const float SolidusC = GetSolderSolidusC();
	const float LiquidusC = GetSolderLiquidusC();
	const float LatentSpanC = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? 44.0f : 34.0f;

	if (P.bPadLifted)
	{
		OutFeedback = FString::Printf(TEXT("%s is lifted/damaged."), *Joint);
		return false;
	}
	if (P.IsCleared())
	{
		OutFeedback = FString::Printf(TEXT("%s is already cleared."), *Joint);
		return false;
	}
	if (P.MeltFraction < 0.35f && P.TemperatureC < LiquidusC)
	{
		OutFeedback = FString::Printf(TEXT("Solder is solid (%.0fC, %.0f%% melt) — heat pad with [3] Iron first"), P.TemperatureC, P.MeltFraction * 100.0f);
		return false;
	}

	// The nozzle seats on the targeted joint. Pasty solder only gives up its liquid portion.
	const float Removed = P.IsMolten(LiquidusC) ? P.SolderAmount : P.SolderAmount * P.MeltFraction;
	P.SolderAmount -= Removed;
	if (P.IsCleared()) P.MeltFraction = 0.0f;
	if (P.FluxAmount > 0.1f)
	{
		P.FluxAmount = FMath::Max(0.0f, P.FluxAmount - 0.35f);
	}
	// Adiabatic air-rush cooling from vacuum suction
	ApplyPadThermalDelta(P, -38.0f, SolidusC, LiquidusC, LatentSpanC);

	// Spawn 5 flying molten solder droplets visibly sucked up into the PTFE nozzle
	const FVector PadWorld = GetPadSurfacePoint(PadIdx);
	const FVector NormalWorld = GetActorUpVector() * (bIsFlipped ? -1.0f : 1.0f);
	SpawnVacuumDropletBurst(PadWorld, PadWorld + NormalWorld * 2.2f, 5);

	UpdateDesolderOverlays();
	OutFeedback = P.IsCleared()
		? FString::Printf(TEXT("Cleared %s."), *Joint)
		: FString::Printf(TEXT("%s has %.0f%% solder left. Reheat until molten."), *Joint, P.SolderAmount * 100.0f);
	return true;
}

bool AMotherboardActor::ApplyDesolderWick(const FVector& WorldPos, float IronAssistTempC, float DeltaTime, FName& OutAffectedComp, bool& bOutAbsorbingSolder)
{
	float DummyAbsorbed = 0.0f;
	return ApplyDesolderWickPhysics(WorldPos, IronAssistTempC, 0.0f, DeltaTime, OutAffectedComp, bOutAbsorbingSolder, DummyAbsorbed);
}

bool AMotherboardActor::ApplyDesolderWickPhysics(const FVector& WorldPos, float IronAssistTempC, float WickSaturation01, float DeltaTime, FName& OutAffectedComp, bool& bOutAbsorbingSolder, float& OutSolderAbsorbed)
{
	OutAffectedComp = NAME_None;
	bOutAbsorbingSolder = false;
	OutSolderAbsorbed = 0.0f;
	if (DeltaTime <= 0.0f || PadSolderStates.Num() != AllPads.Num())
	{
		return false;
	}

	const int32 PadIdx = FindNearestPadIndexAtWorld(WorldPos, WickRadiusCm);
	if (PadIdx == INDEX_NONE)
	{
		return false;
	}

	OutAffectedComp = AllPads[PadIdx].CompRef;
	const float SolidusC = GetSolderSolidusC();
	const float LiquidusC = GetSolderLiquidusC();
	const float LatentSpanC = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? 44.0f : 34.0f;
	const float ThermalMass = GetComponentThermalMass(OutAffectedComp);
	const FVector CenterLocal = AllPads[PadIdx].LocalPos;
	const float SatMult = FMath::Clamp(1.0f - 0.55f * WickSaturation01, 0.35f, 1.0f);

	auto HeatAndWickPad = [&](int32 Idx, float Mult)
	{
		FPadSolderState& P = PadSolderStates[Idx];
		if (P.bPadLifted) return;
		const float FluxBoost = 1.0f + 0.55f * P.FluxAmount;
		const float ConvH = (1.48f * FluxBoost * Mult) / FMath::Max(0.45f, ThermalMass * FMath::Sqrt(P.ThermalSinkFactor));
		const float DeltaT = FMath::Max(0.0f, IronAssistTempC - P.TemperatureC);
		ApplyPadThermalDelta(P, ConvH * DeltaT * DeltaTime, SolidusC, LiquidusC, LatentSpanC);

		if (P.TemperatureC >= 145.0f && P.FluxAmount > 0.0f)
		{
			P.Oxidation = FMath::Max(0.02f, P.Oxidation - 0.45f * DeltaTime);
		}
		if ((P.MeltFraction >= 0.35f || P.TemperatureC >= LiquidusC) && !P.IsCleared())
		{
			const float WickRate = 1.65f * FMath::Max(0.45f, P.MeltFraction) * (1.0f + 0.85f * P.FluxAmount) * SatMult * Mult;
			const float Prev = P.SolderAmount;
			P.SolderAmount = FMath::Max(0.0f, P.SolderAmount - WickRate * DeltaTime);
			if (P.IsCleared()) P.MeltFraction = 0.0f;
			OutSolderAbsorbed += (Prev - P.SolderAmount);
			if (P.FluxAmount > 0.0f)
			{
				P.FluxAmount = FMath::Max(0.0f, P.FluxAmount - 0.25f * DeltaTime);
			}
			bOutAbsorbingSolder = true;
		}
	};

	HeatAndWickPad(PadIdx, 1.0f);

	// 55% spillover to neighboring pins within 0.30cm for sweeping DIP/QFP pin rows
	if (const TArray<int32>* Siblings = PadsByComponent.Find(OutAffectedComp))
	{
		for (int32 SibIdx : *Siblings)
		{
			if (SibIdx == PadIdx || !PadSolderStates.IsValidIndex(SibIdx)) continue;
			if (!AllPads[SibIdx].IsAccessibleFrom(bIsFlipped)) continue;
			if (FVector::DistSquared2D(CenterLocal, AllPads[SibIdx].LocalPos) <= FMath::Square(0.30f))
			{
				HeatAndWickPad(SibIdx, 0.55f);
			}
		}
	}

	if (bOutAbsorbingSolder)
	{
		SyncAllThroughHolePadVisuals(false);
	}
	return true;
}

int32 AMotherboardActor::ApplyFluxAtWorld(const FVector& WorldPos, float RadiusCm, FName& OutAffectedComp)
{
	OutAffectedComp = NAME_None;
	// The radius is a needle targeting tolerance, not a spray footprint.
	const int32 PadIdx = FindNearestPadIndexAtWorld(WorldPos, FMath::Min(RadiusCm, FluxRadiusCm));
	if (PadIdx == INDEX_NONE) return 0;

	OutAffectedComp = AllPads[PadIdx].CompRef;
	PadSolderStates[PadIdx].FluxAmount = 1.0f;
	UpdateDesolderOverlays();
	return 1;
}

void AMotherboardActor::FinalizeComponentExtraction(FName Designator, bool bForcePull, const FString& MethodLabel, bool bDetachForCarry, FString& OutFeedback)
{
	const FComponentDesolderSummary Summary = GetComponentDesolderSummary(Designator);
	const float LiquidusC = GetSolderLiquidusC();
	int32 DamagedCount = 0;

	if (const TArray<int32>* Idxs = PadsByComponent.Find(Designator))
	{
		for (int32 PadIdx : *Idxs)
		{
			if (!PadSolderStates.IsValidIndex(PadIdx)) continue;
			FPadSolderState& P = PadSolderStates[PadIdx];
			if (P.bPadLifted)
			{
				++DamagedCount;
			}
			else if (P.IsCleared())
			{
				// already clear
			}
			else if (P.IsMolten(LiquidusC))
			{
				P.SolderAmount = FMath::Min(P.SolderAmount, 0.09f);
				P.MeltFraction = 0.0f;
			}
			else if (bForcePull)
			{
				P.bPadLifted = true;
				P.ThermalStress = 1.0f;
				P.SolderAmount = 0.0f;
				P.MeltFraction = 0.0f;
				++DamagedCount;
			}
		}
	}

	PendingSolderComponents.Remove(Designator);
	RemovedComponents.RemoveAll([Designator](const FRemovedComponentRecord& R) { return R.Designator == Designator; });

	FRemovedComponentRecord Rec;
	Rec.Designator = Designator;
	Rec.ValueString = Summary.ValueString;
	if (CircuitGraph)
	{
		FBoardComponentSpec Spec;
		if (CircuitGraph->FindComponentSpec(Designator, Spec))
		{
			Rec.ComponentType = Spec.ComponentType;
			Rec.FaultAtRemoval = Spec.ActiveFault;
			Rec.bWasFaulted = (Spec.ActiveFault != EFaultMode::None);
		}
		CircuitGraph->SetComponentInstalled(Designator, false);
	}
	Rec.DamagedPadsCount = DamagedCount;
	Rec.RemovalMethodLabel = MethodLabel;
	RemovedComponents.Add(Rec);

	if (TObjectPtr<UStaticMeshComponent>* CompPtr = NamedComponentMeshes.Find(Designator))
	{
		if (*CompPtr)
		{
			(*CompPtr)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if (bDetachForCarry)
			{
				(*CompPtr)->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
				(*CompPtr)->SetVisibility(true, true);
			}
			else
			{
				const FVector BaseLoc = OriginalComponentRelLocations.Contains(Designator)
					? OriginalComponentRelLocations[Designator] : (*CompPtr)->GetRelativeLocation();
				const FRotator BaseRot = OriginalComponentRelRotations.Contains(Designator)
					? OriginalComponentRelRotations[Designator] : (*CompPtr)->GetRelativeRotation();
				ActiveComponentAnims.RemoveAll([Designator](const FComponentMotionAnim& A) { return A.Designator == Designator; });
				if (GetWorld())
				{
					ActiveComponentAnims.Add({ Designator, true, 0.0f, 0.38f, BaseLoc, BaseRot });
				}
				else
				{
					(*CompPtr)->SetVisibility(false, true);
				}
			}
		}
	}

	if (CurrentlyCharredDesignator == Designator)
	{
		RestoreCharredComponent();
	}
	UpdateBoardVisualState();
	UpdateDesolderOverlays();

	OutFeedback = DamagedCount > 0
		? FString::Printf(TEXT("Removed %s (%s) — %d pad(s) lifted!"), *Designator.ToString(), *Rec.RemovalMethodLabel, DamagedCount)
		: FString::Printf(TEXT("Removed %s (%s)%s"), *Designator.ToString(), *Rec.RemovalMethodLabel, Rec.bWasFaulted ? TEXT(" [FAULTED PART!]") : TEXT(""));
}

FName AMotherboardActor::FindBenchDroppedComponentAtWorld(const FVector& WorldPos, float MaxRadiusCm) const
{
	FName Best = NAME_None;
	float BestD2 = MaxRadiusCm * MaxRadiusCm;
	for (const FBenchDroppedComponent& D : BenchDroppedComponents)
	{
		const float D2 = FVector::DistSquared2D(WorldPos, D.WorldPos);
		if (D2 <= BestD2)
		{
			BestD2 = D2;
			Best = D.Designator;
		}
	}
	return Best;
}

bool AMotherboardActor::BeginTweezerGrab(const FVector& WorldPos, bool bForcePull, FString& OutFeedback, FName HitComponent)
{
	if (TweezerGrabState.Phase != ETweezerGrabPhase::Idle)
	{
		OutFeedback = TEXT("Finish lifting or release the current part first.");
		return false;
	}
	ClearCapillaryBridges();

	// 1. Check bench-dropped components first so user can re-grab parts off the ESD mat
	const FName DroppedRef = FindBenchDroppedComponentAtWorld(WorldPos, 1.8f);
	if (!DroppedRef.IsNone())
	{
		const int32 DropIdx = BenchDroppedComponents.IndexOfByPredicate([DroppedRef](const FBenchDroppedComponent& D) { return D.Designator == DroppedRef; });
		if (DropIdx != INDEX_NONE)
		{
			UStaticMeshComponent* Comp = NamedComponentMeshes.FindRef(DroppedRef);
			FVector HalfExt(0.35f, 0.35f, 0.35f);
			if (Comp && Comp->GetStaticMesh())
			{
				HalfExt = Comp->GetStaticMesh()->GetBounds().BoxExtent;
			}
			TweezerGrabState = FTweezerGrabState();
			TweezerGrabState.Phase = ETweezerGrabPhase::Carrying;
			TweezerGrabState.Designator = DroppedRef;
			TweezerGrabState.GrabHalfExtent = HalfExt;
			TweezerGrabState.CarryWorldPos = BenchDroppedComponents[DropIdx].WorldPos;
			TweezerGrabState.CarryWorldRot = BenchDroppedComponents[DropIdx].WorldRot;
			TweezerGrabState.bFromBenchDrop = true;
			BenchDroppedComponents.RemoveAt(DropIdx);
			if (Comp)
			{
				Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Comp->SetVisibility(true, true);
			}
			OutFeedback = FString::Printf(TEXT("Picked up %s from ESD mat — LMB on pads to place or mat to drop."), *DroppedRef.ToString());
			return true;
		}
	}

	// 2. Otherwise grab installed component on PCB
	const FName TargetRef = NamedComponentMeshes.Contains(HitComponent) ? HitComponent : FindComponentAtWorld(WorldPos, 1.25f);
	if (TargetRef.IsNone())
	{
		OutFeedback = TEXT("Aim tweezers over a component or dropped part.");
		return false;
	}

	FString Reason;
	if (!CanRemoveComponent(TargetRef, Reason))
	{
		OutFeedback = Reason;
		return false;
	}

	const FComponentDesolderSummary Summary = GetComponentDesolderSummary(TargetRef);
	if (!Summary.bValid || Summary.TotalPins == 0)
	{
		OutFeedback = TEXT("No soldered component here.");
		return false;
	}

	UStaticMeshComponent* Comp = NamedComponentMeshes.FindRef(TargetRef);
	FVector HalfExt(0.35f, 0.35f, 0.35f);
	if (Comp && Comp->GetStaticMesh())
	{
		HalfExt = Comp->GetStaticMesh()->GetBounds().BoxExtent;
	}

	// Compute centroid of still-solid pins for realistic asymmetric pivot tilt
	FVector SolidPivotSum = FVector::ZeroVector;
	int32 SolidCount = 0;
	const float LiquidusC = GetSolderLiquidusC();
	if (const TArray<int32>* Idxs = PadsByComponent.Find(TargetRef))
	{
		for (int32 PadIdx : *Idxs)
		{
			if (!PadSolderStates.IsValidIndex(PadIdx)) continue;
			if (!PadSolderStates[PadIdx].IsPinFree(LiquidusC))
			{
				SolidPivotSum += AllPads[PadIdx].LocalPos;
				++SolidCount;
			}
		}
	}

	TweezerGrabState = FTweezerGrabState();
	TweezerGrabState.Designator = TargetRef;
	TweezerGrabState.GrabHalfExtent = HalfExt;
	TweezerGrabState.RequiredLiftCm = IsThroughHoleComponent(TargetRef) ? 0.55f : 0.12f;
	TweezerGrabState.StuckPivotLocal = (SolidCount > 0)
		? (SolidPivotSum / static_cast<float>(SolidCount))
		: OriginalComponentRelLocations.FindRef(TargetRef);

	if (Summary.SolidPins == 0)
	{
		TweezerGrabState.Phase = ETweezerGrabPhase::Extracting;
		OutFeedback = FString::Printf(TEXT("Lifting free component %s..."), *TargetRef.ToString());
	}
	else
	{
		TweezerGrabState.Phase = ETweezerGrabPhase::TuggingStuck;
		OutFeedback = bForcePull
			? FString::Printf(TEXT("Force-pulling %s (%d solid pins)..."), *TargetRef.ToString(), Summary.SolidPins)
			: FString::Printf(TEXT("%s stuck on %d solid pin(s) — heat/clear or Shift+LMB to rip pads"), *TargetRef.ToString(), Summary.SolidPins);
	}
	return true;
}

bool AMotherboardActor::UpdateTweezerGrab(const FVector& TweezerTipWorldPos, bool bHoldingTrigger, bool bForcePull, float DeltaTime, FString& OutFeedback)
{
	if (TweezerGrabState.Phase == ETweezerGrabPhase::Idle || TweezerGrabState.Designator.IsNone())
	{
		return false;
	}

	const FName Ref = TweezerGrabState.Designator;
	UStaticMeshComponent* Comp = NamedComponentMeshes.FindRef(Ref);
	if (!Comp)
	{
		ClearCapillaryBridges();
		TweezerGrabState = FTweezerGrabState();
		return false;
	}

	const FVector BaseLoc = OriginalComponentRelLocations.FindRef(Ref);
	const FRotator BaseRot = OriginalComponentRelRotations.FindRef(Ref);
	const float LiquidusC = GetSolderLiquidusC();

	if (TweezerGrabState.Phase == ETweezerGrabPhase::TuggingStuck)
	{
		if (!bHoldingTrigger)
		{
			Comp->SetRelativeLocationAndRotation(BaseLoc, BaseRot);
			TweezerGrabState = FTweezerGrabState();
			return false;
		}

		// Re-check live solder states in case pins melted or cooled
		int32 SolidPins = 0;
		bool bAnyPasty = false;
		if (const TArray<int32>* Idxs = PadsByComponent.Find(Ref))
		{
			for (int32 PadIdx : *Idxs)
			{
				if (!PadSolderStates.IsValidIndex(PadIdx)) continue;
				FPadSolderState& P = PadSolderStates[PadIdx];
				if (!P.IsPinFree(LiquidusC))
				{
					++SolidPins;
					if (P.IsPasty(LiquidusC))
					{
						bAnyPasty = true;
						P.bColdJoint = true;
						P.Oxidation = FMath::Min(0.95f, P.Oxidation + 0.25f * DeltaTime);
					}
				}
			}
		}

		if (SolidPins == 0)
		{
			TweezerGrabState.Phase = ETweezerGrabPhase::Extracting;
			TweezerGrabState.PullTension01 = 0.0f;
			OutFeedback = FString::Printf(TEXT("%s broke free — lifting..."), *Ref.ToString());
			return true;
		}

		const float TargetTension = bForcePull ? 1.0f : 0.62f;
		const float RampRate = bForcePull ? 2.25f : 2.8f;
		TweezerGrabState.PullTension01 = FMath::FInterpConstantTo(TweezerGrabState.PullTension01, TargetTension, DeltaTime, RampRate);

		// Asymmetric pivot tilt away from solid pin(s) + high-frequency strain jitter
		const FVector Lever = (BaseLoc - TweezerGrabState.StuckPivotLocal).GetSafeNormal2D();
		const float T = TweezerGrabState.PullTension01;
		const float Jitter = FMath::Sin(DesolderElapsedTime * 72.0f) * 0.025f * T;
		const float PitchDeg = Lever.X * 11.0f * T;
		const float RollDeg = -Lever.Y * 11.0f * T;
		Comp->SetRelativeLocation(BaseLoc + FVector(Jitter, -Jitter * 0.6f, 0.14f * T));
		Comp->SetRelativeRotation(BaseRot + FRotator(PitchDeg, 0.0f, RollDeg));

		if (bAnyPasty)
		{
			OutFeedback = FString::Printf(TEXT("Disturbing pasty solder on %s! (Cold joint risk)"), *Ref.ToString());
		}

		if (bForcePull && TweezerGrabState.PullTension01 >= 0.99f)
		{
			FinalizeComponentExtraction(Ref, true, TEXT("Force Pull (Pads Lifted)"), true, OutFeedback);
			TweezerGrabState.CarryWorldPos = Comp->GetComponentLocation();
			TweezerGrabState.CarryWorldRot = Comp->GetComponentRotation();
			TweezerGrabState.CarryVelWorld = FVector(0.0f, 0.0f, 6.0f);
			TweezerGrabState.Phase = ETweezerGrabPhase::Carrying;
			TweezerGrabState.PullTension01 = 0.0f;
			return true;
		}
		return true;
	}

	if (TweezerGrabState.Phase == ETweezerGrabPhase::Extracting)
	{
		TweezerGrabState.CurrentLiftCm = FMath::Min(TweezerGrabState.RequiredLiftCm, TweezerGrabState.CurrentLiftCm + 3.2f * DeltaTime);
		Comp->SetRelativeLocation(BaseLoc + FVector(0.0f, 0.0f, TweezerGrabState.CurrentLiftCm));
		Comp->SetRelativeRotation(BaseRot);

		UpdateCapillaryBridges(Ref, TweezerGrabState.CurrentLiftCm);
		SyncAllThroughHolePadVisuals(false);

		if (TweezerGrabState.CurrentLiftCm >= TweezerGrabState.RequiredLiftCm)
		{
			ClearCapillaryBridges();
			const FComponentDesolderSummary PreSum = GetComponentDesolderSummary(Ref);
			const FString Method = (PreSum.MoltenPins > 0) ? TEXT("Hot Reflow Lift") : TEXT("Clean Desolder");
			FinalizeComponentExtraction(Ref, false, Method, true, OutFeedback);
			TweezerGrabState.CarryWorldPos = Comp->GetComponentLocation();
			TweezerGrabState.CarryWorldRot = Comp->GetComponentRotation();
			TweezerGrabState.CarryVelWorld = FVector::ZeroVector;
			TweezerGrabState.Phase = ETweezerGrabPhase::Carrying;
			SyncAllThroughHolePadVisuals(false);
		}
		return true;
	}

	if (TweezerGrabState.Phase == ETweezerGrabPhase::Carrying)
	{
		const FVector TargetPos = TweezerTipWorldPos - FVector(0.0f, 0.0f, FMath::Max(0.15f, TweezerGrabState.GrabHalfExtent.Z * 0.45f));
		constexpr float Omega = 22.0f;
		constexpr float Zeta = 0.78f;
		constexpr float MaxSubStep = 0.012f;
		float Remaining = FMath::Clamp(DeltaTime, 0.0f, 0.25f);
		while (Remaining > 0.0f)
		{
			const float SubDt = FMath::Min(Remaining, MaxSubStep);
			const FVector Acc = (TargetPos - TweezerGrabState.CarryWorldPos) * (Omega * Omega) - TweezerGrabState.CarryVelWorld * (2.0f * Zeta * Omega);
			TweezerGrabState.CarryVelWorld += Acc * SubDt;
			TweezerGrabState.CarryWorldPos += TweezerGrabState.CarryVelWorld * SubDt;
			Remaining -= SubDt;
		}

		// Subtle inertial sway tilt proportional to horizontal velocity
		const float SwayPitch = FMath::Clamp(-TweezerGrabState.CarryVelWorld.X * 0.35f, -14.0f, 14.0f);
		const float SwayRoll = FMath::Clamp(TweezerGrabState.CarryVelWorld.Y * 0.35f, -14.0f, 14.0f);
		const FRotator DesiredRot(SwayPitch, BaseRot.Yaw + TweezerGrabState.CarryYawOffsetDeg, SwayRoll);
		TweezerGrabState.CarryWorldRot = FMath::RInterpTo(TweezerGrabState.CarryWorldRot, DesiredRot, DeltaTime, 16.0f);

		Comp->SetWorldLocationAndRotation(TweezerGrabState.CarryWorldPos, TweezerGrabState.CarryWorldRot);
		return true;
	}

	return false;
}

bool AMotherboardActor::ReleaseTweezerGrab(const FVector& TweezerTipWorldPos, FString& OutFeedback)
{
	ClearCapillaryBridges();
	if (TweezerGrabState.Phase == ETweezerGrabPhase::Idle || TweezerGrabState.Designator.IsNone())
	{
		return false;
	}

	const FName Ref = TweezerGrabState.Designator;
	UStaticMeshComponent* Comp = NamedComponentMeshes.FindRef(Ref);
	const FVector BaseLoc = OriginalComponentRelLocations.FindRef(Ref);
	const FRotator BaseRot = OriginalComponentRelRotations.FindRef(Ref);

	if (TweezerGrabState.Phase == ETweezerGrabPhase::TuggingStuck)
	{
		if (Comp)
		{
			Comp->SetRelativeLocationAndRotation(BaseLoc, BaseRot);
		}
		TweezerGrabState = FTweezerGrabState();
		OutFeedback = FString::Printf(TEXT("Released %s — still anchored by solid solder."), *Ref.ToString());
		return false;
	}

	if (TweezerGrabState.Phase == ETweezerGrabPhase::Extracting)
	{
		if (TweezerGrabState.CurrentLiftCm >= TweezerGrabState.RequiredLiftCm * 0.6f)
		{
			const FComponentDesolderSummary PreSum = GetComponentDesolderSummary(Ref);
			const FString Method = (PreSum.MoltenPins > 0) ? TEXT("Hot Reflow Lift") : TEXT("Clean Desolder");
			FinalizeComponentExtraction(Ref, false, Method, true, OutFeedback);
			TweezerGrabState.CarryWorldPos = Comp ? Comp->GetComponentLocation() : TweezerTipWorldPos;
			TweezerGrabState.CarryWorldRot = Comp ? Comp->GetComponentRotation() : FRotator::ZeroRotator;
			TweezerGrabState.Phase = ETweezerGrabPhase::Carrying;
			// fall through to Carrying placement/drop below
		}
		else
		{
			if (Comp)
			{
				Comp->SetRelativeLocationAndRotation(BaseLoc, BaseRot);
			}
			TweezerGrabState = FTweezerGrabState();
			SyncAllThroughHolePadVisuals(false);
			OutFeedback = FString::Printf(TEXT("Lowered %s back onto pads."), *Ref.ToString());
			return false;
		}
	}

	if (TweezerGrabState.Phase == ETweezerGrabPhase::Carrying && Comp)
	{
		const FVector OrigWorld = GetActorTransform().TransformPosition(BaseLoc);
		const float DistToPads = FVector::Dist2D(TweezerGrabState.CarryWorldPos, OrigWorld);

		if (!bIsFlipped && DistToPads <= 1.6f)
		{
			// Snap & place back onto original PCB footprint (reflow self-alignment!)
			Comp->AttachToComponent(BoardRoot, FAttachmentTransformRules::KeepWorldTransform);
			Comp->SetRelativeLocationAndRotation(BaseLoc, BaseRot + FRotator(0.0f, TweezerGrabState.CarryYawOffsetDeg, 0.0f));
			Comp->SetVisibility(true, true);
			Comp->SetCollisionProfileName(TEXT("BlockAll"));
			BenchDroppedComponents.RemoveAll([Ref](const FBenchDroppedComponent& D) { return D.Designator == Ref; });

			if (HasSolderOnAllPins(Ref))
			{
				PendingSolderComponents.Remove(Ref);
				RemovedComponents.RemoveAll([Ref](const FRemovedComponentRecord& R) { return R.Designator == Ref; });
				if (CircuitGraph)
				{
					CircuitGraph->SetComponentInstalled(Ref, true);
				}
				TweezerGrabState = FTweezerGrabState();
				UpdateBoardVisualState();
				OutFeedback = FString::Printf(TEXT("Reflow-placed %s back onto pads!"), *Ref.ToString());
			}
			else
			{
				PendingSolderComponents.Add(Ref);
				TweezerGrabState = FTweezerGrabState();
				OutFeedback = FString::Printf(TEXT("Seated %s on dry pads — feed solder with [3] Iron + Shift+LMB!"), *Ref.ToString());
			}
			UpdateDesolderOverlays();
			SyncAllThroughHolePadVisuals(false);
			return true;
		}

		// Drop onto the ESD mat / bench with real rigid-body gravity & bounce
		FBenchDroppedComponent Drop;
		Drop.Designator = Ref;
		Drop.WorldPos = TweezerGrabState.CarryWorldPos;
		Drop.VelWorld = TweezerGrabState.CarryVelWorld * 0.45f;
		Drop.WorldRot = TweezerGrabState.CarryWorldRot;
		Drop.AngVelDeg = FVector(FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(-65.0f, 65.0f));
		Drop.HalfHeightCm = FMath::Max(0.18f, TweezerGrabState.GrabHalfExtent.Z);
		Drop.bSettled = false;
		BenchDroppedComponents.RemoveAll([Ref](const FBenchDroppedComponent& D) { return D.Designator == Ref; });
		BenchDroppedComponents.Add(Drop);
		OutFeedback = FString::Printf(TEXT("Dropped %s onto ESD mat — click with [8] Tweezers to pick back up."), *Ref.ToString());
		TweezerGrabState = FTweezerGrabState();
		return true;
	}

	TweezerGrabState = FTweezerGrabState();
	return false;
}

void AMotherboardActor::RotateHeldComponent90()
{
	if (TweezerGrabState.Phase == ETweezerGrabPhase::Carrying)
	{
		TweezerGrabState.CarryYawOffsetDeg = FMath::Fmod(TweezerGrabState.CarryYawOffsetDeg + 90.0f, 360.0f);
	}
}

bool AMotherboardActor::IsHoldingComponentWithTweezers() const
{
	return TweezerGrabState.Phase == ETweezerGrabPhase::Carrying && !TweezerGrabState.Designator.IsNone();
}

FName AMotherboardActor::GetHeldComponentDesignator() const
{
	return TweezerGrabState.Designator;
}

ETweezerGrabPhase AMotherboardActor::GetTweezerGrabPhase() const
{
	return TweezerGrabState.Phase;
}

float AMotherboardActor::GetTweezerPullTension() const
{
	return TweezerGrabState.PullTension01;
}

float AMotherboardActor::GetHeldComponentGrabWidthCm() const
{
	return FMath::Clamp(FMath::Min(TweezerGrabState.GrabHalfExtent.X, TweezerGrabState.GrabHalfExtent.Y) * 2.0f, 0.14f, 1.4f);
}

FVector AMotherboardActor::GetHeldComponentClampWorldPos() const
{
	if (TweezerGrabState.Phase == ETweezerGrabPhase::Carrying)
	{
		return TweezerGrabState.CarryWorldPos + FVector(0.0f, 0.0f, FMath::Max(0.15f, TweezerGrabState.GrabHalfExtent.Z * 0.45f));
	}
	if (UStaticMeshComponent* Comp = NamedComponentMeshes.FindRef(TweezerGrabState.Designator))
	{
		return Comp->GetComponentLocation() + FVector(0.0f, 0.0f, FMath::Max(0.15f, TweezerGrabState.GrabHalfExtent.Z * 0.5f));
	}
	return FVector::ZeroVector;
}

bool AMotherboardActor::TryExtractComponent(FName Designator, bool bForcePull, FString& OutFeedback)
{
	FString Reason;
	if (!CanRemoveComponent(Designator, Reason))
	{
		OutFeedback = Reason;
		return false;
	}

	const FComponentDesolderSummary Summary = GetComponentDesolderSummary(Designator);
	if (!Summary.bValid)
	{
		OutFeedback = TEXT("Component not found");
		return false;
	}

	if (Summary.SolidPins > 0 && !bForcePull)
	{
		// Start micro-tug rattle animation
		if (TObjectPtr<UStaticMeshComponent>* CompPtr = NamedComponentMeshes.Find(Designator))
		{
			if (*CompPtr)
			{
				const FVector BaseLoc = OriginalComponentRelLocations.Contains(Designator)
					? OriginalComponentRelLocations[Designator] : (*CompPtr)->GetRelativeLocation();
				const FRotator BaseRot = OriginalComponentRelRotations.Contains(Designator)
					? OriginalComponentRelRotations[Designator] : (*CompPtr)->GetRelativeRotation();
				ActiveComponentAnims.RemoveAll([Designator](const FComponentMotionAnim& A) { return A.Designator == Designator; });
				ActiveComponentAnims.Add({ Designator, false, 0.0f, 0.16f, BaseLoc, BaseRot });
			}
		}
		OutFeedback = FString::Printf(
			TEXT("%s stuck! %d/%d pins solid (%d molten, %d cleared) — Shift+LMB to force pull"),
			*Designator.ToString(), Summary.SolidPins, Summary.TotalPins, Summary.MoltenPins, Summary.ClearedPins);
		return false;
	}

	const FString MethodLabel = (bForcePull && Summary.SolidPins > 0)
		? TEXT("Force Pull (Pads Lifted)")
		: ((Summary.MoltenPins > 0) ? TEXT("Hot Reflow Lift") : TEXT("Clean Desolder"));
	FinalizeComponentExtraction(Designator, bForcePull, MethodLabel, false, OutFeedback);
	return true;
}

bool AMotherboardActor::ReinstallRemovedComponent(FName Designator)
{
	const int32 RecIdx = RemovedComponents.IndexOfByPredicate([Designator](const FRemovedComponentRecord& R) { return R.Designator == Designator; });
	const bool bPending = PendingSolderComponents.Contains(Designator);
	if (RecIdx == INDEX_NONE && !bPending)
	{
		return false;
	}
	if (RecIdx != INDEX_NONE)
	{
		RemovedComponents.RemoveAt(RecIdx);
	}
	PendingSolderComponents.Remove(Designator);
	BenchDroppedComponents.RemoveAll([Designator](const FBenchDroppedComponent& D) { return D.Designator == Designator; });
	if (TweezerGrabState.Designator == Designator)
	{
		ClearCapillaryBridges();
		TweezerGrabState = FTweezerGrabState();
	}
	ActiveComponentAnims.RemoveAll([Designator](const FComponentMotionAnim& A) { return A.Designator == Designator; });

	if (TObjectPtr<UStaticMeshComponent>* CompPtr = NamedComponentMeshes.Find(Designator))
	{
		if (*CompPtr)
		{
			(*CompPtr)->AttachToComponent(BoardRoot, FAttachmentTransformRules::KeepWorldTransform);
			if (const FVector* OrigLoc = OriginalComponentRelLocations.Find(Designator))
			{
				(*CompPtr)->SetRelativeLocation(*OrigLoc);
			}
			if (const FRotator* OrigRot = OriginalComponentRelRotations.Find(Designator))
			{
				(*CompPtr)->SetRelativeRotation(*OrigRot);
			}
			(*CompPtr)->SetVisibility(true, true);
			(*CompPtr)->SetCollisionProfileName(TEXT("BlockAll"));
		}
	}

	const bool bIsASUS = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790);
	const bool bTHT = IsThroughHoleComponent(Designator);
	if (const TArray<int32>* Idxs = PadsByComponent.Find(Designator))
	{
		for (int32 PadIdx : *Idxs)
		{
			if (PadSolderStates.IsValidIndex(PadIdx))
			{
				const float KeepSink = PadSolderStates[PadIdx].ThermalSinkFactor;
				FPadSolderState Fresh;
				Fresh.ThermalSinkFactor = KeepSink;
				Fresh.bIsThroughHole = bTHT;
				Fresh.Oxidation = bIsASUS ? 0.10f : 0.14f;
				PadSolderStates[PadIdx] = Fresh;
			}
		}
	}

	if (CircuitGraph)
	{
		CircuitGraph->SetComponentInstalled(Designator, true);
	}
	UpdateBoardVisualState();
	if (bDesolderPoolsInitialized)
	{
		UpdateDesolderOverlays();
	}
	SyncAllThroughHolePadVisuals(false);
	return true;
}

void AMotherboardActor::RestoreAllRemovedComponentsSilent()
{
	TSet<FName> ToRestore;
	for (const FRemovedComponentRecord& R : RemovedComponents)
	{
		ToRestore.Add(R.Designator);
	}
	for (FName P : PendingSolderComponents)
	{
		ToRestore.Add(P);
	}
	for (const FBenchDroppedComponent& D : BenchDroppedComponents)
	{
		ToRestore.Add(D.Designator);
	}
	if (!TweezerGrabState.Designator.IsNone())
	{
		ToRestore.Add(TweezerGrabState.Designator);
	}
	for (const FComponentMotionAnim& A : ActiveComponentAnims)
	{
		if (!A.Designator.IsNone())
		{
			ToRestore.Add(A.Designator);
		}
	}
	RemovedComponents.Empty();
	PendingSolderComponents.Empty();
	BenchDroppedComponents.Empty();
	ActiveComponentAnims.Empty();
	TweezerGrabState = FTweezerGrabState();
	ClearCapillaryBridges();

	for (FName Designator : ToRestore)
	{
		if (TObjectPtr<UStaticMeshComponent>* CompPtr = NamedComponentMeshes.Find(Designator))
		{
			if (*CompPtr)
			{
				(*CompPtr)->AttachToComponent(BoardRoot, FAttachmentTransformRules::KeepWorldTransform);
				if (const FVector* OrigLoc = OriginalComponentRelLocations.Find(Designator))
				{
					(*CompPtr)->SetRelativeLocation(*OrigLoc);
				}
				if (const FRotator* OrigRot = OriginalComponentRelRotations.Find(Designator))
				{
					(*CompPtr)->SetRelativeRotation(*OrigRot);
				}
				(*CompPtr)->SetVisibility(true, true);
				(*CompPtr)->SetCollisionProfileName(TEXT("BlockAll"));
			}
		}
		if (CircuitGraph)
		{
			CircuitGraph->SetComponentInstalled(Designator, true);
		}
	}
	SyncAllThroughHolePadVisuals(false);
}

void AMotherboardActor::SetReworkOverlayTarget(FName CompRef, bool bShowOverlays, int32 FocusPadIndex)
{
	ActiveReworkHighlightComp = CompRef;
	FocusedReworkPad = bShowOverlays && AllPads.IsValidIndex(FocusPadIndex) ? FocusPadIndex : INDEX_NONE;
	bShowReworkPadOverlays = bShowOverlays;
	if (!bDesolderPoolsInitialized && GetWorld())
	{
		InitializeDesolderVisualPools();
	}
	if (bDesolderPoolsInitialized)
	{
		UpdateDesolderOverlays();
	}
}

void AMotherboardActor::ResetAllDesolderStates()
{
	InitializePadPhysicalProperties();
	SyncAllThroughHolePadVisuals(true);
	if (bDesolderPoolsInitialized)
	{
		UpdateDesolderOverlays();
	}
}

void AMotherboardActor::InitializeDesolderVisualPools()
{
	if (bDesolderPoolsInitialized || !GetWorld() || !FallbackCylinder)
	{
		return;
	}
	bDesolderPoolsInitialized = true;
	EnsureDesolderAssetsLoaded();

	UMaterialInterface* SolderBase = SolderJointMaterial ? SolderJointMaterial.Get() : FallbackBaseMaterial.Get();
	UMaterialInterface* FluxBase = FluxPuddleMaterial ? FluxPuddleMaterial.Get() : FallbackBaseMaterial.Get();
	UMaterialInterface* DropBase = SolderDropletMaterial ? SolderDropletMaterial.Get() : FallbackBaseMaterial.Get();

	// 128 3D flattened solder meniscus domes
	PadOverlayMeshes.Reset();
	PadOverlayMIDs.Reset();
	UStaticMesh* MeniscusMesh = FallbackSphere ? FallbackSphere.Get() : FallbackCylinder.Get();
	for (int32 i = 0; i < 128; ++i)
	{
		UStaticMeshComponent* Dome = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("PadOverlay_%d"), i));
		if (!Dome) continue;
		Dome->SetupAttachment(BoardRoot);
		Dome->SetMobility(EComponentMobility::Movable);
		Dome->SetStaticMesh(MeniscusMesh);
		Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Dome->SetCastShadow(false);
		Dome->SetVisibility(false);
		Dome->RegisterComponent();
		UMaterialInstanceDynamic* MID = SolderBase
			? Dome->CreateAndSetMaterialInstanceDynamicFromMaterial(0, SolderBase)
			: nullptr;
		PadOverlayMeshes.Add(Dome);
		PadOverlayMIDs.Add(MID);
	}

	// 48 translucent boiling amber rosin flux puddles
	FluxOverlayMeshes.Reset();
	FluxOverlayMIDs.Reset();
	UStaticMesh* FluxMesh = FallbackPlane ? FallbackPlane.Get() : FallbackCylinder.Get();
	for (int32 i = 0; i < 48; ++i)
	{
		UStaticMeshComponent* FluxPuddle = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("FluxOverlay_%d"), i));
		if (!FluxPuddle) continue;
		FluxPuddle->SetupAttachment(BoardRoot);
		FluxPuddle->SetMobility(EComponentMobility::Movable);
		FluxPuddle->SetStaticMesh(FluxMesh);
		FluxPuddle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FluxPuddle->SetCastShadow(false);
		FluxPuddle->SetVisibility(false);
		FluxPuddle->RegisterComponent();
		UMaterialInstanceDynamic* MID = FluxBase
			? FluxPuddle->CreateAndSetMaterialInstanceDynamicFromMaterial(0, FluxBase)
			: nullptr;
		FluxOverlayMeshes.Add(FluxPuddle);
		FluxOverlayMIDs.Add(MID);
	}

	// 24 flying solder droplets / stretched molten capillary bridges
	DropletMeshes.Reset();
	ActiveDroplets.Reset();
	for (int32 i = 0; i < 24; ++i)
	{
		UStaticMeshComponent* Drop = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("SolderDroplet_%d"), i));
		if (!Drop) continue;
		Drop->SetupAttachment(BoardRoot);
		Drop->SetMobility(EComponentMobility::Movable);
		Drop->SetStaticMesh(FallbackSphere ? FallbackSphere.Get() : FallbackCylinder.Get());
		Drop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Drop->SetCastShadow(false);
		Drop->SetVisibility(false);
		Drop->RegisterComponent();
		if (DropBase)
		{
			Drop->SetMaterial(0, DropBase);
		}
		DropletMeshes.Add(Drop);
		FSolderDropletAnim St;
		St.Mesh = Drop;
		ActiveDroplets.Add(St);
	}
}

void AMotherboardActor::SpawnVacuumDropletBurst(const FVector& PadWorldPos, const FVector& NozzleWorldPos, int32 Count)
{
	if (!bDesolderPoolsInitialized && GetWorld())
	{
		InitializeDesolderVisualPools();
	}
	int32 Spawned = 0;
	for (FSolderDropletAnim& D : ActiveDroplets)
	{
		if (D.bActive || !D.Mesh) continue;
		D.bActive = true;
		D.bIsBridge = false;
		D.Age = 0.0f;
		D.Duration = FMath::FRandRange(0.11f, 0.19f);
		D.RadiusCm = FMath::FRandRange(0.045f, 0.075f);
		D.StartWorld = PadWorldPos + FVector(FMath::FRandRange(-0.10f, 0.10f), FMath::FRandRange(-0.10f, 0.10f), 0.02f);
		D.EndWorld = NozzleWorldPos + FVector(FMath::FRandRange(-0.06f, 0.06f), FMath::FRandRange(-0.06f, 0.06f), 0.0f);
		D.Mesh->SetStaticMesh(FallbackSphere ? FallbackSphere.Get() : FallbackCylinder.Get());
		D.Mesh->SetWorldLocation(D.StartWorld);
		D.Mesh->SetWorldScale3D(FVector(D.RadiusCm * 2.0f / 100.0f));
		D.Mesh->SetVisibility(true);
		++Spawned;
		if (Spawned >= Count) break;
	}
}

void AMotherboardActor::ClearCapillaryBridges()
{
	for (FSolderDropletAnim& D : ActiveDroplets)
	{
		if (D.bActive && D.bIsBridge)
		{
			D.bActive = false;
			D.bIsBridge = false;
			if (D.Mesh) D.Mesh->SetVisibility(false);
		}
	}
}

void AMotherboardActor::UpdateCapillaryBridges(FName Designator, float CurrentLiftCm)
{
	ClearCapillaryBridges();
	if (CurrentLiftCm >= 0.30f || CurrentLiftCm <= 0.01f)
	{
		return;
	}
	if (!bDesolderPoolsInitialized && GetWorld())
	{
		InitializeDesolderVisualPools();
	}
	const TArray<int32>* Idxs = PadsByComponent.Find(Designator);
	if (!Idxs) return;

	const float SideZ = bIsFlipped ? StandoffHeightZ : PCBTopZ;
	const float Thin = FMath::Lerp(1.0f, 0.25f, CurrentLiftCm / 0.30f);

	for (int32 PadIdx : *Idxs)
	{
		if (!PadSolderStates.IsValidIndex(PadIdx)) continue;
		const FPadSolderState& P = PadSolderStates[PadIdx];
		if (P.MeltFraction < 0.65f || P.IsCleared()) continue;

		FSolderDropletAnim* Slot = nullptr;
		for (FSolderDropletAnim& D : ActiveDroplets)
		{
			if (!D.bActive && D.Mesh) { Slot = &D; break; }
		}
		if (!Slot) break;

		const FVector PadLocal(AllPads[PadIdx].LocalPos.X, AllPads[PadIdx].LocalPos.Y, SideZ);
		const FVector LeadLocal = PadLocal + FVector(0.0f, 0.0f, CurrentLiftCm);
		const FVector A = GetActorTransform().TransformPosition(PadLocal);
		const FVector B = GetActorTransform().TransformPosition(LeadLocal);
		const FVector Delta = B - A;
		const float Len = Delta.Size();
		if (Len < 0.01f) continue;

		Slot->bActive = true;
		Slot->bIsBridge = true;
		Slot->Mesh->SetStaticMesh(FallbackCylinder.Get());
		Slot->Mesh->SetWorldLocation((A + B) * 0.5f);
		Slot->Mesh->SetWorldRotation(FRotationMatrix::MakeFromZ(Delta / Len).Rotator());
		const float ThickCm = 0.08f * Thin;
		Slot->Mesh->SetWorldScale3D(FVector(ThickCm / 100.0f, ThickCm / 100.0f, Len / 100.0f));
		Slot->Mesh->SetVisibility(true);
	}
}

void AMotherboardActor::TickDesolderSimulation(float DeltaTime)
{
	DesolderElapsedTime += DeltaTime;
	const float SolidusC = GetSolderSolidusC();
	const float LiquidusC = GetSolderLiquidusC();
	const float LatentSpanC = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? 44.0f : 34.0f;
	const float AmbientC = 25.0f;

	// 1. Enthalpy-aware Newton cooling across all pads (solidification plateau at solidus/liquidus!)
	for (FPadSolderState& P : PadSolderStates)
	{
		if (P.TemperatureC > AmbientC + 0.1f || P.MeltFraction > 0.0f)
		{
			const float K = (P.MeltFraction > 0.0f || P.TemperatureC >= LiquidusC)
				? (P.FluxAmount > 0.1f ? 0.072f : 0.105f)
				: 0.22f;
			const float CoolEquiv = (P.TemperatureC - AmbientC) * K * DeltaTime * P.ThermalSinkFactor;
			ApplyPadThermalDelta(P, -CoolEquiv, SolidusC, LiquidusC, LatentSpanC);
		}
		else
		{
			P.TemperatureC = AmbientC;
			P.MeltFraction = 0.0f;
		}
	}

	// 2. Molten SMD buoyant surface-tension micro-float when all pins are liquid
	if (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		for (const auto& Pair : PadsByComponent)
		{
			const FName Ref = Pair.Key;
			if (IsThroughHoleComponent(Ref) || TweezerGrabState.Designator == Ref) continue;
			if (Pair.Value.Num() == 0) continue;
			UStaticMeshComponent* Comp = NamedComponentMeshes.FindRef(Ref);
			if (!Comp || !Comp->IsVisible() || Comp->GetAttachParent() != BoardRoot) continue;
			bool bAllMolten = true;
			for (int32 PadIdx : Pair.Value)
			{
				if (!PadSolderStates.IsValidIndex(PadIdx) || PadSolderStates[PadIdx].MeltFraction < 0.85f || PadSolderStates[PadIdx].IsCleared())
				{
					bAllMolten = false;
					break;
				}
			}
			const FVector* OrigLoc = OriginalComponentRelLocations.Find(Ref);
			const FRotator* OrigRot = OriginalComponentRelRotations.Find(Ref);
			if (OrigLoc && OrigRot && !ActiveComponentAnims.ContainsByPredicate([Ref](const FComponentMotionAnim& A) { return A.Designator == Ref; }))
			{
				if (bAllMolten)
				{
					const float Bob = 0.015f + 0.008f * FMath::Sin(DesolderElapsedTime * 9.0f + GetTypeHash(Ref) * 0.13f);
					const float Sway = 0.6f * FMath::Cos(DesolderElapsedTime * 7.5f + GetTypeHash(Ref) * 0.21f);
					Comp->SetRelativeLocation(*OrigLoc + FVector(0.0f, 0.0f, Bob));
					Comp->SetRelativeRotation(*OrigRot + FRotator(Sway, Sway * 0.5f, -Sway * 0.4f));
				}
				else if (!PendingSolderComponents.Contains(Ref))
				{
					Comp->SetRelativeLocation(*OrigLoc);
					Comp->SetRelativeRotation(*OrigRot);
				}
			}
		}
	}

	// 3. Flying solder droplet animations (vacuum suction bursts)
	for (FSolderDropletAnim& D : ActiveDroplets)
	{
		if (!D.bActive || D.bIsBridge || !D.Mesh) continue;
		D.Age += DeltaTime;
		const float T = D.Age / FMath::Max(0.01f, D.Duration);
		if (T >= 1.0f)
		{
			D.bActive = false;
			D.Mesh->SetVisibility(false);
			continue;
		}
		const float Ease = FMath::Pow(T, 1.85f);
		const FVector Pos = FMath::Lerp(D.StartWorld, D.EndWorld, Ease);
		const float Scale = D.RadiusCm * 2.0f * FMath::Lerp(1.0f, 0.35f, T) / 100.0f;
		D.Mesh->SetWorldLocation(Pos);
		D.Mesh->SetWorldScale3D(FVector(Scale, Scale, Scale * 1.45f));
	}

	// 4. Rigid-body gravity & bounce for dropped components on the ESD mat
	for (FBenchDroppedComponent& Drop : BenchDroppedComponents)
	{
		if (Drop.bSettled) continue;
		UStaticMeshComponent* Comp = NamedComponentMeshes.FindRef(Drop.Designator);
		if (!Comp) { Drop.bSettled = true; continue; }

		Drop.VelWorld.Z -= 980.0f * DeltaTime;
		Drop.WorldPos += Drop.VelWorld * DeltaTime;
		Drop.WorldRot += FRotator(Drop.AngVelDeg.X, Drop.AngVelDeg.Y, Drop.AngVelDeg.Z) * DeltaTime;

		// Collide against ESD mat (Z = 0.02) or PCB top if directly over board
		const FVector LocalCheck = GetActorTransform().InverseTransformPosition(Drop.WorldPos);
		const bool bOverPCB = (!bIsFlipped && FMath::Abs(LocalCheck.X) < 15.0f && FMath::Abs(LocalCheck.Y) < 12.0f);
		const float FloorZ = (bOverPCB ? (PCBTopZ + 0.03f) : 0.02f) + Drop.HalfHeightCm;

		if (Drop.WorldPos.Z <= FloorZ)
		{
			Drop.WorldPos.Z = FloorZ;
			if (Drop.VelWorld.Z < -12.0f)
			{
				Drop.VelWorld.Z = -Drop.VelWorld.Z * 0.28f;
			}
			else
			{
				Drop.VelWorld.Z = 0.0f;
			}
			Drop.VelWorld.X *= FMath::Pow(0.28f, DeltaTime * 5.0f);
			Drop.VelWorld.Y *= FMath::Pow(0.28f, DeltaTime * 5.0f);
			Drop.AngVelDeg *= FMath::Pow(0.18f, DeltaTime * 5.0f);
			Drop.WorldRot.Pitch = FMath::FInterpTo(Drop.WorldRot.Pitch, 0.0f, DeltaTime, 12.0f);
			Drop.WorldRot.Roll = FMath::FInterpTo(Drop.WorldRot.Roll, 0.0f, DeltaTime, 12.0f);

			if (Drop.VelWorld.SizeSquared() < 2.25f && Drop.AngVelDeg.SizeSquared() < 16.0f)
			{
				Drop.VelWorld = FVector::ZeroVector;
				Drop.AngVelDeg = FVector::ZeroVector;
				Drop.WorldRot.Pitch = 0.0f;
				Drop.WorldRot.Roll = 0.0f;
				Drop.bSettled = true;
			}
		}

		Comp->SetWorldLocationAndRotation(Drop.WorldPos, Drop.WorldRot);
	}

	// 5. Smooth extraction lift & solid tug-rattle component animations
	for (int32 i = ActiveComponentAnims.Num() - 1; i >= 0; --i)
	{
		FComponentMotionAnim& Anim = ActiveComponentAnims[i];
		Anim.Elapsed += DeltaTime;
		const float T = FMath::Clamp(Anim.Elapsed / FMath::Max(0.01f, Anim.Duration), 0.0f, 1.0f);
		TObjectPtr<UStaticMeshComponent>* CompPtr = NamedComponentMeshes.Find(Anim.Designator);
		UStaticMeshComponent* Comp = CompPtr ? CompPtr->Get() : nullptr;

		if (!Comp)
		{
			ActiveComponentAnims.RemoveAt(i);
			continue;
		}

		if (Anim.bExtracting)
		{
			const float Ease = 1.0f - FMath::Pow(1.0f - T, 2.2f);
			Comp->SetRelativeLocation(Anim.StartRelLoc + FVector(0.0f, 0.0f, 3.8f * Ease));
			Comp->SetRelativeRotation(Anim.StartRelRot + FRotator(Ease * 14.0f, 0.0f, Ease * 9.0f));
			if (T >= 1.0f)
			{
				Comp->SetVisibility(false, true);
				ActiveComponentAnims.RemoveAt(i);
			}
		}
		else
		{
			const float Damp = 1.0f - T;
			const float Shake = FMath::Sin(T * PI * 6.0f) * Damp;
			Comp->SetRelativeLocation(Anim.StartRelLoc + FVector(0.0f, 0.0f, 0.14f * FMath::Abs(Shake)));
			Comp->SetRelativeRotation(Anim.StartRelRot + FRotator(Shake * 4.5f, 0.0f, Shake * 3.0f));
			if (T >= 1.0f)
			{
				Comp->SetRelativeLocation(Anim.StartRelLoc);
				Comp->SetRelativeRotation(Anim.StartRelRot);
				ActiveComponentAnims.RemoveAt(i);
			}
		}
	}

	// 6. Refresh pooled 3D solder meniscus & boiling flux puddle visuals persistently
	PadOverlayRefreshAccum += DeltaTime;
	if (PadOverlayRefreshAccum >= 0.025f)
	{
		PadOverlayRefreshAccum = 0.0f;
		if (bDesolderPoolsInitialized)
		{
			UpdateDesolderOverlays();
		}
	}
}

void AMotherboardActor::UpdateDesolderOverlays()
{
	if (!bDesolderPoolsInitialized)
	{
		return;
	}

	const bool bIsASUS = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790);
	const float FluxZ = bIsFlipped ? (StandoffHeightZ - 0.020f) : (PCBTopZ + 0.020f);

	int32 PadSlot = 0;
	int32 FluxSlot = 0;

	const TSet<int32> HighlightSet = [&]()
	{
		TSet<int32> Set;
		if (bShowReworkPadOverlays && !ActiveReworkHighlightComp.IsNone())
		{
			if (const TArray<int32>* Idxs = PadsByComponent.Find(ActiveReworkHighlightComp))
			{
				for (int32 Idx : *Idxs) Set.Add(Idx);
			}
		}
		return Set;
	}();

	auto UpdatePad = [&](int32 i)
	{
		const FNESPadRecord& Pad = AllPads[i];
		if ((bIsFlipped && Pad.bTopSideOnly) || (!bIsFlipped && Pad.bBottomSideOnly))
		{
			return;
		}
		const FPadSolderState& P = PadSolderStates[i];
		const bool bHighlighted = i == FocusedReworkPad || HighlightSet.Contains(i);
		const bool bModifiedState = P.bPadLifted || P.IsCleared() || !FMath::IsNearlyEqual(P.SolderAmount, 1.0f)
			|| P.TemperatureC >= 42.0f || P.MeltFraction > 0.02f;

		// Hover is indicated by the reticle. Only a physical change should raise a solder dome.
		if (bModifiedState && PadSlot < PadOverlayMeshes.Num())
		{
			UStaticMeshComponent* Dome = PadOverlayMeshes[PadSlot];
			UMaterialInstanceDynamic* MID = PadOverlayMIDs[PadSlot];
			const bool bVia = i >= ComponentPadCount;
			const float BaseDiamCm = bVia ? Pad.HalfW * 2.4f
				: (P.bIsThroughHole ? FMath::Clamp(FMath::Max(Pad.HalfW, Pad.HalfH) * 2.05f, 0.18f, 0.44f)
					: FMath::Clamp(FMath::Max(Pad.HalfW, Pad.HalfH) * 2.45f, 0.20f, 0.48f));
			// Molten solder balls plump cleanly above leads and shimmer/ripple with surface tension
			const float MoltenPulse = 1.0f + 0.06f * FMath::Sin(DesolderElapsedTime * 11.0f + static_cast<float>(i) * 1.7f) * P.MeltFraction;
			const float WidthMult = FMath::Lerp(1.0f, 1.18f, P.MeltFraction) * MoltenPulse;
			const float HeightCm = P.bPadLifted ? 0.025f
				: (P.IsCleared() ? 0.025f
					: (P.bIsThroughHole && !bVia
						? FMath::Lerp(0.035f, 0.11f, FMath::Clamp(P.SolderAmount, 0.0f, 1.15f)) * FMath::Lerp(0.85f, 1.25f, P.MeltFraction)
						: FMath::Lerp(0.04f, bVia ? 0.085f : 0.20f, P.SolderAmount) * FMath::Lerp(0.88f, 1.35f, P.MeltFraction)));
			const float PadOverlayZ = bIsFlipped ? (StandoffHeightZ - HeightCm * 0.22f) : (PCBTopZ + HeightCm * 0.22f);

			Dome->SetRelativeLocation(FVector(Pad.LocalPos.X, Pad.LocalPos.Y, PadOverlayZ));
			Dome->SetRelativeScale3D(FVector((BaseDiamCm * WidthMult) / 100.0f, (BaseDiamCm * WidthMult) / 100.0f, HeightCm / 100.0f));
			Dome->SetVisibility(true);

			if (MID)
			{
				const float TempNorm = FMath::Clamp((P.TemperatureC - 25.0f) / 360.0f, 0.0f, 1.0f);
				MID->SetScalarParameterValue(TEXT("MeltFraction"), P.MeltFraction);
				MID->SetScalarParameterValue(TEXT("TemperatureNorm"), TempNorm);
				MID->SetScalarParameterValue(TEXT("SolderAmount"), P.SolderAmount);
				MID->SetScalarParameterValue(TEXT("FluxAmount"), P.FluxAmount);
				MID->SetScalarParameterValue(TEXT("Oxidation"), P.bColdJoint ? FMath::Max(0.85f, P.Oxidation) : P.Oxidation);
				MID->SetScalarParameterValue(TEXT("PadLifted"), P.bPadLifted ? 1.0f : 0.0f);
				MID->SetScalarParameterValue(TEXT("IsLeadFree"), bIsASUS ? 1.0f : 0.0f);
				MID->SetScalarParameterValue(TEXT("HighlightStrength"), bHighlighted ? 1.0f : 0.0f);
				MID->SetScalarParameterValue(TEXT("IsThroughHole"), P.bIsThroughHole ? 1.0f : 0.0f);
			}
			++PadSlot;
		}

		if (P.FluxAmount > 0.06f && FluxSlot < FluxOverlayMeshes.Num())
		{
			UStaticMeshComponent* FluxPuddle = FluxOverlayMeshes[FluxSlot];
			UMaterialInstanceDynamic* FluxMID = FluxOverlayMIDs[FluxSlot];
			const float DiamCm = FMath::Clamp(FMath::Min(Pad.HalfW, Pad.HalfH) * 2.4f, 0.10f, 0.23f) * FMath::Lerp(0.7f, 1.0f, P.FluxAmount);
			FluxPuddle->SetRelativeLocation(FVector(Pad.LocalPos.X, Pad.LocalPos.Y, FluxZ));
			FluxPuddle->SetRelativeRotation(bIsFlipped ? FRotator(180.0f, 0.0f, 0.0f) : FRotator::ZeroRotator);
			FluxPuddle->SetRelativeScale3D(FVector(DiamCm / 100.0f, DiamCm / 100.0f, 1.0f));
			FluxPuddle->SetVisibility(true);
			if (FluxMID)
			{
				const float Boil = FMath::Clamp((P.TemperatureC - 135.0f) / 85.0f, 0.0f, 1.0f);
				FluxMID->SetScalarParameterValue(TEXT("FluxAmount"), P.FluxAmount);
				FluxMID->SetScalarParameterValue(TEXT("BoilIntensity"), Boil);
			}
			++FluxSlot;
		}
	};

	// Give the aimed joint first use of the limited overlay pool, even after a long sweep.
	if (AllPads.IsValidIndex(FocusedReworkPad) && PadSolderStates.IsValidIndex(FocusedReworkPad))
	{
		UpdatePad(FocusedReworkPad);
	}
	for (int32 i = 0; i < AllPads.Num() && i < PadSolderStates.Num(); ++i)
	{
		if (i != FocusedReworkPad) UpdatePad(i);
	}

	for (int32 i = PadSlot; i < PadOverlayMeshes.Num(); ++i)
	{
		if (PadOverlayMeshes[i] && PadOverlayMeshes[i]->IsVisible())
		{
			PadOverlayMeshes[i]->SetVisibility(false);
		}
	}
	for (int32 i = FluxSlot; i < FluxOverlayMeshes.Num(); ++i)
	{
		if (FluxOverlayMeshes[i] && FluxOverlayMeshes[i]->IsVisible())
		{
			FluxOverlayMeshes[i]->SetVisibility(false);
		}
	}
	SyncAllThroughHolePadVisuals(false);
}
