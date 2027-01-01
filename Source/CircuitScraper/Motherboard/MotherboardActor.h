// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Circuit/CircuitTypes.h"
#include "MotherboardActor.generated.h"

class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPrimitiveComponent;
class UPointLightComponent;
class UMaterialInterface;
class UCircuitGraphComponent;

USTRUCT()
struct FNESPadRecord
{
	GENERATED_BODY()

	FName CompRef = NAME_None;
	FName PinName = NAME_None;
	FName NetName = NAME_None;
	FVector LocalPos = FVector::ZeroVector;
	float HalfW = 0.10f;
	float HalfH = 0.10f;
	float DrillHalfW = 0.0f;
	float DrillHalfH = 0.0f;
	float PadYawDeg = 0.0f;
	bool bIsRectPad = false;
	bool bHasPlatedThroughHole = false;
	bool bIsVia = false;
	bool bTopSideOnly = false;
	bool bBottomSideOnly = false;

	bool IsAccessibleFrom(bool bBottom) const { return bBottom ? !bTopSideOnly : !bBottomSideOnly; }
};

USTRUCT()
struct FNESTraceRecord
{
	GENERATED_BODY()

	FVector2D Start2D = FVector2D::ZeroVector;
	FVector2D End2D = FVector2D::ZeroVector;
	float HalfWidth = 0.02f;
	FName NetName = NAME_None;
	float MinX = 0.0f;
	float MaxX = 0.0f;
	float MinY = 0.0f;
	float MaxY = 0.0f;
};

/**
 * Complete, authentic Nintendo Entertainment System (NES-001 / OpenTendo NES-CPU-07/11)
 * motherboard reconstructed directly from Content/Data/NES_CPU_07.json:
 *   - 99 real physical components (RP2A03 CPU, RP2C02 PPU, WRAM/VRAM, 74xx logic, CIC,
 *     R1..R19 real 4-band color-coded resistors, C1..C46 caps, D1..D2, DA1..DA4, RA1..RA2,
 *     FC1..FC2, Q1..Q3, X1/X2, P1..P6 including Alps RF/7805 shield box).
 *   - 607 individually probeable real pins/pads wired to a true MNA DC circuit solver.
 */
UCLASS(Blueprintable)
class CIRCUITSCRAPER_API AMotherboardActor : public AActor
{
	GENERATED_BODY()

public:
	AMotherboardActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	bool InspectPrimitive(UPrimitiveComponent* HitComp, FBoardInspectionInfo& OutInfo) const;

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	bool InspectBoardHit(UPrimitiveComponent* HitComp, const FVector& WorldImpactPoint, FBoardInspectionInfo& OutInfo) const;

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	bool ProbeBoardSurface(UPrimitiveComponent* HitComp, const FVector& WorldImpactPoint, int32 FaceIndex, FBoardInspectionInfo& OutInfo) const;

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	void SetHoveredPrimitive(UPrimitiveComponent* HitComp);

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	void SetHoveredLocation(const FVector& WorldPos, float RingDiameterCm = 1.4f);

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	void SetHoverRingState(const FVector& WorldPos, float RingDiameterCm, bool bConductive);

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	void SetBoardPowered(bool bPowered);

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	bool IsBoardPowered() const;

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	void UpdateBoardVisualState();

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Problems")
	FBoardProblem GenerateRandomProblem(EProblemDifficultyFilter DifficultyFilter = EProblemDifficultyFilter::Any, int32 Seed = 0);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Problems")
	bool RepairActiveProblem();

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	bool ResetBoardToWorkingCondition();

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Problems")
	bool SubmitProblemDiagnosis(FName GuessedDesignator);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Problems")
	void SetProblemSolutionRevealed(bool bRevealed);

