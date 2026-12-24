#include "TSCaptureBPLibrary.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"
#include "TSCaptureSubsystem.h"
#include "TSCaptureCameraActor.h"

namespace
{
    static UTSCaptureSubsystem* GetSubsystemFrom(UObject* WorldContextObject)
    {
        if (!WorldContextObject) return nullptr;
        UWorld* World = WorldContextObject->GetWorld();
        if (!World) return nullptr;
        UGameInstance* GI = World->GetGameInstance();
        return GI ? GI->GetSubsystem<UTSCaptureSubsystem>() : nullptr;
    }

    static UTSCaptureSubsystem* GetSubsystemFromActor(AActor* Actor)
    {
        if (!Actor) return nullptr;
        UWorld* World = Actor->GetWorld();
        if (!World) return nullptr;
        UGameInstance* GI = World->GetGameInstance();
        return GI ? GI->GetSubsystem<UTSCaptureSubsystem>() : nullptr;
    }

    static bool ComponentNameMatches(USceneComponent* Component, FName AttachName)
    {
        if (!Component || AttachName.IsNone())
        {
            return false;
        }

        const FString AttachNameString = AttachName.ToString();
        return Component->GetFName() == AttachName || Component->GetName() == AttachNameString;
    }

    static bool ComponentTagMatches(USceneComponent* Component, FName AttachName)
    {
        return Component && !AttachName.IsNone() && Component->ComponentHasTag(AttachName);
    }

    static FString DescribeSceneComponents(const TArray<USceneComponent*>& SceneComponents)
    {
        FString Result;
        for (USceneComponent* Component : SceneComponents)
        {
            if (!Component)
            {
                continue;
            }

            if (!Result.IsEmpty())
            {
                Result += TEXT(", ");
            }
            Result += Component->GetName();
        }
        return Result;
    }

    static USceneComponent* FindAttachComponent(AActor* ParentActor, FName AttachName, FName& OutSocketName)
    {
        USceneComponent* ParentRoot = ParentActor ? ParentActor->GetRootComponent() : nullptr;
        OutSocketName = AttachName;
        if (!ParentRoot || AttachName.IsNone())
        {
            return ParentRoot;
        }

        if (ParentRoot->DoesSocketExist(AttachName))
        {
            return ParentRoot;
        }

        TArray<USceneComponent*> SceneComponents;
        ParentActor->GetComponents<USceneComponent>(SceneComponents);
        for (USceneComponent* Component : SceneComponents)
        {
            if (Component && Component != ParentRoot && Component->DoesSocketExist(AttachName))
            {
                return Component;
            }
        }

        for (USceneComponent* Component : SceneComponents)
        {
            if (ComponentNameMatches(Component, AttachName))
            {
                OutSocketName = NAME_None;
                return Component;
            }
        }

        for (USceneComponent* Component : SceneComponents)
        {
            if (ComponentTagMatches(Component, AttachName))
            {
                OutSocketName = NAME_None;
                return Component;
            }
        }

        UE_LOG(LogTongSimCapture, Warning, TEXT("Attach target '%s' was not found on parent actor '%s'. Available scene components: [%s]"),
            *AttachName.ToString(),
            *GetNameSafe(ParentActor),
            *DescribeSceneComponents(SceneComponents));
        OutSocketName = NAME_None;
        return nullptr;
    }
}

ATSCaptureCameraActor* UTSCaptureBPLibrary::CreateCaptureCamera(UObject* WorldContextObject, FName CaptureId, const FTransform& WorldTransform, const FTSCaptureCameraParams& Params)
{
    if (!WorldContextObject) return nullptr;
    UWorld* World = WorldContextObject->GetWorld();
    if (!World) return nullptr;
    FActorSpawnParameters SpawnParams;
    SpawnParams.Name = CaptureId.IsNone() ? NAME_None : CaptureId;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ATSCaptureCameraActor* Actor = World->SpawnActor<ATSCaptureCameraActor>(ATSCaptureCameraActor::StaticClass(), WorldTransform, SpawnParams);
    if (Actor)
    {
        Actor->CaptureId = CaptureId.IsNone() ? Actor->GetFName() : CaptureId;
        Actor->Params = Params;
    }
    return Actor;
}

bool UTSCaptureBPLibrary::DestroyCaptureCamera(ATSCaptureCameraActor* CameraActor)
{
    if (!CameraActor) return false;
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        // Also releases a cached one-shot SceneCapture/ViewState, if present.
        SS->StopCapture(CameraActor->CaptureId);
    }
    return CameraActor->Destroy();
}

bool UTSCaptureBPLibrary::SetCaptureCameraPose(ATSCaptureCameraActor* CameraActor, const FTransform& WorldTransform)
{
    if (!CameraActor) return false;
    CameraActor->SetActorTransform(WorldTransform);
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        if (SS->IsCapturing(CameraActor->CaptureId))
        {
            SS->SetCaptureTransform(CameraActor->CaptureId, WorldTransform);
        }
    }
    return true;
}

bool UTSCaptureBPLibrary::UpdateCameraParams(ATSCaptureCameraActor* CameraActor, const FTSCaptureCameraParams& Params)
{
    if (!CameraActor) return false;
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        if (SS->IsCapturing(CameraActor->CaptureId))
        {
            return false; // cannot modify while capturing
        }
    }
    CameraActor->Params = Params;
    return true;
}

