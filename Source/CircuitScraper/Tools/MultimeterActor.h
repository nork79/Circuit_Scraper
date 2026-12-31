// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Circuit/CircuitTypes.h"
#include "MultimeterActor.generated.h"

class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTextRenderComponent;
class UAudioComponent;
class USoundWaveProcedural;
class AMotherboardActor;

/**
 * Photorealistic Blender-authored NERV-DMM 87V digital multimeter with textured faceplate,
 * live 3D LCD readout, rotating range dial, contoured Red & Black probes,
 * flexible multi-segment lead wires, active-lead swapping (Red/Black),
 * diagnostic checklist tracking, and synthesized 2400 Hz continuity beep.
 */
UCLASS(Blueprintable)
class CIRCUITSCRAPER_API AMultimeterActor : public AActor
{
	GENERATED_BODY()

public:
	AMultimeterActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void SetToolActive(bool bActive, AMotherboardActor* Board, bool bAutoClipBlackToGround = true);

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void SetMultimeterMode(EMultimeterMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void CycleMultimeterMode();

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void SetActiveLead(EMultimeterActiveLead Lead);

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void SwapActiveLead();

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	EMultimeterActiveLead GetActiveLead() const { return ActiveLead; }

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void SetBlackProbeTarget(FName NetName, FName Designator, const FVector& WorldPos, bool bInContact = true, EProbeContactKind ContactKind = EProbeContactKind::ComponentPin, const FString& SurfaceLabel = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void SetRedProbeTarget(FName NetName, FName Designator, const FVector& WorldPos, bool bInContact = true, EProbeContactKind ContactKind = EProbeContactKind::ComponentPin, const FString& SurfaceLabel = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	bool ClipBlackProbeToGround(AMotherboardActor* Board);

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void ResetForBoardSwitch(AMotherboardActor* NewBoard);

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	FMultimeterReading EvaluateMeasurement(AMotherboardActor* Board);

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	const FMultimeterReading& GetCurrentReading() const { return CurrentReading; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	const FDiagnosticChecklist& GetChecklist() const { return Checklist; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	EMultimeterMode GetMultimeterMode() const { return CurrentMode; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	bool IsBlackProbePlaced() const { return bBlackProbePlaced; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	bool IsRedProbePlaced() const { return bRedProbePlaced; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	FVector GetRedProbeWorldLocation() const { return RedTargetWorldPos; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	FVector GetBlackProbeWorldLocation() const { return BlackTargetWorldPos; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	bool IsToolActive() const { return bIsToolActive; }

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	FString GetModeDisplayString() const;

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void ReturnProbeToRest(EMultimeterActiveLead Lead);

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void AdjustProbeAngleWorldDelta(EMultimeterActiveLead Lead, const FVector2D& DeltaLeanXY);

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void ResetProbeAngle(EMultimeterActiveLead Lead);

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	FVector GetProbeUpDirection(EMultimeterActiveLead Lead) const;

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	float GetProbeTiltDegrees(EMultimeterActiveLead Lead) const;

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	bool IsProbeInContact(EMultimeterActiveLead Lead) const;

	UFUNCTION(BlueprintCallable, Category = "Multimeter")
	void SetHoveredProbe(bool bHovered, EMultimeterActiveLead Lead);

	UFUNCTION(BlueprintPure, Category = "Multimeter")
	bool HitTestProbeRay(const FVector& RayOrigin, const FVector& RayDir, float MaxDistance, bool bIgnoreHeldLead, EMultimeterActiveLead HeldLead, EMultimeterActiveLead& OutHitLead) const;

	// --- Blender StaticMesh slots ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshDMMBody;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshDMMDial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshProbeHandle;

	// --- Materials ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> FaceplateMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ChassisDarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> MetalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> AmberAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> RedRubberMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> BlackRubberMaterial;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateWireArc(TArray<TObjectPtr<UStaticMeshComponent>>& Segments, const FVector& StartWorld, const FVector& EndWorld, float BowSide);
	void InitializeContinuityBeep();
	void UpdateBeepAudio();
	void UpdateLCDVisuals();
	void ApplyMeshesAndMaterials();
	void SetRestProbePoses();
	void AssignMatOrFallback(UStaticMeshComponent* Comp, int32 Slot, UMaterialInterface* Assigned, const FLinearColor& Color, float Roughness, float Metallic, const FLinearColor& Emissive = FLinearColor::Black);
	FVector ComputeProbeUpDir(EMultimeterActiveLead Lead, bool bRedActiveMove, bool bBlkActiveMove) const;
	static FVector LeanXYToUpDir(const FVector2D& LeanXY);
	static FVector2D ClampLeanXY(const FVector2D& LeanXY);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> MeterRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> MeterTiltPivot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeterBodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DialMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> LCDValueText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> LCDModeText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RedProbeRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RedProbeMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> BlackProbeRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BlackProbeMesh;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> RedWireSegments;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BlackWireSegments;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UAudioComponent> BeepAudioComponent;

	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> BeepSoundWave;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> FallbackCube;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> FallbackCylinder;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackBaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RedProbeRubberMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BlackProbeRubberMID;

	bool bLastRedHovered = false;
	bool bLastBlackHovered = false;

	UPROPERTY(VisibleAnywhere, Category = "Multimeter")
	EMultimeterMode CurrentMode = EMultimeterMode::DCVolts;

	UPROPERTY(VisibleAnywhere, Category = "Multimeter")
	EMultimeterActiveLead ActiveLead = EMultimeterActiveLead::Red;

	UPROPERTY(VisibleAnywhere, Category = "Multimeter")
	FMultimeterReading CurrentReading;

	UPROPERTY(VisibleAnywhere, Category = "Multimeter")
	FDiagnosticChecklist Checklist;

	bool bIsToolActive = false;
	bool bBlackProbePlaced = false;
	bool bBlackProbeInContact = false;
	bool bHasBlackWorldTarget = false;
	bool bRedProbePlaced = false;
	bool bRedProbeInContact = false;
	bool bHasRedWorldTarget = false;

	FName BlackNetName = NAME_None;
	FName BlackDesignator = NAME_None;
	FVector BlackTargetWorldPos = FVector::ZeroVector;
	EProbeContactKind BlackContactKind = EProbeContactKind::None;
	FString BlackSurfaceLabel;

	FName RedNetName = NAME_None;
	FName RedDesignator = NAME_None;
	FVector RedTargetWorldPos = FVector::ZeroVector;
	EProbeContactKind RedContactKind = EProbeContactKind::None;
	FString RedSurfaceLabel;

	float CurrentDialYaw = 145.0f;
	TArray<uint8> BeepPCMBuffer;
	TWeakObjectPtr<AMotherboardActor> CachedBoard;

	FVector2D RedProbeLeanXY = FVector2D::ZeroVector;
	FVector2D BlackProbeLeanXY = FVector2D::ZeroVector;
	bool bRedCustomAngle = false;
	bool bBlackCustomAngle = false;

	static constexpr int32 NumWireSegments = 6;
	static constexpr float MaxProbeTiltDeg = 78.0f;
};
