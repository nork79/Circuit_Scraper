#include "Workbench/WorkbenchBenchActor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

void AWorkbenchBenchActor::BuildLvivRoom()
{
	using FMaterial = ConstructorHelpers::FObjectFinder<UMaterialInterface>;
	static FMaterial Sky(TEXT("/Game/Materials/M_LvivWinter"));
	static FMaterial Plaster(TEXT("/Game/Materials/MI_LvivPlaster"));
	static FMaterial Paper(TEXT("/Game/Materials/MI_LvivWallpaper"));
	static FMaterial Parquet(TEXT("/Game/Materials/MI_LvivParquet"));
	static FMaterial Kilim(TEXT("/Game/Materials/MI_LvivKilim"));
	static FMaterial Paint(TEXT("/Game/Materials/MI_LvivPaint"));
	static FMaterial Wood(TEXT("/Game/Materials/MI_LvivWalnut"));
	static FMaterial Green(TEXT("/Game/Materials/MI_LvivGreen"));
	static FMaterial Brass(TEXT("/Game/Materials/MI_Tool_Brass"));
	static FMaterial Dark(TEXT("/Game/Materials/MI_DarkGunmetal"));
	static FMaterial Glow(TEXT("/Game/Materials/MI_LampBulb"));
	static FMaterial Plastic(TEXT("/Game/Materials/MI_Tool_PTFEWhite"));
	static FMaterial Graphite(TEXT("/Game/Materials/MI_Tool_MatteRubber"));
	static FMaterial Led(TEXT("/Game/Materials/MI_TokyoTealGlow"));
	static FMaterial Display(TEXT("/Game/Materials/M_PCDisplay"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Globe(TEXT("/Engine/BasicShapes/Sphere"));
	ApartmentDesktop = Wood.Object;

	const FVector Offset = RoomOffset(EWorkbenchWorkspace::Lviv);
	auto Part = [this, Offset](FName Name, const FMaterial& Finish, FVector Centre, FVector Size,
		bool bSolid = false, FRotator Rotation = FRotator::ZeroRotator, UStaticMesh* Shape = nullptr)
	{
		auto* Mesh = CreatePartMesh(Name, Shape ? Shape : CubeMesh.Get(), Offset + Centre, Size, Rotation, bSolid);
		Mesh->SetMaterial(0, Finish.Object);
		return Mesh;
	};
	auto Tube = [&](FName Name, const FMaterial& Finish, FVector A, FVector B, float Diameter)
	{
		Part(Name, Finish, (A+B)*0.5, {Diameter, Diameter, (B-A).Size()}, false,
			FRotationMatrix::MakeFromZ(B-A).Rotator(), CylinderMesh);
	};
	auto Light = [this, Offset](FName Name, FVector Centre, FLinearColor Color, float Lumens, float Radius, float Source)
	{
		auto* Fill = CreateDefaultSubobject<UPointLightComponent>(Name);
		Fill->SetupAttachment(BenchRoot);
		Fill->SetMobility(EComponentMobility::Movable);
		Fill->SetRelativeLocation(Offset + Centre);
		Fill->SetIntensityUnits(ELightUnits::Lumens);
		Fill->SetIntensity(Lumens);
		Fill->SetLightColor(Color);
		Fill->SetSourceRadius(Source);
		Fill->SetAttenuationRadius(Radius);
		Fill->SetCastShadows(false);
		LvivParts.Add(Fill);
	};

	// Deep reveals, wooden double sashes and upper ventilation panes.
	Part(TEXT("LvivFloor"), Parquet, {0,0,-75}, {410,350,4}, true);
	Part(TEXT("LvivCeiling"), Plaster, {0,0,188}, {410,350,6}, true);
	Part(TEXT("LvivHallWall"), Paper, {0,170,56}, {410,6,258}, true);
	Part(TEXT("LvivApron"), Plaster, {0,-170,-36.5}, {410,6,73}, true);
	Part(TEXT("LvivLintel"), Plaster, {0,-170,171.5}, {410,6,27}, true);
	auto* Window = Part(TEXT("LvivPanorama"), Sky, {0,-173,79}, {246,0.5,160}, true);
	Window->SetCastShadow(false);
	Part(TEXT("LvivSill"), Paint, {0,-164,0}, {255,18,4}, true);
	Part(TEXT("LvivHeader"), Paint, {0,-169,157}, {250,10,6});
	Part(TEXT("LvivTransom"), Paint, {0,-168,123}, {244,9,4});
	for (int32 S : {-1,1})
	{
		const int32 Side = S > 0 ? 2 : 1;
		Part(FName(TEXT("LvivSide"), Side), Paper, {S*200.,0,56}, {6,350,258}, true);
		Part(FName(TEXT("SideSkirting"), Side), Wood, {S*196.,0,-68}, {2,340,10});
		Part(FName(TEXT("SideCornice"), Side), Paint, {S*195.,0,182}, {4,340,6});
		Part(FName(TEXT("LvivPier"), Side), Plaster, {S*161.,-170,79}, {78,6,158}, true);
		Part(FName(TEXT("LvivJamb"), Side), Paint, {S*121.,-168,79}, {7,10,157});
		Part(FName(TEXT("LvivSash"), Side), Paint, {S*62.,-168,79}, {5,9,156});
		Part(FName(TEXT("LvivStop"), Side), Wood, {S*59.,-169,62}, {1.2,6,120});
		Tube(FName(TEXT("SashLatch"), Side), Brass, {S*62.,-162,62}, {S*62.,-162,53}, 1.5f);
		Light(FName(TEXT("LvivDaylight"), Side), {S*96.,-104,91}, {0.41f,0.62f,1}, 148, 204, 45);
	}

	// Cast-iron radiator along the back right wall, supplied from the hall corner.
	for (int32 I = 0; I < 17; ++I)
	{
		const double Y = 78+(I-8)*7.6;
		Tube(FName(TEXT("RadiatorFin"), I+1), Paint, {185,Y,-63}, {185,Y,-11}, 6);
		Part(FName(TEXT("RadiatorWeb"), I+1), Paint, {189,Y,-37}, {9,3,51});
	}
	for (int32 I = 0; I < 2; ++I)
	{
		const double Z = -58.0+42*I;
		Part(FName(TEXT("RadiatorHeader"), I+1), Paint, {186,78,Z}, {8,8,130}, true,
			FRotator(0,0,90), CylinderMesh);
		Tube(FName(TEXT("HeatingPipe"), I+1), Paint, {186,161,Z}, {186,143,Z}, 3);
	}
	Tube(TEXT("HeatingRiser"), Paint, {186,161,-73}, {186,161,185}, 4);
	Tube(TEXT("HeatingValve"), Brass, {186,151,-16}, {186,151,-10}, 4);
	Tube(TEXT("HeatingKnob"), Green, {186,151,-10}, {186,151,-8}, 7);

	// A Bakelite wall clock and a small valve radio on the sill.
	Tube(TEXT("ClockCase"), Wood, {-173,-167,103}, {-173,-161,103}, 34);
	Tube(TEXT("ClockFace"), Paint, {-173,-161,103}, {-173,-160,103}, 29);
	for (int32 I = 0; I < 12; ++I)
	{
		const double A = I*UE_DOUBLE_PI/6;
		Part(FName(TEXT("HourMark"), I+1), Dark, {-173+12*sin(A),-159.8,103+12*cos(A)},
			{0.65,0.4,2.6}, false, FRotator(-I*30,0,0));
	}
	Tube(TEXT("MinuteHand"), Dark, {-173,-159,103}, {-166,-159,112}, 0.8f);
	Tube(TEXT("HourHand"), Dark, {-173,-159,103}, {-179,-159,100}, 1.3f);
	Part(TEXT("Radio"), Wood, {78,-162,12}, {34,13,20});
	Part(TEXT("RadioCloth"), Paper, {78,-155.3,15}, {30,0.6,10});
	Part(TEXT("RadioDial"), Dark, {78,-155,6}, {19,1,4});
	for (int32 I = 0; I < 2; ++I)
	{
		const double X = 65.5+25*I;
		Tube(FName(TEXT("RadioKnob"), I+1), Brass, {X,-155,6}, {X,-152,6}, 3.5f);
	}
	Tube(TEXT("Aerial"), Dark, {91,-166,22}, {77,-166,63}, 0.42f);

	// The computer desk sits along the right wall, rotated 180 degrees to face into the room.
	auto PC = [](FVector Old) -> FVector { return {-Old.X, -72.0 - Old.Y, Old.Z}; };
	Part(TEXT("PCDesktop"), Wood, PC({-162,10,-2}), {64,116,4}, true);
	Part(TEXT("PCModestyPanel"), Wood, PC({-190,10,-24}), {3,110,40});
	for (int32 S : {-1,1})
	{
		Part(FName(TEXT("PCDeskEnd"), S+2), Wood, PC({-162,10+S*54.,-38.5}), {58,4,69}, true);
	}
	Part(TEXT("PCDeskMat"), Green, PC({-150,12,0.16}), {35,78,0.32});
	Part(TEXT("PCMonitorFoot"), Graphite, PC({-178,9,0.7}), {17,26,1.4});
	Part(TEXT("PCMonitorPost"), Dark, PC({-182,9,13}), {4,5,24});
	Part(TEXT("PCMonitor"), Graphite, PC({-178,9,27}), {4,58,34});
	Part(TEXT("PCScreen"), Display, PC({-175.94,9,27.5}), {0.14,55.1,31}, false, FRotator(0,180,0))->SetCastShadow(false);
	Part(TEXT("PCMonitorLed"), Led, PC({-175.9,-17,10.9}), {0.22,0.7,0.23});
	Light(TEXT("PCScreenLight"), PC({-155,13,26}), {0.46f,0.8f,1}, 24, 88, 16);

	// Compact tower with a recessed intake, drive tray and illuminated switch.
	Part(TEXT("PCTowerFoot"), Graphite, PC({-170,-34,0.7}), {35,16,1.4});
	Part(TEXT("PCTower"), Plastic, PC({-170,-34,21.4}), {40,19,40});
	Part(TEXT("PCSideSeam"), Dark, PC({-170,-24.46,21.4}), {38.2,0.1,38.2});
	Part(TEXT("PCSidePanel"), Plastic, PC({-170,-24.38,21.4}), {37.6,0.1,37.6});
	for (int32 I = 0; I < 9; ++I)
	{
		Part(FName(TEXT("PCIntake"), I+1), Graphite, PC({-163,-24.31,8.+I*1.1}), {14,0.12,0.48});
	}
	for (int32 I = 0; I < 2; ++I)
	{
		const double Z = 4.5+I*33.8;
		Tube(FName(TEXT("PCPanelScrew"), I+1), Dark, PC({-187,-24.35,Z}), PC({-187,-24.1,Z}), 0.9f);
		Part(FName(TEXT("PCUsbPort"), I+1), Dark, PC({-149,-35.-I*3,30}), {0.4,1.8,0.85});
	}
	Part(TEXT("PCFrontPanel"), Graphite, PC({-149.6,-34,21.4}), {1,18,39});
	Part(TEXT("PCDriveTray"), Plastic, PC({-149,-34,36.8}), {0.5,16,3.8});
	Part(TEXT("PCDiscSlot"), Graphite, PC({-148.7,-34,37}), {0.2,13,0.4});
	Tube(TEXT("PCPowerLight"), Led, PC({-149.1,-29,30}), PC({-148.7,-29,30}), 2.6f);
	Tube(TEXT("PCPowerButton"), Dark, PC({-148.7,-29,30}), PC({-148.45,-29,30}), 2.1f);
	for (int32 I = 0; I < 12; ++I)
	{
		Part(FName(TEXT("PCVent"), I+1), Dark, PC({-149,-34,5.5+I*1.6}), {0.45,15,0.65});
	}
	Tube(TEXT("PCDisplayCable"), Graphite, PC({-182,9,14}), PC({-185,9,1}), 0.6f);
	Tube(TEXT("PCCableRun"), Graphite, PC({-185,9,1}), PC({-191,-34,1}), 0.6f);

	// Staggered key rows, space bar, and a scroll wheel on the right-hand mouse.
	Part(TEXT("PCKeyboard"), Graphite, PC({-146,11,1.15}), {12,33,1.65});
	for (int32 Row = 0; Row < 5; ++Row)
	{
		for (int32 Col = 0; Col < 15; ++Col)
		{
			if (Row == 4 && Col > 4 && Col < 11) continue;
			const bool bSpace = Row == 4 && Col == 4;
			const double Y = 25.4-2.0*Col-0.25*Row-(bSpace ? 6 : 0);
			Part(FName(TEXT("PCKey"), 1+Row*15+Col), (Row == 0 && Col == 0) ? Green : Plastic,
				PC({-150.+Row*2,Y,2.35}), {1.78,bSpace ? 13.78 : 1.78,0.84});
		}
	}
	Part(TEXT("PCMouseBase"), Graphite, PC({-146,-16,0.72}), {10.6,6.2,0.8}, false, FRotator::ZeroRotator, CylinderMesh);
	Part(TEXT("PCMouse"), Plastic, PC({-146,-16,1.22}), {11,6.3,4.8}, false, FRotator::ZeroRotator, Globe.Object);
	Tube(TEXT("PCScrollWheel"), Graphite, PC({-149,-16.5,3.08}), PC({-149,-15.5,3.08}), 1.9f);
	Tube(TEXT("PCMouseCord"), Graphite, PC({-151,-16,1}), PC({-160,-15,0.57}), 0.36f);
	Tube(TEXT("PCMouseCordBend"), Graphite, PC({-160,-15,0.57}), PC({-171,-17,0.57}), 0.36f);
	Tube(TEXT("PCMouseCordRun"), Graphite, PC({-171,-17,0.57}), PC({-191,-34,1}), 0.36f);

	// Wool wall hanging, low bookcase, and a two-door wardrobe next to the hall door.
	Part(TEXT("WallKilim"), Kilim, {-195,-49,67}, {1.6,195,135});
	Tube(TEXT("RugRod"), Wood, {-195,-150,136}, {-195,52,136}, 2.6f);
	Part(TEXT("Bookcase"), Wood, {-180,117,-27}, {31,94,92}, true);
	for (int32 Row = 0; Row < 2; ++Row)
	{
		const double Base = -67+Row*43.;
		Part(FName(TEXT("BookShelf"), Row+1), Dark, {-164,117,Base+19}, {1.2,90,38});
		for (int32 I = 0; I < 16; ++I)
		{
			const double H = 22+((I*7+Row*3)%13);
			Part(FName(TEXT("Book"), 1+Row*16+I), I%3 == 0 ? Green : (I%3 == 1 ? Paper : Wood),
				{-162,75.75+I*5.5,Base+H/2}, {5,5.35,H});
		}
	}
	Part(TEXT("Wardrobe"), Wood, {-96,144,28}, {76,44,202}, true);
	for (int32 S : {-1,1})
	{
		Part(FName(TEXT("WardrobeDoor"), S+2), Wood, {-96+S*18.5,121,29}, {35.5,3,194});
		Tube(FName(TEXT("WardrobePull"), S+2), Brass, {-96+S*4.,118,28}, {-96+S*4.,118,43}, 1.5f);
	}
	Part(TEXT("HallFrame"), Wood, {0,165,29}, {103,4,204}, true);
	Part(TEXT("HallDoor"), Paint, {0,162,26}, {90,3,198});
	Part(TEXT("HallUpperPanel"), Green, {0,160,70}, {70,2,84});
	Part(TEXT("HallLowerPanel"), Green, {0,160,-21}, {70,2,65});
	Tube(TEXT("HallHandle"), Brass, {39,158,24}, {28,158,24}, 2.3f);

	// Chairs for the repair workbench and the PC desk.
	auto MakeChairSpace = [&](FVector Origin, double YawDeg)
	{
		const FRotator Yaw(0, YawDeg, 0);
		return [&, Origin, Yaw](FVector P) { return Origin + Yaw.RotateVector(P); };
	};
	auto ChairPart = [&](const auto& Xform, double YawDeg, FName Name, const FMaterial& Finish,
		FVector Centre, FVector Size, bool bSolid = false, FRotator LocalRot = FRotator::ZeroRotator, UStaticMesh* Shape = nullptr)
	{
		const FRotator WorldRot = (FRotator(0, YawDeg, 0).Quaternion() * LocalRot.Quaternion()).Rotator();
		return Part(Name, Finish, Xform(Centre), Size, bSolid, WorldRot, Shape);
	};

	// Repair desk chair: vintage walnut wooden study chair with green upholstered seat pad.
	{
		const double Yaw = -12.0;
		const auto Xf = MakeChairSpace({-86,-22,0}, Yaw);
		for (int32 S : {-1,1})
		{
			Tube(FName(TEXT("DeskChairFrontLeg"), S+2), Wood, Xf({S*18.,-17,-73}), Xf({S*17.,-16,-30}), 3.4f);
			Tube(FName(TEXT("DeskChairRearLeg"), S+2), Wood, Xf({S*18.,19,-73}), Xf({S*17.,17,-30}), 3.4f);
			Tube(FName(TEXT("DeskChairStile"), S+2), Wood, Xf({S*17.,17,-30}), Xf({S*17.,21,10}), 3.2f);
			Tube(FName(TEXT("DeskChairCap"), S+2), Brass, Xf({S*17.,21,10}), Xf({S*17.,21.1,11.2}), 3.2f);
			Tube(FName(TEXT("DeskChairStretcher"), S+2), Wood, Xf({S*17.6,-16.6,-56}), Xf({S*17.6,18.2,-56}), 2.2f);
		}
		Tube(TEXT("DeskChairCrossbar"), Wood, Xf({-17.6,1,-54}), Xf({17.6,1,-54}), 2.2f);
		ChairPart(Xf, Yaw, TEXT("DeskChairApron"), Wood, {0,0,-32}, {36,36,3.5});
		ChairPart(Xf, Yaw, TEXT("DeskChairSeat"), Wood, {0,0,-30}, {44,42,2.4}, true);
		ChairPart(Xf, Yaw, TEXT("DeskChairCushion"), Green, {0,0,-28.0}, {41,39,2.6});
		const FVector BackUp = FVector(0,4,40).GetSafeNormal();
		const FRotator BackRot = FRotationMatrix::MakeFromXZ(FVector(1,0,0), BackUp).Rotator();
		ChairPart(Xf, Yaw, TEXT("DeskChairTopRail"), Wood, {0,20.2,6.0}, {37,2.6,8.5}, false, BackRot);
		ChairPart(Xf, Yaw, TEXT("DeskChairMidRail"), Wood, {0,18.7,-8.5}, {35,2.2,6.5}, false, BackRot);
		const double SpindleXs[] = {-9.0, 0.0, 9.0};
		for (int32 I = 0; I < 3; ++I)
		{
			Tube(FName(TEXT("DeskChairSpindle"), I+1), Wood,
				Xf({SpindleXs[I],17,-28}), Xf({SpindleXs[I],20.2,6}), 1.8f);
		}
	}

	// PC desk chair: vintage dark-metal and charcoal-vinyl 5-star swivel office chair.
	{
		const double Yaw = 14.0;
		const auto Xf = MakeChairSpace({104,-82,0}, Yaw);
		ChairPart(Xf, Yaw, TEXT("PCChairHub"), Dark, {0,0,-66}, {6,6,6}, false, FRotator::ZeroRotator, CylinderMesh);
		for (int32 I = 0; I < 5; ++I)
		{
			const double A = I*2.0*UE_DOUBLE_PI/5.0;
			const double CA = cos(A);
			const double SA = sin(A);
			Tube(FName(TEXT("PCChairBaseLeg"), I+1), Dark, Xf({0,0,-66}), Xf({27*CA,27*SA,-69.5}), 2.8f);
			Tube(FName(TEXT("PCChairCasterStem"), I+1), Dark, Xf({26*CA,26*SA,-69.2}), Xf({26*CA,26*SA,-71.0}), 1.4f);
			const FRotator WheelRot = FRotationMatrix::MakeFromZ(FVector(-SA,CA,0)).Rotator();
			ChairPart(Xf, Yaw, FName(TEXT("PCChairWheel"), I+1), Graphite,
				{26*CA,26*SA,-70.75}, {4.5,4.5,2.4}, false, WheelRot, CylinderMesh);
		}
		Tube(TEXT("PCChairColumn"), Dark, Xf({0,0,-66}), Xf({0,0,-45}), 4.8f);
		Tube(TEXT("PCChairPiston"), Dark, Xf({0,0,-45}), Xf({0,0,-32}), 3.0f);
		ChairPart(Xf, Yaw, TEXT("PCChairMech"), Dark, {0,0,-32.5}, {16,14,4.5});
		Tube(TEXT("PCChairLever"), Dark, Xf({0,7,-33}), Xf({0,20,-33}), 1.0f);
		ChairPart(Xf, Yaw, TEXT("PCChairPaddle"), Graphite, {0,20.5,-33}, {4.5,2.5,1.0});
		ChairPart(Xf, Yaw, TEXT("PCChairSeatShell"), Dark, {0,0,-30.5}, {44,46,2.2}, true);
		ChairPart(Xf, Yaw, TEXT("PCChairSeatCushion"), Graphite, {0,0,-28.0}, {43,45,4.5});
		const FVector PCBackUp = FVector(-3.2,0,34.5).GetSafeNormal();
		const FRotator PCBackRot = FRotationMatrix::MakeFromYZ(FVector(0,1,0), PCBackUp).Rotator();
		Tube(TEXT("PCChairSpineHoriz"), Dark, Xf({-8,0,-32.5}), Xf({-24,0,-32.5}), 3.2f);
		Tube(TEXT("PCChairSpineVert"), Dark, Xf({-24,0,-32.5}), Xf({-27.2,0,2.0}), 3.2f);
		ChairPart(Xf, Yaw, TEXT("PCChairBackShell"), Dark, {-26.8,0,-4.0}, {2.2,41,34}, false, PCBackRot);
		ChairPart(Xf, Yaw, TEXT("PCChairBackCushion"), Graphite, {-24.6,0,-4.0}, {4.2,40,32}, false, PCBackRot);
		for (int32 S : {-1,1})
		{
			Tube(FName(TEXT("PCChairArmPost"), S+2), Dark, Xf({-2,S*22.,-31}), Xf({-2,S*24.,-12}), 2.4f);
			ChairPart(Xf, Yaw, FName(TEXT("PCChairArmPad"), S+2), Graphite, {1,S*24.,-11}, {28,4.8,2.6});
		}
	}

	// A single warm pool of light next to the cold window.
	Tube(TEXT("SconceBracket"), Brass, {174,-167,102}, {174,-146,102}, 2);
	Tube(TEXT("SconceStem"), Brass, {174,-146,102}, {174,-146,93}, 4);
	Part(TEXT("OpalGlass"), Glow, {174,-146,85}, {17,17,19}, false, FRotator::ZeroRotator, Globe.Object);
	Light(TEXT("LvivSconce"), {174,-139,85}, {1,0.46f,0.17f}, 46, 132, 12);
	Tube(TEXT("CeilingRose"), Paint, {0,45,180}, {0,45,185}, 26);
	Tube(TEXT("PendantCord"), Dark, {0,45,160}, {0,45,180}, 1.1f);
	Tube(TEXT("PendantCap"), Brass, {0,45,154}, {0,45,161}, 8);
	Part(TEXT("PendantGlass"), Glow, {0,45,150}, {35,35,18}, false, FRotator::ZeroRotator, Globe.Object);
}
