// Copyright Epic Games, Inc. All Rights Reserved.

#include "Workbench/WorkbenchBenchActor.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/RectLight.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AWorkbenchBenchActor::AWorkbenchBenchActor()
{
	PrimaryActorTick.bCanEverTick = false;

	BenchRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BenchRoot"));
	BenchRoot->SetMobility(EComponentMobility::Static);
	SetRootComponent(BenchRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	CubeMesh = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
	CylinderMesh = CylinderFinder.Succeeded() ? CylinderFinder.Object : nullptr;
	FallbackBaseMaterial = BasicMatFinder.Succeeded() ? BasicMatFinder.Object : nullptr;

	// --- 1. Stealth Black Brushed Aluminum Bench (ESD mat top is exact Z = 0.0 cm) ---
	const float TableTopZ = -MatThicknessZ;
	const float TableCenterZ = TableTopZ - (TableThicknessZ * 0.5f);
	const float TableBottomZ = TableTopZ - TableThicknessZ;

	BenchSurfaceParts.Add(CreatePartMesh(TEXT("Tabletop"), CubeMesh, FVector(0.0f, 0.0f, TableCenterZ), FVector(TableWidthX, TableDepthY, TableThicknessZ)));

	ChassisDarkParts.Add(CreatePartMesh(TEXT("EdgeRailFront"), CubeMesh, FVector(0.0f, TableDepthY * 0.5f + 0.8f, TableCenterZ), FVector(TableWidthX + 3.2f, 1.6f, TableThicknessZ + 0.7f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("EdgeRailBack"), CubeMesh, FVector(0.0f, -(TableDepthY * 0.5f + 0.8f), TableCenterZ), FVector(TableWidthX + 3.2f, 1.6f, TableThicknessZ + 0.7f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("EdgeRailLeft"), CubeMesh, FVector(-(TableWidthX * 0.5f + 0.8f), 0.0f, TableCenterZ), FVector(1.6f, TableDepthY, TableThicknessZ + 0.7f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("EdgeRailRight"), CubeMesh, FVector((TableWidthX * 0.5f + 0.8f), 0.0f, TableCenterZ), FVector(1.6f, TableDepthY, TableThicknessZ + 0.7f)));

	// The three desk stripes belong to Tokyo just like its wall trim.
	BuildingRoom = &TokyoParts;
	HazardParts.Add(CreatePartMesh(TEXT("HazardRearLip"), CubeMesh, FVector(0.0f, -43.2f, 0.25f), FVector(154.0f, 2.2f, 0.9f), FRotator::ZeroRotator, false));
	HazardParts.Add(CreatePartMesh(TEXT("HazardCheekLeft"), CubeMesh, FVector(-68.0f, 45.85f, TableCenterZ), FVector(22.0f, 0.3f, 2.0f), FRotator::ZeroRotator, false));
	HazardParts.Add(CreatePartMesh(TEXT("HazardCheekRight"), CubeMesh, FVector(68.0f, 45.85f, TableCenterZ), FVector(22.0f, 0.3f, 2.0f), FRotator::ZeroRotator, false));
	BuildingRoom = nullptr;

	const float BoltXs[] = { -75.0f, -40.0f, 0.0f, 40.0f, 75.0f };
	for (int32 i = 0; i < UE_ARRAY_COUNT(BoltXs); ++i)
	{
		MetalParts.Add(CreatePartMesh(*FString::Printf(TEXT("BoltBack_%d"), i), CylinderMesh, FVector(BoltXs[i], -42.5f, -0.18f), FVector(0.85f, 0.85f, 0.25f), FRotator::ZeroRotator, false, false));
		MetalParts.Add(CreatePartMesh(*FString::Printf(TEXT("BoltFront_%d"), i), CylinderMesh, FVector(BoltXs[i], 43.2f, -0.18f), FVector(0.85f, 0.85f, 0.25f), FRotator::ZeroRotator, false, false));
	}

	const float LegHeight = 68.0f;
	const float LegSize = 5.6f;
	const float LegCenterZ = TableBottomZ - (LegHeight * 0.5f);
	const float LegOffsetX = (TableWidthX * 0.5f) - 8.0f;
	const float LegOffsetY = (TableDepthY * 0.5f) - 8.0f;

	ChassisDarkParts.Add(CreatePartMesh(TEXT("FrameApronFront"), CubeMesh, FVector(0.0f, LegOffsetY, TableBottomZ - 2.6f), FVector(TableWidthX - 18.0f, 2.8f, 5.2f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("FrameApronBack"), CubeMesh, FVector(0.0f, -LegOffsetY, TableBottomZ - 2.6f), FVector(TableWidthX - 18.0f, 2.8f, 5.2f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("LegFrontLeft"), CubeMesh, FVector(-LegOffsetX, LegOffsetY, LegCenterZ), FVector(LegSize, LegSize, LegHeight)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("LegFrontRight"), CubeMesh, FVector(LegOffsetX, LegOffsetY, LegCenterZ), FVector(LegSize, LegSize, LegHeight)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("LegBackLeft"), CubeMesh, FVector(-LegOffsetX, -LegOffsetY, LegCenterZ), FVector(LegSize, LegSize, LegHeight)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("LegBackRight"), CubeMesh, FVector(LegOffsetX, -LegOffsetY, LegCenterZ), FVector(LegSize, LegSize, LegHeight)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("CrossbarBack"), CubeMesh, FVector(0.0f, -LegOffsetY, -46.0f), FVector(TableWidthX - 18.0f, 3.2f, 3.2f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("PowerStripBody"), CubeMesh, FVector(34.0f, -34.0f, TableBottomZ - 3.0f), FVector(32.0f, 5.5f, 3.2f)));
	AmberParts.Add(CreatePartMesh(TEXT("PowerStripSwitch"), CubeMesh, FVector(21.0f, -31.1f, TableBottomZ - 3.0f), FVector(2.2f, 0.4f, 1.2f), FRotator::ZeroRotator, false, false));

	// --- 2. Stealth ESD Anti-Static Mat (exact Z = 0.0 cm top surface) ---
	ESDMatParts.Add(CreatePartMesh(TEXT("ESDMatBase"), CubeMesh, FVector(0.0f, 0.0f, -MatThicknessZ * 0.5f), FVector(MatWidthX, MatDepthY, MatThicknessZ)));

	const float LipWidth = 0.6f;
	const float LipHeight = 0.35f;
	const float LipCenterZ = LipHeight * 0.5f;
	const float HalfX = MatWidthX * 0.5f;
	const float HalfY = MatDepthY * 0.5f;

	ESDTrimParts.Add(CreatePartMesh(TEXT("ESDMatLipBack"), CubeMesh, FVector(0.0f, -(HalfY - LipWidth * 0.5f), LipCenterZ), FVector(MatWidthX, LipWidth, LipHeight)));
	ESDTrimParts.Add(CreatePartMesh(TEXT("ESDMatLipFront"), CubeMesh, FVector(0.0f, (HalfY - LipWidth * 0.5f), LipCenterZ), FVector(MatWidthX, LipWidth, LipHeight)));
	ESDTrimParts.Add(CreatePartMesh(TEXT("ESDMatLipLeft"), CubeMesh, FVector(-(HalfX - LipWidth * 0.5f), 0.0f, LipCenterZ), FVector(LipWidth, MatDepthY - (LipWidth * 2.0f), LipHeight)));
	ESDTrimParts.Add(CreatePartMesh(TEXT("ESDMatLipRight"), CubeMesh, FVector((HalfX - LipWidth * 0.5f), 0.0f, LipCenterZ), FVector(LipWidth, MatDepthY - (LipWidth * 2.0f), LipHeight)));

	const float RibHeight = 0.32f;
	const float RibCenterZ = RibHeight * 0.5f;
	const float RibThick = 0.45f;
	const float BackTrayStartX = -29.4f;
	const float BackTrayEndX = 20.0f;
	const float BackTraySpanX = BackTrayEndX - BackTrayStartX;
	const float BackTrayCenterX = (BackTrayStartX + BackTrayEndX) * 0.5f;
	const float BackTrayFrontY = -14.5f;
	const float BackTrayInnerYMin = -19.4f;
	const float BackTrayDepthY = BackTrayFrontY - BackTrayInnerYMin;
	const float BackTrayCenterY = (BackTrayFrontY + BackTrayInnerYMin) * 0.5f;

	ESDTrimParts.Add(CreatePartMesh(TEXT("TrayBackStripDivider"), CubeMesh, FVector(BackTrayCenterX, BackTrayFrontY, RibCenterZ), FVector(BackTraySpanX, RibThick, RibHeight)));
	for (int32 i = 0; i < 6; ++i)
	{
		const float Alpha = static_cast<float>(i) / 5.0f;
		const float DividerX = FMath::Lerp(BackTrayStartX, BackTrayEndX, Alpha);
		ESDTrimParts.Add(CreatePartMesh(*FString::Printf(TEXT("TrayBackRib_%d"), i), CubeMesh, FVector(DividerX, BackTrayCenterY, RibCenterZ), FVector(RibThick, BackTrayDepthY, RibHeight)));
	}

	const float LeftStripX = -24.5f;
	const float LeftBayCenterX = (-29.4f + LeftStripX) * 0.5f;
	const float LeftBaySpanX = LeftStripX - (-29.4f);
	ESDTrimParts.Add(CreatePartMesh(TEXT("TrayLeftStripDivider"), CubeMesh, FVector(LeftStripX, 2.45f, RibCenterZ), FVector(RibThick, 33.9f, RibHeight)));
	const float LeftRibYs[] = { -5.5f, 3.5f, 12.0f };
	for (int32 i = 0; i < UE_ARRAY_COUNT(LeftRibYs); ++i)
	{
		ESDTrimParts.Add(CreatePartMesh(*FString::Printf(TEXT("TrayLeftRib_%d"), i), CubeMesh, FVector(LeftBayCenterX, LeftRibYs[i], RibCenterZ), FVector(LeftBaySpanX, RibThick, RibHeight)));
	}

	MetalParts.Add(CreatePartMesh(TEXT("ESDGroundStud"), CylinderMesh, FVector(27.5f, -17.5f, 0.15f), FVector(1.8f, 1.8f, 0.3f)));
	MetalParts.Add(CreatePartMesh(TEXT("ESDGroundStudCap"), CylinderMesh, FVector(27.5f, -17.5f, 0.36f), FVector(1.1f, 1.1f, 0.16f)));
	CreateSegmentBetween(TEXT("GroundCord_0"), ChassisDarkParts, FVector(27.5f, -17.8f, 0.18f), FVector(29.2f, -26.0f, 0.10f), 0.36f);
	CreateSegmentBetween(TEXT("GroundCord_1"), ChassisDarkParts, FVector(29.2f, -26.0f, 0.10f), FVector(26.8f, -35.0f, 0.10f), 0.36f);
	CreateSegmentBetween(TEXT("GroundCord_2"), ChassisDarkParts, FVector(26.8f, -35.0f, 0.10f), FVector(27.5f, -43.5f, 0.10f), 0.36f);

	BuildingRoom = &TokyoParts;
	BuildTokyoRoom();
	BuildingRoom = &LvivParts;
	BuildLvivRoom();
	BuildingRoom = nullptr;
	SetWorkspace(ActiveWorkspace);
}

void AWorkbenchBenchActor::BuildTokyoRoom()
{
	// Centre the room around the mat, keeping the board and instruments at the origin.
	const float FloorZ = -73.0f;
	const float RoofZ = 185.0f;
	const float WallH = RoofZ - FloorZ;        // 258 cm
	const float WallMidZ = (FloorZ + RoofZ) * 0.5f; // 56 cm
	const float RoomMidY = 0.0f;
	const float RoomDepthY = 340.0f;
	const float RearY = -RoomDepthY * 0.5f;

	// Floor + recessed dark steel floor cable trough.
	BackdropParts.Add(CreatePartMesh(TEXT("LabFloor"), CubeMesh, FVector(0.0f, RoomMidY, FloorZ - 2.0f), FVector(410.0f, RoomDepthY + 10.0f, 4.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("FloorCableTrough"), CubeMesh, FVector(0.0f, -55.0f, FloorZ + 0.4f), FVector(160.0f, 16.0f, 0.8f), FRotator::ZeroRotator, false, false));
	HazardParts.Add(CreatePartMesh(TEXT("FloorTroughHazard"), CubeMesh, FVector(0.0f, -46.5f, FloorZ + 0.5f), FVector(160.0f, 1.8f, 0.6f), FRotator::ZeroRotator, false, false));

	// Picture window with a low sill and a clear central pane.
	const float SillZ = 0.0f;
	const float HeaderZ = 158.0f;
	const float WindowH = HeaderZ - SillZ;
	const float CentreZ = (SillZ + HeaderZ) * 0.5f;
	const float WindowW = 244.0f;
	const float PillarW = (400.0f - WindowW) * 0.5f;
	BackdropParts.Add(CreatePartMesh(TEXT("RearWallLower"), CubeMesh, FVector(0, RearY, (FloorZ + SillZ) / 2), FVector(410, 6, SillZ - FloorZ)));
	BackdropParts.Add(CreatePartMesh(TEXT("RearWallLintel"), CubeMesh, FVector(0, RearY, (HeaderZ + RoofZ) / 2), FVector(410, 6, RoofZ - HeaderZ)));
	for (int32 Side : {-1, 1})
	{
		BackdropParts.Add(CreatePartMesh(Side < 0 ? TEXT("RearPillarLeft") : TEXT("RearPillarRight"), CubeMesh,
			FVector(Side * (WindowW + PillarW) / 2, RearY, CentreZ), FVector(PillarW, 6, WindowH)));
		ChassisDarkParts.Add(CreatePartMesh(Side < 0 ? TEXT("WindowJambLeft") : TEXT("WindowJambRight"), CubeMesh,
			FVector(Side * WindowW / 2, RearY, CentreZ), FVector(4, 9, WindowH)));
		ChassisDarkParts.Add(CreatePartMesh(Side < 0 ? TEXT("WindowLeftDivider") : TEXT("WindowRightDivider"), CubeMesh,
			FVector(Side * 86, RearY, CentreZ), FVector(1.8, 5, WindowH)));

		// Soft city spill on the jambs and floor, falling off before the PCB.
		auto* Fill = CreateDefaultSubobject<UPointLightComponent>(Side < 0 ? TEXT("WindowFillLeft") : TEXT("WindowFillRight"));
		Fill->SetupAttachment(BenchRoot);
		Fill->SetMobility(EComponentMobility::Movable);
		Fill->SetRelativeLocation(FVector(Side * 102, RearY + 68, 80));
		Fill->SetIntensityUnits(ELightUnits::Lumens);
		Fill->SetIntensity(165.0f);
		Fill->SetLightColor(FLinearColor(0.34f, 0.55f, 1.0f));
		Fill->SetSourceRadius(26.0f);
		Fill->SetAttenuationRadius(148.0f);
		Fill->SetCastShadows(false);
		TokyoParts.Add(Fill);
	}
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowSill"), CubeMesh, FVector(0, RearY + 3, SillZ), FVector(WindowW + 8, 16, 4)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowHeader"), CubeMesh, FVector(0, RearY, HeaderZ), FVector(WindowW + 4, 9, 4)));
	MetalParts.Add(CreatePartMesh(TEXT("SillTrim"), CubeMesh, FVector(0, RearY + 11, SillZ), FVector(WindowW + 7, 0.5, 1), FRotator::ZeroRotator, false, false));

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Night(TEXT("/Game/Materials/M_TokyoNight.M_TokyoNight"));
	UStaticMeshComponent* View = CreatePartMesh(TEXT("TokyoPanorama"), CubeMesh, FVector(0, RearY - 3, CentreZ),
		FVector(WindowW + 2, 0.5, WindowH + 2), FRotator::ZeroRotator, true, false);
	View->SetMaterial(0, Night.Object);
	BuildJapaneseNeonSign(RearY + 7);

	// Left Rear Pillar: Large NERV MAGI Wall Telemetry Console + circuit breaker box.
	ChassisDarkParts.Add(CreatePartMesh(TEXT("NervConsoleFrame"), CubeMesh, FVector(-156.0f, RearY + 4.0f, 82.0f), FVector(62.0f, 2.8f, 44.0f)));
	EvaConsoleParts.Add(CreatePartMesh(TEXT("NervConsoleScreen"), CubeMesh, FVector(-156.0f, RearY + 5.6f, 84.0f), FVector(54.0f, 0.5f, 34.0f), FRotator::ZeroRotator, false, false));
	AmberParts.Add(CreatePartMesh(TEXT("NervConsoleBar_0"), CubeMesh, FVector(-173.0f, RearY + 5.7f, 63.5f), FVector(14.0f, 0.4f, 1.6f), FRotator::ZeroRotator, false, false));
	RedParts.Add(CreatePartMesh(TEXT("NervConsoleBar_1"), CubeMesh, FVector(-156.0f, RearY + 5.7f, 63.5f), FVector(14.0f, 0.4f, 1.6f), FRotator::ZeroRotator, false, false));
	TealParts.Add(CreatePartMesh(TEXT("NervConsoleBar_2"), CubeMesh, FVector(-139.0f, RearY + 5.7f, 63.5f), FVector(14.0f, 0.4f, 1.6f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("BreakerBox"), CubeMesh, FVector(-156.0f, RearY + 5.0f, 38.0f), FVector(28.0f, 4.5f, 30.0f)));

	// Right Rear Pillar: Large Pegboard Tool Rack + hanging tools + vertical conduits.
	ChassisDarkParts.Add(CreatePartMesh(TEXT("ToolRackBoard"), CubeMesh, FVector(156.0f, RearY + 3.8f, 78.0f), FVector(60.0f, 2.0f, 58.0f)));
	MetalParts.Add(CreatePartMesh(TEXT("ToolRackRailTop"), CubeMesh, FVector(156.0f, RearY + 5.2f, 94.0f), FVector(52.0f, 1.2f, 1.2f), FRotator::ZeroRotator, false, false));
	MetalParts.Add(CreatePartMesh(TEXT("ToolRackRailMid"), CubeMesh, FVector(156.0f, RearY + 5.2f, 72.0f), FVector(52.0f, 1.2f, 1.2f), FRotator::ZeroRotator, false, false));
	for (int32 i = 0; i < 8; ++i)
	{
		const float TX = 136.0f + i * 5.8f;
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("HangingHandle_%d"), i), CylinderMesh, FVector(TX, RearY + 6.0f, 90.0f), FVector(2.0f, 2.0f, 8.0f), FRotator::ZeroRotator, false, false));
		MetalParts.Add(CreatePartMesh(*FString::Printf(TEXT("HangingShaft_%d"), i), CylinderMesh, FVector(TX, RearY + 6.0f, 82.0f), FVector(0.55f, 0.55f, 9.0f), FRotator::ZeroRotator, false, false));
	}
	MetalParts.Add(CreatePartMesh(TEXT("RightPillarConduit"), CylinderMesh, FVector(190.0f, RearY + 4.0f, WallMidZ), FVector(2.2f, 2.2f, WallH), FRotator::ZeroRotator, false, false));

	// Left Wall (X = -200 cm): concrete + steel columns + storage shelf rack + conduits + hazard dado.
	BackdropParts.Add(CreatePartMesh(TEXT("SideWallLeft"), CubeMesh, FVector(-200.0f, RoomMidY, WallMidZ), FVector(6.0f, RoomDepthY + 10.0f, WallH)));
	HazardParts.Add(CreatePartMesh(TEXT("LeftWallHazardDado"), CubeMesh, FVector(-196.7f, RoomMidY, 16.0f), FVector(0.5f, RoomDepthY, 3.2f), FRotator::ZeroRotator, false, false));
	const float SideColYs[] = { -105.0f, 0.0f, 105.0f };
	for (int32 i = 0; i < UE_ARRAY_COUNT(SideColYs); ++i)
	{
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("LeftWallCol_%d"), i), CubeMesh, FVector(-195.0f, SideColYs[i], WallMidZ), FVector(8.0f, 10.0f, WallH)));
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("RightWallCol_%d"), i), CubeMesh, FVector(195.0f, SideColYs[i], WallMidZ), FVector(8.0f, 10.0f, WallH)));
	}
	MetalParts.Add(CreatePartMesh(TEXT("SideConduitLeft"), CylinderMesh, FVector(-195.8f, RoomMidY, 128.0f), FVector(2.2f, 2.2f, RoomDepthY), FRotator(0.0f, 0.0f, 90.0f), false, false));
	MetalParts.Add(CreatePartMesh(TEXT("SideConduitRight"), CylinderMesh, FVector(195.8f, RoomMidY, 128.0f), FVector(2.2f, 2.2f, RoomDepthY), FRotator(0.0f, 0.0f, 90.0f), false, false));

	// Industrial storage shelving unit against left wall.
	ChassisDarkParts.Add(CreatePartMesh(TEXT("ShelfPost_FL"), CubeMesh, FVector(-166.0f, 18.0f, 16.0f), FVector(3.2f, 3.2f, 178.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("ShelfPost_FR"), CubeMesh, FVector(-166.0f, 118.0f, 16.0f), FVector(3.2f, 3.2f, 178.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("ShelfPost_BL"), CubeMesh, FVector(-192.0f, 18.0f, 16.0f), FVector(3.2f, 3.2f, 178.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("ShelfPost_BR"), CubeMesh, FVector(-192.0f, 118.0f, 16.0f), FVector(3.2f, 3.2f, 178.0f)));
	const float ShelfZs[] = { -55.0f, -10.0f, 35.0f, 80.0f, 104.0f };
	for (int32 i = 0; i < UE_ARRAY_COUNT(ShelfZs); ++i)
	{
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("StorageShelf_%d"), i), CubeMesh, FVector(-179.0f, 68.0f, ShelfZs[i]), FVector(28.0f, 102.0f, 2.2f)));
		if (i < 3)
		{
			ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("EquipCase_%d"), i), CubeMesh, FVector(-179.0f, 44.0f + i * 24.0f, ShelfZs[i] + 12.0f), FVector(22.0f, 22.0f, 20.0f)));
			AmberParts.Add(CreatePartMesh(*FString::Printf(TEXT("EquipCaseLED_%d"), i), CubeMesh, FVector(-167.8f, 44.0f + i * 24.0f, ShelfZs[i] + 14.0f), FVector(0.4f, 4.0f, 1.2f), FRotator::ZeroRotator, false, false));
		}
	}

	// Right Wall (X = +200 cm): concrete + tall NERV server/diagnostic rack cabinet.
	BackdropParts.Add(CreatePartMesh(TEXT("SideWallRight"), CubeMesh, FVector(200.0f, RoomMidY, WallMidZ), FVector(6.0f, RoomDepthY + 10.0f, WallH)));
	HazardParts.Add(CreatePartMesh(TEXT("RightWallHazardDado"), CubeMesh, FVector(196.7f, RoomMidY, 16.0f), FVector(0.5f, RoomDepthY, 3.2f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("ServerRackBody"), CubeMesh, FVector(172.0f, 70.0f, 28.0f), FVector(44.0f, 76.0f, 202.0f)));
	MetalParts.Add(CreatePartMesh(TEXT("ServerRackTrim"), CubeMesh, FVector(149.8f, 70.0f, 28.0f), FVector(1.2f, 72.0f, 194.0f), FRotator::ZeroRotator, false, false));
	for (int32 i = 0; i < 6; ++i)
	{
		const float BarZ = -42.0f + i * 26.0f;
		if (i % 3 == 0)
		{
			AmberParts.Add(CreatePartMesh(*FString::Printf(TEXT("RackLED_%d"), i), CubeMesh, FVector(149.0f, 52.0f, BarZ), FVector(0.4f, 12.0f, 1.6f), FRotator::ZeroRotator, false, false));
		}
		else if (i % 3 == 1)
		{
			TealParts.Add(CreatePartMesh(*FString::Printf(TEXT("RackLED_%d"), i), CubeMesh, FVector(149.0f, 84.0f, BarZ), FVector(0.4f, 14.0f, 1.6f), FRotator::ZeroRotator, false, false));
		}
		else
		{
			RedParts.Add(CreatePartMesh(*FString::Printf(TEXT("RackLED_%d"), i), CubeMesh, FVector(149.0f, 68.0f, BarZ), FVector(0.4f, 10.0f, 1.6f), FRotator::ZeroRotator, false, false));
		}
	}

	// Front Wall (Y = +170 cm, behind player): concrete + recessed industrial steel entry door.
	BackdropParts.Add(CreatePartMesh(TEXT("FrontWall"), CubeMesh, FVector(0.0f, 170.0f, WallMidZ), FVector(410.0f, 6.0f, WallH)));
	HazardParts.Add(CreatePartMesh(TEXT("FrontWallHazardDado"), CubeMesh, FVector(0.0f, 166.7f, 16.0f), FVector(396.0f, 0.5f, 3.2f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("EntryDoorFrame"), CubeMesh, FVector(0.0f, 166.0f, 28.0f), FVector(104.0f, 4.0f, 204.0f)));
	MetalParts.Add(CreatePartMesh(TEXT("EntryDoorLeaf"), CubeMesh, FVector(0.0f, 165.2f, 25.0f), FVector(92.0f, 2.2f, 196.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("EntryDoorHandle"), CubeMesh, FVector(-34.0f, 163.2f, 24.0f), FVector(4.0f, 3.5f, 18.0f), FRotator::ZeroRotator, false, false));
	HazardParts.Add(CreatePartMesh(TEXT("EntryDoorThreshold"), CubeMesh, FVector(0.0f, 163.8f, -71.5f), FVector(104.0f, 6.0f, 2.2f), FRotator::ZeroRotator, false, false));
	RedParts.Add(CreatePartMesh(TEXT("EntryDoorStatusSign"), CubeMesh, FVector(0.0f, 164.6f, 140.0f), FVector(38.0f, 1.2f, 6.5f), FRotator::ZeroRotator, false, false));

	// --- 4. Roof / Ceiling (Z = +185 cm) with Steel I-Beams, HVAC Duct & 2 Linear Shop Lights ---
	BackdropParts.Add(CreatePartMesh(TEXT("LabCeilingRoof"), CubeMesh, FVector(0.0f, RoomMidY, RoofZ + 3.0f), FVector(416.0f, RoomDepthY + 16.0f, 6.0f)));
	const float BeamYs[] = { -120.0f, -45.0f, 35.0f, 120.0f };
	for (int32 i = 0; i < UE_ARRAY_COUNT(BeamYs); ++i)
	{
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("RoofBeam_%d"), i), CubeMesh, FVector(0.0f, BeamYs[i], 176.0f), FVector(404.0f, 12.0f, 16.0f)));
	}
	MetalParts.Add(CreatePartMesh(TEXT("RoofHVACDuct"), CubeMesh, FVector(-155.0f, RoomMidY, 164.0f), FVector(28.0f, RoomDepthY - 20.0f, 18.0f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("RoofCableTray"), CubeMesh, FVector(142.0f, RoomMidY, 166.0f), FVector(20.0f, RoomDepthY - 20.0f, 4.0f), FRotator::ZeroRotator, false, false));

	// Two suspended linear shop light fixtures.
	const float LightYs[] = { -20.0f, 100.0f };
	for (int32 i = 0; i < UE_ARRAY_COUNT(LightYs); ++i)
	{
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("ShopLightHousing_%d"), i), CubeMesh, FVector(0.0f, LightYs[i], 171.0f), FVector(148.0f, 20.0f, 6.0f), FRotator::ZeroRotator, false, false));
		CeilingLightParts.Add(CreatePartMesh(*FString::Printf(TEXT("ShopLightDiffuser_%d"), i), CubeMesh, FVector(0.0f, LightYs[i], 167.4f), FVector(140.0f, 14.0f, 1.4f), FRotator::ZeroRotator, false, false));
		MetalParts.Add(CreatePartMesh(*FString::Printf(TEXT("ShopLightRodL_%d"), i), CylinderMesh, FVector(-58.0f, LightYs[i], 179.0f), FVector(1.0f, 1.0f, 12.0f), FRotator::ZeroRotator, false, false));
		MetalParts.Add(CreatePartMesh(*FString::Printf(TEXT("ShopLightRodR_%d"), i), CylinderMesh, FVector(58.0f, LightYs[i], 179.0f), FVector(1.0f, 1.0f, 12.0f), FRotator::ZeroRotator, false, false));
	}
}

