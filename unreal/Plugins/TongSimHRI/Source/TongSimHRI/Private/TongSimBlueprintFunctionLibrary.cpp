#include "TongSimBlueprintFunctionLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ExpandableArea.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TongSimAgentMovementComponent.h"
#include "TongSimCrowdAgent.h"
#include "TongSimCrowdFollowCameraSubsystem.h"
#include "TongSimResidentZoneSensorComponent.h"
#include "TongSimTimeManager.h"
#include "TongSimVenueManager.h"

namespace
{
	FString BuildResidentActionDisplayText(const ATongSimCrowdAgent* CrowdAgent)
	{
		if (!IsValid(CrowdAgent))
		{
			return TEXT("Unknown");
		}

		const UEnum* ActionStateEnum = StaticEnum<EResidentActionState>();
		const FString BaseActionText = ActionStateEnum
			? ActionStateEnum->GetNameStringByValue(static_cast<int64>(CrowdAgent->States.CurrentActionState))
			: TEXT("Unknown");

		ATongSimVenueAgent* CurrentVenue = UTongSimBlueprintFunctionLibrary::GetCurrentVenueForResident(CrowdAgent, CrowdAgent);
		if (!IsValid(CurrentVenue))
		{
			return BaseActionText;
		}

		const float RemainingActionHours = CurrentVenue->GetResidentActionRemainingSimHours(CrowdAgent);
		if (RemainingActionHours < 0.0f)
		{
			return BaseActionText;
		}

		return FString::Printf(TEXT("%s(%.1fh)"), *BaseActionText, FMath::Max(0.0f, RemainingActionHours));
	}
}

ATongSimTimeManager* UTongSimBlueprintFunctionLibrary::GetTongSimTimeManager(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	return Cast<ATongSimTimeManager>(UGameplayStatics::GetActorOfClass(World, ATongSimTimeManager::StaticClass()));
}

FSimDateTime UTongSimBlueprintFunctionLibrary::GetTongSimCurrentSimTime(const UObject* WorldContextObject)
{
	if (ATongSimTimeManager* TimeManager = GetTongSimTimeManager(WorldContextObject))
	{
		return TimeManager->GetSimTime();
	}

	return FSimDateTime();
}

float UTongSimBlueprintFunctionLibrary::GetTongSimTimeScale(const UObject* WorldContextObject)
{
	if (ATongSimTimeManager* TimeManager = GetTongSimTimeManager(WorldContextObject))
	{
		return TimeManager->TimeScale;
	}

	return 1.0f;
}

bool UTongSimBlueprintFunctionLibrary::SetTongSimTimeScale(const UObject* WorldContextObject, float NewTimeScale)
{
	if (ATongSimTimeManager* TimeManager = GetTongSimTimeManager(WorldContextObject))
	{
		TimeManager->SetTimeScale(NewTimeScale);
		return true;
	}

	return false;
}

FString UTongSimBlueprintFunctionLibrary::GetTongSimCurrentSimTimeString(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).ToString();
}

float UTongSimBlueprintFunctionLibrary::GetTongSimCurrentHourFloat(const UObject* WorldContextObject)
{
	const FSimDateTime SimTime = GetTongSimCurrentSimTime(WorldContextObject);
	return SimTime.Hour + SimTime.Minute / 60.0f + SimTime.Second / 3600.0f;
}

int32 UTongSimBlueprintFunctionLibrary::GetTongSimCurrentYear(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).Year;
}

int32 UTongSimBlueprintFunctionLibrary::GetTongSimCurrentMonth(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).Month;
}

int32 UTongSimBlueprintFunctionLibrary::GetTongSimCurrentDay(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).Day;
}

int32 UTongSimBlueprintFunctionLibrary::GetTongSimCurrentHour(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).Hour;
}

int32 UTongSimBlueprintFunctionLibrary::GetTongSimCurrentMinute(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).Minute;
}

int32 UTongSimBlueprintFunctionLibrary::GetTongSimCurrentSecond(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).Second;
}

ESimWeekDay UTongSimBlueprintFunctionLibrary::GetTongSimCurrentWeekDay(const UObject* WorldContextObject)
{
	return GetTongSimCurrentSimTime(WorldContextObject).WeekDay;
}

ATongSimVenueManager* UTongSimBlueprintFunctionLibrary::GetTongSimVenueManager(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	return Cast<ATongSimVenueManager>(UGameplayStatics::GetActorOfClass(World, ATongSimVenueManager::StaticClass()));
}

