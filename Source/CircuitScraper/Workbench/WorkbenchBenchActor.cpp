// Copyright Epic Games, Inc. All Rights Reserved.

#include "Workbench/WorkbenchBenchActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AWorkbenchBenchActor::AWorkbenchBenchActor()
{
	PrimaryActorTick.bCanEverTick = false;

	BenchRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BenchRoot"));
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

	HazardParts.Add(CreatePartMesh(TEXT("HazardRearLip"), CubeMesh, FVector(0.0f, -43.2f, 0.25f), FVector(154.0f, 2.2f, 0.9f), FRotator::ZeroRotator, false));
	HazardParts.Add(CreatePartMesh(TEXT("HazardCheekLeft"), CubeMesh, FVector(-68.0f, 45.85f, TableCenterZ), FVector(22.0f, 0.3f, 2.0f), FRotator::ZeroRotator, false));
	HazardParts.Add(CreatePartMesh(TEXT("HazardCheekRight"), CubeMesh, FVector(68.0f, 45.85f, TableCenterZ), FVector(22.0f, 0.3f, 2.0f), FRotator::ZeroRotator, false));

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

	// --- 3. Spacious 4-Wall + Roof Tokyo Lab (X in [-200, 200], Y in [-85, 255], Floor Z=-73, Roof Z=185) ---
	const float FloorZ = -73.0f;
	const float RoofZ = 185.0f;
	const float WallH = RoofZ - FloorZ;        // 258 cm
	const float WallMidZ = (FloorZ + RoofZ) * 0.5f; // 56 cm
	const float RoomMidY = (-85.0f + 255.0f) * 0.5f; // 85 cm
	const float RoomDepthY = 340.0f;

	// Floor + recessed dark steel floor cable trough.
	BackdropParts.Add(CreatePartMesh(TEXT("LabFloor"), CubeMesh, FVector(0.0f, RoomMidY, FloorZ - 2.0f), FVector(410.0f, RoomDepthY + 10.0f, 4.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("FloorCableTrough"), CubeMesh, FVector(0.0f, -55.0f, FloorZ + 0.4f), FVector(160.0f, 16.0f, 0.8f), FRotator::ZeroRotator, false, false));
	HazardParts.Add(CreatePartMesh(TEXT("FloorTroughHazard"), CubeMesh, FVector(0.0f, -46.5f, FloorZ + 0.5f), FVector(160.0f, 1.8f, 0.6f), FRotator::ZeroRotator, false, false));

	// Rear Wall (Y = -85 cm) around huge shop window opening (X in [-115, 115], Z in [20, 128]).
	BackdropParts.Add(CreatePartMesh(TEXT("RearWallLower"), CubeMesh, FVector(0.0f, -85.0f, (FloorZ + 20.0f) * 0.5f), FVector(410.0f, 6.0f, 93.0f)));
	BackdropParts.Add(CreatePartMesh(TEXT("RearWallLintel"), CubeMesh, FVector(0.0f, -85.0f, (128.0f + RoofZ) * 0.5f), FVector(410.0f, 6.0f, 57.0f)));
	BackdropParts.Add(CreatePartMesh(TEXT("RearPillarLeft"), CubeMesh, FVector(-157.5f, -85.0f, 74.0f), FVector(85.0f, 6.0f, 108.0f)));
	BackdropParts.Add(CreatePartMesh(TEXT("RearPillarRight"), CubeMesh, FVector(157.5f, -85.0f, 74.0f), FVector(85.0f, 6.0f, 108.0f)));

	HazardParts.Add(CreatePartMesh(TEXT("RearHazardDado"), CubeMesh, FVector(0.0f, -81.7f, 16.0f), FVector(396.0f, 0.5f, 3.2f), FRotator::ZeroRotator, false, false));
	MetalParts.Add(CreatePartMesh(TEXT("RearConduitHigh"), CylinderMesh, FVector(0.0f, -81.0f, 9.0f), FVector(2.0f, 2.0f, 392.0f), FRotator(90.0f, 0.0f, 0.0f), false, true));
	MetalParts.Add(CreatePartMesh(TEXT("RearConduitLow"), CylinderMesh, FVector(0.0f, -81.0f, 3.5f), FVector(1.4f, 1.4f, 392.0f), FRotator(90.0f, 0.0f, 0.0f), false, true));

	// Left Rear Pillar: Large NERV MAGI Wall Telemetry Console + circuit breaker box.
	ChassisDarkParts.Add(CreatePartMesh(TEXT("NervConsoleFrame"), CubeMesh, FVector(-156.0f, -81.0f, 82.0f), FVector(62.0f, 2.8f, 44.0f)));
	EvaConsoleParts.Add(CreatePartMesh(TEXT("NervConsoleScreen"), CubeMesh, FVector(-156.0f, -79.4f, 84.0f), FVector(54.0f, 0.5f, 34.0f), FRotator::ZeroRotator, false, false));
	AmberParts.Add(CreatePartMesh(TEXT("NervConsoleBar_0"), CubeMesh, FVector(-173.0f, -79.3f, 63.5f), FVector(14.0f, 0.4f, 1.6f), FRotator::ZeroRotator, false, false));
	RedParts.Add(CreatePartMesh(TEXT("NervConsoleBar_1"), CubeMesh, FVector(-156.0f, -79.3f, 63.5f), FVector(14.0f, 0.4f, 1.6f), FRotator::ZeroRotator, false, false));
	TealParts.Add(CreatePartMesh(TEXT("NervConsoleBar_2"), CubeMesh, FVector(-139.0f, -79.3f, 63.5f), FVector(14.0f, 0.4f, 1.6f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("BreakerBox"), CubeMesh, FVector(-156.0f, -80.0f, 38.0f), FVector(28.0f, 4.5f, 30.0f)));

	// Right Rear Pillar: Large Pegboard Tool Rack + hanging tools + vertical conduits.
	ChassisDarkParts.Add(CreatePartMesh(TEXT("ToolRackBoard"), CubeMesh, FVector(156.0f, -81.2f, 78.0f), FVector(60.0f, 2.0f, 58.0f)));
	MetalParts.Add(CreatePartMesh(TEXT("ToolRackRailTop"), CubeMesh, FVector(156.0f, -79.8f, 94.0f), FVector(52.0f, 1.2f, 1.2f), FRotator::ZeroRotator, false, false));
	MetalParts.Add(CreatePartMesh(TEXT("ToolRackRailMid"), CubeMesh, FVector(156.0f, -79.8f, 72.0f), FVector(52.0f, 1.2f, 1.2f), FRotator::ZeroRotator, false, false));
	for (int32 i = 0; i < 8; ++i)
	{
		const float TX = 136.0f + i * 5.8f;
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("HangingHandle_%d"), i), CylinderMesh, FVector(TX, -79.0f, 90.0f), FVector(2.0f, 2.0f, 8.0f), FRotator::ZeroRotator, false, false));
		MetalParts.Add(CreatePartMesh(*FString::Printf(TEXT("HangingShaft_%d"), i), CylinderMesh, FVector(TX, -79.0f, 82.0f), FVector(0.55f, 0.55f, 9.0f), FRotator::ZeroRotator, false, false));
	}
	MetalParts.Add(CreatePartMesh(TEXT("RightPillarConduit"), CylinderMesh, FVector(190.0f, -81.0f, WallMidZ), FVector(2.2f, 2.2f, WallH), FRotator::ZeroRotator, false, false));

	// Wide Shop Window Frame, Vertical Mullions, Horizontal Security Bars & Upper Venetian Blinds.
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowSill"), CubeMesh, FVector(0.0f, -84.0f, 20.0f), FVector(234.0f, 8.0f, 3.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowHeader"), CubeMesh, FVector(0.0f, -84.0f, 128.0f), FVector(234.0f, 8.0f, 3.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowJambLeft"), CubeMesh, FVector(-115.0f, -84.0f, 74.0f), FVector(3.4f, 7.8f, 108.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowJambRight"), CubeMesh, FVector(115.0f, -84.0f, 74.0f), FVector(3.4f, 7.8f, 108.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowMullion_0"), CubeMesh, FVector(-58.0f, -84.5f, 74.0f), FVector(2.4f, 4.2f, 106.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowMullion_1"), CubeMesh, FVector(0.0f, -84.5f, 74.0f), FVector(2.4f, 4.2f, 106.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("WindowMullion_2"), CubeMesh, FVector(58.0f, -84.5f, 74.0f), FVector(2.4f, 4.2f, 106.0f)));

	MetalParts.Add(CreatePartMesh(TEXT("WindowGrateLow"), CylinderMesh, FVector(0.0f, -89.5f, 34.0f), FVector(0.85f, 0.85f, 232.0f), FRotator(90.0f, 0.0f, 0.0f), false, true));
	MetalParts.Add(CreatePartMesh(TEXT("WindowGrateMid"), CylinderMesh, FVector(0.0f, -89.5f, 48.0f), FVector(0.85f, 0.85f, 232.0f), FRotator(90.0f, 0.0f, 0.0f), false, true));

	// Keep glass pane hidden so Tokyo alley neon signs remain crisp and unblocked.
	UStaticMeshComponent* GlassPane = CreatePartMesh(TEXT("WindowGlassPane"), CubeMesh, FVector(0.0f, -87.0f, 74.0f), FVector(226.0f, 0.3f, 104.0f), FRotator::ZeroRotator, false, false);
	GlassPane->SetVisibility(false);
	WindowGlassParts.Add(GlassPane);

	// 7 horizontal angled Venetian blind slats across top band of window (Z = 104 to 126, Roll = 20 deg).
	for (int32 i = 0; i < 7; ++i)
	{
		const float Alpha = static_cast<float>(i) / 6.0f;
		const float SlatZ = FMath::Lerp(104.0f, 125.0f, Alpha);
		ChassisDarkParts.Add(CreatePartMesh(*FString::Printf(TEXT("VenetianBlind_%d"), i), CubeMesh, FVector(0.0f, -82.0f, SlatZ), FVector(226.0f, 4.2f, 0.35f), FRotator(0.0f, 0.0f, 20.0f), false, true));
	}

	// Build authentic 3D Japanese Neon Sign ("東京電子") inside the window!
	BuildJapaneseNeonWindowSign();

	// Left Wall (X = -200 cm): concrete + steel columns + storage shelf rack + conduits + hazard dado.
	BackdropParts.Add(CreatePartMesh(TEXT("SideWallLeft"), CubeMesh, FVector(-200.0f, RoomMidY, WallMidZ), FVector(6.0f, RoomDepthY + 10.0f, WallH)));
	HazardParts.Add(CreatePartMesh(TEXT("LeftWallHazardDado"), CubeMesh, FVector(-196.7f, RoomMidY, 16.0f), FVector(0.5f, RoomDepthY, 3.2f), FRotator::ZeroRotator, false, false));
	const float SideColYs[] = { -20.0f, 85.0f, 190.0f };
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

	// Front Wall (Y = +255 cm, behind player): concrete + recessed industrial steel entry door.
	BackdropParts.Add(CreatePartMesh(TEXT("FrontWall"), CubeMesh, FVector(0.0f, 255.0f, WallMidZ), FVector(410.0f, 6.0f, WallH)));
	HazardParts.Add(CreatePartMesh(TEXT("FrontWallHazardDado"), CubeMesh, FVector(0.0f, 251.7f, 16.0f), FVector(396.0f, 0.5f, 3.2f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("EntryDoorFrame"), CubeMesh, FVector(0.0f, 251.0f, 28.0f), FVector(104.0f, 4.0f, 204.0f)));
	MetalParts.Add(CreatePartMesh(TEXT("EntryDoorLeaf"), CubeMesh, FVector(0.0f, 250.2f, 25.0f), FVector(92.0f, 2.2f, 196.0f)));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("EntryDoorHandle"), CubeMesh, FVector(-34.0f, 248.2f, 24.0f), FVector(4.0f, 3.5f, 18.0f), FRotator::ZeroRotator, false, false));
	HazardParts.Add(CreatePartMesh(TEXT("EntryDoorThreshold"), CubeMesh, FVector(0.0f, 248.8f, -71.5f), FVector(104.0f, 6.0f, 2.2f), FRotator::ZeroRotator, false, false));
	RedParts.Add(CreatePartMesh(TEXT("EntryDoorStatusSign"), CubeMesh, FVector(0.0f, 249.6f, 140.0f), FVector(38.0f, 1.2f, 6.5f), FRotator::ZeroRotator, false, false));

	// --- 4. Roof / Ceiling (Z = +185 cm) with Steel I-Beams, HVAC Duct & 2 Linear Shop Lights ---
	BackdropParts.Add(CreatePartMesh(TEXT("LabCeilingRoof"), CubeMesh, FVector(0.0f, RoomMidY, RoofZ + 3.0f), FVector(416.0f, RoomDepthY + 16.0f, 6.0f)));
	const float BeamYs[] = { -45.0f, 25.0f, 95.0f, 165.0f };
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

	// --- 5. Expanded Dark Tokyo Neon Alley Diorama Outside the Window (Y = -120 to -260 cm) ---
	BackdropParts.Add(CreatePartMesh(TEXT("AlleyBuildingLeft"), CubeMesh, FVector(-115.0f, -180.0f, 60.0f), FVector(88.0f, 68.0f, 280.0f), FRotator::ZeroRotator, false, false));
	BackdropParts.Add(CreatePartMesh(TEXT("AlleyBuildingRight"), CubeMesh, FVector(118.0f, -186.0f, 56.0f), FVector(84.0f, 70.0f, 270.0f), FRotator::ZeroRotator, false, false));
	BackdropParts.Add(CreatePartMesh(TEXT("AlleyBuildingFar"), CubeMesh, FVector(0.0f, -250.0f, 70.0f), FVector(220.0f, 40.0f, 320.0f), FRotator::ZeroRotator, false, false));
	BackdropParts.Add(CreatePartMesh(TEXT("AlleyGround"), CubeMesh, FVector(0.0f, -175.0f, FloorZ), FVector(340.0f, 210.0f, 4.0f), FRotator::ZeroRotator, false, false));

	CreateSegmentBetween(TEXT("TokyoWire_0"), ChassisDarkParts, FVector(-110.0f, -145.0f, 112.0f), FVector(110.0f, -152.0f, 102.0f), 0.7f);
	CreateSegmentBetween(TEXT("TokyoWire_1"), ChassisDarkParts, FVector(-110.0f, -156.0f, 88.0f), FVector(110.0f, -142.0f, 120.0f), 0.65f);

	// Distant vertical Tokyo neon street signs.
	ChassisDarkParts.Add(CreatePartMesh(TEXT("SignFrameAmber"), CubeMesh, FVector(-68.0f, -148.0f, 76.0f), FVector(8.5f, 3.0f, 52.0f), FRotator::ZeroRotator, false, false));
	AmberParts.Add(CreatePartMesh(TEXT("SignGlowAmber_0"), CubeMesh, FVector(-68.0f, -146.2f, 92.0f), FVector(6.0f, 0.5f, 12.0f), FRotator::ZeroRotator, false, false));
	AmberParts.Add(CreatePartMesh(TEXT("SignGlowAmber_1"), CubeMesh, FVector(-68.0f, -146.2f, 76.0f), FVector(6.0f, 0.5f, 12.0f), FRotator::ZeroRotator, false, false));
	AmberParts.Add(CreatePartMesh(TEXT("SignGlowAmber_2"), CubeMesh, FVector(-68.0f, -146.2f, 60.0f), FVector(6.0f, 0.5f, 12.0f), FRotator::ZeroRotator, false, false));

	ChassisDarkParts.Add(CreatePartMesh(TEXT("SignFrameRed"), CubeMesh, FVector(4.0f, -225.0f, 72.0f), FVector(10.5f, 3.0f, 56.0f), FRotator::ZeroRotator, false, false));
	RedParts.Add(CreatePartMesh(TEXT("SignGlowRed_0"), CubeMesh, FVector(4.0f, -223.2f, 86.0f), FVector(7.2f, 0.5f, 17.0f), FRotator::ZeroRotator, false, false));
	RedParts.Add(CreatePartMesh(TEXT("SignGlowRed_1"), CubeMesh, FVector(4.0f, -223.2f, 60.0f), FVector(7.2f, 0.5f, 21.0f), FRotator::ZeroRotator, false, false));

	ChassisDarkParts.Add(CreatePartMesh(TEXT("SignFrameTeal"), CubeMesh, FVector(72.0f, -154.0f, 76.0f), FVector(8.0f, 3.0f, 48.0f), FRotator::ZeroRotator, false, false));
	TealParts.Add(CreatePartMesh(TEXT("SignGlowTeal_0"), CubeMesh, FVector(72.0f, -152.2f, 88.0f), FVector(5.6f, 0.5f, 14.0f), FRotator::ZeroRotator, false, false));
	TealParts.Add(CreatePartMesh(TEXT("SignGlowTeal_1"), CubeMesh, FVector(72.0f, -152.2f, 64.0f), FVector(5.6f, 0.5f, 16.0f), FRotator::ZeroRotator, false, false));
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

