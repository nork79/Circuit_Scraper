// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "WorkbenchCameraPawn.generated.h"

class USceneComponent;
class USpringArmComponent;
class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class AWorkbenchBenchActor;

/**
 * Board inspection camera and standing first-person room view.
 * Uses a spring arm with smooth exponential interpolation for tactile macro inspection.
 */
UCLASS(Blueprintable)
class CIRCUITSCRAPER_API AWorkbenchCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	AWorkbenchCameraPawn();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera")
	void AddOrbitDelta(float DeltaYawDeg, float DeltaPitchDeg);

	/** Moves the focus pivot in the camera's horizontal screen plane. Positive RightDelta shifts focus right; positive ForwardDelta shifts forward. */
	UFUNCTION(BlueprintCallable, Category = "Workbench Camera")
	void AddPanScreenDelta(float RightDelta, float ForwardDelta);

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera")
	void AddZoomDelta(float WheelDelta);

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera")
	void ResetView();

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera")
	void SetTopDownInspectionView();

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera")
	void SetRoomOverviewView();

	bool IsWalking() const { return bWalking; }
	void ReturnToBench();
	void Walk(const FVector2D& Axis, float DeltaTime, const AActor* Board);

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera")
	void FocusOnPoint(const FVector& WorldPoint, float OptionalArmLength = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera|Magnifier")
	void UpdateMagnifierTarget(const FVector& WorldFocusPoint);

	UFUNCTION(BlueprintCallable, Category = "Workbench Camera|Magnifier")
	void SetMagnifierExposureBias(float ExposureBias);

	UFUNCTION(BlueprintPure, Category = "Workbench Camera|Magnifier")
	UTextureRenderTarget2D* GetMagnifierRenderTarget() const { return MagnifierRenderTarget.Get(); }

	UFUNCTION(BlueprintPure, Category = "Workbench Camera|Magnifier")
	float GetMagnifierZoomFactor() const { return CurrentMagnifierZoom; }

	UFUNCTION(BlueprintPure, Category = "Workbench Camera")
	float GetCurrentArmLength() const { return CurrentArmLength; }

	UFUNCTION(BlueprintPure, Category = "Workbench Camera")
	float GetCurrentPitch() const { return CurrentPitch; }

	UFUNCTION(BlueprintPure, Category = "Workbench Camera")
	float GetCurrentYaw() const { return CurrentYaw; }

	/** Default yaw (-90 deg places camera on +Y looking toward -Y, back wall behind mat). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Defaults")
	float DefaultYaw = -90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Defaults")
	float DefaultPitch = -40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Defaults")
	float DefaultArmLength = 62.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Defaults")
	FVector DefaultPivot = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Limits")
	float MinPitch = -86.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Limits")
	float MaxPitch = -6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Limits")
	float MinArmLength = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Limits")
	float MaxArmLength = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Limits")
	FVector2D PanBoundsMin = FVector2D(-90.0f, -60.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Limits")
	FVector2D PanBoundsMax = FVector2D(90.0f, 90.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Sensitivity")
	float OrbitSensitivityDegPerPx = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Sensitivity")
	float KeyboardOrbitSpeedDegPerSec = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Sensitivity")
	float PanSensitivityScale = 0.0014f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Sensitivity")
	float KeyboardPanSpeedScale = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Sensitivity")
	float ZoomStepFactor = 0.88f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench Camera|Sensitivity")
	float InterpSpeed = 12.0f;

protected:
	virtual void BeginPlay() override;

private:
	void ApplyCameraTransform();
	FVector GetRoomOffset() const;
	TWeakObjectPtr<AWorkbenchBenchActor> Bench;
	FVector WalkRoomOffset = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> FocusPivot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> WorkbenchCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneCaptureComponent2D> MagnifierCapture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> MagnifierRenderTarget;

	bool bWalking = false;
	float CurrentMagnifierZoom = 6.0f;

	float TargetYaw = -90.0f;
	float TargetPitch = -48.0f;
	float TargetArmLength = 58.0f;
	FVector TargetPivotLocation = FVector::ZeroVector;

	float CurrentYaw = -90.0f;
	float CurrentPitch = -48.0f;
	float CurrentArmLength = 58.0f;
	FVector CurrentPivotLocation = FVector::ZeroVector;
};
