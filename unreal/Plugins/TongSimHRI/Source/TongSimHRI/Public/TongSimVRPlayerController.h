// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "TongSimVRPlayerController.generated.h"

class UInputMappingContext;
class UTongSimCameraControllerComponent;
class ATongSimPlayerState;

/**
 *  Basic PlayerController class for a third person game
 *  Manages input mappings
 */
UCLASS()
class ATongSimVRPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATongSimVRPlayerController();
	
protected:
	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	// Reuse CrowdAgent SpringArm/Camera for non-VR observation target following.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Observation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTongSimCameraControllerComponent> FollowCameraControllerComponent;

	// Bind observation shortcuts only outside VR mode.
	UPROPERTY(EditAnywhere, Category = "Observation|Input")
	bool bEnableCrowdFollowHotkeys = true;

	UPROPERTY(EditAnywhere, Category = "Observation|Input")
	FKey ObservePreviousCrowdAgentKey = EKeys::LeftBracket;

	UPROPERTY(EditAnywhere, Category = "Observation|Input")
	FKey ObserveNextCrowdAgentKey = EKeys::RightBracket;

	UPROPERTY(EditAnywhere, Category = "Observation|Input")
	FKey StopObservingCrowdAgentKey = EKeys::Backslash;

	UPROPERTY(EditAnywhere, Category = "Observation|Input")
	FKey RefreshObservedCrowdAgentListKey = EKeys::Equals;

	/** Pointer to the mobile controls widget */

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	bool ShouldEnableObservationControls() const;

	// Initialize observation input lazily so VR clients receive no extra mappings or keyboard bindings.
	void ConfigureObservationControlsIfNeeded();

	void InitializeCrowdObservationSubsystem();
	void ObservePreviousCrowdAgent();
	void ObserveNextCrowdAgent();
	void StopObservingCrowdAgent();
	void RefreshObservedCrowdAgentList();
	
public:
	virtual void BeginPlayingState() override;
	virtual void PostSeamlessTravel() override;
	
public:
	// Override the RPC implementation rather than ClientRestart itself.
	virtual void ClientRestart_Implementation(APawn* NewPawn) override;
	
	void ReapplyVRInputMappings_Robust();
	FTimerHandle ReapplyIMCTimer;

	// Avoid duplicate bindings across SetupInputComponent, BeginPlayingState, and ClientRestart.
	bool bObservationInputConfigured = false;

};
