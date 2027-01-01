// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkbenchBenchActor.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;

UENUM(BlueprintType)
enum class EWorkbenchWorkspace : uint8
{
	Lviv,
	Tokyo
};

/**
 * Shared electronics workbench surrounded by a switchable, walkable room.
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

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void SetWorkspace(EWorkbenchWorkspace Workspace);

	EWorkbenchWorkspace GetWorkspace() const { return ActiveWorkspace; }

	// The board, tools and inspection pivot share a fixed origin at the work mat.
	static FVector RoomOffset(EWorkbenchWorkspace Workspace)
	{
		return Workspace == EWorkbenchWorkspace::Lviv ? FVector(86, 90, 0) : FVector::ZeroVector;
	}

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
	TObjectPtr<UMaterialInterface> CeilingDiffuserMaterial;

protected:
	virtual void BeginPlay() override;

private:
	void BuildTokyoRoom();
	void BuildLvivRoom();

	EWorkbenchWorkspace ActiveWorkspace = EWorkbenchWorkspace::Lviv;

	// Null while constructing parts shared between workspaces.
	TArray<TObjectPtr<USceneComponent>>* BuildingRoom = nullptr;

	// These lists index native subobjects. A saved map can contain obsolete entries
	// after a room redesign, so keep the lists built by the current constructor.
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> TokyoParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> LvivParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> RoomBlockers;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> ApartmentDesktop;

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

	void BuildJapaneseNeonSign(float SignY);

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

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BenchSurfaceParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ESDMatParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ESDTrimParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> MetalParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BackdropParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ChassisDarkParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> HazardParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> EvaConsoleParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> AmberParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> RedParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> TealParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> CeilingLightParts;

	static constexpr float MatWidthX = 60.0f;
	static constexpr float MatDepthY = 40.0f;
	static constexpr float MatThicknessZ = 0.3f;

	static constexpr float TableWidthX = 160.0f;
	static constexpr float TableDepthY = 90.0f;
	static constexpr float TableThicknessZ = 4.5f;
};