void AWorkbenchBenchActor::AddNeonStroke(
	const TCHAR* Prefix,
	int32& StrokeIdx,
	TArray<TObjectPtr<UStaticMeshComponent>>& TargetGroup,
	const FVector2D& NormA,
	const FVector2D& NormB,
	float OriginX,
	float OriginZ,
	float CharW,
	float CharH,
	float YPos,
	float TubeDiamCm)
{
	const FVector Start(
		OriginX + (NormA.X - 0.5f) * CharW,
		YPos,
		OriginZ + (NormA.Y - 0.5f) * CharH);
	const FVector End(
		OriginX + (NormB.X - 0.5f) * CharW,
		YPos,
		OriginZ + (NormB.Y - 0.5f) * CharH);

	CreateSegmentBetween(*FString::Printf(TEXT("%s_%d"), Prefix, StrokeIdx++), TargetGroup, Start, End, TubeDiamCm, false, false);
}

void AWorkbenchBenchActor::BuildJapaneseNeonSign(float SignY)
{
	// Suspend the original shop sign below the sill.
	const float SignZ = -34.0f;
	const float CharW = 28.0f;
	const float CharH = 28.0f;
	const float TubeDiam = 1.2f;

	// Suspension rods & slim dark steel backing bars behind the neon tubes.
	MetalParts.Add(CreatePartMesh(TEXT("NeonSignRodL"), CylinderMesh, FVector(-64.0f, SignY - 0.8f, -11.0f), FVector(0.8f, 0.8f, 22.0f), FRotator::ZeroRotator, false, false));
	MetalParts.Add(CreatePartMesh(TEXT("NeonSignRodR"), CylinderMesh, FVector(64.0f, SignY - 0.8f, -11.0f), FVector(0.8f, 0.8f, 22.0f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("NeonSignBackingTop"), CubeMesh, FVector(0.0f, SignY - 1.2f, SignZ + 12.0f), FVector(144.0f, 0.8f, 1.4f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("NeonSignBackingBot"), CubeMesh, FVector(0.0f, SignY - 1.2f, SignZ - 12.0f), FVector(144.0f, 0.8f, 1.4f), FRotator::ZeroRotator, false, false));

	// Pure crimson-red outer neon frame (X in [-74, 74]).
	CreateSegmentBetween(TEXT("NeonBorderTop"), RedParts, FVector(-74.0f, SignY, SignZ + 19), FVector(74.0f, SignY, SignZ + 19), 0.78f);
	CreateSegmentBetween(TEXT("NeonBorderBot"), RedParts, FVector(-74.0f, SignY, SignZ - 19), FVector(74.0f, SignY, SignZ - 19), 0.78f);
	CreateSegmentBetween(TEXT("NeonBorderLeft"), RedParts, FVector(-74.0f, SignY, SignZ - 19), FVector(-74.0f, SignY, SignZ + 19), 0.78f);
	CreateSegmentBetween(TEXT("NeonBorderRight"), RedParts, FVector(74.0f, SignY, SignZ - 19), FVector(74.0f, SignY, SignZ + 19), 0.78f);

	int32 S = 0;

	// 東 (East) — NERV Amber-Orange
	const float EastX = -52.0f;
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.15f, 0.84f), FVector2D(0.85f, 0.84f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.20f, 0.68f), FVector2D(0.80f, 0.68f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.20f, 0.52f), FVector2D(0.80f, 0.52f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.20f, 0.36f), FVector2D(0.80f, 0.36f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.20f, 0.68f), FVector2D(0.20f, 0.36f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.80f, 0.68f), FVector2D(0.80f, 0.36f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.50f, 0.96f), FVector2D(0.50f, 0.04f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.50f, 0.36f), FVector2D(0.10f, 0.08f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiEast"), S, AmberParts, FVector2D(0.50f, 0.36f), FVector2D(0.90f, 0.08f), EastX, SignZ, CharW, CharH, SignY, TubeDiam);

	// 京 (Capital) — NERV Amber-Orange
	const float KyoX = -18.0f;
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.50f, 0.96f), FVector2D(0.50f, 0.82f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.10f, 0.82f), FVector2D(0.90f, 0.82f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.25f, 0.66f), FVector2D(0.75f, 0.66f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.25f, 0.42f), FVector2D(0.75f, 0.42f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.25f, 0.66f), FVector2D(0.25f, 0.42f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.75f, 0.66f), FVector2D(0.75f, 0.42f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.50f, 0.42f), FVector2D(0.50f, 0.06f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.50f, 0.06f), FVector2D(0.38f, 0.12f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.28f, 0.30f), FVector2D(0.12f, 0.12f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiKyo"), S, AmberParts, FVector2D(0.72f, 0.30f), FVector2D(0.88f, 0.12f), KyoX, SignZ, CharW, CharH, SignY, TubeDiam);

	// 電 (Electric) — Cold Tokyo Teal
	const float DenX = 18.0f;
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.20f, 0.92f), FVector2D(0.80f, 0.92f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.12f, 0.78f), FVector2D(0.12f, 0.64f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.12f, 0.78f), FVector2D(0.88f, 0.78f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.88f, 0.78f), FVector2D(0.88f, 0.64f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.50f, 0.92f), FVector2D(0.50f, 0.56f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.24f, 0.69f), FVector2D(0.38f, 0.69f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.24f, 0.60f), FVector2D(0.38f, 0.60f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.62f, 0.69f), FVector2D(0.76f, 0.69f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.62f, 0.60f), FVector2D(0.76f, 0.60f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.20f, 0.48f), FVector2D(0.80f, 0.48f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.20f, 0.32f), FVector2D(0.80f, 0.32f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.20f, 0.16f), FVector2D(0.80f, 0.16f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.20f, 0.48f), FVector2D(0.20f, 0.16f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.80f, 0.48f), FVector2D(0.80f, 0.16f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.50f, 0.48f), FVector2D(0.50f, 0.06f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.50f, 0.06f), FVector2D(0.86f, 0.06f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiDen"), S, TealParts, FVector2D(0.86f, 0.06f), FVector2D(0.86f, 0.16f), DenX, SignZ, CharW, CharH, SignY, TubeDiam);

	// 子 (Electronics / Child) — Cold Tokyo Teal
	const float ShiX = 52.0f;
	AddNeonStroke(TEXT("KanjiShi"), S, TealParts, FVector2D(0.22f, 0.88f), FVector2D(0.78f, 0.88f), ShiX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiShi"), S, TealParts, FVector2D(0.78f, 0.88f), FVector2D(0.50f, 0.64f), ShiX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiShi"), S, TealParts, FVector2D(0.50f, 0.64f), FVector2D(0.50f, 0.08f), ShiX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiShi"), S, TealParts, FVector2D(0.50f, 0.08f), FVector2D(0.34f, 0.15f), ShiX, SignZ, CharW, CharH, SignY, TubeDiam);
	AddNeonStroke(TEXT("KanjiShi"), S, TealParts, FVector2D(0.10f, 0.48f), FVector2D(0.90f, 0.48f), ShiX, SignZ, CharW, CharH, SignY, TubeDiam);
}

void AWorkbenchBenchActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMaterials();
	SetWorkspace(ActiveWorkspace);
}

void AWorkbenchBenchActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyMaterials();
	SetWorkspace(ActiveWorkspace);
}

