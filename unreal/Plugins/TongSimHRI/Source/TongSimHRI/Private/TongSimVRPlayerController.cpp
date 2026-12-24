// Copyright Epic Games, Inc. All Rights Reserved.

#include "TongSimVRPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "TongSimCameraControllerComponent.h"
#include "TongSimCrowdFollowCameraSubsystem.h"
#include "TongSimPlayerState.h"
#include "UObject/ConstructorHelpers.h"

ATongSimVRPlayerController::ATongSimVRPlayerController()
{
	// The native controller is also used without a Blueprint subclass.
	static ConstructorHelpers::FObjectFinderOptional<UInputMappingContext> VRInputContext(
		TEXT("/Game/VR_Control/Input/IMC_VRInputContext.IMC_VRInputContext"));
	if (UInputMappingContext* Context = VRInputContext.Get())
	{
		DefaultMappingContexts.AddUnique(Context);
	}

	FollowCameraControllerComponent =
		CreateDefaultSubobject<UTongSimCameraControllerComponent>(TEXT("FollowCameraControllerComponent"));
}

void ATongSimVRPlayerController::BeginPlay()
{
	Super::BeginPlay();
	ConfigureObservationControlsIfNeeded();

}

void ATongSimVRPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

		}
	}

	ConfigureObservationControlsIfNeeded();
}

// MyPlayerController.h
// MyPlayerController.cpp
void ATongSimVRPlayerController::BeginPlayingState()
{
	Super::BeginPlayingState();
	ConfigureObservationControlsIfNeeded();
	ReapplyVRInputMappings_Robust();
}

void ATongSimVRPlayerController::PostSeamlessTravel()
{
	Super::PostSeamlessTravel();
	bObservationInputConfigured = false;
	ConfigureObservationControlsIfNeeded();
	ReapplyVRInputMappings_Robust();
}

void ATongSimVRPlayerController::ClientRestart_Implementation(APawn* NewPawn)
{
	Super::ClientRestart_Implementation(NewPawn);
	ConfigureObservationControlsIfNeeded();
	ReapplyVRInputMappings_Robust();
}

bool ATongSimVRPlayerController::ShouldEnableObservationControls() const
{
	// Skip observation input on VR clients to preserve their camera controls and input mappings.
	const ATongSimPlayerState* TongSimPlayerState = GetPlayerState<ATongSimPlayerState>();
	return IsLocalPlayerController() &&
		TongSimPlayerState != nullptr &&
		TongSimPlayerState->ClientMode != ETongSimPlayerClientType::VR;
}

void ATongSimVRPlayerController::ConfigureObservationControlsIfNeeded()
{
	if (bObservationInputConfigured || !ShouldEnableObservationControls())
	{
		return;
	}

	InitializeCrowdObservationSubsystem();

	if (FollowCameraControllerComponent)
	{
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			FollowCameraControllerComponent->SetupPlayerInput(EnhancedInputComponent);
		}
	}

	if (bEnableCrowdFollowHotkeys && InputComponent)
	{
		InputComponent->BindKey(
			ObservePreviousCrowdAgentKey,
			IE_Pressed,
			this,
			&ATongSimVRPlayerController::ObservePreviousCrowdAgent);
		InputComponent->BindKey(
			ObserveNextCrowdAgentKey,
			IE_Pressed,
			this,
			&ATongSimVRPlayerController::ObserveNextCrowdAgent);
		InputComponent->BindKey(
			StopObservingCrowdAgentKey,
			IE_Pressed,
			this,
			&ATongSimVRPlayerController::StopObservingCrowdAgent);
		InputComponent->BindKey(
			RefreshObservedCrowdAgentListKey,
			IE_Pressed,
			this,
			&ATongSimVRPlayerController::RefreshObservedCrowdAgentList);
	}

	// Non-VR observation needs the cursor for right-drag rotation and wheel zoom.
	FInputModeGameAndUI ObservationInputMode;
	ObservationInputMode.SetHideCursorDuringCapture(false);
	SetInputMode(ObservationInputMode);
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	bObservationInputConfigured = true;
}

