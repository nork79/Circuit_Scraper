// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/WorkbenchPlayerController.h"
#include "Camera/WorkbenchCameraPawn.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Misc/ConfigCacheIni.h"
#include "Motherboard/MotherboardActor.h"
#include "Engine/PostProcessVolume.h"
#include "Tools/DesolderToolsActor.h"
#include "Tools/MultimeterActor.h"
#include "UI/WorkbenchHUD.h"
#include "Workbench/WorkbenchBenchActor.h"

namespace
{
	constexpr TCHAR WorkspaceSection[] = TEXT("CircuitScraper.Workspace");
}

AWorkbenchPlayerController::AWorkbenchPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AWorkbenchPlayerController::BeginPlay()
{
	Super::BeginPlay();

	EnsureDefaultInputAssets();
	SetWalkInput(false);

	GetMotherboard();
	GetMultimeter();
	if (ADesolderToolsActor* Tools = GetDesolderTools())
	{
		Tools->AddTickPrerequisiteActor(this);
	}
	FString Room;
	if (GConfig->GetString(WorkspaceSection, TEXT("Room"), Room, GGameUserSettingsIni) && Room == TEXT("Tokyo"))
	{
		if (auto* Bench = GetWorkbench()) Bench->SetWorkspace(EWorkbenchWorkspace::Tokyo);
	}
	float Brightness = SceneBrightness;
	GConfig->GetFloat(WorkspaceSection, TEXT("Brightness"), Brightness, GGameUserSettingsIni);
	SetSceneBrightness(FMath::IsFinite(Brightness) ? Brightness : 1.0f);
}

void AWorkbenchPlayerController::SaveWorkspaceSettings() const
{
	if (const auto* Bench = GetWorkbench())
	{
		const bool bTokyo = Bench->GetWorkspace() == EWorkbenchWorkspace::Tokyo;
		GConfig->SetString(WorkspaceSection, TEXT("Room"), bTokyo ? TEXT("Tokyo") : TEXT("Lviv"), GGameUserSettingsIni);
	}
	GConfig->SetFloat(WorkspaceSection, TEXT("Brightness"), SceneBrightness, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AWorkbenchPlayerController::SetPointerMode(bool bFreeLook)
{
	bShowMouseCursor = !bFreeLook;
	bEnableClickEvents = !bFreeLook;
	bEnableMouseOverEvents = !bFreeLook;
	if (bFreeLook)
	{
		SetInputMode(FInputModeGameOnly());
	}
	else
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
}

void AWorkbenchPlayerController::SetWalkInput(bool bWalking)
{
	SetPointerMode(bWalking);
	if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->RemoveMappingContext(bWalking ? WorkbenchMappingContext : WalkMappingContext);
		Input->AddMappingContext(bWalking ? WalkMappingContext : WorkbenchMappingContext, 0);
	}
}

void AWorkbenchPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	EnsureDefaultInputAssets();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EnhancedInput->BindAction(IA_Settings, ETriggerEvent::Started, this, &AWorkbenchPlayerController::ToggleBrightnessDrawer);
		EnhancedInput->BindAction(IA_OrbitHold, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnOrbitStarted);
		EnhancedInput->BindAction(IA_OrbitHold, ETriggerEvent::Completed, this, &AWorkbenchPlayerController::OnOrbitEnded);
		EnhancedInput->BindAction(IA_OrbitHold, ETriggerEvent::Canceled, this, &AWorkbenchPlayerController::OnOrbitEnded);

		EnhancedInput->BindAction(IA_PanHold, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnPanStarted);
		EnhancedInput->BindAction(IA_PanHold, ETriggerEvent::Completed, this, &AWorkbenchPlayerController::OnPanEnded);
		EnhancedInput->BindAction(IA_PanHold, ETriggerEvent::Canceled, this, &AWorkbenchPlayerController::OnPanEnded);

		EnhancedInput->BindAction(IA_Zoom, ETriggerEvent::Triggered, this, &AWorkbenchPlayerController::OnZoom);
		EnhancedInput->BindAction(IA_PanKeyboard, ETriggerEvent::Triggered, this, &AWorkbenchPlayerController::OnPanKeyboard);
		EnhancedInput->BindAction(IA_OrbitKeyboard, ETriggerEvent::Triggered, this, &AWorkbenchPlayerController::OnOrbitKeyboard);

		EnhancedInput->BindAction(IA_ResetCamera, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnResetCamera);
		EnhancedInput->BindAction(IA_ResetBoard, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnResetBoard);
		EnhancedInput->BindAction(IA_TopDownView, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnTopDownView);
		EnhancedInput->BindAction(IA_RoomView, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnRoomView);

		EnhancedInput->BindAction(IA_InspectClick, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnInspectClick);
		EnhancedInput->BindAction(IA_InspectClick, ETriggerEvent::Completed, this, &AWorkbenchPlayerController::OnInspectClickReleased);
		EnhancedInput->BindAction(IA_InspectClick, ETriggerEvent::Canceled, this, &AWorkbenchPlayerController::OnInspectClickReleased);
		EnhancedInput->BindAction(IA_FocusSelected, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnFocusSelected);
		EnhancedInput->BindAction(IA_TogglePower, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnTogglePower);

		EnhancedInput->BindAction(IA_ToolInspect, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolInspect);
		EnhancedInput->BindAction(IA_ToolMultimeter, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolMultimeter);
		EnhancedInput->BindAction(IA_ToolSolderIron, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolSolderIron);
		EnhancedInput->BindAction(IA_ToolHotAir, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolHotAir);
		EnhancedInput->BindAction(IA_ToolDesolderPump, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolDesolderPump);
		EnhancedInput->BindAction(IA_ToolDesolderWick, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolDesolderWick);
		EnhancedInput->BindAction(IA_ToolFlux, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolFlux);
		EnhancedInput->BindAction(IA_ToolTweezers, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSelectToolTweezers);
		EnhancedInput->BindAction(IA_NextTool, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnNextTool);
		EnhancedInput->BindAction(IA_CycleMeterMode, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnCycleMeterMode);
		EnhancedInput->BindAction(IA_ClipGround, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnClipGround);
		EnhancedInput->BindAction(IA_PlaceComProbe, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnPlaceComProbe);
		EnhancedInput->BindAction(IA_SwapLead, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnSwapLead);
		EnhancedInput->BindAction(IA_FlipBoard, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnFlipBoard);
		EnhancedInput->BindAction(IA_ToggleBoardNav, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnToggleBoardNav);
		EnhancedInput->BindAction(IA_PrevMotherboard, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnPrevMotherboard);
		EnhancedInput->BindAction(IA_NextMotherboard, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnNextMotherboard);
		EnhancedInput->BindAction(IA_ToggleProblemsNav, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnToggleProblemsNav);
		EnhancedInput->BindAction(IA_GenerateRandomProblem, ETriggerEvent::Started, this, &AWorkbenchPlayerController::OnGenerateRandomProblem);
	}
}

void AWorkbenchPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		if (WorkbenchHUD->IsDraggingBrightnessSlider())
		{
			if (IsInputKeyDown(EKeys::LeftMouseButton))
			{
				float MX = 0.0f;
				float MY = 0.0f;
				if (GetMousePosition(MX, MY))
				{
					WorkbenchHUD->UpdateBrightnessSliderDrag(FVector2D(MX, MY), this);
				}
				return;
			}
			WorkbenchHUD->EndBrightnessSliderDrag();
		}
		if (WorkbenchHUD->IsDraggingMultimeterDial())
		{
			if (IsInputKeyDown(EKeys::LeftMouseButton))
			{
				float MX = 0.0f;
				float MY = 0.0f;
				if (GetMousePosition(MX, MY))
				{
					WorkbenchHUD->UpdateMultimeterDialDrag(FVector2D(MX, MY), this);
				}
				return;
			}
			WorkbenchHUD->EndMultimeterDialDrag();
		}
	}

	if (AWorkbenchCameraPawn* Camera = GetWorkbenchPawn(); Camera && Camera->IsWalking())
	{
		if (!bShowMouseCursor)
		{
			float X, Y;
			GetInputMouseDelta(X, Y);
			Camera->AddOrbitDelta(X, Y);
		}
		return;
	}

	EMultimeterActiveLead HeldLead = EMultimeterActiveLead::Red;
	if (bIsAdjustingProbeAngle && !IsHoldingAnyProbe(HeldLead))
	{
		bIsAdjustingProbeAngle = false;
	}

	if (bIsOrbiting || bIsPanning || bIsAdjustingProbeAngle)
	{
		if (bHoveringProbe)
		{
			bHoveringProbe = false;
			if (AMultimeterActor* Meter = GetMultimeter())
			{
				Meter->SetHoveredProbe(false, HoveredProbeLead);
			}
		}

		float MouseX = 0.0f;
		float MouseY = 0.0f;
		if (GetMousePosition(MouseX, MouseY))
		{
			const FVector2D CurrentMouse(MouseX, MouseY);
			if (bHasValidLastMouse)
			{
				const FVector2D Delta = CurrentMouse - LastMousePosition;
				AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn();
				if (bIsAdjustingProbeAngle && IsHoldingAnyProbe(HeldLead))
				{
					if (AMultimeterActor* Meter = GetMultimeter())
					{
						const float CamYaw = BenchPawn ? BenchPawn->GetCurrentYaw() : -90.0f;
						const FRotationMatrix YawMatrix(FRotator(0.0f, CamYaw, 0.0f));
						const FVector HorizontalForward = YawMatrix.GetUnitAxis(EAxis::X);
						const FVector HorizontalRight = YawMatrix.GetUnitAxis(EAxis::Y);
						const FVector DeltaWorld = (HorizontalRight * Delta.X + HorizontalForward * (-Delta.Y)) * ProbeAngleDragSensitivity;
						Meter->AdjustProbeAngleWorldDelta(HeldLead, FVector2D(DeltaWorld.X, DeltaWorld.Y));
					}
				}
				else if (BenchPawn)
				{
					if (bIsOrbiting)
					{
						BenchPawn->AddOrbitDelta(
							Delta.X * BenchPawn->OrbitSensitivityDegPerPx,
							-Delta.Y * BenchPawn->OrbitSensitivityDegPerPx);
					}
					if (bIsPanning)
					{
						const float Scale = BenchPawn->PanSensitivityScale * BenchPawn->GetCurrentArmLength();
						BenchPawn->AddPanScreenDelta(-Delta.X * Scale, Delta.Y * Scale);
					}
				}
			}
			LastMousePosition = CurrentMouse;
			bHasValidLastMouse = true;
		}
	}
	else
	{
		UpdateHoverAndProbing();
	}

	if (ReworkFeedbackTimer > 0.0f)
	{
		ReworkFeedbackTimer = FMath::Max(0.0f, ReworkFeedbackTimer - DeltaTime);
		if (ReworkFeedbackTimer == 0.0f)
		{
			ReworkFeedbackText.Empty();
		}
	}

	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		if (bHasCursorWorldPoint)
		{
			BenchPawn->UpdateMagnifierTarget(LastCursorWorldPoint);
		}
	}

	// Continuous held-action rework tools (Iron, Hot Air, Copper Wick, Tweezers physics)
	if (IsReworkToolActive() && !bIsOrbiting && !bIsPanning && !bIsAdjustingProbeAngle)
	{
		AMotherboardActor* Board = GetMotherboard();
		ADesolderToolsActor* Tools = GetDesolderTools();
		if (Board && Tools)
		{
			const bool bOnBoard = HoveredInfo.bValid;
			const bool bShiftDown = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
			FVector ToolTarget = bOnBoard ? HoveredInfo.ExactWorldLocation : LastCursorWorldPoint;
			float ClearanceCm = 0.0f;
			bool bEngaged = bIsPrimaryActionHeld && bOnBoard;
			bool bEmitSmoke = false;
			bool bAbsorbingSolder = false;
			bool bFeedWire = false;

			if (bOnBoard && HoveredPadIndex != INDEX_NONE &&
				ActiveToolMode != EWorkbenchToolMode::HotAir && ActiveToolMode != EWorkbenchToolMode::Tweezers)
			{
				ToolTarget = Board->GetPadSurfacePoint(HoveredPadIndex);
			}
			if (ActiveToolMode == EWorkbenchToolMode::HotAir)
			{
				HoveredReworkComp = NAME_None;
				HoveredPadIndex = INDEX_NONE;
				if (bOnBoard)
				{
					// Component height affects clearance only. Aim and measure heat at the solder plane.
					const float SurfaceZ = Board->GetVisibleSurfaceWorldZ();
					ClearanceCm = ToolTarget.Z - SurfaceZ;
					ToolTarget.Z = SurfaceZ;
					const float RadiusCm = Tools->GetHotAirNozzleRadiusCm();
					if (bEngaged)
					{
						Board->ApplyHotAirHeat(ToolTarget, Tools->GetHotAirTargetTempC(), RadiusCm, DeltaTime, HoveredReworkComp);
					}
					HoveredPadIndex = Board->FindNearestPadIndexAtWorld(ToolTarget, RadiusCm);
					FPadSolderState State;
					FName Pin;
					if (Board->GetPadSolderState(HoveredPadIndex, State, HoveredReworkComp, Pin))
					{
						bEmitSmoke = bEngaged && State.TemperatureC >= 145.0f;
					}
				}
				Board->SetReworkOverlayTarget(NAME_None, bOnBoard, HoveredPadIndex);
			}
			else if (ActiveToolMode == EWorkbenchToolMode::Tweezers)
			{
				if (bIsPrimaryActionHeld)
				{
					TweezerPressDuration += DeltaTime;
				}
				const ETweezerGrabPhase CurPhase = Board->GetTweezerGrabPhase();
				FVector TipPos = LastCursorWorldPoint;
				if (CurPhase == ETweezerGrabPhase::Carrying)
				{
					const FName HeldRef = Board->GetHeldComponentDesignator();
					FVector PadLoc = FVector::ZeroVector;
					const bool bNearPads = Board->GetPadWorldLocation(HeldRef, PadLoc) && (FVector::Dist2D(LastCursorWorldPoint, PadLoc) <= 2.2f);
					TipPos.Z = bNearPads ? 1.15f : 3.25f;
				}

				FString TweezerFeedback;
				const bool bUpdated = Board->UpdateTweezerGrab(TipPos, bIsPrimaryActionHeld, bShiftDown, DeltaTime, TweezerFeedback);
				const ETweezerGrabPhase NewPhase = Board->GetTweezerGrabPhase();
				if (!TweezerFeedback.IsEmpty() && (NewPhase != PrevTweezerPhase || (NewPhase == ETweezerGrabPhase::TuggingStuck && bShiftDown)))
				{
					ReworkFeedbackText = TweezerFeedback;
					ReworkFeedbackTimer = 3.2f;
				}

				if (NewPhase == ETweezerGrabPhase::Carrying && PrevTweezerPhase != ETweezerGrabPhase::Carrying)
				{
					if (PrevTweezerPhase == ETweezerGrabPhase::TuggingStuck)
					{
						Tools->NotifyPadRipped();
					}
					else
					{
						Tools->NotifyTweezersAction(true);
					}
					if (AMultimeterActor* Meter = GetMultimeter())
					{
						Meter->EvaluateMeasurement(Board);
					}
					if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
					{
						WorkbenchHUD->NotifyReworkEvent(TweezerFeedback, PrevTweezerPhase == ETweezerGrabPhase::TuggingStuck ? FLinearColor(1.0f, 0.42f, 0.02f, 1.0f) : FLinearColor(0.14f, 1.0f, 0.45f, 1.0f));
					}
				}
				else if (NewPhase == ETweezerGrabPhase::Extracting && PrevTweezerPhase == ETweezerGrabPhase::TuggingStuck)
				{
					Tools->NotifyCapillarySnap();
				}
				PrevTweezerPhase = NewPhase;

				const bool bClamped = (NewPhase != ETweezerGrabPhase::Idle);
				const bool bCarrying = (NewPhase == ETweezerGrabPhase::Carrying);
				Tools->SetTweezersPhysicsState(
					bClamped,
					bClamped ? Board->GetHeldComponentGrabWidthCm() : 0.40f,
					Board->GetTweezerPullTension(),
					bCarrying);
				if (bClamped)
				{
					ToolTarget = bCarrying ? TipPos : Board->GetHeldComponentClampWorldPos();
				}
				bEngaged = bUpdated || bClamped;
			}
			else if (bEngaged)
			{
				FName AffectedComp = NAME_None;
				if (ActiveToolMode == EWorkbenchToolMode::SolderingIron)
				{
					int32 AffectedPad = INDEX_NONE;
					float HeatDrawC = 0.0f;
					float MeltFrac = 0.0f;
					const float TipTempC = Tools->GetCurrentIronTipTempC();
					bEngaged = Board->ApplySolderingIronHeatWithDroop(ToolTarget, TipTempC, DeltaTime, AffectedComp, AffectedPad, HeatDrawC, MeltFrac);
					if (bEngaged)
					{
						Tools->ApplyIronTipHeatDraw(HeatDrawC);
						bFeedWire = IsSolderFeedRequested() && Board->FeedSolderToHotPad(AffectedPad, TipTempC, DeltaTime);
						if (bFeedWire)
						{
							Tools->SetIronTipWetness(0.95f);
						}
						else if (MeltFrac >= 0.4f)
						{
							Tools->SetIronTipWetness(FMath::Lerp(0.45f, 0.85f, MeltFrac));
						}
						FPadSolderState PState;
						FName Pin;
						if (Board->GetPadSolderState(AffectedPad, PState, HoveredReworkComp, Pin))
						{
							bEmitSmoke = bFeedWire || (PState.TemperatureC >= 145.0f && (!PState.IsCleared() || PState.FluxAmount > 0.12f));
						}
						HoveredPadIndex = AffectedPad;
					}
				}
				else if (ActiveToolMode == EWorkbenchToolMode::DesolderWick)
				{
					float Absorbed = 0.0f;
					if (Board->ApplyDesolderWickPhysics(ToolTarget, Tools->GetCurrentIronTipTempC(), Tools->GetWickSaturation(), DeltaTime, AffectedComp, bAbsorbingSolder, Absorbed))
					{
						if (Absorbed > 0.0f)
						{
							Tools->AddWickSaturation(Absorbed * 0.42f);
						}
						bEmitSmoke = bAbsorbingSolder;
						HoveredReworkComp = AffectedComp;
					}
				}
				else
				{
					bEngaged = false;
				}
			}

			Tools->SetTargetClearanceHeight(ClearanceCm);
			Tools->SetFeedingSolderWire(bFeedWire);
			Tools->SetTargetWorld(ToolTarget, bOnBoard || (ActiveToolMode == EWorkbenchToolMode::Tweezers && Board->IsHoldingComponentWithTweezers()), bEngaged, bEmitSmoke, bAbsorbingSolder);
		}
	}
}

float AWorkbenchPlayerController::GetSceneExposureBias() const
{
	// Keep the existing maximum exposure for both the scene and magnifier.
	return FMath::Lerp(-3.0f, -0.551f, SceneBrightness);
}

void AWorkbenchPlayerController::SetSceneBrightness(float Normalized01)
{
	SceneBrightness = FMath::Clamp(Normalized01, 0.0f, 1.0f);
	const float Bias = GetSceneExposureBias();

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<APostProcessVolume> It(World); It; ++It)
		{
			APostProcessVolume* PPV = *It;
			if (!PPV) continue;
			PPV->Settings.bOverride_AutoExposureBias = true;
			PPV->Settings.AutoExposureBias = Bias;
		}
	}

	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		BenchPawn->SetMagnifierExposureBias(Bias);
	}
}

void AWorkbenchPlayerController::ToggleBrightnessDrawer()
{
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->ToggleBrightnessDrawer();
		if (const auto* Camera = GetWorkbenchPawn(); Camera && Camera->IsWalking())
		{
			SetPointerMode(!WorkbenchHUD->IsBrightnessDrawerOpen());
		}
	}
}

