// Copyright Epic Games, Inc. All Rights Reserved.

#include "Circuit/CircuitGraphComponent.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const FName NetGND(TEXT("/GND"));
	const FName NetVCC(TEXT("/VCC"));
	const FName Net9V(TEXT("/+9V"));
	const FName NetExpVideo(TEXT("/EXP-VIDEO"));
	const FName NetVideo(TEXT("/VIDEO"));
	const FName NetSysClk(TEXT("/SYSTEM-CLK"));
	const FName NetCpuClk(TEXT("/CPU-CLK"));
	const FName NetSound1(TEXT("/SOUND-1"));
	const FName NetSound2(TEXT("/SOUND-2"));
	const FName NetM2(TEXT("/M2"));
	const FName NetPpuClk(TEXT("/PPU-CLK"));
	const FName NetALE(TEXT("/ALE"));
	const FName NetCicToMb(TEXT("/CIC-TO-MB"));

	// ASUS ROG STRIX Z790-E GAMING WIFI net constants
	const FName AsusGND(TEXT("GND"));
	const FName Asus12V(TEXT("+12V_ATX"));
	const FName Asus5VSB(TEXT("+5V_SB"));
	const FName Asus5V(TEXT("+5V_MAIN"));
	const FName Asus3V3SB(TEXT("+3V3_SB"));
	const FName Asus3V3(TEXT("+3V3_MAIN"));
	const FName Asus1V8(TEXT("+1V8_PCH"));
	const FName Asus1V1(TEXT("+1V1_VDDQ"));
	const FName AsusVCore(TEXT("VCORE"));
	const FName AsusVCCSA(TEXT("VCCSA"));
	const FName AsusVBat(TEXT("VBAT_3V"));
	const FName AsusRTC(TEXT("RTC_VCC"));
	const FName AsusPwrOk(TEXT("PWR_OK"));
	const FName AsusPsOn(TEXT("PS_ON#"));
	const FName AsusClk100M(TEXT("CLK_100M_BCLK"));
	const FName AsusClk25M(TEXT("CLK_25M_LAN"));
	const FName AsusClk24M(TEXT("CLK_24M_PCH"));
	const FName AsusClk32K(TEXT("CLK_32K_RTC"));
	const FName AsusSpiClk(TEXT("SPI_CLK"));
	const FName AsusPwmSw(TEXT("PWM_SW_PH1"));
}

UCircuitGraphComponent::UCircuitGraphComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	InitializeDefaultMotherboardCircuit();
}

void UCircuitGraphComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Components.Num() < 50)
	{
		InitializeDefaultMotherboardCircuit();
	}
	else
	{
		// Placed actors can carry power and fault state from an older saved level.
		ResetToWorkingCondition();
	}
}

EBoardComponentType UCircuitGraphComponent::MapCategoryToType(const FString& Category)
{
	if (Category == TEXT("resistor") || Category == TEXT("resistor_array") || Category == TEXT("asus_smd_resistor")) return EBoardComponentType::Resistor;
	if (Category == TEXT("cap_electrolytic") || Category == TEXT("asus_solid_cap")) return EBoardComponentType::ElectrolyticCapacitor;
	if (Category == TEXT("cap_ceramic") || Category == TEXT("cap_trimmer") || Category == TEXT("asus_smd_cap")) return EBoardComponentType::SMDCapacitor;
	if (Category == TEXT("asus_smd_fuse")) return EBoardComponentType::Fuse;
	if (Category == TEXT("inductor") || Category == TEXT("asus_choke")) return EBoardComponentType::Inductor;
	if (Category == TEXT("transistor") || Category == TEXT("asus_drmos")) return EBoardComponentType::MOSFET;
	if (Category == TEXT("asus_test_pad")) return EBoardComponentType::TestPad;
	if (Category == TEXT("asus_ddr5") || Category == TEXT("asus_pcie_x16") || Category == TEXT("asus_pcie_x1") || Category == TEXT("asus_lga1700")) return EBoardComponentType::SlotOrSocket;
	if (Category.StartsWith(TEXT("ic_dip")) || Category == TEXT("asus_ic_qfp") || Category == TEXT("asus_ic_soic8")) return EBoardComponentType::ICChip;
	if (Category.StartsWith(TEXT("conn_")) || Category == TEXT("asus_atx24") || Category == TEXT("asus_eps8") || Category == TEXT("asus_sata") || Category == TEXT("asus_usb_header")) return EBoardComponentType::Connector;
	return EBoardComponentType::ICChip;
}

FName UCircuitGraphComponent::GetGroundNetName() const
{
	return (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? AsusGND : NetGND;
}

void UCircuitGraphComponent::InitializeDefaultMotherboardCircuit()
{
	if (LoadBoardProfile(ActiveBoardProfile))
	{
		return;
	}

	// Minimal safe fallback only if JSON file is missing
	Nets.Empty();
	Components.Empty();
	const FName GndName = GetGroundNetName();
	FCircuitNet Gnd; Gnd.NetName = GndName; Gnd.bIsGround = true; Nets.Add(GndName, Gnd);
	FCircuitNet Vcc; Vcc.NetName = NetVCC; Vcc.NominalVoltage = 5.0f; Nets.Add(NetVCC, Vcc);
	FCircuitNet V9;  V9.NetName = Net9V; V9.NominalVoltage = 9.0f; V9.bIsPowerSource = true; Nets.Add(Net9V, V9);
	ResetToWorkingCondition();
}

bool UCircuitGraphComponent::LoadBoardProfile(EMotherboardProfile Profile)
{
	ActiveBoardProfile = Profile;
	if (Profile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		return LoadFromASUSJson();
	}
	return LoadFromNESJson();
}

bool UCircuitGraphComponent::LoadFromASUSJson()
{
	ActiveBoardProfile = EMotherboardProfile::ASUS_ROG_Z790;
	const FString JsonPath = FPaths::ProjectContentDir() / TEXT("Data/ASUS_ROG_Z790.json");
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *JsonPath))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CircuitGraph] Missing ASUS schematic JSON at %s"), *JsonPath);
		return false;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[CircuitGraph] Failed to parse ASUS JSON at %s"), *JsonPath);
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* CompsArr = nullptr;
	if (!Root->TryGetArrayField(TEXT("components"), CompsArr) || !CompsArr)
	{
		return false;
	}

	Nets.Empty();
	Components.Empty();

	auto EnsureNet = [this](const FName& Name)
	{
		if (Name.IsNone()) return;
		if (!Nets.Contains(Name))
		{
			FCircuitNet N;
			N.NetName = Name;
			N.bIsGround = (Name == AsusGND);
			N.bIsPowerSource = (Name == Asus12V || Name == Asus5VSB || Name == Asus5V || Name == AsusVBat);
			if (Name == Asus12V) N.NominalVoltage = 12.05f;
			else if (Name == Asus5VSB) N.NominalVoltage = 5.05f;
			else if (Name == Asus5V) N.NominalVoltage = 5.02f;
			else if (Name == Asus3V3SB) N.NominalVoltage = 3.30f;
			else if (Name == Asus3V3) N.NominalVoltage = 3.31f;
			else if (Name == Asus1V8) N.NominalVoltage = 1.80f;
			else if (Name == Asus1V1) N.NominalVoltage = 1.10f;
			else if (Name == AsusVCore) N.NominalVoltage = 1.24f;
			else if (Name == AsusVCCSA) N.NominalVoltage = 1.05f;
			else if (Name == AsusVBat) N.NominalVoltage = 3.02f;
			Nets.Add(Name, N);
		}
	};

	EnsureNet(AsusGND);
	EnsureNet(Asus12V);
	EnsureNet(Asus5VSB);
	EnsureNet(Asus5V);
	EnsureNet(Asus3V3SB);
	EnsureNet(Asus3V3);
	EnsureNet(Asus1V8);
	EnsureNet(Asus1V1);
	EnsureNet(AsusVCore);
	EnsureNet(AsusVCCSA);
	EnsureNet(AsusVBat);
	EnsureNet(AsusRTC);

	for (const TSharedPtr<FJsonValue>& Val : *CompsArr)
	{
		const TSharedPtr<FJsonObject> Obj = Val->AsObject();
		if (!Obj.IsValid()) continue;

		FBoardComponentSpec Spec;
		const FString RefStr = Obj->GetStringField(TEXT("ref"));
		const FString ValStr = Obj->GetStringField(TEXT("value"));
		const FString CatStr = Obj->GetStringField(TEXT("category"));
		const float ResOhm = static_cast<float>(Obj->GetNumberField(TEXT("resistance_ohms")));

		Spec.Designator = FName(*RefStr);
		Spec.ValueString = ValStr;
		Spec.DisplayName = FString::Printf(TEXT("%s (%s)"), *RefStr, *ValStr);
		Spec.ComponentType = MapCategoryToType(CatStr);
		Spec.NominalResistanceOhms = (ResOhm > 0.0f) ? ResOhm : 1e7f;
		Spec.bIsInstalled = true;
		Spec.CapacitanceFarads = 0.0f;

		if (CatStr == TEXT("asus_solid_cap") || CatStr == TEXT("asus_smd_cap"))
		{
			Spec.CapacitanceFarads = ParseCapacitanceFarads(ValStr);
		}

		const TArray<TSharedPtr<FJsonValue>>* PinsArr = nullptr;
		if (Obj->TryGetArrayField(TEXT("pins"), PinsArr) && PinsArr)
		{
			for (const TSharedPtr<FJsonValue>& PV : *PinsArr)
			{
				const TSharedPtr<FJsonObject> PO = PV->AsObject();
				if (!PO.IsValid()) continue;
				const FName PinName(*PO->GetStringField(TEXT("pin")));
				const FString NetStr = PO->GetStringField(TEXT("net"));
				const FName NetName = NetStr.IsEmpty() ? NAME_None : FName(*NetStr);
				Spec.PinNames.Add(PinName);
				Spec.PinNets.Add(NetName);
				if (!NetName.IsNone()) EnsureNet(NetName);
			}
		}

		if (Spec.PinNets.Num() >= 1) Spec.NetA = Spec.PinNets[0];
		if (Spec.PinNets.Num() >= 2)
		{
			Spec.NetB = Spec.PinNets[1];
			for (const FName& N : Spec.PinNets)
			{
				if (!N.IsNone() && N != Spec.NetA)
				{
					Spec.NetB = N;
					break;
				}
			}
		}

		if (CatStr == TEXT("asus_smd_resistor") && RefStr != TEXT("PD1"))
		{
			Spec.VisualNotes = FString::Printf(TEXT("0603 SMD resistor — nominal %.0f ohm"), ResOhm);
		}
		else if (CatStr == TEXT("asus_smd_fuse"))
		{
			Spec.VisualNotes = TEXT("Surface-mount polyfuse — check continuity (< 0.2 ohm)");
		}
		else if (RefStr == TEXT("PD1"))
		{
			Spec.VisualNotes = TEXT("BAT54C dual Schottky CMOS diode (VBAT_3V -> RTC_VCC)");
		}
		else if (CatStr == TEXT("asus_vrm_io") || CatStr == TEXT("asus_vrm_top") || CatStr == TEXT("asus_pch_armor") || CatStr == TEXT("asus_m2_heatsink"))
		{
			Spec.VisualNotes = TEXT("Anodized aluminum heatsink armor — grounded to chassis GND");
		}
		else if (RefStr == TEXT("BAT1"))
		{
			Spec.VisualNotes = TEXT("CR2032 3V lithium CMOS coin cell (always live)");
		}
		else
		{
			Spec.VisualNotes = TEXT("Nominal — clean lead-free SMD solder joints");
		}

		Components.Add(Spec);
	}

	ResetToWorkingCondition();
	UE_LOG(LogTemp, Log, TEXT("[CircuitGraph] Loaded ASUS ROG Z790 schematic: %d components, %d nets"), Components.Num(), Nets.Num());
	return true;
}

bool UCircuitGraphComponent::LoadFromNESJson()
{
	const FString JsonPath = FPaths::ProjectContentDir() / TEXT("Data/NES_CPU_07.json");
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *JsonPath))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CircuitGraph] Missing NES schematic JSON at %s"), *JsonPath);
		return false;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[CircuitGraph] Failed to parse NES JSON at %s"), *JsonPath);
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* CompsArr = nullptr;
	if (!Root->TryGetArrayField(TEXT("components"), CompsArr) || !CompsArr)
	{
		return false;
	}

	Nets.Empty();
	Components.Empty();

	auto EnsureNet = [this](const FName& Name)
	{
		if (Name.IsNone()) return;
		if (!Nets.Contains(Name))
		{
			FCircuitNet N;
			N.NetName = Name;
			N.bIsGround = (Name == NetGND);
			N.bIsPowerSource = (Name == Net9V);
			if (Name == Net9V) N.NominalVoltage = 9.4f;
			else if (Name == NetVCC) N.NominalVoltage = 5.0f;
			Nets.Add(Name, N);
		}
	};

	EnsureNet(NetGND);
	EnsureNet(Net9V);
	EnsureNet(NetVCC);

	for (const TSharedPtr<FJsonValue>& Val : *CompsArr)
	{
		const TSharedPtr<FJsonObject> Obj = Val->AsObject();
		if (!Obj.IsValid()) continue;

		FBoardComponentSpec Spec;
		const FString RefStr = Obj->GetStringField(TEXT("ref"));
		const FString ValStr = Obj->GetStringField(TEXT("value"));
		const FString CatStr = Obj->GetStringField(TEXT("category"));
		const float ResOhm = static_cast<float>(Obj->GetNumberField(TEXT("resistance_ohms")));

		Spec.Designator = FName(*RefStr);
		Spec.ValueString = ValStr;
		Spec.DisplayName = FString::Printf(TEXT("%s (%s)"), *RefStr, *ValStr);
		Spec.ComponentType = MapCategoryToType(CatStr);
		Spec.NominalResistanceOhms = (ResOhm > 0.0f) ? ResOhm : 1e7f;
		Spec.bIsInstalled = true;
		Spec.CapacitanceFarads = 0.0f;

		if (CatStr == TEXT("cap_electrolytic") || CatStr == TEXT("cap_ceramic") || CatStr == TEXT("cap_trimmer"))
		{
			if (ValStr.Contains(TEXT("DNP"), ESearchCase::IgnoreCase))
			{
				Spec.bIsInstalled = false;
			}
			else
			{
				Spec.CapacitanceFarads = ParseCapacitanceFarads(ValStr);
			}
		}

		const TArray<TSharedPtr<FJsonValue>>* PinsArr = nullptr;
		if (Obj->TryGetArrayField(TEXT("pins"), PinsArr) && PinsArr)
		{
			for (const TSharedPtr<FJsonValue>& PV : *PinsArr)
			{
				const TSharedPtr<FJsonObject> PO = PV->AsObject();
				if (!PO.IsValid()) continue;
				const FString PinNum = PO->GetStringField(TEXT("pin"));
				const FString NetStr = PO->GetStringField(TEXT("net"));
				const FName PinName(*PinNum);
				const FName NetName = NetStr.IsEmpty() ? NAME_None : FName(*NetStr);
				Spec.PinNames.Add(PinName);
				Spec.PinNets.Add(NetName);
				if (!NetName.IsNone())
				{
					EnsureNet(NetName);
				}
			}
		}

		if (Spec.PinNets.Num() >= 1) Spec.NetA = Spec.PinNets[0];
		if (Spec.PinNets.Num() >= 2)
		{
			// Pick second distinct non-empty net when available
			Spec.NetB = Spec.PinNets[1];
			for (const FName& N : Spec.PinNets)
			{
				if (!N.IsNone() && N != Spec.NetA)
				{
					Spec.NetB = N;
					break;
				}
			}
		}

		if (RefStr.StartsWith(TEXT("R")) && !RefStr.StartsWith(TEXT("RA")))
		{
			Spec.VisualNotes = FString::Printf(TEXT("Carbon film axial resistor — nominal %.0f ohm"), ResOhm);
		}
		else if (Spec.Designator == TEXT("P3"))
		{
			Spec.VisualNotes = TEXT("Alps RF Modulator + internal 7805 5V regulator (Pin 4 = /+9V, Pin 3 = /VCC, Pin 6 = /GND)");
		}
		else
		{
			Spec.VisualNotes = TEXT("Nominal — clean solder joints & leads");
		}

		Components.Add(Spec);
	}

	ResetToWorkingCondition();
	UE_LOG(LogTemp, Log, TEXT("[CircuitGraph] Loaded NES-001 schematic: %d components, %d nets"), Components.Num(), Nets.Num());
	return true;
}