void ATongSimVRPlayerController::InitializeCrowdObservationSubsystem()
{
	if (!ShouldEnableObservationControls())
	{
		return;
	}

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UTongSimCrowdFollowCameraSubsystem* ObservationSubsystem =
			LP->GetSubsystem<UTongSimCrowdFollowCameraSubsystem>())
		{
			ObservationSubsystem->SetPlayerController(this);
		}
	}
}

void ATongSimVRPlayerController::ObservePreviousCrowdAgent()
{
	if (!ShouldEnableObservationControls())
	{
		return;
	}

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UTongSimCrowdFollowCameraSubsystem* ObservationSubsystem =
			LP->GetSubsystem<UTongSimCrowdFollowCameraSubsystem>())
		{
			ObservationSubsystem->FollowPreviousCrowdAgent();
		}
	}
}

void ATongSimVRPlayerController::ObserveNextCrowdAgent()
{
	if (!ShouldEnableObservationControls())
	{
		return;
	}

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UTongSimCrowdFollowCameraSubsystem* ObservationSubsystem =
			LP->GetSubsystem<UTongSimCrowdFollowCameraSubsystem>())
		{
			ObservationSubsystem->FollowNextCrowdAgent();
		}
	}
}

void ATongSimVRPlayerController::StopObservingCrowdAgent()
{
	if (!ShouldEnableObservationControls())
	{
		return;
	}

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UTongSimCrowdFollowCameraSubsystem* ObservationSubsystem =
			LP->GetSubsystem<UTongSimCrowdFollowCameraSubsystem>())
		{
			ObservationSubsystem->StopFollowingCrowdAgent();
		}
	}
}

void ATongSimVRPlayerController::RefreshObservedCrowdAgentList()
{
	if (!ShouldEnableObservationControls())
	{
		return;
	}

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UTongSimCrowdFollowCameraSubsystem* ObservationSubsystem =
			LP->GetSubsystem<UTongSimCrowdFollowCameraSubsystem>())
		{
			ObservationSubsystem->RefreshObservableCrowdAgents(true);
		}
	}
}

void ATongSimVRPlayerController::ReapplyVRInputMappings_Robust()
{
	if (!IsLocalPlayerController()) return;

	auto ApplyOnce = [this]()
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
            Subsystem->ClearAllMappings();
			// Keep contexts installed by the possessed Pawn and other input owners.

			for (UInputMappingContext* IMC : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(IMC, 0);
			}

			// Add follow-camera input only on non-VR clients.
			if (FollowCameraControllerComponent && ShouldEnableObservationControls())
			{
				FollowCameraControllerComponent->ApplyInputMappingContext(this);
			}

			// Force control mappings to rebuild for OpenXR.
			Subsystem->RequestRebuildControlMappings();
		}

		if (ShouldEnableObservationControls())
		{
			// Restore mouse input after Travel/Restart in observation mode.
			FInputModeGameAndUI ObservationInputMode;
			ObservationInputMode.SetHideCursorDuringCapture(false);
			SetInputMode(ObservationInputMode);
			bShowMouseCursor = true;
			bEnableClickEvents = true;
			bEnableMouseOverEvents = true;
		}
		else
		{
			FInputModeGameOnly Mode;
			SetInputMode(Mode);
			bShowMouseCursor = false;
			bEnableClickEvents = false;
			bEnableMouseOverEvents = false;
		}
	};

	ApplyOnce();

	// Retry after OpenXR and device synchronization complete.
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(ReapplyIMCTimer);
		W->GetTimerManager().SetTimer(ReapplyIMCTimer, [ApplyOnce]()
		{
			ApplyOnce();
		}, 0.35f, false);
	}
}