void AWorkbenchBenchActor::SetWorkspace(EWorkbenchWorkspace Workspace)
{
	ActiveWorkspace = Workspace;
	const bool bApartment = Workspace == EWorkbenchWorkspace::Lviv;
	for (USceneComponent* Part : TokyoParts)
	{
		if (IsValid(Part)) Part->SetVisibility(!bApartment);
	}
	for (USceneComponent* Part : LvivParts)
	{
		if (IsValid(Part)) Part->SetVisibility(bApartment);
	}
	for (UStaticMeshComponent* Part : RoomBlockers)
	{
		if (!IsValid(Part)) continue;
		Part->SetCollisionProfileName(Part->IsVisible() ? TEXT("BlockAll") : TEXT("NoCollision"));
	}
	for (UStaticMeshComponent* Part : BenchSurfaceParts)
	{
		AssignMaterialOrFallback(Part, bApartment ? ApartmentDesktop : BenchSurfaceMaterial,
			FLinearColor(0.016f, 0.018f, 0.022f), 0.34f, 0.78f);
	}

	// The map's two coloured rim lights point from the window towards the desk.
	// Keep the overhead work lights and the inspection lamp neutral in both rooms.
	if (HasActorBegunPlay() || IsActorBeginningPlay())
	{
		for (TActorIterator<ARectLight> It(GetWorld()); It; ++It)
		{
			// The original map predates the TokyoRim tag.
			const FVector Location = It->GetActorLocation();
			if (It->ActorHasTag(TEXT("TokyoRim")) || Location.Equals(FVector(-24,-108,86), 0.1)
				|| Location.Equals(FVector(64,-104,72), 0.1))
			{
				It->GetLightComponent()->SetVisibility(!bApartment);
			}
		}
	}
}