AWorkbenchBenchActor* AWorkbenchPlayerController::GetWorkbench() const
{
	if (!CachedWorkbench.IsValid())
	{
		TActorIterator<AWorkbenchBenchActor> It(GetWorld());
		if (It) CachedWorkbench = *It;
	}
	return CachedWorkbench.Get();
}

void AWorkbenchPlayerController::SetMultimeterMode(EMultimeterMode NewMode)
{
	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Meter->SetMultimeterMode(NewMode);
	}
}

void AWorkbenchPlayerController::StepMultimeterMode(int32 Delta, bool bWrap)
{
	AMultimeterActor* Meter = GetMultimeter();
	if (!Meter)
	{
		return;
	}
	constexpr int32 NumModes = 7; // DCVolts..Frequency
	int32 Idx = static_cast<int32>(Meter->GetMultimeterMode()) + Delta;
	if (bWrap)
	{
		Idx = ((Idx % NumModes) + NumModes) % NumModes;
	}
	else
	{
		Idx = FMath::Clamp(Idx, 0, NumModes - 1);
	}
	Meter->SetMultimeterMode(static_cast<EMultimeterMode>(Idx));
}

void AWorkbenchPlayerController::ToggleBoardPower()
{
	OnTogglePower();
}

void AWorkbenchPlayerController::ClipComProbeToGround()
{
	OnClipGround();
}

void AWorkbenchPlayerController::SwapMultimeterActiveLead()
{
	OnSwapLead();
}

void AWorkbenchPlayerController::SelectMultimeterLead(EMultimeterActiveLead Lead)
{
	PickUpProbe(Lead);
}

AMotherboardActor* AWorkbenchPlayerController::GetMotherboard() const
{
	if (CachedMotherboard.IsValid())
	{
		return CachedMotherboard.Get();
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AMotherboardActor> It(World); It; ++It)
		{
			CachedMotherboard = *It;
			return *It;
		}
	}
	return nullptr;
}

AMultimeterActor* AWorkbenchPlayerController::GetMultimeter() const
{
	if (CachedMultimeter.IsValid())
	{
		return CachedMultimeter.Get();
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AMultimeterActor> It(World); It; ++It)
		{
			CachedMultimeter = *It;
			return *It;
		}
	}
	return nullptr;
}

ADesolderToolsActor* AWorkbenchPlayerController::GetDesolderTools() const
{
	if (CachedDesolderTools.IsValid())
	{
		return CachedDesolderTools.Get();
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADesolderToolsActor> It(World); It; ++It)
		{
			CachedDesolderTools = *It;
			return *It;
		}
		ADesolderToolsActor* Spawned = World->SpawnActor<ADesolderToolsActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		CachedDesolderTools = Spawned;
		return Spawned;
	}
	return nullptr;
}

bool AWorkbenchPlayerController::IsSolderFeedRequested() const
{
	return ActiveToolMode == EWorkbenchToolMode::SolderingIron && bIsPrimaryActionHeld &&
		!bIsOrbiting && !bIsPanning && (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
}

bool AWorkbenchPlayerController::IsReworkToolActive() const
{
	return ActiveToolMode >= EWorkbenchToolMode::SolderingIron && ActiveToolMode <= EWorkbenchToolMode::Tweezers;
}

FComponentDesolderSummary AWorkbenchPlayerController::GetTargetDesolderSummary() const
{
	if (AMotherboardActor* Board = GetMotherboard())
	{
		if (!HoveredReworkComp.IsNone())
		{
			return Board->GetComponentDesolderSummary(HoveredReworkComp);
		}
		if (!IsReworkToolActive() && SelectedInfo.IsComponentOrFeature() && !SelectedInfo.Designator.IsNone())
		{
			return Board->GetComponentDesolderSummary(SelectedInfo.Designator);
		}
	}
	return FComponentDesolderSummary();
}

bool AWorkbenchPlayerController::ReinstallRemovedComponent(FName Designator)
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		return false;
	}
	const bool bOk = Board->ReinstallRemovedComponent(Designator);
	if (bOk)
	{
		if (AMultimeterActor* Meter = GetMultimeter())
		{
			Meter->EvaluateMeasurement(Board);
		}
		const FString Msg = FString::Printf(TEXT("Reinstalled %s onto PCB."), *Designator.ToString());
		ReworkFeedbackText = Msg;
		ReworkFeedbackTimer = 3.0f;
		if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
		{
			WorkbenchHUD->NotifyReworkEvent(Msg, FLinearColor(0.14f, 1.0f, 0.45f, 1.0f));
		}
	}
	return bOk;
}

void AWorkbenchPlayerController::SetToolMode(EWorkbenchToolMode NewMode)
{
	ActivateTool(NewMode, true);
}

void AWorkbenchPlayerController::ActivateTool(EWorkbenchToolMode NewMode, bool bAutoClipBlackToGround)
{
	if (ActiveToolMode == EWorkbenchToolMode::Tweezers && NewMode != EWorkbenchToolMode::Tweezers)
	{
		if (AMotherboardActor* Board = GetMotherboard())
		{
			if (Board->GetTweezerGrabPhase() != ETweezerGrabPhase::Idle)
			{
				FString Feedback;
				Board->ReleaseTweezerGrab(LastCursorWorldPoint, Feedback);
			}
		}
		if (ADesolderToolsActor* Tools = GetDesolderTools())
		{
			Tools->SetTweezersPhysicsState(false, 0.40f, 0.0f, false);
		}
		PrevTweezerPhase = ETweezerGrabPhase::Idle;
	}
	ActiveToolMode = NewMode;
	HoveredReworkComp = NAME_None;
	HoveredPadIndex = INDEX_NONE;
	bWasShiftMovingBlack = false;
	bIsAdjustingProbeAngle = false;
	bIsPrimaryActionHeld = false;
	TweezerPressDuration = 0.0f;

	AMultimeterActor* Meter = GetMultimeter();
	if (NewMode == EWorkbenchToolMode::Multimeter)
	{
		if (Meter && Meter->GetActiveLead() == EMultimeterActiveLead::Black)
		{
			bBlackProbeLocked = false;
		}
		else
		{
			bRedProbeLocked = false;
		}
	}
	else
	{
		bRedProbeLocked = true;
		bBlackProbeLocked = true;
	}

	if (Meter)
	{
		Meter->SetToolActive(NewMode == EWorkbenchToolMode::Multimeter, GetMotherboard(), bAutoClipBlackToGround);
	}

	if (ADesolderToolsActor* Tools = GetDesolderTools())
	{
		Tools->SetActiveToolMode(NewMode);
	}

	if (AMotherboardActor* Board = GetMotherboard())
	{
		Board->SetReworkOverlayTarget(NAME_None, false);
	}
}

bool AWorkbenchPlayerController::IsHoldingAnyProbe(EMultimeterActiveLead& OutHeldLead) const
{
	if (ActiveToolMode != EWorkbenchToolMode::Multimeter)
	{
		return false;
	}
	AMultimeterActor* Meter = GetMultimeter();
	if (!Meter)
	{
		return false;
	}
	if (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift))
	{
		OutHeldLead = EMultimeterActiveLead::Black;
		return true;
	}
	if (Meter->GetActiveLead() == EMultimeterActiveLead::Red && !bRedProbeLocked)
	{
		OutHeldLead = EMultimeterActiveLead::Red;
		return true;
	}
	if (Meter->GetActiveLead() == EMultimeterActiveLead::Black && !bBlackProbeLocked)
	{
		OutHeldLead = EMultimeterActiveLead::Black;
		return true;
	}
	return false;
}

bool AWorkbenchPlayerController::IsHoveringProbe(EMultimeterActiveLead& OutHoveredLead) const
{
	if (!bHoveringProbe)
	{
		return false;
	}
	OutHoveredLead = HoveredProbeLead;
	return true;
}

bool AWorkbenchPlayerController::TraceClickableProbe(EMultimeterActiveLead& OutLead, float MaxWorldDist) const
{
	if (IsReworkToolActive()) return false;
	AMultimeterActor* Meter = GetMultimeter();
	if (!Meter)
	{
		return false;
	}
	FVector WorldOrigin = FVector::ZeroVector;
	FVector WorldDir = FVector::ZeroVector;
	if (!DeprojectMousePositionToWorld(WorldOrigin, WorldDir))
	{
		return false;
	}
	EMultimeterActiveLead HeldLead = EMultimeterActiveLead::Red;
	const bool bHolding = IsHoldingAnyProbe(HeldLead);
	return Meter->HitTestProbeRay(WorldOrigin, WorldDir, MaxWorldDist, bHolding, HeldLead, OutLead);
}

void AWorkbenchPlayerController::PickUpProbe(EMultimeterActiveLead Lead)
{
	AMultimeterActor* Meter = GetMultimeter();
	if (!Meter)
	{
		return;
	}

	EMultimeterActiveLead OldHeld = EMultimeterActiveLead::Red;
	if (IsHoldingAnyProbe(OldHeld) && OldHeld != Lead)
	{
		if (!Meter->IsProbeInContact(OldHeld))
		{
			Meter->ReturnProbeToRest(OldHeld);
		}
		if (OldHeld == EMultimeterActiveLead::Red)
		{
			bRedProbeLocked = true;
		}
		else
		{
			bBlackProbeLocked = true;
		}
	}

	ActivateTool(EWorkbenchToolMode::Multimeter, false);
	Meter->SetActiveLead(Lead);
	bRedProbeLocked = (Lead != EMultimeterActiveLead::Red);
	bBlackProbeLocked = (Lead != EMultimeterActiveLead::Black);

	bHoveringProbe = false;
	Meter->SetHoveredProbe(false, Lead);

	UpdateHoverAndProbing();
}

