#include "TongSimAgentMovementComponent.h"
#include "Algo/MinElement.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"
#include "TongSimCrowdAgent.h"
#include "TongSimVenueAgent.h"

UTongSimAgentMovementComponent::UTongSimAgentMovementComponent()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UTongSimAgentMovementComponent::RequestDirectMove(const FVector& MoveVelocity, bool bForceMaxSpeed)
{
	if (!bEnableVelocityInputControl)
	{
		Super::RequestDirectMove(MoveVelocity, bForceMaxSpeed);
		return;
	}

	FVector HorizontalMoveVelocity = MoveVelocity;
	HorizontalMoveVelocity.Z = 0.0f;

	const float MaxSpeed = FMath::Max(GetMaxSpeed(), KINDA_SMALL_NUMBER);
	const FVector MoveInput = bForceMaxSpeed
		                          ? HorizontalMoveVelocity.GetSafeNormal()
		                          : (HorizontalMoveVelocity / MaxSpeed).GetClampedToMaxSize(1.0f);
	AddInputVector(MoveInput, true);

	TargetPosition = FVector::ZeroVector;
	TargetLinearVelocity = FVector::ZeroVector;
	TargetAngularVelocity = FVector::ZeroVector;
	if (bOrientRotationToVelocityInput && !HorizontalMoveVelocity.IsNearlyZero(1.0f))
	{
		TargetOrientation = HorizontalMoveVelocity.Rotation().Quaternion();
	}
}

void UTongSimAgentMovementComponent::RequestPathMove(const FVector& MoveInput)
{
	if (!bEnableVelocityInputControl)
	{
		Super::RequestPathMove(MoveInput);
		return;
	}

	FVector HorizontalMoveInput = MoveInput;
	HorizontalMoveInput.Z = 0.0f;
	AddInputVector(HorizontalMoveInput.GetClampedToMaxSize(1.0f), true);

	TargetPosition = FVector::ZeroVector;
	TargetLinearVelocity = FVector::ZeroVector;
	TargetAngularVelocity = FVector::ZeroVector;
	if (bOrientRotationToVelocityInput && !HorizontalMoveInput.IsNearlyZero())
	{
		TargetOrientation = HorizontalMoveInput.Rotation().Quaternion();
	}
}

void UTongSimAgentMovementComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UTongSimAgentMovementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UTongSimAgentMovementComponent, TargetPosition);
    DOREPLIFETIME(UTongSimAgentMovementComponent, TargetOrientation);
    DOREPLIFETIME(UTongSimAgentMovementComponent, TargetLinearVelocity);
    DOREPLIFETIME(UTongSimAgentMovementComponent, TargetAngularVelocity);
}

void UTongSimAgentMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                   FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!UpdatedComponent)
	{
		return;
	}

	if (bEnableVelocityInputControl)
	{
		CachedVelocityInputVector = ConsumeInputVector().GetClampedToMaxSize(1.0f);
		LastConsumedVelocityInput = CachedVelocityInputVector;
	}
	else
	{
		ConsumeInputVector();
		CachedVelocityInputVector = FVector::ZeroVector;
		LastConsumedVelocityInput = FVector::ZeroVector;
	}

	if (!bUseFixedMovementStep)
	{
		SimulateMovementStep(DeltaTime);
		UpdateComponentVelocity();
		return;
	}

	const double FixedStep = static_cast<double>(FMath::Max(FixedMovementStepSeconds, KINDA_SMALL_NUMBER));
	MovementStepAccumulator += static_cast<double>(DeltaTime);

	int32 StepCount = 0;
	while (MovementStepAccumulator >= FixedStep && StepCount < FMath::Max(1, MaxMovementSubstepsPerTick))
	{
		SimulateMovementStep(static_cast<float>(FixedStep));
		MovementStepAccumulator -= FixedStep;
		++StepCount;
	}

	if (MovementStepAccumulator > FixedStep * static_cast<double>(FMath::Max(1, MaxMovementSubstepsPerTick)))
	{
		MovementStepAccumulator = FixedStep * static_cast<double>(FMath::Max(1, MaxMovementSubstepsPerTick));
	}

	UpdateComponentVelocity();
}

