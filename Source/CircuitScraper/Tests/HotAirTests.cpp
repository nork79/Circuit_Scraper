#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ScopeExit.h"
#include "Motherboard/MotherboardActor.h"
#include "Tools/DesolderToolsActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotAirTargetTest, "CircuitScraper.HotAir.Target",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotAirTargetTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };

	AMotherboardActor* PlacedBoard = World->SpawnActor<AMotherboardActor>(FVector(5, 3, 1), FRotator::ZeroRotator);
	ADesolderToolsActor* Tools = World->SpawnActor<ADesolderToolsActor>();
	if (!TestNotNull(TEXT("Placed board"), PlacedBoard) || !TestNotNull(TEXT("Tools"), Tools)) return false;
	PlacedBoard->MeshNESPCB = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/NES/SM_NES_PCB.SM_NES_PCB"));

	// Like Play in Editor, start from a copy of an already constructed actor.
	// Switching the board first would silently repair missing startup data.
	AMotherboardActor* Board = DuplicateObject<AMotherboardActor>(PlacedBoard, PlacedBoard->GetOuter(), TEXT("PlayBoard"));
	if (!TestNotNull(TEXT("Duplicated board"), Board)) return false;
	Board->RegisterAllComponents();
	Board->DispatchBeginPlay();
	TestEqual(TEXT("Component lookup survives play startup"), Board->GetInteractiveComponentCount(), 99);
	FVector FirstJoint;
	if (!TestTrue(TEXT("U5 pin 1 exists at startup"), Board->GetPadWorldLocation(TEXT("U5.1"), FirstJoint))) return false;
	TestTrue(TEXT("U5 pin 1 matches board layout"), FirstJoint.Equals(Board->GetActorTransform().TransformPosition(FVector(-0.4594, 0.5469, 0.35)), 0.001));
	Tools->SetActiveToolMode(EWorkbenchToolMode::HotAir);
	USceneComponent* Nozzle = FindObject<USceneComponent>(Tools, TEXT("HotAirRoot"));
	USceneComponent* Ring = FindObject<USceneComponent>(Tools, TEXT("HotAir_FootprintRing"));
	if (!TestNotNull(TEXT("Nozzle"), Nozzle) || !TestNotNull(TEXT("Ring"), Ring)) return false;

	constexpr float Step = 1.0f / 60.0f;
	TestEqual(TEXT("8 mm nozzle radius (cm)"), Tools->GetHotAirNozzleRadiusCm(), 0.4f);
	Tools->CycleHeatPreset();
	TestEqual(TEXT("12 mm nozzle radius (cm)"), Tools->GetHotAirNozzleRadiusCm(), 0.6f);
	Tools->CycleHeatPreset();
	TestEqual(TEXT("4 mm nozzle radius (cm)"), Tools->GetHotAirNozzleRadiusCm(), 0.2f);
	Tools->CycleHeatPreset();
	const float Radius = Tools->GetHotAirNozzleRadiusCm();

	for (EMotherboardProfile Profile : {EMotherboardProfile::NES_CPU_07, EMotherboardProfile::ASUS_ROG_Z790})
	{
		if (Board->GetActiveBoardProfile() != Profile) Board->SwitchMotherboard(Profile);
		const bool bNES = Profile == EMotherboardProfile::NES_CPU_07;
		for (bool bFlipped : {false, true})
		{
			AddInfo(FString::Printf(TEXT("%s %s"), bNES ? TEXT("NES") : TEXT("ASUS"), bFlipped ? TEXT("bottom") : TEXT("top")));
			Board->SetBoardFlipped(bFlipped, true);
			Board->ResetAllDesolderStates();
			FVector Target;
			if (!TestTrue(TEXT("Target joint"), Board->GetPadWorldLocation(bNES ? TEXT("U5.1") : TEXT("PU1.2"), Target))) return false;
			const int32 Pad = Board->FindNearestPadIndexAtWorld(Target, 0.01f);
			Tools->SetTargetWorld(Target, true, true, false, false);
			Tools->Tick(Step);
			const FVector Axis = Nozzle->GetUpVector();
			const FVector Tip = Nozzle->GetComponentLocation();
			const FVector Impact = Tip + Axis * ((Target.Z - Tip.Z) / Axis.Z);
			TestTrue(TEXT("Gun points to current joint immediately"), Impact.Equals(Target, 0.001));
			TestTrue(TEXT("Ring centered on joint"), FVector::Dist2D(Ring->GetComponentLocation(), Target) < 0.001);
			TestTrue(TEXT("Ring matches footprint"), FMath::IsNearlyEqual(Ring->GetComponentScale().X * 50.0, double(Radius), 0.001));

			FName Primary, Ref, Pin;
			for (int32 Frame = 0; Frame < 120; ++Frame)
			{
				Board->ApplyHotAirHeat(Target, Tools->GetHotAirTargetTempC(), Radius, Step, Primary);
				Board->Tick(Step);
			}
			FPadSolderState State;
			if (!TestTrue(TEXT("Pad state"), Board->GetPadSolderState(Pad, State, Ref, Pin))) return false;
			TestEqual(TEXT("Primary heated component"), Primary, Ref);
			TestTrue(TEXT("Target joint melts"), State.IsMolten(Board->GetSolderLiquidusC()));
			Board->SetReworkOverlayTarget(NAME_None, true, Pad);
			TArray<UStaticMeshComponent*> Meshes;
			Board->GetComponents(Meshes);
			bool bVisibleMelt = false;
			for (UStaticMeshComponent* Part : Meshes)
			{
				if (!Part->IsVisible() || !Part->GetName().StartsWith(TEXT("PadOverlay_"))) continue;
				const double Dist = FVector::Dist2D(Part->GetComponentLocation(), Target);
				if (UMaterialInstanceDynamic* Mat = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
				{
					const float Melt = Mat->K2_GetScalarParameterValue(TEXT("MeltFraction"));
					if (Dist < 0.001 && Melt >= 0.78f) bVisibleMelt = true;
					TestTrue(TEXT("Only pads in the ring show solder"), Dist <= Radius);
				}
			}
			TestTrue(TEXT("Molten solder visible at target"), bVisibleMelt);

			FString Feedback;
			TestTrue(TEXT("Pump clears the joint heated by hot air"), Board->TriggerDesolderPump(Target, Primary, Feedback));
			Board->GetPadSolderState(Pad, State, Ref, Pin);
			TestTrue(TEXT("Cleared pad state"), State.IsCleared());
			TestTrue(TEXT("Cleared pad material stops showing molten solder"), Meshes.ContainsByPredicate([&](UStaticMeshComponent* Part)
			{
				if (!Part->IsVisible() || !Part->GetName().StartsWith(TEXT("PadOverlay_")) ||
					FVector::Dist2D(Part->GetComponentLocation(), Target) >= 0.001) return false;
				UMaterialInstanceDynamic* Mat = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
				return Mat && Mat->K2_GetScalarParameterValue(TEXT("MeltFraction")) == 0.0f &&
					Mat->K2_GetScalarParameterValue(TEXT("SolderAmount")) == 0.0f;
			}));

			if (bNES)
			{
				// The two rows of connector fingers share XY but have independent solder states.
				FVector Finger;
				if (!TestTrue(TEXT("Connector"), Board->GetPadWorldLocation(TEXT("P1.1"), Finger))) return false;
				Board->ApplyHotAirHeat(Finger, 380.0f, Radius, Step, Primary);
				Board->ApplyFluxAtWorld(Finger, AMotherboardActor::FluxRadiusCm, Primary);
				int32 IronPad;
				Board->ApplySolderingIronHeat(Finger, 350.0f, Step, Primary, IronPad);
				bool bAbsorbing;
				Board->ApplyDesolderWick(Finger, 350.0f, Step, Primary, bAbsorbing);
				Board->SetBoardFlipped(!bFlipped, true);
				Board->GetPadWorldLocation(TEXT("P1.1"), Finger);
				const int32 BackPad = Board->FindNearestPadIndexAtWorld(Finger, 0.01f);
				Board->SetBoardFlipped(bFlipped, true);
				if (!TestTrue(TEXT("Opposite contact"), Board->GetPadSolderState(BackPad, State, Ref, Pin))) return false;
				TestEqual(TEXT("Opposite contact stays cold"), State.TemperatureC, 25.0f);
				TestEqual(TEXT("Opposite contact stays dry"), State.FluxAmount, 0.0f);

				// Fill the overlay pool with warm joints earlier in board order.
				Board->ApplyHotAirHeat(Target, 150.0f, 40.0f, 0.2f, Primary);
				Board->SetReworkOverlayTarget(NAME_None, true, Pad);
				TestTrue(TEXT("Aimed joint remains visible with a full pool"), Meshes.ContainsByPredicate([&](UStaticMeshComponent* Part)
				{
					return Part->IsVisible() && Part->GetName().StartsWith(TEXT("PadOverlay_"))
						&& FVector::Dist2D(Part->GetComponentLocation(), Target) < 0.001;
				}));
			}
		}
	}
	return true;
}

#endif