ATongSimVenueAgent* UTongSimBlueprintFunctionLibrary::GetCurrentVenueForResident(const UObject* WorldContextObject, const AActor* Resident)
{
	if (!WorldContextObject || !IsValid(Resident))
	{
		return nullptr;
	}

	if (ATongSimVenueManager* VenueManager = GetTongSimVenueManager(WorldContextObject))
	{
		return VenueManager->FindCurrentVenueForAgentWithoutRefresh(Resident);
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimVenueAgent::StaticClass(), FoundActors);

	ATongSimVenueAgent* BestVenue = nullptr;
	double BestDistanceSquared = TNumericLimits<double>::Max();
	for (AActor* Actor : FoundActors)
	{
		ATongSimVenueAgent* Venue = Cast<ATongSimVenueAgent>(Actor);
		if (!IsValid(Venue) || !IsValid(Venue->ServiceZone) || !Venue->ServiceZone->HasResident(const_cast<AActor*>(Resident)))
		{
			continue;
		}

		const double DistanceSquared = FVector::DistSquared(Venue->GetActorLocation(), Resident->GetActorLocation());
		if (DistanceSquared < BestDistanceSquared)
		{
			BestDistanceSquared = DistanceSquared;
			BestVenue = Venue;
		}
	}

	return BestVenue;
}

TArray<AActor*> UTongSimBlueprintFunctionLibrary::GetCurrentVenueInteractionObjectsForResident(
	const UObject* WorldContextObject,
	const AActor* Resident,
	EVenueResidentActionType ActionType,
	bool bOnlyAvailable)
{
	if (ATongSimVenueAgent* Venue = GetCurrentVenueForResident(WorldContextObject, Resident))
	{
		return Venue->GetInteractionObjectsForAction(ActionType, bOnlyAvailable);
	}

	return TArray<AActor*>();
}

TArray<AActor*> UTongSimBlueprintFunctionLibrary::GetAllCurrentVenueInteractionObjectsForResident(
	const UObject* WorldContextObject,
	const AActor* Resident,
	bool bOnlyAvailable)
{
	if (ATongSimVenueAgent* Venue = GetCurrentVenueForResident(WorldContextObject, Resident))
	{
		return Venue->GetAllConfiguredInteractionObjects(bOnlyAvailable);
	}

	return TArray<AActor*>();
}

int32 UTongSimBlueprintFunctionLibrary::PrepareNPCMessageTextControls(UUserWidget* Widget)
{
	if (!IsValid(Widget) || !Widget->WidgetTree)
	{
		return 0;
	}
	TArray<UExpandableArea*> Areas;
	Widget->WidgetTree->ForEachWidget([&Areas](UWidget* Child)
	{
		if (UExpandableArea* Area = Cast<UExpandableArea>(Child))
		{
			Areas.Add(Area);
		}
	});
	int32 Prepared = 0;
	for (UExpandableArea* Area : Areas)
	{
		UTextBlock* Block = Cast<UTextBlock>(Area->GetContentForSlot(TEXT("Body")));
		if (!Block || (Block->GetFName() != TEXT("TextBlock_3") && Block->GetFName() != TEXT("TextBlock_5")))
		{
			continue;
		}
		const UCanvasPanelSlot* AreaSlot = Cast<UCanvasPanelSlot>(Area->Slot);
		const float BodyHeight = AreaSlot ? FMath::Max(40.f, AreaSlot->GetSize().Y - 32.f) : 100.f;
		USizeBox* Body = Widget->WidgetTree->ConstructWidget<USizeBox>();
		Body->SetHeightOverride(BodyHeight);
		UScrollBox* Scroll = Widget->WidgetTree->ConstructWidget<UScrollBox>();
		Scroll->SetClipping(EWidgetClipping::ClipToBounds);
		Scroll->SetAlwaysShowScrollbar(true);
		Scroll->SetScrollbarPadding(FMargin(6.f, 0.f, 2.f, 0.f));
		Scroll->SetConsumeMouseWheel(EConsumeMouseWheel::Always);
		Body->AddChild(Scroll);
		UScrollBoxSlot* MessageSlot = Cast<UScrollBoxSlot>(Scroll->AddChild(Block));
		// Leave room for italic glyph overhang at the end of a wrapped line.
		MessageSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		MessageSlot->SetHorizontalAlignment(HAlign_Fill);
		Area->SetContentForSlot(TEXT("Body"), Body);
		++Prepared;
	}
	return Prepared;
}

