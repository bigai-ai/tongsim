#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "TongSimAgentMovementComponent.generated.h"

class ATongSimCrowdAgent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TONGSIMHRI_API UTongSimAgentMovementComponent : public UPawnMovementComponent
{
	GENERATED_BODY()

private:
	// For Elevator management
	//! The platform below the robot, e.g. elevator.
	UPROPERTY(VisibleAnywhere)
	AActor* MovingPlatform = nullptr;

	UPROPERTY(VisibleAnywhere)
	FVector LastPlatformLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere)
	FQuat LastPlatformRotation = FQuat::Identity;

	//! List all scene components on the pawn. that have the tag "ContactPoint". This is used to adapt the robot pose based on the
	//! floor surface configuration.

	UPROPERTY(VisibleAnywhere)
	TArray<USceneComponent*> ContactPoints;
	
public:
	UTongSimAgentMovementComponent();

	virtual float GetMaxSpeed() const override { return MaxLinearSpeed; }
	virtual void RequestDirectMove(const FVector& MoveVelocity, bool bForceMaxSpeed) override;
	virtual void RequestPathMove(const FVector& MoveInput) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Velocity)
	FVector AngularVelocity = FVector::ZeroVector;

	//! Desired position calculated from deltatime and UpdatedComponent::ComponentVelocity
	UPROPERTY(Transient)
	FVector DesiredMovement = FVector::ZeroVector;

	//! Desired orientation calculated from deltatime and #AngularVelocity
	UPROPERTY(Transient)
	FQuat DesiredRotation = FQuat::Identity;
	
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "PD Controller")
	FVector TargetPosition;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "PD Controller")
	FQuat TargetOrientation;
	
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "PD Controller")
	FVector TargetLinearVelocity;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "PD Controller")
	FVector TargetAngularVelocity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller")
	bool bEnablePDController = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Linear")
	float LinearKp = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Linear")
	float LinearKd = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Linear")
	float MaxLinearSpeed = 2000.0f; // Maximum linear speed in cm/s.

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Angular")
	bool bEnableAngularTargetFilter = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Angular")
	FQuat FilteredTargetOrientation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Angular")
	float MaxAngularSpeed = 360.0f; // Maximum angular speed in degrees/s.

	// Use fixed wall-clock steps for local PD tracking to reduce frame-rate sensitivity.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Fixed Step")
	bool bUseFixedMovementStep = true;

	// Fixed local tracking step in seconds.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Fixed Step", meta = (ClampMin = "0.001"))
	float FixedMovementStepSeconds = 0.02f;

	// Maximum tracking substeps per frame to bound catch-up work at low frame rates.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PD Controller|Fixed Step", meta = (ClampMin = "1", ClampMax = "1000"))
	int32 MaxMovementSubstepsPerTick = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Velocity Input")
	bool bEnableVelocityInputControl = true;

	// Maximum input-driven speed in cm/s after consuming AddMovementInput / AddInputVector.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Velocity Input", meta = (ClampMin = "0.0", EditCondition = "bEnableVelocityInputControl"))
	float InputMoveSpeed = 600.0f;

	// Maximum input-driven acceleration in cm/s^2.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Velocity Input", meta = (ClampMin = "0.0", EditCondition = "bEnableVelocityInputControl"))
	float InputMaxAcceleration = 2048.0f;

	// Braking deceleration without input, in cm/s^2.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Velocity Input", meta = (ClampMin = "0.0", EditCondition = "bEnableVelocityInputControl"))
	float InputBrakingDeceleration = 2048.0f;

	// Higher turning friction aligns velocity with input more quickly.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Velocity Input", meta = (ClampMin = "0.0", EditCondition = "bEnableVelocityInputControl"))
	float InputGroundFriction = 8.0f;

	// Follow controller yaw when the pawn enables bUseControllerRotationYaw.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Velocity Input", meta = (EditCondition = "bEnableVelocityInputControl"))
	bool bUseControllerYawForVelocityInput = true;

	// Face the movement direction when AIController/PathFollowing requests nonzero velocity.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Velocity Input", meta = (EditCondition = "bEnableVelocityInputControl"))
	bool bOrientRotationToVelocityInput = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Velocity Input")
	FVector LastConsumedVelocityInput = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gravity")
	bool bEnableGravitySimulation = false;

	// Adapt UpdatedComponent Z to the ground while moving over slopes and steps.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height")
	bool bEnableGroundHeightAdaptation = false;

	// Gravity acceleration in cm/s^2.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gravity", meta = (ClampMin = "0.0", EditCondition = "bEnableGravitySimulation"))
	float GravityAcceleration = 980.0f;

	// Maximum falling speed in cm/s.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gravity", meta = (ClampMin = "0.0", EditCondition = "bEnableGravitySimulation"))
	float MaxFallingSpeed = 4000.0f;

	// Downward ground probe distance in cm.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height", meta = (ClampMin = "0.0", EditCondition = "bEnableGravitySimulation || bEnableGroundHeightAdaptation"))
	float GroundProbeDistance = 800.0f;

	// Raise the probe origin before tracing down to find higher ground on slopes and steps.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height", meta = (ClampMin = "0.0", EditCondition = "bEnableGravitySimulation || bEnableGroundHeightAdaptation"))
	float GroundProbeUpDistance = 200.0f;

	// Minimum accepted ground-normal Z; larger values accept flatter surfaces and reject walls/ceilings.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "bEnableGravitySimulation || bEnableGroundHeightAdaptation"))
	float WalkableGroundNormalZ = 0.5f;

	// Maximum upward ground adjustment per update to avoid snapping onto roofs or floors above.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation"))
	float MaxGroundStepUpHeight = 80.0f;

	// Prefer NavMesh Z to avoid treating roof and floor meshes as ground.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (EditCondition = "bEnableGroundHeightAdaptation"))
	bool bUseNavMeshGroundHeight = false;

	// Prefer the lowest NavMesh below the current XY to avoid snapping upward after clipping through geometry.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	bool bUseLowestNavMeshLayerForGroundHeight = true;

	// NavMesh projection extent; a large Z can find walkable ground below a roof.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	FVector NavMeshGroundProjectionExtent = FVector(120.0f, 120.0f, 5000.0f);

	// Maximum XY projection displacement to avoid snapping to an unreachable neighboring area; 0 is unlimited.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	float NavMeshGroundMaxProjectionHorizontalDistance = 80.0f;

	// Target root height above NavMesh ground in cm.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	float NavMeshGroundHeightOffset = 0;

	// Maximum NavMesh height jump to avoid snapping between floors; 0 is unlimited.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	float NavMeshGroundMaxHeightDelta = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	float NavMeshGroundHeightKp = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	float NavMeshGroundHeightKd = 4.0f;

	// Maximum vertical NavMesh tracking speed in cm/s.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	float NavMeshGroundMaxVerticalSpeed = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height|NavMesh", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation && bUseNavMeshGroundHeight"))
	float NavMeshGroundSnapTolerance = 0.5f;

	// Ground snap distance after landing, in cm.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gravity", meta = (ClampMin = "0.0", EditCondition = "bEnableGravitySimulation"))
	float GroundSnapDistance = 4.0f;

	// Target root offset above the ground hit point, in cm.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height", meta = (EditCondition = "bEnableGroundHeightAdaptation"))
	float GroundHeightOffset = 0.0f;

	// Ground height correction speed in cm/s; 0 snaps immediately.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Height", meta = (ClampMin = "0.0", EditCondition = "bEnableGroundHeightAdaptation"))
	float GroundHeightCorrectionSpeed = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gravity")
	bool bIsGrounded = false;

