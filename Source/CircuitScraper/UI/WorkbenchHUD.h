// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Circuit/CircuitTypes.h"
#include "UI/ReworkPanel.h"
#include "WorkbenchHUD.generated.h"

class AWorkbenchPlayerController;
class AMotherboardActor;
class AMultimeterActor;
enum class EWorkbenchWorkspace : uint8;
struct FSlateFontInfo;

/**
 * Workbench HUD displaying live rail diagnostics,
 * component inspection readout, clever animated left-side Board Bay
 * motherboard swap navigation (toggle button, slim quick-rail, slide-out drawer),
 * and workbench controls.
 */
UCLASS()
class CIRCUITSCRAPER_API AWorkbenchHUD : public AHUD
{
	GENERATED_BODY()

public:
	AWorkbenchHUD();
	virtual void DrawHUD() override;

	UFUNCTION(BlueprintCallable, Category = "HUD|BoardNav")
	void ToggleBoardNavDrawer();

	UFUNCTION(BlueprintCallable, Category = "HUD|BoardNav")
	void SetBoardNavDrawerOpen(bool bOpen);

	UFUNCTION(BlueprintPure, Category = "HUD|BoardNav")
	bool IsBoardNavDrawerOpen() const { return bBoardNavOpen; }

	UFUNCTION(BlueprintCallable, Category = "HUD|BoardNav")
	void NotifyBoardSwapped(const FMotherboardInfo& Info);

	UFUNCTION(BlueprintCallable, Category = "HUD|BoardNav")
	void NotifyBoardReset(const FMotherboardInfo& Info);

	UFUNCTION(BlueprintCallable, Category = "HUD|Problems")
	void ToggleProblemsDrawer();

	UFUNCTION(BlueprintCallable, Category = "HUD|Problems")
	void SetProblemsDrawerOpen(bool bOpen);

	UFUNCTION(BlueprintPure, Category = "HUD|Problems")
	bool IsProblemsDrawerOpen() const { return bProblemsDrawerOpen; }

	UFUNCTION(BlueprintPure, Category = "HUD|Problems")
	EProblemDifficultyFilter GetSelectedDifficultyFilter() const { return SelectedDifficultyFilter; }

	UFUNCTION(BlueprintCallable, Category = "HUD|Problems")
	void NotifyProblemGenerated(const FBoardProblem& Problem);

	UFUNCTION(BlueprintCallable, Category = "HUD|Problems")
	void NotifyDiagnosisResult(FName GuessedDesignator, bool bCorrect);

	UFUNCTION(BlueprintCallable, Category = "HUD|Problems")
	void NotifyProblemRepaired(const FBoardProblem& Problem);

	UFUNCTION(BlueprintCallable, Category = "HUD|Rework")
	void NotifyReworkEvent(const FString& Text, const FLinearColor& Color);

	void EndReworkPanelDrag() { ReworkPanel.DragOffset.Reset(); }

	UFUNCTION(BlueprintCallable, Category = "HUD|Lighting")
	void ToggleBrightnessDrawer();

	UFUNCTION(BlueprintCallable, Category = "HUD|Lighting")
	void SetBrightnessDrawerOpen(bool bOpen);

	UFUNCTION(BlueprintPure, Category = "HUD|Lighting")
	bool IsBrightnessDrawerOpen() const { return bBrightnessDrawerOpen; }

	bool IsDraggingBrightnessSlider() const { return bDraggingBrightnessSlider; }
	void UpdateBrightnessSliderDrag(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC);
	void EndBrightnessSliderDrag();

	bool IsDraggingMultimeterDial() const { return bDraggingMultimeterDial; }
	void UpdateMultimeterDialDrag(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC);
	void EndMultimeterDialDrag();
	bool IsPointOverMultimeterDial(const FVector2D& ScreenPos) const;

	bool IsPointOverInteractiveUI(const FVector2D& ScreenPos) const;
	bool HandleMouseClick(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC);
	bool HandleSettingsClick(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC);

private:
	struct FUIHitRect
	{
		FVector2D Min = FVector2D::ZeroVector;
		FVector2D Max = FVector2D::ZeroVector;