void UTongSimAgentMovementComponent::SimulateMovementStep(float StepDeltaTime)
{
	if (VisualMoveSeconds > 0.f)
	{
		if (ATongSimCrowdAgent* Resident = Cast<ATongSimCrowdAgent>(PawnOwner))
		{
			MoveVisualStep(StepDeltaTime, *Resident);
			return;
		}
	}
	const FVector CurrentPosition = UpdatedComponent->GetComponentLocation();
	const FQuat CurrentRotation = UpdatedComponent->GetComponentQuat();
	const FVector CurrentVelocity = Velocity;
	const FVector CurrentHorizontalVelocity(CurrentVelocity.X, CurrentVelocity.Y, 0.0f);
	const bool bUseLinearPD = bEnablePDController && !TargetPosition.IsNearlyZero();
	const bool bUseAngularPD = bEnablePDController && !TargetOrientation.IsIdentity();
	const bool bHasVelocityInput = bEnableVelocityInputControl && !CachedVelocityInputVector.IsNearlyZero();
	const bool bConstrainVerticalToGround = bEnableGravitySimulation || bEnableGroundHeightAdaptation;
	const bool bShouldBrakeVelocityInput = bEnableVelocityInputControl
		&& CachedVelocityInputVector.IsNearlyZero()
		&& !bUseLinearPD
		&& !CurrentHorizontalVelocity.IsNearlyZero();
	const bool bUseVelocityInput = bHasVelocityInput || bShouldBrakeVelocityInput;

	if (bUseVelocityInput)
	{
		const FVector DesiredHorizontalVelocity = CachedVelocityInputVector * FMath::Max(0.0f, InputMoveSpeed);
		FVector NewHorizontalVelocity = CurrentHorizontalVelocity;

		if (bHasVelocityInput)
		{
			const float FrictionAlpha = FMath::Clamp(InputGroundFriction * StepDeltaTime, 0.0f, 1.0f);
			if (!CurrentHorizontalVelocity.IsNearlyZero() && !DesiredHorizontalVelocity.IsNearlyZero())
			{
				const FVector CurrentDirection = CurrentHorizontalVelocity.GetSafeNormal();
				const FVector DesiredDirection = DesiredHorizontalVelocity.GetSafeNormal();
				const FVector BlendedDirection = FMath::Lerp(CurrentDirection, DesiredDirection, FrictionAlpha).GetSafeNormal();
				if (!BlendedDirection.IsNearlyZero())
				{
					NewHorizontalVelocity = BlendedDirection * CurrentHorizontalVelocity.Size();
				}
			}

			const FVector VelocityDelta = DesiredHorizontalVelocity - NewHorizontalVelocity;
			const float MaxAccelStep = FMath::Max(0.0f, InputMaxAcceleration) * StepDeltaTime;
			if (MaxAccelStep <= 0.0f)
			{
				NewHorizontalVelocity = DesiredHorizontalVelocity;
			}
			else
			{
				NewHorizontalVelocity += VelocityDelta.GetClampedToMaxSize(MaxAccelStep);
			}

			NewHorizontalVelocity = NewHorizontalVelocity.GetClampedToMaxSize(FMath::Max(0.0f, InputMoveSpeed));
		}
		else
		{
			const float BrakingStep = FMath::Max(0.0f, InputBrakingDeceleration) * StepDeltaTime;
			if (BrakingStep <= 0.0f || CurrentHorizontalVelocity.SizeSquared() <= KINDA_SMALL_NUMBER)
			{
				NewHorizontalVelocity = FVector::ZeroVector;
			}
			else
			{
				NewHorizontalVelocity = CurrentHorizontalVelocity - CurrentHorizontalVelocity.GetSafeNormal() * BrakingStep;
				if (FVector::DotProduct(NewHorizontalVelocity, CurrentHorizontalVelocity) <= 0.0f)
				{
					NewHorizontalVelocity = FVector::ZeroVector;
				}
			}
		}

		FVector DesiredVelocity = NewHorizontalVelocity;
		if (bConstrainVerticalToGround)
		{
			DesiredVelocity.Z = CurrentVelocity.Z;
		}

		DesiredMovement = DesiredVelocity * StepDeltaTime;
		Velocity = DesiredVelocity;
	}
	else if (bUseLinearPD)
	{
		FVector PosError = TargetPosition - CurrentPosition;
		FVector VelError = TargetLinearVelocity - CurrentVelocity;
		if (bConstrainVerticalToGround)
		{
			PosError.Z = 0.0f;
			VelError.Z = 0.0f;
		}

		FVector DesiredVelocity;
		const FVector ControlForce = (PosError * LinearKp) + (VelError * LinearKd);
		DesiredVelocity = (bConstrainVerticalToGround ? CurrentHorizontalVelocity : CurrentVelocity)
			+ ControlForce * StepDeltaTime;

		if (bConstrainVerticalToGround)
		{
			const FVector ClampedHorizontalVelocity = FVector(DesiredVelocity.X, DesiredVelocity.Y, 0.0f).GetClampedToMaxSize(MaxLinearSpeed);
			DesiredVelocity.X = ClampedHorizontalVelocity.X;
			DesiredVelocity.Y = ClampedHorizontalVelocity.Y;
			DesiredVelocity.Z = CurrentVelocity.Z;
		}
		else
		{
			DesiredVelocity = DesiredVelocity.GetClampedToMaxSize(MaxLinearSpeed);
		}

		DesiredMovement = DesiredVelocity * StepDeltaTime;

		Velocity = DesiredVelocity;
	}
	else
	{
		if (bEnableGravitySimulation)
		{
			DesiredMovement = FVector::ZeroVector;
			Velocity = FVector::ZeroVector;
			Velocity.Z = CurrentVelocity.Z;
		}
		else
		{
			DesiredMovement = FVector::ZeroVector;
			Velocity = FVector::ZeroVector;
		}
	}

	if (bEnableGravitySimulation)
	{
		const float NewVerticalVelocity = FMath::Max(CurrentVelocity.Z - GravityAcceleration * StepDeltaTime, -MaxFallingSpeed);
		Velocity.Z = NewVerticalVelocity;
		DesiredMovement.Z = NewVerticalVelocity * StepDeltaTime;
	}

	DesiredRotation = CurrentRotation;
	const bool bUseControllerYaw = bEnableVelocityInputControl
		&& bUseControllerYawForVelocityInput
		&& PawnOwner
		&& PawnOwner->bUseControllerRotationYaw
		&& PawnOwner->GetController() != nullptr;
	if (bUseControllerYaw)
	{
		FilteredTargetOrientation = FQuat::Identity;
		DesiredRotation = ComputeDesiredControllerYawRotation(CurrentRotation, StepDeltaTime);
	}
	else if (bUseAngularPD)
	{
		const float TurnDelta = StepDeltaTime;
		const FQuat SmoothedTargetOrientation = [&]() -> FQuat
		{
			if (!bEnableAngularTargetFilter)
			{
				FilteredTargetOrientation = FQuat::Identity;
				return TargetOrientation;
			}
			if (FilteredTargetOrientation.IsIdentity())
			{
				FilteredTargetOrientation = TargetOrientation;
			}
			else
			{
				const float FilterTimeConstant = 0.2f;
				const float Alpha = TurnDelta / (FilterTimeConstant + TurnDelta);
				FilteredTargetOrientation = FQuat::Slerp(FilteredTargetOrientation, TargetOrientation, Alpha);
				FilteredTargetOrientation.Normalize();
			}
			return FilteredTargetOrientation;
		}();

		const float RotationInterpSpeed = 3.0f;
		const float InterpAlpha = FMath::Clamp(RotationInterpSpeed * TurnDelta, 0.f, 1.f);
		const float AdditionalYawRad = FMath::DegreesToRadians(-90.f);
		const FQuat AdditionalRotation = FQuat(FVector::UpVector, AdditionalYawRad);
		DesiredRotation = AdditionalRotation * SmoothedTargetOrientation;
		DesiredRotation = FQuat::Slerp(CurrentRotation, DesiredRotation, InterpAlpha);
		DesiredRotation.Normalize();
	}
	else if (!bEnablePDController)
	{
		FilteredTargetOrientation = FQuat::Identity;
	}

	UpdateMovement(StepDeltaTime);
}

