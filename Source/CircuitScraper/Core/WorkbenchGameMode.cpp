// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/WorkbenchGameMode.h"
#include "Camera/WorkbenchCameraPawn.h"
#include "Core/WorkbenchPlayerController.h"
#include "UI/WorkbenchHUD.h"

AWorkbenchGameMode::AWorkbenchGameMode()
{
	DefaultPawnClass = AWorkbenchCameraPawn::StaticClass();
	PlayerControllerClass = AWorkbenchPlayerController::StaticClass();
	HUDClass = AWorkbenchHUD::StaticClass();
}