void AWorkbenchPlayerController::EnsureDefaultInputAssets()
{
	auto MakeAction = [this](TObjectPtr<UInputAction>& Slot, const TCHAR* Name, EInputActionValueType Type)
	{
		if (!Slot)
		{
			Slot = NewObject<UInputAction>(this, Name);
			Slot->ValueType = Type;
		}
	};

	MakeAction(IA_OrbitHold, TEXT("IA_OrbitHold"), EInputActionValueType::Boolean);
	MakeAction(IA_PanHold, TEXT("IA_PanHold"), EInputActionValueType::Boolean);
	MakeAction(IA_Zoom, TEXT("IA_Zoom"), EInputActionValueType::Axis1D);
	MakeAction(IA_PanKeyboard, TEXT("IA_PanKeyboard"), EInputActionValueType::Axis2D);
	MakeAction(IA_OrbitKeyboard, TEXT("IA_OrbitKeyboard"), EInputActionValueType::Axis1D);
	MakeAction(IA_ResetCamera, TEXT("IA_ResetCamera"), EInputActionValueType::Boolean);
	MakeAction(IA_ResetBoard, TEXT("IA_ResetBoard"), EInputActionValueType::Boolean);
	MakeAction(IA_TopDownView, TEXT("IA_TopDownView"), EInputActionValueType::Boolean);
	MakeAction(IA_RoomView, TEXT("IA_RoomView"), EInputActionValueType::Boolean);
	MakeAction(IA_Settings, TEXT("IA_Settings"), EInputActionValueType::Boolean);
	MakeAction(IA_InspectClick, TEXT("IA_InspectClick"), EInputActionValueType::Boolean);
	MakeAction(IA_FocusSelected, TEXT("IA_FocusSelected"), EInputActionValueType::Boolean);
	MakeAction(IA_TogglePower, TEXT("IA_TogglePower"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolInspect, TEXT("IA_ToolInspect"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolMultimeter, TEXT("IA_ToolMultimeter"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolSolderIron, TEXT("IA_ToolSolderIron"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolHotAir, TEXT("IA_ToolHotAir"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolDesolderPump, TEXT("IA_ToolDesolderPump"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolDesolderWick, TEXT("IA_ToolDesolderWick"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolFlux, TEXT("IA_ToolFlux"), EInputActionValueType::Boolean);
	MakeAction(IA_ToolTweezers, TEXT("IA_ToolTweezers"), EInputActionValueType::Boolean);
	MakeAction(IA_NextTool, TEXT("IA_NextTool"), EInputActionValueType::Boolean);
	MakeAction(IA_CycleMeterMode, TEXT("IA_CycleMeterMode"), EInputActionValueType::Boolean);
	MakeAction(IA_ClipGround, TEXT("IA_ClipGround"), EInputActionValueType::Boolean);
	MakeAction(IA_PlaceComProbe, TEXT("IA_PlaceComProbe"), EInputActionValueType::Boolean);
	MakeAction(IA_SwapLead, TEXT("IA_SwapLead"), EInputActionValueType::Boolean);
	MakeAction(IA_FlipBoard, TEXT("IA_FlipBoard"), EInputActionValueType::Boolean);
	MakeAction(IA_ToggleBoardNav, TEXT("IA_ToggleBoardNav"), EInputActionValueType::Boolean);
	MakeAction(IA_PrevMotherboard, TEXT("IA_PrevMotherboard"), EInputActionValueType::Boolean);
	MakeAction(IA_NextMotherboard, TEXT("IA_NextMotherboard"), EInputActionValueType::Boolean);
	MakeAction(IA_ToggleProblemsNav, TEXT("IA_ToggleProblemsNav"), EInputActionValueType::Boolean);
	MakeAction(IA_GenerateRandomProblem, TEXT("IA_GenerateRandomProblem"), EInputActionValueType::Boolean);

	if (!WorkbenchMappingContext)
	{
		WorkbenchMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Workbench"));

		WorkbenchMappingContext->MapKey(IA_OrbitHold, EKeys::RightMouseButton);
		WorkbenchMappingContext->MapKey(IA_PanHold, EKeys::MiddleMouseButton);

		WorkbenchMappingContext->MapKey(IA_Zoom, EKeys::MouseWheelAxis);
		WorkbenchMappingContext->MapKey(IA_Zoom, EKeys::Equals);
		{
			FEnhancedActionKeyMapping& ZoomOut = WorkbenchMappingContext->MapKey(IA_Zoom, EKeys::Hyphen);
			ZoomOut.Modifiers.Add(NewObject<UInputModifierNegate>(WorkbenchMappingContext));
		}

		// WASD Pan
		WorkbenchMappingContext->MapKey(IA_PanKeyboard, EKeys::D);
		{
			FEnhancedActionKeyMapping& PanLeft = WorkbenchMappingContext->MapKey(IA_PanKeyboard, EKeys::A);
			PanLeft.Modifiers.Add(NewObject<UInputModifierNegate>(WorkbenchMappingContext));
		}
		{
			FEnhancedActionKeyMapping& PanForward = WorkbenchMappingContext->MapKey(IA_PanKeyboard, EKeys::W);
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(WorkbenchMappingContext);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			PanForward.Modifiers.Add(Swizzle);
		}
		{
			FEnhancedActionKeyMapping& PanBack = WorkbenchMappingContext->MapKey(IA_PanKeyboard, EKeys::S);
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(WorkbenchMappingContext);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			PanBack.Modifiers.Add(Swizzle);
			PanBack.Modifiers.Add(NewObject<UInputModifierNegate>(WorkbenchMappingContext));
		}

		// Q / E Orbit
		WorkbenchMappingContext->MapKey(IA_OrbitKeyboard, EKeys::E);
		{
			FEnhancedActionKeyMapping& OrbitLeft = WorkbenchMappingContext->MapKey(IA_OrbitKeyboard, EKeys::Q);
			OrbitLeft.Modifiers.Add(NewObject<UInputModifierNegate>(WorkbenchMappingContext));
		}

		WorkbenchMappingContext->MapKey(IA_ResetBoard, EKeys::R);
		WorkbenchMappingContext->MapKey(IA_ResetCamera, EKeys::Home);
		WorkbenchMappingContext->MapKey(IA_TopDownView, EKeys::F);
		WorkbenchMappingContext->MapKey(IA_RoomView, EKeys::V);
		WorkbenchMappingContext->MapKey(IA_Settings, EKeys::O);
		WorkbenchMappingContext->MapKey(IA_InspectClick, EKeys::LeftMouseButton);
		WorkbenchMappingContext->MapKey(IA_FocusSelected, EKeys::SpaceBar);
		WorkbenchMappingContext->MapKey(IA_TogglePower, EKeys::P);

		// Tools [1]..[8]
		WorkbenchMappingContext->MapKey(IA_ToolInspect, EKeys::One);
		WorkbenchMappingContext->MapKey(IA_ToolMultimeter, EKeys::Two);
		WorkbenchMappingContext->MapKey(IA_ToolSolderIron, EKeys::Three);
		WorkbenchMappingContext->MapKey(IA_ToolHotAir, EKeys::Four);
		WorkbenchMappingContext->MapKey(IA_ToolDesolderPump, EKeys::Five);
		WorkbenchMappingContext->MapKey(IA_ToolDesolderWick, EKeys::Six);
		WorkbenchMappingContext->MapKey(IA_ToolFlux, EKeys::Seven);
		WorkbenchMappingContext->MapKey(IA_ToolTweezers, EKeys::Eight);
		WorkbenchMappingContext->MapKey(IA_CycleMeterMode, EKeys::M);
		WorkbenchMappingContext->MapKey(IA_NextTool, EKeys::Tab);
		WorkbenchMappingContext->MapKey(IA_ClipGround, EKeys::G);
		WorkbenchMappingContext->MapKey(IA_PlaceComProbe, EKeys::C);
		WorkbenchMappingContext->MapKey(IA_SwapLead, EKeys::X);
		WorkbenchMappingContext->MapKey(IA_FlipBoard, EKeys::B);
		WorkbenchMappingContext->MapKey(IA_ToggleBoardNav, EKeys::N);
		WorkbenchMappingContext->MapKey(IA_PrevMotherboard, EKeys::LeftBracket);
		WorkbenchMappingContext->MapKey(IA_NextMotherboard, EKeys::RightBracket);
		WorkbenchMappingContext->MapKey(IA_ToggleProblemsNav, EKeys::J);
		WorkbenchMappingContext->MapKey(IA_GenerateRandomProblem, EKeys::K);
	}

	// Reuse navigation bindings without allowing hidden bench actions during a walk.
	if (!WalkMappingContext)
	{
		WalkMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Walk"));
		for (const FEnhancedActionKeyMapping& Binding : WorkbenchMappingContext->GetMappings())
		{
			if (Binding.Action == IA_PanKeyboard || Binding.Action == IA_OrbitKeyboard || Binding.Action == IA_InspectClick ||
				Binding.Action == IA_RoomView || Binding.Action == IA_Settings ||
				Binding.Action == IA_ResetCamera || Binding.Action == IA_TopDownView)
			{
				WalkMappingContext->MapKey(Binding.Action, Binding.Key).Modifiers = Binding.Modifiers;
			}
		}
	}
}

AWorkbenchCameraPawn* AWorkbenchPlayerController::GetWorkbenchPawn() const
{
	return Cast<AWorkbenchCameraPawn>(GetPawn());
}

bool AWorkbenchPlayerController::TraceUnderCursorComplex(FHitResult& OutHit) const
{
	FVector WorldOrigin = FVector::ZeroVector;
	FVector WorldDir = FVector::ZeroVector;
	if (!DeprojectMousePositionToWorld(WorldOrigin, WorldDir))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ProbeComplexTrace), /*bTraceComplex=*/true);
	Params.bReturnFaceIndex = true;
	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Params.AddIgnoredActor(Meter);
	}
	if (ADesolderToolsActor* Tools = CachedDesolderTools.Get())
	{
		Params.AddIgnoredActor(Tools);
	}

	const FVector End = WorldOrigin + (WorldDir * 5000.0f);
	return World->LineTraceSingleByChannel(OutHit, WorldOrigin, End, ECC_Visibility, Params);
}

bool AWorkbenchPlayerController::GetCursorPlaneFallback(FVector& OutWorldPoint) const
{
	FVector WorldOrigin = FVector::ZeroVector;
	FVector WorldDir = FVector::ZeroVector;
	if (!DeprojectMousePositionToWorld(WorldOrigin, WorldDir))
	{
		return false;
	}
	if (FMath::Abs(WorldDir.Z) < 1e-4f)
	{
		return false;
	}
	const AMotherboardActor* Board = GetMotherboard();
	const float PlaneZ = (Board && Board->IsBoardFlipped()) ? 2.60f : 0.35f;
	const float T = (PlaneZ - WorldOrigin.Z) / WorldDir.Z;
	if (T <= 0.0f)
	{
		return false;
	}
	const FVector HitPt = WorldOrigin + WorldDir * T;
	OutWorldPoint = FVector(
		FMath::Clamp(HitPt.X, -80.0f, 80.0f),
		FMath::Clamp(HitPt.Y, -80.0f, 80.0f),
		PlaneZ);
	return true;
}

void AWorkbenchPlayerController::UpdateHoverAndProbing()
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		HoveredInfo = FBoardInspectionInfo();
		return;
	}

	if (const AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		float MX = 0.0f;
		float MY = 0.0f;
		if (GetMousePosition(MX, MY) && WorkbenchHUD->IsPointOverInteractiveUI(FVector2D(MX, MY)))
		{
			HoveredInfo = FBoardInspectionInfo();
			HoveredPadIndex = INDEX_NONE;
			HoveredReworkComp = NAME_None;
			if (IsReworkToolActive()) Board->SetReworkOverlayTarget(NAME_None, false);
			Board->SetHoveredPrimitive(nullptr);
			if (bHoveringProbe)
			{
				bHoveringProbe = false;
				if (AMultimeterActor* Meter = GetMultimeter())
				{
					Meter->SetHoveredProbe(false, HoveredProbeLead);
				}
			}
			return;
		}
	}

	FHitResult Hit;
	const bool bHit = TraceUnderCursorComplex(Hit);

	EMultimeterActiveLead HitProbeLead = EMultimeterActiveLead::Red;
	bHoveringProbe = TraceClickableProbe(HitProbeLead, bHit ? Hit.Distance : 5000.0f);
	if (bHoveringProbe)
	{
		HoveredProbeLead = HitProbeLead;
	}
	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Meter->SetHoveredProbe(bHoveringProbe, HoveredProbeLead);
	}

	FVector CursorPoint = LastCursorWorldPoint;
	bool bHasPoint = false;
	if (bHit)
	{
		CursorPoint = Hit.ImpactPoint;
		bHasPoint = true;
	}
	else if (GetCursorPlaneFallback(CursorPoint))
	{
		bHasPoint = true;
	}
	bHasCursorWorldPoint = bHasPoint;
	if (bHasPoint)
	{
		LastCursorWorldPoint = CursorPoint;
	}

	FBoardInspectionInfo Info;
	const bool bOnBoard = bHit && (Hit.GetActor() == Board) && Board->ProbeBoardSurface(Hit.GetComponent(), Hit.ImpactPoint, Hit.FaceIndex, Info);

	HoveredInfo = bOnBoard ? Info : FBoardInspectionInfo();

	EMultimeterActiveLead DummyHeld = EMultimeterActiveLead::Red;
	const bool bHoldingAny = IsHoldingAnyProbe(DummyHeld);

	if (bHoveringProbe && (ActiveToolMode == EWorkbenchToolMode::Inspect || !bHoldingAny))
	{
		if (ActiveToolMode == EWorkbenchToolMode::Inspect)
		{
			HoveredInfo = FBoardInspectionInfo();
		}
		Board->SetHoveredPrimitive(nullptr);
	}
	else if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
	{
		if (bOnBoard)
		{
			Board->SetHoverRingState(Info.ExactWorldLocation, Info.bIsConductive ? 0.42f : 0.28f, Info.bIsConductive);
		}
		else
		{
			Board->SetHoveredPrimitive(nullptr);
		}
	}
	else if (ActiveToolMode == EWorkbenchToolMode::HotAir)
	{
		// The nozzle footprint and its pad readout are resolved together in PlayerTick.
		Board->SetHoveredPrimitive(nullptr);
	}
	else if (IsReworkToolActive())
	{
		if (bOnBoard)
		{
			float Radius = 0.65f;
			switch (ActiveToolMode)
			{
			case EWorkbenchToolMode::SolderingIron: Radius = AMotherboardActor::IronRadiusCm; break;
			case EWorkbenchToolMode::DesolderPump: Radius = AMotherboardActor::PumpRadiusCm; break;
			case EWorkbenchToolMode::DesolderWick: Radius = AMotherboardActor::WickRadiusCm; break;
			case EWorkbenchToolMode::FluxSyringe: Radius = AMotherboardActor::FluxRadiusCm; break;
			default: break;
			}
			const bool bTweezers = ActiveToolMode == EWorkbenchToolMode::Tweezers;
			HoveredPadIndex = Board->FindNearestPadIndexAtWorld(CursorPoint, Radius, NAME_None, !bTweezers);
			HoveredReworkComp = NAME_None;
			FVector Reticle = CursorPoint;
			if (bTweezers)
			{
				HoveredReworkComp = Info.IsComponentOrFeature() && Info.Designator != TEXT("TRACE") && Info.ContactKind != EProbeContactKind::Via
					? Info.Designator : Board->FindComponentAtWorld(CursorPoint, 1.25f);
			}
			else if (HoveredPadIndex != INDEX_NONE)
			{
				FPadSolderState State;
				FName Pin;
				Board->GetPadSolderState(HoveredPadIndex, State, HoveredReworkComp, Pin);
				Reticle = Board->GetPadSurfacePoint(HoveredPadIndex);
			}
			const float Diameter = bTweezers ? 0.46f : 2.0f * Radius;
			Board->SetHoverRingState(Reticle, Diameter, false);
		}
		else
		{
			HoveredPadIndex = INDEX_NONE;
			HoveredReworkComp = NAME_None;
			Board->SetHoveredPrimitive(nullptr);
		}
		const bool bTargetPad = bOnBoard && ActiveToolMode != EWorkbenchToolMode::Tweezers;
		Board->SetReworkOverlayTarget(NAME_None, bTargetPad, HoveredPadIndex);
	}
	else
	{
		HoveredPadIndex = INDEX_NONE;
		HoveredReworkComp = NAME_None;
		Board->SetReworkOverlayTarget(NAME_None, false);
		if (bOnBoard && Info.IsComponentOrFeature())
		{
			Board->SetHoverRingState(Info.PinWorldLocation, 1.2f, false);
		}
		else
		{
			Board->SetHoveredPrimitive(nullptr);
		}
	}

	// Free Multimeter probing when tool [2] is active (supports arbitrary placement for either Red or Black lead).
	if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
	{
		if (AMultimeterActor* Meter = GetMultimeter())
		{
			const bool bShiftDown = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
			const FName ContactNet = (bOnBoard && Info.bIsConductive) ? Info.PrimaryNet : NAME_None;
			const FVector ProbePos = bOnBoard ? Info.ExactWorldLocation : CursorPoint;

			if (bShiftDown)
			{
				bBlackProbeLocked = false;
				bWasShiftMovingBlack = true;
				if (bHasPoint)
				{
					Meter->SetBlackProbeTarget(
						ContactNet,
						bOnBoard ? Info.Designator : NAME_None,
						ProbePos,
						bOnBoard,
						bOnBoard ? Info.ContactKind : EProbeContactKind::None,
						bOnBoard ? Info.SurfaceLabel : TEXT("Off Board"));
				}
			}
			else
			{
				if (bWasShiftMovingBlack)
				{
					bBlackProbeLocked = true;
					bWasShiftMovingBlack = false;
				}
				const EMultimeterActiveLead Lead = Meter->GetActiveLead();
				if (Lead == EMultimeterActiveLead::Red && !bRedProbeLocked && bHasPoint)
				{
					Meter->SetRedProbeTarget(
						ContactNet,
						bOnBoard ? Info.Designator : NAME_None,
						ProbePos,
						bOnBoard,
						bOnBoard ? Info.ContactKind : EProbeContactKind::None,
						bOnBoard ? Info.SurfaceLabel : TEXT("Off Board"));
				}
				else if (Lead == EMultimeterActiveLead::Black && !bBlackProbeLocked && bHasPoint)
				{
					Meter->SetBlackProbeTarget(
						ContactNet,
						bOnBoard ? Info.Designator : NAME_None,
						ProbePos,
						bOnBoard,
						bOnBoard ? Info.ContactKind : EProbeContactKind::None,
						bOnBoard ? Info.SurfaceLabel : TEXT("Off Board"));
				}
			}
		}
	}
}

void AWorkbenchPlayerController::OnInspectClick()
{
	if (const auto* Camera = GetWorkbenchPawn(); Camera && Camera->IsWalking())
	{
		auto* HUD = Cast<AWorkbenchHUD>(GetHUD());
		float X, Y;
		if (HUD && HUD->IsBrightnessDrawerOpen() && GetMousePosition(X, Y))
		{
			HUD->HandleSettingsClick(FVector2D(X, Y), this);
		}
		return;
	}

	if (bIsOrbiting || bIsPanning || bIsAdjustingProbeAngle)
	{
		return;
	}

	// Let the HUD consume clicks before tools act on the board.
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		float MX = 0.0f;
		float MY = 0.0f;
		if (GetMousePosition(MX, MY) && WorkbenchHUD->HandleMouseClick(FVector2D(MX, MY), this))
		{
			return;
		}
	}

	if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
	{
		AMultimeterActor* Meter = GetMultimeter();
		if (!Meter)
		{
			return;
		}

		// Shift + LMB pins the Black COM probe to ANY point on the motherboard.
		if (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift))
		{
			if (HoveredInfo.bValid)
			{
				const FName ContactNet = HoveredInfo.bIsConductive ? HoveredInfo.PrimaryNet : NAME_None;
				Meter->SetBlackProbeTarget(ContactNet, HoveredInfo.Designator, HoveredInfo.ExactWorldLocation, true, HoveredInfo.ContactKind, HoveredInfo.SurfaceLabel);
				bBlackProbeLocked = true;
				bWasShiftMovingBlack = false;
			}
			return;
		}
	}

	// Clicking directly on either probe picks it up and selects it (works in both Inspect and Multimeter modes).
	if (!IsReworkToolActive())
	{
		FHitResult Hit;
		const bool bHit = TraceUnderCursorComplex(Hit);
		EMultimeterActiveLead ClickedLead = EMultimeterActiveLead::Red;
		if (TraceClickableProbe(ClickedLead, bHit ? Hit.Distance : 5000.0f))
		{
			PickUpProbe(ClickedLead);
			return;
		}
	}

	if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
	{
		AMultimeterActor* Meter = GetMultimeter();
		if (!Meter)
		{
			return;
		}

		const bool bHoldingBlack = (Meter->GetActiveLead() == EMultimeterActiveLead::Black);
		bool& bLeadLocked = bHoldingBlack ? bBlackProbeLocked : bRedProbeLocked;

		if (!bLeadLocked && HoveredInfo.bValid)
		{
			SelectedInfo = HoveredInfo;
			const FName ContactNet = HoveredInfo.bIsConductive ? HoveredInfo.PrimaryNet : NAME_None;
			if (bHoldingBlack)
			{
				Meter->SetBlackProbeTarget(ContactNet, HoveredInfo.Designator, HoveredInfo.ExactWorldLocation, true, HoveredInfo.ContactKind, HoveredInfo.SurfaceLabel);
			}
			else
			{
				Meter->SetRedProbeTarget(ContactNet, HoveredInfo.Designator, HoveredInfo.ExactWorldLocation, true, HoveredInfo.ContactKind, HoveredInfo.SurfaceLabel);
			}
			bLeadLocked = true;
		}
		else if (bLeadLocked && HoveredInfo.IsComponentOrFeature())
		{
			SelectedInfo = HoveredInfo;
		}
		return;
	}

	// Handle rework tools [3]-[8]
	if (IsReworkToolActive())
	{
		AMotherboardActor* Board = GetMotherboard();
		ADesolderToolsActor* Tools = GetDesolderTools();
		if (!Board || !Tools)
		{
			return;
		}
		if (ActiveToolMode == EWorkbenchToolMode::SolderingIron || ActiveToolMode == EWorkbenchToolMode::HotAir || ActiveToolMode == EWorkbenchToolMode::DesolderWick)
		{
			bIsPrimaryActionHeld = true;
			return;
		}
		// One-shot actions run before PlayerTick. Resolve the current click, not the previous frame.
		UpdateHoverAndProbing();
		if (ActiveToolMode == EWorkbenchToolMode::DesolderPump)
		{
			if (!Tools->IsPumpCocked())
			{
				Tools->CockPump();
				const FString Msg = TEXT("Pump cocked — ready to fire on molten pad!");
				ReworkFeedbackText = Msg;
				ReworkFeedbackTimer = 2.0f;
				if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
				{
					WorkbenchHUD->NotifyReworkEvent(Msg, FLinearColor(0.12f, 0.82f, 0.92f, 1.0f));
				}
				return;
			}
			FName AffectedComp = NAME_None;
			FString Feedback;
			const bool bOk = HoveredInfo.bValid && Board->TriggerDesolderPump(HoveredInfo.ExactWorldLocation, AffectedComp, Feedback);
			if (!HoveredInfo.bValid) Feedback = TEXT("Aim the pump at a molten joint on the board.");
			Tools->NotifyPumpFired(bOk);
			ReworkFeedbackText = Feedback;
			ReworkFeedbackTimer = 3.2f;
			if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
			{
				WorkbenchHUD->NotifyReworkEvent(Feedback, bOk ? FLinearColor(0.14f, 1.0f, 0.45f, 1.0f) : FLinearColor(1.0f, 0.56f, 0.06f, 1.0f));
			}
			return;
		}
		if (ActiveToolMode == EWorkbenchToolMode::FluxSyringe)
		{
			FName AffectedComp = NAME_None;
			const int32 Coated = HoveredInfo.bValid ? Board->ApplyFluxAtWorld(HoveredInfo.ExactWorldLocation, AMotherboardActor::FluxRadiusCm, AffectedComp) : 0;
			if (Coated > 0) Tools->NotifyFluxDispensed();
			const FString Msg = (Coated > 0)
				? FString::Printf(TEXT("Applied one drop of rosin flux to %s."), *AffectedComp.ToString())
				: TEXT("Aim the needle at a pad or via.");
			ReworkFeedbackText = Msg;
			ReworkFeedbackTimer = 2.8f;
			if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
			{
				WorkbenchHUD->NotifyReworkEvent(Msg, Coated > 0 ? FLinearColor(1.0f, 0.68f, 0.08f, 1.0f) : FLinearColor(0.75f, 0.78f, 0.82f, 1.0f));
			}
			return;
		}
		if (ActiveToolMode == EWorkbenchToolMode::Tweezers)
		{
			if (Board->IsHoldingComponentWithTweezers())
			{
				FString Feedback;
				const bool bPlacedOrDropped = Board->ReleaseTweezerGrab(LastCursorWorldPoint, Feedback);
				Tools->SetTweezersPhysicsState(false, 0.40f, 0.0f, false);
				PrevTweezerPhase = ETweezerGrabPhase::Idle;
				if (bPlacedOrDropped)
				{
					if (Feedback.Contains(TEXT("Dropped")))
					{
						Tools->NotifyBenchDropClink();
					}
					else
					{
						Tools->NotifyTweezersAction(true);
					}
					if (AMultimeterActor* Meter = GetMultimeter())
					{
						Meter->EvaluateMeasurement(Board);
					}
				}
				ReworkFeedbackText = Feedback;
				ReworkFeedbackTimer = 3.5f;
				if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
				{
					WorkbenchHUD->NotifyReworkEvent(Feedback, FLinearColor(0.14f, 1.0f, 0.45f, 1.0f));
				}
				return;
			}

			const bool bForcePull = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
			FString Feedback;
			const bool bHasTarget = HoveredInfo.bValid ||
				(bHasCursorWorldPoint && !Board->FindBenchDroppedComponentAtWorld(LastCursorWorldPoint, 1.8f).IsNone());
			const bool bGrabbed = bHasTarget && Board->BeginTweezerGrab(LastCursorWorldPoint, bForcePull, Feedback, HoveredReworkComp);
			if (!bHasTarget) Feedback = TEXT("Aim tweezers over a component or dropped part.");
			if (bGrabbed)
			{
				bIsPrimaryActionHeld = true;
				TweezerPressDuration = 0.0f;
				PrevTweezerPhase = Board->GetTweezerGrabPhase();
				if (PrevTweezerPhase == ETweezerGrabPhase::Carrying)
				{
					Tools->NotifyTweezersAction(true);
				}
			}
			else
			{
				Tools->NotifyTweezersAction(false);
			}
			ReworkFeedbackText = Feedback;
			ReworkFeedbackTimer = 3.2f;
			if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
			{
				WorkbenchHUD->NotifyReworkEvent(Feedback, bGrabbed ? FLinearColor(0.12f, 0.82f, 0.92f, 1.0f) : FLinearColor(1.0f, 0.42f, 0.02f, 1.0f));
			}
			return;
		}
	}

	// Inspect Mode
	if (!HoveredInfo.IsComponentOrFeature())
	{
		SelectedInfo = FBoardInspectionInfo();
		return;
	}

	if (SelectedInfo.IsComponentOrFeature() && SelectedInfo.Designator == HoveredInfo.Designator)
	{
		if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
		{
			BenchPawn->FocusOnPoint(HoveredInfo.WorldLocation, 24.0f);
		}
	}
	else
	{
		SelectedInfo = HoveredInfo;
	}
}

