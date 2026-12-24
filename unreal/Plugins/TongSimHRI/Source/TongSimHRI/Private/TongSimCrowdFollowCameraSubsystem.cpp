#include "TongSimCrowdFollowCameraSubsystem.h"

#include "Algo/Sort.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ExpandableArea.h"
#include "Components/PanelWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Scene.h"
#include "TongSimCameraControllerComponent.h"
#include "TongSimCrowdAgent.h"
#include "TongSimBlueprintFunctionLibrary.h"
#include "TongSimEconomySubsystem.h"
#include "UObject/SoftObjectPath.h"

namespace TongSimCrowdFollowCamera
{
	static constexpr float BlendTimeSeconds = 0.2f;
	static constexpr uint64 ScreenDebugMessageKey = 841231U;
	static constexpr float ObservationZOffset = 80.0f;
	static constexpr TCHAR NPCWidgetPath[] = TEXT("/Game/UI/WBP_NPC.WBP_NPC_C");
	static constexpr TCHAR NPCWidgetPluginPath[] = TEXT("/TongSimHRI/UI/WBP_NPC.WBP_NPC_C");
	static constexpr TCHAR NPCWidgetCorePluginPath[] = TEXT("/TongSimCore/UI/WBP_NPC.WBP_NPC_C");

	static TSubclassOf<UUserWidget> ResolveObservedAgentWidgetClass()
	{
		static const TCHAR* CandidatePaths[] =
		{
			NPCWidgetPath,
			NPCWidgetPluginPath,
			NPCWidgetCorePluginPath
		};

		for (const TCHAR* CandidatePath : CandidatePaths)
		{
			if (TSubclassOf<UUserWidget> WidgetClass =
				TSoftClassPtr<UUserWidget>(FSoftObjectPath(CandidatePath)).LoadSynchronous())
			{
				return WidgetClass;
			}
		}

		return nullptr;
	}

	static AActor* GetObservationCameraActor(APlayerController* PC)
	{
		return PC ? PC->GetPawn() : nullptr;
	}

	static void DetachObservationCameraActor(APlayerController* PC)
	{
		if (AActor* ObservationCameraActor = GetObservationCameraActor(PC))
		{
			if (ObservationCameraActor->GetAttachParentActor())
			{
				ObservationCameraActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			}
		}
	}

	static void AttachObservationCameraActor(APlayerController* PC, AActor* TargetActor)
	{
		AActor* ObservationCameraActor = GetObservationCameraActor(PC);
		if (!ObservationCameraActor || !TargetActor)
		{
			return;
		}

		if (USceneComponent* ObservationRoot = ObservationCameraActor->GetRootComponent())
		{
			if (USceneComponent* TargetRoot = TargetActor->GetRootComponent())
			{
				ObservationRoot->AttachToComponent(TargetRoot, FAttachmentTransformRules::KeepWorldTransform);
				return;
			}
		}

		ObservationCameraActor->AttachToActor(TargetActor, FAttachmentTransformRules::KeepWorldTransform);
	}
}

void UTongSimCrowdFollowCameraSubsystem::Deinitialize()
{
	HideObservedAgentWidget();
	if (ObservedAgentWidget)
	{
		ObservedAgentWidget->RemoveFromParent();
		ObservedAgentWidget = nullptr;
	}
	RestoreObservationRenderBudget();
	ObservableCrowdAgents.Reset();
	PlayerController.Reset();
	RestoreViewTarget.Reset();
	CachedObservationCameraComponent.Reset();
	CachedCrowdShadowStates.Reset();
	if (CachedObservationPostProcessSettings)
	{
		delete CachedObservationPostProcessSettings;
		CachedObservationPostProcessSettings = nullptr;
	}
	CurrentObservedIndex = INDEX_NONE;
	bObservationRenderBudgetApplied = false;
	bHasCachedRestoreViewTarget = false;
	bHasCachedObservationTransform = false;
	bHasCachedObservationPostProcessSettings = false;
	CachedObservationTransform = FTransform::Identity;
	CachedObservationPostProcessBlendWeight = 0.0f;

	Super::Deinitialize();
}

void UTongSimCrowdFollowCameraSubsystem::SetPlayerController(APlayerController* InPlayerController)
{
	PlayerController = InPlayerController;
}