bool UCircuitGraphComponent::IsComponentActive(FName Designator) const
{
	if (const FBoardComponentSpec* Spec = FindSpecPtr(Designator))
	{
		return Spec->bIsInstalled && Spec->ActiveFault != EFaultMode::OpenCircuit && Spec->ActiveFault != EFaultMode::CrackedTrace;
	}
	return false;
}

float UCircuitGraphComponent::ParseCapacitanceFarads(const FString& ValueStr)
{
	FString S = ValueStr.TrimStartAndEnd();
	if (S.IsEmpty())
	{
		return 0.0f;
	}

	// EIA 3-digit ceramic code such as "103-25" -> 10 * 10^3 pF = 10 nF
	if (S.Len() >= 3 && FChar::IsDigit(S[0]) && FChar::IsDigit(S[1]) && FChar::IsDigit(S[2]))
	{
		const bool bHasEiaSuffix = (S.Len() == 3) || (S[3] == TEXT('-')) || (S[3] == TEXT(' '));
		if (bHasEiaSuffix)
		{
			const int32 Sig = (S[0] - TEXT('0')) * 10 + (S[1] - TEXT('0'));
			const int32 Mul = (S[2] - TEXT('0'));
			return static_cast<float>(Sig * FMath::Pow(10.0, Mul) * 1.0e-12);
		}
	}

	// Extract leading numeric prefix
	int32 Pos = 0;
	while (Pos < S.Len() && (FChar::IsDigit(S[Pos]) || S[Pos] == TEXT('.')))
	{
		++Pos;
	}
	if (Pos == 0)
	{
		return 0.0f;
	}
	const double Num = FCString::Atod(*S.Left(Pos));
	const FString Unit = S.Mid(Pos).TrimStartAndEnd().ToLower();

	if (Unit.StartsWith(TEXT("uf")) || Unit.StartsWith(TEXT("mf")))
	{
		return static_cast<float>(Num * 1.0e-6);
	}
	if (Unit.StartsWith(TEXT("nf")))
	{
		return static_cast<float>(Num * 1.0e-9);
	}
	if (Unit.StartsWith(TEXT("pf")))
	{
		return static_cast<float>(Num * 1.0e-12);
	}
	return 0.0f;
}

void UCircuitGraphComponent::BuildPassiveEdges(TArray<FMNAEdge>& OutEdges) const
{
	OutEdges.Reset();

	if (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		for (const FBoardComponentSpec& Spec : Components)
		{
			if (!Spec.bIsInstalled) continue;
			const FString RefStr = Spec.Designator.ToString();

			if (Spec.ActiveFault == EFaultMode::ShortToGround)
			{
				const FName A = !Spec.NetA.IsNone() ? Spec.NetA : Asus3V3;
				const FName B = (!Spec.NetB.IsNone() && Spec.NetB != A) ? Spec.NetB : AsusGND;
				OutEdges.Add({ A, B, 0.18 });
				continue;
			}
			if (Spec.ActiveFault == EFaultMode::OpenCircuit || Spec.ActiveFault == EFaultMode::CrackedTrace)
			{
				continue;
			}

			if (RefStr.StartsWith(TEXT("PR")) || RefStr.StartsWith(TEXT("PL")) || RefStr.StartsWith(TEXT("PF")))
			{
				if (!Spec.NetA.IsNone() && !Spec.NetB.IsNone() && Spec.NetA != Spec.NetB)
				{
					OutEdges.Add({ Spec.NetA, Spec.NetB, FMath::Max(0.02, static_cast<double>(Spec.NominalResistanceOhms)) });
				}
				continue;
			}
			if (Spec.ComponentType == EBoardComponentType::ElectrolyticCapacitor || Spec.ComponentType == EBoardComponentType::SMDCapacitor)
			{
				if (!Spec.NetA.IsNone() && !Spec.NetB.IsNone() && Spec.NetA != Spec.NetB)
				{
					OutEdges.Add({ Spec.NetA, Spec.NetB, (Spec.ActiveFault == EFaultMode::DegradedHighESR) ? 85.0 : 1.0e7 });
				}
			}
		}

		// Quiescent power rail loads across modern ATX silicon
		if (IsComponentActive(TEXT("CPU1"))) OutEdges.Add({ AsusVCore, AsusGND, 45.0 });
		if (IsComponentActive(TEXT("U_PCH")))
		{
			OutEdges.Add({ Asus1V8, AsusGND, 220.0 });
			OutEdges.Add({ Asus3V3, AsusGND, 480.0 });
		}
		if (IsComponentActive(TEXT("U_SIO"))) OutEdges.Add({ Asus3V3SB, AsusGND, 1100.0 });
		if (IsComponentActive(TEXT("U_LAN"))) OutEdges.Add({ Asus3V3, AsusGND, 650.0 });
		if (IsComponentActive(TEXT("U_AUD"))) OutEdges.Add({ Asus5V, AsusGND, 520.0 });
		if (IsComponentActive(TEXT("U_BIOS"))) OutEdges.Add({ Asus3V3SB, AsusGND, 3200.0 });
		if (IsComponentActive(TEXT("PU1"))) OutEdges.Add({ Asus5V, AsusGND, 880.0 });
		if (IsComponentActive(TEXT("PU3"))) OutEdges.Add({ Asus5VSB, AsusGND, 950.0 });
		OutEdges.Add({ Asus12V, AsusGND, 1200.0 });
		OutEdges.Add({ Asus1V1, AsusGND, 180.0 });
		return;
	}

	for (const FBoardComponentSpec& Spec : Components)
	{
		if (!Spec.bIsInstalled)
		{
			continue;
		}
		const FString RefStr = Spec.Designator.ToString();

		// Faulted capacitor / component short to ground (or between pins)
		if (Spec.ActiveFault == EFaultMode::ShortToGround)
		{
			const FName A = !Spec.NetA.IsNone() ? Spec.NetA : NetVCC;
			const FName B = (!Spec.NetB.IsNone() && Spec.NetB != A) ? Spec.NetB : NetGND;
			OutEdges.Add({ A, B, 0.20 });
			continue;
		}
		if (Spec.ActiveFault == EFaultMode::OpenCircuit || Spec.ActiveFault == EFaultMode::CrackedTrace)
		{
			continue;
		}

		// Resistor arrays (common pin 1 -> every other pin)
		if (RefStr.StartsWith(TEXT("RA")) && Spec.PinNets.Num() >= 2)
		{
			const FName Common = Spec.PinNets[0];
			const double R = FMath::Max(1.0, static_cast<double>(Spec.NominalResistanceOhms));
			for (int32 i = 1; i < Spec.PinNets.Num(); ++i)
			{
				const FName Other = Spec.PinNets[i];
				if (!Common.IsNone() && !Other.IsNone() && Common != Other)
				{
					OutEdges.Add({ Common, Other, R });
				}
			}
			continue;
		}

		// Diode protection arrays (DA1-DA4) are directional ESD clamps — modeled in BuildDiodeJunctions(), not symmetric resistors.
		if (RefStr.StartsWith(TEXT("DA")))
		{
			continue;
		}

		// 2-pin axial resistors (R1..R19) & inductors (FC1, FC2)
		if ((RefStr.StartsWith(TEXT("R")) || RefStr.StartsWith(TEXT("FC"))) && !RefStr.StartsWith(TEXT("RA")))
		{
			if (!Spec.NetA.IsNone() && !Spec.NetB.IsNone() && Spec.NetA != Spec.NetB)
			{
				OutEdges.Add({ Spec.NetA, Spec.NetB, FMath::Max(0.05, static_cast<double>(Spec.NominalResistanceOhms)) });
			}
			continue;
		}

		// Discrete Zener diodes (D1, D2): directional junctions in BuildDiodeJunctions(), high reverse leakage in DC solver.
		if (RefStr.StartsWith(TEXT("D")) && !RefStr.StartsWith(TEXT("DA")))
		{
			if (!Spec.NetA.IsNone() && !Spec.NetB.IsNone() && Spec.NetA != Spec.NetB)
			{
				OutEdges.Add({ Spec.NetA, Spec.NetB, 1.0e7 });
			}
			continue;
		}

		// Healthy capacitors: very high DC leakage resistance; degraded high-ESR leaks ~85 ohm
		if (Spec.ComponentType == EBoardComponentType::ElectrolyticCapacitor || Spec.ComponentType == EBoardComponentType::SMDCapacitor)
		{
			if (!Spec.NetA.IsNone() && !Spec.NetB.IsNone() && Spec.NetA != Spec.NetB)
			{
				OutEdges.Add({ Spec.NetA, Spec.NetB, (Spec.ActiveFault == EFaultMode::DegradedHighESR) ? 85.0 : 1.0e7 });
			}
		}
	}

	// Per-IC quiescent /VCC -> /GND loads (parallel total ~151.3 ohms when all 10 ICs are installed)
	struct FICLoad { const TCHAR* Ref; double Ohms; };
	static const FICLoad ICLoads[] = {
		{ TEXT("U6"), 520.0 },
		{ TEXT("U5"), 520.0 },
		{ TEXT("U1"), 1800.0 },
		{ TEXT("U4"), 1800.0 },
		{ TEXT("U9"), 2200.0 },
		{ TEXT("U10"), 3200.0 },
		{ TEXT("U2"), 4500.0 },
		{ TEXT("U3"), 4500.0 },
		{ TEXT("U7"), 4500.0 },
		{ TEXT("U8"), 4500.0 },
	};
	for (const FICLoad& Load : ICLoads)
	{
		if (IsComponentActive(Load.Ref))
		{
			OutEdges.Add({ NetVCC, NetGND, Load.Ohms });
		}
	}
}