void AWorkbenchPlayerController::OnInspectClickReleased()
{
	if (ActiveToolMode == EWorkbenchToolMode::Tweezers && bIsPrimaryActionHeld)
	{
		AMotherboardActor* Board = GetMotherboard();
		ADesolderToolsActor* Tools = GetDesolderTools();
		if (Board && Tools)
		{
			const ETweezerGrabPhase Phase = Board->GetTweezerGrabPhase();
			if (Phase == ETweezerGrabPhase::TuggingStuck)
			{
				FString Feedback;
				Board->ReleaseTweezerGrab(LastCursorWorldPoint, Feedback);
				Tools->SetTweezersPhysicsState(false, 0.40f, 0.0f, false);
				PrevTweezerPhase = ETweezerGrabPhase::Idle;
				ReworkFeedbackText = Feedback;
				ReworkFeedbackTimer = 2.6f;
			}
			else if (Phase == ETweezerGrabPhase::Carrying && TweezerPressDuration >= 0.35f)
			{
				// Hold-and-drag release places or drops the component immediately
				FString Feedback;
				const bool bPlacedOrDropped = Board->ReleaseTweezerGrab(LastCursorWorldPoint, Feedback);
				Tools->SetTweezersPhysicsState(false, 0.40f, 0.0f, false);
				PrevTweezerPhase = ETweezerGrabPhase::Idle;
				if (bPlacedOrDropped)
				{
					if (Feedback.Contains(TEXT("Dropped")))
					{
						Tools->NotifyBenchDropClink();
					}
					else
					{
						Tools->NotifyTweezersAction(true);
					}
					if (AMultimeterActor* Meter = GetMultimeter())
					{
						Meter->EvaluateMeasurement(Board);
					}
				}
				ReworkFeedbackText = Feedback;
				ReworkFeedbackTimer = 3.5f;
			}
		}
	}
	bIsPrimaryActionHeld = false;
	TweezerPressDuration = 0.0f;
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->EndBrightnessSliderDrag();
		WorkbenchHUD->EndMultimeterDialDrag();
		WorkbenchHUD->EndReworkPanelDrag();
	}
}

