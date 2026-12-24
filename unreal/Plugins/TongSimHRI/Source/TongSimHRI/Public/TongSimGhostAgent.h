#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SpectatorPawn.h"
#include "InputActionValue.h"
#include "TongSimGhostAgent.generated.h"

class UTongSimCameraControllerComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class TONGSIMHRI_API ATongSimGhostAgent : public ASpectatorPawn
{
	GENERATED_BODY()

public:
	ATongSimGhostAgent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void MoveForward(float Val) override;
	virtual void MoveRight(float Val) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArmComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UTongSimCameraControllerComponent> CameraControllerComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> CycleTargetAction;

	// Enable legacy target scanning and switching in GhostAgent.
	// Disabled by default; PlayerController and LocalPlayerSubsystem manage targets instead.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Observation")
	bool bUseLegacyObservationInput = false;

	UPROPERTY(VisibleAnywhere, Category = "Observation")
	TArray<AActor*> ObservableTargets;

	int32 CurrentTargetIndex = -1;

	FTimerHandle TargetUpdateTimerHandle;

	UFUNCTION()
	void CollectAllTargets();

	void CycleViewTarget(const FInputActionValue& Value);

	void UpdateCameraTarget();
};