		bool Contains(const FVector2D& P) const
		{
			return P.X >= Min.X && P.X <= Max.X && P.Y >= Min.Y && P.Y <= Max.Y;
		}

		float W() const { return Max.X - Min.X; }
		float H() const { return Max.Y - Min.Y; }
	};

	// Crisp Slate-cached typography helpers
	FSlateFontInfo MakeHUDFont(UFont* BaseFont, float PtSize, bool bBold = false, bool bMonospace = false) const;
	FVector2D MeasureHUDText(const FString& Text, const FSlateFontInfo& FontInfo) const;
	void DrawHUDText(const FString& Text, const FLinearColor& Color, float X, float Y, const FSlateFontInfo& FontInfo, bool bShadow = true) const;
	void DrawHUDTextCentered(const FString& Text, const FLinearColor& Color, float RectX, float RectY, float RectW, float RectH, const FSlateFontInfo& FontInfo, bool bShadow = true) const;
	float DrawWrappedHUDText(const FString& Text, const FLinearColor& Color, float X, float Y, float MaxWidth, const FSlateFontInfo& FontInfo, float LineSpacingMult = 1.20f) const;
	float MeasureWrappedHUDTextHeight(const FString& Text, float MaxWidth, const FSlateFontInfo& FontInfo, float LineSpacingMult = 1.20f) const;
	FString TruncateHUDText(const FString& Text, float MaxWidth, const FSlateFontInfo& FontInfo) const;

	// Vector Canvas primitives for the realistic multimeter interface
	void DrawFilledCircle(const FVector2D& Center, float Radius, const FLinearColor& Color, int32 Segments = 36) const;
	void DrawCircleRing(const FVector2D& Center, float InnerRadius, float OuterRadius, const FLinearColor& Color, int32 Segments = 48, float StartDeg = 0.0f, float EndDeg = 360.0f) const;
	void DrawFilledQuad(const FVector2D& P0, const FVector2D& P1, const FVector2D& P2, const FVector2D& P3, const FLinearColor& Color) const;
	void DrawThickLine(const FVector2D& Start, const FVector2D& End, const FLinearColor& Color, float Thickness = 2.0f) const;
	void DrawChamferedRect(float X, float Y, float W, float H, float Chamfer, const FLinearColor& Color) const;
	void DrawModeGlyph(EMultimeterMode Mode, const FVector2D& Center, float Size, const FLinearColor& Color) const;

	void DrawMiniPCBPreview(float X, float Y, float W, float H, EMotherboardProfile Profile, bool bActive);
	void DrawProblemsIcon(float X, float Y, float W, float H, const FLinearColor& Accent);
	void DrawSettingsIcon(float X, float Y, float W, float H, const FLinearColor& Accent);
	void DrawMultimeterPanel(
		float ScreenW,
		float ScreenH,
		float LoupeBottomY,
		float HotbarTopY,
		float UIScale,
		const AWorkbenchPlayerController* PC,
		const AMultimeterActor* Meter,
		bool bBoardPowered,
		UFont* BaseFont);
	void DrawBoardBayNavigation(
		float ScreenW,
		float ScreenH,
		float UIScale,
		const AWorkbenchPlayerController* PC,
		EMotherboardProfile ActiveProfile,
		const FLinearColor& ActiveAccent,
		UFont* BaseFont);
	void DrawProblemsNavigation(
		float ScreenW,
		float ScreenH,
		float UIScale,
		const AWorkbenchPlayerController* PC,
		const AMotherboardActor* Board,
		UFont* BaseFont);
	void DrawSettings(
		float ScreenW,
		float ScreenH,
		float UIScale,
		const AWorkbenchPlayerController* PC,
		UFont* BaseFont);

	bool bBoardNavOpen = false;
	float DrawerAnimAlpha = 0.0f;

