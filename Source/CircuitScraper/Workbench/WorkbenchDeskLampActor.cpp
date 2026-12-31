// Copyright Epic Games, Inc. All Rights Reserved.

#include "Workbench/WorkbenchDeskLampActor.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AWorkbenchDeskLampActor::AWorkbenchDeskLampActor()
{
	PrimaryActorTick.bCanEverTick = false;

	LampRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LampRoot"));
	SetRootComponent(LampRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMesh* CylinderMesh = CylinderFinder.Succeeded() ? CylinderFinder.Object : nullptr;
	UStaticMesh* SphereMesh = SphereFinder.Succeeded() ? SphereFinder.Object : nullptr;
	UStaticMesh* ConeMesh = ConeFinder.Succeeded() ? ConeFinder.Object : nullptr;
	FallbackBaseMaterial = BasicMatFinder.Succeeded() ? BasicMatFinder.Object : nullptr;

	// Heavy circular base resting on the tabletop (local Z = 0.0).
	UStaticMeshComponent* BasePlate = CreateLampPart(TEXT("LampBase"), CylinderMesh);
	BasePlate->SetRelativeLocation(FVector(0.0f, 0.0f, 1.1f));
	BasePlate->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.022f));
	BodyParts.Add(BasePlate);

	UStaticMeshComponent* StemCollar = CreateLampPart(TEXT("StemCollar"), CylinderMesh);
	StemCollar->SetRelativeLocation(FVector(0.0f, 0.0f, 3.6f));
	StemCollar->SetRelativeScale3D(FVector(0.034f, 0.034f, 0.03f));
	AccentParts.Add(StemCollar);

	// Articulated arm joints.
	const FVector LowerPivot(0.0f, 0.0f, 4.8f);
	const FVector ElbowPivot(-4.0f, -2.0f, 26.0f);
	WristPosition = FVector(26.0f, 12.0f, 42.0f);

	UStaticMeshComponent* LowerArmA = CreateLampPart(TEXT("LowerArmA"), CylinderMesh);
	PlaceCylinderSegment(LowerArmA, LowerPivot + FVector(0.0f, -0.7f, 0.0f), ElbowPivot + FVector(0.0f, -0.7f, 0.0f), 1.0f);
	BodyParts.Add(LowerArmA);

	UStaticMeshComponent* LowerArmB = CreateLampPart(TEXT("LowerArmB"), CylinderMesh);
	PlaceCylinderSegment(LowerArmB, LowerPivot + FVector(0.0f, 0.7f, 0.0f), ElbowPivot + FVector(0.0f, 0.7f, 0.0f), 1.0f);
	BodyParts.Add(LowerArmB);

	UStaticMeshComponent* ElbowJoint = CreateLampPart(TEXT("ElbowJoint"), SphereMesh);
	ElbowJoint->SetRelativeLocation(ElbowPivot);
	ElbowJoint->SetRelativeScale3D(FVector(0.036f, 0.036f, 0.036f));
	AccentParts.Add(ElbowJoint);

	UStaticMeshComponent* UpperArm = CreateLampPart(TEXT("UpperArm"), CylinderMesh);
	PlaceCylinderSegment(UpperArm, ElbowPivot, WristPosition, 1.35f);
	BodyParts.Add(UpperArm);

	UStaticMeshComponent* WristJoint = CreateLampPart(TEXT("WristJoint"), SphereMesh);
	WristJoint->SetRelativeLocation(WristPosition);
	WristJoint->SetRelativeScale3D(FVector(0.032f, 0.032f, 0.032f));
	AccentParts.Add(WristJoint);

	// Lamp head pivot positioned at the wrist; its local +X aims directly at the ESD mat center.
	LampHeadPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LampHeadPivot"));
	LampHeadPivot->SetupAttachment(LampRoot);
	LampHeadPivot->SetRelativeLocation(WristPosition);

	// Conical shade: Engine Cone points tip along +Z and wide opening along -Z.
	// Rotating -90 deg around Y maps +Z -> -X (back to wrist) and -Z -> +X (toward mat).
	ShadeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LampShade"));
	ShadeMesh->SetupAttachment(LampHeadPivot);
	ShadeMesh->SetStaticMesh(ConeMesh);
	ShadeMesh->SetRelativeLocation(FVector(5.2f, 0.0f, 0.0f));
	ShadeMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	ShadeMesh->SetRelativeScale3D(FVector(0.145f, 0.145f, 0.125f));
	ShadeMesh->SetCastShadow(true);
	BodyParts.Add(ShadeMesh);

	BulbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LampBulb"));
	BulbMesh->SetupAttachment(LampHeadPivot);
	BulbMesh->SetStaticMesh(SphereMesh);
	BulbMesh->SetRelativeLocation(FVector(7.2f, 0.0f, 0.0f));
	BulbMesh->SetRelativeScale3D(FVector(0.042f, 0.042f, 0.042f));
	BulbMesh->SetCastShadow(false);

	KeySpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("KeySpotLight"));
	KeySpotLight->SetupAttachment(LampHeadPivot);
	KeySpotLight->SetRelativeLocation(FVector(9.0f, 0.0f, 0.0f));
	KeySpotLight->SetMobility(EComponentMobility::Movable);
	KeySpotLight->SetIntensityUnits(ELightUnits::Lumens);
	KeySpotLight->SetIntensity(DefaultLumens);
	KeySpotLight->bUseTemperature = true;
	KeySpotLight->SetTemperature(LampTemperatureK);
	KeySpotLight->SetAttenuationRadius(240.0f);
	KeySpotLight->SetInnerConeAngle(18.0f);
	KeySpotLight->SetOuterConeAngle(44.0f);
	KeySpotLight->SetSourceRadius(3.5f);
	KeySpotLight->SetCastShadows(true);

	ShadeGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ShadeGlowLight"));
	ShadeGlowLight->SetupAttachment(LampHeadPivot);
	ShadeGlowLight->SetRelativeLocation(FVector(8.2f, 0.0f, 0.0f));
	ShadeGlowLight->SetMobility(EComponentMobility::Movable);
	ShadeGlowLight->SetIntensityUnits(ELightUnits::Lumens);
	ShadeGlowLight->SetIntensity(12.0f);
	ShadeGlowLight->bUseTemperature = true;
	ShadeGlowLight->SetTemperature(4400.0f);
	ShadeGlowLight->SetAttenuationRadius(35.0f);
	ShadeGlowLight->SetCastShadows(false);

	UpdateAimAndLights();
}

void AWorkbenchDeskLampActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMaterials();
	UpdateAimAndLights();
}

void AWorkbenchDeskLampActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyMaterials();
	UpdateAimAndLights();
}

void AWorkbenchDeskLampActor::SetLampEnabled(bool bEnabled)
{
	bLampEnabled = bEnabled;
	UpdateAimAndLights();
}

void AWorkbenchDeskLampActor::ToggleLamp()
{
	SetLampEnabled(!bLampEnabled);
}

UStaticMeshComponent* AWorkbenchDeskLampActor::CreateLampPart(FName PartName, UStaticMesh* Mesh)
{
	UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	Component->SetupAttachment(LampRoot);
	Component->SetStaticMesh(Mesh);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetCollisionProfileName(TEXT("BlockAll"));
	return Component;
}

void AWorkbenchDeskLampActor::PlaceCylinderSegment(UStaticMeshComponent* Mesh, const FVector& Start, const FVector& End, float DiameterCm)
{
	if (!Mesh)
	{
		return;
	}
	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	const FVector Midpoint = (Start + End) * 0.5f;
	const FRotator Rot = FRotationMatrix::MakeFromZ(Delta.GetSafeNormal()).Rotator();

	Mesh->SetRelativeLocation(Midpoint);
	Mesh->SetRelativeRotation(Rot);
	Mesh->SetRelativeScale3D(FVector(DiameterCm / 100.0f, DiameterCm / 100.0f, Length / 100.0f));
}

void AWorkbenchDeskLampActor::UpdateAimAndLights()
{
	if (LampHeadPivot)
	{
		const FVector AimDir = (LocalAimTarget - WristPosition).GetSafeNormal();
		if (!AimDir.IsNearlyZero())
		{
			LampHeadPivot->SetRelativeRotation(AimDir.Rotation());
		}
	}

	if (KeySpotLight)
	{
		KeySpotLight->SetTemperature(LampTemperatureK);
		KeySpotLight->SetIntensity(bLampEnabled ? DefaultLumens : 0.0f);
		KeySpotLight->SetVisibility(bLampEnabled);
	}

	if (ShadeGlowLight)
	{
		ShadeGlowLight->SetIntensity(bLampEnabled ? 25.0f : 0.0f);
		ShadeGlowLight->SetVisibility(bLampEnabled);
	}

	if (BulbMID)
	{
		const FLinearColor Emissive = bLampEnabled
			? FLinearColor(10.0f, 9.0f, 7.8f)
			: FLinearColor(0.0f, 0.0f, 0.0f);
		BulbMID->SetVectorParameterValue(TEXT("EmissiveColor"), Emissive);
		BulbMID->SetScalarParameterValue(TEXT("EmissiveStrength"), bLampEnabled ? 1.0f : 0.0f);
	}
}

void AWorkbenchDeskLampActor::ApplyMaterials()
{
	for (UStaticMeshComponent* Part : BodyParts)
	{
		AssignMaterialOrFallback(Part, LampBodyMaterial, FLinearColor(0.06f, 0.065f, 0.075f), 0.38f, 0.75f);
	}
	for (UStaticMeshComponent* Part : AccentParts)
	{
		AssignMaterialOrFallback(Part, AccentMetalMaterial, FLinearColor(0.72f, 0.74f, 0.78f), 0.24f, 0.95f);
	}

	if (BulbMesh)
	{
		UMaterialInterface* BaseForBulb = BulbMaterial ? BulbMaterial.Get() : FallbackBaseMaterial.Get();
		if (BaseForBulb)
		{
			BulbMID = UMaterialInstanceDynamic::Create(BaseForBulb, this);
			if (BulbMID)
			{
				BulbMID->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(1.0f, 0.92f, 0.75f));
				BulbMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.92f, 0.75f));
				BulbMesh->SetMaterial(0, BulbMID);
			}
		}
	}
}

void AWorkbenchDeskLampActor::AssignMaterialOrFallback(
	UStaticMeshComponent* Component,
	UMaterialInterface* Assigned,
	const FLinearColor& FallbackColor,
	float Roughness,
	float Metallic)
{
	if (!Component)
	{
		return;
	}

	if (Assigned)
	{
		Component->SetMaterial(0, Assigned);
		return;
	}

	if (FallbackBaseMaterial)
	{
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
		if (!MID)
		{
			MID = Component->CreateAndSetMaterialInstanceDynamicFromMaterial(0, FallbackBaseMaterial);
		}
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), FallbackColor);
			MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
			MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
		}
	}
}