void AWorkbenchPlayerController::OnFocusSelected()
{
	const FBoardInspectionInfo& Target = SelectedInfo.IsComponentOrFeature() ? SelectedInfo : HoveredInfo;
	if (Target.IsComponentOrFeature())
	{
		if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
		{
			BenchPawn->FocusOnPoint(Target.WorldLocation, 24.0f);
		}
	}
}

void AWorkbenchPlayerController::OnTogglePower()
{
	if (AMotherboardActor* Board = GetMotherboard())
	{
		Board->SetBoardPowered(!Board->IsBoardPowered());
		if (AMultimeterActor* Meter = GetMultimeter())
		{
			Meter->EvaluateMeasurement(Board);
		}
	}
}

void AWorkbenchPlayerController::OnSelectToolInspect()
{
	SetToolMode(EWorkbenchToolMode::Inspect);
}

void AWorkbenchPlayerController::OnSelectToolMultimeter()
{
	SetToolMode(EWorkbenchToolMode::Multimeter);
}

void AWorkbenchPlayerController::OnSelectToolSolderIron()
{
	SetToolMode(EWorkbenchToolMode::SolderingIron);
}

void AWorkbenchPlayerController::OnSelectToolHotAir()
{
	SetToolMode(EWorkbenchToolMode::HotAir);
}