void UCircuitGraphComponent::BuildDiodeJunctions(TArray<FDiodeJunction>& OutJunctions) const
{
	OutJunctions.Reset();

	if (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		// PD1 BAT54C Schottky diode from CMOS battery to RTC rail
		if (IsComponentActive(TEXT("PD1")))
		{
			OutJunctions.Add({ AsusVBat, AsusRTC, 0.28f });
		}
		// DrMOS body diodes
		if (IsComponentActive(TEXT("PQ1")))
		{
			OutJunctions.Add({ AsusGND, AsusVCore, 0.48f });
			OutJunctions.Add({ AsusVCore, Asus12V, 0.52f });
		}
		// ESD clamping diodes on modern controllers
		const TCHAR* EsdICs[] = { TEXT("U_SIO"), TEXT("U_LAN"), TEXT("U_AUD"), TEXT("U_BIOS"), TEXT("U_PCH") };
		for (const TCHAR* Ref : EsdICs)
		{
			if (const FBoardComponentSpec* Spec = FindSpecPtr(Ref))
			{
				if (!Spec->bIsInstalled) continue;
				TSet<FName> Seen;
				for (const FName& N : Spec->PinNets)
				{
					if (!N.IsNone() && N != AsusGND && N != Asus3V3 && N != Asus5V && N != Asus12V && !Seen.Contains(N))
					{
						Seen.Add(N);
						OutJunctions.Add({ AsusGND, N, 0.58f });
						OutJunctions.Add({ N, Asus3V3, 0.60f });
					}
				}
			}
		}
		return;
	}

	auto IsValidSignalNet = [](FName N) -> bool
	{
		return !N.IsNone() && N != NetVCC && N != NetGND && !N.ToString().StartsWith(TEXT("unconnected-"));
	};

	for (const FBoardComponentSpec& Spec : Components)
	{
		if (!Spec.bIsInstalled || Spec.ActiveFault == EFaultMode::OpenCircuit || Spec.ActiveFault == EFaultMode::CrackedTrace)
		{
			continue;
		}
		const FString RefStr = Spec.Designator.ToString();

		// D1, D2: 1N5231B 5.1V Zener diodes (anode = /GND, cathode = signal pin)
		if ((RefStr == TEXT("D1") || RefStr == TEXT("D2")) && !Spec.NetA.IsNone())
		{
			OutJunctions.Add({ NetGND, Spec.NetA, 0.64f });
			continue;
		}

		// DA1-DA4: DAN601 / UPA64H ESD protection diode arrays
		if (RefStr.StartsWith(TEXT("DA")))
		{
			TSet<FName> SeenNets;
			for (const FName& N : Spec.PinNets)
			{
				if (IsValidSignalNet(N) && !SeenNets.Contains(N))
				{
					SeenNets.Add(N);
					OutJunctions.Add({ NetGND, N, 0.62f });
					OutJunctions.Add({ N, NetVCC, 0.62f });
				}
			}
			continue;
		}

		// Q1: 2SA937 PNP transistor (E=/EXP-VIDEO, C=/GND, B=Net-(Q1-B))
		if (RefStr == TEXT("Q1"))
		{
			const FName BaseNet(TEXT("Net-(Q1-B)"));
			OutJunctions.Add({ NetExpVideo, BaseNet, 0.66f });
			OutJunctions.Add({ NetGND, BaseNet, 0.65f });
			continue;
		}

		// Q2: 2SC2021 NPN transistor (E=/GND, C=Net-(Q2-C), B=Net-(Q2-B))
		if (RefStr == TEXT("Q2"))
		{
			const FName BaseNet(TEXT("Net-(Q2-B)"));
			const FName CollNet(TEXT("Net-(Q2-C)"));
			OutJunctions.Add({ BaseNet, NetGND, 0.67f });
			OutJunctions.Add({ BaseNet, CollNet, 0.66f });
			continue;
		}

		// Q3: 2SC2021 NPN transistor (E=/SYSTEM-CLK, C=/VCC, B=Net-(Q2-C))
		if (RefStr == TEXT("Q3"))
		{
			const FName BaseNet(TEXT("Net-(Q2-C)"));
			OutJunctions.Add({ BaseNet, NetSysClk, 0.67f });
			OutJunctions.Add({ BaseNet, NetVCC, 0.66f });
			continue;
		}

		// IC ESD protection / substrate clamping diodes on all 10 DIP ICs (U1-U10)
		if (Spec.ComponentType == EBoardComponentType::ICChip && RefStr.StartsWith(TEXT("U")))
		{
			float VfGnd = 0.58f;
			bool bHasVccClamp = true;
			if (RefStr == TEXT("U5") || RefStr == TEXT("U6"))
			{
				VfGnd = 0.54f; // NMOS RP2C02 / RP2A03
				bHasVccClamp = false;
			}
			else if (RefStr == TEXT("U9"))
			{
				VfGnd = 0.64f; // 74LS04 bipolar TTL
				bHasVccClamp = false;
			}

			TSet<FName> SeenNets;
			for (const FName& N : Spec.PinNets)
			{
				if (IsValidSignalNet(N) && !SeenNets.Contains(N))
				{
					SeenNets.Add(N);
					OutJunctions.Add({ NetGND, N, VfGnd });
					if (bHasVccClamp)
					{
						OutJunctions.Add({ N, NetVCC, 0.60f });
					}
				}
			}
		}
	}
}

void UCircuitGraphComponent::BuildCapacitiveEdges(TArray<FCapEdge>& OutCaps) const
{
	OutCaps.Reset();
	for (const FBoardComponentSpec& Spec : Components)
	{
		if (!Spec.bIsInstalled || Spec.CapacitanceFarads <= 0.0f)
		{
			continue;
		}
		if (Spec.ActiveFault != EFaultMode::None && Spec.ActiveFault != EFaultMode::DegradedHighESR)
		{
			continue;
		}
		if (!Spec.NetA.IsNone() && !Spec.NetB.IsNone() && Spec.NetA != Spec.NetB)
		{
			const double Scale = (Spec.ActiveFault == EFaultMode::DegradedHighESR) ? 0.15 : 1.0;
			OutCaps.Add({ Spec.NetA, Spec.NetB, static_cast<double>(Spec.CapacitanceFarads) * Scale });
		}
	}
}

bool UCircuitGraphComponent::SolveLinearSystem(TArray<double>& A, TArray<double>& B, int32 N, TArray<double>& OutX)
{
	OutX.Init(0.0, N);
	if (N <= 0) return true;

	for (int32 Col = 0; Col < N; ++Col)
	{
		// Partial pivoting
		int32 Pivot = Col;
		double MaxAbs = FMath::Abs(A[Col * N + Col]);
		for (int32 Row = Col + 1; Row < N; ++Row)
		{
			const double Val = FMath::Abs(A[Row * N + Col]);
			if (Val > MaxAbs)
			{
				MaxAbs = Val;
				Pivot = Row;
			}
		}
		if (MaxAbs < 1e-18)
		{
			continue;
		}
		if (Pivot != Col)
		{
			for (int32 K = Col; K < N; ++K)
			{
				Swap(A[Col * N + K], A[Pivot * N + K]);
			}
			Swap(B[Col], B[Pivot]);
		}

		const double Diag = A[Col * N + Col];
		for (int32 Row = Col + 1; Row < N; ++Row)
		{
			const double Factor = A[Row * N + Col] / Diag;
			if (FMath::Abs(Factor) < 1e-18) continue;
			A[Row * N + Col] = 0.0;
			for (int32 K = Col + 1; K < N; ++K)
			{
				A[Row * N + K] -= Factor * A[Col * N + K];
			}
			B[Row] -= Factor * B[Col];
		}
	}

	// Back substitution
	for (int32 Row = N - 1; Row >= 0; --Row)
	{
		const double Diag = A[Row * N + Row];
		if (FMath::Abs(Diag) < 1e-18)
		{
			OutX[Row] = 0.0;
			continue;
		}
		double Sum = B[Row];
		for (int32 K = Row + 1; K < N; ++K)
		{
			Sum -= A[Row * N + K] * OutX[K];
		}
		OutX[Row] = Sum / Diag;
	}
	return true;
}