void UTongSimAgentMovementComponent::StopAgentImmediately()
{
	VisualMoveSeconds = 0.f;
	VisualMoveAxes = FVector2D::ZeroVector;
	TargetPosition = FVector::ZeroVector;
    TargetOrientation = FQuat::Identity;
    TargetLinearVelocity = FVector::ZeroVector;
    TargetAngularVelocity = FVector::ZeroVector;

    Velocity = FVector::ZeroVector;
    AngularVelocity = FVector::ZeroVector;
    DesiredMovement = FVector::ZeroVector;
    FilteredTargetOrientation = FQuat::Identity;

    if (UpdatedComponent)
    {
        DesiredRotation = UpdatedComponent->GetComponentQuat();
    }
    else
    {
        DesiredRotation = FQuat::Identity;
    }

	UpdateComponentVelocity();
	MovementStepAccumulator = 0.0;
	bIsGrounded = false;
	CachedVelocityInputVector = FVector::ZeroVector;
	LastConsumedVelocityInput = FVector::ZeroVector;
}

void UTongSimAgentMovementComponent::SetMovementEnabledAndResetState(bool bEnabled)
{
	StopAgentImmediately();

	if (UpdatedComponent)
	{
		UpdatedComponent->ComponentVelocity = FVector::ZeroVector;
	}

	if (bEnabled)
	{
		Activate(true);
		SetComponentTickEnabled(true);
	}
	else
	{
		Deactivate();
		SetComponentTickEnabled(false);
	}
}

