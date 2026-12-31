#pragma once

#include "CoreMinimal.h"
#include "Circuit/CircuitTypes.h"

// The tooltip and the panel share these strings and bar values for one joint.
struct FReworkReadout
{
	FString Detail;
	FString Materials;
	float TemperatureC;
	float Melt;
	float Oxidation;

	explicit FReworkReadout(const FComponentDesolderSummary& Summary)
		: TemperatureC(Summary.MaxPadTempC), Melt(Summary.AvgMeltFraction), Oxidation(Summary.AvgOxidation)
	{
		Detail = FString::Printf(TEXT("All pins  •  Max %.0fC"), TemperatureC);
		Materials = TEXT("Avg: ") + FormatMaterials(Summary.AvgSolderRemaining, Summary.AvgFluxAmount);
	}

	FReworkReadout(FName Pin, const FPadSolderState& State, float LiquidusC)
		: TemperatureC(State.TemperatureC), Melt(State.MeltFraction), Oxidation(State.Oxidation)
	{
		FString Status;
		switch (State.GetStatus(LiquidusC))
		{
		case EPadSolderStatus::Damaged: Status = TEXT("LIFTED"); break;
		case EPadSolderStatus::Cleared: Status = TEXT("CLEARED"); break;
		case EPadSolderStatus::Molten: Status = FString::Printf(TEXT("MOLTEN (%.0f%%)"), Melt * 100.0f); break;
		case EPadSolderStatus::Pasty: Status = FString::Printf(TEXT("PASTY (%.0f%%)"), Melt * 100.0f); break;
		case EPadSolderStatus::Heating: Status = TEXT("HEATING"); break;
		default: Status = State.bColdJoint ? TEXT("COLD JOINT") : TEXT("SOLID"); break;
		}
		const FString Label = Pin.IsNone() ? TEXT("Via") : TEXT("Pin ") + Pin.ToString();
		Detail = FString::Printf(TEXT("%s: %.0fC [%s]"), *Label, TemperatureC, *Status);
		Materials = FormatMaterials(State.SolderAmount, State.FluxAmount);
	}

	static FString FormatMaterials(float Solder, float Flux)
	{
		return FString::Printf(TEXT("Solder %.0f%% • Flux %.0f%%"), Solder * 100.0f, Flux * 100.0f);
	}
};

struct FReworkPanel
{
	FBox2D Bounds{ForceInit};
	FBox2D Header{ForceInit};
	FBox2D Toggle{ForceInit};
	bool bMinimized = false;
	TOptional<FVector2D> DragOffset;
	TOptional<FVector2D> Position;

	void Hide()
	{
		Bounds.Init();
		DragOffset.Reset();
	}

	bool Contains(const FVector2D& Point) const
	{
		return Bounds.bIsValid && Bounds.IsInsideOrOn(Point);
	}

	bool Press(const FVector2D& Point)
	{
		if (!Contains(Point)) return false;
		if (Toggle.IsInsideOrOn(Point))
		{
			bMinimized = !bMinimized;
		}
		else if (Header.IsInsideOrOn(Point))
		{
			DragOffset = Point - Bounds.Min;
		}
		// Consume body clicks too, so a tool never fires through the panel.
		return true;
	}

	void Drag(const FVector2D& Point)
	{
		if (DragOffset.IsSet()) Position = Point - DragOffset.GetValue();
	}

	void Layout(float ScreenW, float HotbarY, float DefaultY, float Scale, bool bPowered)
	{
		const double Margin = 8.0 * Scale;
		const double Width = FMath::Min(500.0 * Scale, ScreenW - 2.0 * Margin);
		const float HeaderH = 42.0f * Scale;
		const float Height = bMinimized ? HeaderH : (bPowered ? 316.0f : 284.0f) * Scale;
		const FVector2D Default(ScreenW - Width - 24.0f * Scale, DefaultY);
		const FVector2D Desired = Position.Get(Default);
		const FVector2D Origin(
			FMath::Clamp(Desired.X, Margin, FMath::Max(Margin, ScreenW - Width - Margin)),
			FMath::Clamp(Desired.Y, Margin, FMath::Max(Margin, HotbarY - Height - Margin)));
		Bounds = FBox2D(Origin, Origin + FVector2D(Width, Height));
		Header = FBox2D(Origin, Origin + FVector2D(Width, HeaderH));
		Toggle = FBox2D(Origin + FVector2D(Width - 42.0f * Scale, 6.0f * Scale),
			Header.Max - FVector2D(10.0f * Scale, 6.0f * Scale));
	}
};