void UCircuitGraphComponent::SolveCircuit()
{
	// Reset net diagnostics
	for (auto& Pair : Nets)
	{
		Pair.Value.SolvedVoltage = 0.0f;
		Pair.Value.bIsShortedToGround = false;
		Pair.Value.EffectiveResistanceToGround = 1e9f;
		Pair.Value.SolvedFrequencyHz = 0.0f;
		Pair.Value.SolvedACVrms = 0.0f;
		Pair.Value.SignalDescription.Empty();
	}

	if (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		auto CheckShort = [&](const FName& NetName, float ThresholdOhms) -> bool
		{
			const float R = MeasureResistanceBetweenNets(NetName, AsusGND);
			const bool bShorted = (R < ThresholdOhms);
			if (FCircuitNet* N = Nets.Find(NetName))
			{
				N->EffectiveResistanceToGround = R;
				N->bIsShortedToGround = bShorted;
			}
			return bShorted;
		};

		const bool b12VShorted = CheckShort(Asus12V, 2.0f);
		const bool b5VShorted = CheckShort(Asus5V, 2.0f);
		const bool b5VSBShorted = CheckShort(Asus5VSB, 2.0f);
		const bool b3V3Shorted = CheckShort(Asus3V3, 3.0f);
		const bool b3V3SBShorted = CheckShort(Asus3V3SB, 3.0f);
		const bool b1V8Shorted = CheckShort(Asus1V8, 3.0f);
		const bool b1V1Shorted = CheckShort(Asus1V1, 3.0f);
		const bool bVCoreShorted = CheckShort(AsusVCore, 2.0f);
		const bool bAudioLShorted = CheckShort(TEXT("AUDIO_L"), 3.0f);
		const bool bClk100Shorted = CheckShort(AsusClk100M, 3.0f);
		const bool bClk24Shorted = CheckShort(AsusClk24M, 3.0f);
		const bool bClk25Shorted = CheckShort(AsusClk25M, 3.0f);
		const bool bClk32KShorted = CheckShort(AsusClk32K, 3.0f);
		const bool bRTCShorted = CheckShort(AsusRTC, 3.0f);

		auto SetAsusNet = [&](const FName& Name, float Volts, float FreqHz = 0.0f, float ACVrms = 0.0f, const TCHAR* Desc = TEXT(""))
		{
			if (FCircuitNet* Net = Nets.Find(Name))
			{
				Net->SolvedVoltage = Volts;
				Net->SolvedFrequencyHz = FreqHz;
				Net->SolvedACVrms = ACVrms;
				Net->SignalDescription = Desc;
			}
		};

		// CR2032 CMOS battery and 32.768 kHz RTC oscillator stay live even when ATX PSU is OFF!
		if (IsComponentActive(TEXT("BAT1")))
		{
			SetAsusNet(AsusVBat, 3.02f, 0.0f, 0.0f, TEXT("CR2032 CMOS BATTERY"));
			if (bRTCShorted)
			{
				SetAsusNet(AsusRTC, 0.02f, 0.0f, 0.0f, TEXT("RTC_VCC SHORTED TO GND!"));
			}
			else if (IsComponentActive(TEXT("PD1")))
			{
				SetAsusNet(AsusRTC, 2.74f, 0.0f, 0.0f, TEXT("RTC BACKUP RAIL"));
			}
			else if (IsComponentActive(TEXT("PR11")))
			{
				SetAsusNet(AsusRTC, 2.40f, 0.0f, 0.0f, TEXT("RTC BACKUP (PR11 ONLY)"));
			}
			if (IsComponentActive(TEXT("Y2")) && !bClk32KShorted)
			{
				SetAsusNet(AsusClk32K, 1.50f, 32768.0f, 0.65f, TEXT("32.768kHz RTC XTAL"));
			}
			else if (bClk32KShorted)
			{
				SetAsusNet(AsusClk32K, 0.02f, 0.0f, 0.0f, TEXT("32K RTC CLK SHORTED!"));
			}
		}

		if (!bBoardPowered)
		{
			return;
		}

		SetAsusNet(Asus12V, b12VShorted ? 0.04f : 12.05f, 0.0f, b12VShorted ? 0.0f : 0.02f, b12VShorted ? TEXT("+12V SHORTED TO GND!") : TEXT("+12V ATX / EPS RAIL"));
		SetAsusNet(Asus5VSB, b5VSBShorted ? 0.03f : 5.05f, 0.0f, b5VSBShorted ? 0.0f : 0.01f, b5VSBShorted ? TEXT("+5V_SB SHORTED TO GND!") : TEXT("+5V STANDBY RAIL"));
		SetAsusNet(Asus5V, b5VShorted ? 0.03f : 5.02f, 0.0f, b5VShorted ? 0.0f : 0.02f, b5VShorted ? TEXT("+5V_MAIN SHORTED TO GND!") : TEXT("+5V MAIN RAIL"));
		if (b3V3SBShorted)
		{
			SetAsusNet(Asus3V3SB, 0.03f, 0.0f, 0.0f, TEXT("+3V3_SB SHORTED TO GND!"));
		}
		else if (IsComponentActive(TEXT("PU3")) && !b5VSBShorted)
		{
			SetAsusNet(Asus3V3SB, 3.30f, 0.0f, 0.01f, TEXT("+3.3V STANDBY LDO"));
		}
		SetAsusNet(Asus3V3, b3V3Shorted ? 0.03f : 3.31f, 0.0f, b3V3Shorted ? 0.0f : 0.01f, b3V3Shorted ? TEXT("+3V3 SHORTED TO GND!") : TEXT("+3.3V MAIN RAIL"));

		const bool bPowerGood = !b3V3Shorted && !b12VShorted && !b5VShorted && !b5VSBShorted && !b3V3SBShorted && !bVCoreShorted && !b1V8Shorted && !b1V1Shorted && IsComponentActive(TEXT("PU1")) && IsComponentActive(TEXT("PU3"));
		if (bPowerGood)
		{
			SetAsusNet(AsusPwrOk, IsComponentActive(TEXT("PR4")) || IsComponentActive(TEXT("PR20")) ? 5.00f : 0.25f, 0.0f, 0.0f, TEXT("ATX PWR_OK SIGNAL"));
			SetAsusNet(AsusPsOn, (IsComponentActive(TEXT("PR1")) || IsComponentActive(TEXT("PR19"))) ? 0.05f : 0.0f, 0.0f, 0.0f, TEXT("PS_ON# ACTIVE LOW"));
			SetAsusNet(TEXT("EN_VRM"), (IsComponentActive(TEXT("PR6")) || IsComponentActive(TEXT("PR7"))) ? 3.25f : 0.0f, 0.0f, 0.0f, TEXT("VRM ENABLE"));
			SetAsusNet(TEXT("SDA_VRM"), (IsComponentActive(TEXT("PR2")) || IsComponentActive(TEXT("PR14"))) ? 3.28f : 0.15f, 0.0f, 0.0f, TEXT("VRM I2C SDA"));
			SetAsusNet(TEXT("SCL_VRM"), (IsComponentActive(TEXT("PR3")) || IsComponentActive(TEXT("PR15"))) ? 3.28f : 0.15f, 0.0f, 0.0f, TEXT("VRM I2C SCL"));
			SetAsusNet(TEXT("DDR5_DQ0"), IsComponentActive(TEXT("PR16")) ? 0.55f : 0.0f, 0.0f, 0.0f, TEXT("DDR5 DQ0 REF"));

			if (IsComponentActive(TEXT("U_BUCK1")))
			{
				SetAsusNet(Asus1V8, 1.80f, 0.0f, 0.01f, TEXT("+1.8V PCH RAIL"));
			}
			if (IsComponentActive(TEXT("PL13")))
			{
				SetAsusNet(Asus1V1, 1.10f, 0.0f, 0.01f, TEXT("DDR5 +1.1V VDDQ"));
			}
			if (IsComponentActive(TEXT("PL1")))
			{
				SetAsusNet(AsusVCore, 1.24f, 0.0f, 0.03f, TEXT("CPU VCORE 12-PHASE"));
				SetAsusNet(AsusPwmSw, 1.24f, 500000.0f, 3.80f, TEXT("500kHz VRM PHASE 1"));
			}
			SetAsusNet(AsusVCCSA, 1.05f, 0.0f, 0.02f, TEXT("SYSTEM AGENT RAIL"));

			if (!bClk100Shorted)
			{
				SetAsusNet(AsusClk100M, 0.90f, 100000000.0f, 0.72f, TEXT("100MHz PCIe BCLK"));
			}
			else
			{
				SetAsusNet(AsusClk100M, 0.02f, 0.0f, 0.0f, TEXT("100MHz BCLK SHORTED!"));
			}
			if (IsComponentActive(TEXT("Y3")) && !bClk25Shorted)
			{
				SetAsusNet(AsusClk25M, 1.25f, 25000000.0f, 0.85f, TEXT("25MHz INTEL I226-V"));
			}
			if (IsComponentActive(TEXT("Y1")) && !bClk24Shorted)
			{
				SetAsusNet(AsusClk24M, 1.20f, 24000000.0f, 0.80f, TEXT("24MHz Z790 PCH XTAL"));
			}
			if (IsComponentActive(TEXT("PR10")) || IsComponentActive(TEXT("PR23")))
			{
				SetAsusNet(AsusSpiClk, 1.65f, 24000000.0f, 1.10f, TEXT("SPI FLASH CLOCK"));
			}
			if (!bAudioLShorted)
			{
				SetAsusNet(TEXT("AUDIO_L"), 1.65f, 440.0f, 0.35f, TEXT("AUDIO LEFT OUT"));
			}
			else
			{
				SetAsusNet(TEXT("AUDIO_L"), 0.02f, 0.0f, 0.0f, TEXT("AUDIO_L SHORTED TO GND!"));
			}
		}
		else
		{
			if (b1V8Shorted) SetAsusNet(Asus1V8, 0.02f, 0.0f, 0.0f, TEXT("+1V8_PCH SHORTED TO GND!"));
			if (b1V1Shorted) SetAsusNet(Asus1V1, 0.02f, 0.0f, 0.0f, TEXT("+1V1_VDDQ SHORTED TO GND!"));
			if (bVCoreShorted) SetAsusNet(AsusVCore, 0.02f, 0.0f, 0.0f, TEXT("VCORE SHORTED TO GND!"));
			if (bAudioLShorted) SetAsusNet(TEXT("AUDIO_L"), 0.02f, 0.0f, 0.0f, TEXT("AUDIO_L SHORTED TO GND!"));
		}
		return;
	}

	const float R9VGnd = MeasureResistanceBetweenNets(Net9V, NetGND);
	const bool b9VShorted = (R9VGnd < 2.0f);
	const bool b7805Active = IsComponentActive(TEXT("P3")) && !b9VShorted;

	// Check /VCC -> /GND passive resistance to detect short-circuit foldback on 7805
	const float RVccGnd = MeasureResistanceBetweenNets(NetVCC, NetGND);
	const bool bVccShorted = (RVccGnd < 3.0f);
	if (FCircuitNet* VccNet = Nets.Find(NetVCC))
	{
		VccNet->EffectiveResistanceToGround = RVccGnd;
		VccNet->bIsShortedToGround = bVccShorted;
	}
	if (FCircuitNet* V9Net = Nets.Find(Net9V))
	{
		V9Net->EffectiveResistanceToGround = R9VGnd;
		V9Net->bIsShortedToGround = b9VShorted;
	}

	if (!bBoardPowered)
	{
		return;
	}

	// Collect all non-ground nets referenced by passive edges or active power/signal rails
	TArray<FMNAEdge> Edges;
	BuildPassiveEdges(Edges);

	TMap<FName, int32> NetIdx;
	TArray<FName> IdxToNet;
	auto GetIdx = [&](const FName& N) -> int32
	{
		if (N.IsNone() || N == NetGND) return -1;
		if (const int32* Found = NetIdx.Find(N)) return *Found;
		const int32 Idx = IdxToNet.Num();
		NetIdx.Add(N, Idx);
		IdxToNet.Add(N);
		return Idx;
	};

	// Pre-populate Norton biases for active rails & signals
	struct FNortonBias { FName Net; double Volts; double Rsrc; };
	TArray<FNortonBias> Biases;
	auto AddBias = [&](const TCHAR* Name, double Volts, double Rsrc)
	{
		const FName N(Name);
		Biases.Add({ N, Volts, Rsrc });
		GetIdx(N);
	};

	const double V9Val = b9VShorted ? 0.04 : (bVccShorted ? 8.65 : 9.40);
	AddBias(TEXT("/+9V"), V9Val, b9VShorted ? 0.25 : 0.35);
	AddBias(TEXT("Net-(P3-Pin_5)"), V9Val, b9VShorted ? 0.25 : 0.45);

	if (b7805Active)
	{
		AddBias(TEXT("/VCC"), bVccShorted ? 0.03 : 5.00, bVccShorted ? 0.15 : 0.08);
	}

	auto SetSignal = [&](const TCHAR* Name, float FreqHz, float ACVrms, const TCHAR* Desc)
	{
		if (FCircuitNet* Net = Nets.Find(FName(Name)))
		{
			Net->SolvedFrequencyHz = FreqHz;
			Net->SolvedACVrms = ACVrms;
			Net->SignalDescription = Desc;
		}
	};

	if (b7805Active && !bVccShorted)
	{
		// Clock oscillator (Q2, Q3, X1)
		if (IsComponentActive(TEXT("Q2")) && IsComponentActive(TEXT("X1")))
		{
			AddBias(TEXT("Net-(Q2-B)"), 0.72, 180.0);
			AddBias(TEXT("Net-(Q2-C)"), 2.85, 120.0);
			AddBias(TEXT("Net-(C41-Pad1)"), 1.45, 220.0);
			SetSignal(TEXT("Net-(Q2-B)"), 21477272.0f, 0.55f, TEXT("21.477MHz XTAL BASE"));
			SetSignal(TEXT("Net-(Q2-C)"), 21477272.0f, 1.55f, TEXT("21.477MHz OSC COLL"));
			SetSignal(TEXT("Net-(C41-Pad1)"), 21477272.0f, 0.85f, TEXT("21.477MHz XTAL FEEDBACK"));

			if (IsComponentActive(TEXT("Q3")))
			{
				AddBias(TEXT("/SYSTEM-CLK"), 2.10, 45.0);
				AddBias(TEXT("/CPU-CLK"), 2.10, 120.0);
				AddBias(TEXT("/PPU-CLK"), 2.50, 150.0);
				SetSignal(TEXT("/SYSTEM-CLK"), 21477272.0f, 1.55f, TEXT("21.477MHz MASTER CLK"));
				SetSignal(TEXT("/CPU-CLK"), 21477272.0f, 1.50f, TEXT("21.477MHz CPU CLK"));
				SetSignal(TEXT("/PPU-CLK"), 21477272.0f, 1.55f, TEXT("21.477MHz PPU CLK"));
			}
		}

		// CIC & Reset (U9, U10, X2)
		if (IsComponentActive(TEXT("U9")))
		{
			if (IsComponentActive(TEXT("X2")))
			{
				AddBias(TEXT("Net-(C6-Pad2)"), 2.35, 180.0);
				AddBias(TEXT("Net-(C7-Pad2)"), 2.35, 180.0);
				AddBias(TEXT("Net-(R1-Pad1)"), 2.35, 180.0);
				AddBias(TEXT("Net-(U10-CLK_IN)"), 2.45, 150.0);
				AddBias(TEXT("/CIC-CLK"), 2.45, 150.0);
				SetSignal(TEXT("Net-(C6-Pad2)"), 4000000.0f, 1.60f, TEXT("4.000MHz CIC RESONATOR"));
				SetSignal(TEXT("Net-(C7-Pad2)"), 4000000.0f, 1.60f, TEXT("4.000MHz CIC RESONATOR"));
				SetSignal(TEXT("Net-(R1-Pad1)"), 4000000.0f, 1.65f, TEXT("4.000MHz CIC OSC"));
				SetSignal(TEXT("Net-(U10-CLK_IN)"), 4000000.0f, 1.65f, TEXT("4.000MHz CIC CLK"));
				SetSignal(TEXT("/CIC-CLK"), 4000000.0f, 1.65f, TEXT("4.000MHz CIC CLK"));
			}
			AddBias(TEXT("/~{RST}"), 4.92, 120.0);
			AddBias(TEXT("Net-(P6-Pin_4)"), 4.85, 220.0);
			AddBias(TEXT("Net-(R5-Pad1)"), 4.65, 220.0);
			AddBias(TEXT("Net-(P6-Pin_5)"), 1.95, 200.0);
			AddBias(TEXT("Net-(C23-Pad2)"), 0.45, 250.0);
			AddBias(TEXT("Net-(C20-Pad1)"), 2.40, 220.0);
			AddBias(TEXT("/EXP-AUDIO-OUT"), 2.35, 200.0);
			SetSignal(TEXT("Net-(C23-Pad2)"), 440.0f, 0.28f, TEXT("APU AUDIO MIX"));
			SetSignal(TEXT("Net-(C20-Pad1)"), 440.0f, 0.30f, TEXT("PREAMP AUDIO"));
			SetSignal(TEXT("/EXP-AUDIO-OUT"), 440.0f, 0.30f, TEXT("AUDIO OUT"));
			if (IsComponentActive(TEXT("FC1")))
			{
				SetSignal(TEXT("/AUDIO"), 440.0f, 0.28f, TEXT("RF/AV AUDIO"));
			}
		}
		if (IsComponentActive(TEXT("U10")))
		{
			AddBias(TEXT("/CIC-RST"), 0.08, 180.0);
			AddBias(TEXT("/CIC-TO-MB"), 2.50, 200.0);
			AddBias(TEXT("/CIC-TO-CART"), 2.50, 200.0);
			AddBias(TEXT("Net-(U10-DATA_IN)"), 2.50, 220.0);
			AddBias(TEXT("Net-(U10-DATA_OUT)"), 2.50, 220.0);
			AddBias(TEXT("Net-(U10-SEED)"), 0.05, 300.0);
		}

		// CPU (U6 RP2A03)
		if (IsComponentActive(TEXT("U6")))
		{
			AddBias(TEXT("/M2"), 2.50, 150.0);
			SetSignal(TEXT("/M2"), 1789773.0f, 1.75f, TEXT("1.790MHz CPU M2 CLK"));

			AddBias(TEXT("/CPU-R~{W}"), 4.15, 150.0);
			SetSignal(TEXT("/CPU-R~{W}"), 894886.0f, 1.45f, TEXT("CPU R/W CONTROL"));

			AddBias(TEXT("/OUT-0"), 0.12, 220.0);
			AddBias(TEXT("/OUT-1"), 0.10, 220.0);
			AddBias(TEXT("/OUT-2"), 0.10, 220.0);
			AddBias(TEXT("/SOUND-1"), 0.45, 250.0);
			AddBias(TEXT("/SOUND-2"), 0.45, 250.0);
			SetSignal(TEXT("/SOUND-1"), 440.0f, 0.28f, TEXT("APU PULSE/TRI"));
			SetSignal(TEXT("/SOUND-2"), 440.0f, 0.28f, TEXT("APU NOISE/DMC"));

			for (int32 i = 0; i <= 15; ++i)
			{
				const FString NetName = FString::Printf(TEXT("/CPU-A%d"), i);
				const double VAvg = 2.15 + (i * 0.045);
				AddBias(*NetName, VAvg, 180.0);
				SetSignal(*NetName, FMath::Max(111860.0f, 894886.0f / (1 + (i / 4))), 1.45f, TEXT("CPU ADDR BUS"));
			}
			for (int32 i = 0; i <= 7; ++i)
			{
				const FString NetName = FString::Printf(TEXT("/CPU-D%d"), i);
				const double VAvg = 2.30 + (i * 0.035);
				AddBias(*NetName, VAvg, 180.0);
				SetSignal(*NetName, 894886.0f, 1.45f, TEXT("CPU DATA BUS"));
			}
		}

		// Address decoder (U3 74HC139)
		if (IsComponentActive(TEXT("U3")))
		{
			AddBias(TEXT("/WRAM-~{CE}"), 3.60, 150.0);
			AddBias(TEXT("/PPU-~{CE}"), 4.55, 150.0);
			AddBias(TEXT("/~{ROMSEL}"), 2.15, 150.0);
			AddBias(TEXT("Net-(U3A-E)"), 0.05, 180.0);
			SetSignal(TEXT("/WRAM-~{CE}"), 894886.0f, 1.45f, TEXT("WRAM CHIP ENABLE"));
			SetSignal(TEXT("/~{ROMSEL}"), 894886.0f, 1.45f, TEXT("PRG ROM SELECT"));
		}

		// PPU (U5 RP2C02), Latch (U2), VRAM (U4), Video Buffer (Q1)
		if (IsComponentActive(TEXT("U5")))
		{
			AddBias(TEXT("/ALE"), 2.50, 150.0);
			SetSignal(TEXT("/ALE"), 2684659.0f, 1.70f, TEXT("2.685MHz PPU ALE"));
			SetSignal(TEXT("/~{NMI}"), 60.1f, 0.18f, TEXT("60.1Hz VBLANK NMI"));

			AddBias(TEXT("/PPU-~{RD}"), 2.55, 150.0);
			AddBias(TEXT("/PPU-~{WE}"), 4.75, 150.0);
			AddBias(TEXT("/VRAM-~{CE}"), 2.40, 150.0);
			AddBias(TEXT("/VRAM-A10"), 2.30, 180.0);
			AddBias(TEXT("/PPU-~{A13}"), 2.45, 150.0);
			SetSignal(TEXT("/PPU-~{RD}"), 1342329.0f, 1.45f, TEXT("PPU READ STROBE"));
			SetSignal(TEXT("/VRAM-~{CE}"), 1342329.0f, 1.45f, TEXT("VRAM CHIP ENABLE"));
			SetSignal(TEXT("/PPU-~{A13}"), 1342329.0f, 1.45f, TEXT("PPU /A13"));

			for (int32 i = 0; i <= 13; ++i)
			{
				const FString NetName = FString::Printf(TEXT("/PPU-A%d"), i);
				const double VAvg = 2.20 + (i * 0.035);
				AddBias(*NetName, VAvg, 180.0);
				SetSignal(*NetName, FMath::Max(268465.0f, 1342329.0f / (1 + (i / 4))), 1.45f, TEXT("PPU ADDR BUS"));
			}
			for (int32 i = 0; i <= 7; ++i)
			{
				const FString NetName = FString::Printf(TEXT("/PPU-D%d"), i);
				const double VAvg = 2.35 + (i * 0.028);
				AddBias(*NetName, VAvg, 180.0);
				SetSignal(*NetName, 1342329.0f, 1.45f, TEXT("PPU DATA BUS"));
			}

			if (IsComponentActive(TEXT("Q1")))
			{
				AddBias(TEXT("Net-(Q1-B)"), 0.55, 150.0);
				AddBias(TEXT("/EXP-VIDEO"), 1.22, 120.0); // Q1 emitter-follower video bias
				SetSignal(TEXT("Net-(Q1-B)"), 15734.0f, 0.40f, TEXT("NTSC VIDEO BASE"));
				SetSignal(TEXT("/EXP-VIDEO"), 15734.0f, 0.38f, TEXT("15.734kHz COMPOSITE"));
				if (IsComponentActive(TEXT("FC2")))
				{
					SetSignal(TEXT("/VIDEO"), 15734.0f, 0.38f, TEXT("15.734kHz COMPOSITE"));
				}
			}
		}
	}

	for (const FMNAEdge& E : Edges)
	{
		GetIdx(E.NetA);
		GetIdx(E.NetB);
	}

	const int32 N = IdxToNet.Num();
	if (N == 0) return;

	TArray<double> G;
	TArray<double> I;
	G.Init(0.0, N * N);
	I.Init(0.0, N);

	// 1e-7 S (10 M-ohm) leakage to ground prevents singular matrices on floating nets
	for (int32 i = 0; i < N; ++i)
	{
		G[i * N + i] += 1.0e-7;
	}

	auto StampR = [&](const FName& A, const FName& B, double R)
	{
		const int32 ia = GetIdx(A);
		const int32 ib = GetIdx(B);
		const double Cond = 1.0 / FMath::Max(1e-4, R);
		if (ia >= 0) G[ia * N + ia] += Cond;
		if (ib >= 0) G[ib * N + ib] += Cond;
		if (ia >= 0 && ib >= 0)
		{
			G[ia * N + ib] -= Cond;
			G[ib * N + ia] -= Cond;
		}
	};

	auto StampNorton = [&](const FName& A, double Volts, double Rsrc)
	{
		const int32 ia = GetIdx(A);
		if (ia < 0) return;
		const double Cond = 1.0 / FMath::Max(1e-4, Rsrc);
		G[ia * N + ia] += Cond;
		I[ia] += Volts * Cond;
	};

	for (const FMNAEdge& E : Edges)
	{
		StampR(E.NetA, E.NetB, E.ResistanceOhms);
	}
	for (const FNortonBias& B : Biases)
	{
		StampNorton(B.Net, B.Volts, B.Rsrc);
	}

	TArray<double> X;
	SolveLinearSystem(G, I, N, X);

	for (int32 i = 0; i < N; ++i)
	{
		if (FCircuitNet* Net = Nets.Find(IdxToNet[i]))
		{
			Net->SolvedVoltage = static_cast<float>(X[i]);
		}
	}

	// Zero AC/Freq on any signal net shorted to /GND
	const FName SignalNetsToCheck[] = { NetVideo, NetExpVideo, FName(TEXT("/AUDIO")), FName(TEXT("/EXP-AUDIO-OUT")), NetSysClk, NetCpuClk, NetPpuClk, NetSound1, NetSound2, NetCicToMb, FName(TEXT("/CIC-TO-CART")) };
	for (const FName& SigNet : SignalNetsToCheck)
	{
		const float RSigGnd = MeasureResistanceBetweenNets(SigNet, NetGND);
		if (RSigGnd < 2.0f)
		{
			if (FCircuitNet* Net = Nets.Find(SigNet))
			{
				Net->bIsShortedToGround = true;
				Net->EffectiveResistanceToGround = RSigGnd;
				Net->SolvedFrequencyHz = 0.0f;
				Net->SolvedACVrms = 0.0f;
				Net->SignalDescription = FString::Printf(TEXT("%s SHORTED TO /GND!"), *SigNet.ToString());
			}
		}
	}
}

