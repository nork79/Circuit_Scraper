// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkbenchBenchActor.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;

/**
 * Spacious 4-wall + roof stealth black Evangelion / NERV electronics lab
 * (400 x 340 x 258 cm) featuring a wide steel-mullioned shop window with a
 * glowing 3D Japanese neon sign ("東京電子"), Venetian blinds, NERV telemetry
 * console, tool rack, storage shelves, server rack, industrial steel entry door,
 * overhead ceiling beams, HVAC duct, linear shop lights, and a dark Tokyo night alley outside.
 *
 * Coordinate convention:
 *   Top surface of the ESD mat lies exactly at local Z = 0.0 cm, centered at (0, 0, 0).
 */
UCLASS(Blueprintable)
class CIRCUITSCRAPER_API AWorkbenchBenchActor : public AActor
{
	GENERATED_BODY()

public:
	AWorkbenchBenchActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	float GetWorkSurfaceZ() const { return GetActorLocation().Z; }

	UFUNCTION(BlueprintPure, Category = "Workbench")
	FBox2D GetBoardWorkArea() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> BenchSurfaceMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ESDMatMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ESDTrimMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> MetalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> BackdropMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ChassisDarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> HazardStripeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> EvaConsoleMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> AmberAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> RedAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> TealAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> WindowGlassMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> CeilingDiffuserMaterial;

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* CreatePartMesh(
		FName PartName,
		UStaticMesh* Mesh,
		const FVector& RelativeLocation,
		const FVector& SizeCm,
		const FRotator& RelativeRotation = FRotator::ZeroRotator,
		bool bCollide = true,
		bool bCastShadow = true);

	void CreateSegmentBetween(
		FName PartName,
		TArray<TObjectPtr<UStaticMeshComponent>>& TargetGroup,
		const FVector& Start,
		const FVector& End,
		float DiameterCm,
		bool bCollide = false,
		bool bCastShadow = false);

	void AddNeonStroke(
		const TCHAR* Prefix,
		int32& StrokeIdx,
		TArray<TObjectPtr<UStaticMeshComponent>>& TargetGroup,
		const FVector2D& NormA,
		const FVector2D& NormB,
		float OriginX,
		float OriginZ,
		float CharW,
		float CharH,
		float YPos,
		float TubeDiamCm);

	void BuildJapaneseNeonWindowSign();

	void ApplyMaterials();
	void AssignMaterialOrFallback(
		UStaticMeshComponent* Component,
		UMaterialInterface* Assigned,
		const FLinearColor& FallbackColor,
		float FallbackRoughness,
		float FallbackMetallic,
		const FLinearColor& FallbackEmissive = FLinearColor::Black);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> BenchRoot;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackBaseMaterial;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BenchSurfaceParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ESDMatParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ESDTrimParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> MetalParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BackdropParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ChassisDarkParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HazardParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> EvaConsoleParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> AmberParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> RedParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> TealParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> WindowGlassParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CeilingLightParts;

	static constexpr float MatWidthX = 60.0f;
	static constexpr float MatDepthY = 40.0f;
	static constexpr float MatThicknessZ = 0.3f;

	static constexpr float TableWidthX = 160.0f;
	static constexpr float TableDepthY = 90.0f;
	static constexpr float TableThicknessZ = 4.5f;
};