void AWorkbenchPlayerController::OnSelectToolDesolderPump()
{
	SetToolMode(EWorkbenchToolMode::DesolderPump);
}

void AWorkbenchPlayerController::OnSelectToolDesolderWick()
{
	SetToolMode(EWorkbenchToolMode::DesolderWick);
}

void AWorkbenchPlayerController::OnSelectToolFlux()
{
	SetToolMode(EWorkbenchToolMode::FluxSyringe);
}

void AWorkbenchPlayerController::OnSelectToolTweezers()
{
	SetToolMode(EWorkbenchToolMode::Tweezers);
}

void AWorkbenchPlayerController::OnNextTool()
{
	// The enum follows the numbered hotbar, starting at Inspect.
	constexpr int32 NumTools = static_cast<int32>(EWorkbenchToolMode::Tweezers) + 1;
	SetToolMode(static_cast<EWorkbenchToolMode>((static_cast<int32>(ActiveToolMode) + 1) % NumTools));
}

void AWorkbenchPlayerController::OnCycleMeterMode()
{
	if (ActiveToolMode == EWorkbenchToolMode::SolderingIron || ActiveToolMode == EWorkbenchToolMode::HotAir)
	{
		if (ADesolderToolsActor* Tools = GetDesolderTools())
		{
			Tools->CycleHeatPreset();
			const FString Msg = FString::Printf(TEXT("Preset -> %s"), *Tools->GetActivePresetLabel(ActiveToolMode));
			ReworkFeedbackText = Msg;
			ReworkFeedbackTimer = 2.0f;
			if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
			{
				WorkbenchHUD->NotifyReworkEvent(Msg, FLinearColor(1.0f, 0.56f, 0.06f, 1.0f));
			}
		}
		return;
	}
	if (ActiveToolMode == EWorkbenchToolMode::DesolderPump)
	{
		if (ADesolderToolsActor* Tools = GetDesolderTools())
		{
			Tools->CockPump();
			const FString Msg = TEXT("Pump cocked — ready to fire!");
			ReworkFeedbackText = Msg;
			ReworkFeedbackTimer = 2.0f;
			if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
			{
				WorkbenchHUD->NotifyReworkEvent(Msg, FLinearColor(0.12f, 0.82f, 0.92f, 1.0f));
			}
		}
		return;
	}
	if (ActiveToolMode == EWorkbenchToolMode::DesolderWick)
	{
		if (ADesolderToolsActor* Tools = GetDesolderTools())
		{
			Tools->AdvanceFreshWick();
			const FString Msg = TEXT("Advanced fresh copper desoldering braid.");
			ReworkFeedbackText = Msg;
			ReworkFeedbackTimer = 2.0f;
			if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
			{
				WorkbenchHUD->NotifyReworkEvent(Msg, FLinearColor(0.95f, 0.65f, 0.18f, 1.0f));
			}
		}
		return;
	}
	if (ActiveToolMode == EWorkbenchToolMode::Tweezers)
	{
		if (AMotherboardActor* Board = GetMotherboard())
		{
			if (Board->IsHoldingComponentWithTweezers())
			{
				Board->RotateHeldComponent90();
				const FString Msg = FString::Printf(TEXT("Rotated %s +90 deg"), *Board->GetHeldComponentDesignator().ToString());
				ReworkFeedbackText = Msg;
				ReworkFeedbackTimer = 1.6f;
				return;
			}
		}
	}
	if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
	{
		if (AMultimeterActor* Meter = GetMultimeter())
		{
			Meter->CycleMultimeterMode();
		}
	}
}

void AWorkbenchPlayerController::OnClipGround()
{
	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Meter->ClipBlackProbeToGround(GetMotherboard());
		bBlackProbeLocked = true;
		bWasShiftMovingBlack = false;
		Meter->SetActiveLead(EMultimeterActiveLead::Red);
		bRedProbeLocked = false;
	}
}

void AWorkbenchPlayerController::OnPlaceComProbe()
{
	if (ActiveToolMode != EWorkbenchToolMode::Multimeter)
	{
		SetToolMode(EWorkbenchToolMode::Multimeter);
	}
	if (AMultimeterActor* Meter = GetMultimeter())
	{
		bRedProbeLocked = true;
		bWasShiftMovingBlack = false;
		Meter->SetActiveLead(EMultimeterActiveLead::Black);
		bBlackProbeLocked = false;
		if (HoveredInfo.bValid)
		{
			const FName ContactNet = HoveredInfo.bIsConductive ? HoveredInfo.PrimaryNet : NAME_None;
			Meter->SetBlackProbeTarget(ContactNet, HoveredInfo.Designator, HoveredInfo.ExactWorldLocation, true, HoveredInfo.ContactKind, HoveredInfo.SurfaceLabel);
		}
	}
}

void AWorkbenchPlayerController::OnSwapLead()
{
	// Quick-extract assist: pressing [X] while hovering a ready-to-extract part switches to Tweezers and pulls it cleanly.
	if (IsReworkToolActive())
	{
		if (AMotherboardActor* Board = GetMotherboard())
		{
			const FComponentDesolderSummary S = GetTargetDesolderSummary();
			if (S.bValid && S.bReadyToExtract && Board->GetTweezerGrabPhase() == ETweezerGrabPhase::Idle)
			{
				SetToolMode(EWorkbenchToolMode::Tweezers);
				FString Feedback;
				const bool bExtracted = Board->TryExtractComponent(S.Designator, false, Feedback);
				if (ADesolderToolsActor* Tools = GetDesolderTools())
				{
					Tools->NotifyTweezersAction(bExtracted);
				}
				if (bExtracted)
				{
					if (AMultimeterActor* Meter = GetMultimeter())
					{
						Meter->EvaluateMeasurement(Board);
					}
					HoveredReworkComp = NAME_None;
				}
				ReworkFeedbackText = Feedback;
				ReworkFeedbackTimer = 3.5f;
				if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
				{
					WorkbenchHUD->NotifyReworkEvent(Feedback, bExtracted ? FLinearColor(0.14f, 1.0f, 0.45f, 1.0f) : FLinearColor(1.0f, 0.42f, 0.02f, 1.0f));
				}
				return;
			}
		}
		return;
	}

	if (AMultimeterActor* Meter = GetMultimeter())
	{
		const EMultimeterActiveLead OldLead = Meter->GetActiveLead();
		if (OldLead == EMultimeterActiveLead::Red)
		{
			bRedProbeLocked = true;
		}
		else
		{
			bBlackProbeLocked = true;
		}

		bWasShiftMovingBlack = false;
		Meter->SwapActiveLead();

		if (Meter->GetActiveLead() == EMultimeterActiveLead::Red)
		{
			bRedProbeLocked = false;
		}
		else
		{
			bBlackProbeLocked = false;
		}
	}
}

bool AWorkbenchPlayerController::SwitchMotherboard(EMotherboardProfile NewProfile)
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		return false;
	}
	if (Board->GetActiveBoardProfile() == NewProfile)
	{
		return true;
	}

	const bool bSwitched = Board->SwitchMotherboard(NewProfile);
	if (!bSwitched)
	{
		return false;
	}

	HoveredInfo = FBoardInspectionInfo();
	SelectedInfo = FBoardInspectionInfo();
	HoveredReworkComp = NAME_None;
	HoveredPadIndex = INDEX_NONE;
	bIsPrimaryActionHeld = false;
	bWasShiftMovingBlack = false;
	bIsAdjustingProbeAngle = false;
	bRedProbeLocked = (ActiveToolMode != EWorkbenchToolMode::Multimeter);
	bBlackProbeLocked = true;

	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Meter->ResetForBoardSwitch(Board);
		if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
		{
			Meter->SetActiveLead(EMultimeterActiveLead::Red);
			bRedProbeLocked = false;
			bBlackProbeLocked = true;
		}
	}

	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		if (BenchPawn->GetCurrentArmLength() < 42.0f)
		{
			BenchPawn->ResetView();
		}
	}

	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->NotifyBoardSwapped(Board->GetActiveBoardInfo());
	}
	return true;
}

void AWorkbenchPlayerController::CycleMotherboard(int32 Delta)
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		return;
	}
	const TArray<FMotherboardInfo> Boards = AMotherboardActor::GetAvailableMotherboards();
	if (Boards.Num() <= 1)
	{
		return;
	}
	const EMotherboardProfile Active = Board->GetActiveBoardProfile();
	int32 CurrentIdx = 0;
	for (int32 i = 0; i < Boards.Num(); ++i)
	{
		if (Boards[i].Profile == Active)
		{
			CurrentIdx = i;
			break;
		}
	}
	const int32 NextIdx = (CurrentIdx + Delta % Boards.Num() + Boards.Num()) % Boards.Num();
	SwitchMotherboard(Boards[NextIdx].Profile);
}

void AWorkbenchPlayerController::ToggleBoardNavDrawer()
{
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->ToggleBoardNavDrawer();
	}
}

void AWorkbenchPlayerController::OnToggleBoardNav()
{
	ToggleBoardNavDrawer();
}

void AWorkbenchPlayerController::OnPrevMotherboard()
{
	CycleMotherboard(-1);
}

void AWorkbenchPlayerController::OnNextMotherboard()
{
	CycleMotherboard(1);
}

