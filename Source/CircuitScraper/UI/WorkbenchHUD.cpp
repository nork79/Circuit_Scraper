// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/WorkbenchHUD.h"
#include "Camera/WorkbenchCameraPawn.h"
#include "CanvasItem.h"
#include "Circuit/CircuitGraphComponent.h"
#include "Core/WorkbenchPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "Workbench/WorkbenchBenchActor.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "Motherboard/MotherboardActor.h"
#include "RenderUtils.h"
#include "Tools/DesolderToolsActor.h"
#include "Tools/MultimeterActor.h"

namespace
{
	struct FMultimeterDetentDef
	{
		EMultimeterMode Mode;
		float AngleDeg;
		const TCHAR* ShortLabel;
		const TCHAR* Annunciator;
		FLinearColor AccentColor;
	};

	// Ordered identically to EMultimeterMode (0..6): DCVolts..Frequency
	const FMultimeterDetentDef GMultimeterDetents[7] = {
		{ EMultimeterMode::DCVolts,     -195.0f, TEXT("V DC"),  TEXT("DC VOLTS"),     FLinearColor(0.18f, 0.98f, 0.50f, 1.0f) },
		{ EMultimeterMode::ACVolts,     -160.0f, TEXT("V AC"),  TEXT("AC VOLTS"),     FLinearColor(0.20f, 0.86f, 0.98f, 1.0f) },
		{ EMultimeterMode::Resistance,  -125.0f, TEXT("OHM"),   TEXT("RESISTANCE"),   FLinearColor(1.00f, 0.62f, 0.10f, 1.0f) },
		{ EMultimeterMode::Continuity,   -90.0f, TEXT("CONT"),  TEXT("CONTINUITY"),   FLinearColor(1.00f, 0.24f, 0.20f, 1.0f) },
		{ EMultimeterMode::Diode,        -55.0f, TEXT("DIODE"), TEXT("DIODE TEST"),   FLinearColor(1.00f, 0.80f, 0.24f, 1.0f) },
		{ EMultimeterMode::Capacitance,  -20.0f, TEXT("CAP"),   TEXT("CAPACITANCE"),  FLinearColor(0.36f, 0.84f, 1.00f, 1.0f) },
		{ EMultimeterMode::Frequency,     15.0f, TEXT("Hz"),    TEXT("FREQUENCY"),    FLinearColor(0.72f, 0.58f, 1.00f, 1.0f) },
	};

	int32 GetDetentIndexForMode(EMultimeterMode Mode)
	{
		for (int32 i = 0; i < UE_ARRAY_COUNT(GMultimeterDetents); ++i)
		{
			if (GMultimeterDetents[i].Mode == Mode)
			{
				return i;
			}
		}
		return 0;
	}

	EMultimeterMode GetNearestModeForAngleDeg(float AngleDeg)
	{
		float BestDist = TNumericLimits<float>::Max();
		EMultimeterMode BestMode = EMultimeterMode::DCVolts;
		for (const FMultimeterDetentDef& D : GMultimeterDetents)
		{
			const float Dist = FMath::Abs(FMath::FindDeltaAngleDegrees(AngleDeg, D.AngleDeg));
			if (Dist < BestDist)
			{
				BestDist = Dist;
				BestMode = D.Mode;
			}
		}
		return BestMode;
	}

	float ComputeBargraphFraction(const FMultimeterReading& R)
	{
		switch (R.Mode)
		{
		case EMultimeterMode::DCVolts:
		case EMultimeterMode::ACVolts:
			return FMath::Clamp(FMath::Abs(R.NumericValue) / 15.0f, 0.0f, 1.0f);
		case EMultimeterMode::Resistance:
			return R.bOpenLoop ? 0.0f : FMath::Clamp(FMath::LogX(10.0f, FMath::Max(1.0f, R.NumericValue + 1.0f)) / 6.0f, 0.04f, 1.0f);
		case EMultimeterMode::Continuity:
			return R.bContinuityBeep ? 1.0f : (R.bOpenLoop ? 0.0f : FMath::Clamp(1.0f - R.NumericValue / 500.0f, 0.05f, 1.0f));
		case EMultimeterMode::Diode:
			return R.bOpenLoop ? 0.0f : FMath::Clamp(R.NumericValue / 2.0f, 0.04f, 1.0f);
		case EMultimeterMode::Capacitance:
			return R.bOpenLoop ? 0.0f : FMath::Clamp((FMath::LogX(10.0f, FMath::Max(1e-12f, R.NumericValue)) + 12.0f) / 9.0f, 0.04f, 1.0f);
		case EMultimeterMode::Frequency:
			return (R.NumericValue <= 0.0f) ? 0.0f : FMath::Clamp(FMath::LogX(10.0f, FMath::Max(1.0f, R.NumericValue)) / 8.0f, 0.05f, 1.0f);
		default:
			return 0.0f;
		}
	}
}

AWorkbenchHUD::AWorkbenchHUD()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Lviv(TEXT("/Game/Textures/T_LvivWinter"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Tokyo(TEXT("/Game/Textures/T_TokyoNight"));
	LvivPreview = Lviv.Object;
	TokyoPreview = Tokyo.Object;
}

void AWorkbenchHUD::ToggleBoardNavDrawer()
{
	SetBoardNavDrawerOpen(!bBoardNavOpen);
}

void AWorkbenchHUD::SetBoardNavDrawerOpen(bool bOpen)
{
	bBoardNavOpen = bOpen;
	if (bOpen)
	{
		bProblemsDrawerOpen = false;
		SetBrightnessDrawerOpen(false);
	}
}

void AWorkbenchHUD::ToggleProblemsDrawer()
{
	SetProblemsDrawerOpen(!bProblemsDrawerOpen);
}

void AWorkbenchHUD::SetProblemsDrawerOpen(bool bOpen)
{
	bProblemsDrawerOpen = bOpen;
	if (bOpen)
	{
		bBoardNavOpen = false;
		SetBrightnessDrawerOpen(false);
	}
}

void AWorkbenchHUD::ToggleBrightnessDrawer()
{
	SetBrightnessDrawerOpen(!bBrightnessDrawerOpen);
}

void AWorkbenchHUD::SetBrightnessDrawerOpen(bool bOpen)
{
	bBrightnessDrawerOpen = bOpen;
	if (bOpen)
	{
		bBoardNavOpen = false;
		bProblemsDrawerOpen = false;
	}
	else
	{
		EndBrightnessSliderDrag();
	}
}

void AWorkbenchHUD::UpdateBrightnessSliderDrag(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC)
{
	if (!PC || BrightnessSliderTrackRect.W() <= 1.0f)
	{
		return;
	}
	const float Norm = FMath::Clamp((ScreenPos.X - BrightnessSliderTrackRect.Min.X) / BrightnessSliderTrackRect.W(), 0.0f, 1.0f);
	PC->SetSceneBrightness(Norm);
}

void AWorkbenchHUD::EndBrightnessSliderDrag()
{
	if (!bDraggingBrightnessSlider) return;
	bDraggingBrightnessSlider = false;
	if (auto* PC = Cast<AWorkbenchPlayerController>(GetOwningPlayerController()))
	{
		PC->SaveWorkspaceSettings();
	}
}

void AWorkbenchHUD::UpdateMultimeterDialDrag(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC)
{
	if (!PC || MultimeterDialOuterRadius <= 1.0f)
	{
		return;
	}
	const FVector2D Delta = ScreenPos - MultimeterDialCenter;
	if (Delta.SizeSquared() < 16.0f)
	{
		return;
	}
	const float AngleDeg = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
	PC->SetMultimeterMode(GetNearestModeForAngleDeg(AngleDeg));
}

void AWorkbenchHUD::EndMultimeterDialDrag()
{
	bDraggingMultimeterDial = false;
}

bool AWorkbenchHUD::IsPointOverMultimeterDial(const FVector2D& ScreenPos) const
{
	if (MultimeterPanelRect.W() <= 1.0f || bMultimeterMinimized)
	{
		return false;
	}
	return MultimeterPanelRect.Contains(ScreenPos);
}

void AWorkbenchHUD::NotifyBoardSwapped(const FMotherboardInfo& Info)
{
	SwapToastText = FString::Printf(TEXT("MOTHERBOARD LOADED // %s"), *Info.DisplayName);
	SwapToastColor = Info.AccentColor;
	SwapToastTimer = 2.4f;
	DiagnosisFeedbackTimer = 0.0f;
}

void AWorkbenchHUD::NotifyBoardReset(const FMotherboardInfo& Info)
{
	SwapToastText = FString::Printf(TEXT("BOARD RESET // %s — WORKING CONDITION"), *Info.DisplayName);
	SwapToastColor = FLinearColor(0.14f, 1.0f, 0.45f, 1.0f);
	SwapToastTimer = 2.8f;
	DiagnosisFeedbackTimer = 0.0f;
}

void AWorkbenchHUD::NotifyProblemGenerated(const FBoardProblem& Problem)
{
	const TCHAR* DiffStr = Problem.Difficulty == EProblemDifficulty::Easy ? TEXT("EASY")
		: (Problem.Difficulty == EProblemDifficulty::Medium ? TEXT("MEDIUM") : TEXT("HARD"));
	SwapToastText = FString::Printf(TEXT("NEW FAULT [%s] // %s"), DiffStr, *Problem.Title);
	SwapToastColor = Problem.Difficulty == EProblemDifficulty::Easy ? FLinearColor(0.14f, 1.0f, 0.45f, 1.0f)
		: (Problem.Difficulty == EProblemDifficulty::Medium ? FLinearColor(1.0f, 0.56f, 0.06f, 1.0f) : FLinearColor(1.0f, 0.14f, 0.14f, 1.0f));
	SwapToastTimer = 2.8f;
	DiagnosisFeedbackTimer = 0.0f;
}

void AWorkbenchHUD::NotifyDiagnosisResult(FName GuessedDesignator, bool bCorrect)
{
	if (GuessedDesignator.IsNone())
	{
		DiagnosisFeedbackText = TEXT("Select or probe a component first.");
		DiagnosisFeedbackColor = FLinearColor(1.0f, 0.56f, 0.06f, 1.0f);
		DiagnosisFeedbackTimer = 3.0f;
		return;
	}
	if (bCorrect)
	{
		DiagnosisFeedbackText = FString::Printf(TEXT("CORRECT! %s confirmed as faulty."), *GuessedDesignator.ToString());
		DiagnosisFeedbackColor = FLinearColor(0.14f, 1.0f, 0.45f, 1.0f);
		SwapToastText = FString::Printf(TEXT("DIAGNOSIS CONFIRMED // %s"), *GuessedDesignator.ToString());
		SwapToastColor = FLinearColor(0.14f, 1.0f, 0.45f, 1.0f);
		SwapToastTimer = 3.0f;
	}
	else
	{
		DiagnosisFeedbackText = FString::Printf(TEXT("INCORRECT: %s is not the root fault."), *GuessedDesignator.ToString());
		DiagnosisFeedbackColor = FLinearColor(1.0f, 0.16f, 0.14f, 1.0f);
	}
	DiagnosisFeedbackTimer = 4.0f;
}

void AWorkbenchHUD::NotifyProblemRepaired(const FBoardProblem& Problem)
{
	SwapToastText = FString::Printf(TEXT("BOARD REPAIRED // %s FIXED"), *Problem.FaultDesignator.ToString());
	SwapToastColor = FLinearColor(0.14f, 1.0f, 0.45f, 1.0f);
	SwapToastTimer = 2.8f;
	DiagnosisFeedbackText = FString::Printf(TEXT("Repaired %s — all rails nominal."), *Problem.FaultDesignator.ToString());
	DiagnosisFeedbackColor = FLinearColor(0.14f, 1.0f, 0.45f, 1.0f);
	DiagnosisFeedbackTimer = 4.0f;
}

void AWorkbenchHUD::NotifyReworkEvent(const FString& Text, const FLinearColor& Color)
{
	SwapToastText = Text;
	SwapToastColor = Color;
	SwapToastTimer = 2.4f;
}

// ============================================================================
// Crisp Slate-Cached Typography Helpers
// ============================================================================

FSlateFontInfo AWorkbenchHUD::MakeHUDFont(UFont* BaseFont, float PtSize, bool bBold, bool bMonospace) const
{
	FSlateFontInfo Info = BaseFont ? BaseFont->GetLegacySlateFontInfo() : FSlateFontInfo();
	Info.Size = FMath::Max(9.0f, PtSize);
	Info.TypefaceFontName = bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular"));
	Info.bForceMonospaced = bMonospace;
	if (bMonospace)
	{
		Info.MonospacedWidth = 0.62f;
	}
	return Info;
}

FVector2D AWorkbenchHUD::MeasureHUDText(const FString& Text, const FSlateFontInfo& FontInfo) const
{
	if (Text.IsEmpty())
	{
		return FVector2D(0.0f, FontInfo.Size * 1.35f);
	}
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
	{
		const TSharedRef<FSlateFontMeasure> MeasureService = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		return FVector2D(MeasureService->Measure(FText::FromString(Text), FontInfo));
	}
	return FVector2D(Text.Len() * FontInfo.Size * 0.65f, FontInfo.Size * 1.35f);
}

void AWorkbenchHUD::DrawHUDText(const FString& Text, const FLinearColor& Color, float X, float Y, const FSlateFontInfo& FontInfo, bool bShadow) const
{
	if (!Canvas || Text.IsEmpty())
	{
		return;
	}
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
	Item.Scale = FVector2D(1.0, 1.0);
	Item.BlendMode = SE_BLEND_Translucent;
	if (bShadow)
	{
		Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f * Color.A), FVector2D(1.0f, 1.0f));
	}
	else
	{
		Item.DisableShadow();
	}
	Canvas->DrawItem(Item);
}

void AWorkbenchHUD::DrawHUDTextCentered(const FString& Text, const FLinearColor& Color, float RectX, float RectY, float RectW, float RectH, const FSlateFontInfo& FontInfo, bool bShadow) const
{
	const FVector2D Sz = MeasureHUDText(Text, FontInfo);
	DrawHUDText(Text, Color, RectX + (RectW - Sz.X) * 0.5f, RectY + (RectH - Sz.Y) * 0.5f, FontInfo, bShadow);
}

float AWorkbenchHUD::MeasureWrappedHUDTextHeight(const FString& Text, float MaxWidth, const FSlateFontInfo& FontInfo, float LineSpacingMult) const
{
	if (Text.IsEmpty())
	{
		return 0.0f;
	}
	const float LineH = MeasureHUDText(TEXT("Ag"), FontInfo).Y * LineSpacingMult;
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "), true);
	FString Line;
	int32 NumLines = 0;
	for (const FString& Word : Words)
	{
		const FString Candidate = Line.IsEmpty() ? Word : (Line + TEXT(" ") + Word);
		if (!Line.IsEmpty() && MeasureHUDText(Candidate, FontInfo).X > MaxWidth)
		{
			++NumLines;
			Line = Word;
		}
		else
		{
			Line = Candidate;
		}
	}
	if (!Line.IsEmpty())
	{
		++NumLines;
	}
	return NumLines * LineH;
}

float AWorkbenchHUD::DrawWrappedHUDText(const FString& Text, const FLinearColor& Color, float X, float Y, float MaxWidth, const FSlateFontInfo& FontInfo, float LineSpacingMult) const
{
	if (Text.IsEmpty())
	{
		return Y;
	}
	const float LineH = MeasureHUDText(TEXT("Ag"), FontInfo).Y * LineSpacingMult;
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "), true);
	FString Line;
	float CurY = Y;
	for (const FString& Word : Words)
	{
		const FString Candidate = Line.IsEmpty() ? Word : (Line + TEXT(" ") + Word);
		if (!Line.IsEmpty() && MeasureHUDText(Candidate, FontInfo).X > MaxWidth)
		{
			DrawHUDText(Line, Color, X, CurY, FontInfo, true);
			CurY += LineH;
			Line = Word;
		}
		else
		{
			Line = Candidate;
		}
	}
	if (!Line.IsEmpty())
	{
		DrawHUDText(Line, Color, X, CurY, FontInfo, true);
		CurY += LineH;
	}
	return CurY;
}

FString AWorkbenchHUD::TruncateHUDText(const FString& Text, float MaxWidth, const FSlateFontInfo& FontInfo) const
{
	if (Text.IsEmpty() || MeasureHUDText(Text, FontInfo).X <= MaxWidth)
	{
		return Text;
	}
	const FString Ellipsis = TEXT("...");
	FString Out = Text;
	while (Out.Len() > 1 && MeasureHUDText(Out + Ellipsis, FontInfo).X > MaxWidth)
	{
		Out.LeftChopInline(1);
	}
	return Out + Ellipsis;
}

// ============================================================================
// Vector Canvas Primitives
// ============================================================================

