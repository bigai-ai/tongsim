#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/LevelStreamingDynamic.h"
#include "UObject/SoftObjectPtr.h"
#include "ArenaTypes.h"
#include "TSArenaSubsystem.generated.h"

USTRUCT()
struct FTSArenaInstance
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid Id;
	UPROPERTY()
	TSoftObjectPtr<UWorld> LevelAsset;
	UPROPERTY()
	TWeakObjectPtr<ULevelStreamingDynamic> Streaming;
	UPROPERTY()
	FTransform Anchor;
	UPROPERTY()
	TWeakObjectPtr<AActor> AnchorActor;

};

UCLASS()
class TONGSIMMULTILEVEL_API UTSArenaSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Arena")
	FGuid LoadArena(const TSoftObjectPtr<UWorld>& LevelAsset, const FTransform& Anchor, bool bMakeVisible = true);

	UFUNCTION(BlueprintCallable, Category="Arena")
	bool DestroyArena(const FGuid& ArenaId);

	UFUNCTION(BlueprintCallable, Category="Arena")
	bool ResetArena(const FGuid& ArenaId);

    bool IsArenaReady(const FGuid& ArenaId, bool bRequireVisible = true) const;

    bool IsActorInArena(const FGuid& ArenaId, const AActor* Actor) const;

    TWeakObjectPtr<ULevelStreamingDynamic> GetStreaming(const FGuid& ArenaId) const;

	UFUNCTION(BlueprintCallable, Category="Arena")
	bool SetArenaVisible(const FGuid& ArenaId, bool bVisible);

	// Python coordinates are relative to the arena anchor.
	UFUNCTION(BlueprintCallable, Category="Arena|Transform")
	bool LocalToWorld(const FGuid& ArenaId, const FTransform& Local, FTransform& OutWorld) const;

	UFUNCTION(BlueprintCallable, Category="Arena|Transform")
	bool WorldToLocal(const FGuid& ArenaId, const FTransform& WorldXf, FTransform& OutLocal) const;

	// === Spawn / Pose ===
	UFUNCTION(BlueprintCallable, Category="Arena|Spawn")
	AActor* SpawnActorInArena(const FGuid& ArenaId, TSubclassOf<AActor> ActorClass, const FTransform& LocalTransform);

	UFUNCTION(BlueprintCallable, Category="Arena|Spawn")
	AActor* SpawnActorInArenaByPath(const FGuid& ArenaId, const FSoftClassPath& ActorClassPath, const FTransform& LocalTransform);

	UFUNCTION(BlueprintCallable, Category="Arena|Pose")
	bool SetActorPoseLocal(const FGuid& ArenaId, AActor* Actor, const FTransform& LocalTransform, bool bResetPhysics = true);

	UFUNCTION(BlueprintCallable, Category="Arena|Pose")
	bool GetActorPoseLocal(const FGuid& ArenaId, const AActor* Actor, FTransform& OutLocalTransform) const;

	UFUNCTION(BlueprintCallable, Category="Arena|Query")
	void GetArenas(TArray<FArenaDescriptor>& Out) const;

	UFUNCTION(BlueprintCallable, Category="Arena|Query")
	bool GetArenaAnchor(const FGuid& ArenaId, FTransform& OutAnchor) const;

	UFUNCTION(BlueprintCallable, Category="Arena|Query")
	ULevel* GetArenaULevel(const FGuid& ArenaId) const;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void OnStreamingLevelLoaded();
	UFUNCTION()
	void OnStreamingLevelShown();

	TMap<FGuid, FTSArenaInstance> Arenas;
};