bool UTongSimBlueprintFunctionLibrary::ApplyNPCMessageTextToWidget(
	UUserWidget* Widget, const FString& SendText, const FString& ReceiveText)
{
	if (!IsValid(Widget))
	{
		return false;
	}
	UTextBlock* SendBlock = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("TextBlock_3")));
	UTextBlock* ReceiveBlock = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("TextBlock_5")));
	const auto SetMessageText = [](UTextBlock* Block, const FString& Text)
	{
		if (Block)
		{
			Block->SetAutoWrapText(true);
			UScrollBox* Scroll = Cast<UScrollBox>(Block->GetParent());
			// Also cover scroll boxes configured directly in WBP_NPC.
			if (Scroll && Scroll->GetConsumeMouseWheel() != EConsumeMouseWheel::Always)
			{
				Scroll->SetConsumeMouseWheel(EConsumeMouseWheel::Always);
			}
			if (Block->GetText().ToString() != Text)
			{
				Block->SetText(FText::FromString(Text));
				if (Scroll)
				{
					Scroll->ScrollToStart();
				}
			}
		}
	};
	SetMessageText(SendBlock, SendText);
	SetMessageText(ReceiveBlock, ReceiveText);
	return SendBlock != nullptr && ReceiveBlock != nullptr;
}

bool UTongSimBlueprintFunctionLibrary::ApplyNPCLongTermGoalToWidget(UUserWidget* Widget, const FString& Goal)
{
	UTextBlock* GoalText = IsValid(Widget) ? Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("GoalContent"))) : nullptr;
	if (!GoalText)
	{
		return false;
	}
	if (GoalText->GetText().ToString() != Goal)
	{
		GoalText->SetAutoWrapText(true);
		GoalText->SetText(FText::FromString(Goal));
	}
	return true;
}

FTongSimNPCWidgetInfo UTongSimBlueprintFunctionLibrary::BuildNPCWidgetInfoFromCrowdAgent(const ATongSimCrowdAgent* CrowdAgent)
{
	FTongSimNPCWidgetInfo Result;
	if (!IsValid(CrowdAgent))
	{
		return Result;
	}

	Result.bIsValid = true;
	Result.AgentId = CrowdAgent->AgentId;
	Result.AgentName = CrowdAgent->Name.IsEmpty() ? CrowdAgent->GetName() : CrowdAgent->Name;
	Result.Job = CrowdAgent->Job;
	Result.EducationLevel = CrowdAgent->EducationLevel;
	Result.AbilityProfile = CrowdAgent->AbilityProfile;
	Result.MotivationProfile = CrowdAgent->MotivationProfile;
	Result.MBTI = CrowdAgent->MBTI;
	Result.LongTermGoal = CrowdAgent->LongTermGoal;
	Result.bHasHealth = true;
	Result.Health = CrowdAgent->States.Health.CurrentValue;
	Result.Energy = CrowdAgent->States.Energy.CurrentValue;
	Result.Mood = CrowdAgent->States.Mood.CurrentValue;
	Result.Wealth = CrowdAgent->States.Wealth.CurrentValue;
	Result.Reputation = CrowdAgent->ResidentReputation.Score;
	if (ATongSimVenueAgent* CurrentVenue = GetCurrentVenueForResident(CrowdAgent, CrowdAgent))
	{
		Result.Place = CurrentVenue->VenueName.IsEmpty() ? CurrentVenue->GetName() : CurrentVenue->VenueName;
	}
	else
	{
		Result.Place = TEXT("Outdoor");
	}
	Result.Think = CrowdAgent->CurrentThoughtText;
	Result.Send = CrowdAgent->CurrentSentMessageText;
	Result.Receive = CrowdAgent->CurrentReceivedMessageText;
	Result.Action = BuildResidentActionDisplayText(CrowdAgent);

	return Result;
}

FTongSimNPCWidgetInfo UTongSimBlueprintFunctionLibrary::GetCurrentObservedNPCWidgetInfo(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return FTongSimNPCWidgetInfo();
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
	if (!PlayerController)
	{
		return FTongSimNPCWidgetInfo();
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		return FTongSimNPCWidgetInfo();
	}

	if (UTongSimCrowdFollowCameraSubsystem* ObservationSubsystem =
		LocalPlayer->GetSubsystem<UTongSimCrowdFollowCameraSubsystem>())
	{
		return BuildNPCWidgetInfoFromCrowdAgent(ObservationSubsystem->GetCurrentObservedCrowdAgent());
	}

	return FTongSimNPCWidgetInfo();
}

void UTongSimBlueprintFunctionLibrary::SetTongSimAgentMovementComponentEnabled(
	UTongSimAgentMovementComponent* InMovementComponent,
	bool bEnabled)
{
	if (!IsValid(InMovementComponent))
	{
		return;
	}

	InMovementComponent->SetMovementEnabledAndResetState(bEnabled);
}