void UTongSimAgentMovementComponent::UpdateMovement(float InDeltaTime)
{
    FHitResult Hit;
    SafeMoveUpdatedComponent(DesiredMovement, DesiredRotation, true, Hit);
    // If we bumped into something, try to slide along it
    if (Hit.IsValidBlockingHit())
    {
        SlideAlongSurface(DesiredMovement, 1.0f - Hit.Time, Hit.Normal, Hit);
    }

	if (bEnableGroundHeightAdaptation)
	{
		ApplyGroundHeightAdaptation(InDeltaTime);
		return;
	}

	if (!bEnableGravitySimulation)
	{
		bIsGrounded = false;
		return;
	}

	FHitResult GroundHit;
	if (!QueryGroundHit(GroundHit, GroundProbeDistance))
	{
		bIsGrounded = false;
		return;
	}

	const float TargetGroundedZ = BuildGroundTargetZ(GroundHit.ImpactPoint.Z, 0.0f);
	const float GroundDistance = UpdatedComponent->GetComponentLocation().Z - TargetGroundedZ;
	const bool bCanSnapToGround = GroundDistance <= FMath::Max(0.0f, GroundSnapDistance);
	bIsGrounded = bCanSnapToGround && Velocity.Z <= 0.0f;

	if (!bIsGrounded)
	{
		return;
	}

	const float SnapDeltaZ = TargetGroundedZ - UpdatedComponent->GetComponentLocation().Z;
	if (!FMath::IsNearlyZero(SnapDeltaZ, KINDA_SMALL_NUMBER))
	{
		FHitResult SnapHit;
		SafeMoveUpdatedComponent(FVector(0.0f, 0.0f, SnapDeltaZ), UpdatedComponent->GetComponentQuat(), true, SnapHit);
	}

	Velocity.Z = 0.0f;
	DesiredMovement.Z = 0.0f;
}

