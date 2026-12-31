// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Circuit/CircuitTypes.h"
#include "DesolderToolsActor.generated.h"

class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UAudioComponent;
class USoundWaveProcedural;

/**
 * Six interactive 3D electronics rework tools arranged around the ESD workbench:
 *   [3] Soldering Iron       — precision heated tip with cord & thermal glow
 *   [4] Hot Air Gun          — reflow blower with nozzle presets & PCB thermal ring
 *   [5] Desoldering Pump     — spring-loaded solder sucker with snap plunger animation
 *   [6] Copper Desoldering Wick — rosin-braid spool + companion iron chisel
 *   [7] Flux Syringe         — amber rosin flux dispenser with animated plunger
 *   [8] Precision ESD Tweezers — matte-black twin-blade extractor with pinch animation
 *
 * Includes pooled rising flux/solder smoke puffs and synthesized procedural audio.
 */
UCLASS(Blueprintable)
class CIRCUITSCRAPER_API ADesolderToolsActor : public AActor
{
	GENERATED_BODY()

public:
	ADesolderToolsActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void SetActiveToolMode(EWorkbenchToolMode Mode);

	UFUNCTION(BlueprintPure, Category = "Rework")
	EWorkbenchToolMode GetActiveToolMode() const { return ActiveToolMode; }

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void SetTargetWorld(const FVector& WorldPos, bool bOnBoard, bool bActionActive, bool bEmitSmoke, bool bAbsorbingSolder);

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void SetTargetClearanceHeight(float ClearanceCm);

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void CycleHeatPreset();

	UFUNCTION(BlueprintPure, Category = "Rework")
	EReworkHeatPreset GetHeatPreset() const { return HeatPreset; }

	UFUNCTION(BlueprintPure, Category = "Rework")
	float GetIronTargetTempC() const;

	UFUNCTION(BlueprintPure, Category = "Rework")
	float GetCurrentIronTipTempC() const { return CurrentIronTipTempC; }

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void ApplyIronTipHeatDraw(float DrawC);

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void SetIronTipWetness(float Wetness01);

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void SetFeedingSolderWire(bool bFeeding);

	UFUNCTION(BlueprintPure, Category = "Rework")
	float GetHotAirTargetTempC() const;

	UFUNCTION(BlueprintPure, Category = "Rework")
	float GetHotAirNozzleRadiusCm() const;

	UFUNCTION(BlueprintPure, Category = "Rework")
	FString GetActivePresetLabel(EWorkbenchToolMode Mode) const;

	UFUNCTION(BlueprintPure, Category = "Rework")
	bool IsPumpCocked() const { return bPumpCocked; }

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void CockPump();

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void NotifyPumpFired(bool bSuccess);

	UFUNCTION(BlueprintPure, Category = "Rework")
	float GetWickSaturation() const { return WickSaturation; }

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void AddWickSaturation(float Delta);

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void AdvanceFreshWick();

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void NotifyFluxDispensed();

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void NotifyTweezersAction(bool bExtracted);

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void SetTweezersPhysicsState(bool bClamped, float ClampWidthCm, float Tension01, bool bCarrying);

	UFUNCTION(BlueprintPure, Category = "Rework")
	FVector GetTweezerTipWorldLocation() const;

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void NotifyPadRipped();

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void NotifyCapillarySnap();

	UFUNCTION(BlueprintCallable, Category = "Rework")
	void NotifyBenchDropClink();

	// --- Materials ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ChassisDarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> MetalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> AmberAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> RedAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> TealAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> CopperMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> SmokeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> SolderDropletMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ToolReticleMaterial;

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* AddPart(
		USceneComponent* Parent,
		FName PartName,
		UStaticMesh* Mesh,
		const FVector& RelLoc,
		const FVector& SizeCm,
		const FRotator& RelRot = FRotator::ZeroRotator,
		bool bCastShadow = true);