bool UTSCaptureBPLibrary::AttachCaptureCamera(ATSCaptureCameraActor* CameraActor, AActor* ParentActor, FName SocketName, bool bKeepWorld)
{
    if (!CameraActor || !ParentActor) return false;
    USceneComponent* Root = CameraActor->GetRootComponent();
    if (!Root) return false;

    FName ResolvedSocketName = SocketName;
    USceneComponent* AttachParent = FindAttachComponent(ParentActor, SocketName, ResolvedSocketName);
    if (!AttachParent) return false;

    UE_LOG(LogTongSimCapture, Log, TEXT("Attaching capture camera '%s' to parent actor '%s', component '%s', socket '%s', keep_world=%s"),
        *GetNameSafe(CameraActor),
        *GetNameSafe(ParentActor),
        *GetNameSafe(AttachParent),
        ResolvedSocketName.IsNone() ? TEXT("") : *ResolvedSocketName.ToString(),
        bKeepWorld ? TEXT("true") : TEXT("false"));

    return Root->AttachToComponent(AttachParent, FAttachmentTransformRules(bKeepWorld ? EAttachmentRule::KeepWorld : EAttachmentRule::SnapToTarget, true), ResolvedSocketName);
}

bool UTSCaptureBPLibrary::StartCapture(ATSCaptureCameraActor* CameraActor)
{
    if (!CameraActor) return false;
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        if (SS->IsCapturing(CameraActor->CaptureId))
        {
            return false;
        }
        const FTSCaptureCameraParams& P = CameraActor->Params;
        const bool bStarted = SS->StartCaptureOnActor(CameraActor->CaptureId, CameraActor, P.Width, P.Height, P.FovDegrees, P.Qps, P.bEnableDepth);
        if (bStarted)
        {
            SS->SetColorCaptureSettings(CameraActor->CaptureId, (ESceneCaptureSource)P.ColorCaptureSource.GetValue(), (ETextureRenderTargetFormat)P.ColorRenderTargetFormat.GetValue(), P.bEnablePostProcess, P.bEnableTemporalAA);
            SS->SetDepthRange(CameraActor->CaptureId, P.DepthNearPlane, P.DepthFarPlane);
            SS->SetPerformanceSettings(CameraActor->CaptureId, P.Performance);
            SS->SetDepthMode(CameraActor->CaptureId, P.DepthMode);
            SS->SetInstanceSegmentationEnabled(CameraActor->CaptureId, P.bEnableInstanceSegmentation);
            SS->SetCompression(CameraActor->CaptureId, P.RgbCodec, P.DepthCodec, P.JpegQuality);
            SS->SetCaptureTransform(CameraActor->CaptureId, CameraActor->GetActorTransform());
        }
        return bStarted;
    }
    return false;
}

bool UTSCaptureBPLibrary::StopCapture(ATSCaptureCameraActor* CameraActor)
{
    if (!CameraActor) return false;
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        return SS->StopCapture(CameraActor->CaptureId);
    }
    return false;
}

bool UTSCaptureBPLibrary::GetLatestFrame(ATSCaptureCameraActor* CameraActor, FTSCaptureFrame& OutFrame)
{
    if (!CameraActor) return false;
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        return SS->GetLatestFrame(CameraActor->CaptureId, OutFrame);
    }
    return false;
}

bool UTSCaptureBPLibrary::GetLatestColor(ATSCaptureCameraActor* CameraActor, int32& OutWidth, int32& OutHeight, TArray<uint8>& OutRgba8)
{
    FTSCaptureFrame Frame;
    if (!GetLatestFrame(CameraActor, Frame)) return false;
    OutWidth = Frame.Width;
    OutHeight = Frame.Height;
    OutRgba8 = MoveTemp(Frame.Rgba8);
    return (OutWidth > 0 && OutHeight > 0 && OutRgba8.Num() == OutWidth * OutHeight * 4);
}

bool UTSCaptureBPLibrary::GetLatestDepth(ATSCaptureCameraActor* CameraActor, int32& OutWidth, int32& OutHeight, TArray<float>& OutDepth)
{
    FTSCaptureFrame Frame;
    if (!GetLatestFrame(CameraActor, Frame)) return false;
    OutWidth = Frame.Width;
    OutHeight = Frame.Height;
    OutDepth = MoveTemp(Frame.DepthR32);
    return (OutWidth > 0 && OutHeight > 0 && OutDepth.Num() == OutWidth * OutHeight);
}

bool UTSCaptureBPLibrary::CaptureSnapshot(ATSCaptureCameraActor* CameraActor, FTSCaptureFrame& OutFrame, float TimeoutSeconds)
{
    if (!CameraActor) return false;
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        return SS->CaptureSnapshotOnActor(CameraActor->CaptureId, CameraActor, CameraActor->Params, OutFrame, TimeoutSeconds);
    }
    return false;
}

bool UTSCaptureBPLibrary::IsCapturing(ATSCaptureCameraActor* CameraActor)
{
    if (!CameraActor) return false;
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        return SS->IsCapturing(CameraActor->CaptureId);
    }
    return false;
}

bool UTSCaptureBPLibrary::GetStatus(ATSCaptureCameraActor* CameraActor, FTSCaptureStatus& OutStatus)
{
    if (!CameraActor) { OutStatus = FTSCaptureStatus(); return false; }
    if (UTSCaptureSubsystem* SS = GetSubsystemFromActor(CameraActor))
    {
        return SS->GetStatus(CameraActor->CaptureId, OutStatus);
    }
    OutStatus = FTSCaptureStatus();
    return false;
}
