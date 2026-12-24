#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "TongSimCoreHRIGameMode.generated.h"

UCLASS()
class TONGSIMHRI_API ATongSimCoreHRIGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	ATongSimCoreHRIGameMode();

protected:
	virtual void StartPlay() override;
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
		const FString& Options, const FString& Portal) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	UPROPERTY(EditDefaultsOnly, Category = "TongSim|Classes")
	TSubclassOf<APawn> ObserverPawnClass;
};