FBox2D AWorkbenchBenchActor::GetBoardWorkArea() const
{
	const FVector Origin = GetActorLocation();
	return FBox2D(FVector2D(Origin.X - 23.0f, Origin.Y - 13.5f), FVector2D(Origin.X + 27.0f, Origin.Y + 18.5f));
}

UStaticMeshComponent* AWorkbenchBenchActor::CreatePartMesh(
	FName PartName,
	UStaticMesh* Mesh,
	const FVector& RelativeLocation,
	const FVector& SizeCm,
	const FRotator& RelativeRotation,
	bool bCollide,
	bool bCastShadow)
{
	UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	Component->SetupAttachment(BenchRoot);
	Component->SetStaticMesh(Mesh);
	Component->SetRelativeLocation(RelativeLocation);
	Component->SetRelativeRotation(RelativeRotation);
	Component->SetRelativeScale3D(SizeCm / 100.0f);
	Component->SetMobility(EComponentMobility::Static);
	Component->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
	Component->SetCastShadow(bCastShadow);
	if (BuildingRoom)
	{
		BuildingRoom->Add(Component);
		if (bCollide) RoomBlockers.Add(Component);
	}
	return Component;
}

void AWorkbenchBenchActor::CreateSegmentBetween(
	FName PartName,
	TArray<TObjectPtr<UStaticMeshComponent>>& TargetGroup,
	const FVector& Start,
	const FVector& End,
	float DiameterCm,
	bool bCollide,
	bool bCastShadow)
{
	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	if (Length < 0.1f)
	{
		return;
	}
	const FVector Mid = (Start + End) * 0.5f;
	const FRotator Rot = FRotationMatrix::MakeFromZ(Delta.GetSafeNormal()).Rotator();
	TargetGroup.Add(CreatePartMesh(PartName, CylinderMesh, Mid, FVector(DiameterCm, DiameterCm, Length), Rot, bCollide, bCastShadow));
}

