// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkbenchDeskLampActor.generated.h"

class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class USpotLightComponent;
class UPointLightComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Articulated repair desk lamp with warm key spotlight, subtle shade bounce glow,
 * and an emissive bulb that can be toggled on/off at runtime.
 * Designed to be placed at (-44, -22, -0.3) so its head aims toward the ESD mat center (0, 0, 0).
 */
UCLASS(Blueprintable)
class CIRCUITSCRAPER_API AWorkbenchDeskLampActor : public AActor
{
	GENERATED_BODY()

public:
	AWorkbenchDeskLampActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintCallable, Category = "Desk Lamp")
	void SetLampEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Desk Lamp")
	void ToggleLamp();

	UFUNCTION(BlueprintPure, Category = "Desk Lamp")
	bool IsLampEnabled() const { return bLampEnabled; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Desk Lamp")
	bool bLampEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Desk Lamp", meta = (ClampMin = "0.0", ClampMax = "10000.0"))
	float DefaultLumens = 42.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Desk Lamp", meta = (ClampMin = "1500.0", ClampMax = "10000.0"))
	float LampTemperatureK = 4600.0f;

	/** Local target point aimed at by the shade and spotlight. Default aims at motherboard center (2.0, 2.5, 0.37) from (-42, -20, -0.3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Desk Lamp")
	FVector LocalAimTarget = FVector(44.0f, 22.5f, 0.37f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> LampBodyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> AccentMetalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> BulbMaterial;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpotLightComponent> KeySpotLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> ShadeGlowLight;

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* CreateLampPart(FName PartName, UStaticMesh* Mesh);
	void PlaceCylinderSegment(UStaticMeshComponent* Mesh, const FVector& Start, const FVector& End, float DiameterCm);
	void UpdateAimAndLights();
	void ApplyMaterials();
	void AssignMaterialOrFallback(UStaticMeshComponent* Component, UMaterialInterface* Assigned, const FLinearColor& FallbackColor, float Roughness, float Metallic);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> LampRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> LampHeadPivot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BulbMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ShadeMesh;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> AccentParts;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackBaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BulbMID;

	FVector WristPosition = FVector(26.0f, 12.0f, 42.0f);
};
