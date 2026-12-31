// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CircuitTypes.generated.h"

UENUM(BlueprintType)
enum class EMotherboardProfile : uint8
{
	NES_CPU_07 UMETA(DisplayName = "NES-001 (NES-CPU-07)"),
	ASUS_ROG_Z790 UMETA(DisplayName = "ASUS ROG STRIX Z790-E GAMING")
};

USTRUCT(BlueprintType)
struct FMotherboardInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	EMotherboardProfile Profile = EMotherboardProfile::NES_CPU_07;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString BoardId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString ShortCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString Subtitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString EraBadge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString DimensionsLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString PartsSummary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString SymptomBrief;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FName GroundNetName = TEXT("/GND");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FName GroundPadRef = TEXT("P3.6");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FName PrimaryFaultRef = TEXT("C1");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FLinearColor AccentColor = FLinearColor(0.14f, 0.85f, 0.45f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motherboard")
	FString JsonRelativePath;
};

UENUM(BlueprintType)
enum class EWorkbenchToolMode : uint8
{
	Inspect,
	Multimeter,
	SolderingIron,
	HotAir,
	DesolderPump,
	DesolderWick,
	FluxSyringe,
	Tweezers
};

UENUM(BlueprintType)
enum class EPadSolderStatus : uint8
{
	Solid,
	Heating,
	Pasty,
	Molten,
	Cleared,
	Damaged
};

UENUM(BlueprintType)
enum class ETweezerGrabPhase : uint8
{
	Idle,
	TuggingStuck,
	Extracting,
	Carrying
};

UENUM(BlueprintType)
enum class EReworkHeatPreset : uint8
{
	Low,
	Medium,
	High
};

USTRUCT(BlueprintType)
struct FPadSolderState
{
	GENERATED_BODY()

	static constexpr float MaxSolderAmount = 1.15f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float TemperatureC = 25.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float SolderAmount = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float FluxAmount = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float ThermalStress = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bPadLifted = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float MeltFraction = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float Oxidation = 0.12f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float ThermalSinkFactor = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bColdJoint = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bIsThroughHole = false;

	bool IsCleared() const { return SolderAmount <= 0.12f; }
	bool IsMolten(float LiquidusC) const { return !IsCleared() && (MeltFraction >= 0.78f || TemperatureC >= LiquidusC); }
	bool IsPasty(float LiquidusC) const { return !IsCleared() && !IsMolten(LiquidusC) && MeltFraction >= 0.12f; }
	bool IsPinFree(float LiquidusC) const { return bPadLifted || IsCleared() || IsMolten(LiquidusC); }

	EPadSolderStatus GetStatus(float LiquidusC) const
	{
		if (bPadLifted) return EPadSolderStatus::Damaged;
		if (IsCleared()) return EPadSolderStatus::Cleared;
		if (IsMolten(LiquidusC)) return EPadSolderStatus::Molten;
		if (IsPasty(LiquidusC)) return EPadSolderStatus::Pasty;
		if (TemperatureC >= 65.0f) return EPadSolderStatus::Heating;
		return EPadSolderStatus::Solid;
	}
};

USTRUCT(BlueprintType)
struct FComponentDesolderSummary
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bValid = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	FName Designator = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	FString ValueString;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bIsInstalled = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bCanBeRemoved = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	FString NonRemovableReason;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	int32 TotalPins = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	int32 ClearedPins = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	int32 PastyPins = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	int32 MoltenPins = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	int32 SolidPins = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	int32 DamagedPads = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float MaxPadTempC = 25.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float AvgSolderRemaining = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float AvgFluxAmount = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float AvgMeltFraction = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float AvgOxidation = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	float LiquidusTempC = 183.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bReadyToExtract = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bAwaitingSolder = false;
};

UENUM(BlueprintType)
enum class EMultimeterMode : uint8
{
	DCVolts,
	ACVolts,
	Resistance,
	Continuity,
	Diode,
	Capacitance,
	Frequency
};

UENUM(BlueprintType)
enum class EMultimeterActiveLead : uint8
{
	Red,
	Black
};

UENUM(BlueprintType)
enum class EBoardComponentType : uint8
{
	ElectrolyticCapacitor,
	SMDCapacitor,
	Resistor,
	Fuse,
	MOSFET,
	VoltageRegulator,
	Inductor,
	ICChip,
	SlotOrSocket,
	Connector,
	TestPad,
	StatusLED
};

UENUM(BlueprintType)
enum class EFaultMode : uint8
{
	None,
	ShortToGround,
	OpenCircuit,
	DegradedHighESR,
	CrackedTrace
};

UENUM(BlueprintType)
enum class EProblemDifficulty : uint8
{
	Easy UMETA(DisplayName = "Easy"),
	Medium UMETA(DisplayName = "Medium"),
	Hard UMETA(DisplayName = "Hard")
};

UENUM(BlueprintType)
enum class EProblemDifficultyFilter : uint8
{
	Any UMETA(DisplayName = "Any"),
	Easy UMETA(DisplayName = "Easy"),
	Medium UMETA(DisplayName = "Medium"),
	Hard UMETA(DisplayName = "Hard")
};

UENUM(BlueprintType)
enum class EProblemVisualCue : uint8
{
	None UMETA(DisplayName = "None (Probe Only)"),
	SubtleScorch UMETA(DisplayName = "Subtle Scorch"),
	BurnDamage UMETA(DisplayName = "Burn Damage")
};