void AWorkbenchBenchActor::ApplyMaterials()
{
	for (UStaticMeshComponent* Part : ESDMatParts)
	{
		AssignMaterialOrFallback(Part, ESDMatMaterial, FLinearColor(0.010f, 0.012f, 0.016f), 0.78f, 0.0f);
	}
	for (UStaticMeshComponent* Part : ESDTrimParts)
	{
		AssignMaterialOrFallback(Part, ESDTrimMaterial, FLinearColor(0.007f, 0.008f, 0.011f), 0.72f, 0.0f);
	}
	for (UStaticMeshComponent* Part : MetalParts)
	{
		AssignMaterialOrFallback(Part, MetalMaterial, FLinearColor(0.22f, 0.24f, 0.27f), 0.26f, 0.92f);
	}
	for (UStaticMeshComponent* Part : BackdropParts)
	{
		AssignMaterialOrFallback(Part, BackdropMaterial, FLinearColor(0.020f, 0.022f, 0.026f), 0.88f, 0.02f);
	}
	for (UStaticMeshComponent* Part : ChassisDarkParts)
	{
		AssignMaterialOrFallback(Part, ChassisDarkMaterial, FLinearColor(0.014f, 0.016f, 0.020f), 0.46f, 0.45f);
	}
	for (UStaticMeshComponent* Part : HazardParts)
	{
		AssignMaterialOrFallback(Part, HazardStripeMaterial, FLinearColor(1.0f, 0.28f, 0.01f), 0.45f, 0.1f);
	}
	for (UStaticMeshComponent* Part : EvaConsoleParts)
	{
		AssignMaterialOrFallback(Part, EvaConsoleMaterial, FLinearColor(0.95f, 0.40f, 0.02f), 0.2f, 0.0f, FLinearColor(2.4f, 0.85f, 0.06f));
	}
	for (UStaticMeshComponent* Part : AmberParts)
	{
		AssignMaterialOrFallback(Part, AmberAccentMaterial, FLinearColor(1.0f, 0.42f, 0.02f), 0.15f, 0.0f, FLinearColor(4.5f, 1.4f, 0.08f));
	}
	for (UStaticMeshComponent* Part : RedParts)
	{
		AssignMaterialOrFallback(Part, RedAccentMaterial, FLinearColor(0.95f, 0.05f, 0.03f), 0.15f, 0.0f, FLinearColor(5.0f, 0.18f, 0.08f));
	}
	for (UStaticMeshComponent* Part : TealParts)
	{
		AssignMaterialOrFallback(Part, TealAccentMaterial, FLinearColor(0.05f, 0.78f, 0.88f), 0.15f, 0.0f, FLinearColor(0.25f, 3.2f, 4.0f));
	}
	for (UStaticMeshComponent* Part : CeilingLightParts)
	{
		AssignMaterialOrFallback(Part, CeilingDiffuserMaterial, FLinearColor(0.85f, 0.91f, 0.96f), 0.2f, 0.0f, FLinearColor(4.5f, 4.7f, 5.0f));
	}
}

void AWorkbenchBenchActor::AssignMaterialOrFallback(
	UStaticMeshComponent* Component,
	UMaterialInterface* Assigned,
	const FLinearColor& FallbackColor,
	float FallbackRoughness,
	float FallbackMetallic,
	const FLinearColor& FallbackEmissive)
{
	if (!IsValid(Component))
	{
		return;
	}

	if (Assigned)
	{
		Component->SetMaterial(0, Assigned);
		return;
	}

	if (FallbackBaseMaterial)
	{
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
		if (!MID)
		{
			MID = Component->CreateAndSetMaterialInstanceDynamicFromMaterial(0, FallbackBaseMaterial);
		}
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), FallbackColor);
			MID->SetScalarParameterValue(TEXT("Roughness"), FallbackRoughness);
			MID->SetScalarParameterValue(TEXT("Metallic"), FallbackMetallic);
			MID->SetVectorParameterValue(TEXT("EmissiveColor"), FallbackEmissive);
		}
	}
}