void UCircuitGraphComponent::SetBoardPowered(bool bPowered)
{
	bBoardPowered = bPowered;
	SolveCircuit();
}

float UCircuitGraphComponent::GetNetVoltage(FName NetName) const
{
	if (const FCircuitNet* Found = Nets.Find(NetName))
	{
		return Found->SolvedVoltage;
	}
	return 0.0f;
}

bool UCircuitGraphComponent::IsNetShortedToGround(FName NetName) const
{
	if (const FCircuitNet* Found = Nets.Find(NetName))
	{
		return Found->bIsShortedToGround;
	}
	return false;
}

float UCircuitGraphComponent::MeasureVoltageBetweenNets(FName NetRed, FName NetBlack) const
{
	if (NetRed == NetBlack || NetRed.IsNone() || NetBlack.IsNone())
	{
		return 0.0f;
	}
	return GetNetVoltage(NetRed) - GetNetVoltage(NetBlack);
}

float UCircuitGraphComponent::MeasureResistanceBetweenNets(FName NetA, FName NetB) const
{
	if (NetA == NetB)
	{
		return 0.02f;
	}
	if (NetA.IsNone() || NetB.IsNone())
	{
		return 1e9f;
	}

	TArray<FMNAEdge> Edges;
	BuildPassiveEdges(Edges);

	// Ground NetB temporarily as reference (0 V) and inject +1.0 A into NetA!
	// Equivalent resistance R_eq = V(NetA) - V(NetB) = V(NetA).
	TMap<FName, int32> NetIdx;
	TArray<FName> IdxToNet;
	auto GetIdx = [&](const FName& N) -> int32
	{
		if (N.IsNone() || N == NetB) return -1;
		if (const int32* Found = NetIdx.Find(N)) return *Found;
		const int32 Idx = IdxToNet.Num();
		NetIdx.Add(N, Idx);
		IdxToNet.Add(N);
		return Idx;
	};

	const int32 ProbeIdx = GetIdx(NetA);
	for (const FMNAEdge& E : Edges)
	{
		GetIdx(E.NetA);
		GetIdx(E.NetB);
	}

	const int32 N = IdxToNet.Num();
	if (ProbeIdx < 0 || N == 0)
	{
		return 1e9f;
	}

	TArray<double> G;
	TArray<double> I;
	G.Init(0.0, N * N);
	I.Init(0.0, N);

	// 1e-7 S (10 M-ohm) leakage to reference avoids singular matrix on isolated nets
	for (int32 i = 0; i < N; ++i)
	{
		G[i * N + i] += 1.0e-7;
	}

	for (const FMNAEdge& E : Edges)
	{
		const int32 ia = GetIdx(E.NetA);
		const int32 ib = GetIdx(E.NetB);
		const double Cond = 1.0 / FMath::Max(1e-4, E.ResistanceOhms);
		if (ia >= 0) G[ia * N + ia] += Cond;
		if (ib >= 0) G[ib * N + ib] += Cond;
		if (ia >= 0 && ib >= 0)
		{
			G[ia * N + ib] -= Cond;
			G[ib * N + ia] -= Cond;
		}
	}

	I[ProbeIdx] = 1.0;

	TArray<double> X;
	SolveLinearSystem(G, I, N, X);
	const double Req = FMath::Max(0.0, X[ProbeIdx]);
	return static_cast<float>(FMath::Min(Req, 1.0e9));
}

bool UCircuitGraphComponent::TestContinuityBetweenNets(FName NetA, FName NetB, float ThresholdOhms) const
{
	return MeasureResistanceBetweenNets(NetA, NetB) <= ThresholdOhms;
}

float UCircuitGraphComponent::MeasureDiodeDropBetweenNets(FName NetRed, FName NetBlack) const
{
	if (NetRed == NetBlack && !NetRed.IsNone())
	{
		return 0.0f;
	}
	if (NetRed.IsNone() || NetBlack.IsNone())
	{
		return -1.0f;
	}

	// Ohmic drop at 1 mA DMM test current
	const float REq = MeasureResistanceBetweenNets(NetRed, NetBlack);
	float BestV = (REq < 2900.0f) ? (REq * 0.001f) : 999.0f;

	TArray<FMNAEdge> Passives;
	BuildPassiveEdges(Passives);
	TArray<FDiodeJunction> Diodes;
	BuildDiodeJunctions(Diodes);

	// Directed weighted graph (weights in Volts)
	TMap<FName, TArray<TPair<FName, float>>> Adj;
	for (const FDiodeJunction& D : Diodes)
	{
		if (!D.AnodeNet.IsNone() && !D.CathodeNet.IsNone())
		{
			Adj.FindOrAdd(D.AnodeNet).Add(TPair<FName, float>(D.CathodeNet, D.ForwardDropV));
		}
	}
	// Collapse parallel passive edges per unordered net pair so e.g. /VCC <-> /GND uses true combined ~151 ohm load
	TMap<TPair<FName, FName>, double> PairCond;
	for (const FMNAEdge& E : Passives)
	{
		if (E.NetA.IsNone() || E.NetB.IsNone() || E.NetA == E.NetB)
		{
			continue;
		}
		const TPair<FName, FName> Key = E.NetA.FastLess(E.NetB)
			? TPair<FName, FName>(E.NetA, E.NetB)
			: TPair<FName, FName>(E.NetB, E.NetA);
		PairCond.FindOrAdd(Key) += 1.0 / FMath::Max(1e-4, E.ResistanceOhms);
	}
	for (const auto& Pair : PairCond)
	{
		if (Pair.Value <= 0.0)
		{
			continue;
		}
		const double RCombined = 1.0 / Pair.Value;
		if (RCombined < 2500.0)
		{
			const float DropV = static_cast<float>(RCombined * 0.001);
			Adj.FindOrAdd(Pair.Key.Key).Add(TPair<FName, float>(Pair.Key.Value, DropV));
			Adj.FindOrAdd(Pair.Key.Value).Add(TPair<FName, float>(Pair.Key.Key, DropV));
		}
	}

	// Simple Dijkstra from NetRed to NetBlack with 3.0 V diode-test compliance cutoff
	TMap<FName, float> Dist;
	TSet<FName> Visited;
	Dist.Add(NetRed, 0.0f);

	while (Dist.Num() > 0)
	{
		FName Cur = NAME_None;
		float CurD = 3.0f;
		for (const auto& Pair : Dist)
		{
			if (!Visited.Contains(Pair.Key) && Pair.Value < CurD)
			{
				CurD = Pair.Value;
				Cur = Pair.Key;
			}
		}
		if (Cur.IsNone())
		{
			break;
		}
		if (Cur == NetBlack)
		{
			BestV = FMath::Min(BestV, CurD);
			break;
		}
		Visited.Add(Cur);

		if (const TArray<TPair<FName, float>>* Neighbors = Adj.Find(Cur))
		{
			for (const TPair<FName, float>& Edge : *Neighbors)
			{
				if (Visited.Contains(Edge.Key))
				{
					continue;
				}
				const float ND = CurD + Edge.Value;
				if (ND < 3.0f)
				{
					float* Existing = Dist.Find(Edge.Key);
					if (!Existing || ND < *Existing)
					{
						Dist.Add(Edge.Key, ND);
					}
				}
			}
		}
	}

	return (BestV < 2.95f) ? BestV : -1.0f;
}

float UCircuitGraphComponent::MeasureCapacitanceBetweenNets(FName NetA, FName NetB) const
{
	if (NetA == NetB || NetA.IsNone() || NetB.IsNone())
	{
		return -1.0f;
	}
	// Shorted rails prevent valid capacitance measurement
	if (MeasureResistanceBetweenNets(NetA, NetB) < 20.0f)
	{
		return -1.0f;
	}

	TArray<FCapEdge> Caps;
	BuildCapacitiveEdges(Caps);
	if (Caps.Num() == 0)
	{
		return -1.0f;
	}

	TMap<FName, int32> NetIdx;
	TArray<FName> IdxToNet;
	auto GetIdx = [&](const FName& N) -> int32
	{
		if (N.IsNone() || N == NetB) return -1;
		if (const int32* Found = NetIdx.Find(N)) return *Found;
		const int32 Idx = IdxToNet.Num();
		NetIdx.Add(N, Idx);
		IdxToNet.Add(N);
		return Idx;
	};

	const int32 ProbeIdx = GetIdx(NetA);
	for (const FCapEdge& C : Caps)
	{
		GetIdx(C.NetA);
		GetIdx(C.NetB);
	}

	const int32 N = IdxToNet.Num();
	if (ProbeIdx < 0 || N == 0)
	{
		return -1.0f;
	}

	TArray<double> Y;
	TArray<double> Q;
	Y.Init(0.0, N * N);
	Q.Init(0.0, N);

	for (int32 i = 0; i < N; ++i)
	{
		Y[i * N + i] += 1.0e-15;
	}
	for (const FCapEdge& C : Caps)
	{
		const int32 ia = GetIdx(C.NetA);
		const int32 ib = GetIdx(C.NetB);
		if (ia >= 0) Y[ia * N + ia] += C.Farads;
		if (ib >= 0) Y[ib * N + ib] += C.Farads;
		if (ia >= 0 && ib >= 0)
		{
			Y[ia * N + ib] -= C.Farads;
			Y[ib * N + ia] -= C.Farads;
		}
	}

	Q[ProbeIdx] = 1.0;

	TArray<double> X;
	SolveLinearSystem(Y, Q, N, X);
	if (X[ProbeIdx] <= 1.0e-18)
	{
		return -1.0f;
	}
	const double CEq = 1.0 / X[ProbeIdx];
	return (CEq > 1.0e-13 && CEq < 1.0) ? static_cast<float>(CEq) : -1.0f;
}

float UCircuitGraphComponent::MeasureFrequencyBetweenNets(FName NetRed, FName NetBlack) const
{
	if (NetRed == NetBlack || NetRed.IsNone() || NetBlack.IsNone())
	{
		return 0.0f;
	}
	if (!bBoardPowered && ActiveBoardProfile != EMotherboardProfile::ASUS_ROG_Z790)
	{
		return 0.0f;
	}
	const FName Gnd = GetGroundNetName();
	const FCircuitNet* A = Nets.Find(NetRed);
	const FCircuitNet* B = Nets.Find(NetBlack);
	if (NetBlack == Gnd) return A ? A->SolvedFrequencyHz : 0.0f;
	if (NetRed == Gnd) return B ? B->SolvedFrequencyHz : 0.0f;
	const float FA = A ? A->SolvedFrequencyHz : 0.0f;
	const float FB = B ? B->SolvedFrequencyHz : 0.0f;
	return FMath::Max(FA, FB);
}

