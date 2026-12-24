#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "rpc_reactor.h"

#include <memory>

#include <tongsim_lite_protobuf/capture.pb.h>

#include "CaptureGrpcSubsystem.generated.h"

class UTSGrpcSubsystem;
class UTSCaptureSubsystem;
class ATSCaptureCameraActor;
class UTSCaptureBPLibrary;
class FCaptureSharedMemory;
class UGameViewportClient;

namespace tongos
{
class ResponseStatus;
}

UCLASS()
class UCaptureGrpcSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
 	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !IsTemplate() && Instance == this; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UCaptureGrpcSubsystem, STATGROUP_Tickables); }

	void HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues Values);

	// Unary handlers
	static tongos::ResponseStatus ListCaptureCameras(
		tongsim_lite::capture::ListCaptureCamerasRequest& Req,
		tongsim_lite::capture::ListCaptureCamerasResponse& Resp);

	static tongos::ResponseStatus CreateCaptureCamera(
		tongsim_lite::capture::CreateCaptureCameraRequest& Req,
		tongsim_lite::capture::CreateCaptureCameraResponse& Resp);

	static tongos::ResponseStatus DestroyCaptureCamera(
		tongsim_lite::capture::DestroyCaptureCameraRequest& Req,
		tongsim_lite::common::Empty& Resp);

	static tongos::ResponseStatus SetCaptureCameraPose(
		tongsim_lite::capture::SetCaptureCameraPoseRequest& Req,
		tongsim_lite::common::Empty& Resp);

	static tongos::ResponseStatus UpdateCaptureCameraParams(
		tongsim_lite::capture::UpdateCaptureCameraParamsRequest& Req,
		tongsim_lite::capture::UpdateCaptureCameraParamsResponse& Resp);

	static tongos::ResponseStatus AttachCaptureCamera(
		tongsim_lite::capture::AttachCaptureCameraRequest& Req,
		tongsim_lite::common::Empty& Resp);

	static tongos::ResponseStatus GetCaptureStatus(
		tongsim_lite::capture::GetCaptureStatusRequest& Req,
		tongsim_lite::capture::GetCaptureStatusResponse& Resp);
	static tongos::ResponseStatus StartSharedMemoryCapture(
		tongsim_lite::capture::StartSharedMemoryCaptureRequest& Req,
		tongsim_lite::capture::SharedMemoryCaptureDescriptor& Resp);
	static tongos::ResponseStatus KeepSharedMemoryCaptureAlive(
		tongsim_lite::capture::SharedMemoryCaptureSessionRequest& Req,
		tongsim_lite::common::Empty& Resp);
	static tongos::ResponseStatus StopSharedMemoryCapture(
		tongsim_lite::capture::SharedMemoryCaptureSessionRequest& Req,
		tongsim_lite::common::Empty& Resp);

	struct FCaptureCameraState
	{
		TWeakObjectPtr<ATSCaptureCameraActor> CameraActor;
		FName CaptureId;
		tongsim_lite::capture::CaptureCameraParams ProtoParams;
		tongsim_lite::capture::CaptureCameraStatus ProtoStatus;
	};

	class FCaptureSnapshotReactor final
		: public tongos::RpcReactorUnary<tongsim_lite::capture::CaptureSnapshotRequest, tongsim_lite::capture::CaptureFrame>
	{
	public:
		void onRequest(tongsim_lite::capture::CaptureSnapshotRequest& Req) override;
	};

	struct FPendingSnapshot
	{
		FName CaptureId;
		uint64 FrameId = 0;
		double DeadlineSeconds = 0.0;
		tongsim_lite::capture::CaptureSnapshotRequest Request;
		std::shared_ptr<FCaptureSnapshotReactor> Reactor;
	};

private:
#if WITH_EDITOR
	bool ShouldDisableEditorCPUThrottling() const;
#endif
	static UCaptureGrpcSubsystem* Instance;

	TMap<FGuid, FCaptureCameraState> CameraStates;
	TMap<FGuid, FPendingSnapshot> PendingSnapshots;
	FDelegateHandle PreServerShutdownHandle;
	void CancelPendingSnapshots();
	struct FSharedCaptureSession
	{
		FGuid CameraGuid;
		FName CaptureId;
		TSharedPtr<FCaptureSharedMemory> Writer;
		bool bDepth = false;
		bool bInstance = false;
		bool bSuppressMainViewport = false;
		double LastHeartbeat = 0.0;
		double LastPublishMs = 0.0;
		uint64 PublishDrops = 0;
		bool bHasPreviousPublish = false;
	};
	TMap<FString, FSharedCaptureSession> SharedCaptureSessions;
	FDelegateHandle FrameProducedHandle;
	void HandleSharedCaptureFrame(const FName& CaptureId, const TSharedPtr<struct FTSCaptureFrame>& Frame);
	void CloseSharedCaptureSession(const FString& SessionId);
	void TickSharedCaptureSessions();
	void UpdateMainViewportSuppression();
	TWeakObjectPtr<UGameViewportClient> SuppressedMainViewport;
	bool bSavedDisableWorldRendering = false;

	UTSCaptureSubsystem* ResolveCaptureSubsystem() const;
	UTSGrpcSubsystem* ResolveGrpcSubsystem() const;

	ATSCaptureCameraActor* FindCameraActorById(const tongsim_lite::object::ObjectId& Id, FGuid& OutGuid) const;
	FCaptureCameraState* EnsureCameraState(FGuid CameraGuid, ATSCaptureCameraActor* Actor);

	static bool ObjectIdToGuid(const tongsim_lite::object::ObjectId& Id, FGuid& OutGuid);
	static void GuidToObjectId(const FGuid& Guid, tongsim_lite::object::ObjectId& OutId);
	static tongsim_lite::capture::CaptureCameraParams ToProtoParams(const struct FTSCaptureCameraParams& Params);
	static void FromProtoParams(const tongsim_lite::capture::CaptureCameraParams& Proto, struct FTSCaptureCameraParams& Out);
	static tongsim_lite::capture::CaptureFrame ToProtoFrame(const FGuid& CameraGuid, const TSharedPtr<struct FTSCaptureFrame>& Frame, const FCaptureCameraState* State, bool bIncludeColor, bool bIncludeDepth, bool bIncludeInstance, bool bIncludeVisibleObjects);
	static tongsim_lite::capture::CaptureCameraStatus ToProtoStatus(const struct FTSCaptureStatus& Status);

	void UpdateStatusFromSubsystem(FGuid CameraGuid, FCaptureCameraState& State);
};
