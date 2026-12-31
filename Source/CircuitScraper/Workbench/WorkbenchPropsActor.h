// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkbenchPropsActor.generated.h"

class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

/**
 * Rich Tokyo electronics lab props surrounding the ESD mat:
 *   - Benchtop digital multimeter + red/black handheld probes
 *   - Digital soldering station + iron stand + iron + solder spool + flux syringe + tweezers
 *   - NERV benchtop DC power supply
 *   - Retro CRT oscilloscope with animated waveform screen
 *   - Matte-black coffee mug, spare capacitor tray, and desk power cables
 */
UCLASS(Blueprintable)
class CIRCUITSCRAPER_API AWorkbenchPropsActor : public AActor
{
	GENERATED_BODY()

public:
	AWorkbenchPropsActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ChassisDarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> MetalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> HazardStripeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> AmberAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> RedAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> TealAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> EvaWaveformMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> CopperMaterial;

protected:
	virtual void BeginPlay() override;

private:
	USceneComponent* CreateGroup(FName GroupName, const FVector& RelLoc, const FRotator& RelRot = FRotator::ZeroRotator);

	UStaticMeshComponent* AddPart(
		USceneComponent* Parent,
		FName PartName,
		UStaticMesh* Mesh,
		const FVector& RelLoc,
		const FVector& SizeCm,
		const FRotator& RelRot,
		TArray<TObjectPtr<UStaticMeshComponent>>& Group,
		bool bCastShadow = true);

	void ApplyMaterials();
	void AssignMatOrFallback(
		UStaticMeshComponent* Comp,
		UMaterialInterface* Assigned,
		const FLinearColor& Color,
		float Roughness,
		float Metallic,
		const FLinearColor& Emissive = FLinearColor::Black);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> PropsRoot;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> PropGroups;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> ConeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackBaseMaterial;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ChassisParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> MetalParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HazardParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> AmberParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> RedParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> TealParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> WaveformParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CopperParts;
};