float UCircuitGraphComponent::MeasureACVoltageBetweenNets(FName NetRed, FName NetBlack) const
{
	if (NetRed == NetBlack || NetRed.IsNone() || NetBlack.IsNone())
	{
		return 0.0f;
	}
	if (!bBoardPowered && ActiveBoardProfile != EMotherboardProfile::ASUS_ROG_Z790)
	{
		return 0.0f;
	}
	const FName Gnd = GetGroundNetName();
	const FCircuitNet* A = Nets.Find(NetRed);
	const FCircuitNet* B = Nets.Find(NetBlack);
	if (NetBlack == Gnd) return A ? A->SolvedACVrms : 0.0f;
	if (NetRed == Gnd) return B ? B->SolvedACVrms : 0.0f;
	const float VA = A ? A->SolvedACVrms : 0.0f;
	const float VB = B ? B->SolvedACVrms : 0.0f;
	return FMath::Abs(VA - VB);
}

FString UCircuitGraphComponent::GetNetSignalDescription(FName NetName) const
{
	if (const FCircuitNet* Found = Nets.Find(NetName))
	{
		return Found->SignalDescription;
	}
	return FString();
}

bool UCircuitGraphComponent::SetComponentFault(FName Designator, EFaultMode NewFault)
{
	FBoardComponentSpec* Spec = FindSpecPtr(Designator);
	if (!Spec)
	{
		return false;
	}
	Spec->ActiveFault = NewFault;
	if (NewFault == EFaultMode::None)
	{
		Spec->bVisuallyDamaged = false;
		Spec->VisualNotes = TEXT("Replaced — clean solder fillets, nominal");
	}
	else if (NewFault == EFaultMode::ShortToGround)
	{
		Spec->bVisuallyDamaged = true;
		Spec->VisualNotes = TEXT("Shorted to ground!");
	}
	else if (NewFault == EFaultMode::OpenCircuit)
	{
		Spec->bVisuallyDamaged = false;
		Spec->VisualNotes = TEXT("Open circuit — suspect blown junction");
	}
	else if (NewFault == EFaultMode::DegradedHighESR)
	{
		Spec->bVisuallyDamaged = true;
		Spec->VisualNotes = TEXT("Scorched/leaky capacitor — high ESR");
	}
	SolveCircuit();
	return true;
}

bool UCircuitGraphComponent::ApplyComponentFault(FName Designator, EFaultMode NewFault, bool bVisuallyDamaged, const FString& CustomVisualNotes)
{
	FBoardComponentSpec* Spec = FindSpecPtr(Designator);
	if (!Spec)
	{
		return false;
	}
	Spec->ActiveFault = NewFault;
	Spec->bVisuallyDamaged = (NewFault != EFaultMode::None) && bVisuallyDamaged;
	Spec->VisualNotes = CustomVisualNotes.IsEmpty()
		? (NewFault == EFaultMode::None ? TEXT("Nominal — clean solder joints") : (bVisuallyDamaged ? TEXT("Burn damage — suspect fault") : TEXT("Clean exterior — no visible damage (probe to test)")))
		: CustomVisualNotes;
	SolveCircuit();
	return true;
}

void UCircuitGraphComponent::ClearAllFaults()
{
	for (FBoardComponentSpec& Spec : Components)
	{
		if (Spec.ActiveFault != EFaultMode::None || Spec.bVisuallyDamaged)
		{
			Spec.ActiveFault = EFaultMode::None;
			Spec.bVisuallyDamaged = false;
			Spec.VisualNotes = TEXT("Nominal — clean solder joints");
		}
	}
	SolveCircuit();
}

void UCircuitGraphComponent::ResetToWorkingCondition()
{
	for (FBoardComponentSpec& Spec : Components)
	{
		Spec.bIsInstalled = true;
	}
	bBoardPowered = false;
	ActiveProblem = FBoardProblem();
	ActiveProblem.BoardProfile = ActiveBoardProfile;
	ActiveProblem.bIsSolved = true;
	ClearAllFaults();
}

bool UCircuitGraphComponent::HasAnyActiveFault() const
{
	for (const FBoardComponentSpec& Spec : Components)
	{
		if (Spec.bIsInstalled && Spec.ActiveFault != EFaultMode::None)
		{
			return true;
		}
	}
	return false;
}

TArray<FName> UCircuitGraphComponent::GetFaultedComponentDesignators() const
{
	TArray<FName> Out;
	for (const FBoardComponentSpec& Spec : Components)
	{
		if (Spec.bIsInstalled && Spec.ActiveFault != EFaultMode::None)
		{
			Out.Add(Spec.Designator);
		}
	}
	return Out;
}

FBoardProblem UCircuitGraphComponent::SetDefaultBoardProblem()
{
	ClearAllFaults();

	FBoardProblem P;
	P.BoardProfile = ActiveBoardProfile;
	P.Difficulty = EProblemDifficulty::Easy;
	P.VisualCue = EProblemVisualCue::BurnDamage;
	P.BurnIntensity = 1.0f;
	P.bCanBeSeenVisually = true;
	P.bIsSolved = false;
	P.bSolutionRevealed = false;
	P.FaultMode = EFaultMode::ShortToGround;

	if (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		P.ProblemId = TEXT("PROB-DEFAULT-Z790");
		P.Title = TEXT("Dead +3.3V Main Rail (No POST)");
		P.SymptomBrief = TEXT("Board refuses to POST. ATX standby is present but the +3.3V main rail collapses to ~0.03V under load. Inspect for burn damage and verify continuity to GND.");
		P.FaultDesignator = TEXT("PC14");
		P.ComponentValue = TEXT("560uF 6.3V");
		P.AffectedNet = Asus3V3;
		P.ReferenceNet = Asus12V;
		P.RootCauseSummary = TEXT("Solid polymer capacitor PC14 (560uF 6.3V) on +3V3_MAIN has shorted internally to GND (~0.18 ohm), pulling the entire +3.3V rail down and preventing PWR_OK.");
		P.DiagnosticSteps = {
			TEXT("DC Volts [COM->TP_GND.1]: Probe TP_12V.1 (+12V_ATX) -> ~12.05V OK."),
			TEXT("DC Volts: Probe TP_3V3.1 (+3V3_MAIN) -> collapsed to ~0.03V."),
			TEXT("Power OFF [P], Continuity/Ohms: Probe PC14.1 (+3V3_MAIN) to GND -> <0.5 ohm [BEEP].")
		};
		P.RepairAction = TEXT("Desolder and replace the shorted 560uF 6.3V solid polymer capacitor PC14.");
		P.ExpectedHealthyReading = TEXT("+3V3_MAIN = 3.31V, VCORE = 1.24V, +3V3_MAIN->GND >= 250 ohm");
		P.ChecklistLabels = {
			TEXT("Check +12V_ATX Input (TP_12V / J_ATX24)"),
			TEXT("Check +3V3_MAIN Rail (TP_3V3 / PC14)"),
			TEXT("Confirm PC14 560uF Short (OHMS / CONT)")
		};
		ApplyComponentFault(TEXT("PC14"), EFaultMode::ShortToGround, true, TEXT("Bulged & blistered 5K solid polymer cap — suspect +3V3_MAIN short to GND"));
	}
	else
	{
		P.ProblemId = TEXT("PROB-DEFAULT-NES");
		P.Title = TEXT("Dead +5V Rail (No Power LED)");
		P.SymptomBrief = TEXT("NES-001 shows no sign of life. Input power reaches the RF modulator box, but the regulated +5V rail (/VCC) collapses immediately. Look for scorching and confirm the short.");
		P.FaultDesignator = TEXT("C1");
		P.ComponentValue = TEXT("100uF");
		P.AffectedNet = NetVCC;
		P.ReferenceNet = Net9V;
		P.RootCauseSummary = TEXT("Bulk electrolytic filter capacitor C1 (100uF 16V) across /VCC and /GND has failed short-circuit (~0.20 ohm), forcing the 7805 regulator into foldback protection.");
		P.DiagnosticSteps = {
			TEXT("DC Volts [COM->P3.6]: Probe P3.4 (/+9V) -> ~8.65V (loaded input present)."),
			TEXT("DC Volts: Probe U6.40 (/VCC) -> collapsed to ~0.03V."),
			TEXT("Power OFF [P], Continuity/Ohms: Probe C1.1 (/VCC) to /GND -> ~0.20 ohm [BEEP].")
		};
		P.RepairAction = TEXT("Remove the bulged/scorched 100uF electrolytic capacitor C1 and solder in a fresh 100uF 16V cap.");
		P.ExpectedHealthyReading = TEXT("/VCC = 5.00V, /~{NMI} = 5.00V, /VCC->/GND >= 100 ohm");
		P.ChecklistLabels = {
			TEXT("Check /+9V Input (P6 Pin 2 / C12 / +9V Via)"),
			TEXT("Check /VCC Rail (U6 Pin 40 / C1)"),
			TEXT("Confirm C1 100uF Short (OHMS / CONT)")
		};
		ApplyComponentFault(TEXT("C1"), EFaultMode::ShortToGround, true, TEXT("Bulged vent & leaked brown electrolyte — suspect /VCC short to /GND"));
	}

	ActiveProblem = P;
	LastGeneratedFaultDesignator = P.FaultDesignator;
	return ActiveProblem;
}

