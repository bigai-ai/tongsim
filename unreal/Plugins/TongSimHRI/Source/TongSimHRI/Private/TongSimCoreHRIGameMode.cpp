#include "TongSimCoreHRIGameMode.h"

#include "TongSimCrowdManager.h"
#include "TongSimHRIPlayers.h"

ATongSimCoreHRIGameMode::ATongSimCoreHRIGameMode()
{
	TongSimHRI::Players::ConfigureDefaults(*this, ObserverPawnClass);
}

void ATongSimCoreHRIGameMode::StartPlay()
{
	Super::StartPlay();
	ATongSimCrowdManager::StartForWorld(GetWorld());
}

FString ATongSimCoreHRIGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
	const FString& Options, const FString& Portal)
{
	FString Error = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
	if (Error.IsEmpty())
	{
		TongSimHRI::Players::InitPlayer(NewPlayerController, Options);
	}
	return Error;
}

void ATongSimCoreHRIGameMode::RestartPlayer(AController* NewPlayer)
{
	TongSimHRI::Players::RestartPlayer(*this, NewPlayer, ObserverPawnClass);
}
