#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

class AController;
class AGameModeBase;
class APawn;
class APlayerController;

namespace TongSimHRI::Players
{
	TONGSIMHRI_API void ConfigureDefaults(AGameModeBase& Mode, TSubclassOf<APawn>& ObserverPawnClass);
	TONGSIMHRI_API void InitPlayer(APlayerController* Controller, const FString& Options);
	TONGSIMHRI_API void RestartPlayer(AGameModeBase& Mode, AController* Controller, TSubclassOf<APawn> ObserverPawnClass);
}
