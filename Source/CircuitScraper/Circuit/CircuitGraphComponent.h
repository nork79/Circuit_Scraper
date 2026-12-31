// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Circuit/CircuitTypes.h"
#include "CircuitGraphComponent.generated.h"

/**
 * True Modified Nodal Analysis (MNA) DC linear network solver driven directly by the real
 * OpenTendo NES-001 (NES-CPU-07/11) schematic JSON (99 components, 607 pins, real resistances).
 * Solves exact node voltages and equivalent resistance between ANY two pins on the motherboard.
 */
UCLASS(ClassGroup = (Circuit), meta = (BlueprintSpawnableComponent))
class CIRCUITSCRAPER_API UCircuitGraphComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCircuitGraphComponent();

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	void InitializeDefaultMotherboardCircuit();

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool LoadBoardProfile(EMotherboardProfile Profile);

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool LoadFromNESJson();

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool LoadFromASUSJson();

	UFUNCTION(BlueprintPure, Category = "Circuit")
	FName GetGroundNetName() const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	EMotherboardProfile GetActiveBoardProfile() const { return ActiveBoardProfile; }

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	void SolveCircuit();

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	void SetBoardPowered(bool bPowered);

	UFUNCTION(BlueprintPure, Category = "Circuit")
	bool IsBoardPowered() const { return bBoardPowered; }

	UFUNCTION(BlueprintPure, Category = "Circuit")
	float GetNetVoltage(FName NetName) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	bool IsNetShortedToGround(FName NetName) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	float MeasureVoltageBetweenNets(FName NetRed, FName NetBlack) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	float MeasureResistanceBetweenNets(FName NetA, FName NetB) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	bool TestContinuityBetweenNets(FName NetA, FName NetB, float ThresholdOhms = 50.0f) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	float MeasureDiodeDropBetweenNets(FName NetRed, FName NetBlack) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	float MeasureCapacitanceBetweenNets(FName NetA, FName NetB) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	float MeasureFrequencyBetweenNets(FName NetRed, FName NetBlack) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	float MeasureACVoltageBetweenNets(FName NetRed, FName NetBlack) const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	FString GetNetSignalDescription(FName NetName) const;

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool SetComponentFault(FName Designator, EFaultMode NewFault);

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool ApplyComponentFault(FName Designator, EFaultMode NewFault, bool bVisuallyDamaged, const FString& CustomVisualNotes);

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	void ClearAllFaults();

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	void ResetToWorkingCondition();

	UFUNCTION(BlueprintPure, Category = "Circuit")
	bool HasAnyActiveFault() const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	TArray<FName> GetFaultedComponentDesignators() const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	const FBoardProblem& GetActiveProblem() const { return ActiveProblem; }

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	FBoardProblem SetDefaultBoardProblem();

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	FBoardProblem GenerateRandomProblem(EProblemDifficultyFilter DifficultyFilter = EProblemDifficultyFilter::Any, int32 Seed = 0);

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool RepairActiveProblem();

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool SubmitDiagnosis(FName GuessedDesignator);

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	void SetSolutionRevealed(bool bRevealed);

	UFUNCTION(BlueprintCallable, Category = "Circuit")
	bool SetComponentInstalled(FName Designator, bool bInstalled);

	UFUNCTION(BlueprintPure, Category = "Circuit")
	bool IsBoardHealthy() const;

	UFUNCTION(BlueprintPure, Category = "Circuit")
	bool FindComponentSpec(FName Designator, FBoardComponentSpec& OutSpec) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	TMap<FName, FCircuitNet> Nets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	TArray<FBoardComponentSpec> Components;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	EMotherboardProfile ActiveBoardProfile = EMotherboardProfile::NES_CPU_07;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	bool bBoardPowered = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	FBoardProblem ActiveProblem;

protected:
	virtual void BeginPlay() override;

private:
	struct FMNAEdge
	{
		FName NetA;
		FName NetB;
		double ResistanceOhms;
	};

	struct FDiodeJunction
	{
		FName AnodeNet;
		FName CathodeNet;
		float ForwardDropV;
	};

	struct FCapEdge
	{
		FName NetA;
		FName NetB;
		double Farads;
	};

	void BuildPassiveEdges(TArray<FMNAEdge>& OutEdges) const;
	void BuildDiodeJunctions(TArray<FDiodeJunction>& OutJunctions) const;
	void BuildCapacitiveEdges(TArray<FCapEdge>& OutCaps) const;
	bool IsComponentActive(FName Designator) const;
	static float ParseCapacitanceFarads(const FString& ValueStr);
	static bool SolveLinearSystem(TArray<double>& A, TArray<double>& B, int32 N, TArray<double>& OutX);
	static EBoardComponentType MapCategoryToType(const FString& Category);
	const FBoardComponentSpec* FindSpecPtr(FName Designator) const;
	FBoardComponentSpec* FindSpecPtr(FName Designator);

	FName LastGeneratedFaultDesignator = NAME_None;
	int32 ProblemCounter = 1;
};
