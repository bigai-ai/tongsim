#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "TimerManager.h"
#include "TongSimCrowdFollowCameraSubsystem.generated.h"

class AActor;
class APlayerController;
class ATongSimCrowdAgent;
class UCameraComponent;
class UUserWidget;
struct FPostProcessSettings;

UCLASS()
class TONGSIMHRI_API UTongSimCrowdFollowCameraSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	void SetPlayerController(APlayerController* InPlayerController);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Observation")
	void RefreshObservableCrowdAgents(bool bPreserveCurrentSelection = true);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Observation")
	bool FollowNextCrowdAgent();

	UFUNCTION(BlueprintCallable, Category = "TongSim|Observation")
	bool FollowPreviousCrowdAgent();

	UFUNCTION(BlueprintCallable, Category = "TongSim|Observation")
	bool FollowCrowdAgentByIndex(int32 AgentIndex);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Observation")
	bool FollowCrowdAgentById(int32 AgentId);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Observation")
	void StopFollowingCrowdAgent();

	UFUNCTION(BlueprintPure, Category = "TongSim|Observation")
	bool IsFollowingCrowdAgent() const;

	UFUNCTION(BlueprintPure, Category = "TongSim|Observation")
	ATongSimCrowdAgent* GetCurrentObservedCrowdAgent() const;

	UFUNCTION(BlueprintPure, Category = "TongSim|Observation")
	FString GetCurrentObservedCrowdAgentSummary() const;

private:
	void CollectObservableCrowdAgents(TArray<ATongSimCrowdAgent*>& OutAgents) const;
	bool FollowCrowdAgentInternal(int32 NewIndex, bool bBlend);
	void ApplyViewToTarget(ATongSimCrowdAgent* NewTarget, bool bBlend);
	UCameraComponent* ResolveObservationCameraComponent(APlayerController* PC) const;
	void ApplyObservationRenderBudget(ATongSimCrowdAgent* ObservedAgent);
	void RestoreObservationRenderBudget();
	void ShowCurrentObservedAgentMessage() const;
	UUserWidget* GetOrCreateObservedAgentWidget();
	void ShowObservedAgentWidget();
	void HideObservedAgentWidget();
	void RefreshObservedAgentWidgets();
	FTimerHandle ObservedAgentWidgetRefreshTimer;

	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<AActor> RestoreViewTarget;
	TWeakObjectPtr<UCameraComponent> CachedObservationCameraComponent;
	TArray<TWeakObjectPtr<ATongSimCrowdAgent>> ObservableCrowdAgents;
	TMap<TWeakObjectPtr<ATongSimCrowdAgent>, bool> CachedCrowdShadowStates;
	FPostProcessSettings* CachedObservationPostProcessSettings = nullptr;
	FTransform CachedObservationTransform = FTransform::Identity;
	float CachedObservationPostProcessBlendWeight = 0.0f;
	int32 CurrentObservedIndex = INDEX_NONE;
	bool bObservationRenderBudgetApplied = false;
	bool bHasCachedRestoreViewTarget = false;
	bool bHasCachedObservationTransform = false;
	bool bHasCachedObservationPostProcessSettings = false;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ObservedAgentWidget = nullptr;
};