void UTongSimAgentMovementComponent::ApplyGroundHeightAdaptation(float InDeltaTime)
{
	if (bUseNavMeshGroundHeight)
	{
		FVector NavGroundLocation;
		if (QueryNavMeshGroundLocation(NavGroundLocation))
		{
			const FVector CurrentLocation = UpdatedComponent->GetComponentLocation();
			const float MaxHorizontalDistance = FMath::Max(0.0f, NavMeshGroundMaxProjectionHorizontalDistance);
			const float HorizontalDistance = FVector::Dist2D(CurrentLocation, NavGroundLocation);
			const float TargetZ = BuildGroundTargetZ(NavGroundLocation.Z, NavMeshGroundHeightOffset, 44.0f);
			const float HeightDelta = TargetZ - CurrentLocation.Z;
			const float MaxHeightDelta = FMath::Max(0.0f, NavMeshGroundMaxHeightDelta);
			const float MaxStepUpHeight = FMath::Max(0.0f, MaxGroundStepUpHeight);
			const bool bHorizontalProjectionAccepted =
				MaxHorizontalDistance <= 0.0f || HorizontalDistance <= MaxHorizontalDistance;
			const bool bHeightProjectionAccepted =
				HeightDelta <= 0.0f || MaxHeightDelta <= 0.0f || HeightDelta <= MaxHeightDelta;
			const bool bStepUpProjectionAccepted =
				HeightDelta <= 0.0f || HeightDelta <= MaxStepUpHeight;

			if (bHorizontalProjectionAccepted && bHeightProjectionAccepted && bStepUpProjectionAccepted)
			{
				ApplyNavMeshGroundHeightPD(TargetZ, InDeltaTime);
				return;
			}
		}
	}

	FHitResult GroundHit;
	if (!QueryGroundHit(GroundHit, GroundProbeDistance))
	{
		Velocity.Z = 0.0f;
		DesiredMovement.Z = 0.0f;
		bIsGrounded = false;
		return;
	}

	const float CurrentZ = UpdatedComponent->GetComponentLocation().Z;
	const float TargetZ = BuildGroundTargetZ(GroundHit.ImpactPoint.Z, GroundHeightOffset);
	float DeltaZ = TargetZ - CurrentZ;
	if (FMath::IsNearlyZero(DeltaZ, KINDA_SMALL_NUMBER))
	{
		Velocity.Z = 0.0f;
		DesiredMovement.Z = 0.0f;
		bIsGrounded = true;
		return;
	}

	if (GroundHeightCorrectionSpeed > 0.0f)
	{
		const float MaxCorrection = GroundHeightCorrectionSpeed * FMath::Max(0.0f, InDeltaTime);
		DeltaZ = FMath::Clamp(DeltaZ, -MaxCorrection, MaxCorrection);
	}

	FHitResult SnapHit;
	SafeMoveUpdatedComponent(FVector(0.0f, 0.0f, DeltaZ), UpdatedComponent->GetComponentQuat(), true, SnapHit);
	if (SnapHit.IsValidBlockingHit())
	{
		Velocity.Z = 0.0f;
		DesiredMovement.Z = 0.0f;
		bIsGrounded = SnapHit.ImpactNormal.Z >= FMath::Clamp(WalkableGroundNormalZ, 0.0f, 1.0f);
		return;
	}

	Velocity.Z = 0.0f;
	DesiredMovement.Z = 0.0f;
	bIsGrounded = true;
}

float UTongSimAgentMovementComponent::GetUpdatedComponentGroundClearance() const
{
	if (const UCapsuleComponent* CapsuleComponent = Cast<UCapsuleComponent>(UpdatedComponent))
	{
		return CapsuleComponent->GetScaledCapsuleHalfHeight();
	}

	if (const UBoxComponent* BoxComponent = Cast<UBoxComponent>(UpdatedComponent))
	{
		return BoxComponent->GetScaledBoxExtent().Z;
	}

	if (const UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(UpdatedComponent))
	{
		return FMath::Max(0.0f, PrimitiveComponent->Bounds.BoxExtent.Z);
	}

	return 0.0f;
}

float UTongSimAgentMovementComponent::BuildGroundTargetZ(
	float GroundSurfaceZ,
	float ConfiguredOffset,
	float LegacyNonPrimitiveOffset) const
{
	const float GroundClearance = GetUpdatedComponentGroundClearance();
	if (GroundClearance > KINDA_SMALL_NUMBER)
	{
		return GroundSurfaceZ + GroundClearance + FMath::Max(0.0f, ConfiguredOffset);
	}

	return GroundSurfaceZ + ConfiguredOffset + LegacyNonPrimitiveOffset;
}

bool UTongSimAgentMovementComponent::QueryNavMeshGroundLocation(FVector& OutNavLocation) const
{
	if (!UpdatedComponent || !GetWorld())
	{
		return false;
	}

	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSystem)
	{
		return false;
	}

	const ANavigationData* NavData = NavSystem->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
	if (!NavData)
	{
		return false;
	}

	const FVector ProjectionExtent(
		FMath::Max(0.0f, NavMeshGroundProjectionExtent.X),
		FMath::Max(0.0f, NavMeshGroundProjectionExtent.Y),
		FMath::Max(0.0f, NavMeshGroundProjectionExtent.Z));
	FVector ProjectionLocation = UpdatedComponent->GetComponentLocation();
	if (bUseLowestNavMeshLayerForGroundHeight)
	{
		ProjectionLocation.Z =
			ProjectionLocation.Z -
			ProjectionExtent.Z +
			FMath::Max(0.0f, MaxGroundStepUpHeight);
	}

	FNavLocation ProjectedLocation;
	if (!NavSystem->ProjectPointToNavigation(
		ProjectionLocation,
		ProjectedLocation,
		ProjectionExtent,
		NavData))
	{
		return false;
	}

	OutNavLocation = ProjectedLocation.Location;
	return true;
}