protected:
	virtual void BeginPlay() override;
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	/** Clears all target and runtime motion state so the agent stops on the current frame. */
	UFUNCTION(BlueprintCallable, Category = "PD Controller")
	void StopAgentImmediately();
	// Local input expires even if the client disconnects before releasing the axes.
	FVector2D VisualMoveAxes = FVector2D::ZeroVector;
	float VisualMoveSeconds = 0.f;
	void MoveVisualStep(float StepDeltaTime, ATongSimCrowdAgent& Resident);

	/** Clears all PD/runtime state and toggles this movement component on or off. */
	UFUNCTION(BlueprintCallable, Category = "PD Controller")
	void SetMovementEnabledAndResetState(bool bEnabled);

	void SimulateMovementStep(float StepDeltaTime);
	/**
	 * @brief Move actor by using SafeMoveUpdatedComponent and SlideAlongSurface.
	 * Calculate #DesiredMovement and #DesiredRotation from deltatime, UpdatedComponent and #AngularVelocity.
	 */
	virtual void UpdateMovement(float InDeltaTime);

private:
	float GetUpdatedComponentGroundClearance() const;
	float BuildGroundTargetZ(float GroundSurfaceZ, float ConfiguredOffset, float LegacyNonPrimitiveOffset = 0.0f) const;
	bool QueryGroundHit(FHitResult& OutHit, float SweepDistance) const;
	void ApplyGroundHeightAdaptation(float InDeltaTime);
	bool QueryNavMeshGroundLocation(FVector& OutNavLocation) const;
	void ApplyNavMeshGroundHeightPD(float TargetZ, float InDeltaTime);
	FQuat ComputeDesiredControllerYawRotation(const FQuat& CurrentRotation, float StepDeltaTime) const;

	FVector CachedVelocityInputVector = FVector::ZeroVector;
	double MovementStepAccumulator = 0.0;
};
