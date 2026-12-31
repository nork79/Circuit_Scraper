#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Components/StaticMeshComponent.h"
#include "Circuit/CircuitGraphComponent.h"
#include "Core/WorkbenchPlayerController.h"
#include "Engine/World.h"
#include "GameFramework/PlayerInput.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "Motherboard/MotherboardActor.h"
#include "Tools/DesolderToolsActor.h"
#include "Tools/MultimeterActor.h"
#include "UI/ReworkPanel.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReworkPanelTest, "CircuitScraper.Workbench.ReworkPanel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReworkPanelTest::RunTest(const FString& Parameters)
{
	FReworkPanel Panel;
	auto Layout = [&Panel]() { Panel.Layout(1280, 620, 260, 1, false); };
	Layout();
	const FVector2D Body = Panel.Bounds.GetCenter();
	TestTrue(TEXT("Clicks on the panel are consumed"), Panel.Press(Body));
	TestFalse(TEXT("Only the title starts dragging"), Panel.DragOffset.IsSet());
	TestTrue(TEXT("Minimize"), Panel.Press(Panel.Toggle.GetCenter()));
	Layout();
	TestTrue(TEXT("Header only"), Panel.bMinimized && Panel.Bounds == Panel.Header);
	TestFalse(TEXT("Board is exposed under minimized panel"), Panel.Press(Body));
	const FVector2D Offset(75, 15);
	TestTrue(TEXT("Drag minimized title"), Panel.Press(Panel.Header.Min + Offset));
	Panel.Drag(FVector2D(150, 120) + Offset);
	Layout();
	TestTrue(TEXT("Grab offset preserved"), Panel.Bounds.Min.Equals(FVector2D(150, 120)));
	Panel.DragOffset.Reset();
	Panel.Press(Panel.Toggle.GetCenter());
	Layout();
	TestTrue(TEXT("Restores at new position"), !Panel.bMinimized && Panel.Bounds.Min.Equals(FVector2D(150, 120)));
	Panel.Press(Panel.Header.Min + Offset);
	Panel.Drag(FVector2D(-250, 1500));
	Panel.Layout(800, 500, 260, 1, true);
	TestTrue(TEXT("Expanded panel stays above hotbar and on screen"), Panel.Bounds.Min.X >= 0 && Panel.Bounds.Max.Y < 500);
	Panel.Hide();
	TestFalse(TEXT("Leaving rework releases drag and hit area"), Panel.DragOffset.IsSet() || Panel.Contains(FVector2D::ZeroVector));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkbenchControlsTest, "CircuitScraper.Workbench.Controls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWorkbenchControlsTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* PC = World->SpawnActor<AWorkbenchPlayerController>();
	auto* Meter = World->SpawnActor<AMultimeterActor>();
	if (!TestNotNull(TEXT("Controller"), PC) || !TestNotNull(TEXT("Meter"), Meter)) return false;
	auto* Tools = PC->GetDesolderTools();
	if (!TestNotNull(TEXT("Tools"), Tools)) return false;

	TestEqual(TEXT("Default brightness"), PC->GetSceneBrightness(), 1.0f);
	for (float Level : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f})
	{
		PC->SetSceneBrightness(Level);
		TestEqual(TEXT("Exposure follows the rescaled slider"), PC->GetSceneExposureBias(), -3.0f + 2.449f * Level, 0.0001f);
	}
	PC->EnsureDefaultInputAssets();
	const auto& Keys = PC->WorkbenchMappingContext->GetMappings();
	TestTrue(TEXT("Tab advances tools"), Keys.ContainsByPredicate([PC](const FEnhancedActionKeyMapping& Mapping)
	{
		return Mapping.Key == EKeys::Tab && Mapping.Action == PC->IA_NextTool;
	}));
	TestFalse(TEXT("Tab never changes mode"), Keys.ContainsByPredicate([PC](const FEnhancedActionKeyMapping& Mapping)
	{
		return Mapping.Key == EKeys::Tab && Mapping.Action == PC->IA_CycleMeterMode;
	}));
	const auto InitialMeterMode = Meter->GetMultimeterMode();
	for (auto Mode : {EWorkbenchToolMode::Multimeter, EWorkbenchToolMode::SolderingIron, EWorkbenchToolMode::HotAir,
		EWorkbenchToolMode::DesolderPump, EWorkbenchToolMode::DesolderWick, EWorkbenchToolMode::FluxSyringe,
		EWorkbenchToolMode::Tweezers, EWorkbenchToolMode::Inspect})
	{
		PC->bIsPrimaryActionHeld = true;
		PC->OnNextTool();
		TestEqual(TEXT("Next slot"), PC->GetActiveToolMode(), Mode);
		TestEqual(TEXT("Active mesh"), Tools->GetActiveToolMode(), Mode);
		TestEqual(TEXT("Probe activation"), Meter->IsToolActive(), Mode == EWorkbenchToolMode::Multimeter);
		TestFalse(TEXT("Held action stops on switch"), PC->bIsPrimaryActionHeld);
	}
	TestEqual(TEXT("Dial unchanged by Tab"), Meter->GetMultimeterMode(), InitialMeterMode);
	PC->SetToolMode(EWorkbenchToolMode::Multimeter);
	PC->OnCycleMeterMode();
	TestTrue(TEXT("M changes dial"), InitialMeterMode != Meter->GetMultimeterMode());

	TestTrue(TEXT("LMB operates the iron"), Keys.ContainsByPredicate([PC](const FEnhancedActionKeyMapping& Mapping)
	{
		return Mapping.Key == EKeys::LeftMouseButton && Mapping.Action == PC->IA_InspectClick;
	}));
	if (!TestNotNull(TEXT("Board for iron controls"), World->SpawnActor<AMotherboardActor>())) return false;
	PC->SetToolMode(EWorkbenchToolMode::SolderingIron);
	PC->PlayerInput = NewObject<UPlayerInput>(PC);
	auto SendKey = [PC](FKey Key, EInputEvent Event)
	{
		PC->PlayerInput->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Key, Event, FPlatformTime::Cycles64()));
		PC->PlayerInput->ProcessInputStack({}, 1.0f / 60.0f, false);
	};
	PC->OnInspectClick();
	TestTrue(TEXT("LMB holds the iron"), PC->bIsPrimaryActionHeld);
	TestFalse(TEXT("No wire without Shift"), PC->IsSolderFeedRequested());
	SendKey(EKeys::LeftShift, IE_Pressed);
	TestTrue(TEXT("Left Shift starts feed while heating"), PC->IsSolderFeedRequested());
	SendKey(EKeys::LeftShift, IE_Released);
	TestTrue(TEXT("Shift release leaves heat on"), PC->bIsPrimaryActionHeld && !PC->IsSolderFeedRequested());
	PC->OnInspectClickReleased();
	SendKey(EKeys::RightShift, IE_Pressed);
	TestFalse(TEXT("Shift alone cannot feed"), PC->IsSolderFeedRequested());
	PC->OnInspectClick();
	TestTrue(TEXT("Right Shift held before LMB feeds"), PC->IsSolderFeedRequested());
	PC->OnInspectClickReleased();
	TestFalse(TEXT("LMB release stops feed"), PC->IsSolderFeedRequested());
	SendKey(EKeys::RightShift, IE_Released);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoardStartupTest, "CircuitScraper.Workbench.BoardStartup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBoardStartupTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Board = World->SpawnActor<AMotherboardActor>();
	if (!TestNotNull(TEXT("Board"), Board)) return false;
	UCircuitGraphComponent* Graph = Board->CircuitGraph.Get();
	auto CheckBoard = [this, Board, Graph]()
	{
		const FBoardProblem Problem = Board->GetActiveProblem();
		TestFalse(TEXT("Power off"), Board->IsBoardPowered());
		TestFalse(TEXT("No active problem"), Problem.IsValid());
		TestEqual(TEXT("No assigned fault"), Problem.FaultMode, EFaultMode::None);
		TestEqual(TEXT("Problem profile matches board"), Problem.BoardProfile, Board->GetActiveBoardProfile());
		TestFalse(TEXT("No component faults or visible damage"), Graph->Components.ContainsByPredicate([](const FBoardComponentSpec& Part)
		{
			return Part.ActiveFault != EFaultMode::None || Part.bVisuallyDamaged || !Part.bIsInstalled;
		}));
		const FName Rail = Board->GetActiveBoardProfile() == EMotherboardProfile::NES_CPU_07 ? TEXT("/VCC") : TEXT("+3V3_MAIN");
		TestEqual(TEXT("Main rail unpowered"), Graph->GetNetVoltage(Rail), 0.0f);
	};
	CheckBoard();
	// Simulate a level saved with an old powered, faulted board.
	Graph->SetDefaultBoardProblem();
	Board->SetBoardPowered(true);
	Board->DispatchBeginPlay();
	CheckBoard();
	for (auto Profile : {EMotherboardProfile::ASUS_ROG_Z790, EMotherboardProfile::NES_CPU_07})
	{
		Board->SetBoardPowered(true);
		TestTrue(TEXT("Board works when powered"), Graph->IsBoardHealthy());
		TestTrue(TEXT("Manual fault generation still works"), Board->GenerateRandomProblem(EProblemDifficultyFilter::Easy, 7).IsValid());
		TestTrue(TEXT("Generated fault is active"), Graph->HasAnyActiveFault());
		TestTrue(TEXT("Switch board"), Board->SwitchMotherboard(Profile));
		CheckBoard();
	}
	Board->GenerateRandomProblem(EProblemDifficultyFilter::Easy, 7);
	TestTrue(TEXT("Reset board"), Board->ResetBoardToWorkingCondition());
	CheckBoard();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkbenchRepairTest, "CircuitScraper.Workbench.Repair",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWorkbenchRepairTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Board = World->SpawnActor<AMotherboardActor>();
	auto* Tools = World->SpawnActor<ADesolderToolsActor>();
	if (!TestNotNull(TEXT("Board"), Board) || !TestNotNull(TEXT("Tools"), Tools)) return false;
	Board->DispatchBeginPlay();
	constexpr float Dt = 1.0f / 60.0f;
	FVector A, B;
	if (!TestTrue(TEXT("C14 pin 1"), Board->GetPadWorldLocation(TEXT("C14.1"), A)) ||
		!TestTrue(TEXT("C14 pin 2"), Board->GetPadWorldLocation(TEXT("C14.2"), B))) return false;
	const int32 First = Board->FindNearestPadIndexAtWorld(A, 0.01f);
	const int32 Second = Board->FindNearestPadIndexAtWorld(B, 0.01f);
	if (!TestTrue(TEXT("Separate joints"), First != INDEX_NONE && Second != INDEX_NONE && First != Second)) return false;
	FBoardInspectionInfo Info;
	auto* PCB = FindObject<UStaticMeshComponent>(Board, TEXT("PCBSubstrate"));
	if (!TestTrue(TEXT("Inspect pin"), Board->ProbeBoardSurface(PCB, A, INDEX_NONE, Info))) return false;
	TestEqual(TEXT("Inspection identifies C14"), Info.Designator, FName(TEXT("C14")));
	TestTrue(TEXT("Exposed contact"), Info.bIsConductive);
	auto* Meter = World->SpawnActor<AMultimeterActor>();
	if (!TestNotNull(TEXT("Meter"), Meter)) return false;
	Meter->SetToolActive(true, Board);
	Meter->SetRedProbeTarget(Info.PrimaryNet, Info.Designator, A);
	const FMultimeterReading Reading = Meter->EvaluateMeasurement(Board);
	TestEqual(TEXT("Red probe on ground"), Reading.RedNet, FName(TEXT("/GND")));
	TestEqual(TEXT("COM clipped to ground"), Reading.BlackNet, Reading.RedNet);
	Meter->SetToolActive(false, Board);
	FName Ref, Pin;
	FString Feedback;
	FPadSolderState State;
	Board->SetReworkOverlayTarget(TEXT("C14"), true, First);
	TArray<UStaticMeshComponent*> Parts;
	Board->GetComponents(Parts);
	TestFalse(TEXT("Hover does not create solder domes"), Parts.ContainsByPredicate([](UStaticMeshComponent* Part)
	{
		return Part->IsVisible() && Part->GetName().StartsWith(TEXT("PadOverlay_"));
	}));
	TestTrue(TEXT("Grab cold C14"), Board->BeginTweezerGrab(A, false, Feedback));
	Board->UpdateTweezerGrab(A, true, false, Dt, Feedback);
	TestEqual(TEXT("Cold pins stay attached"), Board->GetTweezerGrabPhase(), ETweezerGrabPhase::TuggingStuck);
	Board->ReleaseTweezerGrab(A, Feedback);
	Tools->SetActiveToolMode(EWorkbenchToolMode::DesolderPump);
	Tools->SetTargetWorld(Board->GetPadSurfacePoint(First), true, false, false, false);
	Tools->Tick(Dt);
	auto* Pump = FindObject<USceneComponent>(Tools, TEXT("PumpRoot"));
	if (!TestNotNull(TEXT("Pump nozzle"), Pump)) return false;
	TestTrue(TEXT("Nozzle immediately aligned with pad"), (Pump->GetComponentLocation() - Pump->GetUpVector() * 0.15).Equals(A, 0.001));
	const bool bColdShot = Board->TriggerDesolderPump(A, Ref, Feedback);
	Tools->NotifyPumpFired(bColdShot);
	TestFalse(TEXT("Cold solder resists suction"), bColdShot);
	TestTrue(TEXT("Rejected shot stays armed"), Tools->IsPumpCocked());
	TestEqual(TEXT("Flux reaches one joint"), Board->ApplyFluxAtWorld(A, AMotherboardActor::FluxRadiusCm, Ref), 1);
	Board->GetPadSolderState(Second, State, Ref, Pin);
	TestEqual(TEXT("Other pin stays dry"), State.FluxAmount, 0.0f);
	if (!TestTrue(TEXT("Pad state"), Board->GetPadSolderState(First, State, Ref, Pin))) return false;
	TestEqual(TEXT("No heat from tweezers, pump or flux"), State.TemperatureC, 25.0f);
	TestEqual(TEXT("No melt"), State.MeltFraction, 0.0f);
	TestEqual(TEXT("Solder intact"), State.SolderAmount, 1.0f);
	TestEqual(TEXT("Flux applied"), State.FluxAmount, 1.0f);

	int32 Heated = INDEX_NONE;
	for (int32 Frame = 0; Frame < 150; ++Frame)
	{
		Board->ApplySolderingIronHeat(A, 350.0f, Dt, Ref, Heated);
		Board->Tick(Dt);
	}
	TestEqual(TEXT("Iron targeted pin 1"), Heated, First);
	Board->GetPadSolderState(First, State, Ref, Pin);
	TestTrue(TEXT("Iron melts solder"), State.IsMolten(Board->GetSolderLiquidusC()));
	const bool bShot = Board->TriggerDesolderPump(A + FVector(0.08, 0, 0), Ref, Feedback);
	Tools->NotifyPumpFired(bShot);
	TestTrue(TEXT("Pump fires"), bShot);
	TestFalse(TEXT("Spring released"), Tools->IsPumpCocked());
	Board->GetPadSolderState(First, State, Ref, Pin);
	TestTrue(TEXT("Molten joint clears in one shot"), State.IsCleared());
	TestEqual(TEXT("Cleared joint stops rippling"), State.MeltFraction, 0.0f);
	const FComponentDesolderSummary Summary = Board->GetComponentDesolderSummary(Ref);
	const FReworkReadout PinReading(Pin, State, Summary.LiquidusTempC);
	TestTrue(TEXT("Readout identifies the cleared pin"), PinReading.Detail.Contains(TEXT("Pin 1")) && PinReading.Detail.Contains(TEXT("CLEARED")));
	TestTrue(TEXT("Cleared pin shows zero solder"), PinReading.Materials.Contains(TEXT("Solder 0%")));
	TestTrue(TEXT("Component average still includes the untouched pin"), FReworkReadout(Summary).Materials.Contains(TEXT("Avg: Solder 50%")));
	TestFalse(TEXT("Empty joint rejects suction"), Board->TriggerDesolderPump(A, Ref, Feedback));
	Board->GetPadSolderState(Second, State, Ref, Pin);
	TestEqual(TEXT("Second pin untouched"), State.SolderAmount, 1.0f);
	TestFalse(TEXT("One solid pin still holds part"), Board->GetComponentDesolderSummary(TEXT("C14")).bReadyToExtract);
	Tools->SetActiveToolMode(EWorkbenchToolMode::DesolderWick);
	for (int32 Frame = 0; Frame < 180; ++Frame)
	{
		bool bAbsorbing;
		float Absorbed;
		Board->ApplyDesolderWickPhysics(B, 350.0f, Tools->GetWickSaturation(), Dt, Ref, bAbsorbing, Absorbed);
		Tools->AddWickSaturation(Absorbed * 0.42f);
		Board->Tick(Dt);
	}
	TestTrue(TEXT("Wick takes up solder"), Tools->GetWickSaturation() > 0.0f);
	Tools->AdvanceFreshWick();
	TestEqual(TEXT("Fresh wick"), Tools->GetWickSaturation(), 0.0f);
	Tools->SetActiveToolMode(EWorkbenchToolMode::DesolderPump);
	TestTrue(TEXT("Returning to pump reloads it"), Tools->IsPumpCocked());
	Board->GetPadSolderState(Second, State, Ref, Pin);
	TestTrue(TEXT("Wick clears second pin"), State.IsCleared());
	TestEqual(TEXT("Wicked joint stops rippling"), State.MeltFraction, 0.0f);
	TestTrue(TEXT("All pins clear"), Board->GetComponentDesolderSummary(TEXT("C14")).bReadyToExtract);
	TestTrue(TEXT("Grab cleared part"), Board->BeginTweezerGrab(A, false, Feedback));
	for (int32 Frame = 0; Frame < 15; ++Frame) Board->UpdateTweezerGrab(A, true, false, Dt, Feedback);
	TestTrue(TEXT("Part lifted"), Board->IsHoldingComponentWithTweezers());
	Board->ReleaseTweezerGrab(A, Feedback);
	TestTrue(TEXT("Dry placement needs solder"), Board->GetComponentDesolderSummary(TEXT("C14")).bAwaitingSolder);
	for (FVector Joint : {A, B})
	{
		for (int32 Frame = 0; Frame < 120; ++Frame)
		{
			Board->ApplySolderWireFeed(Joint, 350.0f, Dt, Ref, Heated);
			Board->Tick(Dt);
		}
		if (Joint == A) TestTrue(TEXT("One dry pin still needs solder"), Board->GetComponentDesolderSummary(TEXT("C14")).bAwaitingSolder);
	}
	TestTrue(TEXT("Feed restores part"), Board->GetComponentDesolderSummary(TEXT("C14")).bIsInstalled);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FViaReworkTest, "CircuitScraper.Workbench.ViaRework",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FViaReworkTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Board = World->SpawnActor<AMotherboardActor>();
	if (!TestNotNull(TEXT("Board"), Board)) return false;
	Board->DispatchBeginPlay();
	auto* PCB = FindObject<UStaticMeshComponent>(Board, TEXT("PCBSubstrate"));
	constexpr float Dt = 1.0f / 60.0f;
	for (auto Profile : {EMotherboardProfile::NES_CPU_07, EMotherboardProfile::ASUS_ROG_Z790})
	{
		if (Board->GetActiveBoardProfile() != Profile) Board->SwitchMotherboard(Profile);
		const bool bNES = Profile == EMotherboardProfile::NES_CPU_07;
		TestEqual(TEXT("Component pin count excludes vias"), Board->GetTotalProbeablePinCount(), bNES ? 607 : 432);
		TestEqual(TEXT("Via count"), Board->GetTotalViaCount(), bNES ? 387 : 270);
		const FVector LocalVia = bNES ? FVector(3.6749, -6.4375, 0) : FVector(-12.6635, -10.1294, 0);
		for (bool bBottom : {false, true})
		{
			Board->SetBoardFlipped(bBottom, true);
			FVector Target = Board->GetActorTransform().TransformPosition(LocalVia);
			Target.Z = Board->GetVisibleSurfaceWorldZ();
			FBoardInspectionInfo Info;
			TestTrue(TEXT("Probe via"), Board->ProbeBoardSurface(PCB, Target, INDEX_NONE, Info));
			TestEqual(TEXT("Via remains a probe contact"), Info.ContactKind, EProbeContactKind::Via);
			const int32 Idx = Board->FindNearestPadIndexAtWorld(Target, 0.01f);
			FName Ref, Pin;
			FPadSolderState State;
			if (!TestTrue(TEXT("Via has solder state"), Board->GetPadSolderState(Idx, State, Ref, Pin))) return false;
			TestEqual(TEXT("Via matches probe"), Ref, Info.Designator);
			TestTrue(TEXT("Via is through hole"), State.bIsThroughHole);
			TestTrue(TEXT("Tweezers cannot grab a via"), Board->FindComponentAtWorld(Target, 0.01f).IsNone());
			if (bBottom) TestTrue(TEXT("Flipped via stays cleared"), State.IsCleared());
			Board->ResetAllDesolderStates();
			TestEqual(TEXT("Needle misses bare board"), Board->ApplyFluxAtWorld(Target + FVector(0.16, 0, 0), 1.05f, Ref), 0);
			TestEqual(TEXT("Needle coats via"), Board->ApplyFluxAtWorld(Target, AMotherboardActor::FluxRadiusCm, Ref), 1);
			Board->GetPadSolderState(Idx, State, Ref, Pin);
			TestEqual(TEXT("Flux on via"), State.FluxAmount, 1.0f);
			for (int32 Frame = 0; Frame < 120; ++Frame)
			{
				Board->ApplyHotAirHeat(Target, 380.0f, 0.2f, Dt, Ref);
				Board->Tick(Dt);
			}
			TestEqual(TEXT("Nozzle targets via"), Ref, Info.Designator);
			Board->GetPadSolderState(Idx, State, Ref, Pin);
			TestTrue(TEXT("Via melts"), State.IsMolten(Board->GetSolderLiquidusC()));
			FString Feedback;
			TestTrue(TEXT("Pump clears via"), Board->TriggerDesolderPump(Target, Ref, Feedback));
			Board->GetPadSolderState(Idx, State, Ref, Pin);
			TestTrue(TEXT("Via is cleared"), State.IsCleared());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIronWireTest, "CircuitScraper.Workbench.IronWire",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FIronWireTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Board = World->SpawnActor<AMotherboardActor>();
	auto* Tools = World->SpawnActor<ADesolderToolsActor>();
	if (!TestNotNull(TEXT("Board"), Board) || !TestNotNull(TEXT("Tools"), Tools)) return false;
	Board->DispatchBeginPlay();
	Tools->SetActiveToolMode(EWorkbenchToolMode::SolderingIron);
	auto* Wire = FindObject<UStaticMeshComponent>(Tools, TEXT("Iron_SolderWireFeed"));
	if (!TestNotNull(TEXT("Wire"), Wire)) return false;
	constexpr float Dt = 1.0f / 60.0f;
	const FVector Target(3.6749, -6.4375, Board->GetVisibleSurfaceWorldZ());
	const int32 Via = Board->FindNearestPadIndexAtWorld(Target, 0.01f);
	if (!TestTrue(TEXT("Target via"), Via != INDEX_NONE)) return false;
	FName Ref, Pin;
	int32 Pad;
	FPadSolderState State;
	TestFalse(TEXT("No solder on bare mask"), Board->ApplySolderWireFeed(Target + FVector(0.3, 0, 0), 350, Dt, Ref, Pad));
	TestFalse(TEXT("A cold joint must preheat"), Board->ApplySolderWireFeed(Target, 350, Dt, Ref, Pad));
	Board->GetPadSolderState(Via, State, Ref, Pin);
	TestEqual(TEXT("No premature solder"), State.SolderAmount, 1.0f);
	TestTrue(TEXT("Shift still heats"), State.TemperatureC > 25.0f);
	for (int32 Frame = 0; Frame < 210; ++Frame)
	{
		bool bAbsorbed;
		Board->ApplyDesolderWick(Target, 350, Dt, Ref, bAbsorbed);
		Board->Tick(Dt);
	}
	Board->GetPadSolderState(Via, State, Ref, Pin);
	TestTrue(TEXT("Wick empties via"), State.IsCleared());
	const float Residual = State.SolderAmount;
	for (int32 Frame = 0; Frame < 90; ++Frame)
	{
		Board->ApplySolderingIronHeat(Target, 350, Dt, Ref, Pad);
		Board->Tick(Dt);
	}
	Board->GetPadSolderState(Via, State, Ref, Pin);
	TestEqual(TEXT("Heat alone adds no solder"), State.SolderAmount, Residual);
	TestFalse(TEXT("Cold tip cannot feed"), Board->FeedSolderToHotPad(Via, 100, Dt));
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		float Draw, Melt;
		const float Tip = Tools->GetCurrentIronTipTempC();
		Board->ApplySolderingIronHeatWithDroop(Target, Tip, Dt, Ref, Pad, Draw, Melt);
		Tools->ApplyIronTipHeatDraw(Draw);
		const bool bFeeding = Board->FeedSolderToHotPad(Pad, Tip, Dt);
		Tools->SetFeedingSolderWire(bFeeding);
		Tools->SetTargetWorld(Target, true, true, bFeeding, false);
		Tools->Tick(Dt);
		Board->Tick(Dt);
		if (Frame == 20)
		{
			TestTrue(TEXT("Wire visible during feed"), Wire->IsVisible());
			const FVector End = Wire->GetComponentLocation() - Wire->GetUpVector() * 2.1;
			TestTrue(TEXT("Wire contacts tip at joint"), FVector::Dist(End, Target) < 0.07);
			Board->GetPadSolderState(Via, State, Ref, Pin);
			TestTrue(TEXT("Solder builds progressively"), State.SolderAmount > Residual && State.SolderAmount < 1.0f);
			TestTrue(TEXT("Fresh solder is liquid"), State.IsMolten(Board->GetSolderLiquidusC()));
		}
	}
	TestFalse(TEXT("Wire stops on full joint"), Wire->IsVisible());
	Board->GetPadSolderState(Via, State, Ref, Pin);
	TestEqual(TEXT("Solder capped"), State.SolderAmount, FPadSolderState::MaxSolderAmount);
	const float Flux = State.FluxAmount;
	TestFalse(TEXT("Full joint rejects more wire"), Board->FeedSolderToHotPad(Via, 350, Dt));
	Board->GetPadSolderState(Via, State, Ref, Pin);
	TestEqual(TEXT("Full joint gains no extra flux"), State.FluxAmount, Flux);
	for (int32 Frame = 0; Frame < 240; ++Frame) Board->Tick(0.1f);
	Board->GetPadSolderState(Via, State, Ref, Pin);
	TestEqual(TEXT("Fresh solder solidifies"), State.MeltFraction, 0.0f);
	TestFalse(TEXT("Refilled via stays filled"), State.IsCleared());
	return true;
}

#endif