void AWorkbenchHUD::DrawFilledCircle(const FVector2D& Center, float Radius, const FLinearColor& Color, int32 Segments) const
{
	if (!Canvas || Radius <= 0.5f || Segments < 6)
	{
		return;
	}
	TArray<FCanvasUVTri> Tris;
	Tris.Reserve(Segments);
	for (int32 i = 0; i < Segments; ++i)
	{
		const float A0 = (2.0f * PI * i) / Segments;
		const float A1 = (2.0f * PI * (i + 1)) / Segments;
		FCanvasUVTri Tri;
		Tri.V0_Pos = Center;
		Tri.V1_Pos = Center + FVector2D(FMath::Cos(A0) * Radius, FMath::Sin(A0) * Radius);
		Tri.V2_Pos = Center + FVector2D(FMath::Cos(A1) * Radius, FMath::Sin(A1) * Radius);
		Tri.V0_Color = Color;
		Tri.V1_Color = Color;
		Tri.V2_Color = Color;
		Tris.Add(Tri);
	}
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AWorkbenchHUD::DrawCircleRing(const FVector2D& Center, float InnerRadius, float OuterRadius, const FLinearColor& Color, int32 Segments, float StartDeg, float EndDeg) const
{
	if (!Canvas || OuterRadius <= InnerRadius || Segments < 3)
	{
		return;
	}
	const float StartRad = FMath::DegreesToRadians(StartDeg);
	const float EndRad = FMath::DegreesToRadians(EndDeg);
	TArray<FCanvasUVTri> Tris;
	Tris.Reserve(Segments * 2);
	for (int32 i = 0; i < Segments; ++i)
	{
		const float A0 = FMath::Lerp(StartRad, EndRad, static_cast<float>(i) / Segments);
		const float A1 = FMath::Lerp(StartRad, EndRad, static_cast<float>(i + 1) / Segments);
		const FVector2D Dir0(FMath::Cos(A0), FMath::Sin(A0));
		const FVector2D Dir1(FMath::Cos(A1), FMath::Sin(A1));
		const FVector2D I0 = Center + Dir0 * InnerRadius;
		const FVector2D O0 = Center + Dir0 * OuterRadius;
		const FVector2D I1 = Center + Dir1 * InnerRadius;
		const FVector2D O1 = Center + Dir1 * OuterRadius;

		FCanvasUVTri T1;
		T1.V0_Pos = I0; T1.V1_Pos = O0; T1.V2_Pos = O1;
		T1.V0_Color = T1.V1_Color = T1.V2_Color = Color;
		Tris.Add(T1);

		FCanvasUVTri T2;
		T2.V0_Pos = I0; T2.V1_Pos = O1; T2.V2_Pos = I1;
		T2.V0_Color = T2.V1_Color = T2.V2_Color = Color;
		Tris.Add(T2);
	}
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AWorkbenchHUD::DrawFilledQuad(const FVector2D& P0, const FVector2D& P1, const FVector2D& P2, const FVector2D& P3, const FLinearColor& Color) const
{
	if (!Canvas)
	{
		return;
	}
	TArray<FCanvasUVTri> Tris;
	Tris.SetNumUninitialized(2);
	Tris[0].V0_Pos = P0; Tris[0].V1_Pos = P1; Tris[0].V2_Pos = P2;
	Tris[0].V0_Color = Tris[0].V1_Color = Tris[0].V2_Color = Color;
	Tris[1].V0_Pos = P0; Tris[1].V1_Pos = P2; Tris[1].V2_Pos = P3;
	Tris[1].V0_Color = Tris[1].V1_Color = Tris[1].V2_Color = Color;
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AWorkbenchHUD::DrawThickLine(const FVector2D& Start, const FVector2D& End, const FLinearColor& Color, float Thickness) const
{
	if (!Canvas)
	{
		return;
	}
	FCanvasLineItem Line(Start, End);
	Line.LineThickness = Thickness;
	Line.SetColor(Color);
	Line.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Line);
}

void AWorkbenchHUD::DrawChamferedRect(float X, float Y, float W, float H, float Chamfer, const FLinearColor& Color) const
{
	if (!Canvas || W <= 0.0f || H <= 0.0f)
	{
		return;
	}
	const float C = FMath::Clamp(Chamfer, 0.0f, FMath::Min(W, H) * 0.45f);
	const FVector2D Pts[8] = {
		FVector2D(X + C, Y),
		FVector2D(X + W - C, Y),
		FVector2D(X + W, Y + C),
		FVector2D(X + W, Y + H - C),
		FVector2D(X + W - C, Y + H),
		FVector2D(X + C, Y + H),
		FVector2D(X, Y + H - C),
		FVector2D(X, Y + C),
	};
	const FVector2D Center(X + W * 0.5f, Y + H * 0.5f);
	TArray<FCanvasUVTri> Tris;
	Tris.Reserve(8);
	for (int32 i = 0; i < 8; ++i)
	{
		FCanvasUVTri Tri;
		Tri.V0_Pos = Center;
		Tri.V1_Pos = Pts[i];
		Tri.V2_Pos = Pts[(i + 1) % 8];
		Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = Color;
		Tris.Add(Tri);
	}
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AWorkbenchHUD::DrawModeGlyph(EMultimeterMode Mode, const FVector2D& Center, float Size, const FLinearColor& Color) const
{
	const float R = Size * 0.5f;
	const float T = FMath::Max(1.3f, Size * 0.13f);
	switch (Mode)
	{
	case EMultimeterMode::DCVolts:
		// Solid top bar + 3 dashed segments below
		DrawThickLine(Center + FVector2D(-R, -R * 0.36f), Center + FVector2D(R, -R * 0.36f), Color, T);
		DrawThickLine(Center + FVector2D(-R, R * 0.36f), Center + FVector2D(-R * 0.48f, R * 0.36f), Color, T);
		DrawThickLine(Center + FVector2D(-R * 0.24f, R * 0.36f), Center + FVector2D(R * 0.24f, R * 0.36f), Color, T);
		DrawThickLine(Center + FVector2D(R * 0.48f, R * 0.36f), Center + FVector2D(R, R * 0.36f), Color, T);
		break;
	case EMultimeterMode::ACVolts:
		{
			// Smooth 8-segment sine wave
			constexpr int32 Segs = 8;
			for (int32 i = 0; i < Segs; ++i)
			{
				const float F0 = static_cast<float>(i) / Segs;
				const float F1 = static_cast<float>(i + 1) / Segs;
				const FVector2D P0(Center.X + (F0 * 2.0f - 1.0f) * R, Center.Y - FMath::Sin(F0 * 2.0f * PI) * R * 0.58f);
				const FVector2D P1(Center.X + (F1 * 2.0f - 1.0f) * R, Center.Y - FMath::Sin(F1 * 2.0f * PI) * R * 0.58f);
				DrawThickLine(P0, P1, Color, T);
			}
		}
		break;
	case EMultimeterMode::Resistance:
		// Omega arch + bottom feet
		DrawCircleRing(Center + FVector2D(0.0f, -R * 0.08f), R * 0.52f, R * 0.78f, Color, 16, -215.0f, 35.0f);
		DrawThickLine(Center + FVector2D(-R * 0.85f, R * 0.58f), Center + FVector2D(-R * 0.32f, R * 0.58f), Color, T);
		DrawThickLine(Center + FVector2D(R * 0.32f, R * 0.58f), Center + FVector2D(R * 0.85f, R * 0.58f), Color, T);
		break;
	case EMultimeterMode::Continuity:
		// 3 concentric sound-wave arcs )))
		DrawCircleRing(Center + FVector2D(-R * 0.55f, 0.0f), R * 0.28f, R * 0.44f, Color, 8, -48.0f, 48.0f);
		DrawCircleRing(Center + FVector2D(-R * 0.55f, 0.0f), R * 0.64f, R * 0.80f, Color, 10, -48.0f, 48.0f);
		DrawCircleRing(Center + FVector2D(-R * 0.55f, 0.0f), R * 1.00f, R * 1.16f, Color, 12, -48.0f, 48.0f);
		break;
	case EMultimeterMode::Diode:
		{
			// Diode triangle + cathode bar + leads
			DrawThickLine(Center + FVector2D(-R, 0.0f), Center + FVector2D(-R * 0.38f, 0.0f), Color, T);
			DrawThickLine(Center + FVector2D(R * 0.40f, 0.0f), Center + FVector2D(R, 0.0f), Color, T);
			FCanvasUVTri Tri;
			Tri.V0_Pos = Center + FVector2D(-R * 0.40f, -R * 0.56f);
			Tri.V1_Pos = Center + FVector2D(-R * 0.40f, R * 0.56f);
			Tri.V2_Pos = Center + FVector2D(R * 0.36f, 0.0f);
			Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = Color;
			FCanvasTriangleItem TriItem(Tri, GWhiteTexture);
			TriItem.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(TriItem);
			DrawThickLine(Center + FVector2D(R * 0.38f, -R * 0.58f), Center + FVector2D(R * 0.38f, R * 0.58f), Color, T * 1.1f);
		}
		break;
	case EMultimeterMode::Capacitance:
		// Two parallel plates + leads (-||-)
		DrawThickLine(Center + FVector2D(-R, 0.0f), Center + FVector2D(-R * 0.24f, 0.0f), Color, T);
		DrawThickLine(Center + FVector2D(R * 0.24f, 0.0f), Center + FVector2D(R, 0.0f), Color, T);
		DrawThickLine(Center + FVector2D(-R * 0.22f, -R * 0.62f), Center + FVector2D(-R * 0.22f, R * 0.62f), Color, T * 1.15f);
		DrawThickLine(Center + FVector2D(R * 0.22f, -R * 0.62f), Center + FVector2D(R * 0.22f, R * 0.62f), Color, T * 1.15f);
		break;
	case EMultimeterMode::Frequency:
	default:
		// Crisp square wave pulse cycle
		DrawThickLine(Center + FVector2D(-R * 0.92f, R * 0.42f), Center + FVector2D(-R * 0.55f, R * 0.42f), Color, T);
		DrawThickLine(Center + FVector2D(-R * 0.55f, R * 0.42f), Center + FVector2D(-R * 0.55f, -R * 0.45f), Color, T);
		DrawThickLine(Center + FVector2D(-R * 0.55f, -R * 0.45f), Center + FVector2D(0.0f, -R * 0.45f), Color, T);
		DrawThickLine(Center + FVector2D(0.0f, -R * 0.45f), Center + FVector2D(0.0f, R * 0.42f), Color, T);
		DrawThickLine(Center + FVector2D(0.0f, R * 0.42f), Center + FVector2D(R * 0.55f, R * 0.42f), Color, T);
		DrawThickLine(Center + FVector2D(R * 0.55f, R * 0.42f), Center + FVector2D(R * 0.55f, -R * 0.45f), Color, T);
		DrawThickLine(Center + FVector2D(R * 0.55f, -R * 0.45f), Center + FVector2D(R * 0.92f, -R * 0.45f), Color, T);
		break;
	}
}

// ============================================================================
// Hit Testing & Mouse Handling
// ============================================================================

bool AWorkbenchHUD::IsPointOverInteractiveUI(const FVector2D& ScreenPos) const
{
	if (ReworkPanel.DragOffset.IsSet() || ReworkPanel.Contains(ScreenPos))
	{
		return true;
	}
	if (MultimeterPanelRect.W() > 1.0f && MultimeterPanelRect.Contains(ScreenPos))
	{
		return true;
	}
	for (const auto& Pair : HotbarSlotRects)
	{
		if (Pair.Value.Contains(ScreenPos))
		{
			return true;
		}
	}
	if (RemovedTrayPanelRect.W() > 1.0f && RemovedTrayPanelRect.Contains(ScreenPos))
	{
		return true;
	}
	if (DrawerAnimAlpha > 0.05f && DrawerPanelRect.Contains(ScreenPos))
	{
		return true;
	}
	if (ProblemsDrawerAnimAlpha > 0.05f && ProblemsDrawerPanelRect.Contains(ScreenPos))
	{
		return true;
	}
	if (BrightnessDrawerAnimAlpha > 0.05f && BrightnessDrawerPanelRect.Contains(ScreenPos))
	{
		return true;
	}
	if (DrawerAnimAlpha < 0.85f && ProblemsDrawerAnimAlpha < 0.85f && BrightnessDrawerAnimAlpha < 0.85f)
	{
		for (const auto& Pair : RailTabRects)
		{
			if (Pair.Value.Contains(ScreenPos))
			{
				return true;
			}
		}
		if (ProblemsRailButtonRect.Contains(ScreenPos) || BrightnessRailButtonRect.Contains(ScreenPos))
		{
			return true;
		}
	}
	return false;
}

bool AWorkbenchHUD::HandleMouseClick(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC)
{
	if (!PC)
	{
		return false;
	}

	if (HandleSettingsClick(ScreenPos, PC)) return true;
	if (PC->IsReworkToolActive() && ReworkPanel.Press(ScreenPos))
	{
		return true;
	}

	// Interactive realistic Multimeter panel
	if (MultimeterPanelRect.W() > 1.0f && MultimeterPanelRect.Contains(ScreenPos))
	{
		if (MultimeterMinimizeButtonRect.Contains(ScreenPos))
		{
			bMultimeterMinimized = !bMultimeterMinimized;
			bDraggingMultimeterDial = false;
			return true;
		}
		if (!bMultimeterMinimized)
		{
			if (MultimeterHoldButtonRect.Contains(ScreenPos))
			{
				bMultimeterHold = !bMultimeterHold;
				if (bMultimeterHold && PC->GetMultimeter())
				{
					HeldMultimeterReading = PC->GetMultimeter()->GetCurrentReading();
					LastObservedMeterMode = PC->GetMultimeter()->GetMultimeterMode();
				}
				return true;
			}
			if (MultimeterSwapButtonRect.Contains(ScreenPos))
			{
				PC->SwapMultimeterActiveLead();
				return true;
			}
			if (MultimeterGndButtonRect.Contains(ScreenPos))
			{
				PC->ClipComProbeToGround();
				return true;
			}
			if (MultimeterPowerButtonRect.Contains(ScreenPos))
			{
				PC->ToggleBoardPower();
				return true;
			}
			if (MultimeterComJackRect.Contains(ScreenPos))
			{
				PC->SelectMultimeterLead(EMultimeterActiveLead::Black);
				return true;
			}
			if (MultimeterRedJackRect.Contains(ScreenPos))
			{
				PC->SelectMultimeterLead(EMultimeterActiveLead::Red);
				return true;
			}
			for (const auto& Pair : MultimeterModeHitRects)
			{
				if (Pair.Value.Contains(ScreenPos))
				{
					PC->SetMultimeterMode(Pair.Key);
					return true;
				}
			}
			if (MultimeterDialOuterRadius > 1.0f)
			{
				const FVector2D Delta = ScreenPos - MultimeterDialCenter;
				const float Dist = Delta.Size();
				if (Dist <= MultimeterDialKnobRadius * 0.45f)
				{
					PC->StepMultimeterMode(1, true);
					return true;
				}
				if (Dist <= MultimeterDialOuterRadius + 10.0f)
				{
					bDraggingMultimeterDial = true;
					UpdateMultimeterDialDrag(ScreenPos, PC);
					return true;
				}
			}
		}
		return true;
	}

	for (const auto& Pair : HotbarSlotRects)
	{
		if (Pair.Value.Contains(ScreenPos))
		{
			PC->SetToolMode(Pair.Key);
			return true;
		}
	}

	for (const auto& Pair : ReinstallButtonRects)
	{
		if (Pair.Value.Contains(ScreenPos))
		{
			PC->ReinstallRemovedComponent(Pair.Key);
			return true;
		}
	}
	if (RemovedTrayPanelRect.W() > 1.0f && RemovedTrayPanelRect.Contains(ScreenPos))
	{
		return true;
	}

	if (ProblemsDrawerAnimAlpha > 0.25f)
	{
		if (ProblemsCloseButtonRect.Contains(ScreenPos))
		{
			SetProblemsDrawerOpen(false);
			return true;
		}
		for (const auto& Pair : DifficultyPillRects)
		{
			if (Pair.Value.Contains(ScreenPos))
			{
				SelectedDifficultyFilter = Pair.Key;
				return true;
			}
		}
		if (GenerateProblemButtonRect.Contains(ScreenPos))
		{
			PC->GenerateRandomProblem(SelectedDifficultyFilter);
			return true;
		}
		if (SubmitDiagnosisButtonRect.Contains(ScreenPos))
		{
			PC->SubmitSelectedDiagnosis();
			return true;
		}
		if (ShowSolutionButtonRect.Contains(ScreenPos))
		{
			PC->ToggleProblemSolution();
			return true;
		}
		if (RepairBoardButtonRect.Contains(ScreenPos))
		{
			PC->RepairActiveProblem();
			return true;
		}
		if (FocusFaultButtonRect.Contains(ScreenPos))
		{
			PC->FocusActiveFault();
			return true;
		}
		if (ProblemsDrawerPanelRect.Contains(ScreenPos))
		{
			return true;
		}
	}

	if (DrawerAnimAlpha > 0.25f)
	{
		if (CloseButtonRect.Contains(ScreenPos))
		{
			SetBoardNavDrawerOpen(false);
			return true;
		}
		if (PrevButtonRect.Contains(ScreenPos))
		{
			PC->CycleMotherboard(-1);
			return true;
		}
		if (NextButtonRect.Contains(ScreenPos))
		{
			PC->CycleMotherboard(1);
			return true;
		}
		for (const auto& Pair : BoardCardRects)
		{
			if (Pair.Value.Contains(ScreenPos))
			{
				PC->SwitchMotherboard(Pair.Key);
				SetBoardNavDrawerOpen(false);
				return true;
			}
		}
		if (DrawerPanelRect.Contains(ScreenPos))
		{
			return true;
		}
	}

	if (DrawerAnimAlpha < 0.85f && ProblemsDrawerAnimAlpha < 0.85f && BrightnessDrawerAnimAlpha < 0.85f)
	{
		for (const auto& Pair : RailTabRects)
		{
			if (Pair.Value.Contains(ScreenPos))
			{
				PC->SwitchMotherboard(Pair.Key);
				return true;
			}
		}
		if (ProblemsRailButtonRect.Contains(ScreenPos))
		{
			ToggleProblemsDrawer();
			return true;
		}
	}

	return false;
}

bool AWorkbenchHUD::HandleSettingsClick(const FVector2D& ScreenPos, AWorkbenchPlayerController* PC)
{
	if (!PC) return false;
	if (BrightnessRailButtonRect.W() > 0 && BrightnessRailButtonRect.Contains(ScreenPos))
	{
		PC->ToggleBrightnessDrawer();
		return true;
	}
	if (BrightnessDrawerAnimAlpha <= 0.01f || !BrightnessDrawerPanelRect.Contains(ScreenPos)) return false;
	if (!bBrightnessDrawerOpen) return true;
	if (BrightnessCloseButtonRect.Contains(ScreenPos))
	{
		PC->ToggleBrightnessDrawer();
		return true;
	}
	for (const auto& Pair : WorkspaceRects)
	{
		if (Pair.Value.Contains(ScreenPos))
		{
			if (auto* Bench = PC->GetWorkbench())
			{
				Bench->SetWorkspace(Pair.Key);
				PC->SaveWorkspaceSettings();
			}
			return true;
		}
	}
	if (BrightnessSliderTrackRect.Contains(ScreenPos))
	{
		bDraggingBrightnessSlider = true;
		UpdateBrightnessSliderDrag(ScreenPos, PC);
	}
	for (const auto& Pair : BrightnessPresetRects)
	{
		if (Pair.Value.Contains(ScreenPos))
		{
			PC->SetSceneBrightness(Pair.Key);
			PC->SaveWorkspaceSettings();
		}
	}
	return true;
}

// ============================================================================
// Realistic Interactive NERV-DMM 87V Multimeter HUD Panel
// ============================================================================

void AWorkbenchHUD::DrawMultimeterPanel(
	float ScreenW,
	float ScreenH,
	float LoupeBottomY,
	float HotbarTopY,
	float UIScale,
	const AWorkbenchPlayerController* PC,
	const AMultimeterActor* Meter,
	bool bBoardPowered,
	UFont* BaseFont)
{
	// Reset interactive hit rects every frame
	MultimeterPanelRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterMinimizeButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterHoldButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterSwapButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterGndButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterPowerButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterComJackRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterRedJackRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	MultimeterDialKnobRadius = 0.0f;
	MultimeterDialOuterRadius = 0.0f;
	MultimeterModeHitRects.Reset();

	if (!Meter)
	{
		return;
	}

	const float DT = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
	const EMultimeterMode ActiveMode = Meter->GetMultimeterMode();
	if (ActiveMode != LastObservedMeterMode)
	{
		bMultimeterHold = false;
		LastObservedMeterMode = ActiveMode;
	}

	const int32 ActiveIdx = GetDetentIndexForMode(ActiveMode);
	const FMultimeterDetentDef& ActiveDetent = GMultimeterDetents[ActiveIdx];
	MultimeterDialAngleDeg = FMath::FInterpTo(MultimeterDialAngleDeg, ActiveDetent.AngleDeg, DT, 18.0f);
	if (FMath::Abs(MultimeterDialAngleDeg - ActiveDetent.AngleDeg) < 0.05f)
	{
		MultimeterDialAngleDeg = ActiveDetent.AngleDeg;
	}

	const FMultimeterReading& R = bMultimeterHold ? HeldMultimeterReading : Meter->GetCurrentReading();

	const FLinearColor HolsterAmber(0.95f, 0.42f, 0.03f, 0.98f);
	const FLinearColor HolsterDark(0.68f, 0.28f, 0.02f, 0.98f);
	const FLinearColor ChassisBlack(0.055f, 0.062f, 0.075f, 0.98f);
	const FLinearColor ChassisPanel(0.085f, 0.095f, 0.112f, 0.98f);
	const FLinearColor AlertRed(1.00f, 0.18f, 0.14f, 1.0f);
	const FLinearColor Unit01Green(0.16f, 0.98f, 0.50f, 1.0f);
	const FLinearColor TokyoTeal(0.16f, 0.84f, 0.96f, 1.0f);
	const FLinearColor TextPrimary(0.94f, 0.96f, 0.97f, 1.0f);
	const FLinearColor TextMuted(0.64f, 0.72f, 0.78f, 1.0f);
	const FLinearColor BrassColor(0.86f, 0.68f, 0.24f, 1.0f);

	const bool bBeep = R.bContinuityBeep;
	const bool bLiveResistWarn = R.bPoweredWarning || (bBoardPowered && (ActiveMode == EMultimeterMode::Resistance || ActiveMode == EMultimeterMode::Continuity || ActiveMode == EMultimeterMode::Diode || ActiveMode == EMultimeterMode::Capacitance));
	const bool bHoldingBlack = (Meter->GetActiveLead() == EMultimeterActiveLead::Black);

	const float AvailH = FMath::Max(200.0f, HotbarTopY - (LoupeBottomY + 10.0f) - 10.0f);
	constexpr float BaseW = 392.0f;
	constexpr float BaseFullH = 556.0f;
	constexpr float BaseMiniH = 152.0f;
	const float S = bMultimeterMinimized
		? FMath::Clamp(UIScale, 0.82f, 1.25f)
		: FMath::Clamp(FMath::Min(UIScale, AvailH / BaseFullH), 0.66f, 1.25f);

	const float MPW = BaseW * S;
	const float MPH = (bMultimeterMinimized ? BaseMiniH : BaseFullH) * S;
	const float MPX = ScreenW - MPW - 24.0f * UIScale;
	const float MPY = FMath::Clamp(LoupeBottomY + 10.0f, 12.0f, FMath::Max(12.0f, HotbarTopY - MPH - 8.0f));
	MultimeterPanelRect = { FVector2D(MPX, MPY), FVector2D(MPX + MPW, MPY + MPH) };

	float MouseX = -1000.0f;
	float MouseY = -1000.0f;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
	}
	const FVector2D MousePos(MouseX, MouseY);

	// Soft drop shadow + Rugged Amber Rubber Holster + Inner Charcoal Chassis
	DrawChamferedRect(MPX + 3.0f * S, MPY + 4.0f * S, MPW, MPH, 16.0f * S, FLinearColor(0.0f, 0.0f, 0.0f, 0.55f));
	DrawChamferedRect(MPX, MPY, MPW, MPH, 16.0f * S, HolsterAmber);
	// Rubber grip side indents
	const float GripY0 = MPY + 60.0f * S;
	const float GripCount = bMultimeterMinimized ? 2 : 7;
	for (int32 i = 0; i < GripCount; ++i)
	{
		const float GY = GripY0 + i * 52.0f * S;
		if (GY + 26.0f * S < MPY + MPH - 28.0f * S)
		{
			DrawRect(HolsterDark, MPX, GY, 4.0f * S, 24.0f * S);
			DrawRect(HolsterDark, MPX + MPW - 4.0f * S, GY, 4.0f * S, 24.0f * S);
		}
	}
	const float Inset = 6.0f * S;
	DrawChamferedRect(MPX + Inset, MPY + Inset, MPW - Inset * 2.0f, MPH - Inset * 2.0f, 12.0f * S, ChassisBlack);

	const float InnerX = MPX + 14.0f * S;
	const float InnerW = MPW - 28.0f * S;
	float CurY = MPY + 11.0f * S;

	// Fonts scaled smoothly with S (minimum floor so text stays readable even at 720p)
	const FSlateFontInfo BrandFont = MakeHUDFont(BaseFont, FMath::Max(11.0f, 13.5f * S), true);
	const FSlateFontInfo MicroFont = MakeHUDFont(BaseFont, FMath::Max(9.5f, 10.5f * S), true);
	const FSlateFontInfo AnnuncFont = MakeHUDFont(BaseFont, FMath::Max(9.5f, 10.8f * S), true);
	const FSlateFontInfo ValueFont = MakeHUDFont(BaseFont, FMath::Max(20.0f, 29.0f * S), true, true);
	const FSlateFontInfo HintFont = MakeHUDFont(BaseFont, FMath::Max(10.0f, 11.8f * S), true);
	const FSlateFontInfo BtnFont = MakeHUDFont(BaseFont, FMath::Max(9.5f, 11.0f * S), true);
	const FSlateFontInfo DialFont = MakeHUDFont(BaseFont, FMath::Max(9.5f, 11.0f * S), true);
	const FSlateFontInfo JackTitleFont = MakeHUDFont(BaseFont, FMath::Max(9.5f, 10.8f * S), true);
	const FSlateFontInfo JackNetFont = MakeHUDFont(BaseFont, FMath::Max(10.0f, 11.5f * S), true);

	// 1. Top Nameplate Bar
	DrawHUDText(TEXT("NERV-DMM 87V"), HolsterAmber, InnerX, CurY + 2.0f * S, BrandFont);
	const FVector2D BrandSz = MeasureHUDText(TEXT("NERV-DMM 87V"), BrandFont);
	DrawHUDText(TEXT("TRUE RMS"), TextMuted, InnerX + BrandSz.X + 10.0f * S, CurY + 5.0f * S, MicroFont);

	// Board Power LED dot
	const FVector2D LedPos(MPX + MPW - 58.0f * S, CurY + 12.0f * S);
	DrawFilledCircle(LedPos, 6.0f * S, FLinearColor(0.02f, 0.02f, 0.03f, 1.0f), 16);
	DrawFilledCircle(LedPos, 4.2f * S, bBoardPowered ? Unit01Green : FLinearColor(0.28f, 0.08f, 0.08f, 1.0f), 16);
	if (bBoardPowered)
	{
		DrawCircleRing(LedPos, 4.5f * S, 7.2f * S, Unit01Green * FLinearColor(1, 1, 1, 0.35f), 16);
	}

	// Minimize / Expand button
	const float MinBtnW = 28.0f * S;
	const float MinBtnH = 22.0f * S;
	const float MinBtnX = InnerX + InnerW - MinBtnW;
	const float MinBtnY = CurY + 1.0f * S;
	MultimeterMinimizeButtonRect = { FVector2D(MinBtnX, MinBtnY), FVector2D(MinBtnX + MinBtnW, MinBtnY + MinBtnH) };
	const bool bMinHover = MultimeterMinimizeButtonRect.Contains(MousePos);
	DrawRect(bMinHover ? FLinearColor(0.22f, 0.25f, 0.30f, 1.0f) : ChassisPanel, MinBtnX, MinBtnY, MinBtnW, MinBtnH);
	DrawRect(HolsterAmber * FLinearColor(1, 1, 1, bMinHover ? 0.9f : 0.4f), MinBtnX, MinBtnY + MinBtnH - 1.5f * S, MinBtnW, 1.5f * S);
	DrawHUDTextCentered(bMultimeterMinimized ? TEXT("+") : TEXT("-"), bMinHover ? FLinearColor::White : TextPrimary, MinBtnX, MinBtnY, MinBtnW, MinBtnH, BrandFont, false);

	CurY += 29.0f * S;

	// 2. Recessed Backlit LCD Screen
	const float LCDH = (bMultimeterMinimized ? 100.0f : 142.0f) * S;
	const FLinearColor LCDFrameColor(0.16f, 0.18f, 0.21f, 1.0f);
	const FLinearColor LCDBg = bBeep
		? FLinearColor(0.13f, 0.032f, 0.030f, 0.99f)
		: (bLiveResistWarn ? FLinearColor(0.12f, 0.068f, 0.020f, 0.99f) : FLinearColor(0.028f, 0.062f, 0.048f, 0.99f));
	const FLinearColor LCDAccent = bBeep ? AlertRed : (bLiveResistWarn ? HolsterAmber : Unit01Green);

	DrawChamferedRect(InnerX, CurY, InnerW, LCDH, 6.0f * S, LCDFrameColor);
	DrawChamferedRect(InnerX + 3.0f * S, CurY + 3.0f * S, InnerW - 6.0f * S, LCDH - 6.0f * S, 4.0f * S, LCDBg);
	// Subtle inner LCD glass top sheen
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.035f), InnerX + 6.0f * S, CurY + 4.0f * S, InnerW - 12.0f * S, LCDH * 0.28f);

	const float LCDInX = InnerX + 12.0f * S;
	const float LCDInW = InnerW - 24.0f * S;
	float LY = CurY + 8.0f * S;

	// LCD Top Annunciator Row
	const float AnnH = 19.0f * S;
	DrawRect(FLinearColor(0.05f, 0.12f, 0.09f, 0.90f), LCDInX, LY, 44.0f * S, AnnH);
	DrawHUDTextCentered(TEXT("AUTO"), LCDAccent * FLinearColor(1, 1, 1, 0.85f), LCDInX, LY, 44.0f * S, AnnH, AnnuncFont, false);

	const float ModePillX = LCDInX + 50.0f * S;
	const FVector2D ModeTxtSz = MeasureHUDText(ActiveDetent.Annunciator, AnnuncFont);
	const float ModePillW = ModeTxtSz.X + 28.0f * S;
	DrawRect(ActiveDetent.AccentColor * FLinearColor(1, 1, 1, 0.18f), ModePillX, LY, ModePillW, AnnH);
	DrawModeGlyph(ActiveMode, FVector2D(ModePillX + 11.0f * S, LY + AnnH * 0.5f), 12.0f * S, ActiveDetent.AccentColor);
	DrawHUDText(ActiveDetent.Annunciator, ActiveDetent.AccentColor, ModePillX + 21.0f * S, LY + (AnnH - ModeTxtSz.Y) * 0.5f, AnnuncFont, false);

	// Right-side status badges (HOLD / BEEP / LIVE PWR)
	float BadgeRightX = LCDInX + LCDInW;
	if (bBeep)
	{
		const float BW = 58.0f * S;
		BadgeRightX -= BW;
		DrawRect(AlertRed * FLinearColor(1, 1, 1, 0.30f), BadgeRightX, LY, BW, AnnH);
		DrawHUDTextCentered(TEXT("BEEP )))"), AlertRed, BadgeRightX, LY, BW, AnnH, AnnuncFont, false);
		BadgeRightX -= 5.0f * S;
	}
	else if (bLiveResistWarn)
	{
		const float BW = 68.0f * S;
		BadgeRightX -= BW;
		DrawRect(HolsterAmber * FLinearColor(1, 1, 1, 0.28f), BadgeRightX, LY, BW, AnnH);
		DrawHUDTextCentered(TEXT("LIVE PWR!"), HolsterAmber, BadgeRightX, LY, BW, AnnH, AnnuncFont, false);
		BadgeRightX -= 5.0f * S;
	}
	const float HoldBW = 46.0f * S;
	BadgeRightX -= HoldBW;
	DrawRect(bMultimeterHold ? HolsterAmber : FLinearColor(0.08f, 0.14f, 0.11f, 0.55f), BadgeRightX, LY, HoldBW, AnnH);
	DrawHUDTextCentered(TEXT("HOLD"), bMultimeterHold ? FLinearColor(0.02f, 0.02f, 0.02f, 1.0f) : FLinearColor(0.24f, 0.38f, 0.32f, 0.65f), BadgeRightX, LY, HoldBW, AnnH, AnnuncFont, false);

	LY += 25.0f * S;

	// Main Large Monospaced Digital Value
	const FString DisplayStr = R.FormattedDisplay;
	const FVector2D ValSz = MeasureHUDText(DisplayStr, ValueFont);
	const float ValX = LCDInX + FMath::Max(0.0f, LCDInW - ValSz.X - 4.0f * S);
	// Faint ghost background shadow for LCD realism
	DrawHUDText(DisplayStr, LCDAccent * FLinearColor(1, 1, 1, 0.16f), ValX + 1.5f * S, LY + 1.5f * S, ValueFont, false);
	DrawHUDText(DisplayStr, LCDAccent, ValX, LY, ValueFont, false);
	// Active lead marker on far left of numeric area
	const FString LeadTag = bHoldingBlack ? TEXT("COM") : TEXT("RED+");
	const FLinearColor LeadCol = bHoldingBlack ? TokyoTeal : AlertRed;
	DrawHUDText(LeadTag, LeadCol, LCDInX, LY + (ValSz.Y - MeasureHUDText(LeadTag, MicroFont).Y) * 0.5f, MicroFont, false);

	LY += 46.0f * S;

	if (!bMultimeterMinimized)
	{
		// 24-Segment Live Analog Bargraph + 0..40 Scale
		constexpr int32 NumSegs = 24;
		const float BarFrac = ComputeBargraphFraction(R);
		const int32 LitSegs = FMath::RoundToInt(BarFrac * NumSegs);
		const float SegGap = 2.0f * S;
		const float SegW = (LCDInW - (NumSegs - 1) * SegGap) / NumSegs;
		const float SegH = 11.0f * S;
		for (int32 i = 0; i < NumSegs; ++i)
		{
			const float SX = LCDInX + i * (SegW + SegGap);
			const bool bLit = (i < LitSegs);
			const FLinearColor SegCol = bLit
				? LCDAccent
				: FLinearColor(0.09f, 0.17f, 0.13f, 0.55f);
			DrawRect(SegCol, SX, LY + (bLit ? 0.0f : 1.5f * S), SegW, bLit ? SegH : SegH - 2.5f * S);
		}
		LY += SegH + 3.0f * S;

		// Scale ticks: 0, 10, 20, 30, 40
		const FSlateFontInfo ScaleFont = MakeHUDFont(BaseFont, FMath::Max(8.5f, 9.2f * S), true);
		const TCHAR* ScaleLabels[5] = { TEXT("0"), TEXT("10"), TEXT("20"), TEXT("30"), TEXT("40") };
		for (int32 i = 0; i < 5; ++i)
		{
			const float Frac = i * 0.25f;
			const float TX = LCDInX + Frac * LCDInW;
			DrawRect(LCDAccent * FLinearColor(1, 1, 1, 0.45f), TX - 0.5f, LY, 1.0f, 3.0f * S);
			const FVector2D LSz = MeasureHUDText(ScaleLabels[i], ScaleFont);
			const float LabelX = FMath::Clamp(TX - LSz.X * 0.5f, LCDInX, LCDInX + LCDInW - LSz.X);
			DrawHUDText(ScaleLabels[i], TextMuted * FLinearColor(1, 1, 1, 0.78f), LabelX, LY + 3.0f * S, ScaleFont, false);
		}
		LY += 17.0f * S;

		// Diagnostic hint line inside bottom of LCD
		const FString HintStr = TruncateHUDText(R.DiagnosticHint, LCDInW, HintFont);
		DrawHUDText(HintStr, (bBeep || bLiveResistWarn) ? LCDAccent : TokyoTeal, LCDInX, LY, HintFont, false);
	}
	else
	{
		const FString HintStr = TruncateHUDText(R.DiagnosticHint, LCDInW, HintFont);
		DrawHUDText(HintStr, (bBeep || bLiveResistWarn) ? LCDAccent : TokyoTeal, LCDInX, LY, HintFont, false);
		return;
	}

	CurY += LCDH + 8.0f * S;

	// 3. Four Tactile Soft-Key Function Buttons: HOLD | SWAP [X] | GND [G] | PWR [P]
	const float BtnGap = 6.0f * S;
	const float BtnW = (InnerW - BtnGap * 3.0f) / 4.0f;
	const float BtnH = 34.0f * S;
	struct FSoftKeyDef
	{
		const TCHAR* Label;
		FLinearColor Accent;
		bool bLit;
		FUIHitRect* OutRect;
	};
	const FSoftKeyDef SoftKeys[4] = {
		{ bMultimeterHold ? TEXT("HELD") : TEXT("HOLD"), HolsterAmber, bMultimeterHold, &MultimeterHoldButtonRect },
		{ bHoldingBlack ? TEXT("COM [X]") : TEXT("RED [X]"), bHoldingBlack ? TokyoTeal : AlertRed, true, &MultimeterSwapButtonRect },
		{ TEXT("GND [G]"), TokyoTeal, (R.BlackNet == TEXT("/GND") || R.BlackNet == TEXT("GND")), &MultimeterGndButtonRect },
		{ bBoardPowered ? TEXT("PWR ON") : TEXT("PWR OFF"), bBoardPowered ? Unit01Green : AlertRed, bBoardPowered, &MultimeterPowerButtonRect },
	};
	for (int32 i = 0; i < 4; ++i)
	{
		const float BX = InnerX + i * (BtnW + BtnGap);
		FUIHitRect BR{ FVector2D(BX, CurY), FVector2D(BX + BtnW, CurY + BtnH) };
		*SoftKeys[i].OutRect = BR;
		const bool bHov = BR.Contains(MousePos);
		const FLinearColor Bg = bHov
			? (SoftKeys[i].Accent * FLinearColor(0.32f, 0.32f, 0.32f, 0.98f))
			: (SoftKeys[i].bLit ? (SoftKeys[i].Accent * FLinearColor(0.16f, 0.16f, 0.16f, 0.98f)) : ChassisPanel);
		DrawChamferedRect(BX, CurY, BtnW, BtnH, 4.0f * S, Bg);
		DrawRect(SoftKeys[i].Accent * FLinearColor(1, 1, 1, bHov ? 1.0f : (SoftKeys[i].bLit ? 0.78f : 0.35f)), BX + 3.0f * S, CurY + BtnH - 2.5f * S, BtnW - 6.0f * S, 2.5f * S);
		DrawHUDTextCentered(SoftKeys[i].Label, bHov ? FLinearColor::White : (SoftKeys[i].bLit ? SoftKeys[i].Accent : TextPrimary), BX, CurY, BtnW, BtnH - 2.0f * S, BtnFont, true);
	}

	CurY += BtnH + 8.0f * S;

	// 4. Interactive Rotary Range Dialer Section
	const float DialSectionH = 196.0f * S;
	const FVector2D DialCenter(MPX + MPW * 0.5f, CurY + 114.0f * S);
	const float KnobR = 44.0f * S;
	const float RingInnerR = 54.0f * S;
	const float RingOuterR = 62.0f * S;
	MultimeterDialCenter = DialCenter;
	MultimeterDialKnobRadius = KnobR;
	MultimeterDialOuterRadius = RingOuterR;

	// Subtle recessed circular well behind the dial
	DrawFilledCircle(DialCenter, RingOuterR + 4.0f * S, FLinearColor(0.032f, 0.036f, 0.044f, 0.98f), 40);
	DrawCircleRing(DialCenter, RingOuterR - 1.5f * S, RingOuterR + 0.5f * S, FLinearColor(0.22f, 0.25f, 0.30f, 0.85f), 48, -205.0f, 25.0f);
	DrawCircleRing(DialCenter, RingInnerR, RingOuterR - 3.0f * S, HolsterAmber * FLinearColor(1, 1, 1, 0.22f), 48, -200.0f, 20.0f);

	// 7 Detent tick marks + clickable mode pills with custom vector glyphs
	for (int32 i = 0; i < UE_ARRAY_COUNT(GMultimeterDetents); ++i)
	{
		const FMultimeterDetentDef& D = GMultimeterDetents[i];
		const bool bIsSel = (D.Mode == ActiveMode);
		const float Rad = FMath::DegreesToRadians(D.AngleDeg);
		const FVector2D Dir(FMath::Cos(Rad), FMath::Sin(Rad));

		// Compute label pill size & anchored position around the arc (guaranteed no overlap)
		const FVector2D LblSz = MeasureHUDText(D.ShortLabel, DialFont);
		const float GlyphSz = 12.5f * S;
		const float PillW = GlyphSz + 5.0f * S + LblSz.X + 14.0f * S;
		const float PillH = 26.0f * S;
		float PillX = DialCenter.X - PillW * 0.5f;
		float PillY = DialCenter.Y - PillH * 0.5f;

		switch (D.Mode)
		{
		case EMultimeterMode::DCVolts:
			PillX = DialCenter.X - RingOuterR - 12.0f * S - PillW;
			PillY = DialCenter.Y + 4.0f * S;
			break;
		case EMultimeterMode::ACVolts:
			PillX = DialCenter.X - RingOuterR - 14.0f * S - PillW;
			PillY = DialCenter.Y - 38.0f * S;
			break;
		case EMultimeterMode::Resistance:
			PillX = DialCenter.X - 42.0f * S - PillW;
			PillY = DialCenter.Y - 82.0f * S;
			break;
		case EMultimeterMode::Continuity:
			PillX = DialCenter.X - PillW * 0.5f;
			PillY = DialCenter.Y - RingOuterR - PillH - 22.0f * S;
			break;
		case EMultimeterMode::Diode:
			PillX = DialCenter.X + 42.0f * S;
			PillY = DialCenter.Y - 82.0f * S;
			break;
		case EMultimeterMode::Capacitance:
			PillX = DialCenter.X + RingOuterR + 14.0f * S;
			PillY = DialCenter.Y - 38.0f * S;
			break;
		case EMultimeterMode::Frequency:
			PillX = DialCenter.X + RingOuterR + 12.0f * S;
			PillY = DialCenter.Y + 4.0f * S;
			break;
		default:
			break;
		}
		PillX = FMath::Clamp(PillX, InnerX, InnerX + InnerW - PillW);

		FUIHitRect MR{ FVector2D(PillX, PillY), FVector2D(PillX + PillW, PillY + PillH) };
		MultimeterModeHitRects.Add(TPair<EMultimeterMode, FUIHitRect>(D.Mode, MR));
		const bool bHover = MR.Contains(MousePos);

		// Radial detent tick mark from inner bezel outward
		DrawThickLine(
			DialCenter + Dir * (RingInnerR - 3.0f * S),
			DialCenter + Dir * (RingOuterR + (bIsSel ? 7.0f * S : 4.0f * S)),
			(bIsSel || bHover) ? D.AccentColor : TextMuted * FLinearColor(1, 1, 1, 0.55f),
			bIsSel ? (3.5f * S) : (2.0f * S));

		// Mode pill background & highlight
		const FLinearColor PillBg = bIsSel
			? (D.AccentColor * FLinearColor(0.24f, 0.24f, 0.24f, 0.98f))
			: (bHover ? FLinearColor(0.14f, 0.16f, 0.20f, 0.98f) : FLinearColor(0.07f, 0.08f, 0.10f, 0.72f));
		DrawChamferedRect(PillX, PillY, PillW, PillH, 4.0f * S, PillBg);
		if (bIsSel || bHover)
		{
			DrawRect(D.AccentColor, PillX + 2.0f * S, PillY + PillH - 2.0f * S, PillW - 4.0f * S, 2.0f * S);
		}
		const FLinearColor FG = bIsSel ? D.AccentColor : (bHover ? FLinearColor::White : TextMuted);
		DrawModeGlyph(D.Mode, FVector2D(PillX + 7.0f * S + GlyphSz * 0.5f, PillY + PillH * 0.5f - 0.5f * S), GlyphSz, FG);
		DrawHUDText(D.ShortLabel, FG, PillX + 7.0f * S + GlyphSz + 5.0f * S, PillY + (PillH - LblSz.Y) * 0.5f - 0.5f * S, DialFont, true);
	}

	// Physical Rotary Knob (drop shadow + beveled skirt + inner cap + pointer bar)
	DrawFilledCircle(DialCenter + FVector2D(2.0f * S, 3.0f * S), KnobR + 2.0f * S, FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), 36);
	DrawFilledCircle(DialCenter, KnobR + 1.5f * S, FLinearColor(0.16f, 0.18f, 0.22f, 1.0f), 36);
	DrawFilledCircle(DialCenter, KnobR - 1.5f * S, FLinearColor(0.065f, 0.072f, 0.086f, 1.0f), 36);
	DrawCircleRing(DialCenter, KnobR - 4.0f * S, KnobR - 2.0f * S, HolsterAmber * FLinearColor(1, 1, 1, 0.55f), 36);

	// Subtle knurl notches around the knob perimeter rotating with dial
	for (int32 i = 0; i < 16; ++i)
	{
		const float A = FMath::DegreesToRadians(MultimeterDialAngleDeg + i * 22.5f);
		const FVector2D ND(FMath::Cos(A), FMath::Sin(A));
		DrawThickLine(DialCenter + ND * (KnobR - 5.5f * S), DialCenter + ND * (KnobR - 1.0f * S), FLinearColor(0.22f, 0.24f, 0.29f, 0.55f), 1.5f * S);
	}

	// Tapered center pointer ridge bar rotated to MultimeterDialAngleDeg
	const float PRad = FMath::DegreesToRadians(MultimeterDialAngleDeg);
	const FVector2D Fwd(FMath::Cos(PRad), FMath::Sin(PRad));
	const FVector2D Right(-Fwd.Y, Fwd.X);
	const float BackLen = KnobR * 0.80f;
	const float FrontLen = KnobR * 0.96f;
	const float BackHW = 8.5f * S;
	const float FrontHW = 5.5f * S;
	DrawFilledQuad(
		DialCenter - Fwd * BackLen - Right * BackHW,
		DialCenter + Fwd * FrontLen - Right * FrontHW,
		DialCenter + Fwd * FrontLen + Right * FrontHW,
		DialCenter - Fwd * BackLen + Right * BackHW,
		FLinearColor(0.16f, 0.18f, 0.22f, 1.0f));
	// Highlight bevel ridge down the center
	DrawFilledQuad(
		DialCenter - Fwd * (BackLen * 0.86f) - Right * (BackHW * 0.45f),
		DialCenter + Fwd * (FrontLen * 0.90f) - Right * (FrontHW * 0.42f),
		DialCenter + Fwd * (FrontLen * 0.90f) + Right * (FrontHW * 0.42f),
		DialCenter - Fwd * (BackLen * 0.86f) + Right * (BackHW * 0.45f),
		FLinearColor(0.24f, 0.27f, 0.32f, 1.0f));
	// Glowing amber pointer indicator bar at the pointing tip
	DrawThickLine(
		DialCenter + Fwd * (KnobR * 0.30f),
		DialCenter + Fwd * (KnobR * 0.94f),
		ActiveDetent.AccentColor,
		4.2f * S);
	DrawFilledCircle(DialCenter, 8.0f * S, FLinearColor(0.10f, 0.11f, 0.14f, 1.0f), 18);
	DrawFilledCircle(DialCenter, 3.8f * S, ActiveDetent.AccentColor * FLinearColor(1, 1, 1, 0.85f), 16);

	CurY += DialSectionH - 2.0f * S;

	// 5. Bottom Banana Jack Terminal Strip (COM (-) & V Ω ))) (+))
	DrawRect(HolsterAmber * FLinearColor(1, 1, 1, 0.35f), InnerX, CurY, InnerW, 1.5f * S);
	DrawHUDTextCentered(TEXT("CAT III 1000V  •  FUSED"), TextMuted * FLinearColor(1, 1, 1, 0.82f), InnerX, CurY + 2.0f * S, InnerW, 18.0f * S, MicroFont, false);
	CurY += 20.0f * S;

	auto FormatLeadShort = [](FName Net, EProbeContactKind Kind, const TCHAR* Unplaced) -> FString
	{
		if (!Net.IsNone()) return Net.ToString();
		if (Kind == EProbeContactKind::NoConnectPin) return TEXT("NC");
		if (Kind != EProbeContactKind::None) return TEXT("INSULATED");
		return Unplaced;
	};

	const float JackGap = 10.0f * S;
	const float JackW = (InnerW - JackGap) * 0.5f;
	const float JackH = 56.0f * S;

	auto DrawBananaJackCard = [&](float JX, const TCHAR* PortLabel, const FString& NetStr, const FLinearColor& PortCol, bool bActiveLead, FUIHitRect& OutRect)
	{
		OutRect = { FVector2D(JX, CurY), FVector2D(JX + JackW, CurY + JackH) };
		const bool bHov = OutRect.Contains(MousePos);
		DrawChamferedRect(JX, CurY, JackW, JackH, 6.0f * S, bActiveLead ? (PortCol * FLinearColor(0.18f, 0.18f, 0.18f, 0.98f)) : (bHov ? FLinearColor(0.12f, 0.14f, 0.17f, 0.98f) : ChassisPanel));
		if (bActiveLead || bHov)
		{
			DrawRect(PortCol, JX + 4.0f * S, CurY + JackH - 2.5f * S, JackW - 8.0f * S, 2.5f * S);
		}
		const FVector2D HoleCenter(JX + 26.0f * S, CurY + JackH * 0.5f);
		if (bActiveLead)
		{
			DrawCircleRing(HoleCenter, 16.0f * S, 19.5f * S, PortCol * FLinearColor(1, 1, 1, 0.50f), 24);
		}
		DrawFilledCircle(HoleCenter, 15.5f * S, PortCol * FLinearColor(0.85f, 0.85f, 0.85f, 1.0f), 24);
		DrawFilledCircle(HoleCenter, 11.2f * S, FLinearColor(0.02f, 0.022f, 0.028f, 1.0f), 20);
		DrawCircleRing(HoleCenter, 6.5f * S, 9.2f * S, BrassColor * FLinearColor(1, 1, 1, 0.85f), 20);
		DrawFilledCircle(HoleCenter, 6.2f * S, FLinearColor(0.01f, 0.01f, 0.012f, 1.0f), 16);

		const float TX = JX + 50.0f * S;
		const float MaxTW = JackW - 56.0f * S;
		DrawHUDText(PortLabel, bActiveLead ? PortCol : TextMuted, TX, CurY + 9.0f * S, JackTitleFont, true);
		DrawHUDText(TruncateHUDText(NetStr, MaxTW, JackNetFont), bActiveLead ? FLinearColor::White : TextPrimary, TX, CurY + 29.0f * S, JackNetFont, true);
	};

	DrawBananaJackCard(
		InnerX,
		TEXT("COM (-)"),
		FormatLeadShort(R.BlackNet, R.BlackContactKind, TEXT("UNCLIPPED")),
		TokyoTeal,
		bHoldingBlack,
		MultimeterComJackRect);

	DrawBananaJackCard(
		InnerX + JackW + JackGap,
		TEXT("V Ω ))) (+)"),
		FormatLeadShort(R.RedNet, R.RedContactKind, TEXT("---")),
		AlertRed,
		!bHoldingBlack,
		MultimeterRedJackRect);

	CurY += JackH + 5.0f * S;
	DrawHUDTextCentered(
		TEXT("Click/Drag/Scroll Dial: Mode  |  LMB: Place  |  MMB: Angle"),
		TextMuted * FLinearColor(1, 1, 1, 0.85f),
		InnerX, CurY, InnerW, 18.0f * S, MicroFont, false);
}