	void ApplyMaterials();
	void AssignMatOrFallback(
		UStaticMeshComponent* Comp,
		UMaterialInterface* Assigned,
		const FLinearColor& Color,
		float Roughness,
		float Metallic,
		const FLinearColor& Emissive = FLinearColor::Black);
	void UpdateWireArc(TArray<TObjectPtr<UStaticMeshComponent>>& Segments, const FVector& StartWorld, const FVector& EndWorld, float BowSide, float ArchZ);
	void InitializeSmokePool();
	void ResetSmokePuff(int32 Index, const FVector& OriginWorld, bool bStaggerAge);
	void TickSmoke(float DeltaTime, const FVector& EmitOriginWorld);
	void InitializeProceduralAudio();
	void UpdateLoopAudio();
	void PlayOneShotPCM(const TArray<uint8>& Buffer);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> ToolsRoot;

	// Tool 3: Soldering Iron
	UPROPERTY(VisibleAnywhere, Category = "Components|Iron")
	TObjectPtr<USceneComponent> IronRoot;
	UPROPERTY(VisibleAnywhere, Category = "Components|Iron")
	TObjectPtr<UStaticMeshComponent> IronHandleMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Iron")
	TObjectPtr<UStaticMeshComponent> IronCollarMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Iron")
	TObjectPtr<UStaticMeshComponent> IronBarrelMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Iron")
	TObjectPtr<UStaticMeshComponent> IronTipMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Iron")
	TObjectPtr<UStaticMeshComponent> IronTipBeadMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Iron")
	TObjectPtr<UStaticMeshComponent> SolderWireFeedMesh;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> IronCordSegments;

	// Tool 4: Hot Air Gun
	UPROPERTY(VisibleAnywhere, Category = "Components|HotAir")
	TObjectPtr<USceneComponent> HotAirRoot;
	UPROPERTY(VisibleAnywhere, Category = "Components|HotAir")
	TObjectPtr<UStaticMeshComponent> HotAirBodyMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|HotAir")
	TObjectPtr<UStaticMeshComponent> HotAirGripRingMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|HotAir")
	TObjectPtr<UStaticMeshComponent> HotAirNozzleMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|HotAir")
	TObjectPtr<UStaticMeshComponent> HotAirHeaterCoreMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|HotAir")
	TObjectPtr<UStaticMeshComponent> HotAirFootprintRing;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HotAirHoseSegments;

	// Tool 5: Desoldering Pump
	UPROPERTY(VisibleAnywhere, Category = "Components|Pump")
	TObjectPtr<USceneComponent> PumpRoot;
	UPROPERTY(VisibleAnywhere, Category = "Components|Pump")
	TObjectPtr<UStaticMeshComponent> PumpBarrelMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Pump")
	TObjectPtr<UStaticMeshComponent> PumpNozzleMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Pump")
	TObjectPtr<UStaticMeshComponent> PumpPlungerMesh;

	// Tool 6: Copper Desoldering Wick
	UPROPERTY(VisibleAnywhere, Category = "Components|Wick")
	TObjectPtr<USceneComponent> WickRoot;
	UPROPERTY(VisibleAnywhere, Category = "Components|Wick")
	TObjectPtr<UStaticMeshComponent> WickSpoolMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Wick")
	TObjectPtr<UStaticMeshComponent> WickRibbonMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Wick")
	TObjectPtr<UStaticMeshComponent> WickTipMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Wick")
	TObjectPtr<UStaticMeshComponent> WickIronAssistMesh;

	// Tool 7: Flux Syringe
	UPROPERTY(VisibleAnywhere, Category = "Components|Flux")
	TObjectPtr<USceneComponent> FluxRoot;
	UPROPERTY(VisibleAnywhere, Category = "Components|Flux")
	TObjectPtr<UStaticMeshComponent> FluxBarrelMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Flux")
	TObjectPtr<UStaticMeshComponent> FluxPlungerMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Flux")
	TObjectPtr<UStaticMeshComponent> FluxNeedleMesh;
	UPROPERTY(VisibleAnywhere, Category = "Components|Flux")
	TObjectPtr<UStaticMeshComponent> FluxDropMesh;

