#include "Capture/CaptureGrpcSubsystem.h"
#include "CaptureSharedMemory.h"
#include "TSCaptureSubsystem.h"
#include "TSCaptureCameraActor.h"
#include "TSCaptureBPLibrary.h"
#include "grpcpp/support/status.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

using namespace tongos;

ResponseStatus UCaptureGrpcSubsystem::StartSharedMemoryCapture(
	tongsim_lite::capture::StartSharedMemoryCaptureRequest& Req,
	tongsim_lite::capture::SharedMemoryCaptureDescriptor& Resp)
{
#if !PLATFORM_LINUX
	return ResponseStatus(grpc::StatusCode::UNIMPLEMENTED, "Shared-memory capture requires Linux; use --image-transport grpc");
#else
	if (!Instance) { return ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Capture subsystem unavailable"); }
	FGuid CameraGuid;
	ATSCaptureCameraActor* Camera = Instance->FindCameraActorById(Req.camera_id(), CameraGuid);
	UTSCaptureSubsystem* Capture = Instance->ResolveCaptureSubsystem();
	if (!Camera || !Capture) { return ResponseStatus(grpc::StatusCode::NOT_FOUND, "Camera unavailable"); }
	if (!FMath::IsFinite(Req.fps()) || Req.fps() <= 0.0f || Req.fps() > 120.0f
		|| !FMath::IsFinite(Req.instance_fps()) || Req.instance_fps() < 0.0f || Req.instance_fps() > 120.0f
		|| Camera->Params.Width <= 0 || Camera->Params.Height <= 0
		|| Camera->Params.Width > 4096 || Camera->Params.Height > 4096 || !Camera->Params.bEnablePostProcess)
	{
		return ResponseStatus(grpc::StatusCode::INVALID_ARGUMENT, "Require fps in (0,120], dimensions in [1,4096] and post-processing enabled");
	}
	if (Instance->PendingSnapshots.Contains(CameraGuid) || Capture->IsCapturing(Camera->CaptureId))
	{
		return ResponseStatus(grpc::StatusCode::FAILED_PRECONDITION, "Camera is busy; stop its existing capture before starting a stream");
	}
	if (Instance->SharedCaptureSessions.Num() >= 8)
	{
		return ResponseStatus(grpc::StatusCode::RESOURCE_EXHAUSTED, "At most eight shared capture sessions per UE instance");
	}
	for (const auto& Entry : Instance->SharedCaptureSessions)
	{
		if (Entry.Value.CameraGuid == CameraGuid || Entry.Value.CaptureId == Camera->CaptureId)
		{
			return ResponseStatus(grpc::StatusCode::ALREADY_EXISTS, "Camera already owns a shared capture session");
		}
	}
	const FString SessionId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	TSharedPtr<FCaptureSharedMemory> Writer = MakeShared<FCaptureSharedMemory>();
	FString Error;
	if (!Writer->Open(SessionId, Camera->Params.Width, Camera->Params.Height, Req.include_depth(), Req.include_instance(), Error))
	{
		return ResponseStatus(grpc::StatusCode::RESOURCE_EXHAUSTED, TCHAR_TO_UTF8(*Error));
	}
	// Retained snapshot nodes may exist. Starting this explicit stream owns and
	// replaces that idle node, but leaves the camera's configured params intact.
	Capture->StopCapture(Camera->CaptureId);
	FTSCaptureCameraParams Params = Camera->Params;
	Params.RgbCodec = ETSRgbCodec::None;
	Params.DepthCodec = ETSDepthCodec::None;
	Params.bEnableDepth = Req.include_depth();
	Params.bEnableInstanceSegmentation = Req.include_instance();
	if (Params.bEnableDepth && Params.DepthMode == ETSCaptureDepthMode::None)
	{
		return ResponseStatus(grpc::StatusCode::INVALID_ARGUMENT, "Depth requested but camera depth mode is disabled");
	}
	uint64 FirstFrame = 0;
	if (!Capture->RequestSnapshotOnActor(Camera->CaptureId, Camera, Params, FirstFrame, false, true, Req.instance_fps())
		|| !Capture->SetCaptureScheduleWallTime(Camera->CaptureId, !Req.schedule_by_game_time())
		|| !Capture->Reconfigure(Camera->CaptureId, Params.Width, Params.Height, Params.FovDegrees, Req.fps()))
	{
		Capture->StopCapture(Camera->CaptureId);
		return ResponseStatus(grpc::StatusCode::FAILED_PRECONDITION, "Cannot start continuous capture");
	}
	FSharedCaptureSession Session;
	Session.CameraGuid = CameraGuid;
	Session.CaptureId = Camera->CaptureId;
	Session.Writer = Writer;
	Session.bDepth = Req.include_depth();
	Session.bInstance = Req.include_instance();
	Session.bSuppressMainViewport = Req.suppress_main_viewport();
	Session.LastHeartbeat = FPlatformTime::Seconds();
	Instance->SharedCaptureSessions.Add(SessionId, MoveTemp(Session));
	Instance->UpdateMainViewportSuppression();
	Instance->EnsureCameraState(CameraGuid, Camera);
	Resp.set_session_id(TCHAR_TO_UTF8(*SessionId));
	Resp.set_path(TCHAR_TO_UTF8(*Writer->GetPath()));
	Resp.set_mapped_size(Writer->GetSize());
	Resp.set_layout_version(FCaptureSharedMemory::Version);
	return ResponseStatus::OK;
#endif
}

ResponseStatus UCaptureGrpcSubsystem::KeepSharedMemoryCaptureAlive(
	tongsim_lite::capture::SharedMemoryCaptureSessionRequest& Req, tongsim_lite::common::Empty&)
{
	FSharedCaptureSession* Session = Instance ? Instance->SharedCaptureSessions.Find(UTF8_TO_TCHAR(Req.session_id().c_str())) : nullptr;
	if (!Session) { return ResponseStatus(grpc::StatusCode::NOT_FOUND, "Capture session expired or stopped"); }
	Session->LastHeartbeat = FPlatformTime::Seconds();
	return ResponseStatus::OK;
}

ResponseStatus UCaptureGrpcSubsystem::StopSharedMemoryCapture(
	tongsim_lite::capture::SharedMemoryCaptureSessionRequest& Req, tongsim_lite::common::Empty&)
{
	if (Instance) { Instance->CloseSharedCaptureSession(UTF8_TO_TCHAR(Req.session_id().c_str())); }
	return ResponseStatus::OK;
}

void UCaptureGrpcSubsystem::CloseSharedCaptureSession(const FString& SessionId)
{
	FSharedCaptureSession Session;
	if (SharedCaptureSessions.RemoveAndCopyValue(SessionId, Session))
	{
		if (UTSCaptureSubsystem* Capture = ResolveCaptureSubsystem()) { Capture->StopCapture(Session.CaptureId); }
		Session.Writer->Close();
	}
	UpdateMainViewportSuppression();
}

void UCaptureGrpcSubsystem::TickSharedCaptureSessions()
{
	TArray<FString> Expired;
	for (const auto& Entry : SharedCaptureSessions)
	{
		const FCaptureCameraState* Camera = CameraStates.Find(Entry.Value.CameraGuid);
		if (!Camera || !Camera->CameraActor.IsValid() || !ResolveCaptureSubsystem()
			|| !ResolveCaptureSubsystem()->IsCapturing(Entry.Value.CaptureId)
			|| FPlatformTime::Seconds() - Entry.Value.LastHeartbeat > 15.0)
		{
			Expired.Add(Entry.Key);
		}
	}
	for (const FString& Session : Expired) { CloseSharedCaptureSession(Session); }
	UpdateMainViewportSuppression();
}

void UCaptureGrpcSubsystem::UpdateMainViewportSuppression()
{
	UGameViewportClient* DesiredViewport = nullptr;
	for (const auto& Entry : SharedCaptureSessions)
	{
		if (!Entry.Value.bSuppressMainViewport) { continue; }
		const FCaptureCameraState* State = CameraStates.Find(Entry.Value.CameraGuid);
		if (State && State->CameraActor.IsValid() && State->CameraActor->GetWorld())
		{
			DesiredViewport = State->CameraActor->GetWorld()->GetGameViewport();
			if (DesiredViewport) { break; }
		}
	}
	if (SuppressedMainViewport.Get() != DesiredViewport)
	{
		if (UGameViewportClient* Previous = SuppressedMainViewport.Get())
		{
			Previous->bDisableWorldRendering = bSavedDisableWorldRendering;
		}
		SuppressedMainViewport = DesiredViewport;
		if (DesiredViewport) { bSavedDisableWorldRendering = DesiredViewport->bDisableWorldRendering; }
	}
	if (DesiredViewport) { DesiredViewport->bDisableWorldRendering = true; }
}

void UCaptureGrpcSubsystem::HandleSharedCaptureFrame(const FName& CaptureId, const TSharedPtr<FTSCaptureFrame>& Frame)
{
	if (!Frame.IsValid()) { return; }
	for (auto& Entry : SharedCaptureSessions)
	{
		FSharedCaptureSession& Session = Entry.Value;
		if (Session.CaptureId != CaptureId) { continue; }
		const int64 Pixels = static_cast<int64>(Frame->Width) * Frame->Height;
		const bool bPublishDepth = Session.bDepth && Frame->bDepthRequested && Frame->DepthR32.Num() == Pixels;
		if (Pixels <= 0 || Frame->Rgba8.Num() != Pixels * 4
			|| (Session.bDepth && Frame->bDepthRequested && Frame->DepthR32.Num() != Pixels)
			|| (Session.bInstance && Frame->bInstanceRequested && (!Frame->bHasInstance || Frame->InstanceId.Num() != Pixels)))
		{
			continue; // Never publish a partial RGB-D/instance bundle.
		}
		const FCaptureCameraState* Camera = CameraStates.Find(Session.CameraGuid);
		auto Metadata = ToProtoFrame(Session.CameraGuid, Frame, Camera, false, false, false, false);
		auto* Timing = Metadata.mutable_timing();
		Timing->set_publish_queue_ms(FMath::Max(0.0, (FPlatformTime::Seconds() - Frame->CpuCopyDoneWallTime) * 1000.0));
		Timing->set_previous_shm_publish_ms(Session.LastPublishMs);
		Timing->set_has_previous_shm_publish(Session.bHasPreviousPublish);
		Timing->set_shm_publish_drops(Session.PublishDrops);
		Metadata.set_has_color(true);
		Metadata.set_has_depth(bPublishDepth);
		const bool bPublishInstance = Session.bInstance && Frame->bInstanceRequested && Frame->bHasInstance;
		Metadata.set_has_instance(bPublishInstance);
		const double PublishStart = FPlatformTime::Seconds();
		const bool bPublished = Session.Writer->Publish(Frame->FrameId, Metadata.SerializeAsString(), Frame->Rgba8.GetData(), Frame->Rgba8.Num(),
			bPublishDepth ? reinterpret_cast<const uint8*>(Frame->DepthR32.GetData()) : nullptr, bPublishDepth ? Frame->DepthR32.Num() * 4 : 0,
			reinterpret_cast<const uint8*>(Frame->InstanceId.GetData()), bPublishInstance ? Frame->InstanceId.Num() * 4 : 0);
		Session.LastPublishMs = (FPlatformTime::Seconds() - PublishStart) * 1000.0;
		Session.bHasPreviousPublish = true;
		if (!bPublished) { ++Session.PublishDrops; }
	}
}
