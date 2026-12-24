#include "TongSimHRIPlayers.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TongSimCameraControllerComponent.h"
#include "TongSimGhostAgent.h"
#include "TongSimPlayerState.h"
#include "TongSimVRCharacterAgent.h"
#include "TongSimVRPlayerController.h"

namespace TongSimHRI::Players
{
	namespace
	{
		ETongSimPlayerClientType ParseClientMode(const FString& Options)
		{
			const FString Mode = UGameplayStatics::ParseOption(Options, TEXT("clientmode"));
			if (Mode.Equals(TEXT("vr"), ESearchCase::IgnoreCase))
			{
				return ETongSimPlayerClientType::VR;
			}
			if (Mode.Equals(TEXT("robot"), ESearchCase::IgnoreCase))
			{
				return ETongSimPlayerClientType::Robot;
			}
			return ETongSimPlayerClientType::Unknown;
		}

		ATongSimGhostAgent* FindUnpossessedObserver(UWorld& World)
		{
			for (TActorIterator<ATongSimGhostAgent> It(&World); It; ++It)
			{
				if (IsValid(*It) && !IsValid(It->GetController()))
				{
					return *It;
				}
			}
			return nullptr;
		}
	}

	void ConfigureDefaults(AGameModeBase& Mode, TSubclassOf<APawn>& ObserverPawnClass)
	{
		Mode.DefaultPawnClass = nullptr;
		Mode.PlayerControllerClass = ATongSimVRPlayerController::StaticClass();
		Mode.PlayerStateClass = ATongSimPlayerState::StaticClass();
		ObserverPawnClass = ATongSimGhostAgent::StaticClass();
	}

	void InitPlayer(APlayerController* Controller, const FString& Options)
	{
		ETongSimPlayerClientType Mode = ParseClientMode(Options);
		// A configured VR pawn should work in PIE without requiring a clientmode URL option.
		if (Mode == ETongSimPlayerClientType::Unknown && Controller && Controller->GetWorld())
		{
			if (AGameModeBase* GameMode = Controller->GetWorld()->GetAuthGameMode())
			{
				UClass* PawnClass = GameMode->GetDefaultPawnClassForController(Controller);
				if (PawnClass && PawnClass->IsChildOf(ATongSimVRCharacterAgent::StaticClass()))
				{
					Mode = ETongSimPlayerClientType::VR;
				}
			}
		}
		if (ATongSimPlayerState* State = Controller ? Controller->GetPlayerState<ATongSimPlayerState>() : nullptr)
		{
			State->SetClientMode(Mode);
		}
		UE_LOG(LogTemp, Log, TEXT("[TongSim][HRI] Login: controller=%s mode=%s"),
			*GetNameSafe(Controller), *UEnum::GetValueAsString(Mode));
	}

	void RestartPlayer(AGameModeBase& Mode, AController* Controller, TSubclassOf<APawn> ObserverPawnClass)
	{
		UWorld* World = Mode.GetWorld();
		if (!World || !IsValid(Controller))
		{
			return;
		}

		const ATongSimPlayerState* State = Controller->GetPlayerState<ATongSimPlayerState>();
		const bool bIsVR = State && State->ClientMode == ETongSimPlayerClientType::VR;
		AActor* StartSpot = Mode.FindPlayerStart(Controller);
		const FTransform SpawnTransform = StartSpot ? StartSpot->GetActorTransform() : FTransform::Identity;

		// Honor the Blueprint's Default Pawn Class and the engine's spawn/possession hooks.
		// Explicit robot clients retain the observer path even when a default pawn is configured.
		if (Mode.GetDefaultPawnClassForController(Controller) &&
			(!State || State->ClientMode != ETongSimPlayerClientType::Robot))
		{
			if (StartSpot)
			{
				Mode.RestartPlayerAtPlayerStart(Controller, StartSpot);
			}
			else
			{
				Mode.RestartPlayerAtTransform(Controller, SpawnTransform);
			}
			return;
		}

		FActorSpawnParameters Params;
		Params.Owner = Controller;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		if (bIsVR)
		{
			const auto VRPawnClass = LoadClass<APawn>(nullptr,
				TEXT("/Game/VR_Control/BP_VRCharacter.BP_VRCharacter_C"));
			if (APawn* Pawn = VRPawnClass ? World->SpawnActor<APawn>(VRPawnClass, SpawnTransform, Params) : nullptr)
			{
				Controller->Possess(Pawn);
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("[TongSim][HRI] Failed to spawn the VR pawn"));
			}
			return;
		}

		APawn* Observer = FindUnpossessedObserver(*World);
		if (Observer)
		{
			Observer->SetActorTransform(SpawnTransform);
		}
		else if (ObserverPawnClass)
		{
			Observer = World->SpawnActor<APawn>(ObserverPawnClass, SpawnTransform, Params);
		}
		if (!Observer)
		{
			UE_LOG(LogTemp, Error, TEXT("[TongSim][HRI] Failed to spawn the observer pawn"));
			return;
		}

		Controller->Possess(Observer);
		if (APlayerController* Player = Cast<APlayerController>(Controller))
		{
			Player->SetViewTargetWithBlend(Observer, 0.0f);
			if (auto* Camera = Player->FindComponentByClass<UTongSimCameraControllerComponent>())
			{
				Camera->InitializeForViewTarget(Observer);
			}
		}
	}
}
