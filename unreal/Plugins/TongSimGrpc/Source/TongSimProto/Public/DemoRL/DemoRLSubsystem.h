// DemoRLSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "rpc_reactor.h"

// Protobuf
#include <tongsim_lite_protobuf/common.pb.h>
#include <tongsim_lite_protobuf/demo_rl.pb.h>
#include <tongsim_lite_protobuf/object.pb.h>
#include <tongsim_lite_protobuf/voxel.pb.h>

#include "DemoRLSubsystem.generated.h"

namespace tongos
{
	class ResponseStatus;
}

class AAIController;
class ACharacter;
class UTSItemInteractComponent;

UCLASS()
class UDemoRLSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
    // Scene/physics operations must not mutate actors used by pending actions.
    static TONGSIMPROTO_API bool HasPendingActionForActor(const AActor* Actor);
	// USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Tickable
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDemoRLSubsystem, STATGROUP_Tickables); }

	// World hook
	void HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);

	/* ---------- Unary Handlers ---------- */

	static tongos::ResponseStatus QueryState(
		tongsim_lite::common::Empty& Request,
		tongsim_lite::demo_rl::DemoRLState& Response);

	static tongos::ResponseStatus GetActorState(
		tongsim_lite::demo_rl::GetActorStateRequest& Request,
		tongsim_lite::demo_rl::GetActorStateResponse& Response);
    static tongos::ResponseStatus BatchGetActorData(
        tongsim_lite::demo_rl::BatchGetActorDataRequest& Request,
        tongsim_lite::demo_rl::BatchGetActorDataResponse& Response);

	static tongos::ResponseStatus GetActorTransform(
		tongsim_lite::demo_rl::GetActorTransformRequest& Request,
		tongsim_lite::demo_rl::GetActorTransformResponse& Response);

	static tongos::ResponseStatus SetActorTransform(
		tongsim_lite::demo_rl::SetActorTransformRequest& Request,
		tongsim_lite::common::Empty& Response);

	static tongos::ResponseStatus SpawnActor(
		tongsim_lite::demo_rl::SpawnActorRequest& Request,
		tongsim_lite::demo_rl::SpawnActorResponse& Response);

	/** GetStaticMeshBounds: read a mesh asset's local bounding box without spawning it. */
	static tongos::ResponseStatus GetStaticMeshBounds(
		tongsim_lite::demo_rl::GetStaticMeshBoundsRequest& Request,
		tongsim_lite::demo_rl::GetStaticMeshBoundsResponse& Response);

	/** Configure prepared root meshes after a batch has finished spawning. */
	static tongos::ResponseStatus BatchSetActorPhysics(
		tongsim_lite::demo_rl::BatchSetActorPhysicsRequest& Request,
		tongsim_lite::common::Empty& Response);

	static tongos::ResponseStatus SetActorStaticMesh(
		tongsim_lite::demo_rl::SetActorStaticMeshRequest& Request,
		tongsim_lite::demo_rl::SetActorStaticMeshResponse& Response);

	static tongos::ResponseStatus QueryActorsByTag(
		tongsim_lite::demo_rl::QueryActorsByTagRequest& Request,
		tongsim_lite::demo_rl::DemoRLState& Response);

	/** TODO: */
	static tongos::ResponseStatus QueryVoxel(
		tongsim_lite::voxel::QueryVoxelRequest& Request,
		tongsim_lite::voxel::Voxel& Response);

	static tongos::ResponseStatus ExecConsoleCommand(
		tongsim_lite::demo_rl::ExecConsoleCommandRequest& Request,
		tongsim_lite::demo_rl::ExecConsoleCommandResponse& Response);

	static tongos::ResponseStatus SampleNavigationPoint(
		tongsim_lite::demo_rl::SampleNavigationPointRequest& Request,
		tongsim_lite::demo_rl::SampleNavigationPointResponse& Response);

	static tongos::ResponseStatus QueryNavigationPath(
		tongsim_lite::demo_rl::QueryNavigationPathRequest& Request,
		tongsim_lite::demo_rl::QueryNavigationPathResponse& Response);

	static tongos::ResponseStatus DestroyActor(
		tongsim_lite::demo_rl::DestroyActorRequest& Request,
		tongsim_lite::common::Empty& Response);

	static tongos::ResponseStatus BatchSingleLineTraceByObject(
		tongsim_lite::demo_rl::BatchSingleLineTraceByObjectRequest& Request,
		tongsim_lite::demo_rl::BatchSingleLineTraceByObjectResponse& Response);

	static tongos::ResponseStatus BatchMultiLineTraceByObject(
		tongsim_lite::demo_rl::BatchMultiLineTraceByObjectRequest& Request,
		tongsim_lite::demo_rl::BatchMultiLineTraceByObjectResponse& Response);
	/* ---------- Reactor(s) ---------- */

	class FResetLevelReactor final
		: public tongos::RpcReactorUnary<tongsim_lite::common::Empty, tongsim_lite::common::Empty>
	{
	public:
		void onRequest(tongsim_lite::common::Empty& request) override;
		void onCancel() override;

		void Tick(float DeltaTime);

		friend class UDemoRLSubsystem;

	private:
		void OnPreLoadMap(const FString& MapName);
		void OnPostLoadMapWithWorld(UWorld* LoadedWorld);
		void OnTravelFailure(UWorld* InWorld, ETravelFailure::Type FailureType, const FString& Error);
		void CleanupDelegates();

		float TotalTime = 0.f;
		FName TargetLevel;

		bool bLoadStarted = false;
		TWeakObjectPtr<UWorld> NewWorld;

		FDelegateHandle PreLoadHandle;
		FDelegateHandle PostLoadHandle;
		FDelegateHandle TravelFailHandle;
	};

	std::shared_ptr<FResetLevelReactor> ResetLevelReactorPtr;

	class FSimpleMoveTowardsReactor final
		: public tongos::RpcReactorUnary<tongsim_lite::demo_rl::SimpleMoveTowardsRequest, tongsim_lite::demo_rl::SimpleMoveTowardsResponse>
	{
	public:
		void onRequest(tongsim_lite::demo_rl::SimpleMoveTowardsRequest& request) override;
		void onCancel() override;

		void Tick(float DeltaTime);

		friend class UDemoRLSubsystem;

	private:
		FGuid ActorGuid;
		TWeakObjectPtr<AActor> ControlledActor;
		FVector Target = FVector::ZeroVector;
		float TotalTime = 0.f;

		float SpeedUUPerSec = 300.f; // UU/s
		float ToleranceUU = 5.f;

		tongsim_lite::demo_rl::OrientationMode OrientationMode =
			tongsim_lite::demo_rl::ORIENTATION_KEEP_CURRENT;
		FVector2D GivenForwardXY = FVector2D::ZeroVector; // Normalized XY components of the forward vector for ORIENTATION_GIVEN.
		bool bGivenOrientationValid = false;

		// Collision hit records.
		bool bHitSomething = false;
		FHitResult LastHit;

		// helpers
		void WriteAndFinishResponse();
		void ApplyFaceMovementYaw(const FVector& StepDir);
		void ApplyGivenOrientationOnce();
		bool bGivenApplied = false;
	};

	TMap<FGuid, std::shared_ptr<FSimpleMoveTowardsReactor>> SimpleMoveReactorMap;

	// NavMesh navigation stops when the custom acceptance radius and low-speed threshold are both satisfied.
	class FNavigateToLocationReactor final
		: public tongos::RpcReactorUnary<tongsim_lite::demo_rl::NavigateToLocationRequest, tongsim_lite::demo_rl::NavigateToLocationResponse>
	{
	public:
		void onRequest(tongsim_lite::demo_rl::NavigateToLocationRequest& request) override;
		void onCancel() override;

		void Tick(float DeltaTime);

		friend class UDemoRLSubsystem;

	private:
		FGuid ActorGuid;
		TWeakObjectPtr<ACharacter> ControlledCharacter;
		TWeakObjectPtr<AAIController> CachedAIController;

		FVector GoalLocation = FVector::ZeroVector;
		float AcceptRadiusUU = 50.f;
		bool bIsPartialPath = false;

		float TotalTime = 0.f;
		bool bStopRequested = false;

		// movement speed override
		float OriginalMaxWalkSpeed = 0.f;
		bool bOverrideMaxWalkSpeed = false;

		// stuck/progress detection
		float BestDistUU = 0.f;
		float TimeSinceBest = 0.f;

		void RestoreMaxWalkSpeed();
		void WriteAndFinishResponse(bool bSuccess, const FString& Message);
	};

	TMap<FGuid, std::shared_ptr<FNavigateToLocationReactor>> NavMoveReactorMap;

	// Drives the TongSimCore pickup component and returns asynchronously.
	class FPickUpObjectReactor final
		: public tongos::RpcReactorUnary<tongsim_lite::demo_rl::PickUpObjectRequest, tongsim_lite::demo_rl::PickUpObjectResponse>
	{
	public:
		void onRequest(tongsim_lite::demo_rl::PickUpObjectRequest& request) override;
		void onCancel() override;

		void Tick(float DeltaTime);

		friend class UDemoRLSubsystem;

	private:
		FGuid ActorGuid;
		TWeakObjectPtr<UTSItemInteractComponent> InteractComponent;
		TWeakObjectPtr<AActor> TargetObject;
		float TotalTime = 0.f;
	};

	TMap<FGuid, std::shared_ptr<FPickUpObjectReactor>> PickUpReactorMap;

	// The gRPC endpoint is registered; UE drop logic is not implemented yet.
	class FDropObjectReactor final
		: public tongos::RpcReactorUnary<tongsim_lite::demo_rl::DropObjectRequest, tongsim_lite::demo_rl::DropObjectResponse>
	{
	public:
		void onRequest(tongsim_lite::demo_rl::DropObjectRequest& request) override;
		void onCancel() override;
	};

private:
	static UDemoRLSubsystem* Instance;

	float AsyncGrpcDeadline = 60.f;
};