FBoardProblem UCircuitGraphComponent::GenerateRandomProblem(EProblemDifficultyFilter DifficultyFilter, int32 Seed)
{
	struct FProblemCandidate
	{
		FName Designator;
		EFaultMode FaultMode;
		EProblemDifficulty Difficulty;
		EProblemVisualCue VisualCue;
		FString Title;
		FString Symptom;
		FName AffectedNet;
		FName ReferenceNet;
		FString Step1;
		FString Step2;
		FString Step3;
		FString Repair;
		FString HealthyReading;
		FString VisualNote;
	};

	const int32 ActualSeed = (Seed != 0) ? Seed : (FMath::Rand() ^ static_cast<int32>(FPlatformTime::Cycles() & 0x7FFFFFFF));
	FRandomStream Rng(ActualSeed);

	EProblemDifficulty TargetDiff = EProblemDifficulty::Easy;
	if (DifficultyFilter == EProblemDifficultyFilter::Easy) TargetDiff = EProblemDifficulty::Easy;
	else if (DifficultyFilter == EProblemDifficultyFilter::Medium) TargetDiff = EProblemDifficulty::Medium;
	else if (DifficultyFilter == EProblemDifficultyFilter::Hard) TargetDiff = EProblemDifficulty::Hard;
	else
	{
		const int32 Roll = Rng.RandRange(0, 2);
		TargetDiff = static_cast<EProblemDifficulty>(Roll);
	}

	auto HasValidComp = [this](FName Ref, EFaultMode Mode) -> bool
	{
		const FBoardComponentSpec* Spec = FindSpecPtr(Ref);
		if (!Spec || !Spec->bIsInstalled) return false;
		if (Mode == EFaultMode::ShortToGround || Mode == EFaultMode::DegradedHighESR)
		{
			if (Spec->NetA.IsNone()) return false;
		}
		else if (Mode == EFaultMode::OpenCircuit)
		{
			if (Spec->NetA.IsNone() || Spec->NetB.IsNone() || Spec->NetA == Spec->NetB) return false;
		}
		return true;
	};

	auto MakeShortTitleAndSymptom = [&](const FName& Ref, const FBoardComponentSpec& Spec, FName Net, EProblemDifficulty Diff, FProblemCandidate& C)
	{
		const FString NetStr = Net.ToString();
		const FString GndStr = GetGroundNetName().ToString();
		C.Designator = Ref;
		C.FaultMode = EFaultMode::ShortToGround;
		C.Difficulty = Diff;
		C.AffectedNet = Net;
		C.ReferenceNet = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? Asus12V : Net9V;
		if (Net == Asus12V) C.ReferenceNet = Asus5VSB;
		if (Net == Net9V) C.ReferenceNet = NetGND;

		if (Diff == EProblemDifficulty::Easy)
		{
			C.VisualCue = EProblemVisualCue::BurnDamage;
			C.Title = FString::Printf(TEXT("Shorted %s Rail (Burn Damage)"), *NetStr);
			C.Symptom = FString::Printf(TEXT("Board fails to power up properly. The %s rail collapses to near 0V. Look closely for visible burn damage, smoke wisps, and PCB scorching."), *NetStr);
			C.VisualNote = FString::Printf(TEXT("Severe burn damage & soot halo — suspect %s short to %s!"), *NetStr, *GndStr);
		}
		else if (Diff == EProblemDifficulty::Medium)
		{
			C.VisualCue = EProblemVisualCue::SubtleScorch;
			C.Title = FString::Printf(TEXT("Faulted %s Rail (Subtle Scorch)"), *NetStr);
			C.Symptom = FString::Printf(TEXT("Abnormality detected on %s. Voltage is pulled down or signal is dead. Check for faint discoloration and confirm with Continuity mode."), *NetStr);
			C.VisualNote = FString::Printf(TEXT("Subtle heat scorch mark — verify %s to %s impedance"), *NetStr, *GndStr);
		}
		else
		{
			C.VisualCue = EProblemVisualCue::None;
			C.Title = FString::Printf(TEXT("Hidden %s Short (No Visual Cue)"), *NetStr);
			C.Symptom = FString::Printf(TEXT("Clean board with zero burn marks, yet %s is shorted to %s. Use Resistance/Continuity probing to isolate the failed part."), *NetStr, *GndStr);
			C.VisualNote = TEXT("Clean exterior — no visible damage (probe to test)");
		}

		C.Step1 = FString::Printf(TEXT("DC Volts [COM->%s]: Probe reference rail %s to confirm bench PSU input is alive."), *GndStr, *C.ReferenceNet.ToString());
		C.Step2 = FString::Printf(TEXT("DC Volts: Probe %s -> collapsed (~0.02-0.04V) due to dead short."), *NetStr);
		C.Step3 = FString::Printf(TEXT("Power OFF [P], Continuity/Ohms: Probe %s (%s) across %s and %s -> <0.5 ohm [BEEP]."), *Ref.ToString(), *Spec.ValueString, *NetStr, *GndStr);
		C.Repair = FString::Printf(TEXT("Desolder and replace the shorted component %s (%s) bridging %s to %s."), *Ref.ToString(), *Spec.ValueString, *NetStr, *GndStr);
		C.HealthyReading = FString::Printf(TEXT("%s nominal DC voltage restored; %s->%s resistance > 40 ohm."), *NetStr, *NetStr, *GndStr);
	};

	auto MakeOpenCandidate = [&](const FName& Ref, const FBoardComponentSpec& Spec, EProblemDifficulty Diff, const FString& SymptomText, const FString& HealthyText, FProblemCandidate& C)
	{
		const FString GndStr = GetGroundNetName().ToString();
		C.Designator = Ref;
		C.FaultMode = EFaultMode::OpenCircuit;
		C.Difficulty = Diff;
		C.AffectedNet = Spec.NetA;
		C.ReferenceNet = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? Asus12V : Net9V;
		C.VisualCue = (Diff == EProblemDifficulty::Medium) ? EProblemVisualCue::SubtleScorch : EProblemVisualCue::None;
		C.Title = (Diff == EProblemDifficulty::Medium)
			? FString::Printf(TEXT("Open %s Path (Subtle Scorch)"), *Spec.NetA.ToString())
			: FString::Printf(TEXT("Open Circuit Fault (Probe Only)"));
		C.Symptom = SymptomText;
		C.VisualNote = (Diff == EProblemDifficulty::Medium)
			? FString::Printf(TEXT("Light thermal discoloration — check continuity across %s"), *Ref.ToString())
			: TEXT("Clean exterior — no visible damage (probe to test)");
		C.Step1 = FString::Printf(TEXT("DC Volts [COM->%s]: Confirm primary input rail (%s) is nominal."), *GndStr, *C.ReferenceNet.ToString());
		C.Step2 = FString::Printf(TEXT("DC Volts / AC / Freq: Probe %s and %s — signal/voltage missing downstream."), *Spec.NetA.ToString(), *Spec.NetB.ToString());
		C.Step3 = FString::Printf(TEXT("Power OFF [P], Resistance: Measure directly across %s.1 and %s.2 -> OL (open, expected ~%.0f ohm)."), *Ref.ToString(), *Ref.ToString(), Spec.NominalResistanceOhms < 1e6f ? Spec.NominalResistanceOhms : 1.0f);
		C.Repair = FString::Printf(TEXT("Replace the open/blown component %s (%s) connecting %s to %s."), *Ref.ToString(), *Spec.ValueString, *Spec.NetA.ToString(), *Spec.NetB.ToString());
		C.HealthyReading = HealthyText;
	};

	auto MakeDegradedCapCandidate = [&](const FName& Ref, const FBoardComponentSpec& Spec, EProblemDifficulty Diff, FProblemCandidate& C)
	{
		const FString GndStr = GetGroundNetName().ToString();
		C.Designator = Ref;
		C.FaultMode = EFaultMode::DegradedHighESR;
		C.Difficulty = Diff;
		C.AffectedNet = Spec.NetA;
		C.ReferenceNet = (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790) ? Asus12V : Net9V;
		C.VisualCue = (Diff == EProblemDifficulty::Medium) ? EProblemVisualCue::SubtleScorch : EProblemVisualCue::None;
		C.Title = FString::Printf(TEXT("Leaky / High-ESR Cap on %s"), *Spec.NetA.ToString());
		C.Symptom = FString::Printf(TEXT("Board is unstable with abnormally low impedance (~85 ohm) and heavily reduced capacitance on %s. Doesn't trigger a dead-short beep — measure Ohms and Capacitance!"), *Spec.NetA.ToString());
		C.VisualNote = (Diff == EProblemDifficulty::Medium)
			? TEXT("Light electrolyte browning / heat haze — measure capacitance & ESR")
			: TEXT("Clean exterior — no visible damage (probe to test)");
		C.Step1 = FString::Printf(TEXT("DC Volts [COM->%s]: Confirm %s input rail is present."), *GndStr, *C.ReferenceNet.ToString());
		C.Step2 = FString::Printf(TEXT("Power OFF [P], Resistance: Probe %s to %s -> abnormally low (~85 ohm, no beep)."), *Spec.NetA.ToString(), *Spec.NetB.ToString());
		C.Step3 = FString::Printf(TEXT("Power OFF [P], Capacitance [M]: Measure %s (%s) -> ~15%% of rated value."), *Ref.ToString(), *Spec.ValueString);
		C.Repair = FString::Printf(TEXT("Replace the degraded/leaky capacitor %s (%s)."), *Ref.ToString(), *Spec.ValueString);
		C.HealthyReading = FString::Printf(TEXT("Measured capacitance matches rated %s and leakage resistance > 100k ohm."), *Spec.ValueString);
	};

	TArray<FProblemCandidate> Pool;
	if (ActiveBoardProfile == EMotherboardProfile::NES_CPU_07)
	{
		if (TargetDiff == EProblemDifficulty::Easy)
		{
			const TCHAR* EasyShorts[] = { TEXT("C1"), TEXT("C2"), TEXT("C3"), TEXT("C16"), TEXT("C22"), TEXT("C46"), TEXT("C12"), TEXT("C15") };
			for (const TCHAR* RefStr : EasyShorts)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::ShortToGround))
				{
					const FBoardComponentSpec& Spec = *FindSpecPtr(Ref);
					const FName Rail = (Spec.NetA == NetGND) ? Spec.NetB : Spec.NetA;
					FProblemCandidate C;
					MakeShortTitleAndSymptom(Ref, Spec, Rail, EProblemDifficulty::Easy, C);
					Pool.Add(C);
				}
			}
		}
		else if (TargetDiff == EProblemDifficulty::Medium)
		{
			const TCHAR* MedShorts[] = { TEXT("C5"), TEXT("C4"), TEXT("D1"), TEXT("D2") };
			for (const TCHAR* RefStr : MedShorts)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::ShortToGround))
				{
					const FBoardComponentSpec& Spec = *FindSpecPtr(Ref);
					const FName Rail = (Spec.NetA == NetGND) ? Spec.NetB : Spec.NetA;
					FProblemCandidate C;
					MakeShortTitleAndSymptom(Ref, Spec, Rail, EProblemDifficulty::Medium, C);
					Pool.Add(C);
				}
			}
			struct FOpenEntry { const TCHAR* Ref; const TCHAR* Symp; const TCHAR* Ok; };
			const FOpenEntry MedOpens[] = {
				{ TEXT("FC2"), TEXT("No composite video output on P3 Pin 1 (/VIDEO), though Q1 video bias is alive on /EXP-VIDEO. Check continuity in the video coil path."), TEXT("/VIDEO restores ~1.9V bias & 15.734 kHz signal; FC2 = ~0.2 ohm.") },
				{ TEXT("FC1"), TEXT("Silent RF/AV audio on /AUDIO even though APU preamp (/EXP-AUDIO-OUT) has 440Hz AC signal. Trace the audio choke path."), TEXT("/AUDIO restores 440Hz AC signal; FC1 = ~1.2 ohm.") },
				{ TEXT("R2"),  TEXT("Weak/missing composite video bias pull-up on /EXP-VIDEO and /VIDEO. Check axial resistor pull-up paths."), TEXT("/EXP-VIDEO and /VIDEO return to ~1.9V; R2 = 510 ohm.") },
				{ TEXT("R3"),  TEXT("Audio channel /SOUND-2 missing its 100 ohm load resistor to /GND. Probe audio resistor network unpowered."), TEXT("R3 measures ~100 ohm between /SOUND-2 and /GND.") },
				{ TEXT("R4"),  TEXT("Audio channel /SOUND-1 missing its 100 ohm load resistor to /GND. Probe audio resistor network unpowered."), TEXT("R4 measures ~100 ohm between /SOUND-1 and /GND.") },
				{ TEXT("R12"), TEXT("Master clock output /SYSTEM-CLK has abnormal termination impedance to /GND. Check the 510 ohm resistor path."), TEXT("R12 measures ~510 ohm between /SYSTEM-CLK and /GND.") },
				{ TEXT("Q1"),  TEXT("Composite video buffer stage is dead — zero 15.734 kHz output on /EXP-VIDEO and /VIDEO despite live /VCC."), TEXT("/VIDEO returns to 15.734 kHz composite; Q1 E->B diode ~0.66V.") }
			};
			for (const FOpenEntry& E : MedOpens)
			{
				const FName Ref(E.Ref);
				if (HasValidComp(Ref, EFaultMode::OpenCircuit))
				{
					FProblemCandidate C;
					MakeOpenCandidate(Ref, *FindSpecPtr(Ref), EProblemDifficulty::Medium, E.Symp, E.Ok, C);
					Pool.Add(C);
				}
			}
			const TCHAR* MedCaps[] = { TEXT("C1"), TEXT("C23") };
			for (const TCHAR* RefStr : MedCaps)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::DegradedHighESR))
				{
					FProblemCandidate C;
					MakeDegradedCapCandidate(Ref, *FindSpecPtr(Ref), EProblemDifficulty::Medium, C);
					Pool.Add(C);
				}
			}
		}
		else
		{
			const TCHAR* HardShorts[] = { TEXT("C10"), TEXT("C13"), TEXT("C19"), TEXT("C24"), TEXT("C26"), TEXT("C32"), TEXT("C38"), TEXT("C39"), TEXT("C40"), TEXT("BC1"), TEXT("BC2") };
			for (const TCHAR* RefStr : HardShorts)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::ShortToGround))
				{
					const FBoardComponentSpec& Spec = *FindSpecPtr(Ref);
					const FName Rail = (Spec.NetA == NetGND) ? Spec.NetB : Spec.NetA;
					FProblemCandidate C;
					MakeShortTitleAndSymptom(Ref, Spec, Rail, EProblemDifficulty::Hard, C);
					Pool.Add(C);
				}
			}
			struct FOpenEntry { const TCHAR* Ref; const TCHAR* Symp; const TCHAR* Ok; };
			const FOpenEntry HardOpens[] = {
				{ TEXT("R16"), TEXT("No visual damage. The /~{NMI} pull-up impedance measures higher than expected (10K alone instead of ~4.9K parallel)."), TEXT("R16 || RA1 measures ~4.9K ohm between /VCC and /~{NMI}.") },
				{ TEXT("R17"), TEXT("No visual damage. CIC 4 MHz oscillator feedback path is open; measure the 2.2K bias resistor unpowered."), TEXT("R17 measures ~2.2K ohm between Net-(R1-Pad1) and Net-(C6-Pad2).") },
				{ TEXT("R18"), TEXT("No visual damage. CIC lock-out data-in path is open between cartridge edge /CIC-TO-MB and U10."), TEXT("R18 measures ~1.0K ohm.") },
				{ TEXT("R19"), TEXT("No visual damage. CIC lock-out data-out path is open between /CIC-TO-CART and U10."), TEXT("R19 measures ~1.0K ohm.") },
				{ TEXT("R11"), TEXT("No visual damage. 21.477 MHz clock collector bias path to /VCC is open."), TEXT("R11 measures ~1.2K ohm.") },
				{ TEXT("Q2"),  TEXT("No visual damage. Master 21.477 MHz oscillator is completely dead (0 Hz on /SYSTEM-CLK, /CPU-CLK, /PPU-CLK)."), TEXT("/SYSTEM-CLK = 21.477 MHz; Q2 B->E diode ~0.67V.") },
				{ TEXT("Q3"),  TEXT("No visual damage. Oscillator runs at Q2 collector, yet /SYSTEM-CLK and /CPU-CLK buffer outputs are 0 Hz."), TEXT("/SYSTEM-CLK = 21.477 MHz; Q3 B->E diode ~0.67V.") },
				{ TEXT("X1"),  TEXT("No visual damage. Master 21.477 MHz quartz crystal stopped oscillating (0 Hz on /SYSTEM-CLK)."), TEXT("/SYSTEM-CLK = 21.477 MHz.") },
				{ TEXT("X2"),  TEXT("No visual damage. CIC 4.000 MHz ceramic resonator stopped oscillating (0 Hz on /CIC-CLK)."), TEXT("/CIC-CLK = 4.000 MHz.") },
				{ TEXT("D1"),  TEXT("No visual damage. Zener clamp diode on /CIC-TO-MB measures OL in Diode mode."), TEXT("D1 forward drop ~0.64V (/GND -> /CIC-TO-MB).") },
				{ TEXT("D2"),  TEXT("No visual damage. Zener clamp diode on /CIC-TO-CART measures OL in Diode mode."), TEXT("D2 forward drop ~0.64V (/GND -> /CIC-TO-CART).") }
			};
			for (const FOpenEntry& E : HardOpens)
			{
				const FName Ref(E.Ref);
				if (HasValidComp(Ref, EFaultMode::OpenCircuit))
				{
					FProblemCandidate C;
					MakeOpenCandidate(Ref, *FindSpecPtr(Ref), EProblemDifficulty::Hard, E.Symp, E.Ok, C);
					Pool.Add(C);
				}
			}
			if (HasValidComp(TEXT("C9"), EFaultMode::DegradedHighESR))
			{
				FProblemCandidate C;
				MakeDegradedCapCandidate(TEXT("C9"), *FindSpecPtr(TEXT("C9")), EProblemDifficulty::Hard, C);
				Pool.Add(C);
			}
		}
	}
	else // ASUS ROG Z790
	{
		if (TargetDiff == EProblemDifficulty::Easy)
		{
			const TCHAR* EasyShorts[] = {
				TEXT("PC14"), TEXT("PC1"), TEXT("PC2"), TEXT("PC3"), TEXT("PC4"), TEXT("PC5"), TEXT("PC12"),
				TEXT("PC13"), TEXT("PC21"), TEXT("PC23"), TEXT("PC15"), TEXT("PC6"), TEXT("PC7"), TEXT("PC8"), TEXT("PC9"),
				TEXT("PQ1"), TEXT("PQ2"), TEXT("PQ3"), TEXT("PQ4"), TEXT("PQ5"), TEXT("PQ6")
			};
			for (const TCHAR* RefStr : EasyShorts)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::ShortToGround))
				{
					const FBoardComponentSpec& Spec = *FindSpecPtr(Ref);
					const FName Rail = (Spec.NetA == AsusGND) ? Spec.NetB : Spec.NetA;
					FProblemCandidate C;
					MakeShortTitleAndSymptom(Ref, Spec, Rail, EProblemDifficulty::Easy, C);
					Pool.Add(C);
				}
			}
		}
		else if (TargetDiff == EProblemDifficulty::Medium)
		{
			const TCHAR* MedShorts[] = {
				TEXT("PC10"), TEXT("PC11"), TEXT("PC20"), TEXT("PC22"),
				TEXT("CC1"), TEXT("CC2"), TEXT("CC3"), TEXT("CC4"), TEXT("CC5"), TEXT("CC6"), TEXT("CC7"), TEXT("CC8"), TEXT("CC9"), TEXT("CC10")
			};
			for (const TCHAR* RefStr : MedShorts)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::ShortToGround))
				{
					const FBoardComponentSpec& Spec = *FindSpecPtr(Ref);
					const FName Rail = (Spec.NetA == AsusGND) ? Spec.NetB : Spec.NetA;
					FProblemCandidate C;
					MakeShortTitleAndSymptom(Ref, Spec, Rail, EProblemDifficulty::Medium, C);
					Pool.Add(C);
				}
			}
			struct FOpenEntry { const TCHAR* Ref; const TCHAR* Symp; const TCHAR* Ok; };
			const FOpenEntry MedOpens[] = {
				{ TEXT("PL13"),    TEXT("DDR5 +1V1_VDDQ rail is missing while +5V_MAIN and +3V3_MAIN are healthy. Inspect the memory buck choke."), TEXT("+1V1_VDDQ = 1.10V; PL13 = ~0.05 ohm.") },
				{ TEXT("PL1"),     TEXT("CPU VCORE 12-phase rail stays at 0V even though PWR_OK is active. Check VRM phase-1 power choke."), TEXT("VCORE = 1.24V, PWM_SW_PH1 = 500 kHz.") },
				{ TEXT("PU3"),     TEXT("+3V3_SB standby rail is dead even with +5V_SB live at TP_5VSB. Check the standby LDO regulator."), TEXT("+3V3_SB = 3.30V, board POSTs.") },
				{ TEXT("U_BUCK1"), TEXT("Z790 PCH +1V8_PCH rail is 0V while +3V3_MAIN is healthy. Check the 1.8V buck regulator IC."), TEXT("+1V8_PCH = 1.80V.") },
				{ TEXT("PD1"),     TEXT("CMOS RTC_VCC rail drops even with a fresh CR2032 battery (VBAT_3V = 3.02V). Check the Schottky diode."), TEXT("RTC_VCC = 2.74V; PD1 Vf = ~0.28V.") },
				{ TEXT("PR5"),     TEXT("100 MHz BCLK termination resistor path is open. Measure SMD resistor between CLK_100M_BCLK and GND."), TEXT("PR5 = ~100 ohm.") },
				{ TEXT("PR6"),     TEXT("VRM enable pull-up path between +3V3_MAIN and EN_VRM reads open. Measure PR6 unpowered."), TEXT("PR6 = ~510 ohm.") }
			};
			for (const FOpenEntry& E : MedOpens)
			{
				const FName Ref(E.Ref);
				if (HasValidComp(Ref, EFaultMode::OpenCircuit))
				{
					FProblemCandidate C;
					MakeOpenCandidate(Ref, *FindSpecPtr(Ref), EProblemDifficulty::Medium, E.Symp, E.Ok, C);
					Pool.Add(C);
				}
			}
			const TCHAR* MedCaps[] = { TEXT("PC14"), TEXT("PC13") };
			for (const TCHAR* RefStr : MedCaps)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::DegradedHighESR))
				{
					FProblemCandidate C;
					MakeDegradedCapCandidate(Ref, *FindSpecPtr(Ref), EProblemDifficulty::Medium, C);
					Pool.Add(C);
				}
			}
		}
		else
		{
			const TCHAR* HardShorts[] = {
				TEXT("CC11"), TEXT("CC12"), TEXT("CC13"), TEXT("CC14"), TEXT("CC15"), TEXT("CC16"), TEXT("CC17"), TEXT("CC18"),
				TEXT("CC19"), TEXT("CC20"), TEXT("CC21"), TEXT("CC22"), TEXT("CC23"), TEXT("CC24"), TEXT("CC25"), TEXT("CC26"), TEXT("CC27"), TEXT("CC28"),
				TEXT("PQ7"), TEXT("PQ8"), TEXT("PQ9"), TEXT("PQ10"), TEXT("PQ11"), TEXT("PQ12")
			};
			for (const TCHAR* RefStr : HardShorts)
			{
				const FName Ref(RefStr);
				if (HasValidComp(Ref, EFaultMode::ShortToGround))
				{
					const FBoardComponentSpec& Spec = *FindSpecPtr(Ref);
					const FName Rail = (Spec.NetA == AsusGND) ? Spec.NetB : Spec.NetA;
					FProblemCandidate C;
					MakeShortTitleAndSymptom(Ref, Spec, Rail, EProblemDifficulty::Hard, C);
					Pool.Add(C);
				}
			}
			struct FOpenEntry { const TCHAR* Ref; const TCHAR* Symp; const TCHAR* Ok; };
			const FOpenEntry HardOpens[] = {
				{ TEXT("PR1"),  TEXT("No visual damage. ATX PS_ON# pull-up resistor path reads open. Probe SMD resistors near J_ATX24."), TEXT("PR1 = 10K ohm.") },
				{ TEXT("PR2"),  TEXT("No visual damage. VRM I2C SDA pull-up resistor is open."), TEXT("PR2 = 4.7K ohm.") },
				{ TEXT("PR3"),  TEXT("No visual damage. VRM I2C SCL pull-up resistor is open."), TEXT("PR3 = 4.7K ohm.") },
				{ TEXT("PR4"),  TEXT("No visual damage. PWR_OK pull-up resistor to +5V_MAIN is open."), TEXT("PR4 = 1K ohm.") },
				{ TEXT("PR7"),  TEXT("No visual damage. Standby EN_VRM pull-up resistor is open."), TEXT("PR7 = 2.2K ohm.") },
				{ TEXT("PR8"),  TEXT("No visual damage. Audio left output load resistor is open."), TEXT("PR8 = 220 ohm.") },
				{ TEXT("PR9"),  TEXT("No visual damage. Audio right output load resistor is open."), TEXT("PR9 = 220 ohm.") },
				{ TEXT("PR10"), TEXT("No visual damage. SPI_CLK pull-up resistor to +1V8_PCH is open."), TEXT("PR10 = 10K ohm.") },
				{ TEXT("PR11"), TEXT("No visual damage. RTC backup series resistor PR11 reads OL."), TEXT("PR11 = 1K ohm.") },
				{ TEXT("PR13"), TEXT("No visual damage. DDR5 DQ0 termination resistor reads open."), TEXT("PR13 = 49.9 ohm.") },
				{ TEXT("PR14"), TEXT("No visual damage. SDA_VRM 10K pull-up resistor to +3V3_MAIN reads open."), TEXT("PR14 = 10K ohm.") },
				{ TEXT("PR17"), TEXT("No visual damage. 24 MHz PCH clock termination resistor is open."), TEXT("PR17 = 100 ohm.") },
				{ TEXT("PR18"), TEXT("No visual damage. 25 MHz LAN clock termination resistor is open."), TEXT("PR18 = 100 ohm.") },
				{ TEXT("PR22"), TEXT("No visual damage. 32.768 kHz RTC clock load resistor is open."), TEXT("PR22 = 100 ohm.") },
				{ TEXT("PR24"), TEXT("No visual damage. +1V8_PCH bleed/load resistor PR24 reads open."), TEXT("PR24 = 100 ohm.") },
				{ TEXT("Y1"),   TEXT("No visual damage. 24 MHz Z790 PCH clock is dead (0 Hz) despite all power rails OK."), TEXT("CLK_24M_PCH = 24.000 MHz.") },
				{ TEXT("Y2"),   TEXT("No visual damage. 32.768 kHz RTC oscillator is dead (0 Hz) even with CR2032 battery live."), TEXT("CLK_32K_RTC = 32.768 kHz.") },
				{ TEXT("Y3"),   TEXT("No visual damage. 25 MHz Intel I226-V LAN crystal is dead (0 Hz)."), TEXT("CLK_25M_LAN = 25.000 MHz.") },
				{ TEXT("PU1"),  TEXT("No visual damage. +12V/+5V/+3V3 are all alive, yet VCORE/1V8/PWR_OK never start. Suspect PWM controller."), TEXT("VCORE = 1.24V, PWR_OK = 5.00V.") },
				{ TEXT("PD1"),  TEXT("No visual damage. RTC_VCC voltage reads low; test Schottky diode PD1 in Diode mode."), TEXT("PD1 Vf ~0.28V (VBAT_3V -> RTC_VCC).") }
			};
			for (const FOpenEntry& E : HardOpens)
			{
				const FName Ref(E.Ref);
				if (HasValidComp(Ref, EFaultMode::OpenCircuit))
				{
					FProblemCandidate C;
					MakeOpenCandidate(Ref, *FindSpecPtr(Ref), EProblemDifficulty::Hard, E.Symp, E.Ok, C);
					Pool.Add(C);
				}
			}
		}
	}

	if (Pool.Num() == 0)
	{
		return SetDefaultBoardProblem();
	}

	// Avoid repeating the previous fault when multiple candidates exist
	TArray<int32> ValidIndices;
	for (int32 i = 0; i < Pool.Num(); ++i)
	{
		if (Pool.Num() <= 1 || Pool[i].Designator != LastGeneratedFaultDesignator)
		{
			ValidIndices.Add(i);
		}
	}
	const int32 ChosenIdx = ValidIndices[Rng.RandRange(0, ValidIndices.Num() - 1)];
	const FProblemCandidate& Chosen = Pool[ChosenIdx];
	const FBoardComponentSpec* CompSpec = FindSpecPtr(Chosen.Designator);

	ClearAllFaults();
	bBoardPowered = true;

	FBoardProblem Prob;
	Prob.ProblemId = FString::Printf(TEXT("PROB-%03d"), ProblemCounter++);
	Prob.BoardProfile = ActiveBoardProfile;
	Prob.Difficulty = Chosen.Difficulty;
	Prob.Title = Chosen.Title;
	Prob.SymptomBrief = Chosen.Symptom;
	Prob.FaultDesignator = Chosen.Designator;
	Prob.ComponentValue = CompSpec ? CompSpec->ValueString : TEXT("");
	Prob.FaultMode = Chosen.FaultMode;
	Prob.AffectedNet = Chosen.AffectedNet;
	Prob.ReferenceNet = Chosen.ReferenceNet;
	Prob.VisualCue = Chosen.VisualCue;
	Prob.BurnIntensity = (Chosen.VisualCue == EProblemVisualCue::BurnDamage) ? 1.0f : ((Chosen.VisualCue == EProblemVisualCue::SubtleScorch) ? 0.55f : 0.0f);
	Prob.bCanBeSeenVisually = (Chosen.VisualCue != EProblemVisualCue::None);
	Prob.bIsSolved = false;
	Prob.bSolutionRevealed = false;
	Prob.RootCauseSummary = FString::Printf(TEXT("%s (%s) suffered a %s fault affecting %s."),
		*Chosen.Designator.ToString(),
		*Prob.ComponentValue,
		Chosen.FaultMode == EFaultMode::ShortToGround ? TEXT("short-to-ground") : (Chosen.FaultMode == EFaultMode::DegradedHighESR ? TEXT("degraded/leaky ESR") : TEXT("open-circuit")),
		*Chosen.AffectedNet.ToString());
	Prob.DiagnosticSteps = { Chosen.Step1, Chosen.Step2, Chosen.Step3 };
	Prob.RepairAction = Chosen.Repair;
	Prob.ExpectedHealthyReading = Chosen.HealthyReading;
	Prob.ChecklistLabels = {
		FString::Printf(TEXT("Check reference rail (%s)"), *Chosen.ReferenceNet.ToString()),
		FString::Printf(TEXT("Detect fault symptom on %s"), *Chosen.AffectedNet.ToString()),
		TEXT("Isolate & submit faulty component")
	};

	ApplyComponentFault(Chosen.Designator, Chosen.FaultMode, Prob.bCanBeSeenVisually, Chosen.VisualNote);

	ActiveProblem = Prob;
	LastGeneratedFaultDesignator = Chosen.Designator;
	return ActiveProblem;
}