void AWorkbenchBenchActor::BuildJapaneseNeonWindowSign()
{
	const float SignY = -81.5f;
	const float SignZ = 71.0f;
	const float CharW = 28.0f;
	const float CharH = 28.0f;
	const float TubeDiam = 1.2f;

	// Suspension rods & slim dark steel backing bars behind the neon tubes.
	MetalParts.Add(CreatePartMesh(TEXT("NeonSignRodL"), CylinderMesh, FVector(-64.0f, SignY - 0.8f, 108.0f), FVector(0.8f, 0.8f, 40.0f), FRotator::ZeroRotator, false, false));
	MetalParts.Add(CreatePartMesh(TEXT("NeonSignRodR"), CylinderMesh, FVector(64.0f, SignY - 0.8f, 108.0f), FVector(0.8f, 0.8f, 40.0f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("NeonSignBackingTop"), CubeMesh, FVector(0.0f, SignY - 1.2f, SignZ + 12.0f), FVector(144.0f, 0.8f, 1.4f), FRotator::ZeroRotator, false, false));
	ChassisDarkParts.Add(CreatePartMesh(TEXT("NeonSignBackingBot"), CubeMesh, FVector(0.0f, SignY - 1.2f, SignZ - 12.0f), FVector(144.0f, 0.8f, 1.4f), FRotator::ZeroRotator, false, false));

	// Pure crimson-red outer neon frame (X in [-74, 74], Z in [52, 90]).
	CreateSegmentBetween(TEXT("NeonBorderTop"), RedParts, FVector(-74.0f, SignY, 90.0f), FVector(74.0f, SignY, 90.0f), 0.78f);
	CreateSegmentBetween(TEXT("NeonBorderBot"), RedParts, FVector(-74.0f, SignY, 52.0f), FVector(74.0f, SignY, 52.0f), 0.78f);
	CreateSegmentBetween(TEXT("NeonBorderLeft"), RedParts, FVector(-74.0f, SignY, 52.0f), FVector(-74.0f, SignY, 90.0f), 0.78f);
	CreateSegmentBetween(TEXT("NeonBorderRight"), RedParts, FVector(74.0f, SignY, 52.0f), FVector(74.0f, SignY, 90.0f), 0.78f);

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
}

void AWorkbenchBenchActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyMaterials();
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
	for (UStaticMeshComponent* Part : BenchSurfaceParts)
	{
		AssignMaterialOrFallback(Part, BenchSurfaceMaterial, FLinearColor(0.016f, 0.018f, 0.022f), 0.34f, 0.78f);
	}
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
	for (UStaticMeshComponent* Part : WindowGlassParts)
	{
		AssignMaterialOrFallback(Part, WindowGlassMaterial, FLinearColor(0.006f, 0.009f, 0.013f), 0.08f, 0.15f);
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
	if (!Component)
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