void UTongSimCrowdFollowCameraSubsystem::RefreshObservableCrowdAgents(bool bPreserveCurrentSelection)
{
	ATongSimCrowdAgent* PreviousTarget = bPreserveCurrentSelection ? GetCurrentObservedCrowdAgent() : nullptr;
	const bool bWasFollowing = IsFollowingCrowdAgent();

	TArray<ATongSimCrowdAgent*> CollectedAgents;
	CollectObservableCrowdAgents(CollectedAgents);

	ObservableCrowdAgents.Reset();
	for (ATongSimCrowdAgent* Agent : CollectedAgents)
	{
		ObservableCrowdAgents.Add(Agent);
	}

	if (!PreviousTarget)
	{
		if (ObservableCrowdAgents.Num() == 0)
		{
			CurrentObservedIndex = INDEX_NONE;
		}
		else if (CurrentObservedIndex == INDEX_NONE || CurrentObservedIndex >= ObservableCrowdAgents.Num())
		{
			CurrentObservedIndex = 0;
		}
		return;
	}

	CurrentObservedIndex = INDEX_NONE;
	for (int32 Index = 0; Index < ObservableCrowdAgents.Num(); ++Index)
	{
		if (ObservableCrowdAgents[Index].Get() == PreviousTarget)
		{
			CurrentObservedIndex = Index;
			return;
		}
	}

	if (bWasFollowing)
	{
		if (ObservableCrowdAgents.Num() == 0)
		{
			StopFollowingCrowdAgent();
			return;
		}

		CurrentObservedIndex = 0;
		ApplyViewToTarget(ObservableCrowdAgents[CurrentObservedIndex].Get(), false);
		ShowObservedAgentWidget();
		ShowCurrentObservedAgentMessage();
	}
}

bool UTongSimCrowdFollowCameraSubsystem::FollowNextCrowdAgent()
{
	RefreshObservableCrowdAgents(true);
	if (ObservableCrowdAgents.Num() == 0)
	{
		return false;
	}

	const int32 NewIndex =
		CurrentObservedIndex == INDEX_NONE ? 0 : (CurrentObservedIndex + 1) % ObservableCrowdAgents.Num();
	return FollowCrowdAgentInternal(NewIndex, true);
}

bool UTongSimCrowdFollowCameraSubsystem::FollowPreviousCrowdAgent()
{
	RefreshObservableCrowdAgents(true);
	if (ObservableCrowdAgents.Num() == 0)
	{
		return false;
	}

	const int32 NewIndex = CurrentObservedIndex == INDEX_NONE
		? ObservableCrowdAgents.Num() - 1
		: (CurrentObservedIndex - 1 + ObservableCrowdAgents.Num()) % ObservableCrowdAgents.Num();
	return FollowCrowdAgentInternal(NewIndex, true);
}

bool UTongSimCrowdFollowCameraSubsystem::FollowCrowdAgentByIndex(int32 AgentIndex)
{
	RefreshObservableCrowdAgents(true);
	return FollowCrowdAgentInternal(AgentIndex, true);
}

bool UTongSimCrowdFollowCameraSubsystem::FollowCrowdAgentById(int32 AgentId)
{
	RefreshObservableCrowdAgents(true);

	for (int32 Index = 0; Index < ObservableCrowdAgents.Num(); ++Index)
	{
		if (const ATongSimCrowdAgent* Agent = ObservableCrowdAgents[Index].Get())
		{
			if (Agent->AgentId == AgentId)
			{
				return FollowCrowdAgentInternal(Index, true);
			}
		}
	}

	return false;
}

void UTongSimCrowdFollowCameraSubsystem::StopFollowingCrowdAgent()
{
	APlayerController* PC = PlayerController.Get();
	if (!PC)
	{
		HideObservedAgentWidget();
		CurrentObservedIndex = INDEX_NONE;
		RestoreObservationRenderBudget();
		bHasCachedRestoreViewTarget = false;
		bHasCachedObservationTransform = false;
		CachedObservationTransform = FTransform::Identity;
		RestoreViewTarget.Reset();
		return;
	}

	HideObservedAgentWidget();
	RestoreObservationRenderBudget();
	TongSimCrowdFollowCamera::DetachObservationCameraActor(PC);

	if (bHasCachedObservationTransform)
	{
		if (AActor* ObservationCameraActor = TongSimCrowdFollowCamera::GetObservationCameraActor(PC))
		{
			// Leaving observation restores the free-flight position saved before following the CrowdAgent.
			ObservationCameraActor->SetActorTransform(CachedObservationTransform);
		}
	}

	AActor* TargetToRestore = RestoreViewTarget.Get();
	if (!IsValid(TargetToRestore))
	{
		TargetToRestore = PC->GetPawn();
	}

	if (UTongSimCameraControllerComponent* CameraController =
		PC->FindComponentByClass<UTongSimCameraControllerComponent>())
	{
		CameraController->InitializeForViewTarget(TargetToRestore);
	}

	if (IsValid(TargetToRestore))
	{
		PC->SetViewTargetWithBlend(TargetToRestore, TongSimCrowdFollowCamera::BlendTimeSeconds);
	}

	CurrentObservedIndex = INDEX_NONE;
	bHasCachedRestoreViewTarget = false;
	bHasCachedObservationTransform = false;
	CachedObservationTransform = FTransform::Identity;
	RestoreViewTarget.Reset();
}

