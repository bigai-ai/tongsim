#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TSInstanceSegmentationSubsystem.generated.h"

class AActor;
class UPrimitiveComponent;

struct FTSInstanceStencilRestoreState
{
	TWeakObjectPtr<UPrimitiveComponent> Component;
	bool bRenderCustomDepth = false;
	int32 CustomDepthStencilValue = 0;
	ERendererStencilMask CustomDepthStencilWriteMask = ERendererStencilMask::ERSM_Default;
};

struct FTSInstanceSegmentationSnapshot
{
	TArray<uint32> StencilToInstanceId;

	TMap<uint32, TWeakObjectPtr<AActor>> InstanceIdToActor;

	TArray<FTSInstanceStencilRestoreState> RestoreStates;

	int32 AssignedStencilCount = 0;

	bool bOverflowedStencilSlots = false;
};

UCLASS()
class TONGSIMCAPTURE_API UTSInstanceSegmentationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void PrepareForCapture(UWorld* World, const AActor* CaptureActor, const FTransform& CaptureTransform, float FovDegrees, float AspectRatio, float MaxViewDistance, FTSInstanceSegmentationSnapshot& OutSnapshot);
	void RestoreAfterCapture(const FTSInstanceSegmentationSnapshot& Snapshot);
	AActor* FindActorByInstanceId(uint32 InstanceId) const;

private:
	uint32 GetOrAssignInstanceId(AActor* Actor);
	bool ShouldSegmentActor(const AActor* Actor, const AActor* CaptureActor) const;
	bool HasPersistentRestoreState(UPrimitiveComponent* Component) const;
	void SavePersistentRestoreState(UPrimitiveComponent* Component);
	void RestorePersistentState();

	TMap<TWeakObjectPtr<AActor>, uint32> ActorToInstanceId;
	TMap<uint32, TWeakObjectPtr<AActor>> InstanceIdToActor;
	// Stencil slots are retained while an actor remains in the selected set.
	TMap<TWeakObjectPtr<AActor>, uint8> ActorToStencil;
	TArray<FTSInstanceStencilRestoreState> PersistentRestoreStates;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> PersistentRestoreComponents;
	double LastOverflowWarningTime = 0.0;
	uint32 NextInstanceId = 1;
};