	UFUNCTION(BlueprintPure, Category = "Motherboard|Problems")
	FBoardProblem GetActiveProblem() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Problems")
	bool GetActiveFaultWorldLocation(FVector& OutLocation) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	int32 GetInteractiveComponentCount() const { return InteractiveDesignators.Num(); }

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	int32 GetTotalProbeablePinCount() const { return ComponentPadCount; }

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	int32 GetTotalViaCount() const { return AllPads.Num() - ComponentPadCount; }

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	int32 GetTopTraceCount() const { return TopTraces.Num(); }

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	int32 GetBottomTraceCount() const { return BottomTraces.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	void ToggleFlipBoard();

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	void SetBoardFlipped(bool bFlipped, bool bInstant = false);

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	bool IsBoardFlipped() const { return bIsFlipped; }

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	float GetVisibleSurfaceWorldZ() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	int32 GetDenseSMDCount() const { return ComponentPadCount; }

	UFUNCTION(BlueprintCallable, Category = "Motherboard")
	bool SwitchMotherboard(EMotherboardProfile NewProfile);

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	EMotherboardProfile GetActiveBoardProfile() const { return ActiveBoardProfile; }

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	FMotherboardInfo GetActiveBoardInfo() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	static TArray<FMotherboardInfo> GetAvailableMotherboards();

	UFUNCTION(BlueprintPure, Category = "Motherboard")
	static FMotherboardInfo GetBoardInfoForProfile(EMotherboardProfile Profile);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard|Profile")
	EMotherboardProfile ActiveBoardProfile = EMotherboardProfile::NES_CPU_07;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard|Probing")
	bool bAllowProbingMaskedTraces = false;

	/** Accepts either component ref ("C1") or pin syntax ("P3.4", "R7.1", "U6.40"). */
	UFUNCTION(BlueprintPure, Category = "Motherboard")
	bool GetPadWorldLocation(FName Designator, FVector& OutLocation) const;

	// --- Desoldering & Component Removal API ---
	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	float GetSolderSolidusC() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	float GetSolderLiquidusC() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	bool CanRemoveComponent(FName Designator, FString& OutReason) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	FComponentDesolderSummary GetComponentDesolderSummary(FName Designator) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	bool GetPadSolderState(int32 PadIndex, FPadSolderState& OutState, FName& OutCompRef, FName& OutPinName) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	bool IsPadThroughHole(int32 PadIndex) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	bool IsPadLeadPresent(int32 PadIndex) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	float GetPadDrillRadiusCm(int32 PadIndex) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	bool GetPadVisualMetrics(int32 PadIndex, float& OutSolderAmount, float& OutHasLead, bool& bOutHasLeadInstanceVisible) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	int32 FindNearestPadIndexAtWorld(const FVector& WorldPos, float MaxRadiusCm = 0.65f, FName FilterComponent = NAME_None, bool bIncludeVias = true) const;

	static constexpr float IronRadiusCm = 0.15f;
	static constexpr float PumpRadiusCm = 0.18f;
	static constexpr float WickRadiusCm = 0.20f;
	static constexpr float FluxRadiusCm = 0.13f;
	FVector GetPadSurfacePoint(int32 PadIndex) const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	FName FindComponentAtWorld(const FVector& WorldPos, float MaxRadiusCm = 1.2f) const;

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool ApplySolderingIronHeat(const FVector& WorldPos, float TipTempC, float DeltaTime, FName& OutAffectedComp, int32& OutAffectedPadIndex);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool ApplySolderingIronHeatWithDroop(const FVector& WorldPos, float TipTempC, float DeltaTime, FName& OutAffectedComp, int32& OutAffectedPadIndex, float& OutTipHeatDrawC, float& OutPadMeltFraction);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool ApplySolderWireFeed(const FVector& WorldPos, float TipTempC, float DeltaTime, FName& OutAffectedComp, int32& OutAffectedPadIndex);

	// Use after iron contact when the caller already simulated tip heat draw.
	bool FeedSolderToHotPad(int32 PadIndex, float TipTempC, float DeltaTime);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	int32 ApplyHotAirHeat(const FVector& WorldPos, float AirTempC, float NozzleRadiusCm, float DeltaTime, FName& OutPrimaryComp);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool TriggerDesolderPump(const FVector& WorldPos, FName& OutAffectedComp, FString& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool ApplyDesolderWick(const FVector& WorldPos, float IronAssistTempC, float DeltaTime, FName& OutAffectedComp, bool& bOutAbsorbingSolder);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool ApplyDesolderWickPhysics(const FVector& WorldPos, float IronAssistTempC, float WickSaturation01, float DeltaTime, FName& OutAffectedComp, bool& bOutAbsorbingSolder, float& OutSolderAbsorbed);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	int32 ApplyFluxAtWorld(const FVector& WorldPos, float RadiusCm, FName& OutAffectedComp);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool TryExtractComponent(FName Designator, bool bForcePull, FString& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool BeginTweezerGrab(const FVector& WorldPos, bool bForcePull, FString& OutFeedback, FName HitComponent = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool UpdateTweezerGrab(const FVector& TweezerTipWorldPos, bool bHoldingTrigger, bool bForcePull, float DeltaTime, FString& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool ReleaseTweezerGrab(const FVector& TweezerTipWorldPos, FString& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	void RotateHeldComponent90();

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	bool IsHoldingComponentWithTweezers() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	FName GetHeldComponentDesignator() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	ETweezerGrabPhase GetTweezerGrabPhase() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	float GetTweezerPullTension() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	float GetHeldComponentGrabWidthCm() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	FVector GetHeldComponentClampWorldPos() const;

	UFUNCTION(BlueprintPure, Category = "Motherboard|Desolder")
	FName FindBenchDroppedComponentAtWorld(const FVector& WorldPos, float MaxRadiusCm = 1.6f) const;

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	bool ReinstallRemovedComponent(FName Designator);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	const TArray<FRemovedComponentRecord>& GetRemovedComponents() const { return RemovedComponents; }

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	void SetReworkOverlayTarget(FName CompRef, bool bShowOverlays, int32 FocusPadIndex = -1);

	UFUNCTION(BlueprintCallable, Category = "Motherboard|Desolder")
	void ResetAllDesolderStates();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	TObjectPtr<UCircuitGraphComponent> CircuitGraph;

	// --- 24 Blender-exported NES StaticMesh slots ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshNESPCB;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshDIP40;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshDIP24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshDIP20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshDIP16;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshDIP14;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshAxialResistor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshRadialCap;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshRadialCapBulged;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshCeramicDisc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshCeramicDiscP5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|Pads")
	TObjectPtr<UStaticMesh> MeshTHTPadCircle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|Pads")
	TObjectPtr<UStaticMesh> MeshTHTPadRect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|Pads")
	TObjectPtr<UStaticMesh> MeshTHTLead;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshTrimmerCap;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshAxialDiode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshSIP5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshSIP7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshSIP13;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshAxialInductor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshTransistorTO92;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshCrystalHC49;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshResonator3Pin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshCartEdge72;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshExpPort48;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshRFModule;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshJST7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshPwrRst5;

	// --- NES PBR Material slots ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> PCBMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> AxialResistorMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> DIPBodyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> SilverMetalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> GoldMetalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> CapHealthyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> CapFaultMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> CeramicDiscMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> DiodeGlassMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> SIPYellowMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> InductorGreenMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> RFBoxMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> HeaderWhiteMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ResonatorBlueMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> SlotPlasticMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> ScorchMarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> AccentAmberMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> LEDHealthyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
	TObjectPtr<UMaterialInterface> LEDFaultMaterial;

	// --- 25 Blender-exported ASUS ROG Z790 StaticMesh slots ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSPCB;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSLGA1700;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSVRMIOShroud;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSVRMTopHeatsink;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSPCHArmor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSM2Heatsink;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSDDR5Slot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSPCIeSafeSlot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSPCIex1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSATX24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSEPS8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSVRMChoke;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSDrMOS;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSSolidCap;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSSolidCapFault;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSICQFP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSICSOIC8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSSMDResistor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSSMDCap;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSSMDFuse;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSCMOSBattery;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSSATAPort;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSUSBHeader;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSCrystalSMD;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes|ASUS")
	TObjectPtr<UStaticMesh> MeshASUSTestPad;

	// --- ASUS ROG Z790 PBR Material slots ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSPCBMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSHeatsinkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSSolidCapMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSSolidCapFaultMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSICTopMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSChokeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSScorchMarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSROGAccentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSPolymerMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|ASUS")
	TObjectPtr<UMaterialInterface> ASUSCeramicTanMaterial;

	// --- Burn Damage & VFX Material slots ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> BurnScorchMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> BurnSmokeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> BurnSparkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> CharredComponentMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> SolderJointMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> ThroughHolePadMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> THTLeadMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> FluxPuddleMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> SolderDropletMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|VFX")
	TObjectPtr<UMaterialInterface> ToolReticleMaterial;

protected:
	virtual void BeginPlay() override;

private:
	void RebuildBoardFromJson();
	void EnsureASUSAssetsLoaded();
	void EnsureBurnVFXAssetsLoaded();
	void EnsureDesolderAssetsLoaded();
	void EnsureThroughHoleAssetsLoaded();
	void InitializeBurnVFXPools();
	void RestoreCharredComponent();
	void ResetSmokePuff(int32 Index, bool bStaggerAge);
	void SpawnSparkBurst(const FVector& BurnWorldPos);
	void TickBurnVFX(float DeltaTime);
	void InitializeDesolderVisualPools();
	void InitializePadPhysicalProperties();
	void GetThroughHoleLeadDimensions(FName CompRef, const FNESPadRecord& Pad, float& OutRxCm, float& OutRyCm, float& OutTopHeightCm, float& OutBottomHeightCm) const;
	float GetComponentLeadLiftCm(FName CompRef) const;
	void RebuildThroughHolePadVisuals();
	void SyncAllThroughHolePadVisuals(bool bForce = false);
	bool HasSolderOnAllPins(FName Ref) const;
	void ApplyPadThermalDelta(FPadSolderState& P, float DeltaTempEquiv, float SolidusC, float LiquidusC, float LatentSpanC);
	void SpawnVacuumDropletBurst(const FVector& PadWorldPos, const FVector& NozzleWorldPos, int32 Count);
	void ClearCapillaryBridges();
	void UpdateCapillaryBridges(FName Designator, float CurrentLiftCm);
	void TickDesolderSimulation(float DeltaTime);
	void UpdateDesolderOverlays();
	void RestoreAllRemovedComponentsSilent();
	float GetComponentThermalMass(FName Designator) const;
	bool IsThroughHoleComponent(FName Designator) const;
	void FinalizeComponentExtraction(FName Designator, bool bForcePull, const FString& MethodLabel, bool bDetachForCarry, FString& OutFeedback);
	void ClearDynamicComponents();
	UStaticMesh* GetMeshForCategory(const FString& Category, FName Ref) const;
	void ApplyResistorColorBands(UStaticMeshComponent* Comp, float Ohms);
	void AssignMatOrFallback(UStaticMeshComponent* Comp, int32 Slot, UMaterialInterface* Assigned, const FLinearColor& Color, float Roughness, float Metallic, const FLinearColor& Emissive = FLinearColor::Black);
	bool PopulatePinInfo(FName CompRef, const FVector& WorldImpactPoint, FBoardInspectionInfo& OutInfo) const;
	static bool IsUnconnectedNet(FName NetName);
	static int32 ResolveHitMaterialSlot(UPrimitiveComponent* HitComp, int32 FaceIndex);
	static float DistPointToSegmentSq2D(const FVector2D& P, const FVector2D& A, const FVector2D& B);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> BoardRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PCBSubstrateMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> THTPadCircleISM;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> THTPadRectISM;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> THTComponentLeadISM;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HoverRingMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StatusLEDMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> StatusLEDLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> C1ScorchMarkMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BurnScorchBottomMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BurnEmberCoreMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> BurnEmberLight;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BurnBlisterMeshes;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> FallbackCube;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> FallbackCylinder;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> FallbackSphere;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> FallbackPlane;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackBaseMaterial;

	struct FSmokePuffState
	{
		TObjectPtr<UStaticMeshComponent> Mesh = nullptr;
		TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;
		float Age = 0.0f;
		float Lifetime = 2.0f;
		FVector StartOffset = FVector::ZeroVector;
		FVector Velocity = FVector(0.0f, 0.0f, 5.0f);
		float DriftPhase = 0.0f;
		float MaxScale = 0.02f;
	};

	struct FSparkState
	{
		TObjectPtr<UStaticMeshComponent> Mesh = nullptr;
		TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;
		float Age = 0.0f;
		float Lifetime = 0.3f;
		FVector PosWorld = FVector::ZeroVector;
		FVector VelWorld = FVector::ZeroVector;
		bool bActive = false;
	};

	struct FOriginalComponentVisual
	{
		TObjectPtr<UStaticMesh> Mesh = nullptr;
		TArray<TObjectPtr<UMaterialInterface>> Materials;
	};

	TArray<FSmokePuffState> SmokePuffs;
	TArray<FSparkState> SparkPool;
	TMap<FName, FOriginalComponentVisual> OriginalComponentVisuals;
	FName CurrentlyCharredDesignator = NAME_None;
	FVector ActiveBurnLocalPos = FVector::ZeroVector;
	float ActiveBurnIntensity = 0.0f;
	float NextSparkBurstTimer = 1.2f;
	float SparkFlashBoost = 0.0f;
	float VFXElapsedTime = 0.0f;
	bool bVFXPoolsInitialized = false;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> StandoffMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DynamicPartMeshes;

	UPROPERTY()
	TMap<FName, TObjectPtr<UStaticMeshComponent>> NamedComponentMeshes;

	UPROPERTY()
	TMap<TObjectPtr<UPrimitiveComponent>, FBoardInspectionInfo> InteractiveLookup;

	// Component pins come first, followed by tinned vias. Both have solder
	// states, but only the pins belong in PadsByComponent for extraction.
	UPROPERTY()
	TArray<FNESPadRecord> AllPads;

	UPROPERTY()
	int32 ComponentPadCount = 0;

	UPROPERTY()
	TArray<FPadSolderState> PadSolderStates;

	UPROPERTY()
	TArray<FRemovedComponentRecord> RemovedComponents;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PadOverlayMeshes;

	struct FTHTPadVisualBinding
	{
		int32 TopPadInstanceIdx = INDEX_NONE;
		int32 BottomPadInstanceIdx = INDEX_NONE;
		bool bUsesRectPadISM = false;
		int32 TopLeadInstanceIdx = INDEX_NONE;
		int32 BottomLeadInstanceIdx = INDEX_NONE;
		float LeadRxCm = 0.025f;
		float LeadRyCm = 0.025f;
		float LeadTopHeightCm = 0.16f;
		float LeadBottomHeightCm = 0.11f;
		float LastSolderAmount = -1.0f;
		float LastMeltFraction = -1.0f;
		float LastOxidation = -1.0f;
		float LastLeadLiftCm = -1.0f;
		bool bLastHasLead = false;
		bool bLastPadLifted = false;
		bool bSyncedOnce = false;
	};
	TArray<FTHTPadVisualBinding> PadVisualBindings;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> PadOverlayMIDs;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> FluxOverlayMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FluxOverlayMIDs;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DropletMeshes;

	struct FSolderDropletAnim
	{
		TObjectPtr<UStaticMeshComponent> Mesh = nullptr;
		FVector StartWorld = FVector::ZeroVector;
		FVector EndWorld = FVector::ZeroVector;
		FVector VelWorld = FVector::ZeroVector;
		float Age = 0.0f;
		float Duration = 0.18f;
		float RadiusCm = 0.06f;
		bool bIsBridge = false;
		bool bActive = false;
	};
	TArray<FSolderDropletAnim> ActiveDroplets;

	struct FTweezerGrabState
	{
		ETweezerGrabPhase Phase = ETweezerGrabPhase::Idle;
		FName Designator = NAME_None;
		FVector GrabHalfExtent = FVector(0.35f, 0.35f, 0.35f);
		FVector StuckPivotLocal = FVector::ZeroVector;
		float PullTension01 = 0.0f;
		float CurrentLiftCm = 0.0f;
		float RequiredLiftCm = 0.35f;
		FVector CarryWorldPos = FVector::ZeroVector;
		FVector CarryVelWorld = FVector::ZeroVector;
		FRotator CarryWorldRot = FRotator::ZeroRotator;
		float CarryYawOffsetDeg = 0.0f;
		bool bFromBenchDrop = false;
	};
	FTweezerGrabState TweezerGrabState;

	struct FBenchDroppedComponent
	{
		FName Designator = NAME_None;
		FVector WorldPos = FVector::ZeroVector;
		FVector VelWorld = FVector::ZeroVector;
		FRotator WorldRot = FRotator::ZeroRotator;
		FVector AngVelDeg = FVector::ZeroVector;
		float HalfHeightCm = 0.25f;
		bool bSettled = false;
	};
	TArray<FBenchDroppedComponent> BenchDroppedComponents;

	TSet<FName> PendingSolderComponents;
	float DesolderElapsedTime = 0.0f;
	float PadOverlayRefreshAccum = 0.0f;

	struct FComponentMotionAnim
	{
		FName Designator = NAME_None;
		bool bExtracting = true;
		float Elapsed = 0.0f;
		float Duration = 0.38f;
		FVector StartRelLoc = FVector::ZeroVector;
		FRotator StartRelRot = FRotator::ZeroRotator;
	};

	TArray<FComponentMotionAnim> ActiveComponentAnims;
	TMap<FName, FVector> OriginalComponentRelLocations;
	TMap<FName, FRotator> OriginalComponentRelRotations;
	FName ActiveReworkHighlightComp = NAME_None;
	bool bShowReworkPadOverlays = false;
	int32 FocusedReworkPad = INDEX_NONE;
	bool bDesolderPoolsInitialized = false;

	UPROPERTY()
	TArray<FNESTraceRecord> TopTraces;

	UPROPERTY()
	TArray<FNESTraceRecord> BottomTraces;

	TMap<FName, FString> ComponentCategories;
	TMap<FName, TArray<int32>> PadsByComponent;
	TSet<FName> InteractiveDesignators;

	bool bIsFlipped = false;
	bool bHasBaseLocation = false;
	FVector BaseActorLocation = FVector::ZeroVector;
	float CurrentFlipRoll = 0.0f;
	float TargetFlipRoll = 0.0f;

	float PCBThicknessZ = 0.20f;
	float StandoffHeightZ = 0.15f;
	float PCBTopZ = 0.35f;
};