bool UTongSimCrowdFollowCameraSubsystem::IsFollowingCrowdAgent() const
{
	return GetCurrentObservedCrowdAgent() != nullptr;
}

ATongSimCrowdAgent* UTongSimCrowdFollowCameraSubsystem::GetCurrentObservedCrowdAgent() const
{
	if (!ObservableCrowdAgents.IsValidIndex(CurrentObservedIndex))
	{
		return nullptr;
	}

	return ObservableCrowdAgents[CurrentObservedIndex].Get();
}

FString UTongSimCrowdFollowCameraSubsystem::GetCurrentObservedCrowdAgentSummary() const
{
	const ATongSimCrowdAgent* Agent = GetCurrentObservedCrowdAgent();
	if (!Agent)
	{
		return TEXT("Crowd follow camera idle.");
	}

	const UEnum* ActionStateEnum = StaticEnum<EResidentActionState>();
	const FString ActionStateName = ActionStateEnum
		? ActionStateEnum->GetNameStringByValue(static_cast<int64>(Agent->States.CurrentActionState))
		: TEXT("Unknown");

	return FString::Printf(
		TEXT("Observing CrowdAgent[%d] %s | Action=%s | Wealth=%.1f | Energy=%.1f | Mood=%.1f | Reputation=%d"),
		Agent->AgentId,
		*Agent->GetName(),
		*ActionStateName,
		Agent->States.Wealth.CurrentValue,
		Agent->States.Energy.CurrentValue,
		Agent->States.Mood.CurrentValue,
		Agent->ResidentReputation.Score);
}

void UTongSimCrowdFollowCameraSubsystem::CollectObservableCrowdAgents(TArray<ATongSimCrowdAgent*>& OutAgents) const
{
	OutAgents.Reset();

	UWorld* World = nullptr;
	if (PlayerController.IsValid())
	{
		World = PlayerController->GetWorld();
	}

	if (!World && GetLocalPlayer())
	{
		World = GetLocalPlayer()->GetWorld();
	}

	if (!World)
	{
		return;
	}

	if (UTongSimEconomySubsystem* EconomySubsystem = World->GetSubsystem<UTongSimEconomySubsystem>())
	{
		for (AActor* ResidentActor : EconomySubsystem->GetRegisteredResidents())
		{
			if (ATongSimCrowdAgent* Agent = Cast<ATongSimCrowdAgent>(ResidentActor))
			{
				OutAgents.Add(Agent);
			}
		}
	}

	if (OutAgents.Num() == 0)
	{
		for (TActorIterator<ATongSimCrowdAgent> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				OutAgents.Add(*It);
			}
		}
	}

	Algo::Sort(OutAgents, [](const ATongSimCrowdAgent* Left, const ATongSimCrowdAgent* Right)
	{
		if (!Left || !Right)
		{
			return Left != nullptr;
		}

		if (Left->AgentId != Right->AgentId)
		{
			return Left->AgentId < Right->AgentId;
		}

		return Left->GetName() < Right->GetName();
	});
}

bool UTongSimCrowdFollowCameraSubsystem::FollowCrowdAgentInternal(int32 NewIndex, bool bBlend)
{
	if (!ObservableCrowdAgents.IsValidIndex(NewIndex))
	{
		return false;
	}

	ATongSimCrowdAgent* NewTarget = ObservableCrowdAgents[NewIndex].Get();
	if (!IsValid(NewTarget))
	{
		return false;
	}

	CurrentObservedIndex = NewIndex;
	ApplyViewToTarget(NewTarget, bBlend);
	ShowObservedAgentWidget();
	ShowCurrentObservedAgentMessage();
	return true;
}

UCameraComponent* UTongSimCrowdFollowCameraSubsystem::ResolveObservationCameraComponent(APlayerController* PC) const
{
	if (!PC)
	{
		return nullptr;
	}

	if (AActor* ObservationCameraActor = TongSimCrowdFollowCamera::GetObservationCameraActor(PC))
	{
		if (UCameraComponent* CameraComponent = ObservationCameraActor->FindComponentByClass<UCameraComponent>())
		{
			return CameraComponent;
		}
	}

	if (AActor* CurrentViewTarget = PC->GetViewTarget())
	{
		return CurrentViewTarget->FindComponentByClass<UCameraComponent>();
	}

	return nullptr;
}