// ============================================================================
// Left-Side Board Bay Navigation
// ============================================================================

void AWorkbenchHUD::DrawMiniPCBPreview(float X, float Y, float W, float H, EMotherboardProfile Profile, bool bActive)
{
	const FLinearColor FrameBg(0.01f, 0.012f, 0.016f, 0.96f);
	DrawRect(FrameBg, X, Y, W, H);

	if (Profile == EMotherboardProfile::NES_CPU_07)
	{
		const FLinearColor PcbGreen(0.06f, 0.34f, 0.20f, 1.0f);
		const FLinearColor PcbEdge(0.14f, 0.62f, 0.36f, 1.0f);
		const FLinearColor Gold(0.90f, 0.72f, 0.22f, 1.0f);
		const FLinearColor RfMetal(0.62f, 0.65f, 0.68f, 1.0f);

		const float PX = X + 5.0f;
		const float PY = Y + 6.0f;
		const float PW = W - 10.0f;
		const float PH = H - 12.0f;

		DrawRect(PcbGreen, PX, PY, PW, PH);
		DrawRect(PcbEdge, PX, PY, PW, 1.5f);
		DrawRect(PcbEdge, PX, PY + PH - 1.5f, PW, 1.5f);
		DrawRect(FrameBg, PX, PY + PH * 0.76f, PW * 0.14f, PH * 0.26f);
		DrawRect(Gold, PX + PW * 0.18f, PY + PH - 5.0f, PW * 0.44f, 4.0f);
		DrawRect(FLinearColor(0.06f, 0.07f, 0.08f, 1.0f), PX + PW * 0.20f, PY + PH * 0.22f, PW * 0.18f, PH * 0.34f);
		DrawRect(FLinearColor(0.06f, 0.07f, 0.08f, 1.0f), PX + PW * 0.44f, PY + PH * 0.22f, PW * 0.16f, PH * 0.30f);
		DrawRect(RfMetal, PX + PW * 0.68f, PY + PH * 0.50f, PW * 0.26f, PH * 0.40f);
	}
	else
	{
		const FLinearColor PcbBlack(0.07f, 0.08f, 0.10f, 1.0f);
		const FLinearColor Crimson(0.92f, 0.14f, 0.20f, 1.0f);
		const FLinearColor Silver(0.72f, 0.76f, 0.80f, 1.0f);
		const FLinearColor Armor(0.16f, 0.18f, 0.22f, 1.0f);

		const float PX = X + 5.0f;
		const float PY = Y + 5.0f;
		const float PW = W - 10.0f;
		const float PH = H - 10.0f;

		DrawRect(PcbBlack, PX, PY, PW, PH);
		DrawRect(bActive ? Crimson : FLinearColor(0.32f, 0.34f, 0.40f, 1.0f), PX, PY, PW, 1.5f);
		DrawRect(Armor, PX + 1.0f, PY + 1.0f, PW * 0.18f, PH * 0.48f);
		DrawRect(Armor, PX + PW * 0.20f, PY + 1.0f, PW * 0.34f, PH * 0.14f);
		DrawRect(Crimson, PX + PW * 0.06f, PY + PH * 0.14f, 2.5f, PH * 0.24f);
		DrawRect(Silver, PX + PW * 0.26f, PY + PH * 0.22f, PW * 0.24f, PH * 0.26f);
		for (int32 i = 0; i < 4; ++i)
		{
			DrawRect(FLinearColor(0.28f, 0.30f, 0.34f, 1.0f), PX + PW * (0.58f + i * 0.065f), PY + PH * 0.14f, 2.0f, PH * 0.42f);
		}
		DrawRect(Silver, PX + PW * 0.20f, PY + PH * 0.64f, PW * 0.44f, 3.0f);
		DrawRect(Armor, PX + PW * 0.62f, PY + PH * 0.62f, PW * 0.28f, PH * 0.30f);
		DrawRect(Crimson, PX + PW * 0.65f, PY + PH * 0.76f, PW * 0.22f, 2.0f);
		DrawRect(FLinearColor(0.20f, 0.22f, 0.26f, 1.0f), PX + PW * 0.89f, PY + PH * 0.20f, 4.0f, PH * 0.36f);
	}
}