void UTongSimAgentMovementComponent::ApplyNavMeshGroundHeightPD(float TargetZ, float InDeltaTime)
{
	const float DeltaTime = FMath::Max(0.0f, InDeltaTime);
	if (DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float CurrentZ = UpdatedComponent->GetComponentLocation().Z;
	const float PositionErrorZ = TargetZ - CurrentZ;
	const float SnapTolerance = FMath::Max(0.0f, NavMeshGroundSnapTolerance);
	if (FMath::Abs(PositionErrorZ) <= SnapTolerance && FMath::Abs(Velocity.Z) <= SnapTolerance / DeltaTime)
	{
		Velocity.Z = 0.0f;
		DesiredMovement.Z = 0.0f;
		bIsGrounded = true;
		return;
	}

	const float ControlAccelerationZ =
		PositionErrorZ * FMath::Max(0.0f, NavMeshGroundHeightKp) -
		Velocity.Z * FMath::Max(0.0f, NavMeshGroundHeightKd);
	const float MaxVerticalSpeed = FMath::Max(0.0f, NavMeshGroundMaxVerticalSpeed);
	Velocity.Z += ControlAccelerationZ * DeltaTime;
	if (MaxVerticalSpeed > 0.0f)
	{
		Velocity.Z = FMath::Clamp(Velocity.Z, -MaxVerticalSpeed, MaxVerticalSpeed);
	}

	float DeltaZ = Velocity.Z * DeltaTime;
	if (FMath::Abs(DeltaZ) > FMath::Abs(PositionErrorZ))
	{
		DeltaZ = PositionErrorZ;
		Velocity.Z = DeltaZ / DeltaTime;
	}

	FHitResult SnapHit;
	SafeMoveUpdatedComponent(FVector(0.0f, 0.0f, DeltaZ), UpdatedComponent->GetComponentQuat(), true, SnapHit);
	if (SnapHit.IsValidBlockingHit())
	{
		Velocity.Z = 0.0f;
		DesiredMovement.Z = 0.0f;
		bIsGrounded = SnapHit.ImpactNormal.Z >= FMath::Clamp(WalkableGroundNormalZ, 0.0f, 1.0f);
		return;
	}

	DesiredMovement.Z = DeltaZ;
	bIsGrounded = true;
}

bool UTongSimAgentMovementComponent::QueryGroundHit(FHitResult& OutHit, float SweepDistance) const
{
	if (!UpdatedComponent || !GetWorld())
	{
		return false;
	}

	const FVector CurrentLocation = UpdatedComponent->GetComponentLocation();
	const float ProbeUpDistance = bEnableGroundHeightAdaptation ? FMath::Max(0.0f, GroundProbeUpDistance) : 0.0f;
	const FVector Start = CurrentLocation + FVector(0.0f, 0.0f, ProbeUpDistance);
	const FVector End = CurrentLocation - FVector(0.0f, 0.0f, FMath::Max(0.0f, SweepDistance));
	const FQuat Rotation = UpdatedComponent->GetComponentQuat();
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TongSimAgentGroundSweep), false, GetOwner());
	QueryParams.bReturnPhysicalMaterial = false;
	QueryParams.AddIgnoredActor(GetOwner());
	for (TActorIterator<ATongSimCrowdAgent> It(GetWorld()); It; ++It)
	{
		QueryParams.AddIgnoredActor(*It);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);

	const auto SelectWalkableGroundHit = [this, CurrentLocation, &OutHit](const TArray<FHitResult>& Hits)
	{
		const float MinNormalZ = FMath::Clamp(WalkableGroundNormalZ, 0.0f, 1.0f);
		const float MaxAllowedGroundZ = bEnableGroundHeightAdaptation
			? CurrentLocation.Z + FMath::Max(0.0f, MaxGroundStepUpHeight)
			: TNumericLimits<float>::Max();
		bool bFoundWalkableGround = false;
		float LowestGroundZ = TNumericLimits<float>::Max();
		for (const FHitResult& Hit : Hits)
		{
			const UPrimitiveComponent* HitComponent = Hit.GetComponent();
			const bool bBlocksPawn = HitComponent && HitComponent->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
			const bool bIsCrowdAgent =
				Cast<ATongSimCrowdAgent>(Hit.GetActor()) != nullptr ||
				(HitComponent && Cast<ATongSimCrowdAgent>(HitComponent->GetOwner()) != nullptr);
			const bool bIsVenueServiceZone =
				Cast<ATongSimVenueAgent>(Hit.GetActor()) != nullptr ||
				(HitComponent && HitComponent->GetName().Contains(TEXT("ServiceZone")));
			const float GroundSurfaceZ = Hit.ImpactPoint.Z;
			if (!Hit.bBlockingHit ||
				!bBlocksPawn ||
				bIsCrowdAgent ||
				bIsVenueServiceZone ||
				Hit.ImpactNormal.Z < MinNormalZ ||
				GroundSurfaceZ > MaxAllowedGroundZ)
			{
				continue;
			}

			if (!bFoundWalkableGround || GroundSurfaceZ < LowestGroundZ)
			{
				OutHit = Hit;
				LowestGroundZ = GroundSurfaceZ;
				bFoundWalkableGround = true;
			}
		}

		return bFoundWalkableGround;
	};

	if (const UCapsuleComponent* CapsuleComponent = Cast<UCapsuleComponent>(UpdatedComponent))
	{
		const FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(
			CapsuleComponent->GetScaledCapsuleRadius(),
			CapsuleComponent->GetScaledCapsuleHalfHeight());
		TArray<FHitResult> Hits;
		GetWorld()->SweepMultiByObjectType(Hits, Start, End, Rotation, ObjectParams, CapsuleShape, QueryParams);
		return SelectWalkableGroundHit(Hits);
	}

	if (const UBoxComponent* BoxComponent = Cast<UBoxComponent>(UpdatedComponent))
	{
		const FCollisionShape BoxShape = FCollisionShape::MakeBox(BoxComponent->GetScaledBoxExtent());
		TArray<FHitResult> Hits;
		GetWorld()->SweepMultiByObjectType(Hits, Start, End, Rotation, ObjectParams, BoxShape, QueryParams);
		return SelectWalkableGroundHit(Hits);
	}

	if (const UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(UpdatedComponent))
	{
		const FVector RawBoxExtent = PrimitiveComponent->Bounds.BoxExtent;
		const FVector BoxExtent(
			FMath::Max(RawBoxExtent.X, 1.0f),
			FMath::Max(RawBoxExtent.Y, 1.0f),
			FMath::Max(RawBoxExtent.Z, 1.0f));
		const FCollisionShape BoxShape = FCollisionShape::MakeBox(BoxExtent);
		TArray<FHitResult> Hits;
		GetWorld()->SweepMultiByObjectType(Hits, Start, End, Rotation, ObjectParams, BoxShape, QueryParams);
		return SelectWalkableGroundHit(Hits);
	}

	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, Start, End, ObjectParams, QueryParams);
	return SelectWalkableGroundHit(Hits);
}

