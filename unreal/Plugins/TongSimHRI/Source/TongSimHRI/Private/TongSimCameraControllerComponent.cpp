#include "TongSimCameraControllerComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Engine/Engine.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpectatorPawn.h"
#include "InputCoreTypes.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

namespace TongSimCameraController
{
	static constexpr float FreeFlyArmLength = 200.0f;
	static constexpr float RotationSettleTolerance = 0.01f;
	static constexpr float ZoomSettleTolerance = 0.1f;
	static constexpr uint64 FreeFlySpeedMessageKey = 841232U;

	static UFloatingPawnMovement* ResolveFreeFlyMovementComponent(APlayerController* PC)
	{
		if (!PC)
		{
			return nullptr;
		}

		ASpectatorPawn* SpectatorPawn = Cast<ASpectatorPawn>(PC->GetPawn());
		if (!SpectatorPawn || SpectatorPawn->GetAttachParentActor() != nullptr)
		{
			return nullptr;
		}

		return Cast<UFloatingPawnMovement>(SpectatorPawn->GetMovementComponent());
	}
}

UTongSimCameraControllerComponent::UTongSimCameraControllerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bWantsInitializeComponent = false;

	PC = nullptr;
	CachedSpringArm = nullptr;
	bIsRightMouseDown = false;
	bAllowZoom = false;
	bUseMouseWheelForFreeFlySpeed = false;
	
	TargetPitch = TargetYaw = TargetArmLength = 0.0f;
	SmoothedPitch = SmoothedYaw = SmoothedArmLength = 0.0f;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

bool UTongSimCameraControllerComponent::HasPendingInterpolation() const
{
	return CachedSpringArm &&
		(!FMath::IsNearlyEqual(SmoothedPitch, TargetPitch, TongSimCameraController::RotationSettleTolerance) ||
		 !FMath::IsNearlyEqual(SmoothedYaw, TargetYaw, TongSimCameraController::RotationSettleTolerance) ||
		 !FMath::IsNearlyEqual(
			 SmoothedArmLength,
			 TargetArmLength,
			 TongSimCameraController::ZoomSettleTolerance));
}

void UTongSimCameraControllerComponent::RefreshTickState()
{
	SetComponentTickEnabled(CachedSpringArm && HasPendingInterpolation());
}

void UTongSimCameraControllerComponent::SnapCameraStateToTarget()
{
	if (!CachedSpringArm)
	{
		return;
	}

	SmoothedPitch = TargetPitch;
	SmoothedYaw = TargetYaw;
	SmoothedArmLength = TargetArmLength;

	const float ClampedPitch = FMath::Clamp(TargetPitch, MinPitch, MaxPitch);
	CachedSpringArm->SetWorldRotation(FRotator(ClampedPitch, TargetYaw, 0.0f));
	CachedSpringArm->TargetArmLength = TargetArmLength;
}

void UTongSimCameraControllerComponent::EnsureRuntimeInputAssets()
{
	// Preserve complete input configurations supplied through Blueprints or assets.
	if (CameraMappingContext && LookAction && ZoomAction && RotateAction)
	{
		return;
	}

	// Create default mouse camera input at runtime when editor input assets are incomplete.
	CameraMappingContext = NewObject<UInputMappingContext>(this, TEXT("RuntimeCameraMappingContext"));

	LookAction = NewObject<UInputAction>(this, TEXT("RuntimeLookAction"));
	LookAction->ValueType = EInputActionValueType::Axis2D;

	ZoomAction = NewObject<UInputAction>(this, TEXT("RuntimeZoomAction"));
	ZoomAction->ValueType = EInputActionValueType::Axis1D;

	RotateAction = NewObject<UInputAction>(this, TEXT("RuntimeRotateAction"));
	RotateAction->ValueType = EInputActionValueType::Boolean;

	CameraMappingContext->MapKey(RotateAction, EKeys::RightMouseButton);
	CameraMappingContext->MapKey(ZoomAction, EKeys::MouseWheelAxis);
	CameraMappingContext->MapKey(LookAction, EKeys::MouseX);

	FEnhancedActionKeyMapping& LookYMapping = CameraMappingContext->MapKey(LookAction, EKeys::MouseY);
	if (UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(CameraMappingContext))
	{
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		LookYMapping.Modifiers.Add(Swizzle);
	}
	if (UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(CameraMappingContext))
	{
		Negate->bY = true;
		LookYMapping.Modifiers.Add(Negate);
	}
}