void UTongSimCrowdFollowCameraSubsystem::ApplyObservationRenderBudget(ATongSimCrowdAgent* ObservedAgent)
{
	if (!IsValid(ObservedAgent))
	{
		return;
	}

	APlayerController* PC = PlayerController.Get();
	if (!PC)
	{
		return;
	}

	if (UCameraComponent* CameraComponent = ResolveObservationCameraComponent(PC))
	{
		if (CachedObservationCameraComponent.IsValid() &&
			CachedObservationCameraComponent.Get() != CameraComponent &&
			bHasCachedObservationPostProcessSettings)
		{
			CachedObservationCameraComponent->PostProcessSettings = *CachedObservationPostProcessSettings;
			CachedObservationCameraComponent->PostProcessBlendWeight = CachedObservationPostProcessBlendWeight;
			CachedObservationCameraComponent.Reset();
			bHasCachedObservationPostProcessSettings = false;
		}

		if (!bHasCachedObservationPostProcessSettings)
		{
			if (!CachedObservationPostProcessSettings)
			{
				CachedObservationPostProcessSettings = new FPostProcessSettings();
			}
			*CachedObservationPostProcessSettings = CameraComponent->PostProcessSettings;
			CachedObservationPostProcessBlendWeight = CameraComponent->PostProcessBlendWeight;
			CachedObservationCameraComponent = CameraComponent;
			bHasCachedObservationPostProcessSettings = true;
		}

		CameraComponent->PostProcessBlendWeight = 1.0f;
		FPostProcessSettings& PostProcessSettings = CameraComponent->PostProcessSettings;
		PostProcessSettings.bOverride_MotionBlurAmount = true;
		PostProcessSettings.MotionBlurAmount = 0.0f;
		PostProcessSettings.bOverride_DepthOfFieldScale = true;
		PostProcessSettings.DepthOfFieldScale = 0.0f;
	}

	bObservationRenderBudgetApplied = true;
}

void UTongSimCrowdFollowCameraSubsystem::RestoreObservationRenderBudget()
{
	if (bHasCachedObservationPostProcessSettings &&
		CachedObservationPostProcessSettings &&
		CachedObservationCameraComponent.IsValid())
	{
		CachedObservationCameraComponent->PostProcessSettings = *CachedObservationPostProcessSettings;
		CachedObservationCameraComponent->PostProcessBlendWeight = CachedObservationPostProcessBlendWeight;
	}

	for (TPair<TWeakObjectPtr<ATongSimCrowdAgent>, bool>& Entry : CachedCrowdShadowStates)
	{
		if (ATongSimCrowdAgent* CrowdAgent = Entry.Key.Get())
		{
			if (CrowdAgent->SkeletalMeshComp)
			{
				CrowdAgent->SkeletalMeshComp->SetCastShadow(Entry.Value);
			}
		}
	}

	CachedObservationCameraComponent.Reset();
	CachedCrowdShadowStates.Reset();
	bObservationRenderBudgetApplied = false;
	bHasCachedObservationPostProcessSettings = false;
	CachedObservationPostProcessBlendWeight = 0.0f;
}

void UTongSimCrowdFollowCameraSubsystem::ApplyViewToTarget(ATongSimCrowdAgent* NewTarget, bool bBlend)
{
	APlayerController* PC = PlayerController.Get();
	if (!PC || !IsValid(NewTarget))
	{
		return;
	}

	if (!bHasCachedRestoreViewTarget)
	{
		if (AActor* CurrentViewTarget = PC->GetViewTarget())
		{
			if (CurrentViewTarget != NewTarget)
			{
				RestoreViewTarget = CurrentViewTarget;
				bHasCachedRestoreViewTarget = true;
			}
		}

		if (AActor* ObservationCameraActor = TongSimCrowdFollowCamera::GetObservationCameraActor(PC))
		{
			CachedObservationTransform = ObservationCameraActor->GetActorTransform();
			bHasCachedObservationTransform = true;
		}
	}

	if (AActor* ObservationCameraActor = TongSimCrowdFollowCamera::GetObservationCameraActor(PC))
	{
		if (ObservationCameraActor != NewTarget)
		{
			// Reuse GhostAgent's camera while following to reduce camera component overhead and share free-flight input.
			TongSimCrowdFollowCamera::DetachObservationCameraActor(PC);
			const FVector TargetLocation = NewTarget->GetActorLocation() +
				FVector(0.0f, 0.0f, TongSimCrowdFollowCamera::ObservationZOffset);
			ObservationCameraActor->SetActorLocation(TargetLocation);
			TongSimCrowdFollowCamera::AttachObservationCameraActor(PC, NewTarget);

			PC->SetViewTargetWithBlend(
				ObservationCameraActor,
				bBlend ? TongSimCrowdFollowCamera::BlendTimeSeconds : 0.0f);

			if (UTongSimCameraControllerComponent* CameraController =
				PC->FindComponentByClass<UTongSimCameraControllerComponent>())
			{
				CameraController->InitializeForViewTarget(ObservationCameraActor);
			}
			ApplyObservationRenderBudget(NewTarget);
			return;
		}
	}

	PC->SetViewTargetWithBlend(NewTarget, bBlend ? TongSimCrowdFollowCamera::BlendTimeSeconds : 0.0f);

	if (UTongSimCameraControllerComponent* CameraController =
		PC->FindComponentByClass<UTongSimCameraControllerComponent>())
	{
		CameraController->InitializeForViewTarget(NewTarget);
	}
	ApplyObservationRenderBudget(NewTarget);
}

