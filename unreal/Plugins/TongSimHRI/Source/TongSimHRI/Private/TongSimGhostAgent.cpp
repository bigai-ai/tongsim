// TongSimGhostAgent.cpp

#include "TongSimGhostAgent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "TongSimCameraControllerComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Controller.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TongSimCrowdAgent.h"
#include "TimerManager.h"

ATongSimGhostAgent::ATongSimGhostAgent()
{
	// Disable the unused Actor tick to reduce per-frame observation overhead.
	PrimaryActorTick.bCanEverTick = false;

	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComponent"));
	SpringArmComponent->SetupAttachment(RootComponent);
	SpringArmComponent->TargetArmLength = 200.0f;
	// The custom camera controller owns rotation for this free-flight observation pawn.
	// Do not also apply PawnControlRotation; it distorts horizontal mouse movement in flight mode.
	SpringArmComponent->bUsePawnControlRotation = false;
	SpringArmComponent->SetUsingAbsoluteRotation(true);
	SpringArmComponent->bDoCollisionTest = false;
	SpringArmComponent->SetRelativeRotation(FRotator::ZeroRotator);

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(SpringArmComponent, USpringArmComponent::SocketName);
	CameraComponent->bUsePawnControlRotation = false;

	CameraControllerComponent = CreateDefaultSubobject<UTongSimCameraControllerComponent>(TEXT("CameraController"));

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	SetActorEnableCollision(false);

	if (USphereComponent* Sphere = GetCollisionComponent())
	{
		// The free-flight observation pawn should pass through scene geometry.
		Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
		Sphere->SetGenerateOverlapEvents(false);
	}

	if (UFloatingPawnMovement* FloatingMovement = Cast<UFloatingPawnMovement>(GetMovementComponent()))
	{
		FloatingMovement->MaxSpeed = 2200.0f;
	}
}

void ATongSimGhostAgent::BeginPlay()
{
	Super::BeginPlay();

	if (!bUseLegacyObservationInput)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	CollectAllTargets();

	GetWorld()->GetTimerManager().SetTimer(TargetUpdateTimerHandle, this, &ATongSimGhostAgent::CollectAllTargets, 2.0f, true);

	if (ObservableTargets.Num() > 0)
	{
		CurrentTargetIndex = 0;
		UpdateCameraTarget();
	}
}

void ATongSimGhostAgent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TargetUpdateTimerHandle);
	}
}

void ATongSimGhostAgent::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ATongSimGhostAgent::MoveForward(float Val)
{
	if (FMath::IsNearlyZero(Val))
	{
		return;
	}

	// WASD follows the camera's horizontal yaw so looking up or down adds no vertical movement.
	const FRotator ViewRotation = SpringArmComponent
		? SpringArmComponent->GetComponentRotation()
		: (CameraComponent ? CameraComponent->GetComponentRotation() : GetActorRotation());
	const FRotator YawOnlyRotation(0.0f, ViewRotation.Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(YawOnlyRotation).GetUnitAxis(EAxis::X), Val);
}

void ATongSimGhostAgent::MoveRight(float Val)
{
	if (FMath::IsNearlyZero(Val))
	{
		return;
	}

	const FRotator ViewRotation = SpringArmComponent
		? SpringArmComponent->GetComponentRotation()
		: (CameraComponent ? CameraComponent->GetComponentRotation() : GetActorRotation());
	const FRotator YawOnlyRotation(0.0f, ViewRotation.Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(YawOnlyRotation).GetUnitAxis(EAxis::Y), Val);
}

void ATongSimGhostAgent::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (!bUseLegacyObservationInput)
	{
		return;
	}

	if (CameraControllerComponent)
	{
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
		{
			CameraControllerComponent->SetupPlayerInput(EnhancedInputComponent);

			if (CycleTargetAction)
			{
				EnhancedInputComponent->BindAction(CycleTargetAction, ETriggerEvent::Started, this, &ATongSimGhostAgent::CycleViewTarget);
			}
		}
	}
}

void ATongSimGhostAgent::CollectAllTargets()
{
	AActor* CurrentTarget = nullptr;
	if (ObservableTargets.IsValidIndex(CurrentTargetIndex))
	{
		CurrentTarget = ObservableTargets[CurrentTargetIndex];
	}

	ObservableTargets.Empty();

	TArray<AActor*> FoundRobots;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("TongSimCrowdRobot")), FoundRobots);
	ObservableTargets.Append(FoundRobots);

	TArray<AActor*> FoundAgents;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATongSimCrowdAgent::StaticClass(), FoundAgents);
	for (AActor* Actor : FoundAgents)
	{
		if (ATongSimCrowdAgent* CA = Cast<ATongSimCrowdAgent>(Actor))
		{
			ObservableTargets.Add(CA);
		}
	}

	if (CurrentTarget && ObservableTargets.Contains(CurrentTarget))
	{
		CurrentTargetIndex = ObservableTargets.Find(CurrentTarget);
	}
	else if (ObservableTargets.Num() > 0)
	{
		if (CurrentTargetIndex >= ObservableTargets.Num() || CurrentTargetIndex < 0)
		{
			CurrentTargetIndex = 0;

			if (CurrentTarget != nullptr)
			{
				UpdateCameraTarget();
			}
		}
	}
	else
	{
		CurrentTargetIndex = -1;
	}
}

void ATongSimGhostAgent::CycleViewTarget(const FInputActionValue& Value)
{
	if (ObservableTargets.Num() <= 0) return;

	float Direction = Value.Get<float>();

	if (FMath::IsNearlyZero(Direction)) return;

	if (Direction > 0)
	{
		CurrentTargetIndex++;
		if (CurrentTargetIndex >= ObservableTargets.Num())
			CurrentTargetIndex = 0;
	}
	else
	{
		CurrentTargetIndex--;
		if (CurrentTargetIndex < 0)
			CurrentTargetIndex = ObservableTargets.Num() - 1;
	}

	UpdateCameraTarget();
}

void ATongSimGhostAgent::UpdateCameraTarget()
{
	if (!ObservableTargets.IsValidIndex(CurrentTargetIndex)) return;

	AActor* NewTarget = ObservableTargets[CurrentTargetIndex];
	if (!IsValid(NewTarget)) return;

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	UE_LOG(LogTemp, Log, TEXT("GhostAgent Switching View to: %s"), *NewTarget->GetName());

	PC->SetViewTargetWithBlend(NewTarget, 0.2f);

	if (CameraControllerComponent)
	{
		CameraControllerComponent->InitializeForViewTarget(NewTarget);
	}
}