FQuat UTongSimAgentMovementComponent::ComputeDesiredControllerYawRotation(const FQuat& CurrentRotation, float StepDeltaTime) const
{
	if (!PawnOwner || !PawnOwner->GetController())
	{
		return CurrentRotation;
	}

	const FRotator ControlRotation = PawnOwner->GetController()->GetControlRotation();
	const FQuat DesiredYawRotation = FRotator(0.0f, ControlRotation.Yaw, 0.0f).Quaternion();
	const float MaxDegreesStep = FMath::Max(0.0f, MaxAngularSpeed) * StepDeltaTime;
	if (MaxDegreesStep <= 0.0f)
	{
		return DesiredYawRotation;
	}

	const float AngularDistanceDegrees = FMath::RadiansToDegrees(CurrentRotation.AngularDistance(DesiredYawRotation));
	if (AngularDistanceDegrees <= KINDA_SMALL_NUMBER)
	{
		return DesiredYawRotation;
	}

	const float InterpAlpha = FMath::Clamp(MaxDegreesStep / AngularDistanceDegrees, 0.0f, 1.0f);
	FQuat ResultRotation = FQuat::Slerp(CurrentRotation, DesiredYawRotation, InterpAlpha);
	ResultRotation.Normalize();
	return ResultRotation;
}
