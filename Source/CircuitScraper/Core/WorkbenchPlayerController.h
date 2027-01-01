// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Circuit/CircuitTypes.h"
#include "WorkbenchPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class AWorkbenchCameraPawn;
class AWorkbenchBenchActor;
class AMotherboardActor;
class AMultimeterActor;
class ADesolderToolsActor;
struct FInputActionValue;

/**
 * Enhanced Input player controller for the electronics repair bench.
 * Supports smooth camera orbit/pan/zoom and first-person walking, [1] Inspect mode,
 * and [2] Multimeter probing mode with live readings, dial cycling, and COM probe placement.
 */
UCLASS()
class CIRCUITSCRAPER_API AWorkbenchPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AWorkbenchPlayerController();

	virtual void PlayerTick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Workbench|Lighting")
	void SetSceneBrightness(float Normalized01);

	UFUNCTION(BlueprintPure, Category = "Workbench|Lighting")
	float GetSceneBrightness() const { return SceneBrightness; }

	UFUNCTION(BlueprintPure, Category = "Workbench|Lighting")
	float GetSceneExposureBias() const;

	UFUNCTION(BlueprintCallable, Category = "Workbench|Lighting")
	void ToggleBrightnessDrawer();

	AWorkbenchBenchActor* GetWorkbench() const;
	void SaveWorkspaceSettings() const;

	UFUNCTION(BlueprintCallable, Category = "Workbench|Multimeter")
	void SetMultimeterMode(EMultimeterMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Workbench|Multimeter")
	void StepMultimeterMode(int32 Delta, bool bWrap = false);

	UFUNCTION(BlueprintCallable, Category = "Workbench|Multimeter")
	void ToggleBoardPower();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Multimeter")
	void ClipComProbeToGround();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Multimeter")
	void SwapMultimeterActiveLead();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Multimeter")
	void SelectMultimeterLead(EMultimeterActiveLead Lead);

	UFUNCTION(BlueprintPure, Category = "Workbench")
	AMotherboardActor* GetMotherboard() const;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	AMultimeterActor* GetMultimeter() const;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	ADesolderToolsActor* GetDesolderTools() const;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	EWorkbenchToolMode GetActiveToolMode() const { return ActiveToolMode; }

	UFUNCTION(BlueprintPure, Category = "Workbench|Rework")
	bool IsReworkToolActive() const;

	bool IsSolderFeedRequested() const;

	UFUNCTION(BlueprintPure, Category = "Workbench|Rework")
	FComponentDesolderSummary GetTargetDesolderSummary() const;

	UFUNCTION(BlueprintPure, Category = "Workbench|Rework")
	int32 GetHoveredPadIndex() const { return HoveredPadIndex; }

	UFUNCTION(BlueprintPure, Category = "Workbench|Rework")
	const FString& GetReworkFeedbackText() const { return ReworkFeedbackText; }

	UFUNCTION(BlueprintCallable, Category = "Workbench|Rework")
	bool ReinstallRemovedComponent(FName Designator);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void SetToolMode(EWorkbenchToolMode NewMode);

	UFUNCTION(BlueprintPure, Category = "Workbench")
	const FBoardInspectionInfo& GetHoveredInspectionInfo() const { return HoveredInfo; }

	UFUNCTION(BlueprintPure, Category = "Workbench")
	const FBoardInspectionInfo& GetSelectedInspectionInfo() const { return SelectedInfo; }

	UFUNCTION(BlueprintPure, Category = "Workbench")
	bool IsHoldingAnyProbe(EMultimeterActiveLead& OutHeldLead) const;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	bool IsHoveringProbe(EMultimeterActiveLead& OutHoveredLead) const;

	UFUNCTION(BlueprintPure, Category = "Workbench")
	bool IsAdjustingProbeAngle() const { return bIsAdjustingProbeAngle; }

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void PickUpProbe(EMultimeterActiveLead Lead);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	bool SwitchMotherboard(EMotherboardProfile NewProfile);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void CycleMotherboard(int32 Delta = 1);

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	void ToggleBoardNavDrawer();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Problems")
	void ToggleProblemsDrawer();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Problems")
	FBoardProblem GenerateRandomProblem(EProblemDifficultyFilter DifficultyFilter = EProblemDifficultyFilter::Any);

	UFUNCTION(BlueprintCallable, Category = "Workbench|Problems")
	bool SubmitSelectedDiagnosis();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Problems")
	bool RepairActiveProblem();

	UFUNCTION(BlueprintCallable, Category = "Workbench")
	bool ResetBoardToWorkingCondition();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Problems")
	void ToggleProblemSolution();

	UFUNCTION(BlueprintCallable, Category = "Workbench|Problems")
	void FocusActiveFault();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	float ProbeAngleDragSensitivity = 0.0045f;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> WorkbenchMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> WalkMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_OrbitHold;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_PanHold;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Zoom;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_PanKeyboard;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_OrbitKeyboard;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ResetCamera;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ResetBoard;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_TopDownView;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_RoomView;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Settings;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_InspectClick;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_FocusSelected;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_TogglePower;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolInspect;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolMultimeter;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolSolderIron;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolHotAir;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolDesolderPump;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolDesolderWick;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolFlux;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToolTweezers;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_NextTool;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_CycleMeterMode;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ClipGround;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_PlaceComProbe;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_SwapLead;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_FlipBoard;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToggleBoardNav;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_PrevMotherboard;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_NextMotherboard;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_ToggleProblemsNav;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_GenerateRandomProblem;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FWorkbenchControlsTest;
#endif
	void EnsureDefaultInputAssets();
	void ActivateTool(EWorkbenchToolMode NewMode, bool bAutoClipBlackToGround);
	AWorkbenchCameraPawn* GetWorkbenchPawn() const;

	void OnOrbitStarted();
	void OnOrbitEnded();
	void OnPanStarted();
	void OnPanEnded();
	void OnZoom(const FInputActionValue& Value);
	void OnPanKeyboard(const FInputActionValue& Value);
	void OnOrbitKeyboard(const FInputActionValue& Value);
	void OnResetCamera();
	void OnResetBoard();
	void OnTopDownView();
	void OnRoomView();
	void SetWalkInput(bool bWalking);
	void SetPointerMode(bool bFreeLook);
	EWorkbenchToolMode PreviousBenchTool = EWorkbenchToolMode::Inspect;
	void OnInspectClick();
	void OnInspectClickReleased();
	void OnFocusSelected();
	void OnTogglePower();
	void OnSelectToolInspect();
	void OnSelectToolMultimeter();
	void OnSelectToolSolderIron();
	void OnSelectToolHotAir();
	void OnSelectToolDesolderPump();
	void OnSelectToolDesolderWick();
	void OnSelectToolFlux();
	void OnSelectToolTweezers();
	void OnNextTool();
	void OnCycleMeterMode();
	void OnClipGround();
	void OnPlaceComProbe();
	void OnSwapLead();
	void OnFlipBoard();
	void OnToggleBoardNav();
	void OnPrevMotherboard();
	void OnNextMotherboard();
	void OnToggleProblemsNav();
	void OnGenerateRandomProblem();

	void RefreshLastMousePosition();
	bool TraceUnderCursorComplex(FHitResult& OutHit) const;
	bool TraceClickableProbe(EMultimeterActiveLead& OutLead, float MaxWorldDist) const;
	bool GetCursorPlaneFallback(FVector& OutWorldPoint) const;
	void UpdateHoverAndProbing();

	bool bIsOrbiting = false;
	bool bIsPanning = false;
	bool bIsAdjustingProbeAngle = false;
	bool bHasValidLastMouse = false;
	FVector2D LastMousePosition = FVector2D::ZeroVector;

	bool bHoveringProbe = false;
	EMultimeterActiveLead HoveredProbeLead = EMultimeterActiveLead::Red;

	EWorkbenchToolMode ActiveToolMode = EWorkbenchToolMode::Inspect;
	bool bIsPrimaryActionHeld = false;
	float TweezerPressDuration = 0.0f;
	ETweezerGrabPhase PrevTweezerPhase = ETweezerGrabPhase::Idle;
	int32 HoveredPadIndex = INDEX_NONE;
	FName HoveredReworkComp = NAME_None;
	FString ReworkFeedbackText;
	float ReworkFeedbackTimer = 0.0f;
	bool bRedProbeLocked = false;
	bool bBlackProbeLocked = true;
	bool bWasShiftMovingBlack = false;
	FVector LastCursorWorldPoint = FVector(2.0f, 2.5f, 0.35f);
	bool bHasCursorWorldPoint = false;

	FBoardInspectionInfo HoveredInfo;
	FBoardInspectionInfo SelectedInfo;

	float SceneBrightness = 1.0f;

	UPROPERTY(Transient)
	mutable TWeakObjectPtr<AWorkbenchBenchActor> CachedWorkbench;

	UPROPERTY(Transient)
	mutable TWeakObjectPtr<AMotherboardActor> CachedMotherboard;

	UPROPERTY(Transient)
	mutable TWeakObjectPtr<AMultimeterActor> CachedMultimeter;

	UPROPERTY(Transient)
	mutable TWeakObjectPtr<ADesolderToolsActor> CachedDesolderTools;
};