void UTongSimCrowdFollowCameraSubsystem::ShowCurrentObservedAgentMessage() const
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			TongSimCrowdFollowCamera::ScreenDebugMessageKey,
			4.0f,
			FColor::Green,
			GetCurrentObservedCrowdAgentSummary());
	}
}

UUserWidget* UTongSimCrowdFollowCameraSubsystem::GetOrCreateObservedAgentWidget()
{
	if (ObservedAgentWidget)
	{
		return ObservedAgentWidget;
	}

	APlayerController* PC = PlayerController.Get();
	if (!PC)
	{
		return nullptr;
	}

	TSubclassOf<UUserWidget> WidgetClass = TongSimCrowdFollowCamera::ResolveObservedAgentWidgetClass();
	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("Observed agent widget class WBP_NPC was not found under the expected UI paths."));
		return nullptr;
	}

	ObservedAgentWidget = CreateWidget<UUserWidget>(PC, WidgetClass);
	if (!ObservedAgentWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create observed agent widget from class '%s'."), *GetNameSafe(WidgetClass));
		return nullptr;
	}

	// Hide legacy message sections while retaining the other NPC controls.
	if (ObservedAgentWidget->WidgetTree)
	{
		ObservedAgentWidget->WidgetTree->ForEachWidget([](UWidget* Child)
		{
			if (UExpandableArea* Area = Cast<UExpandableArea>(Child))
			{
				UWidget* Body = Area->GetContentForSlot(TEXT("Body"));
				const auto ContainsMessageText = [](UWidget* Root, auto&& Self) -> bool
				{
					if (!Root) { return false; }
					if (Root->GetFName() == TEXT("TextBlock_3") || Root->GetFName() == TEXT("TextBlock_5"))
					{
						return true;
					}
					if (UPanelWidget* Panel = Cast<UPanelWidget>(Root))
					{
						for (UWidget* Descendant : Panel->GetAllChildren())
						{
							if (Self(Descendant, Self)) { return true; }
						}
					}
					return false;
				};
				if (ContainsMessageText(Body, ContainsMessageText))
				{
					Area->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
		});
	}
	ObservedAgentWidget->AddToPlayerScreen(1500);
	ObservedAgentWidget->SetVisibility(ESlateVisibility::Collapsed);
	return ObservedAgentWidget;
}

void UTongSimCrowdFollowCameraSubsystem::ShowObservedAgentWidget()
{
	if (UUserWidget* Widget = GetOrCreateObservedAgentWidget())
	{
		Widget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		Widget->InvalidateLayoutAndVolatility();
		RefreshObservedAgentWidgets();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ObservedAgentWidgetRefreshTimer, this,
			&UTongSimCrowdFollowCameraSubsystem::RefreshObservedAgentWidgets, 0.2f, true);
	}
}

void UTongSimCrowdFollowCameraSubsystem::HideObservedAgentWidget()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ObservedAgentWidgetRefreshTimer);
	}
	if (ObservedAgentWidget)
	{
		ObservedAgentWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UTongSimCrowdFollowCameraSubsystem::RefreshObservedAgentWidgets()
{
	ATongSimCrowdAgent* Agent = GetCurrentObservedCrowdAgent();
	UTongSimBlueprintFunctionLibrary::ApplyNPCLongTermGoalToWidget(
		ObservedAgentWidget, IsValid(Agent) ? Agent->LongTermGoal : FString());
}