	bool bProblemsDrawerOpen = false;
	float ProblemsDrawerAnimAlpha = 0.0f;
	EProblemDifficultyFilter SelectedDifficultyFilter = EProblemDifficultyFilter::Any;

	bool bBrightnessDrawerOpen = false;
	float BrightnessDrawerAnimAlpha = 0.0f;
	bool bDraggingBrightnessSlider = false;

	// Realistic interactive multimeter state
	float MultimeterDialAngleDeg = -195.0f;
	bool bDraggingMultimeterDial = false;
	bool bMultimeterHold = false;
	bool bMultimeterMinimized = false;
	EMultimeterMode LastObservedMeterMode = EMultimeterMode::DCVolts;
	FMultimeterReading HeldMultimeterReading;

	FString DiagnosisFeedbackText;
	FLinearColor DiagnosisFeedbackColor = FLinearColor(0.14f, 1.0f, 0.45f, 1.0f);
	float DiagnosisFeedbackTimer = 0.0f;

	float SwapToastTimer = 0.0f;
	FString SwapToastText;
	FLinearColor SwapToastColor = FLinearColor(1.0f, 0.42f, 0.02f, 1.0f);

	// Cached interactive hit-test regions computed each DrawHUD frame
	FUIHitRect ToggleButtonRect;
	FUIHitRect CloseButtonRect;
	FUIHitRect PrevButtonRect;
	FUIHitRect NextButtonRect;
	FUIHitRect DrawerPanelRect;
	TArray<TPair<EMotherboardProfile, FUIHitRect>> RailTabRects;
	TArray<TPair<EMotherboardProfile, FUIHitRect>> BoardCardRects;

	// Problems navigation hit-test regions
	FUIHitRect ProblemsToggleButtonRect;
	FUIHitRect ProblemsRailButtonRect;
	FUIHitRect ProblemsDrawerPanelRect;
	FUIHitRect ProblemsCloseButtonRect;
	FUIHitRect GenerateProblemButtonRect;
	FUIHitRect SubmitDiagnosisButtonRect;
	FUIHitRect ShowSolutionButtonRect;
	FUIHitRect RepairBoardButtonRect;
	FUIHitRect FocusFaultButtonRect;
	TArray<TPair<EProblemDifficultyFilter, FUIHitRect>> DifficultyPillRects;

	UPROPERTY()
	TObjectPtr<UTexture2D> LvivPreview;

	UPROPERTY()
	TObjectPtr<UTexture2D> TokyoPreview;

	// Settings drawer
	TArray<TPair<EWorkbenchWorkspace, FUIHitRect>> WorkspaceRects;
	FUIHitRect BrightnessRailButtonRect;
	FUIHitRect BrightnessDrawerPanelRect;
	FUIHitRect BrightnessCloseButtonRect;
	FUIHitRect BrightnessSliderTrackRect;
	TArray<TPair<float, FUIHitRect>> BrightnessPresetRects;

	// Multimeter interactive hit-test regions
	FUIHitRect MultimeterPanelRect;
	FUIHitRect MultimeterMinimizeButtonRect;
	FUIHitRect MultimeterHoldButtonRect;
	FUIHitRect MultimeterSwapButtonRect;
	FUIHitRect MultimeterGndButtonRect;
	FUIHitRect MultimeterPowerButtonRect;
	FUIHitRect MultimeterComJackRect;
	FUIHitRect MultimeterRedJackRect;
	FVector2D MultimeterDialCenter = FVector2D::ZeroVector;
	float MultimeterDialKnobRadius = 0.0f;
	float MultimeterDialOuterRadius = 0.0f;
	TArray<TPair<EMultimeterMode, FUIHitRect>> MultimeterModeHitRects;

	FReworkPanel ReworkPanel;

	// Rework hotbar & removed parts tray hit-test regions
	TArray<TPair<EWorkbenchToolMode, FUIHitRect>> HotbarSlotRects;
	TArray<TPair<FName, FUIHitRect>> ReinstallButtonRects;
	FUIHitRect RemovedTrayPanelRect;
};