	// Tool 8: Precision ESD Tweezers
	UPROPERTY(VisibleAnywhere, Category = "Components|Tweezers")
	TObjectPtr<USceneComponent> TweezersRoot;
	UPROPERTY(VisibleAnywhere, Category = "Components|Tweezers")
	TObjectPtr<UStaticMeshComponent> TweezerArmL;
	UPROPERTY(VisibleAnywhere, Category = "Components|Tweezers")
	TObjectPtr<UStaticMeshComponent> TweezerArmR;

	// Dynamic MIDs
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> IronTipMID;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HotAirCoreMID;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HotAirRingMID;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WickTipMID;

	// Procedural smoke pool
	struct FToolSmokePuff
	{
		TObjectPtr<UStaticMeshComponent> Mesh = nullptr;
		TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;
		float Age = 0.0f;
		float Lifetime = 1.6f;
		FVector OriginWorld = FVector::ZeroVector;
		FVector VelWorld = FVector::ZeroVector;
		float DriftPhase = 0.0f;
		float MaxScale = 0.02f;
		bool bActive = false;
	};
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SmokeMeshPool;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SmokeMIDPool;
	TArray<FToolSmokePuff> SmokeStates;
	bool bSmokePoolInitialized = false;

	// Procedural Audio
	UPROPERTY(VisibleAnywhere, Category = "Components|Audio")
	TObjectPtr<UAudioComponent> SizzleAudioComp;
	UPROPERTY(VisibleAnywhere, Category = "Components|Audio")
	TObjectPtr<UAudioComponent> AirflowAudioComp;
	UPROPERTY(VisibleAnywhere, Category = "Components|Audio")
	TObjectPtr<UAudioComponent> OneShotAudioComp;
	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> SizzleWave;
	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> AirflowWave;
	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> OneShotWave;

	TArray<uint8> SizzlePCM;
	TArray<uint8> AirflowPCM;
	TArray<uint8> PumpThwackPCM;
	TArray<uint8> PumpCockPCM;
	TArray<uint8> FluxClickPCM;
	TArray<uint8> ExtractChimePCM;
	TArray<uint8> SolidRattlePCM;
	TArray<uint8> PadRipPCM;
	TArray<uint8> SolderPopPCM;
	TArray<uint8> BenchClinkPCM;
	bool bAudioInitialized = false;

	// Meshes
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> ConeMesh;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PlaneMesh;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackBaseMaterial;

	// Runtime state
	EWorkbenchToolMode ActiveToolMode = EWorkbenchToolMode::Inspect;
	EReworkHeatPreset HeatPreset = EReworkHeatPreset::Medium;
	FVector TargetWorldPos = FVector(2.0f, 2.5f, 0.35f);
	float TargetClearanceHeightCm = 0.0f;
	bool bTargetOnBoard = false;
	bool bActionActive = false;
	bool bEmitSmoke = false;
	bool bAbsorbingSolder = false;

	float CurrentIronTipTempC = 350.0f;
	float IronTipSolderLoad = 0.0f;
	bool bFeedingSolderWire = false;

	bool bPumpCocked = true;
	float PumpPlungerPos01 = 0.0f;
	float PumpRecoilAnim = 0.0f;
	float PumpPlungerAnim = 0.0f;

	float WickSaturation = 0.0f;
	float FluxPlungerAnim = 0.0f;

	bool bTweezersClamped = false;
	bool bTweezersCarrying = false;
	float TweezerClampWidthCm = 0.40f;
	float TweezerTension01 = 0.0f;
	float TweezerPinchAnim = 0.0f;
	float TweezerRattleAnim = 0.0f;
	float SmokeSpawnTimer = 0.0f;
	float VFXElapsedTime = 0.0f;

	static constexpr int32 NumCordSegments = 6;
	static constexpr int32 NumSmokePuffs = 10;
};