USTRUCT(BlueprintType)
struct FBoardProblem
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FString ProblemId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	EMotherboardProfile BoardProfile = EMotherboardProfile::NES_CPU_07;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	EProblemDifficulty Difficulty = EProblemDifficulty::Easy;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FString Title;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FString SymptomBrief;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FName FaultDesignator = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FString ComponentValue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	EFaultMode FaultMode = EFaultMode::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FName AffectedNet = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FName ReferenceNet = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	EProblemVisualCue VisualCue = EProblemVisualCue::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	float BurnIntensity = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	bool bCanBeSeenVisually = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	bool bIsSolved = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	bool bSolutionRevealed = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FString RootCauseSummary;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	TArray<FString> DiagnosticSteps;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FString RepairAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	FString ExpectedHealthyReading;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Problem")
	TArray<FString> ChecklistLabels;

	bool IsValid() const
	{
		return !FaultDesignator.IsNone();
	}
};

UENUM(BlueprintType)
enum class EProbeContactKind : uint8
{
	None,
	ComponentPin,
	Via,
	CopperTrace,
	GroundShield,
	NoConnectPin,
	SolderMask,
	InsulatedBody
};

USTRUCT(BlueprintType)
struct FCircuitNet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FName NetName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	float NominalVoltage = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	float SolvedVoltage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	bool bIsGround = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	bool bIsPowerSource = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	bool bIsShortedToGround = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	float EffectiveResistanceToGround = 1e9f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	float SolvedFrequencyHz = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	float SolvedACVrms = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	FString SignalDescription;
};

USTRUCT(BlueprintType)
struct FBoardComponentSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FName Designator = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FString ValueString;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	TArray<FName> PinNames;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	TArray<FName> PinNets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	EBoardComponentType ComponentType = EBoardComponentType::Resistor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FName NetA = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FName NetB = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FName ControlNet = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	float NominalResistanceOhms = 1e7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	float CapacitanceFarads = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	float RegulatedOutputVoltage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	EFaultMode ActiveFault = EFaultMode::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	bool bIsInstalled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	bool bVisuallyDamaged = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	FString VisualNotes;
};

USTRUCT(BlueprintType)
struct FBoardInspectionInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	bool bValid = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	bool bIsTestPad = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FName Designator = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FString DisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FString ValueString;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FString PinLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FVector PinWorldLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	bool bIsFaulted = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	EBoardComponentType ComponentType = EBoardComponentType::Resistor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FName PrimaryNet = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FName SecondaryNet = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FString VisualCondition;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	bool bSuspectFault = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	EProbeContactKind ContactKind = EProbeContactKind::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	bool bIsConductive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FVector ExactWorldLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	FString SurfaceLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspection")
	bool bIsRemoved = false;

	bool HasElectricalContact() const
	{
		return bValid && bIsConductive && !PrimaryNet.IsNone();
	}

	bool IsComponentOrFeature() const
	{
		return bValid && ContactKind != EProbeContactKind::SolderMask && ContactKind != EProbeContactKind::None;
	}
};

USTRUCT(BlueprintType)
struct FMultimeterReading
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	bool bValid = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	EMultimeterMode Mode = EMultimeterMode::DCVolts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FName RedNet = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FName BlackNet = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FName RedTargetDesignator = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FName BlackTargetDesignator = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	float NumericValue = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	bool bOpenLoop = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	bool bContinuityBeep = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	bool bPoweredWarning = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FString FormattedDisplay = TEXT("---");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FString DiagnosticHint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	EProbeContactKind RedContactKind = EProbeContactKind::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	EProbeContactKind BlackContactKind = EProbeContactKind::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FString RedSurfaceLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Multimeter")
	FString BlackSurfaceLabel;
};

USTRUCT(BlueprintType)
struct FRemovedComponentRecord
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	FName Designator = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	FString ValueString;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	EBoardComponentType ComponentType = EBoardComponentType::Resistor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	EFaultMode FaultAtRemoval = EFaultMode::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	bool bWasFaulted = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	int32 DamagedPadsCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Desolder")
	FString RemovalMethodLabel;
};

USTRUCT(BlueprintType)
struct FDiagnosticChecklist
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bChecked9VInput = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bChecked5VCollapse = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bConfirmedC1Short = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bChecked12VInput = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bChecked3V3Collapse = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bConfirmedPC14Short = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bCheckedReferenceRail = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bDetectedFaultSymptom = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostics")
	bool bConfirmedFaultComponent = false;

	void Reset()
	{
		bChecked9VInput = false;
		bChecked5VCollapse = false;
		bConfirmedC1Short = false;
		bChecked12VInput = false;
		bChecked3V3Collapse = false;
		bConfirmedPC14Short = false;
		bCheckedReferenceRail = false;
		bDetectedFaultSymptom = false;
		bConfirmedFaultComponent = false;
	}

	bool IsDiagnosisComplete() const
	{
		return (bChecked9VInput && bChecked5VCollapse && bConfirmedC1Short)
			|| (bChecked12VInput && bChecked3V3Collapse && bConfirmedPC14Short)
			|| (bCheckedReferenceRail && bDetectedFaultSymptom && bConfirmedFaultComponent);
	}
};
