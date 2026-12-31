// Copyright Epic Games, Inc. All Rights Reserved.

#include "Workbench/WorkbenchPropsActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AWorkbenchPropsActor::AWorkbenchPropsActor()
{
	PrimaryActorTick.bCanEverTick = false;

	PropsRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PropsRoot"));
	SetRootComponent(PropsRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	CubeMesh = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
	CylinderMesh = CylinderFinder.Succeeded() ? CylinderFinder.Object : nullptr;
	ConeMesh = ConeFinder.Succeeded() ? ConeFinder.Object : nullptr;
	FallbackBaseMaterial = BasicMatFinder.Succeeded() ? BasicMatFinder.Object : nullptr;

	const float TableZ = -0.3f;

	// Note: The interactive benchtop digital multimeter + Red/Black probes live in AMultimeterActor
	// at (41.0, 5.0, -0.3) so there is zero overlap on the right side of the mat.

	// --- 1. Digital Soldering Station + Iron Stand + Solder Spool (left of mat) ---
	USceneComponent* SolderGroup = CreateGroup(TEXT("SolderingStationGroup"), FVector(-44.0f, 8.5f, TableZ), FRotator(0.0f, 16.0f, 0.0f));
	AddPart(SolderGroup, TEXT("SolderCtrl_Body"), CubeMesh, FVector(0.0f, 0.0f, 4.4f), FVector(11.5f, 14.0f, 8.8f), FRotator::ZeroRotator, ChassisParts);
	AddPart(SolderGroup, TEXT("SolderCtrl_Bezel"), CubeMesh, FVector(0.0f, 7.1f, 4.4f), FVector(10.6f, 0.4f, 7.8f), FRotator::ZeroRotator, MetalParts);
	AddPart(SolderGroup, TEXT("SolderCtrl_Readout"), CubeMesh, FVector(-1.2f, 7.35f, 6.0f), FVector(5.8f, 0.25f, 2.1f), FRotator::ZeroRotator, RedParts, false);
	AddPart(SolderGroup, TEXT("SolderCtrl_Knob"), CylinderMesh, FVector(3.2f, 7.65f, 5.4f), FVector(2.2f, 2.2f, 1.4f), FRotator(90.0f, 0.0f, 0.0f), MetalParts);
	AddPart(SolderGroup, TEXT("SolderCtrl_Switch"), CubeMesh, FVector(-3.4f, 7.35f, 2.6f), FVector(1.8f, 0.4f, 1.1f), FRotator::ZeroRotator, AmberParts, false);

	// Iron stand beside controller (interactive soldering iron lives in ADesolderToolsActor).
	USceneComponent* StandGroup = CreateGroup(TEXT("IronStandGroup"), FVector(-35.5f, 14.0f, TableZ), FRotator(0.0f, 22.0f, 0.0f));
	AddPart(StandGroup, TEXT("Stand_Base"), CubeMesh, FVector(0.0f, 0.0f, 0.85f), FVector(7.2f, 10.2f, 1.7f), FRotator::ZeroRotator, ChassisParts);
	AddPart(StandGroup, TEXT("Stand_BrassCup"), CylinderMesh, FVector(0.0f, 2.2f, 2.5f), FVector(4.6f, 4.6f, 2.4f), FRotator::ZeroRotator, CopperParts);
	AddPart(StandGroup, TEXT("Stand_Holder"), CylinderMesh, FVector(0.0f, -2.6f, 4.8f), FVector(2.4f, 2.4f, 6.2f), FRotator(32.0f, 0.0f, 0.0f), MetalParts);

	// Solder Wire Spool on stand.
	USceneComponent* SpoolGroup = CreateGroup(TEXT("SolderSpoolGroup"), FVector(-40.0f, -4.5f, TableZ), FRotator(0.0f, 12.0f, 0.0f));
	AddPart(SpoolGroup, TEXT("Spool_Base"), CubeMesh, FVector(0.0f, 0.0f, 0.5f), FVector(7.5f, 7.5f, 1.0f), FRotator::ZeroRotator, ChassisParts);
	AddPart(SpoolGroup, TEXT("Spool_Post"), CylinderMesh, FVector(0.0f, 0.0f, 4.2f), FVector(0.8f, 0.8f, 7.4f), FRotator::ZeroRotator, MetalParts);
	AddPart(SpoolGroup, TEXT("Spool_FlangeBot"), CylinderMesh, FVector(0.0f, 0.0f, 1.3f), FVector(5.6f, 5.6f, 0.45f), FRotator::ZeroRotator, ChassisParts);
	AddPart(SpoolGroup, TEXT("Spool_Wire"), CylinderMesh, FVector(0.0f, 0.0f, 3.6f), FVector(4.4f, 4.4f, 4.2f), FRotator::ZeroRotator, MetalParts);
	AddPart(SpoolGroup, TEXT("Spool_FlangeTop"), CylinderMesh, FVector(0.0f, 0.0f, 5.9f), FVector(5.6f, 5.6f, 0.45f), FRotator::ZeroRotator, ChassisParts);

	// Interactive flux syringe, ESD tweezers, desoldering pump, and wick live in ADesolderToolsActor.

	// --- 3. NERV Benchtop DC Power Supply (back-right corner) ---
	USceneComponent* PSUGroup = CreateGroup(TEXT("BenchPSUGroup"), FVector(52.0f, -24.0f, TableZ), FRotator(0.0f, -22.0f, 0.0f));
	AddPart(PSUGroup, TEXT("PSU_Chassis"), CubeMesh, FVector(0.0f, 0.0f, 7.2f), FVector(21.0f, 16.0f, 14.4f), FRotator::ZeroRotator, ChassisParts);
	AddPart(PSUGroup, TEXT("PSU_HazardTop"), CubeMesh, FVector(0.0f, 0.0f, 14.52f), FVector(21.0f, 2.0f, 0.28f), FRotator::ZeroRotator, HazardParts, false);
	AddPart(PSUGroup, TEXT("PSU_Faceplate"), CubeMesh, FVector(0.0f, 8.15f, 7.2f), FVector(19.6f, 0.45f, 13.0f), FRotator::ZeroRotator, MetalParts);
	AddPart(PSUGroup, TEXT("PSU_VoltDisplay"), CubeMesh, FVector(-4.2f, 8.42f, 10.6f), FVector(7.8f, 0.25f, 2.4f), FRotator::ZeroRotator, AmberParts, false);
	AddPart(PSUGroup, TEXT("PSU_CurrDisplay"), CubeMesh, FVector(4.8f, 8.42f, 10.6f), FVector(7.8f, 0.25f, 2.4f), FRotator::ZeroRotator, RedParts, false);
	for (int32 i = 0; i < 4; ++i)
	{
		AddPart(PSUGroup, *FString::Printf(TEXT("PSU_Knob_%d"), i), CylinderMesh, FVector(-6.2f + i * 4.2f, 8.75f, 6.2f), FVector(2.0f, 2.0f, 1.3f), FRotator(90.0f, 0.0f, 0.0f), MetalParts);
	}
	AddPart(PSUGroup, TEXT("PSU_PostRed"), CylinderMesh, FVector(3.2f, 8.75f, 2.8f), FVector(1.3f, 1.3f, 1.3f), FRotator(90.0f, 0.0f, 0.0f), RedParts, false);
	AddPart(PSUGroup, TEXT("PSU_PostBlk"), CylinderMesh, FVector(6.2f, 8.75f, 2.8f), FVector(1.3f, 1.3f, 1.3f), FRotator(90.0f, 0.0f, 0.0f), ChassisParts, false);
	AddPart(PSUGroup, TEXT("PSU_PowerBtn"), CubeMesh, FVector(-6.8f, 8.45f, 2.8f), FVector(2.4f, 0.6f, 1.4f), FRotator::ZeroRotator, AmberParts, false);

	// --- 4. Retro CRT Oscilloscope (back-left corner, clear of lamp base at (-42, -20)) ---
	USceneComponent* ScopeGroup = CreateGroup(TEXT("OscilloscopeGroup"), FVector(-62.0f, -22.0f, TableZ), FRotator(0.0f, 28.0f, 0.0f));
	AddPart(ScopeGroup, TEXT("Scope_Chassis"), CubeMesh, FVector(0.0f, 0.0f, 8.2f), FVector(24.0f, 18.0f, 16.4f), FRotator::ZeroRotator, ChassisParts);
	AddPart(ScopeGroup, TEXT("Scope_Bezel"), CubeMesh, FVector(0.0f, 9.15f, 8.2f), FVector(22.6f, 0.5f, 15.0f), FRotator::ZeroRotator, MetalParts);
	AddPart(ScopeGroup, TEXT("Scope_CRTScreen"), CubeMesh, FVector(-4.2f, 9.45f, 8.8f), FVector(11.4f, 0.3f, 9.2f), FRotator::ZeroRotator, WaveformParts, false);
	for (int32 i = 0; i < 6; ++i)
	{
		const float KX = 4.6f + (i % 2) * 3.8f;
		const float KZ = 11.4f - (i / 2) * 3.6f;
		AddPart(ScopeGroup, *FString::Printf(TEXT("Scope_Knob_%d"), i), CylinderMesh, FVector(KX, 9.75f, KZ), FVector(1.8f, 1.8f, 1.3f), FRotator(90.0f, 0.0f, 0.0f), MetalParts);
	}
	AddPart(ScopeGroup, TEXT("Scope_BNC_A"), CylinderMesh, FVector(-7.2f, 9.65f, 2.2f), FVector(1.1f, 1.1f, 1.2f), FRotator(90.0f, 0.0f, 0.0f), MetalParts);
	AddPart(ScopeGroup, TEXT("Scope_BNC_B"), CylinderMesh, FVector(-3.8f, 9.65f, 2.2f), FVector(1.1f, 1.1f, 1.2f), FRotator(90.0f, 0.0f, 0.0f), MetalParts);

	// --- 5. Atmospheric Details: Matte-Black Mug & Spare Capacitor Tray ---
	USceneComponent* MugGroup = CreateGroup(TEXT("CoffeeMugGroup"), FVector(58.0f, 17.5f, TableZ), FRotator(0.0f, -35.0f, 0.0f));
	AddPart(MugGroup, TEXT("Mug_Body"), CylinderMesh, FVector(0.0f, 0.0f, 4.4f), FVector(7.4f, 7.4f, 8.8f), FRotator::ZeroRotator, ChassisParts);
	AddPart(MugGroup, TEXT("Mug_Band"), CylinderMesh, FVector(0.0f, 0.0f, 2.2f), FVector(7.52f, 7.52f, 0.8f), FRotator::ZeroRotator, AmberParts, false);
	AddPart(MugGroup, TEXT("Mug_Handle"), CubeMesh, FVector(4.4f, 0.0f, 4.6f), FVector(1.8f, 0.9f, 4.6f), FRotator::ZeroRotator, ChassisParts);

	USceneComponent* TrayGroup = CreateGroup(TEXT("SparePartsTrayGroup"), FVector(22.0f, -27.5f, TableZ), FRotator(0.0f, 4.0f, 0.0f));
	AddPart(TrayGroup, TEXT("SpareTray_Base"), CubeMesh, FVector(0.0f, 0.0f, 1.1f), FVector(16.0f, 9.5f, 2.2f), FRotator::ZeroRotator, ChassisParts);
	AddPart(TrayGroup, TEXT("SpareTray_Rim"), CubeMesh, FVector(0.0f, 0.0f, 2.3f), FVector(16.2f, 9.7f, 0.35f), FRotator::ZeroRotator, HazardParts, false);
	// A few spare silver electrolytic caps lined up in the tray.
	for (int32 i = 0; i < 4; ++i)
	{
		AddPart(TrayGroup, *FString::Printf(TEXT("SpareCap_%d"), i), CylinderMesh, FVector(-5.2f + i * 2.6f, -1.5f, 2.8f), FVector(1.35f, 1.35f, 2.1f), FRotator::ZeroRotator, MetalParts, false);
	}
}

void AWorkbenchPropsActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMaterials();
}

void AWorkbenchPropsActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyMaterials();
}

USceneComponent* AWorkbenchPropsActor::CreateGroup(FName GroupName, const FVector& RelLoc, const FRotator& RelRot)
{
	USceneComponent* Group = CreateDefaultSubobject<USceneComponent>(GroupName);
	Group->SetupAttachment(PropsRoot);
	Group->SetRelativeLocation(RelLoc);
	Group->SetRelativeRotation(RelRot);
	Group->SetMobility(EComponentMobility::Static);
	PropGroups.Add(Group);
	return Group;
}

UStaticMeshComponent* AWorkbenchPropsActor::AddPart(
	USceneComponent* Parent,
	FName PartName,
	UStaticMesh* Mesh,
	const FVector& RelLoc,
	const FVector& SizeCm,
	const FRotator& RelRot,
	TArray<TObjectPtr<UStaticMeshComponent>>& Group,
	bool bCastShadow)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	Comp->SetupAttachment(Parent);
	Comp->SetStaticMesh(Mesh);
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeRotation(RelRot);
	Comp->SetRelativeScale3D(SizeCm / 100.0f);
	Comp->SetMobility(EComponentMobility::Static);
	Comp->SetCollisionProfileName(TEXT("NoCollision"));
	Comp->SetCastShadow(bCastShadow);
	Group.Add(Comp);
	return Comp;
}

