#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Camera/WorkbenchCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "Workbench/WorkbenchBenchActor.h"
#include "Components/InstancedStaticMeshComponent.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkbenchWorkspaceTest, "CircuitScraper.Workbench.Workspaces",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWorkbenchWorkspaceTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Room = World->SpawnActor<AWorkbenchBenchActor>();
	auto* PC = World->SpawnActor<AWorkbenchPlayerController>();
	if (!TestNotNull(TEXT("Room"), Room) || !TestNotNull(TEXT("Controller"), PC)) return false;
	auto Part = [Room](const TCHAR* Name)
	{
		return Cast<UStaticMeshComponent>(Room->GetDefaultSubobjectByName(Name));
	};
	auto* Winter = Part(TEXT("LvivPanorama"));
	auto* Night = Part(TEXT("TokyoPanorama"));
	auto* Screen = Part(TEXT("NervConsoleScreen"));
	auto* Computer = Part(TEXT("PCScreen"));
	auto* Desk = Part(TEXT("PCDesktop"));
	auto* Wardrobe = Part(TEXT("Wardrobe"));
	auto* Door = Part(TEXT("HallDoor"));
	auto* Heater = Part(TEXT("HeatingRiser"));
	auto* DeskChair = Part(TEXT("DeskChairSeat"));
	auto* PCChair = Part(TEXT("PCChairSeatShell"));
	auto* Mat = Part(TEXT("ESDMatBase"));
	if (!TestNotNull(TEXT("Apartment window"), Winter) || !TestNotNull(TEXT("Lab window"), Night) ||
		!TestNotNull(TEXT("PC screen"), Computer) || !TestNotNull(TEXT("PC desk"), Desk) ||
		!TestNotNull(TEXT("Wardrobe"), Wardrobe) || !TestNotNull(TEXT("Hall door"), Door) ||
		!TestNotNull(TEXT("Heating riser"), Heater) || !TestNotNull(TEXT("Desk chair"), DeskChair) ||
		!TestNotNull(TEXT("PC chair"), PCChair) || !TestNotNull(TEXT("Console"), Screen) ||
		!TestNotNull(TEXT("Work mat"), Mat)) return false;
	TestTrue(TEXT("Computer is right of the repair mat"), Computer->GetComponentLocation().X > Mat->GetComponentLocation().X);
	TestTrue(TEXT("Heater is in the back right"), Heater->GetComponentLocation().X > Mat->GetComponentLocation().X
		&& Heater->GetComponentLocation().Y > Desk->GetComponentLocation().Y);
	TestTrue(TEXT("Wardrobe is next to the hall door"),
		FMath::Abs(Wardrobe->GetComponentLocation().Y - Door->GetComponentLocation().Y) < 30.0
		&& FMath::Abs(Wardrobe->GetComponentLocation().X - Door->GetComponentLocation().X) < 120.0);
	TestNull(TEXT("Window has no curtain rail"), Part(TEXT("CurtainRail")));
	TestTrue(TEXT("Starts in Lviv"), PC->GetWorkbench() == Room && Room->GetWorkspace() == EWorkbenchWorkspace::Lviv);
	PC->SetSceneBrightness(0.45f);
	for (auto Workspace : {EWorkbenchWorkspace::Tokyo, EWorkbenchWorkspace::Lviv})
	{
		Room->SetWorkspace(Workspace);
		const bool bLviv = Workspace == EWorkbenchWorkspace::Lviv;
		TestTrue(TEXT("Only selected room visible"), Winter->IsVisible() == bLviv && Night->IsVisible() != bLviv
			&& Screen->IsVisible() != bLviv && Mat->IsVisible());
		TestTrue(TEXT("Only active glass blocks movement"), Winter->IsCollisionEnabled() == bLviv &&
			Night->IsCollisionEnabled() != bLviv && !Screen->IsCollisionEnabled());
		TestTrue(TEXT("Computer belongs to apartment"), Computer->IsVisible() == bLviv && Desk->IsCollisionEnabled() == bLviv);
		TestTrue(TEXT("Chairs belong to apartment"), DeskChair->IsVisible() == bLviv && DeskChair->IsCollisionEnabled() == bLviv
			&& PCChair->IsVisible() == bLviv && PCChair->IsCollisionEnabled() == bLviv);
		TestEqual(TEXT("Retains brightness"), PC->GetSceneBrightness(), 0.45f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkbenchWalkTest, "CircuitScraper.Workbench.Walk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWorkbenchWalkTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Room = World->SpawnActor<AWorkbenchBenchActor>();
	auto* Board = World->SpawnActor<AMotherboardActor>();
	if (!TestNotNull(TEXT("Board"), Board)) return false;
	Board->DispatchBeginPlay();
	auto* Pawn = World->SpawnActor<AWorkbenchCameraPawn>();
	if (!TestNotNull(TEXT("Room"), Room) || !TestNotNull(TEXT("Pawn"), Pawn)) return false;
	Pawn->DispatchBeginPlay();
	Pawn->FocusOnPoint(FVector(8, -5, 0), 18.0f);
	Pawn->Tick(0.2f);
	const FVector Focus = Pawn->GetActorLocation();
	auto* Lens = Pawn->FindComponentByClass<UCameraComponent>();
	if (!TestNotNull(TEXT("Camera"), Lens)) return false;

	Pawn->SetRoomOverviewView();
	const FVector ApartmentStart = Pawn->GetActorLocation();
	Pawn->AddOrbitDelta(0, 180);
	Pawn->Tick(0.016f);
	TestTrue(TEXT("Look up without orbiting"), Pawn->GetCurrentPitch() > 88 &&
		Pawn->GetActorLocation().Equals(ApartmentStart) && Pawn->GetCurrentArmLength() == 0);
	TestTrue(TEXT("Wide field of view"), Lens->FieldOfView > 75);
	auto Step = [Pawn, Board](float Right, float Forward, float Distance)
	{
		Pawn->Walk(FVector2D(Right, Forward), Distance / 150.0f, Board);
		Pawn->Tick(0.016f);
	};
	Step(-1, 0, 150);
	TestTrue(TEXT("Wardrobe next to door blocks walking"), FMath::IsNearlyEqual(Pawn->GetActorLocation().X, 52.0, 4.0));
	Step(1, 0, 260);
	TestTrue(TEXT("Heater stops player before the back right wall"),
		FMath::IsNearlyEqual(Pawn->GetActorLocation().X, 244.0, 4.0));
	Step(-1, 0, 120);
	Step(0, 1, 300);
	TestTrue(TEXT("Window accessible down the aisle between desk and PC"),
		FMath::IsNearlyEqual(Pawn->GetActorLocation().Y, -41.0, 3.0));
	Step(0, -1, 50);
	Step(1, 0, 150);
	TestTrue(TEXT("PC chair and desk block walking toward right wall"),
		Pawn->GetActorLocation().X < 210.0);
	Step(-1, 0, 200);
	TestTrue(TEXT("Repair desk and chair block walking left"),
		Pawn->GetActorLocation().X > 0.0);

	Room->SetWorkspace(EWorkbenchWorkspace::Tokyo);
	Pawn->Tick(0.016f);
	const FVector Start = Pawn->GetActorLocation();
	TestTrue(TEXT("Switching while walking returns to the lab aisle"), Start.Equals(FVector(0,132,87)));
	for (float Side : {-1.0f, 1.0f})
	{
		Pawn->SetRoomOverviewView();
		Step(Side, 0, 115);
		Step(0, 1, 240);
		Step(-Side, 0, 115);
		Step(0, 1, 100);
		const FVector AtGlass = Pawn->GetActorLocation();
		TestTrue(TEXT("Reach centre of window and stop inside"), FMath::Abs(AtGlass.X) < 1 &&
			AtGlass.Y < -125 && AtGlass.Y > -150 && AtGlass.Z == Start.Z);
		Step(-Side, 0, 115);
		Step(0, -1, Start.Y - AtGlass.Y);
		Step(Side, 0, 115);
		TestTrue(TEXT("Complete a circuit around the desk"), Pawn->GetActorLocation().Equals(Start, 1.0));
	}

	Room->SetWorkspace(EWorkbenchWorkspace::Lviv);
	Pawn->Tick(0.016f);
	TestTrue(TEXT("Restore the apartment aisle"), Pawn->GetActorLocation().Equals(ApartmentStart));
	Pawn->ReturnToBench();
	TestTrue(TEXT("Restore macro focus and zoom"), !Pawn->IsWalking() && Pawn->GetActorLocation().Equals(Focus)
		&& Pawn->GetCurrentArmLength() == 18.0f && Lens->FieldOfView == 45.0f);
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
	for (const auto* Context : {PC->WorkbenchMappingContext.Get(), PC->WalkMappingContext.Get()})
	{
		TestTrue(TEXT("Settings available at bench and while walking"),
			Context->GetMappings().ContainsByPredicate([PC](const FEnhancedActionKeyMapping& Binding)
			{
				return Binding.Key == EKeys::O && Binding.Action == PC->IA_Settings;
			}));
	}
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThroughHoleBarrelAndLeadTest, "CircuitScraper.Workbench.ThroughHoleBarrelAndLead",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThroughHoleBarrelAndLeadTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };

	AMotherboardActor* PlacedBoard = World->SpawnActor<AMotherboardActor>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Placed board"), PlacedBoard)) return false;

	AMotherboardActor* Board = DuplicateObject<AMotherboardActor>(PlacedBoard, PlacedBoard->GetOuter(), TEXT("PlayBoard_THT"));
	if (!TestNotNull(TEXT("Duplicated board"), Board)) return false;
	Board->RegisterAllComponents();
	Board->DispatchBeginPlay();

	auto* CircleISM = Cast<UInstancedStaticMeshComponent>(Board->GetDefaultSubobjectByName(TEXT("THTPadCircleISM")));
	auto* RectISM = Cast<UInstancedStaticMeshComponent>(Board->GetDefaultSubobjectByName(TEXT("THTPadRectISM")));
	auto* LeadISM = Cast<UInstancedStaticMeshComponent>(Board->GetDefaultSubobjectByName(TEXT("THTComponentLeadISM")));
	if (!TestNotNull(TEXT("THTPadCircleISM"), CircleISM) ||
		!TestNotNull(TEXT("THTPadRectISM"), RectISM) ||
		!TestNotNull(TEXT("THTComponentLeadISM"), LeadISM))
	{
		return false;
	}
	TestEqual(TEXT("Circle pad ISM has no collision"), CircleISM->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestEqual(TEXT("Rect pad ISM has no collision"), RectISM->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestEqual(TEXT("Lead ISM has no collision"), LeadISM->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestTrue(TEXT("Circle pad ISM populated"), CircleISM->GetInstanceCount() > 0);
	TestTrue(TEXT("Rect pad ISM populated"), RectISM->GetInstanceCount() > 0);
	TestTrue(TEXT("Lead ISM populated"), LeadISM->GetInstanceCount() > 0);

	constexpr float Dt = 1.0f / 60.0f;
	FVector C14P1, C14P2, P1P1;
	if (!TestTrue(TEXT("C14.1 exists"), Board->GetPadWorldLocation(TEXT("C14.1"), C14P1)) ||
		!TestTrue(TEXT("C14.2 exists"), Board->GetPadWorldLocation(TEXT("C14.2"), C14P2)) ||
		!TestTrue(TEXT("P1.1 exists"), Board->GetPadWorldLocation(TEXT("P1.1"), P1P1)))
	{
		return false;
	}
	const int32 PadC14_1 = Board->FindNearestPadIndexAtWorld(C14P1, 0.01f);
	const int32 PadC14_2 = Board->FindNearestPadIndexAtWorld(C14P2, 0.01f);
	const int32 PadP1_1 = Board->FindNearestPadIndexAtWorld(P1P1, 0.01f, TEXT("P1"), false);
	const FVector Via1World = Board->GetActorTransform().TransformPosition(FVector(3.6749f, -6.4375f, Board->GetVisibleSurfaceWorldZ()));
	const int32 PadVia1 = Board->FindNearestPadIndexAtWorld(Via1World, 0.02f);
	if (!TestTrue(TEXT("Valid pad indices"), PadC14_1 != INDEX_NONE && PadC14_2 != INDEX_NONE && PadP1_1 != INDEX_NONE && PadVia1 != INDEX_NONE))
	{
		return false;
	}

	TestTrue(TEXT("C14.1 is through-hole"), Board->IsPadThroughHole(PadC14_1));
	TestTrue(TEXT("C14.2 is through-hole"), Board->IsPadThroughHole(PadC14_2));
	TestTrue(TEXT("C14.1 drill radius ~0.05 cm"), FMath::IsNearlyEqual(Board->GetPadDrillRadiusCm(PadC14_1), 0.05f, 0.005f));
	TestTrue(TEXT("C14.1 has lead initially"), Board->IsPadLeadPresent(PadC14_1));
	TestTrue(TEXT("VIA1 is through-hole"), Board->IsPadThroughHole(PadVia1));
	TestTrue(TEXT("VIA1 drill radius ~0.025 cm"), FMath::IsNearlyEqual(Board->GetPadDrillRadiusCm(PadVia1), 0.025f, 0.005f));
	TestFalse(TEXT("VIA1 has no component lead"), Board->IsPadLeadPresent(PadVia1));
	TestFalse(TEXT("P1.1 is SMD (not through-hole)"), Board->IsPadThroughHole(PadP1_1));

	float SolderAmt = 0.0f, HasLead = 0.0f;
	bool bLeadVisible = false;
	TestTrue(TEXT("Initial C14.1 metrics"), Board->GetPadVisualMetrics(PadC14_1, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("C14.1 starts filled with visible lead"), FMath::IsNearlyEqual(SolderAmt, 1.0f, 0.01f) && HasLead == 1.0f && bLeadVisible);
	TestTrue(TEXT("Initial VIA1 metrics"), Board->GetPadVisualMetrics(PadVia1, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("VIA1 has no lead instance"), HasLead == 0.0f && !bLeadVisible);

	// Heat and pump-clear C14.1 while leaving C14.2 intact.
	FName Ref;
	int32 Heated = INDEX_NONE;
	for (int32 Frame = 0; Frame < 150; ++Frame)
	{
		Board->ApplySolderingIronHeat(C14P1, 350.0f, Dt, Ref, Heated);
		Board->Tick(Dt);
	}
	FString Feedback;
	TestTrue(TEXT("Pump clears C14.1"), Board->TriggerDesolderPump(C14P1, Ref, Feedback));
	TestTrue(TEXT("Cleared C14.1 metrics"), Board->GetPadVisualMetrics(PadC14_1, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("Cleared C14.1 exposes barrel while keeping separate lead"), SolderAmt <= 0.12f && HasLead == 1.0f && bLeadVisible);
	TestTrue(TEXT("Intact C14.2 metrics"), Board->GetPadVisualMetrics(PadC14_2, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("C14.2 stays intact"), FMath::IsNearlyEqual(SolderAmt, 1.0f, 0.01f) && HasLead == 1.0f && bLeadVisible);

	// Clear C14.2 and extract C14 -> holes are now empty (no lead).
	for (int32 Frame = 0; Frame < 150; ++Frame)
	{
		Board->ApplySolderingIronHeat(C14P2, 350.0f, Dt, Ref, Heated);
		Board->Tick(Dt);
	}
	TestTrue(TEXT("Pump clears C14.2"), Board->TriggerDesolderPump(C14P2, Ref, Feedback));
	TestTrue(TEXT("Extract C14"), Board->TryExtractComponent(TEXT("C14"), false, Feedback));
	TestFalse(TEXT("Empty C14.1 has no lead"), Board->IsPadLeadPresent(PadC14_1));
	TestFalse(TEXT("Empty C14.2 has no lead"), Board->IsPadLeadPresent(PadC14_2));
	TestTrue(TEXT("Empty C14.1 metrics"), Board->GetPadVisualMetrics(PadC14_1, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("Empty C14.1 hides lead instance"), SolderAmt <= 0.12f && HasLead == 0.0f && !bLeadVisible);

	// Reinstall, clear, grab/lift/release onto dry pads -> leads reappear inside cleared holes.
	TestTrue(TEXT("Reinstall C14"), Board->ReinstallRemovedComponent(TEXT("C14")));
	for (const FVector& Pos : {C14P1, C14P2})
	{
		for (int32 Frame = 0; Frame < 150; ++Frame)
		{
			Board->ApplySolderingIronHeat(Pos, 350.0f, Dt, Ref, Heated);
			Board->Tick(Dt);
		}
		TestTrue(TEXT("Clear pad for dry re-seat"), Board->TriggerDesolderPump(Pos, Ref, Feedback));
	}
	TestTrue(TEXT("Grab cleared C14"), Board->BeginTweezerGrab(C14P1, false, Feedback));
	for (int32 Frame = 0; Frame < 20; ++Frame) Board->UpdateTweezerGrab(C14P1, true, false, Dt, Feedback);
	TestTrue(TEXT("Carrying C14"), Board->IsHoldingComponentWithTweezers());
	TestFalse(TEXT("While carried, lead is absent from pad"), Board->IsPadLeadPresent(PadC14_1));
	Board->ReleaseTweezerGrab(C14P1, Feedback);
	TestTrue(TEXT("Reseated C14 awaiting solder"), Board->GetComponentDesolderSummary(TEXT("C14")).bAwaitingSolder);
	TestTrue(TEXT("Dry reseated C14.1 shows lead again"), Board->IsPadLeadPresent(PadC14_1));
	TestTrue(TEXT("Dry reseated C14.1 metrics"), Board->GetPadVisualMetrics(PadC14_1, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("Cleared hole with reseated lead differs from empty"), SolderAmt <= 0.12f && HasLead == 1.0f && bLeadVisible);

	// Refill C14, cool completely, flip board -> solder & leads remain visible.
	for (const FVector& Pos : {C14P1, C14P2})
	{
		for (int32 Frame = 0; Frame < 130; ++Frame)
		{
			Board->ApplySolderWireFeed(Pos, 350.0f, Dt, Ref, Heated);
			Board->Tick(Dt);
		}
	}
	for (int32 Frame = 0; Frame < 240; ++Frame) Board->Tick(0.1f);
	Board->SetBoardFlipped(true, true);
	FPadSolderState C14State;
	FName OutRef, OutPin;
	Board->GetPadSolderState(PadC14_1, C14State, OutRef, OutPin);
	TestTrue(TEXT("Refilled C14.1 cooled solid"), C14State.MeltFraction == 0.0f && C14State.SolderAmount > 0.9f);
	TestTrue(TEXT("Flipped refilled C14.1 metrics"), Board->GetPadVisualMetrics(PadC14_1, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("Flipped C14.1 retains solder and lead"), SolderAmt > 0.9f && HasLead == 1.0f && bLeadVisible);

	// Verify ASUS board (THT solid cap PC14, SMD PU1.2, and ENIG via).
	TestTrue(TEXT("Switch to ASUS"), Board->SwitchMotherboard(EMotherboardProfile::ASUS_ROG_Z790));
	FVector PC14P1, PC14P2, PU1P2;
	if (!TestTrue(TEXT("PC14.1 exists"), Board->GetPadWorldLocation(TEXT("PC14.1"), PC14P1)) ||
		!TestTrue(TEXT("PC14.2 exists"), Board->GetPadWorldLocation(TEXT("PC14.2"), PC14P2)) ||
		!TestTrue(TEXT("PU1.2 exists"), Board->GetPadWorldLocation(TEXT("PU1.2"), PU1P2)))
	{
		return false;
	}
	const int32 PadPC14_1 = Board->FindNearestPadIndexAtWorld(PC14P1, 0.01f);
	const int32 PadPC14_2 = Board->FindNearestPadIndexAtWorld(PC14P2, 0.01f);
	const int32 PadPU1_2 = Board->FindNearestPadIndexAtWorld(PU1P2, 0.01f);
	const FVector AsusVia1W = Board->GetActorTransform().TransformPosition(FVector(-12.6635f, -10.1294f, Board->GetVisibleSurfaceWorldZ()));
	const int32 PadAsusVia1 = Board->FindNearestPadIndexAtWorld(AsusVia1W, 0.02f);
	TestTrue(TEXT("ASUS PC14.1 is through-hole"), Board->IsPadThroughHole(PadPC14_1));
	TestFalse(TEXT("ASUS PU1.2 is SMD"), Board->IsPadThroughHole(PadPU1_2));
	TestTrue(TEXT("ASUS VIA1 is through-hole without lead"), Board->IsPadThroughHole(PadAsusVia1) && !Board->IsPadLeadPresent(PadAsusVia1));

	for (const FVector& Pos : {PC14P1, PC14P2})
	{
		for (int32 Frame = 0; Frame < 180; ++Frame)
		{
			Board->ApplySolderingIronHeat(Pos, 370.0f, Dt, Ref, Heated);
			Board->Tick(Dt);
		}
		TestTrue(TEXT("Pump clears ASUS PC14 pad"), Board->TriggerDesolderPump(Pos, Ref, Feedback));
	}
	TestTrue(TEXT("Cleared ASUS PC14.1 keeps lead"), Board->IsPadLeadPresent(PadPC14_1));
	TestTrue(TEXT("Extract ASUS PC14"), Board->TryExtractComponent(TEXT("PC14"), false, Feedback));
	TestTrue(TEXT("Empty ASUS PC14.1 metrics"), Board->GetPadVisualMetrics(PadPC14_1, SolderAmt, HasLead, bLeadVisible));
	TestTrue(TEXT("Empty ASUS PC14.1 hides lead"), SolderAmt <= 0.12f && HasLead == 0.0f && !bLeadVisible);
	return true;
}

#endif