void AWorkbenchHUD::DrawBoardBayNavigation(
	float ScreenW,
	float ScreenH,
	float UIScale,
	const AWorkbenchPlayerController* PC,
	EMotherboardProfile ActiveProfile,
	const FLinearColor& ActiveAccent,
	UFont* BaseFont)
{
	const float DT = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
	const float TargetAlpha = bBoardNavOpen ? 1.0f : 0.0f;
	DrawerAnimAlpha = FMath::FInterpTo(DrawerAnimAlpha, TargetAlpha, DT, 12.0f);
	if (FMath::Abs(DrawerAnimAlpha - TargetAlpha) < 0.002f)
	{
		DrawerAnimAlpha = TargetAlpha;
	}

	const FLinearColor PanelBg(0.015f, 0.018f, 0.024f, 0.94f);
	const FLinearColor NervAmber(1.0f, 0.42f, 0.02f, 0.96f);
	const FLinearColor TextPrimary(0.94f, 0.96f, 0.97f, 1.0f);
	const FLinearColor TextMuted(0.66f, 0.74f, 0.80f, 1.0f);

	const FSlateFontInfo TitleFont = MakeHUDFont(BaseFont, 15.0f * UIScale, true);
	const FSlateFontInfo CardTitleFont = MakeHUDFont(BaseFont, 14.5f * UIScale, true);
	const FSlateFontInfo BodyFont = MakeHUDFont(BaseFont, 12.0f * UIScale, false);
	const FSlateFontInfo BadgeFont = MakeHUDFont(BaseFont, 11.5f * UIScale, true);
	const FSlateFontInfo ButtonFont = MakeHUDFont(BaseFont, 13.0f * UIScale, true);
	const FSlateFontInfo PeekFont = MakeHUDFont(BaseFont, 13.5f * UIScale, true);

	float MouseX = -1000.0f;
	float MouseY = -1000.0f;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
	}
	const FVector2D MousePos(MouseX, MouseY);

	const TArray<FMotherboardInfo> Boards = AMotherboardActor::GetAvailableMotherboards();
	RailTabRects.Reset();
	BoardCardRects.Reset();
	ToggleButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };

	// Slim left-edge Quick-Rail
	const float RailY = 22.0f;
	const float RailW = 64.0f * UIScale;
	const float TabH = 68.0f * UIScale;
	const float TabGap = 6.0f * UIScale;

	if (DrawerAnimAlpha < 0.85f && ProblemsDrawerAnimAlpha < 0.85f && BrightnessDrawerAnimAlpha < 0.85f)
	{
		const float RailAlpha = 1.0f - FMath::Clamp(FMath::Max3(DrawerAnimAlpha, ProblemsDrawerAnimAlpha, BrightnessDrawerAnimAlpha) / 0.85f, 0.0f, 1.0f);
		for (int32 i = 0; i < Boards.Num(); ++i)
		{
			const FMotherboardInfo& Info = Boards[i];
			const bool bIsActive = (Info.Profile == ActiveProfile);
			const float TY = RailY + i * (TabH + TabGap);
			const float TX = 0.0f - (1.0f - RailAlpha) * RailW;

			FUIHitRect TabRect{ FVector2D(TX, TY), FVector2D(TX + RailW, TY + TabH) };
			RailTabRects.Add(TPair<EMotherboardProfile, FUIHitRect>(Info.Profile, TabRect));
			const bool bTabHover = TabRect.Contains(MousePos);

			DrawRect(FLinearColor(0.015f, 0.018f, 0.024f, (bIsActive || bTabHover ? 0.96f : 0.88f) * RailAlpha), TX, TY, RailW, TabH);
			DrawRect(Info.AccentColor * FLinearColor(1, 1, 1, (bIsActive || bTabHover ? 1.0f : 0.45f) * RailAlpha), TX, TY, bIsActive ? 4.5f : 2.5f, TabH);
			DrawRect(Info.AccentColor * FLinearColor(1, 1, 1, 0.25f * RailAlpha), TX, TY + TabH - 1.0f, RailW, 1.0f);

			DrawHUDTextCentered(Info.ShortCode, (bIsActive || bTabHover ? Info.AccentColor : TextMuted) * FLinearColor(1, 1, 1, RailAlpha), TX, TY + 2.0f * UIScale, RailW, 20.0f * UIScale, BadgeFont);
			DrawMiniPCBPreview(TX + 10.0f * UIScale, TY + 25.0f * UIScale, RailW - 20.0f * UIScale, TabH - 33.0f * UIScale, Info.Profile, bIsActive);

			if (bTabHover && RailAlpha > 0.6f)
			{
				const FString PeekStr = bIsActive
					? FString::Printf(TEXT("%s // %s  [ACTIVE]"), *Info.ShortCode, *Info.DisplayName)
					: FString::Printf(TEXT("%s // %s  — Click to Swap"), *Info.ShortCode, *Info.DisplayName);
				const FVector2D TSz = MeasureHUDText(PeekStr, PeekFont);
				const float PX = RailW + 8.0f;
				const float PH = TSz.Y + 16.0f * UIScale;
				const float PY = TY + (TabH - PH) * 0.5f;
				DrawRect(PanelBg, PX, PY, TSz.X + 26.0f * UIScale, PH);
				DrawRect(Info.AccentColor, PX, PY, 3.5f, PH);
				DrawHUDText(PeekStr, bIsActive ? Info.AccentColor : TextPrimary, PX + 13.0f * UIScale, PY + 8.0f * UIScale, PeekFont);
			}
		}
	}

	// Slide-Out Left Board Bay Drawer
	const float DrawerW = FMath::Min(460.0f * UIScale, ScreenW * 0.44f);
	const float CardH = 134.0f * UIScale;
	const float CardGap = 12.0f * UIScale;
	const float HeaderH = 46.0f * UIScale;
	const float FooterH = 56.0f * UIScale;
	const float DrawerH = HeaderH + (Boards.Num() * CardH) + ((Boards.Num() - 1) * CardGap) + 28.0f * UIScale + FooterH;
	const float DrawerY = 22.0f;
	const float DrawerX = FMath::Lerp(-DrawerW - 14.0f, 0.0f, DrawerAnimAlpha);

	DrawerPanelRect = { FVector2D(DrawerX, DrawerY), FVector2D(DrawerX + DrawerW, DrawerY + DrawerH) };

	if (DrawerAnimAlpha > 0.01f)
	{
		DrawRect(FLinearColor(0.012f, 0.015f, 0.020f, 0.96f), DrawerX, DrawerY, DrawerW, DrawerH);
		DrawRect(ActiveAccent, DrawerX + DrawerW - 2.5f, DrawerY, 2.5f, DrawerH);
		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.45f), DrawerX, DrawerY, DrawerW, 1.5f);
		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.45f), DrawerX, DrawerY + DrawerH - 1.5f, DrawerW, 1.5f);

		// Header
		DrawRect(FLinearColor(0.022f, 0.026f, 0.034f, 0.98f), DrawerX, DrawerY, DrawerW - 2.5f, HeaderH);
		DrawHUDText(TEXT("BENCH INVENTORY // BOARD BAY"), NervAmber, DrawerX + 16.0f * UIScale, DrawerY + (HeaderH - MeasureHUDText(TEXT("A"), TitleFont).Y) * 0.5f, TitleFont);

		const float CloseSz = 32.0f * UIScale;
		const float CX = DrawerX + DrawerW - CloseSz - 10.0f * UIScale;
		const float CY = DrawerY + (HeaderH - CloseSz) * 0.5f;
		CloseButtonRect = { FVector2D(CX, CY), FVector2D(CX + CloseSz, CY + CloseSz) };
		const bool bCloseHover = CloseButtonRect.Contains(MousePos);
		DrawRect(bCloseHover ? FLinearColor(0.45f, 0.06f, 0.06f, 0.96f) : FLinearColor(0.07f, 0.08f, 0.10f, 0.94f), CX, CY, CloseSz, CloseSz);
		DrawHUDTextCentered(TEXT("X"), bCloseHover ? FLinearColor::White : TextMuted, CX, CY, CloseSz, CloseSz, ButtonFont);

		// Board Cards
		for (int32 i = 0; i < Boards.Num(); ++i)
		{
			const FMotherboardInfo& Info = Boards[i];
			const bool bIsActive = (Info.Profile == ActiveProfile);
			const float CardX = DrawerX + 14.0f * UIScale;
			const float CardY = DrawerY + HeaderH + 14.0f * UIScale + i * (CardH + CardGap);
			const float CardW = DrawerW - 30.0f * UIScale;

			FUIHitRect CardRect{ FVector2D(CardX, CardY), FVector2D(CardX + CardW, CardY + CardH) };
			BoardCardRects.Add(TPair<EMotherboardProfile, FUIHitRect>(Info.Profile, CardRect));
			const bool bHover = CardRect.Contains(MousePos);

			const FLinearColor CardBg = bIsActive
				? FLinearColor(0.038f, 0.045f, 0.056f, 0.98f)
				: (bHover ? FLinearColor(0.048f, 0.056f, 0.070f, 0.98f) : FLinearColor(0.022f, 0.026f, 0.033f, 0.96f));
			DrawRect(CardBg, CardX, CardY, CardW, CardH);
			DrawRect(bIsActive || bHover ? Info.AccentColor : Info.AccentColor * FLinearColor(1, 1, 1, 0.35f), CardX, CardY, bIsActive ? 4.5f : 2.5f, CardH);
			if (bHover || bIsActive)
			{
				DrawRect(Info.AccentColor * FLinearColor(1, 1, 1, 0.38f), CardX, CardY, CardW, 1.0f);
				DrawRect(Info.AccentColor * FLinearColor(1, 1, 1, 0.38f), CardX, CardY + CardH - 1.0f, CardW, 1.0f);
			}

			const float PreviewW = 92.0f * UIScale;
			const float PreviewH = 74.0f * UIScale;
			DrawMiniPCBPreview(CardX + 12.0f * UIScale, CardY + 14.0f * UIScale, PreviewW, PreviewH, Info.Profile, bIsActive);
			DrawHUDTextCentered(Info.EraBadge, Info.AccentColor, CardX + 12.0f * UIScale, CardY + 94.0f * UIScale, PreviewW, 24.0f * UIScale, BadgeFont);

			const float TX = CardX + 118.0f * UIScale;
			const float MaxTW = CardW - 130.0f * UIScale;
			DrawHUDText(TruncateHUDText(Info.DisplayName, MaxTW, CardTitleFont), bIsActive ? FLinearColor::White : TextPrimary, TX, CardY + 12.0f * UIScale, CardTitleFont);
			DrawHUDText(TruncateHUDText(Info.Subtitle, MaxTW, BodyFont), TextMuted, TX, CardY + 37.0f * UIScale, BodyFont);
			DrawHUDText(TruncateHUDText(FString::Printf(TEXT("%s  •  %s"), *Info.DimensionsLabel, *Info.PartsSummary), MaxTW, BodyFont), TextMuted, TX, CardY + 59.0f * UIScale, BodyFont);
			DrawHUDText(TruncateHUDText(Info.SymptomBrief, MaxTW - 86.0f * UIScale, BodyFont), TextMuted, TX, CardY + 86.0f * UIScale, BodyFont);

			const FString BadgeText = bIsActive ? TEXT("ACTIVE") : TEXT("LOAD >");
			const float BW = 78.0f * UIScale;
			const float BH = 26.0f * UIScale;
			const float BX = CardX + CardW - BW - 10.0f * UIScale;
			const float BY = CardY + CardH - BH - 10.0f * UIScale;
			DrawRect(bIsActive ? Info.AccentColor * FLinearColor(1, 1, 1, 0.24f) : (bHover ? Info.AccentColor * FLinearColor(1, 1, 1, 0.35f) : FLinearColor(0.06f, 0.07f, 0.09f, 0.94f)), BX, BY, BW, BH);
			DrawHUDTextCentered(BadgeText, bIsActive || bHover ? Info.AccentColor : TextPrimary, BX, BY, BW, BH, BadgeFont);
		}

		// Footer: Prev / Next cycle buttons
		const float FY = DrawerY + DrawerH - FooterH;
		DrawRect(FLinearColor(0.020f, 0.024f, 0.032f, 0.98f), DrawerX, FY, DrawerW - 2.5f, FooterH - 1.5f);

		const float CyW = 120.0f * UIScale;
		const float CyH = 34.0f * UIScale;
		const float CyY = FY + (FooterH - CyH) * 0.5f;
		PrevButtonRect = { FVector2D(DrawerX + 14.0f * UIScale, CyY), FVector2D(DrawerX + 14.0f * UIScale + CyW, CyY + CyH) };
		NextButtonRect = { FVector2D(DrawerX + DrawerW - 16.0f * UIScale - CyW, CyY), FVector2D(DrawerX + DrawerW - 16.0f * UIScale, CyY + CyH) };
		const bool bPrevHover = PrevButtonRect.Contains(MousePos);
		const bool bNextHover = NextButtonRect.Contains(MousePos);

		DrawRect(bPrevHover ? FLinearColor(0.10f, 0.11f, 0.14f, 1.0f) : FLinearColor(0.045f, 0.055f, 0.075f, 1.0f), PrevButtonRect.Min.X, PrevButtonRect.Min.Y, CyW, CyH);
		DrawHUDTextCentered(TEXT("<  PREV"), bPrevHover ? NervAmber : TextPrimary, PrevButtonRect.Min.X, PrevButtonRect.Min.Y, CyW, CyH, ButtonFont);

		DrawRect(bNextHover ? FLinearColor(0.10f, 0.11f, 0.14f, 1.0f) : FLinearColor(0.045f, 0.055f, 0.075f, 1.0f), NextButtonRect.Min.X, NextButtonRect.Min.Y, CyW, CyH);
		DrawHUDTextCentered(TEXT("NEXT  >"), bNextHover ? NervAmber : TextPrimary, NextButtonRect.Min.X, NextButtonRect.Min.Y, CyW, CyH, ButtonFont);

		DrawHUDTextCentered(TEXT("[ / ] Cycle"), TextMuted, DrawerX + 14.0f * UIScale + CyW, CyY, DrawerW - 30.0f * UIScale - CyW * 2.0f, CyH, BodyFont);
	}

	// Swap Confirmation Toast Banner (top-center)
	if (SwapToastTimer > 0.0f)
	{
		SwapToastTimer = FMath::Max(0.0f, SwapToastTimer - DT);
		const float Fade = FMath::Clamp(SwapToastTimer / 0.45f, 0.0f, 1.0f);
		const FSlateFontInfo ToastFont = MakeHUDFont(BaseFont, 16.5f * UIScale, true);
		const FVector2D TSz = MeasureHUDText(SwapToastText, ToastFont);
		const float BW = TSz.X + 54.0f * UIScale;
		const float BH = TSz.Y + 22.0f * UIScale;
		const float BX = (ScreenW - BW) * 0.5f;
		const float BY = 24.0f;

		DrawRect(FLinearColor(0.015f, 0.018f, 0.024f, 0.94f * Fade), BX, BY, BW, BH);
		DrawRect(SwapToastColor * FLinearColor(1, 1, 1, Fade), BX, BY, BW, 2.5f);
		DrawRect(SwapToastColor * FLinearColor(1, 1, 1, Fade), BX, BY + BH - 2.5f, BW, 2.5f);
		DrawHUDTextCentered(SwapToastText, SwapToastColor * FLinearColor(1, 1, 1, Fade), BX, BY, BW, BH, ToastFont);
	}
}

// ============================================================================
// Left-Side Problems Drawer
// ============================================================================

void AWorkbenchHUD::DrawProblemsIcon(float X, float Y, float W, float H, const FLinearColor& Accent)
{
	const FLinearColor DarkBg(0.015f, 0.018f, 0.024f, 0.95f);
	const FLinearColor Core(1.0f, 0.82f, 0.25f, 1.0f);
	DrawRect(DarkBg, X, Y, W, H);
	DrawRect(Accent * FLinearColor(1, 1, 1, 0.30f), X + 1.0f, Y + 1.0f, W - 2.0f, H - 2.0f);
	const float CX = X + W * 0.5f;
	const float BaseY = Y + H - 6.0f;
	DrawRect(Accent, CX - 8.5f, BaseY - 9.0f, 17.0f, 7.0f);
	DrawRect(Accent, CX - 6.5f, BaseY - 15.0f, 13.0f, 7.0f);
	DrawRect(Accent, CX - 4.0f, BaseY - 20.0f, 8.0f, 6.0f);
	DrawRect(Accent, CX - 2.0f, BaseY - 25.0f, 4.0f, 6.0f);
	DrawRect(Core, CX - 3.5f, BaseY - 10.0f, 7.0f, 6.0f);
	DrawRect(Core, CX - 2.0f, BaseY - 15.0f, 4.0f, 5.0f);
}

