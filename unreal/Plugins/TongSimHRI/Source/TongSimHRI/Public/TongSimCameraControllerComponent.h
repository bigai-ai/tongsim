#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputActionValue.h"
#include "TongSimCameraControllerComponent.generated.h"

class USpringArmComponent;
class UInputMappingContext;
class UInputAction;
class UEnhancedInputComponent;
class APlayerController;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TONGSIMHRI_API UTongSimCameraControllerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTongSimCameraControllerComponent();

	void SetupPlayerInput(UEnhancedInputComponent* PlayerInputComponent);

	void ApplyInputMappingContext(APlayerController* InPlayerController);

	void InitializeForViewTarget(AActor* NewViewTarget);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Create default mouse camera input at runtime when no input assets are configured.
	// Right Mouse Button enables rotation; Mouse X/Y controls the view.
	// Mouse Wheel adjusts flight speed in free flight and zoom in follow mode.
	void EnsureRuntimeInputAssets();

	// === Enhanced Input ===
	UPROPERTY(EditDefaultsOnly, Category="Input")
	UInputMappingContext* CameraMappingContext;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	UInputAction* LookAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	UInputAction* ZoomAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	UInputAction* RotateAction;

	void CacheOwningPlayerController();

private:
	bool HasPendingInterpolation() const;
	void RefreshTickState();
	void SnapCameraStateToTarget();

	UPROPERTY()
	TObjectPtr<APlayerController> PC;

	UPROPERTY()
	TObjectPtr<USpringArmComponent> CachedSpringArm;

	float TargetPitch;
	float TargetYaw;
	float TargetArmLength;
	float SmoothedPitch;
	float SmoothedYaw;
	float SmoothedArmLength;

	bool bIsRightMouseDown = false;
	bool bAllowZoom = false;
	bool bUseMouseWheelForFreeFlySpeed = false;

	UPROPERTY(EditAnywhere, Category="Camera|Sensitivity")
	float MouseSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, Category="Camera|Zoom")
	float ZoomSpeed = 100.f;

	UPROPERTY(EditAnywhere, Category="Camera|Zoom")
	float MinZoom = 150.f;

	UPROPERTY(EditAnywhere, Category="Camera|Zoom")
	float MaxZoom = 20000.f;

	UPROPERTY(EditAnywhere, Category="Camera|FreeFly", meta=(ClampMin="100.0"))
	float FreeFlySpeedDefault = 2200.0f;

	UPROPERTY(EditAnywhere, Category="Camera|FreeFly", meta=(ClampMin="1.0"))
	float FreeFlySpeedStep = 200.0f;

	UPROPERTY(EditAnywhere, Category="Camera|FreeFly", meta=(ClampMin="100.0"))
	float FreeFlySpeedMin = 400.0f;

	UPROPERTY(EditAnywhere, Category="Camera|FreeFly", meta=(ClampMin="100.0"))
	float FreeFlySpeedMax = 100000.0f;

	UPROPERTY(EditAnywhere, Category="Camera|Smoothing")
	float RotationSmoothSpeed = 10.f;

	UPROPERTY(EditAnywhere, Category="Camera|Smoothing")
	float ZoomSmoothSpeed = 10.f;

	UPROPERTY(EditAnywhere, Category="Camera|Limits")
	float MinPitch = -90.f;

	UPROPERTY(EditAnywhere, Category="Camera|Limits")
	float MaxPitch = 2.f;

	void OnLook(const FInputActionValue& Value);
	void OnZoom(const FInputActionValue& Value);
	void OnRotatePressed(const FInputActionValue& Value);
	void OnRotateReleased(const FInputActionValue& Value);
};