void UTongSimCameraControllerComponent::CacheOwningPlayerController()
{
	PC = Cast<APlayerController>(GetOwner());

	if (!PC)
	{
		if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
		{
			PC = Cast<APlayerController>(OwnerPawn->GetController());
		}
	}
}

void UTongSimCameraControllerComponent::ApplyInputMappingContext(APlayerController* InPlayerController)
{
	EnsureRuntimeInputAssets();

	if (InPlayerController)
	{
		PC = InPlayerController;
	}
	else
	{
		CacheOwningPlayerController();
	}

	if (!PC || !CameraMappingContext)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(CameraMappingContext, 1);
	}
}

void UTongSimCameraControllerComponent::SetupPlayerInput(UEnhancedInputComponent* PlayerInputComponent)
{
	EnsureRuntimeInputAssets();
	CacheOwningPlayerController();
	ApplyInputMappingContext(PC.Get());

	if (LookAction)   PlayerInputComponent->BindAction(LookAction,  ETriggerEvent::Triggered, this, &UTongSimCameraControllerComponent::OnLook);
	if (ZoomAction)   PlayerInputComponent->BindAction(ZoomAction,  ETriggerEvent::Triggered, this, &UTongSimCameraControllerComponent::OnZoom);
	if (RotateAction)
	{
		PlayerInputComponent->BindAction(RotateAction, ETriggerEvent::Started,   this, &UTongSimCameraControllerComponent::OnRotatePressed);
		PlayerInputComponent->BindAction(RotateAction, ETriggerEvent::Completed, this, &UTongSimCameraControllerComponent::OnRotateReleased);
	}
	UE_LOG(LogTemp, Log, TEXT("Input actions bound in CameraControllerComponent."));
}

void UTongSimCameraControllerComponent::InitializeForViewTarget(AActor* NewViewTarget)
{
	CacheOwningPlayerController();

	if (!NewViewTarget)
	{
		CachedSpringArm = nullptr;
		bAllowZoom = false;
		bUseMouseWheelForFreeFlySpeed = false;
		TargetPitch = TargetYaw = TargetArmLength = 0.0f;
		SmoothedPitch = SmoothedYaw = SmoothedArmLength = 0.0f;
		SetComponentTickEnabled(false);
		return;
	}

	CachedSpringArm = NewViewTarget->FindComponentByClass<USpringArmComponent>();

	if (CachedSpringArm)
	{
		UE_LOG(LogTemp, Log, TEXT("CameraControllerComponent cached SpringArm from '%s'."), *NewViewTarget->GetName());

		CachedSpringArm->bUsePawnControlRotation = false;
		CachedSpringArm->bInheritPitch = false;
		CachedSpringArm->bInheritYaw = false;
		CachedSpringArm->bInheritRoll = false;
		CachedSpringArm->bEnableCameraRotationLag = false;
		CachedSpringArm->bEnableCameraLag = false;
		CachedSpringArm->bUseCameraLagSubstepping = false;
		CachedSpringArm->bDoCollisionTest = false;
		CachedSpringArm->CameraLagSpeed = 0.0f;
		CachedSpringArm->CameraLagMaxTimeStep = 0.0f;

		const bool bIsFreeFlySpectator =
			Cast<ASpectatorPawn>(NewViewTarget) && NewViewTarget->GetAttachParentActor() == nullptr;

		if (bIsFreeFlySpectator)
		{
			// In free flight, the wheel adjusts WASD speed; reset it to the default middle speed on entry.
			MinPitch = -89.0f;
			MaxPitch = 89.0f;
			bAllowZoom = false;
			bUseMouseWheelForFreeFlySpeed = true;
			CachedSpringArm->TargetArmLength = TongSimCameraController::FreeFlyArmLength;
			TargetArmLength = SmoothedArmLength = TongSimCameraController::FreeFlyArmLength;
			if (UFloatingPawnMovement* MovementComponent = TongSimCameraController::ResolveFreeFlyMovementComponent(PC.Get()))
			{
				MovementComponent->MaxSpeed = FMath::Clamp(FreeFlySpeedDefault, FreeFlySpeedMin, FreeFlySpeedMax);
			}
		}
		else
		{
			// Attaching GhostAgent to CrowdAgent switches to observation mode.
			// Restore wheel zoom and the narrower pitch range in observation mode.
			MinPitch = -90.0f;
			MaxPitch = 2.0f;
			bAllowZoom = true;
			bUseMouseWheelForFreeFlySpeed = false;
			TargetArmLength = SmoothedArmLength = CachedSpringArm->TargetArmLength;
		}

		const FRotator InitialRotation = CachedSpringArm->GetComponentRotation();
		TargetPitch = SmoothedPitch = InitialRotation.Pitch;
		TargetYaw = SmoothedYaw = InitialRotation.Yaw;

		// Synchronize immediately on target changes so the camera controller does not keep ticking needlessly.
		SnapCameraStateToTarget();
		RefreshTickState();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Could not find SpringArmComponent on the new ViewTarget: '%s'. Camera control will be disabled."), *NewViewTarget->GetName());
		bAllowZoom = false;
		bUseMouseWheelForFreeFlySpeed = false;
		SetComponentTickEnabled(false);
	}
}

void UTongSimCameraControllerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!CachedSpringArm)
	{
		return;
	}

	SmoothedPitch = FMath::FInterpTo(SmoothedPitch, TargetPitch, DeltaTime, RotationSmoothSpeed);
	SmoothedYaw = FMath::FInterpTo(SmoothedYaw, TargetYaw, DeltaTime, RotationSmoothSpeed);
	SmoothedArmLength = FMath::FInterpTo(SmoothedArmLength, TargetArmLength, DeltaTime, ZoomSmoothSpeed);

	const float ClampedSmoothedPitch = FMath::Clamp(SmoothedPitch, MinPitch, MaxPitch);
	
	CachedSpringArm->SetWorldRotation(FRotator(ClampedSmoothedPitch, SmoothedYaw, 0.f));
	CachedSpringArm->TargetArmLength = SmoothedArmLength;

	if (!HasPendingInterpolation())
	{
		SnapCameraStateToTarget();
		RefreshTickState();
	}
}

void UTongSimCameraControllerComponent::OnLook(const FInputActionValue& Value)
{
	if (!bIsRightMouseDown) return;

	FVector2D LookInput = Value.Get<FVector2D>();
	if (!LookInput.IsNearlyZero())
	{
		TargetYaw += LookInput.X * MouseSensitivity;
		// Invert camera Y: pushing the mouse up lowers the view, and pulling down raises it.
		TargetPitch = FMath::Clamp(TargetPitch - LookInput.Y * MouseSensitivity, MinPitch, MaxPitch);
		SetComponentTickEnabled(true);
	}
}

void UTongSimCameraControllerComponent::OnZoom(const FInputActionValue& Value)
{
	float ZoomValue = Value.Get<float>();
	if (FMath::IsNearlyZero(ZoomValue))
	{
		return;
	}

	if (bUseMouseWheelForFreeFlySpeed)
	{
		if (!PC)
		{
			CacheOwningPlayerController();
		}

		if (UFloatingPawnMovement* MovementComponent = TongSimCameraController::ResolveFreeFlyMovementComponent(PC.Get()))
		{
			const float NewSpeed = FMath::Clamp(
				MovementComponent->MaxSpeed + ZoomValue * FreeFlySpeedStep,
				FreeFlySpeedMin,
				FreeFlySpeedMax);
			MovementComponent->MaxSpeed = NewSpeed;

			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					TongSimCameraController::FreeFlySpeedMessageKey,
					1.2f,
					FColor::Cyan,
					FString::Printf(TEXT("Free-fly speed: %.0f"), NewSpeed));
			}
		}
		return;
	}

	if (!bAllowZoom)
	{
		return;
	}

	TargetArmLength = FMath::Clamp(TargetArmLength - ZoomValue * ZoomSpeed, MinZoom, MaxZoom);
	SetComponentTickEnabled(true);
}

void UTongSimCameraControllerComponent::OnRotatePressed(const FInputActionValue& Value)
{
	bIsRightMouseDown = true;
	if (PC)
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void UTongSimCameraControllerComponent::OnRotateReleased(const FInputActionValue& Value)
{
	bIsRightMouseDown = false;
	if (PC)
	{
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeGameAndUI());
	}

	RefreshTickState();
}