void AWorkbenchHUD::DrawProblemsNavigation(
	float ScreenW,
	float ScreenH,
	float UIScale,
	const AWorkbenchPlayerController* PC,
	const AMotherboardActor* Board,
	UFont* BaseFont)
{
	const float DT = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
	const float TargetAlpha = bProblemsDrawerOpen ? 1.0f : 0.0f;
	ProblemsDrawerAnimAlpha = FMath::FInterpTo(ProblemsDrawerAnimAlpha, TargetAlpha, DT, 12.0f);
	if (FMath::Abs(ProblemsDrawerAnimAlpha - TargetAlpha) < 0.002f)
	{
		ProblemsDrawerAnimAlpha = TargetAlpha;
	}
	if (DiagnosisFeedbackTimer > 0.0f)
	{
		DiagnosisFeedbackTimer = FMath::Max(0.0f, DiagnosisFeedbackTimer - DT);
	}

	const FLinearColor PanelBg(0.015f, 0.018f, 0.024f, 0.95f);
	const FLinearColor NervAmber(1.0f, 0.42f, 0.02f, 0.96f);
	const FLinearColor EasyGreen(0.14f, 1.0f, 0.45f, 1.0f);
	const FLinearColor MedAmber(1.0f, 0.56f, 0.06f, 1.0f);
	const FLinearColor HardRed(1.0f, 0.14f, 0.14f, 1.0f);
	const FLinearColor TokyoTeal(0.12f, 0.82f, 0.92f, 1.0f);
	const FLinearColor TextPrimary(0.94f, 0.96f, 0.97f, 1.0f);
	const FLinearColor TextMuted(0.66f, 0.74f, 0.80f, 1.0f);

	const FSlateFontInfo HeaderFont = MakeHUDFont(BaseFont, 15.0f * UIScale, true);
	const FSlateFontInfo PillFont = MakeHUDFont(BaseFont, 13.0f * UIScale, true);
	const FSlateFontInfo GenBtnFont = MakeHUDFont(BaseFont, 13.5f * UIScale, true);
	const FSlateFontInfo BadgeFont = MakeHUDFont(BaseFont, 11.5f * UIScale, true);
	const FSlateFontInfo TitleFont = MakeHUDFont(BaseFont, 14.5f * UIScale, true);
	const FSlateFontInfo BodyFont = MakeHUDFont(BaseFont, 12.5f * UIScale, false);
	const FSlateFontInfo TargetFont = MakeHUDFont(BaseFont, 13.0f * UIScale, true);
	const FSlateFontInfo ActionBtnFont = MakeHUDFont(BaseFont, 12.5f * UIScale, true);
	const FSlateFontInfo SectionFont = MakeHUDFont(BaseFont, 12.5f * UIScale, true);
	const FSlateFontInfo StepFont = MakeHUDFont(BaseFont, 12.0f * UIScale, false);
	const FSlateFontInfo PeekFont = MakeHUDFont(BaseFont, 13.5f * UIScale, true);

	float MouseX = -1000.0f;
	float MouseY = -1000.0f;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
	}
	const FVector2D MousePos(MouseX, MouseY);

	const FBoardProblem Prob = Board ? Board->GetActiveProblem() : FBoardProblem();
	const bool bHasProb = Prob.IsValid();
	const TCHAR* DiffBadge = (Prob.Difficulty == EProblemDifficulty::Easy) ? TEXT("EASY")
		: ((Prob.Difficulty == EProblemDifficulty::Medium) ? TEXT("MED") : TEXT("HARD"));
	const FLinearColor DiffColor = (Prob.Difficulty == EProblemDifficulty::Easy) ? EasyGreen
		: ((Prob.Difficulty == EProblemDifficulty::Medium) ? MedAmber : HardRed);
	const TCHAR* VisualLabel = (Prob.VisualCue == EProblemVisualCue::BurnDamage) ? TEXT("BURN DAMAGE")
		: ((Prob.VisualCue == EProblemVisualCue::SubtleScorch) ? TEXT("SUBTLE SCORCH") : TEXT("PROBE ONLY"));

	ProblemsToggleButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	const FLinearColor Accent = Prob.bIsSolved ? EasyGreen : DiffColor;

	// Left-Edge Quick-Rail PROBLEMS Button
	ProblemsRailButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	if (DrawerAnimAlpha < 0.85f && ProblemsDrawerAnimAlpha < 0.85f && BrightnessDrawerAnimAlpha < 0.85f)
	{
		const float RailAlpha = 1.0f - FMath::Clamp(FMath::Max3(DrawerAnimAlpha, ProblemsDrawerAnimAlpha, BrightnessDrawerAnimAlpha) / 0.85f, 0.0f, 1.0f);
		const int32 NumBoards = AMotherboardActor::GetAvailableMotherboards().Num();
		const float RailW = 64.0f * UIScale;
		const float TabH = 68.0f * UIScale;
		const float TabGap = 6.0f * UIScale;
		const float DivY = 22.0f + NumBoards * (TabH + TabGap) + 3.0f * UIScale;
		const float PY = DivY + 10.0f * UIScale;
		const float PH = 72.0f * UIScale;
		const float PX = 0.0f - (1.0f - RailAlpha) * RailW;

		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.35f * RailAlpha), PX + 8.0f * UIScale, DivY, RailW - 16.0f * UIScale, 1.5f);

		ProblemsRailButtonRect = { FVector2D(PX, PY), FVector2D(PX + RailW, PY + PH) };
		const bool bRailHover = ProblemsRailButtonRect.Contains(MousePos);

		DrawRect(FLinearColor(0.020f, 0.016f, 0.018f, (bRailHover ? 0.98f : 0.90f) * RailAlpha), PX, PY, RailW, PH);
		DrawRect(Accent * FLinearColor(1, 1, 1, (bRailHover ? 1.0f : 0.72f) * RailAlpha), PX, PY, 4.0f, PH);
		DrawRect(Accent * FLinearColor(1, 1, 1, 0.30f * RailAlpha), PX, PY + PH - 1.0f, RailW, 1.0f);
		DrawHUDTextCentered(TEXT("PROB"), (bRailHover ? Accent : TextPrimary) * FLinearColor(1, 1, 1, RailAlpha), PX, PY + 2.0f * UIScale, RailW, 20.0f * UIScale, BadgeFont);
		DrawProblemsIcon(PX + 10.0f * UIScale, PY + 25.0f * UIScale, RailW - 20.0f * UIScale, PH - 34.0f * UIScale, Accent * FLinearColor(1, 1, 1, RailAlpha));

		if (bRailHover && RailAlpha > 0.6f)
		{
			const TCHAR* RailStatus = Prob.bIsSolved ? (bHasProb ? TEXT("SOLVED") : TEXT("NOMINAL")) : DiffBadge;
			const FString Peek = FString::Printf(TEXT("PROBLEMS // %s — Fault Generator & Solutions [J]"), RailStatus);
			const FVector2D TSz = MeasureHUDText(Peek, PeekFont);
			const float TipX = RailW + 8.0f;
			const float TipH = TSz.Y + 16.0f * UIScale;
			const float TipY = PY + (PH - TipH) * 0.5f;
			DrawRect(PanelBg, TipX, TipY, TSz.X + 26.0f * UIScale, TipH);
			DrawRect(Accent, TipX, TipY, 3.5f, TipH);
			DrawHUDText(Peek, Accent, TipX + 13.0f * UIScale, TipY + 8.0f * UIScale, PeekFont);
		}
	}

	// Slide-Out Problems Drawer (dynamically sized to fit enlarged wrapped text without clipping!)
	DifficultyPillRects.Reset();
	GenerateProblemButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	SubmitDiagnosisButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	ShowSolutionButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	RepairBoardButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	FocusFaultButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };

	const float DrawerW = FMath::Min(500.0f * UIScale, ScreenW * 0.44f);
	const float DrawerY = 22.0f;
	const float HeaderH = 46.0f * UIScale;
	const float PadX = 14.0f * UIScale;
	const float ContentW = DrawerW - PadX * 2.0f - 2.0f;
	const float PillH = 34.0f * UIScale;
	const float GenH = 42.0f * UIScale;
	const float SubRowH = 34.0f * UIScale;
	const float ActionH = 36.0f * UIScale;

	const FString SymptomText = bHasProb
		? Prob.SymptomBrief
		: TEXT("No fault set. Press [P] to toggle power or [K] to generate a fault.");
	const float CardTextMaxW = ContentW - 24.0f * UIScale;
	const float SymptomH = MeasureWrappedHUDTextHeight(SymptomText, CardTextMaxW, BodyFont, 1.22f);
	const float CardH = FMath::Max(112.0f * UIScale, 70.0f * UIScale + SymptomH + 14.0f * UIScale);

	float FeedbackBlockH = 0.0f;
	if (DiagnosisFeedbackTimer > 0.0f)
	{
		FeedbackBlockH = MeasureWrappedHUDTextHeight(DiagnosisFeedbackText, ContentW - 6.0f * UIScale, BodyFont, 1.15f) + 8.0f * UIScale;
	}

	float DesiredSolH = 0.0f;
	if (bHasProb && Prob.bSolutionRevealed)
	{
		const float SolTextW = ContentW - 24.0f * UIScale;
		const float SecLineH = MeasureHUDText(TEXT("Ag"), SectionFont).Y + 4.0f * UIScale;
		DesiredSolH += 12.0f * UIScale;
		DesiredSolH += SecLineH + MeasureWrappedHUDTextHeight(Prob.RootCauseSummary, SolTextW, StepFont, 1.18f) + 8.0f * UIScale;
		DesiredSolH += SecLineH;
		for (int32 i = 0; i < Prob.DiagnosticSteps.Num(); ++i)
		{
			DesiredSolH += MeasureWrappedHUDTextHeight(FString::Printf(TEXT("%d. %s"), i + 1, *Prob.DiagnosticSteps[i]), SolTextW, StepFont, 1.16f) + 3.0f * UIScale;
		}
		DesiredSolH += 8.0f * UIScale + MeasureWrappedHUDTextHeight(FString::Printf(TEXT("FIX: %s"), *Prob.RepairAction), SolTextW, StepFont, 1.18f);
		DesiredSolH += 44.0f * UIScale; // room for FOCUS FAULT button
	}

	const float StaticBodyH = HeaderH + 10.0f * UIScale
		+ PillH + 10.0f * UIScale
		+ GenH + 12.0f * UIScale
		+ CardH + 12.0f * UIScale
		+ SubRowH + 8.0f * UIScale
		+ FeedbackBlockH
		+ ActionH + 14.0f * UIScale;

	const float MaxDrawerH = FMath::Max(320.0f, ScreenH - DrawerY - 126.0f * UIScale);
	const float DrawerH = FMath::Min(StaticBodyH + (DesiredSolH > 0.0f ? (DesiredSolH + 12.0f * UIScale) : 0.0f), MaxDrawerH);
	const float DrawerX = FMath::Lerp(-DrawerW - 16.0f, 0.0f, ProblemsDrawerAnimAlpha);
	ProblemsDrawerPanelRect = { FVector2D(DrawerX, DrawerY), FVector2D(DrawerX + DrawerW, DrawerY + DrawerH) };

	if (ProblemsDrawerAnimAlpha > 0.01f)
	{
		DrawRect(FLinearColor(0.012f, 0.015f, 0.020f, 0.96f), DrawerX, DrawerY, DrawerW, DrawerH);
		DrawRect(Accent, DrawerX + DrawerW - 2.5f, DrawerY, 2.5f, DrawerH);
		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.45f), DrawerX, DrawerY, DrawerW, 1.5f);
		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.45f), DrawerX, DrawerY + DrawerH - 1.5f, DrawerW, 1.5f);

		// Header
		DrawRect(FLinearColor(0.022f, 0.026f, 0.034f, 0.98f), DrawerX, DrawerY, DrawerW - 2.5f, HeaderH);
		DrawHUDText(TEXT("FAULT GENERATOR // PROBLEMS"), NervAmber, DrawerX + PadX, DrawerY + (HeaderH - MeasureHUDText(TEXT("A"), HeaderFont).Y) * 0.5f, HeaderFont);

		const float CloseSz = 32.0f * UIScale;
		const float CX = DrawerX + DrawerW - CloseSz - 10.0f * UIScale;
		const float CY = DrawerY + (HeaderH - CloseSz) * 0.5f;
		ProblemsCloseButtonRect = { FVector2D(CX, CY), FVector2D(CX + CloseSz, CY + CloseSz) };
		const bool bCloseHover = ProblemsCloseButtonRect.Contains(MousePos);
		DrawRect(bCloseHover ? FLinearColor(0.45f, 0.06f, 0.06f, 0.96f) : FLinearColor(0.07f, 0.08f, 0.10f, 0.94f), CX, CY, CloseSz, CloseSz);
		DrawHUDTextCentered(TEXT("X"), bCloseHover ? FLinearColor::White : TextMuted, CX, CY, CloseSz, CloseSz, ActionBtnFont);

		float CurY = DrawerY + HeaderH + 10.0f * UIScale;

		// Difficulty Filter Pills
		const EProblemDifficultyFilter Filters[4] = {
			EProblemDifficultyFilter::Any,
			EProblemDifficultyFilter::Easy,
			EProblemDifficultyFilter::Medium,
			EProblemDifficultyFilter::Hard
		};
		const TCHAR* FilterLabels[4] = { TEXT("ANY"), TEXT("EASY"), TEXT("MEDIUM"), TEXT("HARD") };
		const FLinearColor FilterCols[4] = { NervAmber, EasyGreen, MedAmber, HardRed };
		const float PillGap = 8.0f * UIScale;
		const float PillW = (ContentW - PillGap * 3.0f) / 4.0f;
		for (int32 i = 0; i < 4; ++i)
		{
			const float PX = DrawerX + PadX + i * (PillW + PillGap);
			FUIHitRect PR{ FVector2D(PX, CurY), FVector2D(PX + PillW, CurY + PillH) };
			DifficultyPillRects.Add(TPair<EProblemDifficultyFilter, FUIHitRect>(Filters[i], PR));
			const bool bSel = (SelectedDifficultyFilter == Filters[i]);
			const bool bHov = PR.Contains(MousePos);
			DrawRect(bSel ? FilterCols[i] * FLinearColor(1, 1, 1, 0.28f) : (bHov ? FLinearColor(0.08f, 0.09f, 0.12f, 0.98f) : FLinearColor(0.032f, 0.038f, 0.048f, 0.96f)), PX, CurY, PillW, PillH);
			DrawRect(FilterCols[i] * FLinearColor(1, 1, 1, bSel ? 1.0f : (bHov ? 0.65f : 0.30f)), PX, CurY + PillH - 2.5f, PillW, 2.5f);
			DrawHUDTextCentered(FilterLabels[i], bSel ? FilterCols[i] : TextPrimary, PX, CurY, PillW, PillH - 2.0f, PillFont);
		}
		CurY += PillH + 10.0f * UIScale;

		// Generate Random Problem Button
		GenerateProblemButtonRect = { FVector2D(DrawerX + PadX, CurY), FVector2D(DrawerX + PadX + ContentW, CurY + GenH) };
		const bool bGenHover = GenerateProblemButtonRect.Contains(MousePos);
		DrawRect(bGenHover ? FLinearColor(0.24f, 0.10f, 0.01f, 0.98f) : FLinearColor(0.13f, 0.055f, 0.01f, 0.96f), DrawerX + PadX, CurY, ContentW, GenH);
		DrawRect(NervAmber, DrawerX + PadX, CurY, ContentW, 2.0f);
		DrawRect(NervAmber, DrawerX + PadX, CurY + GenH - 2.0f, ContentW, 2.0f);
		DrawHUDTextCentered(TEXT("GENERATE RANDOM PROBLEM   [K]"), bGenHover ? FLinearColor::White : NervAmber, DrawerX + PadX, CurY, ContentW, GenH, GenBtnFont);
		CurY += GenH + 12.0f * UIScale;

		// Active Problem Card
		const float CardX = DrawerX + PadX;
		DrawRect(FLinearColor(0.022f, 0.026f, 0.034f, 0.98f), CardX, CurY, ContentW, CardH);
		DrawRect(Accent, CardX, CurY, 3.5f, CardH);

		const float BadgeH = 24.0f * UIScale;
		const float BadgeY = CurY + 10.0f * UIScale;
		if (bHasProb)
		{
			const float DiffBW = MeasureHUDText(DiffBadge, BadgeFont).X + 20.0f * UIScale;
			DrawRect(DiffColor * FLinearColor(1, 1, 1, 0.24f), CardX + 12.0f * UIScale, BadgeY, DiffBW, BadgeH);
			DrawHUDTextCentered(DiffBadge, DiffColor, CardX + 12.0f * UIScale, BadgeY, DiffBW, BadgeH, BadgeFont);

			const float VisX = CardX + 12.0f * UIScale + DiffBW + 8.0f * UIScale;
			const float VisBW = MeasureHUDText(VisualLabel, BadgeFont).X + 20.0f * UIScale;
			DrawRect(FLinearColor(0.08f, 0.07f, 0.10f, 0.96f), VisX, BadgeY, VisBW, BadgeH);
			DrawHUDTextCentered(VisualLabel, Prob.bCanBeSeenVisually ? NervAmber : TokyoTeal, VisX, BadgeY, VisBW, BadgeH, BadgeFont);

			const TCHAR* StateBadge = Prob.bIsSolved ? TEXT("SOLVED") : TEXT("ACTIVE");
			const float StateBW = MeasureHUDText(StateBadge, BadgeFont).X + 20.0f * UIScale;
			const float StateX = CardX + ContentW - StateBW - 10.0f * UIScale;
			DrawRect((Prob.bIsSolved ? EasyGreen : HardRed) * FLinearColor(1, 1, 1, 0.24f), StateX, BadgeY, StateBW, BadgeH);
			DrawHUDTextCentered(StateBadge, Prob.bIsSolved ? EasyGreen : HardRed, StateX, BadgeY, StateBW, BadgeH, BadgeFont);

			DrawHUDText(TruncateHUDText(Prob.Title, CardTextMaxW, TitleFont), FLinearColor::White, CardX + 12.0f * UIScale, CurY + 42.0f * UIScale, TitleFont);
			DrawWrappedHUDText(SymptomText, TextMuted, CardX + 12.0f * UIScale, CurY + 67.0f * UIScale, CardTextMaxW, BodyFont, 1.22f);
		}
		else
		{
			const float NomBW = MeasureHUDText(TEXT("NOMINAL"), BadgeFont).X + 20.0f * UIScale;
			DrawRect(EasyGreen * FLinearColor(1, 1, 1, 0.24f), CardX + 12.0f * UIScale, BadgeY, NomBW, BadgeH);
			DrawHUDTextCentered(TEXT("NOMINAL"), EasyGreen, CardX + 12.0f * UIScale, BadgeY, NomBW, BadgeH, BadgeFont);

			const TCHAR* PowerLabel = Board && Board->IsBoardPowered() ? TEXT("POWER ON") : TEXT("POWER OFF");
			const float HlthBW = MeasureHUDText(PowerLabel, BadgeFont).X + 20.0f * UIScale;
			const float HlthX = CardX + ContentW - HlthBW - 10.0f * UIScale;
			DrawRect(EasyGreen * FLinearColor(1, 1, 1, 0.24f), HlthX, BadgeY, HlthBW, BadgeH);
			DrawHUDTextCentered(PowerLabel, EasyGreen, HlthX, BadgeY, HlthBW, BadgeH, BadgeFont);

			DrawHUDText(TEXT("Board in Working Condition"), FLinearColor::White, CardX + 12.0f * UIScale, CurY + 42.0f * UIScale, TitleFont);
			DrawWrappedHUDText(SymptomText, TextMuted, CardX + 12.0f * UIScale, CurY + 67.0f * UIScale, CardTextMaxW, BodyFont, 1.22f);
		}
		CurY += CardH + 12.0f * UIScale;

		// Diagnosis Submission Row
		FName TargetRef = NAME_None;
		if (PC)
		{
			if (PC->GetSelectedInspectionInfo().IsComponentOrFeature())
			{
				TargetRef = PC->GetSelectedInspectionInfo().Designator;
			}
			else if (PC->GetActiveToolMode() == EWorkbenchToolMode::Multimeter && PC->GetMultimeter())
			{
				const FString Raw = PC->GetMultimeter()->GetCurrentReading().RedTargetDesignator.ToString();
				FString Left, Right;
				TargetRef = Raw.Split(TEXT("."), &Left, &Right) ? FName(*Left) : FName(*Raw);
			}
		}
		const float SubW = 190.0f * UIScale;
		const FString TargetStr = TruncateHUDText(FString::Printf(TEXT("Target: %s"), TargetRef.IsNone() ? TEXT("None") : *TargetRef.ToString()), ContentW - SubW - 14.0f * UIScale, TargetFont);
		DrawHUDText(TargetStr, TargetRef.IsNone() ? TextMuted : TokyoTeal, DrawerX + PadX + 2.0f * UIScale, CurY + (SubRowH - MeasureHUDText(TEXT("A"), TargetFont).Y) * 0.5f, TargetFont);

		SubmitDiagnosisButtonRect = { FVector2D(DrawerX + PadX + ContentW - SubW, CurY), FVector2D(DrawerX + PadX + ContentW, CurY + SubRowH) };
		const bool bSubHover = SubmitDiagnosisButtonRect.Contains(MousePos);
		DrawRect(bSubHover ? FLinearColor(0.06f, 0.24f, 0.15f, 0.98f) : FLinearColor(0.03f, 0.13f, 0.08f, 0.96f), SubmitDiagnosisButtonRect.Min.X, CurY, SubW, SubRowH);
		DrawRect(EasyGreen * FLinearColor(1, 1, 1, bSubHover ? 1.0f : 0.60f), SubmitDiagnosisButtonRect.Min.X, CurY + SubRowH - 2.0f, SubW, 2.0f);
		DrawHUDTextCentered(TEXT("SUBMIT DIAGNOSIS"), bSubHover ? FLinearColor::White : EasyGreen, SubmitDiagnosisButtonRect.Min.X, CurY, SubW, SubRowH - 2.0f, ActionBtnFont);
		CurY += SubRowH + 8.0f * UIScale;

		if (DiagnosisFeedbackTimer > 0.0f)
		{
			CurY = DrawWrappedHUDText(DiagnosisFeedbackText, DiagnosisFeedbackColor, DrawerX + PadX + 2.0f * UIScale, CurY, ContentW - 6.0f * UIScale, BodyFont, 1.15f);
			CurY += 6.0f * UIScale;
		}

		// Controls Row: Show/Hide Solution + Repair Board
		const float HalfGap = 10.0f * UIScale;
		const float HalfW = (ContentW - HalfGap) * 0.5f;
		ShowSolutionButtonRect = { FVector2D(DrawerX + PadX, CurY), FVector2D(DrawerX + PadX + HalfW, CurY + ActionH) };
		RepairBoardButtonRect = { FVector2D(DrawerX + PadX + HalfW + HalfGap, CurY), FVector2D(DrawerX + PadX + ContentW, CurY + ActionH) };
		const bool bSolHover = ShowSolutionButtonRect.Contains(MousePos);
		const bool bRepHover = RepairBoardButtonRect.Contains(MousePos);

		DrawRect(bSolHover ? FLinearColor(0.05f, 0.18f, 0.24f, 0.98f) : FLinearColor(0.03f, 0.09f, 0.13f, 0.96f), ShowSolutionButtonRect.Min.X, CurY, HalfW, ActionH);
		DrawRect(TokyoTeal * FLinearColor(1, 1, 1, bSolHover ? 1.0f : 0.55f), ShowSolutionButtonRect.Min.X, CurY + ActionH - 2.0f, HalfW, 2.0f);
		DrawHUDTextCentered(Prob.bSolutionRevealed ? TEXT("HIDE SOLUTION") : TEXT("SHOW SOLUTION"), bSolHover ? FLinearColor::White : TokyoTeal, ShowSolutionButtonRect.Min.X, CurY, HalfW, ActionH - 2.0f, ActionBtnFont);

		DrawRect(bRepHover ? FLinearColor(0.06f, 0.26f, 0.15f, 0.98f) : FLinearColor(0.03f, 0.13f, 0.08f, 0.96f), RepairBoardButtonRect.Min.X, CurY, HalfW, ActionH);
		DrawRect(EasyGreen * FLinearColor(1, 1, 1, bRepHover ? 1.0f : 0.55f), RepairBoardButtonRect.Min.X, CurY + ActionH - 2.0f, HalfW, 2.0f);
		DrawHUDTextCentered(TEXT("REPAIR BOARD"), bRepHover ? FLinearColor::White : EasyGreen, RepairBoardButtonRect.Min.X, CurY, HalfW, ActionH - 2.0f, ActionBtnFont);
		CurY += ActionH + 12.0f * UIScale;

		// Expandable Solution Panel
		if (bHasProb && Prob.bSolutionRevealed && CurY < DrawerY + DrawerH - 40.0f * UIScale)
		{
			const float SolH = (DrawerY + DrawerH - 12.0f * UIScale) - CurY;
			DrawRect(FLinearColor(0.018f, 0.024f, 0.032f, 0.98f), DrawerX + PadX, CurY, ContentW, SolH);
			DrawRect(TokyoTeal, DrawerX + PadX, CurY, 3.5f, SolH);

			const float SolTextX = DrawerX + PadX + 12.0f * UIScale;
			const float SolTextW = ContentW - 22.0f * UIScale;
			const float MaxTextY = DrawerY + DrawerH - 52.0f * UIScale;
			float SY = CurY + 10.0f * UIScale;

			DrawHUDText(TEXT("ROOT CAUSE"), TokyoTeal, SolTextX, SY, SectionFont);
			SY += MeasureHUDText(TEXT("Ag"), SectionFont).Y + 4.0f * UIScale;
			SY = DrawWrappedHUDText(Prob.RootCauseSummary, TextPrimary, SolTextX, SY, SolTextW, StepFont, 1.18f);

			SY += 6.0f * UIScale;
			if (SY < MaxTextY)
			{
				DrawHUDText(TEXT("DIAGNOSTIC STEPS"), TokyoTeal, SolTextX, SY, SectionFont);
				SY += MeasureHUDText(TEXT("Ag"), SectionFont).Y + 4.0f * UIScale;
				for (int32 i = 0; i < Prob.DiagnosticSteps.Num(); ++i)
				{
					if (SY > MaxTextY) break;
					SY = DrawWrappedHUDText(FString::Printf(TEXT("%d. %s"), i + 1, *Prob.DiagnosticSteps[i]), TextMuted, SolTextX, SY, SolTextW, StepFont, 1.16f);
					SY += 2.0f * UIScale;
				}
			}

			if (SY < MaxTextY)
			{
				SY += 4.0f * UIScale;
				DrawWrappedHUDText(FString::Printf(TEXT("FIX: %s"), *Prob.RepairAction), EasyGreen, SolTextX, SY, SolTextW, StepFont, 1.18f);
			}

			// Focus Fault button at bottom-right of solution panel
			const float FocW = 160.0f * UIScale;
			const float FocH = 30.0f * UIScale;
			const float FocX = DrawerX + PadX + ContentW - FocW - 10.0f * UIScale;
			const float FocY = DrawerY + DrawerH - 12.0f * UIScale - FocH - 8.0f * UIScale;
			FocusFaultButtonRect = { FVector2D(FocX, FocY), FVector2D(FocX + FocW, FocY + FocH) };
			const bool bFocHover = FocusFaultButtonRect.Contains(MousePos);
			DrawRect(bFocHover ? FLinearColor(0.24f, 0.12f, 0.02f, 0.98f) : FLinearColor(0.09f, 0.055f, 0.02f, 0.96f), FocX, FocY, FocW, FocH);
			DrawRect(NervAmber * FLinearColor(1, 1, 1, bFocHover ? 1.0f : 0.60f), FocX, FocY + FocH - 1.5f, FocW, 1.5f);
			DrawHUDTextCentered(TEXT("FOCUS FAULT >"), bFocHover ? FLinearColor::White : NervAmber, FocX, FocY, FocW, FocH - 1.5f, ActionBtnFont);
		}
	}
}