void AWorkbenchPropsActor::ApplyMaterials()
{
	for (UStaticMeshComponent* Comp : ChassisParts)
	{
		AssignMatOrFallback(Comp, ChassisDarkMaterial, FLinearColor(0.012f, 0.013f, 0.016f), 0.48f, 0.45f);
	}
	for (UStaticMeshComponent* Comp : MetalParts)
	{
		AssignMatOrFallback(Comp, MetalMaterial, FLinearColor(0.22f, 0.24f, 0.27f), 0.26f, 0.92f);
	}
	for (UStaticMeshComponent* Comp : HazardParts)
	{
		AssignMatOrFallback(Comp, HazardStripeMaterial, FLinearColor(0.95f, 0.42f, 0.02f), 0.45f, 0.1f);
	}
	for (UStaticMeshComponent* Comp : AmberParts)
	{
		AssignMatOrFallback(Comp, AmberAccentMaterial, FLinearColor(1.0f, 0.42f, 0.02f), 0.15f, 0.0f, FLinearColor(4.5f, 1.4f, 0.08f));
	}
	for (UStaticMeshComponent* Comp : RedParts)
	{
		AssignMatOrFallback(Comp, RedAccentMaterial, FLinearColor(0.95f, 0.05f, 0.03f), 0.15f, 0.0f, FLinearColor(5.0f, 0.18f, 0.08f));
	}
	for (UStaticMeshComponent* Comp : TealParts)
	{
		AssignMatOrFallback(Comp, TealAccentMaterial, FLinearColor(0.05f, 0.78f, 0.88f), 0.15f, 0.0f, FLinearColor(0.25f, 3.2f, 4.0f));
	}
	for (UStaticMeshComponent* Comp : WaveformParts)
	{
		AssignMatOrFallback(Comp, EvaWaveformMaterial, FLinearColor(0.08f, 0.85f, 0.35f), 0.12f, 0.0f, FLinearColor(0.35f, 3.2f, 1.2f));
	}
	for (UStaticMeshComponent* Comp : CopperParts)
	{
		AssignMatOrFallback(Comp, CopperMaterial, FLinearColor(0.75f, 0.55f, 0.22f), 0.26f, 0.92f);
	}
}

void AWorkbenchPropsActor::AssignMatOrFallback(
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