void AWorkbenchPlayerController::ToggleProblemsDrawer()
{
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->ToggleProblemsDrawer();
	}
}

FBoardProblem AWorkbenchPlayerController::GenerateRandomProblem(EProblemDifficultyFilter DifficultyFilter)
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		return FBoardProblem();
	}

	const FBoardProblem Prob = Board->GenerateRandomProblem(DifficultyFilter);
	HoveredInfo = FBoardInspectionInfo();
	SelectedInfo = FBoardInspectionInfo();
	HoveredReworkComp = NAME_None;
	HoveredPadIndex = INDEX_NONE;
	bIsPrimaryActionHeld = false;
	bWasShiftMovingBlack = false;
	bIsAdjustingProbeAngle = false;

	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Meter->ResetForBoardSwitch(Board);
		if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
		{
			Meter->SetActiveLead(EMultimeterActiveLead::Red);
			bRedProbeLocked = false;
			bBlackProbeLocked = true;
		}
	}

	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->NotifyProblemGenerated(Prob);
	}
	return Prob;
}

bool AWorkbenchPlayerController::SubmitSelectedDiagnosis()
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		return false;
	}

	FName Guess = NAME_None;
	if (SelectedInfo.IsComponentOrFeature() && !SelectedInfo.Designator.IsNone())
	{
		Guess = SelectedInfo.Designator;
	}
	else if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
	{
		if (AMultimeterActor* Meter = GetMultimeter())
		{
			const FString Raw = Meter->GetCurrentReading().RedTargetDesignator.ToString();
			FString Left;
			FString Right;
			Guess = Raw.Split(TEXT("."), &Left, &Right) ? FName(*Left) : FName(*Raw);
		}
	}

	if (Guess.IsNone())
	{
		if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
		{
			WorkbenchHUD->NotifyDiagnosisResult(NAME_None, false);
		}
		return false;
	}

	const bool bCorrect = Board->SubmitProblemDiagnosis(Guess);
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->NotifyDiagnosisResult(Guess, bCorrect);
	}
	return bCorrect;
}

bool AWorkbenchPlayerController::RepairActiveProblem()
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		return false;
	}
	const bool bOk = Board->RepairActiveProblem();
	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Meter->EvaluateMeasurement(Board);
	}
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->NotifyProblemRepaired(Board->GetActiveProblem());
	}
	return bOk;
}

bool AWorkbenchPlayerController::ResetBoardToWorkingCondition()
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board || !Board->ResetBoardToWorkingCondition())
	{
		return false;
	}

	HoveredInfo = FBoardInspectionInfo();
	SelectedInfo = FBoardInspectionInfo();
	HoveredReworkComp = NAME_None;
	HoveredPadIndex = INDEX_NONE;
	bIsPrimaryActionHeld = false;
	TweezerPressDuration = 0.0f;
	PrevTweezerPhase = ETweezerGrabPhase::Idle;
	bWasShiftMovingBlack = false;
	bIsAdjustingProbeAngle = false;
	ReworkFeedbackText.Empty();
	ReworkFeedbackTimer = 0.0f;

	if (ADesolderToolsActor* Tools = GetDesolderTools())
	{
		Tools->SetTweezersPhysicsState(false, 0.40f, 0.0f, false);
		Tools->SetFeedingSolderWire(false);
		Tools->SetTargetWorld(LastCursorWorldPoint, false, false, false, false);
	}

	if (AMultimeterActor* Meter = GetMultimeter())
	{
		Meter->ResetForBoardSwitch(Board);
		if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
		{
			Meter->SetActiveLead(EMultimeterActiveLead::Red);
			bRedProbeLocked = false;
			bBlackProbeLocked = true;
		}
		else
		{
			bRedProbeLocked = true;
			bBlackProbeLocked = true;
		}
	}

	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		WorkbenchHUD->NotifyBoardReset(Board->GetActiveBoardInfo());
	}
	return true;
}

void AWorkbenchPlayerController::ToggleProblemSolution()
{
	if (AMotherboardActor* Board = GetMotherboard())
	{
		const FBoardProblem Prob = Board->GetActiveProblem();
		Board->SetProblemSolutionRevealed(!Prob.bSolutionRevealed);
	}
}

void AWorkbenchPlayerController::FocusActiveFault()
{
	AMotherboardActor* Board = GetMotherboard();
	AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn();
	if (!Board || !BenchPawn)
	{
		return;
	}
	FVector FaultLoc = FVector::ZeroVector;
	if (Board->GetActiveFaultWorldLocation(FaultLoc))
	{
		BenchPawn->FocusOnPoint(FaultLoc, 22.0f);
	}
}

void AWorkbenchPlayerController::OnToggleProblemsNav()
{
	ToggleProblemsDrawer();
}

void AWorkbenchPlayerController::OnGenerateRandomProblem()
{
	if (AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		GenerateRandomProblem(WorkbenchHUD->GetSelectedDifficultyFilter());
	}
	else
	{
		GenerateRandomProblem(EProblemDifficultyFilter::Any);
	}
}

void AWorkbenchPlayerController::OnFlipBoard()
{
	AMotherboardActor* Board = GetMotherboard();
	if (!Board)
	{
		return;
	}
	Board->ToggleFlipBoard();
	if (ActiveToolMode == EWorkbenchToolMode::Multimeter)
	{
		if (AMultimeterActor* Meter = GetMultimeter())
		{
			if (Meter->GetCurrentReading().BlackNet == TEXT("/GND"))
			{
				Meter->ClipBlackProbeToGround(Board);
				bBlackProbeLocked = true;
			}
			else if (Meter->GetActiveLead() == EMultimeterActiveLead::Black)
			{
				bBlackProbeLocked = false;
			}
			if (Meter->GetActiveLead() == EMultimeterActiveLead::Red)
			{
				bRedProbeLocked = false;
			}
		}
	}
}

void AWorkbenchPlayerController::OnOrbitStarted()
{
	bIsOrbiting = true;
	RefreshLastMousePosition();
}

void AWorkbenchPlayerController::OnOrbitEnded()
{
	bIsOrbiting = false;
	if (!bIsPanning)
	{
		bHasValidLastMouse = false;
	}
}

void AWorkbenchPlayerController::OnPanStarted()
{
	EMultimeterActiveLead HeldLead = EMultimeterActiveLead::Red;
	if (IsHoldingAnyProbe(HeldLead))
	{
		bIsAdjustingProbeAngle = true;
		bIsPanning = false;
	}
	else
	{
		bIsPanning = true;
		bIsAdjustingProbeAngle = false;
	}
	RefreshLastMousePosition();
}

void AWorkbenchPlayerController::OnPanEnded()
{
	bIsPanning = false;
	bIsAdjustingProbeAngle = false;
	if (!bIsOrbiting)
	{
		bHasValidLastMouse = false;
	}
}

void AWorkbenchPlayerController::OnZoom(const FInputActionValue& Value)
{
	if (const AWorkbenchHUD* WorkbenchHUD = Cast<AWorkbenchHUD>(GetHUD()))
	{
		float MX = 0.0f;
		float MY = 0.0f;
		if (GetMousePosition(MX, MY) && WorkbenchHUD->IsPointOverMultimeterDial(FVector2D(MX, MY)))
		{
			const float ScrollVal = Value.Get<float>();
			if (!FMath::IsNearlyZero(ScrollVal))
			{
				StepMultimeterMode(ScrollVal > 0.0f ? 1 : -1, false);
			}
			return;
		}
	}
	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		BenchPawn->AddZoomDelta(Value.Get<float>());
	}
}

void AWorkbenchPlayerController::OnPanKeyboard(const FInputActionValue& Value)
{
	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
		if (BenchPawn->IsWalking())
		{
			if (!bShowMouseCursor) BenchPawn->Walk(Axis, DeltaTime, GetMotherboard());
			return;
		}
		const float Speed = BenchPawn->KeyboardPanSpeedScale * BenchPawn->GetCurrentArmLength();
		BenchPawn->AddPanScreenDelta(Axis.X * Speed * DeltaTime, Axis.Y * Speed * DeltaTime);
	}
}

void AWorkbenchPlayerController::OnOrbitKeyboard(const FInputActionValue& Value)
{
	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		if (BenchPawn->IsWalking() && bShowMouseCursor) return;
		const float Axis = Value.Get<float>();
		const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
		BenchPawn->AddOrbitDelta(Axis * BenchPawn->KeyboardOrbitSpeedDegPerSec * DeltaTime, 0.0f);
	}
}

void AWorkbenchPlayerController::OnResetCamera()
{
	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		if (BenchPawn->IsWalking())
		{
			OnRoomView();
		}
		BenchPawn->ResetView();
	}
}

void AWorkbenchPlayerController::OnResetBoard()
{
	ResetBoardToWorkingCondition();
}

void AWorkbenchPlayerController::OnTopDownView()
{
	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		if (BenchPawn->IsWalking())
		{
			OnRoomView();
		}
		BenchPawn->SetTopDownInspectionView();
	}
}

void AWorkbenchPlayerController::OnRoomView()
{
	if (AWorkbenchCameraPawn* BenchPawn = GetWorkbenchPawn())
	{
		if (auto* HUD = Cast<AWorkbenchHUD>(GetHUD()))
		{
			HUD->SetBrightnessDrawerOpen(false);
		}
		if (BenchPawn->IsWalking())
		{
			BenchPawn->ReturnToBench();
			SetWalkInput(false);
			ActivateTool(PreviousBenchTool, false);
			return;
		}

		PreviousBenchTool = ActiveToolMode;
		OnInspectClickReleased();
		ActivateTool(EWorkbenchToolMode::Inspect, false);
		OnOrbitEnded();
		OnPanEnded();
		BenchPawn->SetRoomOverviewView();
		SetWalkInput(true);
	}
}

void AWorkbenchPlayerController::RefreshLastMousePosition()
{
	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (GetMousePosition(MouseX, MouseY))
	{
		LastMousePosition = FVector2D(MouseX, MouseY);
		bHasValidLastMouse = true;
	}
	else
	{
		bHasValidLastMouse = false;
	}
}