// ============================================================================
// Left-side workspace and lighting settings
// ============================================================================

void AWorkbenchHUD::DrawSettingsIcon(float X, float Y, float W, float H, const FLinearColor& Accent)
{
	const FVector2D Centre(X + W/2, Y + H/2);
	const float R = FMath::Min(W, H) * 0.39f;
	DrawCircleRing(Centre, R*0.33f, R*0.75f, Accent);
	for (int32 I = 0; I < 8; ++I)
	{
		const double Angle = I * UE_DOUBLE_PI / 4;
		const FVector2D Axis(FMath::Cos(Angle), FMath::Sin(Angle));
		DrawThickLine(Centre + Axis*R*0.64, Centre + Axis*R, Accent, R*0.32f);
	}
}

void AWorkbenchHUD::DrawSettings(
	float ScreenW,
	float ScreenH,
	float UIScale,
	const AWorkbenchPlayerController* PC,
	UFont* BaseFont)
{
	const float DT = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
	const float TargetAlpha = bBrightnessDrawerOpen ? 1.0f : 0.0f;
	BrightnessDrawerAnimAlpha = FMath::FInterpTo(BrightnessDrawerAnimAlpha, TargetAlpha, DT, 12.0f);
	if (FMath::Abs(BrightnessDrawerAnimAlpha - TargetAlpha) < 0.002f)
	{
		BrightnessDrawerAnimAlpha = TargetAlpha;
	}

	const FLinearColor PanelBg(0.015f, 0.018f, 0.024f, 0.95f);
	const FLinearColor NervAmber(1.0f, 0.42f, 0.02f, 0.96f);
	const FLinearColor BrightGold(1.0f, 0.76f, 0.22f, 1.0f);
	const FLinearColor TextPrimary(0.94f, 0.96f, 0.97f, 1.0f);
	const FLinearColor TextMuted(0.66f, 0.74f, 0.80f, 1.0f);

	const FSlateFontInfo HeaderFont = MakeHUDFont(BaseFont, 15.0f * UIScale, true);
	const FSlateFontInfo ReadoutFont = MakeHUDFont(BaseFont, 14.0f * UIScale, true);
	const FSlateFontInfo BadgeFont = MakeHUDFont(BaseFont, 10.0f * UIScale, true);
	const FSlateFontInfo PresetFont = MakeHUDFont(BaseFont, 12.5f * UIScale, true);
	const FSlateFontInfo PeekFont = MakeHUDFont(BaseFont, 13.5f * UIScale, true);

	float MouseX = -1000.0f;
	float MouseY = -1000.0f;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
	}
	const FVector2D MousePos(MouseX, MouseY);

	const float Brightness = PC ? PC->GetSceneBrightness() : 1.0f;
	const float ExposureEV = PC ? PC->GetSceneExposureBias() : -0.55f;
	const int32 Pct = FMath::RoundToInt(Brightness * 100.0f);

	const auto* Camera = PC ? Cast<AWorkbenchCameraPawn>(PC->GetPawn()) : nullptr;
	const bool bWalking = Camera && Camera->IsWalking();

	// Left-Edge Quick-Rail Settings Button
	BrightnessRailButtonRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	if (!bWalking && DrawerAnimAlpha < 0.85f && ProblemsDrawerAnimAlpha < 0.85f && BrightnessDrawerAnimAlpha < 0.85f)
	{
		const float RailAlpha = 1.0f - FMath::Clamp(FMath::Max3(DrawerAnimAlpha, ProblemsDrawerAnimAlpha, BrightnessDrawerAnimAlpha) / 0.85f, 0.0f, 1.0f);
		const int32 NumBoards = AMotherboardActor::GetAvailableMotherboards().Num();
		const float RailW = 64.0f * UIScale;
		const float TabH = 68.0f * UIScale;
		const float TabGap = 6.0f * UIScale;
		const float ProbDivY = 22.0f + NumBoards * (TabH + TabGap) + 3.0f * UIScale;
		const float ProbY = ProbDivY + 10.0f * UIScale;
		const float ProbH = 72.0f * UIScale;
		const float DivY = ProbY + ProbH + 8.0f * UIScale;
		const float BY = DivY + 10.0f * UIScale;
		const float BH = 72.0f * UIScale;
		const float BX = 0.0f - (1.0f - RailAlpha) * RailW;

		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.35f * RailAlpha), BX + 8.0f * UIScale, DivY, RailW - 16.0f * UIScale, 1.5f);

		BrightnessRailButtonRect = { FVector2D(BX, BY), FVector2D(BX + RailW, BY + BH) };
		const bool bRailHover = BrightnessRailButtonRect.Contains(MousePos);

		DrawRect(FLinearColor(0.020f, 0.018f, 0.014f, (bRailHover ? 0.98f : 0.90f) * RailAlpha), BX, BY, RailW, BH);
		DrawRect(BrightGold * FLinearColor(1, 1, 1, (bRailHover ? 1.0f : 0.72f) * RailAlpha), BX, BY, 4.0f, BH);
		DrawRect(BrightGold * FLinearColor(1, 1, 1, 0.30f * RailAlpha), BX, BY + BH - 1.0f, RailW, 1.0f);
		DrawHUDTextCentered(TEXT("Settings"), (bRailHover ? BrightGold : TextPrimary) * FLinearColor(1, 1, 1, RailAlpha), BX, BY + 2.0f * UIScale, RailW, 20.0f * UIScale, BadgeFont);
		DrawSettingsIcon(BX + 10.0f * UIScale, BY + 25.0f * UIScale, RailW - 20.0f * UIScale, BH - 34.0f * UIScale, BrightGold * FLinearColor(1, 1, 1, RailAlpha));

		if (bRailHover && RailAlpha > 0.6f)
		{
			const FString Peek = TEXT("Settings [O]   /   Workspace and brightness");
			const FVector2D TSz = MeasureHUDText(Peek, PeekFont);
			const float TipX = RailW + 8.0f;
			const float TipH = TSz.Y + 16.0f * UIScale;
			const float TipY = BY + (BH - TipH) * 0.5f;
			DrawRect(PanelBg, TipX, TipY, TSz.X + 26.0f * UIScale, TipH);
			DrawRect(BrightGold, TipX, TipY, 3.5f, TipH);
			DrawHUDText(Peek, BrightGold, TipX + 13.0f * UIScale, TipY + 8.0f * UIScale, PeekFont);
		}
	}

	WorkspaceRects.Reset();
	BrightnessPresetRects.Reset();
	BrightnessSliderTrackRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	const float DrawerW = FMath::Min(420.0f * UIScale, ScreenW - 16.0f);
	const float DrawerH = 390.0f * UIScale;
	const float DrawerY = 22.0f;
	const float HeaderH = 46.0f * UIScale;
	const float DrawerX = FMath::Lerp(-DrawerW - 16.0f, 0.0f, BrightnessDrawerAnimAlpha);
	BrightnessDrawerPanelRect = { FVector2D(DrawerX, DrawerY), FVector2D(DrawerX + DrawerW, DrawerY + DrawerH) };

	if (BrightnessDrawerAnimAlpha > 0.01f)
	{
		DrawRect(FLinearColor(0.012f, 0.015f, 0.020f, 0.96f), DrawerX, DrawerY, DrawerW, DrawerH);
		DrawRect(BrightGold, DrawerX + DrawerW - 2.5f, DrawerY, 2.5f, DrawerH);
		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.45f), DrawerX, DrawerY, DrawerW, 1.5f);
		DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.45f), DrawerX, DrawerY + DrawerH - 1.5f, DrawerW, 1.5f);

		// Header
		DrawRect(FLinearColor(0.022f, 0.026f, 0.034f, 0.98f), DrawerX, DrawerY, DrawerW - 2.5f, HeaderH);
		DrawHUDText(TEXT("SETTINGS     /     WORKSPACE"), BrightGold, DrawerX + 16.0f * UIScale, DrawerY + (HeaderH - MeasureHUDText(TEXT("A"), HeaderFont).Y) * 0.5f, HeaderFont);

		const float CloseSz = 32.0f * UIScale;
		const float CX = DrawerX + DrawerW - CloseSz - 10.0f * UIScale;
		const float CY = DrawerY + (HeaderH - CloseSz) * 0.5f;
		BrightnessCloseButtonRect = { FVector2D(CX, CY), FVector2D(CX + CloseSz, CY + CloseSz) };
		const bool bCloseHover = BrightnessCloseButtonRect.Contains(MousePos);
		DrawRect(bCloseHover ? FLinearColor(0.45f, 0.06f, 0.06f, 0.96f) : FLinearColor(0.07f, 0.08f, 0.10f, 0.94f), CX, CY, CloseSz, CloseSz);
		DrawHUDTextCentered(TEXT("X"), bCloseHover ? FLinearColor::White : TextMuted, CX, CY, CloseSz, CloseSz, PresetFont);

		const auto* Bench = PC ? PC->GetWorkbench() : nullptr;
		const float Left = DrawerX + 16.0f * UIScale;
		const float Width = DrawerW - 34.0f * UIScale;
		float RowY = DrawerY + HeaderH + 12.0f * UIScale;
		auto DrawRoom = [&](EWorkbenchWorkspace Room, const TCHAR* Title, const TCHAR* Detail, UTexture2D* Preview)
		{
			const float Height = 64.0f * UIScale;
			const FUIHitRect Bounds{{Left, RowY}, {Left + Width, RowY + Height}};
			WorkspaceRects.Emplace(Room, Bounds);
			const bool bActive = Bench && Bench->GetWorkspace() == Room;
			const bool bHover = Bounds.Contains(MousePos);
			const FLinearColor Ink = bActive ? BrightGold : (bHover ? TextPrimary : TextMuted);
			DrawRect(bActive ? FLinearColor(0.10f,0.075f,0.034f) : (bHover ? FLinearColor(0.06f,0.08f,0.10f)
				: FLinearColor(0.025f,0.032f,0.044f)), Left, RowY, Width, Height);
			DrawRect(Ink, Left, RowY, 3, Height);
			if (Preview)
			{
				DrawTexture(Preview, Left + 11*UIScale, RowY + 8*UIScale, 114*UIScale, 48*UIScale, 0,0,1,1);
			}
			const float TextX = Left + 137*UIScale;
			DrawHUDText(Title, bActive ? BrightGold : TextPrimary, TextX, RowY + 9*UIScale, ReadoutFont);
			DrawHUDText(Detail, TextMuted, TextX, RowY + 34*UIScale, PresetFont);
			const FVector2D Mark(Left + Width - 19*UIScale, RowY + Height/2);
			DrawCircleRing(Mark, 6*UIScale, 8*UIScale, Ink);
			if (bActive) DrawFilledCircle(Mark, 4*UIScale, Ink);
			RowY += Height + 7*UIScale;
		};
		DrawRoom(EWorkbenchWorkspace::Lviv, TEXT("Lviv apartment"), TEXT("11th floor   /   Snow"), LvivPreview);
		DrawRoom(EWorkbenchWorkspace::Tokyo, TEXT("Tokyo lab"), TEXT("Neon skyline   /   Night"), TokyoPreview);
		DrawHUDText(bWalking ? TEXT("O   Resume walking") : TEXT("V   Walk around the room"), TextMuted,
			Left, RowY + 2*UIScale, PresetFont);
		DrawRect(FLinearColor(0.1f,0.12f,0.15f), Left, RowY + 30*UIScale, Width, 1);
		const float ReadoutY = DrawerY + HeaderH + 196.0f * UIScale;
		DrawHUDText(FString::Printf(TEXT("BRIGHTNESS    %d%%"), Pct), FLinearColor::White, DrawerX + 16.0f * UIScale, ReadoutY, ReadoutFont);
		const FString EVStr = FString::Printf(TEXT("(%+.2f EV)"), ExposureEV);
		const FVector2D EVSz = MeasureHUDText(EVStr, ReadoutFont);
		DrawHUDText(EVStr, TextMuted, DrawerX + DrawerW - 18.0f * UIScale - EVSz.X, ReadoutY, ReadoutFont);

		// Draggable Slider Track
		const float TrackX = Left;
		const float TrackY = ReadoutY + 32.0f * UIScale;
		const float TrackW = Width;
		const float HitH = 30.0f * UIScale;
		BrightnessSliderTrackRect = { FVector2D(TrackX, TrackY), FVector2D(TrackX + TrackW, TrackY + HitH) };
		const bool bTrackHover = BrightnessSliderTrackRect.Contains(MousePos) || bDraggingBrightnessSlider;

		const float BarH = 10.0f * UIScale;
		const float BarY = TrackY + (HitH - BarH) * 0.5f;
		DrawRect(FLinearColor(0.06f, 0.07f, 0.09f, 0.98f), TrackX, BarY, TrackW, BarH);
		DrawRect(bTrackHover ? BrightGold : NervAmber, TrackX, BarY, TrackW * Brightness, BarH);

		for (int32 i = 0; i <= 4; ++i)
		{
			const float TX = TrackX + TrackW * (i * 0.25f);
			DrawRect(TextMuted * FLinearColor(1, 1, 1, 0.55f), TX, BarY + BarH + 3.0f * UIScale, 1.5f, 5.0f * UIScale);
		}

		const float ThumbX = TrackX + TrackW * Brightness;
		DrawRect(bTrackHover ? FLinearColor::White : BrightGold, ThumbX - 6.0f * UIScale, TrackY + 2.0f * UIScale, 12.0f * UIScale, HitH - 4.0f * UIScale);
		DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.9f), ThumbX - 1.5f * UIScale, TrackY + 7.0f * UIScale, 3.0f * UIScale, HitH - 14.0f * UIScale);

		// Quick preset buttons
		const float PresetY = DrawerY + DrawerH - 48.0f * UIScale;
		const float PresetH = 34.0f * UIScale;
		const float PresetGap = 8.0f * UIScale;
		const float PresetW = (TrackW - PresetGap * 3.0f) / 4.0f;
		const float PresetVals[4] = { 0.15f, 0.45f, 0.75f, 1.00f };
		const TCHAR* PresetLabels[4] = { TEXT("DIM"), TEXT("MID"), TEXT("BRIGHT"), TEXT("MAX") };
		for (int32 i = 0; i < 4; ++i)
		{
			const float PX = TrackX + i * (PresetW + PresetGap);
			FUIHitRect PR{ FVector2D(PX, PresetY), FVector2D(PX + PresetW, PresetY + PresetH) };
			BrightnessPresetRects.Add(TPair<float, FUIHitRect>(PresetVals[i], PR));
			const bool bSel = FMath::Abs(Brightness - PresetVals[i]) < 0.02f;
			const bool bHov = PR.Contains(MousePos);
			DrawRect(bSel ? BrightGold * FLinearColor(1, 1, 1, 0.25f) : (bHov ? FLinearColor(0.08f, 0.09f, 0.12f, 0.98f) : FLinearColor(0.032f, 0.038f, 0.048f, 0.96f)), PX, PresetY, PresetW, PresetH);
			DrawRect(BrightGold * FLinearColor(1, 1, 1, bSel ? 1.0f : (bHov ? 0.65f : 0.30f)), PX, PresetY + PresetH - 2.5f, PresetW, 2.5f);
			DrawHUDTextCentered(PresetLabels[i], bSel ? BrightGold : TextPrimary, PX, PresetY, PresetW, PresetH - 2.0f, PresetFont);
		}
	}
}

// ============================================================================
// Main DrawHUD
// ============================================================================

void AWorkbenchHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GEngine)
	{
		return;
	}

	UFont* BaseFont = GEngine->GetSmallFont() ? GEngine->GetSmallFont() : GEngine->GetMediumFont();
	if (!BaseFont)
	{
		return;
	}

	const float ScreenW = Canvas->SizeX;
	const float ScreenH = Canvas->SizeY;
	const float UIScale = FMath::Clamp(ScreenH / 1080.0f, 0.90f, 1.45f);

	// NERV Evangelion palette
	const FLinearColor PanelBg(0.015f, 0.018f, 0.024f, 0.91f);
	const FLinearColor NervAmber(1.0f, 0.42f, 0.02f, 0.96f);
	const FLinearColor AlertRed(1.0f, 0.14f, 0.10f, 1.0f);
	const FLinearColor Unit01Green(0.14f, 1.0f, 0.45f, 1.0f);
	const FLinearColor TokyoTeal(0.12f, 0.84f, 0.94f, 1.0f);
	const FLinearColor TextPrimary(0.94f, 0.96f, 0.97f, 1.0f);
	const FLinearColor TextMuted(0.66f, 0.74f, 0.80f, 1.0f);

	const AWorkbenchPlayerController* PC = Cast<AWorkbenchPlayerController>(GetOwningPlayerController());
	const AWorkbenchCameraPawn* BenchPawn = PC ? Cast<AWorkbenchCameraPawn>(PC->GetPawn()) : nullptr;
	if (BenchPawn && BenchPawn->IsWalking())
	{
		const FSlateFontInfo Font = MakeHUDFont(BaseFont, 12.5f * UIScale, true);
		const FString Hint = TEXT("WASD Walk    |    Mouse Look    |    O Settings    |    V Back to bench");
		const FVector2D Size = MeasureHUDText(Hint, Font);
		const float X = (ScreenW - Size.X) * 0.5f;
		const float Y = ScreenH - Size.Y - 24 * UIScale;
		DrawRect(PanelBg, X - 14, Y - 7, Size.X + 28, Size.Y + 14);
		DrawHUDText(Hint, TextPrimary, X, Y, Font);
		DrawSettings(ScreenW, ScreenH, UIScale, PC, BaseFont);
		return;
	}
	const AMotherboardActor* Board = PC ? PC->GetMotherboard() : nullptr;
	const AMultimeterActor* Meter = PC ? PC->GetMultimeter() : nullptr;
	const UCircuitGraphComponent* Graph = Board ? Board->CircuitGraph.Get() : nullptr;

	const EMotherboardProfile ActiveProfile = Board ? Board->GetActiveBoardProfile() : EMotherboardProfile::NES_CPU_07;
	const FMotherboardInfo BoardInfo = Board ? Board->GetActiveBoardInfo() : AMotherboardActor::GetBoardInfoForProfile(ActiveProfile);
	const bool bPowered = Graph ? Graph->IsBoardPowered() : false;
	const EWorkbenchToolMode ToolMode = PC ? PC->GetActiveToolMode() : EWorkbenchToolMode::Inspect;

	// Common crisp Slate fonts
	const FSlateFontInfo LoupeFont = MakeHUDFont(BaseFont, 12.0f * UIScale, true);
	const FSlateFontInfo PanelTitleFont = MakeHUDFont(BaseFont, 14.5f * UIScale, true);
	const FSlateFontInfo PanelBodyFont = MakeHUDFont(BaseFont, 13.0f * UIScale, false);
	const FSlateFontInfo PanelMetaFont = MakeHUDFont(BaseFont, 12.5f * UIScale, true);
	const FSlateFontInfo PanelHintFont = MakeHUDFont(BaseFont, 11.5f * UIScale, false);
	const FSlateFontInfo TooltipFont = MakeHUDFont(BaseFont, 12.5f * UIScale, true);

	// --- Precompute Bottom Control Hint Strip & Hotbar geometry (needed so Multimeter fits cleanly above) ---
	const FString HintText = TEXT("1-8 Tools  |  V Walk  |  TAB Next  |  M Mode/Temp  |  X Swap/Extract  |  P PWR  |  B Flip  |  R Reset  |  N Boards  |  J Problems  |  K New Fault");
	float HintPt = 12.5f * UIScale;
	FSlateFontInfo HintStripFont = MakeHUDFont(BaseFont, HintPt, true);
	if (MeasureHUDText(HintText, HintStripFont).X > ScreenW - 44.0f)
	{
		HintPt = FMath::Max(10.0f, 11.0f * UIScale);
		HintStripFont = MakeHUDFont(BaseFont, HintPt, true);
	}
	const FVector2D HintSz = MeasureHUDText(HintText, HintStripFont);
	const float StripW = FMath::Min(ScreenW - 20.0f, HintSz.X + 34.0f * UIScale);
	const float StripH = HintSz.Y + 14.0f * UIScale;
	const float StripX = (ScreenW - StripW) * 0.5f;
	const float StripY = ScreenH - StripH - 12.0f;

	const float SlotH = 42.0f * UIScale;
	const float Gap = 6.0f * UIScale;
	const float SlotW = FMath::Min(136.0f * UIScale, (ScreenW - 40.0f - Gap * 7.0f) / 8.0f);
	const float HotbarW = (SlotW * 8.0f) + (Gap * 7.0f);
	const float HotbarX = (ScreenW - HotbarW) * 0.5f;
	const float HotbarY = StripY - SlotH - 10.0f * UIScale;

	// --- Left-Side Board Bay & Problems Navigation ---
	DrawBoardBayNavigation(ScreenW, ScreenH, UIScale, PC, ActiveProfile, BoardInfo.AccentColor, BaseFont);
	DrawProblemsNavigation(ScreenW, ScreenH, UIScale, PC, Board, BaseFont);

	// --- Top-Right Square Cursor Magnifier Loupe ---
	const float LoupeSize = 244.0f * UIScale;
	const float LoupeX = ScreenW - LoupeSize - 24.0f * UIScale;
	const float LoupeY = 22.0f;
	const float LoupeBarH = 28.0f * UIScale;

	const FBoardInspectionInfo& LoupeHover = PC ? PC->GetHoveredInspectionInfo() : FBoardInspectionInfo();
	const bool bLoupeBeep = (ToolMode == EWorkbenchToolMode::Multimeter && Meter && Meter->GetCurrentReading().bContinuityBeep);
	const FLinearColor LoupeBorder = bLoupeBeep ? AlertRed : ((LoupeHover.bValid && LoupeHover.bIsConductive) ? Unit01Green : NervAmber);

	DrawRect(LoupeBorder, LoupeX - 2.0f, LoupeY - 2.0f, LoupeSize + 4.0f, LoupeSize + 4.0f);
	DrawRect(FLinearColor(0.01f, 0.012f, 0.016f, 1.0f), LoupeX, LoupeY, LoupeSize, LoupeSize);

	if (UTextureRenderTarget2D* MagRT = BenchPawn ? BenchPawn->GetMagnifierRenderTarget() : nullptr)
	{
		DrawTexture(MagRT, LoupeX, LoupeY, LoupeSize, LoupeSize, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Opaque);
	}

	const float CX = LoupeX + LoupeSize * 0.5f;
	const float CY = LoupeY + LoupeSize * 0.5f;
	const FLinearColor CrossBg(0.0f, 0.0f, 0.0f, 0.65f);
	DrawRect(CrossBg, CX - 19.0f, CY - 1.5f, 13.0f, 3.0f);
	DrawRect(CrossBg, CX + 6.0f, CY - 1.5f, 13.0f, 3.0f);
	DrawRect(CrossBg, CX - 1.5f, CY - 19.0f, 3.0f, 13.0f);
	DrawRect(CrossBg, CX - 1.5f, CY + 6.0f, 3.0f, 13.0f);
	DrawRect(LoupeBorder, CX - 18.0f, CY - 0.5f, 11.0f, 1.0f);
	DrawRect(LoupeBorder, CX + 7.0f, CY - 0.5f, 11.0f, 1.0f);
	DrawRect(LoupeBorder, CX - 0.5f, CY - 18.0f, 1.0f, 11.0f);
	DrawRect(LoupeBorder, CX - 0.5f, CY + 7.0f, 1.0f, 11.0f);

	const float ZoomFactor = BenchPawn ? BenchPawn->GetMagnifierZoomFactor() : 6.0f;
	DrawRect(FLinearColor(0.015f, 0.018f, 0.024f, 0.84f), LoupeX, LoupeY, LoupeSize, LoupeBarH);
	const FString ZoomLabel = FString::Printf(TEXT("MACRO LOUPE // %.1fx"), ZoomFactor);
	DrawHUDText(TruncateHUDText(ZoomLabel, LoupeSize - 68.0f * UIScale, LoupeFont), NervAmber, LoupeX + 8.0f * UIScale, LoupeY + (LoupeBarH - MeasureHUDText(TEXT("A"), LoupeFont).Y) * 0.5f, LoupeFont);
	if (ToolMode == EWorkbenchToolMode::Multimeter && Meter)
	{
		const bool bHoldingBlk = (Meter->GetActiveLead() == EMultimeterActiveLead::Black);
		const TCHAR* LeadBadge = bHoldingBlk ? TEXT("[COM]") : TEXT("[RED]");
		const FVector2D LBSz = MeasureHUDText(LeadBadge, LoupeFont);
		DrawHUDText(LeadBadge, bHoldingBlk ? TokyoTeal : AlertRed, LoupeX + LoupeSize - LBSz.X - 8.0f * UIScale, LoupeY + (LoupeBarH - LBSz.Y) * 0.5f, LoupeFont);
	}

	FString LoupeLabel = TEXT("WORKBENCH");
	if (LoupeHover.bValid)
	{
		if (LoupeHover.ContactKind == EProbeContactKind::SolderMask)
		{
			LoupeLabel = TEXT("PCB Solder Mask");
		}
		else if (LoupeHover.ContactKind == EProbeContactKind::CopperTrace)
		{
			LoupeLabel = LoupeHover.DisplayName.IsEmpty()
				? FString::Printf(TEXT("Trace %s"), LoupeHover.PrimaryNet.IsNone() ? TEXT("NC") : *LoupeHover.PrimaryNet.ToString())
				: LoupeHover.DisplayName;
		}
		else if (LoupeHover.ContactKind == EProbeContactKind::Via)
		{
			LoupeLabel = FString::Printf(TEXT("%s (%s)"), *LoupeHover.Designator.ToString(), LoupeHover.PrimaryNet.IsNone() ? TEXT("NC") : *LoupeHover.PrimaryNet.ToString());
		}
		else if (LoupeHover.ContactKind == EProbeContactKind::GroundShield)
		{
			LoupeLabel = FString::Printf(TEXT("%s (%s)"), *LoupeHover.Designator.ToString(), *LoupeHover.PrimaryNet.ToString());
		}
		else if (LoupeHover.ContactKind == EProbeContactKind::InsulatedBody)
		{
			LoupeLabel = FString::Printf(TEXT("%s • Insulated Body"), *LoupeHover.Designator.ToString());
		}
		else
		{
			LoupeLabel = LoupeHover.bIsRemoved
				? FString::Printf(TEXT("%s [REMOVED] • %s"), *LoupeHover.Designator.ToString(), LoupeHover.PrimaryNet.IsNone() ? TEXT("NC") : *LoupeHover.PrimaryNet.ToString())
				: FString::Printf(TEXT("%s • %s (%s)"), *LoupeHover.Designator.ToString(), *LoupeHover.PinLabel, LoupeHover.PrimaryNet.IsNone() ? TEXT("NC") : *LoupeHover.PrimaryNet.ToString());
		}
	}
	DrawRect(FLinearColor(0.015f, 0.018f, 0.024f, 0.84f), LoupeX, LoupeY + LoupeSize - LoupeBarH, LoupeSize, LoupeBarH);
	DrawHUDText(TruncateHUDText(LoupeLabel, LoupeSize - 16.0f * UIScale, LoupeFont), LoupeHover.bIsConductive ? Unit01Green : TextPrimary, LoupeX + 8.0f * UIScale, LoupeY + LoupeSize - LoupeBarH + (LoupeBarH - MeasureHUDText(TEXT("A"), LoupeFont).Y) * 0.5f, LoupeFont);

	// --- Clear Multimeter Hit Rects When Inactive ---
	if (ToolMode != EWorkbenchToolMode::Multimeter || !Meter)
	{
		MultimeterPanelRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
		MultimeterModeHitRects.Reset();
		bDraggingMultimeterDial = false;
	}

	// --- Top-Right Panel Below Loupe (Realistic Multimeter OR Rework OR Inspect) ---
	if (PC && ToolMode == EWorkbenchToolMode::Multimeter && Meter)
	{
		DrawMultimeterPanel(ScreenW, ScreenH, LoupeY + LoupeSize, HotbarY, UIScale, PC, Meter, bPowered, BaseFont);

		const FMultimeterReading& R = bMultimeterHold ? HeldMultimeterReading : Meter->GetCurrentReading();
		EMultimeterActiveLead HoveredProbeLead = EMultimeterActiveLead::Red;
		const bool bShowProbeHover = PC->IsHoveringProbe(HoveredProbeLead);
		const FBoardInspectionInfo& Hovered = PC->GetHoveredInspectionInfo();
		float HoverMX = 0.0f;
		float HoverMY = 0.0f;
		const bool bHaveMouse = PC->GetMousePosition(HoverMX, HoverMY);
		const bool bOverDMM = bHaveMouse && MultimeterPanelRect.Contains(FVector2D(HoverMX, HoverMY));
		if (Hovered.bValid && !bShowProbeHover && !PC->IsAdjustingProbeAngle() && !bOverDMM && bHaveMouse)
		{
			FString Tip;
			switch (Hovered.ContactKind)
			{
			case EProbeContactKind::ComponentPin:
				Tip = FString::Printf(TEXT("%s [%s] • %s (%s): %s — %s"),
					*Hovered.Designator.ToString(), *Hovered.ValueString, *Hovered.PinLabel,
					*Hovered.PrimaryNet.ToString(), *R.FormattedDisplay, *R.DiagnosticHint);
				break;
			case EProbeContactKind::Via:
				Tip = FString::Printf(TEXT("%s • Tinned Via (%s): %s — %s"),
					*Hovered.Designator.ToString(), *Hovered.PrimaryNet.ToString(),
					*R.FormattedDisplay, *R.DiagnosticHint);
				break;
			case EProbeContactKind::GroundShield:
				Tip = FString::Printf(TEXT("%s • %s: %s — %s"),
					*Hovered.Designator.ToString(), *Hovered.SurfaceLabel,
					*R.FormattedDisplay, *R.DiagnosticHint);
				break;
			case EProbeContactKind::CopperTrace:
				Tip = FString::Printf(TEXT("%s — Masked (Insulated): %s"),
					*Hovered.DisplayName,
					*R.FormattedDisplay);
				break;
			case EProbeContactKind::InsulatedBody:
				Tip = FString::Printf(TEXT("%s [%s] — %s: %s"),
					*Hovered.Designator.ToString(), *Hovered.ValueString,
					*Hovered.SurfaceLabel, *R.FormattedDisplay);
				break;
			case EProbeContactKind::NoConnectPin:
				Tip = FString::Printf(TEXT("%s • %s (NC): %s — Floating"),
					*Hovered.Designator.ToString(), *Hovered.PinLabel, *R.FormattedDisplay);
				break;
			case EProbeContactKind::SolderMask:
			default:
				Tip = FString::Printf(TEXT("PCB Solder Mask (Insulated): %s"), *R.FormattedDisplay);
				break;
			}
			const FVector2D TSz = MeasureHUDText(Tip, TooltipFont);
			const float PadH = 10.0f * UIScale;
			const float PadV = 6.0f * UIScale;
			const float TX = FMath::Clamp(HoverMX + 18.0f, 12.0f, ScreenW - TSz.X - PadH * 2.0f - 12.0f);
			const float TY = FMath::Clamp(HoverMY - 34.0f, 12.0f, ScreenH - TSz.Y - PadV * 2.0f - 12.0f);
			DrawRect(PanelBg, TX - PadH, TY - PadV, TSz.X + PadH * 2.0f, TSz.Y + PadV * 2.0f);
			DrawRect(R.bContinuityBeep ? AlertRed : (Hovered.bIsConductive ? Unit01Green : NervAmber), TX - PadH, TY - PadV, 3.0f, TSz.Y + PadV * 2.0f);
			DrawHUDText(Tip, R.bContinuityBeep ? AlertRed : TextPrimary, TX, TY, TooltipFont);
		}
	}
	else if (PC && (!PC->IsReworkToolActive() || !Board))
	{
		const FBoardInspectionInfo& Hovered = PC->GetHoveredInspectionInfo();
		const FBoardInspectionInfo& Selected = PC->GetSelectedInspectionInfo();
		const FBoardInspectionInfo& Info = Hovered.IsComponentOrFeature() ? Hovered : Selected;

		if (Info.IsComponentOrFeature())
		{
			const float InspW = FMath::Min(480.0f * UIScale, ScreenW * 0.44f);
			const float MaxTW = InspW - 32.0f * UIScale;
			const FString CondStr = Info.bSuspectFault ? FString::Printf(TEXT("[!] %s"), *Info.VisualCondition) : Info.VisualCondition;
			const float CondH = MeasureWrappedHUDTextHeight(CondStr, MaxTW, PanelBodyFont, 1.18f);
			const float InspH = FMath::Max(152.0f * UIScale, 108.0f * UIScale + CondH + 14.0f * UIScale);
			const float InspX = ScreenW - InspW - 24.0f * UIScale;
			const float InspY = LoupeY + LoupeSize + 12.0f * UIScale;

			DrawRect(PanelBg, InspX, InspY, InspW, InspH);
			DrawRect(Info.bSuspectFault ? AlertRed : NervAmber, InspX + InspW - 3.5f, InspY, 3.5f, InspH);
			DrawRect(NervAmber * FLinearColor(1, 1, 1, 0.35f), InspX, InspY + InspH - 1.5f, InspW, 1.5f);

			const FString HeaderLine = Info.SurfaceLabel.IsEmpty()
				? FString::Printf(TEXT("%s [%s] — %s"), *Info.Designator.ToString(), *Info.ValueString, *Info.PinLabel)
				: FString::Printf(TEXT("%s [%s] — %s"), *Info.Designator.ToString(), *Info.ValueString, *Info.SurfaceLabel);
			DrawHUDText(TruncateHUDText(HeaderLine, MaxTW, PanelTitleFont), Info.bSuspectFault ? AlertRed : NervAmber, InspX + 16.0f * UIScale, InspY + 14.0f * UIScale, PanelTitleFont);

			FString NetLine;
			if (Info.ContactKind == EProbeContactKind::CopperTrace)
			{
				NetLine = FString::Printf(TEXT("Trace Net: %s  (Under Solder Mask)"), Info.PrimaryNet.IsNone() ? TEXT("NC") : *Info.PrimaryNet.ToString());
			}
			else if (Info.ContactKind == EProbeContactKind::InsulatedBody)
			{
				NetLine = TEXT("Surface: Non-Conductive Body");
			}
			else if (Info.PrimaryNet.IsNone())
			{
				NetLine = TEXT("Pin Net: NC");
			}
			else if (Info.SecondaryNet.IsNone())
			{
				NetLine = FString::Printf(TEXT("Net: %s"), *Info.PrimaryNet.ToString());
			}
			else
			{
				NetLine = FString::Printf(TEXT("Pin Net: %s  (Other: %s)"), *Info.PrimaryNet.ToString(), *Info.SecondaryNet.ToString());
			}
			DrawHUDText(TruncateHUDText(NetLine, MaxTW, PanelBodyFont), TextPrimary, InspX + 16.0f * UIScale, InspY + 46.0f * UIScale, PanelBodyFont);
			DrawWrappedHUDText(CondStr, Info.bSuspectFault ? AlertRed : TextMuted, InspX + 16.0f * UIScale, InspY + 74.0f * UIScale, MaxTW, PanelBodyFont, 1.18f);
			DrawHUDText(TEXT("LMB: Select / Click Again: Macro Focus  |  Space: Focus"), TextMuted, InspX + 16.0f * UIScale, InspY + InspH - 28.0f * UIScale, PanelHintFont);
		}
	}

	// --- Floating Hover / Angle Readout Pill for Probes ---
	if (PC && Meter)
	{
		EMultimeterActiveLead HeldLead = EMultimeterActiveLead::Red;
		EMultimeterActiveLead HoveredProbeLead = EMultimeterActiveLead::Red;
		if (PC->IsAdjustingProbeAngle() && PC->IsHoldingAnyProbe(HeldLead))
		{
			float MX = 0.0f;
			float MY = 0.0f;
			if (PC->GetMousePosition(MX, MY))
			{
				const bool bIsBlk = (HeldLead == EMultimeterActiveLead::Black);
				const float TiltDeg = Meter->GetProbeTiltDegrees(HeldLead);
				const FString Tip = FString::Printf(
					TEXT("%s PROBE ANGLE: %.0f deg  (MMB Drag)"),
					bIsBlk ? TEXT("BLACK (COM)") : TEXT("RED (+)"),
					TiltDeg);
				const FLinearColor Accent = bIsBlk ? TokyoTeal : AlertRed;
				const FVector2D TSz = MeasureHUDText(Tip, TooltipFont);
				const float PadH = 10.0f * UIScale;
				const float PadV = 6.0f * UIScale;
				const float TX = FMath::Clamp(MX + 18.0f, 12.0f, ScreenW - TSz.X - PadH * 2.0f - 12.0f);
				const float TY = FMath::Clamp(MY - 34.0f, 12.0f, ScreenH - TSz.Y - PadV * 2.0f - 12.0f);
				DrawRect(PanelBg, TX - PadH, TY - PadV, TSz.X + PadH * 2.0f, TSz.Y + PadV * 2.0f);
				DrawRect(Accent, TX - PadH, TY - PadV, 3.0f, TSz.Y + PadV * 2.0f);
				DrawHUDText(Tip, Accent, TX, TY, TooltipFont);
			}
		}
		else if (PC->IsHoveringProbe(HoveredProbeLead))
		{
			float MX = 0.0f;
			float MY = 0.0f;
			if (PC->GetMousePosition(MX, MY))
			{
				const bool bIsBlk = (HoveredProbeLead == EMultimeterActiveLead::Black);
				const FString Tip = bIsBlk
					? TEXT("BLACK (COM) PROBE — LMB: Pick Up & Select")
					: TEXT("RED (+) PROBE — LMB: Pick Up & Select");
				const FLinearColor Accent = bIsBlk ? TokyoTeal : AlertRed;
				const FVector2D TSz = MeasureHUDText(Tip, TooltipFont);
				const float PadH = 10.0f * UIScale;
				const float PadV = 6.0f * UIScale;
				const float TX = FMath::Clamp(MX + 18.0f, 12.0f, ScreenW - TSz.X - PadH * 2.0f - 12.0f);
				const float TY = FMath::Clamp(MY - 34.0f, 12.0f, ScreenH - TSz.Y - PadV * 2.0f - 12.0f);
				DrawRect(PanelBg, TX - PadH, TY - PadV, TSz.X + PadH * 2.0f, TSz.Y + PadV * 2.0f);
				DrawRect(Accent, TX - PadH, TY - PadV, 3.0f, TSz.Y + PadV * 2.0f);
				DrawHUDText(Tip, TextPrimary, TX, TY, TooltipFont);
			}
		}
	}

	// --- Removed Parts Tray (placed left of Multimeter when DMM is active so it never overlaps) ---
	ReinstallButtonRects.Reset();
	RemovedTrayPanelRect = { FVector2D::ZeroVector, FVector2D::ZeroVector };
	if (Board && Board->GetRemovedComponents().Num() > 0)
	{
		const FSlateFontInfo TrayHeaderFont = MakeHUDFont(BaseFont, 13.0f * UIScale, true);
		const FSlateFontInfo TrayRowFont = MakeHUDFont(BaseFont, 12.0f * UIScale, false);
		const FSlateFontInfo TrayBtnFont = MakeHUDFont(BaseFont, 11.5f * UIScale, true);

		const TArray<FRemovedComponentRecord>& Removed = Board->GetRemovedComponents();
		const int32 ShowCount = FMath::Min(6, Removed.Num());
		const float TrayW = 390.0f * UIScale;
		const float RowH = 34.0f * UIScale;
		const float HeaderH = 34.0f * UIScale;
		const float TrayH = HeaderH + ShowCount * RowH + 10.0f * UIScale;
		const float TrayX = (MultimeterPanelRect.W() > 1.0f)
			? FMath::Max(16.0f, MultimeterPanelRect.Min.X - TrayW - 14.0f * UIScale)
			: (ScreenW - TrayW - 24.0f * UIScale);
		const float TrayY = HotbarY - TrayH - 12.0f * UIScale;
		RemovedTrayPanelRect = { FVector2D(TrayX, TrayY), FVector2D(TrayX + TrayW, TrayY + TrayH) };

		float MX = -1000.0f, MY = -1000.0f;
		if (PC) PC->GetMousePosition(MX, MY);
		const FVector2D MPos(MX, MY);

		DrawRect(PanelBg, TrayX, TrayY, TrayW, TrayH);
		DrawRect(Unit01Green, TrayX, TrayY, TrayW, 2.5f);
		DrawHUDText(FString::Printf(TEXT("REMOVED PARTS TRAY (%d)"), Removed.Num()), Unit01Green, TrayX + 12.0f * UIScale, TrayY + 9.0f * UIScale, TrayHeaderFont);

		for (int32 i = 0; i < ShowCount; ++i)
		{
			const FRemovedComponentRecord& R = Removed[Removed.Num() - 1 - i];
			const float RY = TrayY + HeaderH + 4.0f * UIScale + i * RowH;
			const float BtnW = 104.0f * UIScale;
			const float BtnH = RowH - 6.0f * UIScale;
			const float BtnX = TrayX + TrayW - BtnW - 10.0f * UIScale;
			const FString RowLabel = TruncateHUDText(
				FString::Printf(
					TEXT("%s (%s) %s"),
					*R.Designator.ToString(),
					*R.ValueString,
					R.bWasFaulted ? TEXT("[FAULTED]") : (R.DamagedPadsCount > 0 ? TEXT("[DMG]") : TEXT("[OK]"))),
				TrayW - BtnW - 30.0f * UIScale,
				TrayRowFont);
			DrawHUDText(RowLabel, R.bWasFaulted ? NervAmber : (R.DamagedPadsCount > 0 ? AlertRed : TextPrimary), TrayX + 12.0f * UIScale, RY + (RowH - MeasureHUDText(TEXT("A"), TrayRowFont).Y) * 0.5f, TrayRowFont);

			FUIHitRect BR{ FVector2D(BtnX, RY + 3.0f * UIScale), FVector2D(BtnX + BtnW, RY + 3.0f * UIScale + BtnH) };
			ReinstallButtonRects.Add(TPair<FName, FUIHitRect>(R.Designator, BR));
			const bool bHov = BR.Contains(MPos);
			DrawRect(bHov ? FLinearColor(0.08f, 0.24f, 0.14f, 0.98f) : FLinearColor(0.04f, 0.12f, 0.08f, 0.95f), BR.Min.X, BR.Min.Y, BtnW, BtnH);
			DrawHUDTextCentered(TEXT("REINSTALL"), bHov ? FLinearColor::White : Unit01Green, BR.Min.X, BR.Min.Y, BtnW, BtnH, TrayBtnFont);
		}
	}

	// Draw the floating panel above the tray and drawers, matching click priority.
	if (PC && PC->IsReworkToolActive() && Board)
	{
		float MX = -1000.0f, MY = -1000.0f;
		const bool bHaveMouse = PC->GetMousePosition(MX, MY);
		const FVector2D Mouse(MX, MY);
		if (!PC->IsInputKeyDown(EKeys::LeftMouseButton))
		{
			EndReworkPanelDrag();
		}
		if (bHaveMouse)
		{
			ReworkPanel.Drag(Mouse);
		}
		ReworkPanel.Layout(ScreenW, HotbarY, LoupeY + LoupeSize + 12.0f * UIScale, UIScale, bPowered);
		const float RPX = ReworkPanel.Bounds.Min.X;
		const float RPY = ReworkPanel.Bounds.Min.Y;
		const float RPW = ReworkPanel.Bounds.GetSize().X;
		const float RPH = ReworkPanel.Bounds.GetSize().Y;
		const float ContentW = RPW - 32.0f * UIScale;

		const ADesolderToolsActor* Tools = PC->GetDesolderTools();
		const bool bHoldingPart = Board->IsHoldingComponentWithTweezers();
		const ETweezerGrabPhase GrabPhase = Board->GetTweezerGrabPhase();
		FPadSolderState Pad;
		FName Component, Pin;
		const bool bHasPad = Board->GetPadSolderState(PC->GetHoveredPadIndex(), Pad, Component, Pin);
		// Tweezers target a component body, which can overlap a different part's pads.
		const FComponentDesolderSummary S = bHasPad && ToolMode != EWorkbenchToolMode::Tweezers
			? Board->GetComponentDesolderSummary(Component) : PC->GetTargetDesolderSummary();
		const bool bShowPin = bHasPad && (!S.bValid || S.Designator == Component);
		const float Liquidus = Board->GetSolderLiquidusC();
		FReworkReadout Reading = bShowPin ? FReworkReadout(Pin, Pad, Liquidus) : FReworkReadout(S);
		if (bShowPin && PC->IsSolderFeedRequested() && !Pad.bPadLifted)
		{
			if (Pad.SolderAmount >= FPadSolderState::MaxSolderAmount) Reading.Detail += TEXT("  FULL");
			else if (Pad.TemperatureC < Liquidus) Reading.Detail += TEXT("  PREHEATING");
			else Reading.Detail += TEXT("  FEEDING");
		}
		FLinearColor ReadingColor = TextPrimary;
		if (bShowPin)
		{
			switch (Pad.GetStatus(Liquidus))
			{
			case EPadSolderStatus::Damaged: ReadingColor = AlertRed; break;
			case EPadSolderStatus::Cleared: ReadingColor = Unit01Green; break;
			case EPadSolderStatus::Molten: ReadingColor = FLinearColor(0.92f, 0.96f, 1.0f); break;
			case EPadSolderStatus::Pasty: ReadingColor = FLinearColor(1.0f, 0.74f, 0.14f); break;
			case EPadSolderStatus::Heating: ReadingColor = NervAmber; break;
			default: ReadingColor = Pad.bColdJoint ? AlertRed : TextPrimary; break;
			}
		}

		const FLinearColor ToolAccent = (ToolMode == EWorkbenchToolMode::HotAir) ? AlertRed
			: ((ToolMode == EWorkbenchToolMode::DesolderPump) ? TokyoTeal
			: ((ToolMode == EWorkbenchToolMode::Tweezers) ? Unit01Green
			: NervAmber));

		DrawRect(PanelBg, RPX, RPY, RPW, RPH);
		DrawRect((S.bReadyToExtract || bHoldingPart) ? Unit01Green : ToolAccent, RPX + RPW - 3.5f, RPY, 3.5f, RPH);
		DrawRect(ToolAccent * FLinearColor(1, 1, 1, 0.35f), RPX, RPY + RPH - 1.5f, RPW, 1.5f);

		FString ToolName = TEXT("REWORK TOOL");
		FString ToolActionHint;
		switch (ToolMode)
		{
		case EWorkbenchToolMode::SolderingIron:
			ToolName = TEXT("SOLDERING IRON");
			ToolActionHint = TEXT("Hold LMB: Heat  |  Shift+LMB: Feed Solder  |  [M]: Temp");
			break;
		case EWorkbenchToolMode::HotAir:
			ToolName = TEXT("HOT AIR GUN");
			ToolActionHint = TEXT("Hold LMB: Reflow Area  |  [M]: Nozzle/Temp");
			break;
		case EWorkbenchToolMode::DesolderPump:
			ToolName = TEXT("DESOLDERING PUMP");
			ToolActionHint = (Tools && !Tools->IsPumpCocked())
				? TEXT("LMB or [M]: Cock Spring Plunger")
				: TEXT("LMB on Molten Pad: Vacuum Suck Solder");
			break;
		case EWorkbenchToolMode::DesolderWick:
			ToolName = TEXT("COPPER WICK BRAID");
			ToolActionHint = TEXT("Hold LMB: Heat & Absorb  |  [M]: Fresh Copper");
			break;
		case EWorkbenchToolMode::FluxSyringe:
			ToolName = TEXT("ROSIN FLUX SYRINGE");
			ToolActionHint = TEXT("LMB: Apply one drop to a pad or via");
			break;
		case EWorkbenchToolMode::Tweezers:
			ToolName = TEXT("ESD TWEEZERS");
			ToolActionHint = bHoldingPart
				? TEXT("LMB on Pads: Place  |  LMB on Mat: Drop  |  [M]: Rot 90")
				: TEXT("LMB: Pick Up / Pull  |  Shift+LMB: Force Peel");
			break;
		default: break;
		}

		const FString PresetStr = Tools ? Tools->GetActivePresetLabel(ToolMode) : TEXT("");
		const bool bMini = ReworkPanel.bMinimized;
		const FBox2D& Toggle = ReworkPanel.Toggle;
		const bool bOverToggle = Toggle.IsInsideOrOn(Mouse);
		const bool bHighlight = ReworkPanel.DragOffset.IsSet() || (ReworkPanel.Header.IsInsideOrOn(Mouse) && !bOverToggle);
		if (bHighlight)
		{
			DrawRect(ToolAccent * FLinearColor(1, 1, 1, 0.12f), RPX, RPY, RPW, ReworkPanel.Header.GetSize().Y);
		}
		for (int32 Row = 0; Row < 3; ++Row)
		{
			DrawRect(bHighlight ? ToolAccent : TextMuted, RPX + 9.0f * UIScale, RPY + (15 + Row * 5) * UIScale, 9.0f * UIScale, 2.0f * UIScale);
		}
		const FString Header = (bMini && bPowered ? TEXT("LIVE  //  ") : TEXT("REWORK  //  ")) + ToolName
			+ (PresetStr.IsEmpty() ? FString() : TEXT("  [M] ") + PresetStr);
		DrawHUDText(TruncateHUDText(Header, RPW - 74.0f * UIScale, PanelTitleFont), bMini && bPowered ? AlertRed : ToolAccent,
			RPX + 25.0f * UIScale, RPY + 10.0f * UIScale, PanelTitleFont);
		DrawRect(bOverToggle ? ToolAccent : FLinearColor(0.06f, 0.07f, 0.09f, 1.0f), Toggle.Min.X, Toggle.Min.Y, Toggle.GetSize().X, Toggle.GetSize().Y);
		DrawHUDTextCentered(bMini ? TEXT("+") : TEXT("−"), bOverToggle ? FLinearColor::Black : ToolAccent,
			Toggle.Min.X, Toggle.Min.Y, Toggle.GetSize().X, Toggle.GetSize().Y, PanelTitleFont, false);

		if (!bMini)
		{
			float CurY = RPY + 42.0f * UIScale;
			if (bPowered)
			{
				const float WarnH = 26.0f * UIScale;
				DrawRect(FLinearColor(0.30f, 0.04f, 0.02f, 0.96f), RPX + 14.0f * UIScale, CurY, RPW - 30.0f * UIScale, WarnH);
				DrawHUDTextCentered(TEXT("BOARD LIVE — PRESS [P] TO CUT POWER"), AlertRed, RPX + 14.0f * UIScale, CurY, RPW - 30.0f * UIScale, WarnH, PanelMetaFont);
				CurY += WarnH + 8.0f * UIScale;
			}

			// Tool-specific live physical status bar
			if (ToolMode == EWorkbenchToolMode::SolderingIron && Tools)
			{
				const float LiveTip = Tools->GetCurrentIronTipTempC();
				const float TgtTip = Tools->GetIronTargetTempC();
				const bool bDroop = (TgtTip - LiveTip > 10.0f);
				DrawHUDText(
					FString::Printf(TEXT("Tip: %.0fC / Target %.0fC%s"), LiveTip, TgtTip, bDroop ? TEXT("  [THERMAL DROOP]") : TEXT("")),
					bDroop ? NervAmber : TextPrimary, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				CurY += 26.0f * UIScale;
			}
			else if (ToolMode == EWorkbenchToolMode::DesolderPump && Tools)
			{
				const bool bCocked = Tools->IsPumpCocked();
				const float BoxH = 26.0f * UIScale;
				DrawRect(bCocked ? FLinearColor(0.03f, 0.16f, 0.18f, 0.95f) : FLinearColor(0.24f, 0.11f, 0.02f, 0.95f), RPX + 16.0f * UIScale, CurY, ContentW, BoxH);
				DrawHUDTextCentered(bCocked ? TEXT("[COCKED — LMB TO FIRE VACUUM]") : TEXT("[FIRED — LMB OR M TO COCK]"),
					bCocked ? TokyoTeal : NervAmber, RPX + 16.0f * UIScale, CurY, ContentW, BoxH, PanelMetaFont);
				CurY += BoxH + 8.0f * UIScale;
			}
			else if (ToolMode == EWorkbenchToolMode::DesolderWick && Tools)
			{
				const float Sat = Tools->GetWickSaturation();
				const float BarW = RPW - 165.0f * UIScale;
				DrawHUDText(FString::Printf(TEXT("Braid: %.0f%%"), Sat * 100.0f), Sat > 0.75f ? AlertRed : TextPrimary, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				DrawRect(FLinearColor(0.06f, 0.07f, 0.09f, 0.95f), RPX + 145.0f * UIScale, CurY + 3.0f * UIScale, BarW, 14.0f * UIScale);
				DrawRect(FLinearColor::LerpUsingHSV(FLinearColor(0.84f, 0.48f, 0.22f), FLinearColor(0.86f, 0.88f, 0.92f), Sat), RPX + 145.0f * UIScale, CurY + 3.0f * UIScale, BarW * Sat, 14.0f * UIScale);
				CurY += 26.0f * UIScale;
			}
			else if (ToolMode == EWorkbenchToolMode::Tweezers && GrabPhase == ETweezerGrabPhase::Carrying)
			{
				const float BoxH = 28.0f * UIScale;
				DrawRect(FLinearColor(0.04f, 0.18f, 0.10f, 0.95f), RPX + 16.0f * UIScale, CurY, ContentW, BoxH);
				DrawHUDTextCentered(FString::Printf(TEXT("HOLDING %s — LMB Mat: Drop | Pads: Place | [M]: Rot 90"), *Board->GetHeldComponentDesignator().ToString()),
					Unit01Green, RPX + 16.0f * UIScale, CurY, ContentW, BoxH, PanelHintFont);
				CurY += BoxH + 8.0f * UIScale;
			}
			else if (ToolMode == EWorkbenchToolMode::Tweezers && GrabPhase == ETweezerGrabPhase::TuggingStuck)
			{
				const float Tens = Board->GetTweezerPullTension();
				const float BarW = RPW - 165.0f * UIScale;
				DrawHUDText(FString::Printf(TEXT("Pull: %.0f%%"), Tens * 100.0f), Tens > 0.70f ? AlertRed : NervAmber, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				DrawRect(FLinearColor(0.06f, 0.07f, 0.09f, 0.95f), RPX + 145.0f * UIScale, CurY + 3.0f * UIScale, BarW, 15.0f * UIScale);
				DrawRect(Tens > 0.70f ? AlertRed : NervAmber, RPX + 145.0f * UIScale, CurY + 3.0f * UIScale, BarW * Tens, 15.0f * UIScale);
				CurY += 26.0f * UIScale;
			}

			if (S.bValid || bShowPin)
			{
				const FString Part = S.bValid ? FString::Printf(TEXT("%s [%s]"), *S.Designator.ToString(), *S.ValueString) : Component.ToString();
				const FString PartLine = FString::Printf(TEXT("%s  •  Liquidus %.0fC%s"), *Part, Liquidus, S.bAwaitingSolder ? TEXT(" [DRY]") : TEXT(""));
				DrawHUDText(TruncateHUDText(PartLine, ContentW, PanelMetaFont), FLinearColor::White, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				CurY += 24.0f * UIScale;
				DrawHUDText(TruncateHUDText(Reading.Detail, ContentW, PanelMetaFont), ReadingColor, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				CurY += 24.0f * UIScale;

				// Temperature bar + Melt fraction bar
				const float HalfW = (RPW - 44.0f * UIScale) * 0.5f;
				const float BarH = 20.0f * UIScale;
				const float TempNorm = FMath::Clamp((Reading.TemperatureC - 25.0f) / 360.0f, 0.0f, 1.0f);
				const float LiqNorm = FMath::Clamp((Liquidus - 25.0f) / 360.0f, 0.0f, 1.0f);
				DrawRect(FLinearColor(0.06f, 0.07f, 0.09f, 0.95f), RPX + 16.0f * UIScale, CurY, HalfW, BarH);
				const FLinearColor BarCol = (Reading.TemperatureC >= Liquidus)
					? FLinearColor(0.92f, 0.94f, 0.98f, 1.0f)
					: ((Reading.TemperatureC >= 70.0f) ? NervAmber : TokyoTeal);
				DrawRect(BarCol, RPX + 16.0f * UIScale, CurY, HalfW * TempNorm, BarH);
				DrawRect(FLinearColor::White, RPX + 16.0f * UIScale + HalfW * LiqNorm - 1.5f, CurY - 2.0f, 3.0f, BarH + 4.0f);

				const float MeltX = RPX + 26.0f * UIScale + HalfW;
				DrawRect(FLinearColor(0.06f, 0.07f, 0.09f, 0.95f), MeltX, CurY, HalfW, BarH);
				DrawRect(Reading.Melt >= 0.78f ? FLinearColor(0.92f, 0.95f, 1.0f, 1.0f) : FLinearColor(1.0f, 0.72f, 0.14f, 1.0f), MeltX, CurY, HalfW * Reading.Melt, BarH);
				const FSlateFontInfo BarFont = MakeHUDFont(BaseFont, 11.0f * UIScale, true);
				DrawHUDTextCentered(FString::Printf(TEXT("%sMELT %.0f%%"), bShowPin ? TEXT("") : TEXT("AVG "), Reading.Melt * 100.0f), Reading.Melt > 0.35f ? FLinearColor(0.05f, 0.06f, 0.08f, 1.0f) : TextPrimary, MeltX, CurY, HalfW, BarH, BarFont, false);
				CurY += BarH + 8.0f * UIScale;

				const FString Materials = FString::Printf(TEXT("%s • Oxide %.0f%%"), *Reading.Materials, Reading.Oxidation * 100.0f);
				DrawHUDText(TruncateHUDText(Materials, ContentW, PanelBodyFont), ReadingColor, RPX + 16.0f * UIScale, CurY, PanelBodyFont);
				CurY += 26.0f * UIScale;

				if (S.bValid)
				{
					const FString Counts = FString::Printf(
						TEXT("All pins: %d CLR | %d MLT | %d PST | %d SLD | %d DMG"),
						S.ClearedPins, S.MoltenPins, S.PastyPins, FMath::Max(0, S.SolidPins - S.PastyPins), S.DamagedPads);
					DrawHUDText(TruncateHUDText(Counts, ContentW, PanelMetaFont), S.DamagedPads > 0 ? AlertRed : TextMuted, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
					CurY += 24.0f * UIScale;
				}

				if (S.bValid && !S.bCanBeRemoved)
				{
					DrawHUDText(TruncateHUDText(S.NonRemovableReason, ContentW, PanelMetaFont), AlertRed, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				}
				else if (S.bAwaitingSolder)
				{
					DrawHUDText(TEXT("DRY PADS — [3] Iron + Shift+LMB to solder!"), NervAmber, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				}
				else if (S.bReadyToExtract)
				{
					DrawHUDText(TEXT("FREE — [8] TWEEZERS to grab or [X]"), Unit01Green, RPX + 16.0f * UIScale, CurY, PanelMetaFont);
				}
				else
				{
					DrawHUDText(TruncateHUDText(ToolActionHint, ContentW, PanelHintFont), TokyoTeal, RPX + 16.0f * UIScale, CurY, PanelHintFont);
				}
			}
			else
			{
				DrawHUDText(TEXT("Hover over a component or solder joint."), TextMuted, RPX + 16.0f * UIScale, CurY + 6.0f * UIScale, PanelBodyFont);
				DrawHUDText(TruncateHUDText(ToolActionHint, ContentW, PanelHintFont), TokyoTeal, RPX + 16.0f * UIScale, CurY + 32.0f * UIScale, PanelHintFont);
			}

			const FString& Feedback = PC->GetReworkFeedbackText();
			if (!Feedback.IsEmpty())
			{
				DrawHUDText(TruncateHUDText(Feedback, ContentW, PanelMetaFont), NervAmber, RPX + 16.0f * UIScale, RPY + RPH - 26.0f * UIScale, PanelMetaFont);
			}
		}

		if (bShowPin && bHaveMouse && !IsPointOverInteractiveUI(Mouse))
		{
			const FString Tip = FString::Printf(TEXT("%s %s • %s"), *Component.ToString(), *Reading.Detail, *Reading.Materials);
			const FVector2D TSz = MeasureHUDText(Tip, TooltipFont);
			const float PadH = 10.0f * UIScale;
			const float PadV = 6.0f * UIScale;
			const FVector2D Size = TSz + FVector2D(PadH, PadV) * 2.0;
			FVector2D Origin(FMath::Clamp(MX + 8.0, 4.0, ScreenW - Size.X - 4.0),
				FMath::Clamp(MY - Size.Y - 10.0, 4.0, ScreenH - Size.Y - 4.0));
			if (ReworkPanel.Bounds.Intersect(FBox2D(Origin, Origin + Size)))
			{
				if (MX < RPX && RPX > Size.X + 12.0) Origin.X = RPX - Size.X - 8.0;
				else if (MX > RPX + RPW && RPX + RPW + Size.X + 12.0 < ScreenW) Origin.X = RPX + RPW + 8.0;
				else Origin.Y = RPY > Size.Y + 12.0 ? RPY - Size.Y - 8.0 : RPY + RPH + 8.0;
			}
			DrawRect(PanelBg, Origin.X, Origin.Y, Size.X, Size.Y);
			DrawRect(ReadingColor, Origin.X, Origin.Y, 3.0f, Size.Y);
			DrawHUDText(Tip, ReadingColor, Origin.X + PadH, Origin.Y + PadV, TooltipFont);
		}
	}
	else
	{
		ReworkPanel.Hide();
	}

	// --- Bottom-Center 8-Slot Interactive NERV Tool Hotbar ---
	struct FHotbarSlotDef
	{
		EWorkbenchToolMode Mode;
		const TCHAR* Label;
	};
	const FHotbarSlotDef Slots[8] = {
		{ EWorkbenchToolMode::Inspect, TEXT("[1] INSPECT") },
		{ EWorkbenchToolMode::Multimeter, TEXT("[2] DMM") },
		{ EWorkbenchToolMode::SolderingIron, TEXT("[3] IRON") },
		{ EWorkbenchToolMode::HotAir, TEXT("[4] HOT AIR") },
		{ EWorkbenchToolMode::DesolderPump, TEXT("[5] PUMP") },
		{ EWorkbenchToolMode::DesolderWick, TEXT("[6] WICK") },
		{ EWorkbenchToolMode::FluxSyringe, TEXT("[7] FLUX") },
		{ EWorkbenchToolMode::Tweezers, TEXT("[8] TWEEZERS") }
	};
	const FSlateFontInfo HotbarFont = MakeHUDFont(BaseFont, FMath::Min(12.5f * UIScale, SlotW * 0.10f), true);
	HotbarSlotRects.Reset();

	float HotbarMX = -1000.0f, HotbarMY = -1000.0f;
	if (PC) PC->GetMousePosition(HotbarMX, HotbarMY);
	const FVector2D HotbarMPos(HotbarMX, HotbarMY);

	for (int32 i = 0; i < 8; ++i)
	{
		const bool bActive = (ToolMode == Slots[i].Mode);
		const float SX = HotbarX + i * (SlotW + Gap);
		FUIHitRect SR{ FVector2D(SX, HotbarY), FVector2D(SX + SlotW, HotbarY + SlotH) };
		HotbarSlotRects.Add(TPair<EWorkbenchToolMode, FUIHitRect>(Slots[i].Mode, SR));
		const bool bHover = SR.Contains(HotbarMPos);

		DrawRect(bActive ? FLinearColor(0.16f, 0.07f, 0.01f, 0.96f) : (bHover ? FLinearColor(0.06f, 0.07f, 0.09f, 0.95f) : PanelBg), SX, HotbarY, SlotW, SlotH);
		DrawRect(bActive ? NervAmber : (bHover ? TokyoTeal : TextMuted * FLinearColor(1, 1, 1, 0.35f)), SX, HotbarY, SlotW, bActive ? 2.5f : 1.0f);
		DrawHUDTextCentered(Slots[i].Label, bActive ? NervAmber : (bHover ? FLinearColor::White : TextPrimary), SX, HotbarY, SlotW, SlotH, HotbarFont);
	}

	// --- Bottom Control Hint Strip ---
	DrawRect(PanelBg, StripX, StripY, StripW, StripH);
	DrawHUDTextCentered(HintText, TextPrimary, StripX, StripY, StripW, StripH, HintStripFont);
	DrawSettings(ScreenW, ScreenH, UIScale, PC, BaseFont);
}