bool UCircuitGraphComponent::RepairActiveProblem()
{
	ClearAllFaults();
	ActiveProblem.bIsSolved = true;
	ActiveProblem.bSolutionRevealed = true;
	return true;
}

bool UCircuitGraphComponent::SubmitDiagnosis(FName GuessedDesignator)
{
	if (!ActiveProblem.IsValid() || GuessedDesignator.IsNone())
	{
		return false;
	}
	if (GuessedDesignator == ActiveProblem.FaultDesignator)
	{
		ActiveProblem.bIsSolved = true;
		ActiveProblem.bSolutionRevealed = true;
		return true;
	}
	return false;
}

void UCircuitGraphComponent::SetSolutionRevealed(bool bRevealed)
{
	ActiveProblem.bSolutionRevealed = bRevealed;
}

bool UCircuitGraphComponent::SetComponentInstalled(FName Designator, bool bInstalled)
{
	FBoardComponentSpec* Spec = FindSpecPtr(Designator);
	if (!Spec)
	{
		return false;
	}
	Spec->bIsInstalled = bInstalled;
	SolveCircuit();
	return true;
}

bool UCircuitGraphComponent::IsBoardHealthy() const
{
	if (!bBoardPowered || HasAnyActiveFault())
	{
		return false;
	}
	if (ActiveBoardProfile == EMotherboardProfile::ASUS_ROG_Z790)
	{
		return !IsNetShortedToGround(Asus3V3)
			&& FMath::Abs(GetNetVoltage(Asus3V3) - 3.31f) < 0.25f
			&& FMath::Abs(GetNetVoltage(AsusVCore) - 1.24f) < 0.20f;
	}
	return !IsNetShortedToGround(NetVCC)
		&& FMath::Abs(GetNetVoltage(NetVCC) - 5.0f) < 0.35f;
}

bool UCircuitGraphComponent::FindComponentSpec(FName Designator, FBoardComponentSpec& OutSpec) const
{
	if (const FBoardComponentSpec* Found = FindSpecPtr(Designator))
	{
		OutSpec = *Found;
		return true;
	}
	return false;
}

const FBoardComponentSpec* UCircuitGraphComponent::FindSpecPtr(FName Designator) const
{
	for (const FBoardComponentSpec& Spec : Components)
	{
		if (Spec.Designator == Designator)
		{
			return &Spec;
		}
	}
	return nullptr;
}

FBoardComponentSpec* UCircuitGraphComponent::FindSpecPtr(FName Designator)
{
	for (FBoardComponentSpec& Spec : Components)
	{
		if (Spec.Designator == Designator)
		{
			return &Spec;
		}
	}
	return nullptr;
}
