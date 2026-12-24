#include "TongSimVenueAgent.h"

#include "Components/TextRenderComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "UObject/UnrealType.h"
#include "TongSimResidentZoneSensorComponent.h"
#include "TongSimResidentActorUtils.h"
#include "TongSimEconomySubsystem.h"
#include "TongSimTimeManager.h"
#include "TongSimCrowdAgent.h"
#include "TongSimVRCharacterAgent.h"
namespace
{
	constexpr float ConsumeActionTauSimSeconds = 600.0f;
	constexpr float VenueInfoTextBaseHeight = 120.0f;
	constexpr float VenueInfoTextWorldSize = 32.0f;
	constexpr float LegacyVenueInitialBalanceDefault = 1000.0f;
	constexpr float VenueBalanceWithoutExternalLLM = 100000000000.0f;
	constexpr float VenueEconomyAdjustmentFraction = 0.10f;

	// Forwards structured venue events to the economy subsystem for diagnostics and CSV accounting.
	void EmitVenueDebug(
		UWorld* World,
		const FString& Category,
		const FString& Message,
		const ATongSimVenueAgent* Venue = nullptr,
		const AActor* Resident = nullptr,
		const FString& TransactionType = TEXT(""),
		float Quantity = 0.0f,
		float Amount = 0.0f)
	{
		if (!World)
		{
			return;
		}

		if (UTongSimEconomySubsystem* EconomySubsystem = World->GetSubsystem<UTongSimEconomySubsystem>())
		{
			EconomySubsystem->AddDebugMessage(
				Category,
				Message,
				Venue ? Venue->VenueName : TEXT(""),
				TongSimResidentActorUtils::GetResidentName(Resident),
				Venue ? (Venue->VenueId != "" ? Venue->VenueId : FString::FromInt(Venue->GetUniqueID())) : "",
				TongSimResidentActorUtils::GetResidentId(Resident),
				TransactionType,
				Quantity,
				Amount);
		}
	}

	float GetHourOfDayFromSimTimestampSeconds(int64 SimTimestampSeconds)
	{
		const FDateTime DateTime = FDateTime::FromUnixTimestamp(SimTimestampSeconds);
		return DateTime.GetHour() + DateTime.GetMinute() / 60.0f + DateTime.GetSecond() / 3600.0f;
	}

	int64 ToSimTimestampSeconds(const FSimDateTime& SimTime)
	{
		return FDateTime(
			SimTime.Year,
			SimTime.Month,
			SimTime.Day,
			SimTime.Hour,
			SimTime.Minute,
			SimTime.Second).ToUnixTimestamp();
	}

	int64 BuildCurrentSimTimestampSeconds(UWorld* World)
	{
		if (!World)
		{
			return -1;
		}

		if (ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(UGameplayStatics::GetActorOfClass(World, ATongSimTimeManager::StaticClass())))
		{
			const FSimDateTime SimTime = TimeManager->GetSimTime();
			return FDateTime(SimTime.Year, SimTime.Month, SimTime.Day, SimTime.Hour, SimTime.Minute, SimTime.Second).ToUnixTimestamp();
		}

		return -1;
	}

	FString FormatVenueDisplayNumber(float Value)
	{
		return FMath::IsNearlyEqual(Value, FMath::RoundToFloat(Value))
			? LexToString(FMath::RoundToInt64(Value)) : FString::Printf(TEXT("%.2f"), Value);
	}

	void ConfigureVenueInfoTextRender(
		UTextRenderComponent* TextRender,
		const FVector& RelativeLocation,
		const FColor& TextColor,
		int32 TranslucentSortPriority)
	{
		if (!TextRender)
		{
			return;
		}

		TextRender->SetRelativeLocation(RelativeLocation);
		TextRender->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
		TextRender->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextBottom);
		TextRender->SetTextRenderColor(TextColor);
		TextRender->SetWorldSize(VenueInfoTextWorldSize);
		TextRender->SetVisibility(true);
		TextRender->SetTranslucentSortPriority(TranslucentSortPriority);
	}

	FString BuildResidentActionGuideText(
		const TArray<FVenueResidentActionOption>& Actions,
		bool bHasOpenEmploymentDemand,
		int32 AvailableHiringSlotCount,
		float MaxConsumeQuantityPerAction)
	{
		if (Actions.Num() <= 0)
		{
			return FString::Printf(
				TEXT("Observable actions include purchasing goods/services, up to %s units per request, with a fixed wait of 600 seconds before economy subsystem settlement; Workers may apply for a job if vacancies remain; you may also rest or wait without taking further action. If you decide not to interact with this venue, choose Move and call the external movement tool to go elsewhere. Hiring=%s, vacancies=%d."),
				*FormatVenueDisplayNumber(MaxConsumeQuantityPerAction),
				bHasOpenEmploymentDemand ? TEXT("Open") : TEXT("Closed"),
				AvailableHiringSlotCount);
		}

		TArray<FString> ActionSummaries;
		ActionSummaries.Reserve(Actions.Num());
		for (const FVenueResidentActionOption& Action : Actions)
		{
			ActionSummaries.Add(FString::Printf(
				TEXT("%s[%s]: %s"),
				*Action.Label,
				Action.bAvailable ? TEXT("Available") : TEXT("Currently unavailable"),
				*Action.Description));
		}

		return FString::Printf(
			TEXT("Based on your current state at this venue, choose one available action: %s."),
			*FString::Join(ActionSummaries, TEXT("; ")));
	}

	FString GetResidentActionTypeText(EVenueResidentActionType ActionType)
	{
		switch (ActionType)
		{
		case EVenueResidentActionType::Idle:
			return TEXT("Idle");
		case EVenueResidentActionType::Consume:
			return TEXT("Consume");
		case EVenueResidentActionType::Work:
			return TEXT("Work");
		case EVenueResidentActionType::Rest:
			return TEXT("Rest");
		case EVenueResidentActionType::Move:
			return TEXT("Move");
		default:
			return TEXT("Idle");
		}
	}

	FString GetResidentActionStateText(EResidentActionState ActionState)
	{
		switch (ActionState)
		{
		case EResidentActionState::Moving:
			return TEXT("Moving");
		case EResidentActionState::Idle:
			return TEXT("Idle");
		case EResidentActionState::Consume:
			return TEXT("Consume");
		case EResidentActionState::Work:
			return TEXT("Work");
		case EResidentActionState::Rest:
			return TEXT("Rest");
		default:
			return TEXT("Unknown");
		}
	}

	EResidentActionState ToResidentActionState(EVenueResidentActionType ActionType)
	{
		switch (ActionType)
		{
		case EVenueResidentActionType::Consume:
			return EResidentActionState::Consume;
		case EVenueResidentActionType::Work:
			return EResidentActionState::Work;
		case EVenueResidentActionType::Rest:
			return EResidentActionState::Rest;
		case EVenueResidentActionType::Move:
		case EVenueResidentActionType::Idle:
		default:
			return EResidentActionState::Idle;
		}
	}

	bool IsResidentIdleForVenueInteraction(const AActor* Resident)
	{
		return IsValid(Resident) && TongSimResidentActorUtils::GetResidentActionState(Resident) == EResidentActionState::Idle;
	}

	FString BuildResidentActionListText(const TArray<FVenueResidentActionOption>& Actions)
	{
		if (Actions.Num() <= 0)
		{
			return TEXT("No personalized action list is currently available.");
		}

		TArray<FString> ActionLines;
		ActionLines.Reserve(Actions.Num());
		for (const FVenueResidentActionOption& Action : Actions)
		{
			ActionLines.Add(FString::Printf(
				TEXT("- Action label: %s\n")
				TEXT("  Action type: %s\n")
				TEXT("  Currently available: %s\n")
				TEXT("  Description: %s"),
				*Action.Label,
				*GetResidentActionTypeText(Action.ActionType),
				Action.bAvailable ? TEXT("Yes") : TEXT("No"),
				*Action.Description));
		}

		return FString::Join(ActionLines, TEXT("\n\n"));
	}

	FString GetVenueServiceTypeDisplayName(EVenueServiceType ServiceType)
	{
		if (const UEnum* ServiceTypeEnum = StaticEnum<EVenueServiceType>())
		{
			return ServiceTypeEnum->GetDisplayNameTextByValue(static_cast<int64>(ServiceType)).ToString();
		}

		return TEXT("Unknown");
	}

	FString BuildResidentIdListText(const TArray<FVenueResidentSnapshot>& Residents)
	{
		TArray<FString> ResidentIds;
		ResidentIds.Reserve(Residents.Num());
		for (const FVenueResidentSnapshot& Resident : Residents)
		{
			ResidentIds.Add(FString::FromInt(Resident.AgentId));
		}

		return FString::Printf(TEXT("[%s]"), *FString::Join(ResidentIds, TEXT(",")));
	}

	bool IsResidentStateDeltaEmpty(const FResidentStateDelta& Delta)
	{
		return Delta.WealthDelta == 0.0f &&
			Delta.EnergyDelta == 0.0f &&
			Delta.MoodDelta == 0.0f &&
			Delta.ReputationDelta == 0.0f &&
			Delta.HealthDelta == 0.0f &&
			Delta.IncomeDelta == 0.0f &&
			Delta.ExpenseDelta == 0.0f &&
			Delta.EnergyCostDelta == 0.0f &&
			Delta.MoodCostDelta == 0.0f &&
			Delta.HealthCostDelta == 0.0f &&
			Delta.EnergyGainDelta == 0.0f &&
			Delta.MoodGainDelta == 0.0f;
	}

	void AddResidentStateDelta(FResidentStateDelta& Target, const FResidentStateDelta& Delta)
	{
		Target.WealthDelta += Delta.WealthDelta;
		Target.EnergyDelta += Delta.EnergyDelta;
		Target.MoodDelta += Delta.MoodDelta;
		Target.ReputationDelta += Delta.ReputationDelta;
		Target.HealthDelta += Delta.HealthDelta;
		Target.IncomeDelta += Delta.IncomeDelta;
		Target.ExpenseDelta += Delta.ExpenseDelta;
		Target.EnergyCostDelta += Delta.EnergyCostDelta;
		Target.MoodCostDelta += Delta.MoodCostDelta;
		Target.HealthCostDelta += Delta.HealthCostDelta;
		Target.EnergyGainDelta += Delta.EnergyGainDelta;
		Target.MoodGainDelta += Delta.MoodGainDelta;
	}

	FString BuildSnapshotActionDescription(
		const FVenueAgentGrpcSnapshot& Snapshot,
		EVenueResidentActionType ActionType,
		float MaxConsumeQuantityPerAction)
	{
		switch (ActionType)
		{
		case EVenueResidentActionType::Consume:
			return FString::Printf(
				TEXT("A. Consumption settings: each unit grants %s energy, %s mood, and %s health. Up to %s units per purchase"),
				*FormatVenueDisplayNumber(Snapshot.EnergyGainPerUnit),
				*FormatVenueDisplayNumber(Snapshot.MoodGainPerUnit),
				*FormatVenueDisplayNumber(Snapshot.HealthGainPerUnit),
				*FormatVenueDisplayNumber(MaxConsumeQuantityPerAction));

		case EVenueResidentActionType::Work:
			return FString::Printf(
				TEXT("B. Work settings: earn %s wealth per hour and consume an additional %s energy and %s mood per hour"),
				*FormatVenueDisplayNumber(Snapshot.CurrentWage),
				*FormatVenueDisplayNumber(Snapshot.WorkEnergyCostPerSettlement),
				*FormatVenueDisplayNumber(Snapshot.WorkMoodCostPerSettlement));

		case EVenueResidentActionType::Rest:
			return FString::Printf(
				TEXT("C. Rest settings: gain %s energy, %s mood, and %s health per hour, and spend an additional %s wealth per hour"),
				*FormatVenueDisplayNumber(Snapshot.RestEnergyGain),
				*FormatVenueDisplayNumber(Snapshot.RestMoodGain),
				*FormatVenueDisplayNumber(Snapshot.RestHealthGain),
				*FormatVenueDisplayNumber(Snapshot.RestMoneyCostPerSettlement));

		default:
			return FString();
		}
	}
}

ATongSimVenueAgent::ATongSimVenueAgent()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	ServiceZone = CreateDefaultSubobject<UTongSimResidentZoneSensorComponent>(TEXT("ServiceZone"));
	RootComponent = ServiceZone;

	InfoTextRender = CreateDefaultSubobject<UTextRenderComponent>(TEXT("InfoTextRender"));
	InfoTextRender->SetupAttachment(RootComponent);
	ConfigureVenueInfoTextRender(
		InfoTextRender,
		FVector(0.0f, 0.0f, VenueInfoTextBaseHeight),
		FColor::White,
		1);

	EligibleCustomerTypes = {
		ECharacterType::Worker,
		ECharacterType::Child,
		ECharacterType::Elderly
	};

	ApplyDefaultCustomerBenefitPerUnitForServiceType();
}

void ATongSimVenueAgent::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RuntimeState.CurrentEmployees = 0;
	ApplySuggestedInitialBalanceIfUsingLegacyDefault();
	ApplyFixedBalanceIfWithoutExternalLLM();
	UpdateInfoText();
}

#if WITH_EDITOR
void ATongSimVenueAgent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVenueAgent, ServiceType))
	{
		ApplyDefaultCustomerBenefitPerUnitForServiceType();
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVenueAgent, EconomyParams))
	{
		ApplySuggestedInitialBalanceIfUsingLegacyDefault();
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVenueAgent, EconomyParams) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVenueAgent, bUseExternalLLMDecisionControl))
	{
		ApplyFixedBalanceIfWithoutExternalLLM();
	}
}
#endif

void ATongSimVenueAgent::BeginPlay()
{
	Super::BeginPlay();
	// Serialized HRI4 sublevels may predate the CramSchool -> VocationalSchool rename.
	if (VenueId == TEXT("Cram School") && (ServiceType == EVenueServiceType::VocationalSchool ||
		static_cast<int64>(ServiceType) == StaticEnum<EVenueServiceType>()->GetMaxEnumValue()))
	{
		VenueId = TEXT("Vocational School");
		VenueName = VenueId;
		ServiceType = EVenueServiceType::VocationalSchool;
	}
	InitializeMarketProfile();
	SetReplicateMovement(false);
	RuntimeState.CurrentEmployees = 0;
	ApplyFixedBalanceIfWithoutExternalLLM();

	ServiceZone->OnResidentEnteredZone.AddDynamic(this, &ATongSimVenueAgent::HandleResidentEntered);
	ServiceZone->OnResidentExitedZone.AddDynamic(this, &ATongSimVenueAgent::HandleResidentExited);
	ServiceZone->RefreshResidentsFromCurrentOverlaps();

	if (UTongSimEconomySubsystem* EconomySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr)
	{
		EconomySubsystem->RegisterVenue(this);
	}

	TimeManagerCache = Cast<ATongSimTimeManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ATongSimTimeManager::StaticClass()));
	if (TimeManagerCache.IsValid())
	{
		LastObservedManualTimeSetSerial = TimeManagerCache->GetManualTimeSetSerial();
		TimeManagerCache->OnSimTimeUpdated.AddDynamic(this, &ATongSimVenueAgent::HandleSimTimeUpdated);
	}
}

void ATongSimVenueAgent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TimeManagerCache.IsValid())
	{
		TimeManagerCache->OnSimTimeUpdated.RemoveDynamic(this, &ATongSimVenueAgent::HandleSimTimeUpdated);
		TimeManagerCache.Reset();
	}
	LastObservedManualTimeSetSerial = 0;

	if (UTongSimEconomySubsystem* EconomySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr)
	{
		EconomySubsystem->UnregisterVenue(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ATongSimVenueAgent::ApplyVenueDecision(const FVenueDecision& Decision)
{
	FVenueDecision EffectiveDecision = Decision;
	if (Decision.TargetEmployeeCount >= 0)
	{
		SetEmployeeCount(Decision.TargetEmployeeCount);
	}
	else
	{
		EffectiveDecision.TargetEmployeeCount = RuntimeState.MaxEmployees;
	}

	SetWage(Decision.TargetWage);
	SetPrice(Decision.TargetPrice);
	if (MarketProfile.IsSet())
	{
		EffectiveDecision.TargetPrice = RuntimeState.Price;
		EffectiveDecision.TargetWage = RuntimeState.Wage;
	}
	LastAppliedDecision = EffectiveDecision;

}

void ATongSimVenueAgent::SetEmployeeCount(int32 NewEmployeeCount)
{
	RuntimeState.MaxEmployees = FMath::Clamp(NewEmployeeCount, 0, 10);
}

float ATongSimVenueAgent::GetEffectiveBalance() const
{
	return UsesFiniteBalance() ? RuntimeState.Balance : VenueBalanceWithoutExternalLLM;
}

void ATongSimVenueAgent::InitializeMarketProfile()
{
	if (MarketProfile.IsSet() || !HasAuthority() || !GetWorld())
		return;
	auto* Economy = GetWorld()->GetSubsystem<UTongSimEconomySubsystem>();
	if (!Economy)
		return;
	const auto& Snapshot = Economy->GetMarketSnapshot();
	const auto* Profile = Snapshot.Venues.Find(ServiceType);
	if (!Profile)
		return;
	MarketSnapshotId = Snapshot.Id;
	MarketProfile = *Profile;
	EconomyParams.C1 = Profile->UnitCost;
	SetPrice(Profile->Price);
	SetWage(Profile->ReferenceWage);
	RuntimeState.Balance = EconomyParams.ComputeSuggestedInitialBalanceForThreeDays() +
		24.0f * Profile->ReferenceWage;
	LastAppliedDecision.TargetPrice = RuntimeState.Price;
	LastAppliedDecision.TargetWage = RuntimeState.Wage;
	Economy->AddDebugMessage(TEXT("Market"), MarketSnapshotId + TEXT(" ") + Profile->Product,
		VenueName, TEXT(""), GetVenueIdentifier(), -1, TEXT("MarketBaseline"), 1, RuntimeState.Price);
	UE_LOG(LogTemp, Display, TEXT("Market %s applied to %s: %s, price %.2f, reference wage %.2f"),
		*MarketSnapshotId, *GetVenueIdentifier(), *Profile->Product, RuntimeState.Price, RuntimeState.Wage);
}

FVenueDecision ATongSimVenueAgent::GetOperatingRule(int64 SimSeconds)
{
	FVenueDecision Rule = BuildVenueDecision(SimSeconds);
	if (MarketProfile.IsSet())
	{
		const float Shortage = FMath::Clamp(1.0f - RuntimeState.Inventory / MarketProfile->TargetStock, -1.0f, 1.0f);
		const float Vacancies = RuntimeState.MaxEmployees > 0
			? static_cast<float>(GetAvailableHiringSlotCount()) / RuntimeState.MaxEmployees : 0.0f;
		Rule.TargetPrice = FMath::Max(GetMinimumPriceForCurrentBalance(),
			FMath::RoundToFloat(MarketProfile->Price * (1.0f + 0.10f * Shortage) * 100.0f) / 100.0f);
		Rule.TargetWage = FMath::RoundToFloat(MarketProfile->ReferenceWage * (1.0f + 0.10f * Vacancies) * 100.0f) / 100.0f;
	}
	return Rule;
}

void ATongSimVenueAgent::SetWage(float NewWage)
{
	if (MarketProfile.IsSet())
	{
		if (!FMath::IsFinite(NewWage)) return;
		NewWage = FMath::RoundToFloat(FMath::Clamp(NewWage,
			MarketProfile->ReferenceWage * 0.90f, MarketProfile->ReferenceWage * 1.21f) * 100.0f) / 100.0f;
	}
	RuntimeState.Wage = FMath::Max(0.0f, NewWage);
}

void ATongSimVenueAgent::SetPrice(float NewPrice)
{
	if (MarketProfile.IsSet())
	{
		if (!FMath::IsFinite(NewPrice)) return;
		const float Floor = GetMinimumPriceForCurrentBalance();
		NewPrice = FMath::RoundToFloat(FMath::Clamp(NewPrice,
			FMath::Max(Floor, MarketProfile->Price * 0.81f),
			FMath::Max(Floor * 1.10f, MarketProfile->Price * 1.21f)) * 100.0f) / 100.0f;
	}
	RuntimeState.Price = FMath::Max(0.0f, NewPrice);
}

bool ATongSimVenueAgent::HasActivePromotion(int64 SimTimestampSeconds) const
{
	return !ActivePromotionId.IsEmpty() && SimTimestampSeconds >= PromotionStartsAt &&
		SimTimestampSeconds < PromotionExpiresAt;
}

float ATongSimVenueAgent::GetEffectivePrice() const
{
	if (!ActivePromotionId.IsEmpty() && TimeManagerCache.IsValid() &&
		HasActivePromotion(ToSimTimestampSeconds(TimeManagerCache->GetSimTime())))
	{
		const float Discounted = RuntimeState.Price * (1.0f - ActiveDiscountFraction);
		return MarketProfile.IsSet() ? FMath::RoundToFloat(Discounted * 100.0f) / 100.0f : Discounted;
	}
	return RuntimeState.Price;
}

bool ATongSimVenueAgent::StartPromotion(const FString& EventId, float DiscountFraction, int64 StartsAt, int64 ExpiresAt, float& OutPrice)
{
	if (!HasAuthority() || EventId.IsEmpty() || !FMath::IsFinite(DiscountFraction) ||
		DiscountFraction <= 0.0f || DiscountFraction >= 1.0f || !TimeManagerCache.IsValid())
	{
		return false;
	}
	const int64 Now = ToSimTimestampSeconds(TimeManagerCache->GetSimTime());
	if (Now < StartsAt || Now >= ExpiresAt)
	{
		return false;
	}
	if (HasActivePromotion(Now))
	{
		if (ActivePromotionId != EventId || PromotionStartsAt != StartsAt || PromotionExpiresAt != ExpiresAt ||
			!FMath::IsNearlyEqual(ActiveDiscountFraction, DiscountFraction))
		{
			return false;
		}
		OutPrice = GetEffectivePrice();
		return true;
	}
	if (!bAllowConsumeAction || RuntimeState.Price <= 0.0f || !ServiceZone ||
		!ServiceZone->IsZoneActiveAtTime(TimeManagerCache->GetFloatSimTime()))
	{
		return false;
	}
	ActivePromotionId = EventId;
	ActiveDiscountFraction = DiscountFraction;
	PromotionStartsAt = StartsAt;
	PromotionExpiresAt = ExpiresAt;
	OutPrice = GetEffectivePrice();
	UpdateInfoText();
	return true;
}

void ATongSimVenueAgent::ApplyExternalLLMDecision(const FVenueDecision& Decision, const FString& Reason)
{
	bUseExternalLLMDecisionControl = true;
	LastDecisionReason = Reason;
	ApplyVenueDecision(Decision);
	UpdateInfoText();
}

FVenueEconomyDecisionContext ATongSimVenueAgent::GetEconomyDecisionContext()
{
	const int64 Now = TimeManagerCache.IsValid() ? ToSimTimestampSeconds(TimeManagerCache->GetSimTime()) : 0;
	const FVenueDecision Rule = GetOperatingRule(Now);
	FVenueEconomyDecisionContext Context;
	Context.BasePrice = RuntimeState.Price;
	Context.EffectivePrice = GetEffectivePrice();
	Context.Wage = RuntimeState.Wage;
	Context.bBalanceIsFixed = !UsesFiniteBalance() || (!MarketProfile.IsSet() && RuntimeState.Balance == VenueBalanceWithoutExternalLLM);
	Context.OperatingBalance = Context.bBalanceIsFixed
		? EconomyParams.ComputeSuggestedInitialBalanceForThreeDays() : RuntimeState.Balance;
	Context.Inventory = RuntimeState.Inventory;
	Context.LastDemand = RuntimeState.Demand;
	Context.LastSales = RuntimeState.Sales;
	Context.LastCost = RuntimeState.Cost;
	Context.UnitProductionCost = EconomyParams.C1;
	Context.HourlyOperatingCost = GetHourlyOperatingCost();
	Context.EmployeeCount = GetCurrentEmployeeCount();
	Context.EmployeeLimit = RuntimeState.MaxEmployees;
	const float MinimumRulePrice = GetMinimumPriceForCurrentBalance();
	Context.RulePrice = FMath::Max(MinimumRulePrice, Rule.TargetPrice);
	Context.RuleWage = FMath::Max(0.0f, Rule.TargetWage);
	Context.MinPrice = FMath::Max(MinimumRulePrice, Context.RulePrice * (1.0f - VenueEconomyAdjustmentFraction));
	Context.MaxPrice = Context.RulePrice * (1.0f + VenueEconomyAdjustmentFraction);
	Context.MinWage = Context.RuleWage * (1.0f - VenueEconomyAdjustmentFraction);
	Context.MaxWage = Context.RuleWage * (1.0f + VenueEconomyAdjustmentFraction);
	return Context;
}

bool ATongSimVenueAgent::ApplyVenueEconomyDecision(const FVenueDecision& Decision, const FString& Reason,
	float ExpectedBasePrice, float ExpectedWage, bool bExpectedFixedBalance, FString& OutMessage)
{
	if (!HasAuthority() || Decision.TargetEmployeeCount != -1 ||
		!FMath::IsFinite(Decision.TargetPrice) || !FMath::IsFinite(Decision.TargetWage))
	{
		OutMessage = TEXT("Invalid venue price/wage decision.");
		return false;
	}
	const FVenueEconomyDecisionContext Context = GetEconomyDecisionContext();
	if (ExpectedBasePrice != Context.BasePrice || ExpectedWage != Context.Wage || bExpectedFixedBalance != Context.bBalanceIsFixed)
	{
		OutMessage = TEXT("Venue price, wage, or balance mode changed after the snapshot.");
		return false;
	}
	if (!FMath::IsFinite(Context.OperatingBalance) ||
		!FMath::IsWithinInclusive(Decision.TargetPrice, Context.MinPrice, Context.MaxPrice) ||
		!FMath::IsWithinInclusive(Decision.TargetWage, Context.MinWage, Context.MaxWage))
	{
		OutMessage = TEXT("Decision falls outside the current venue economy rules.");
		return false;
	}
	if (Context.bBalanceIsFixed)
	{
		RuntimeState.Balance = Context.OperatingBalance;
	}
	ApplyExternalLLMDecision(Decision, Reason);
	OutMessage = TEXT("Venue economy decision applied.");
	return true;
}

void ATongSimVenueAgent::UpdateVenueDecision_Implementation(const FVenueDecision& Decision, const FString& Reason)
{
	ApplyExternalLLMDecision(Decision, Reason);
}

FVenueAgentGrpcSnapshot ATongSimVenueAgent::GetVenueSnapshot(int32 MaxBulletinMessages) const
{
	return GetVenueSnapshot(nullptr);
}

FString ATongSimVenueAgent::BuildExternalLLMDecisionPrompt(int32 MaxBulletinMessages) const
{
	const FVenueAgentGrpcSnapshot Snapshot = GetVenueSnapshot(nullptr);

	FString SimTimeText = TEXT("Unknown");
	if (ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ATongSimTimeManager::StaticClass())))
	{
		SimTimeText = TimeManager->GetSimTime().ToString();
	}

	const FString LastDecisionSummary = FString::Printf(
		TEXT("Last decision: TargetEmployeeCount=%d, TargetWage=%.2f, TargetPrice=%.2f, Bulletin=%s"),
		LastAppliedDecision.TargetEmployeeCount,
		LastAppliedDecision.TargetWage,
		LastAppliedDecision.TargetPrice,
		LastAppliedDecision.BulletinContent.IsEmpty() ? TEXT("<none>") : *LastAppliedDecision.BulletinContent);

	const FString LastReasonSummary = LastDecisionReason.IsEmpty()
		? TEXT("<none>")
		: LastDecisionReason;

	return FString::Printf(
		TEXT("[Venue LLM Decision Prompt]\n")
		TEXT("Current time: %s\n")
		TEXT("Venue ID: %s\n")
		TEXT("Venue name: %s\n")
		TEXT("Current decision mode: %s\n")
		TEXT("Internal operating state:\n")
		TEXT("- Current balance: %.2f\n")
		TEXT("- Current inventory: %.2f\n")
		TEXT("- Current total sales: %.2f\n")
		TEXT("- Current cost: %.2f\n")
		TEXT("- Current unit price: %.2f\n")
		TEXT("- Current wage: %.2f\n")
		TEXT("- Current employees: %d/%d\n")
		TEXT("- Hiring open: %s\n")
		TEXT("- Queued demand entries: %d\n")
		TEXT("Most recently applied decision:\n")
		TEXT("- %s\n")
		TEXT("- Decision reason: %s\n")
		TEXT("Publicly observable state:\n")
		TEXT("%s\n"),
		*SimTimeText,
		*Snapshot.VenueId,
		*Snapshot.VenueName,
		bUseExternalLLMDecisionControl ? TEXT("External LLM") : TEXT("Local Rule"),
		GetEffectiveBalance(),
		RuntimeState.Inventory,
		RuntimeState.Sales,
		RuntimeState.Cost,
		RuntimeState.Price,
		RuntimeState.Wage,
		GetCurrentEmployeeCount(),
		RuntimeState.MaxEmployees,
		Snapshot.bHasOpenEmploymentDemand ? TEXT("Yes") : TEXT("No"),
		Snapshot.VisibleQueueLength,
		*LastDecisionSummary,
		*LastReasonSummary,
		*Snapshot.VenueStateDescription);
}

// Resident snapshots expose observable state, excluding internal balances, full ledgers, and private decisions.
bool ATongSimVenueAgent::AdmitEmergencyPatient(ATongSimCrowdAgent* Patient, ATongSimCrowdAgent* Companion)
{
	// Public emergency care operates outside retail hours, with no charge to either resident.
	const FVector Center = ServiceZone->GetComponentLocation();
	const FTransform ZoneTransform = ServiceZone->GetComponentTransform();
	const FBox ZoneBounds = FBox::BuildAABB(FVector::ZeroVector, ServiceZone->GetUnscaledBoxExtent());
	const auto InsideZone = [&](const FVector& P)
	{
		return ZoneBounds.IsInsideOrOn(ZoneTransform.InverseTransformPosition(P));
	};

	UWorld* World = GetWorld();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const ANavigationData* NavData = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
	TArray<FVector, TInlineAllocator<4>> Outside;
	if (NavData)
	{
		// Sample street-level navigation just outside the four faces of the (possibly rotated) zone.
		const FVector Extent = ServiceZone->GetScaledBoxExtent();
		for (const FVector& Offset : {FVector(0, Extent.Y + 120, 0), FVector(0, -Extent.Y - 120, 0),
			FVector(Extent.X + 120, 0, 0), FVector(-Extent.X - 120, 0, 0)})
		{
			FNavLocation Street;
			if (Nav->ProjectPointToNavigation(Center + ZoneTransform.TransformVectorNoScale(Offset),
				Street, FVector(100, 100, 150), NavData) && !InsideZone(Street.Location))
			{
				Outside.Add(Street.Location);
			}
		}
	}
	const auto FindStandingSpot = [&](ATongSimCrowdAgent* Resident, FVector Feet, FVector& OutLocation)
	{
		// Project only locally. A wide search can snap a bedside across a wall or onto another storey.
		if (NavData)
		{
			FNavLocation Projected;
			if (!Nav->ProjectPointToNavigation(Feet, Projected, FVector(35, 35, 100)) ||
				FVector::DistSquared2D(Feet, Projected.Location) > FMath::Square(35.0)) return false;
			Feet = Projected.Location;
			// A valid polygon can still be on a disconnected ward. Partial paths do not prove egress.
			const bool bCanExit = Outside.ContainsByPredicate([&](const FVector& Street)
			{
				FPathFindingQuery Path(this, *NavData, Feet, Street);
				Path.SetAllowPartialPaths(false);
				return Nav->TestPathSync(Path);
			});
			if (!bCanExit) return false;
		}

		const FCollisionQueryParams Query(SCENE_QUERY_STAT(ResidentCarePlacement), false, Resident);
		FHitResult Floor;
		const FVector Probe(0, 0, 45);
		if (!World->LineTraceSingleByChannel(Floor, Feet + Probe, Feet - Probe, ECC_Pawn, Query) ||
			Floor.bStartPenetrating || Floor.ImpactNormal.Z < 0.7 || !InsideZone(Floor.ImpactPoint)) return false;

		// BP_NPC has a capsule root. Native residents use a scene root at their feet.
		const auto* Capsule = Cast<UCapsuleComponent>(Resident->GetRootComponent());
		const float Radius = Capsule ? Capsule->GetScaledCapsuleRadius() : Resident->Radius * 100.f;
		const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
		const FVector Base = Floor.ImpactPoint + FVector(0, 0, 1);
		const FVector BodyCenter = Base + FVector(0, 0, HalfHeight);
		if (World->OverlapBlockingTestByChannel(BodyCenter, FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeCapsule(Radius + 2.f, HalfHeight), Query)) return false;
		OutLocation = Capsule ? BodyCenter : Base;
		return true;
	};

	TSet<const AActor*> OccupiedBeds;
	for (TActorIterator<ATongSimCrowdAgent> Resident(World); Resident; ++Resident)
	{
		if (const AActor* Bed = Resident->GetOccupiedCareBed()) OccupiedBeds.Add(Bed);
	}
	TArray<UStaticMeshComponent*> Beds;
	static const FName SickbedMesh(TEXT("SM_Dispensary_Sickbed"));
	for (TActorIterator<AStaticMeshActor> Actor(World); Actor; ++Actor)
	{
		if (Actor->GetLevel() != GetLevel() || OccupiedBeds.Contains(*Actor) ||
			InteractionObjectOccupants.FindRef(*Actor).IsValid()) continue;
		UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
		const UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
		if (Mesh && Mesh->GetFName() == SickbedMesh && InsideZone(Component->GetComponentLocation()))
		{
			Beds.Add(Component);
		}
	}
	// A bed directly above the occupied bed can be closer in 3D than the next bed down the ward.
	Beds.Sort([&](const UStaticMeshComponent& A, const UStaticMeshComponent& B)
	{
		const FVector PA = A.GetComponentLocation(), PB = B.GetComponentLocation();
		const bool bEntryA = FMath::Abs(PA.Z - Center.Z) <= 120.0;
		const bool bEntryB = FMath::Abs(PB.Z - Center.Z) <= 120.0;
		return bEntryA != bEntryB ? bEntryA : FVector::DistSquared(Center, PA) < FVector::DistSquared(Center, PB);
	});

	FVector PatientLocation, CompanionLocation;
	const auto TryPlace = [&](const FVector& Seed, const FVector& Along)
	{
		if (!FindStandingSpot(Patient, Seed, PatientLocation)) return false;
		if (Companion)
		{
			if (!FindStandingSpot(Companion, Seed - Along * 85.0, CompanionLocation) &&
				!FindStandingSpot(Companion, Seed + Along * 85.0, CompanionLocation)) return false;
			if (FVector::DistSquared2D(PatientLocation, CompanionLocation) < FMath::Square(60.0)) return false;
		}
		Patient->TransportForCare(PatientLocation);
		if (Companion) Companion->TransportForCare(CompanionLocation);
		return true;
	};

	bool bPlaced = false;
	for (UStaticMeshComponent* Bed : Beds)
	{
		const FBox BedBounds = Bed->GetStaticMesh()->GetBoundingBox();
		const FTransform BedTransform = Bed->GetComponentTransform();
		const FVector BedCenter = BedBounds.GetCenter();
		const FVector BedFloor = BedTransform.TransformPosition(FVector(BedCenter.X, BedCenter.Y, BedBounds.Min.Z));
		const FVector HeadDirection = BedTransform.GetUnitAxis(EAxis::Y);
		const FVector BedSide = BedTransform.GetUnitAxis(EAxis::X);
		const double HalfWidth = BedBounds.GetExtent().X * FMath::Abs(BedTransform.GetScale3D().X);
		const double SideSign = FVector::DotProduct(BedSide, Center - BedFloor) >= 0.0 ? 1.0 : -1.0;
		const FVector SideOffset = BedSide * (SideSign * (HalfWidth + 55.0));
		if (!TryPlace(BedFloor + SideOffset, HeadDirection) && !TryPlace(BedFloor - SideOffset, HeadDirection)) continue;

		FVector Mattress = BedTransform.TransformPosition(FVector(BedCenter.X, BedCenter.Y, BedBounds.Max.Z));
		FHitResult Surface;
		FCollisionQueryParams MattressQuery(SCENE_QUERY_STAT(ResidentBedSurface), true);
		if (Bed->LineTraceComponent(Surface, Mattress + FVector(0, 0, 10), BedFloor, MattressQuery))
		{
			Mattress = Surface.ImpactPoint;
		}
		Patient->RestOnCareBed(Bed->GetOwner(), Mattress, HeadDirection);
		bPlaced = true;
		break;
	}
	if (!bPlaced && !TryPlace(Center, FVector::ForwardVector)) return false;

	EmitVenueDebug(World, TEXT("HealthAdmission"), TEXT("Emergency care admission. Fee 0."),
		this, Patient, TEXT("HealthCare"));
	return true;
}

FVenueAgentGrpcSnapshot ATongSimVenueAgent::GetPublicServiceSnapshot() const
{
	FVenueAgentGrpcSnapshot Snapshot;
	Snapshot.VenueId = GetVenueIdentifier();
	Snapshot.VenueName = VenueName;//VenueName;
	Snapshot.ProductName = GetConsumableDisplayName();
	Snapshot.OpeningHourText = OpeningHourText;
	Snapshot.bIsOpen =
		ServiceZone &&
		TimeManagerCache.IsValid() &&
		ServiceZone->IsZoneActiveAtTime(TimeManagerCache->GetFloatSimTime());
	Snapshot.ServiceType = ServiceType;
	Snapshot.CurrentPrice = GetEffectivePrice();
	const FResidentStateDelta BenefitDelta = BuildCustomerBenefitDelta();
	Snapshot.EnergyGainPerUnit = BenefitDelta.EnergyGainDelta + BenefitDelta.EnergyDelta - BenefitDelta.EnergyCostDelta;
	Snapshot.MoodGainPerUnit = BenefitDelta.MoodGainDelta + BenefitDelta.MoodDelta - BenefitDelta.MoodCostDelta;
	Snapshot.HealthGainPerUnit = BenefitDelta.HealthDelta - BenefitDelta.HealthCostDelta;
	return Snapshot;
}

FVenueAgentGrpcSnapshot ATongSimVenueAgent::GetVenueSnapshot(AActor* RequestResident, int32 MaxBulletinMessages) const
{
	FVenueAgentGrpcSnapshot Snapshot = GetPublicServiceSnapshot();
	const TArray<AActor*> ResidentsInServiceArea = GetResidentsInServiceArea();
	Snapshot.CurrentWage = RuntimeState.Wage;
	Snapshot.AvailableHiringSlotCount = GetAvailableHiringSlotCount();
	Snapshot.bHasOpenEmploymentDemand = HasOpenEmploymentDemand();
	Snapshot.VisibleQueueLength = PendingDemands.Num();

	const FResidentStateDelta RestBenefitDelta = BuildRestBenefitDelta(1.0f);
	Snapshot.RestEnergyGain = RestBenefitDelta.EnergyGainDelta + RestBenefitDelta.EnergyDelta - RestBenefitDelta.EnergyCostDelta;
	Snapshot.RestMoodGain = RestBenefitDelta.MoodGainDelta + RestBenefitDelta.MoodDelta - RestBenefitDelta.MoodCostDelta;
	Snapshot.RestHealthGain = RestBenefitDelta.HealthDelta - RestBenefitDelta.HealthCostDelta;
	Snapshot.RestMoneyCostPerSettlement = RestBenefitDelta.ExpenseDelta - RestBenefitDelta.IncomeDelta;
	const FResidentStateDelta WorkBenefitDelta = BuildWorkBenefitDelta(1.0f);
	Snapshot.WorkEnergyCostPerSettlement = WorkBenefitDelta.EnergyCostDelta - WorkBenefitDelta.EnergyGainDelta;
	Snapshot.WorkMoodCostPerSettlement = WorkBenefitDelta.MoodCostDelta - WorkBenefitDelta.MoodGainDelta;

	if (IsValid(RequestResident))
	{
		Snapshot.AvailableActions = BuildActionOptionsForResident(RequestResident);
	}

	Snapshot.PublicActionGuide = BuildResidentActionGuideText(
		Snapshot.AvailableActions,
		Snapshot.bHasOpenEmploymentDemand,
		Snapshot.AvailableHiringSlotCount,
		MaxConsumeQuantityPerAction);

	for (AActor* Resident : ResidentsInServiceArea)
	{
		if (Resident == RequestResident)
		{
			continue;
		}

		const FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentState(Resident);
		if (!ResidentState)
		{
			continue;
		}

		FVenueResidentSnapshot& ResidentSnapshot = Snapshot.ResidentsInServiceArea.AddDefaulted_GetRef();
		ResidentSnapshot.AgentId = TongSimResidentActorUtils::GetResidentId(Resident);
		ResidentSnapshot.Name = TongSimResidentActorUtils::GetResidentName(Resident);
		ResidentSnapshot.Type = TongSimResidentActorUtils::GetResidentType(Resident);
		ResidentSnapshot.bIsMoving = ResidentState->bIsMoving;
	}

	Snapshot.VisibleResidentCount = Snapshot.ResidentsInServiceArea.Num();
	Snapshot.VenueStateDescription = BuildVenueSnapshotDescription(Snapshot);
	return Snapshot;
}

FVenueAgentSavedState ATongSimVenueAgent::CaptureVenueSavedState() const
{
	FVenueAgentSavedState SavedState;
	SavedState.MarketSnapshotId = MarketSnapshotId;
	SavedState.VenueId = VenueId;
	SavedState.VenueName = VenueName;
	SavedState.ServiceType = ServiceType;
	SavedState.EconomyParams = EconomyParams;
	SavedState.RuntimeState = RuntimeState;
	SavedState.LastAppliedDecision = LastAppliedDecision;
	SavedState.LastDecisionReason = LastDecisionReason;
	SavedState.LastProductionSettlementTimestampSeconds = LastProductionSettlementTimestampSeconds;

	return SavedState;
}

void ATongSimVenueAgent::RestoreEmployment(ATongSimCrowdAgent* Worker, ETongSimRoleId SavedRole)
{
	// Rebuild the off-duty roster without applying for a job or opening a paid shift.
	Worker->RecordEmployment(GetVenueIdentifier(), VenueName, SavedRole);
	if (IsEmployedHere(Worker)) HiredResidents.Add(Worker);
}

bool ATongSimVenueAgent::RestoreVenueSavedState(const FVenueAgentSavedState& SavedState)
{
	InitializeMarketProfile();
	if (SavedState.MarketSnapshotId != MarketSnapshotId ||
		(MarketProfile.IsSet() && (SavedState.ServiceType != ServiceType || !MarketShifts.IsEmpty() || !PendingDemands.IsEmpty())))
	{
		UE_LOG(LogTemp, Warning, TEXT("Skipped incompatible or busy market restore for %s"), *VenueName);
		return false;
	}
	const FString CurrentVenueId = VenueId;
	if (!SavedState.VenueId.IsEmpty() &&
		!CurrentVenueId.IsEmpty() &&
		SavedState.VenueId != CurrentVenueId)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[Venue] Skip restore for %s: saved VenueId=%s does not match current VenueId=%s."),
			*VenueName,
			*SavedState.VenueId,
			*CurrentVenueId);
		return false;
	}

	VenueName = SavedState.VenueName;
	ServiceType = SavedState.ServiceType;
	EconomyParams = SavedState.EconomyParams;
	RuntimeState = SavedState.RuntimeState;
	LastAppliedDecision = SavedState.LastAppliedDecision;
	LastDecisionReason = SavedState.LastDecisionReason;
	LastProductionSettlementTimestampSeconds = SavedState.LastProductionSettlementTimestampSeconds;
	ApplyFixedBalanceIfWithoutExternalLLM();

	PendingDemands.Reset();
	ResidentActionSelections.Reset();
	ResidentWorkJobSelections.Reset();
	ResidentActionAutoIdleDeadlines.Reset();
	ResidentDeferredActionDeltas.Reset();
	InteractionObjectOccupants.Reset();

	UpdateInfoText();
	return true;
}

// Deduct wealth and reserve stock on acceptance; settle gains after tau in the economy cycle.
FVenueInteractionResult ATongSimVenueAgent::ResidentChooseConsume(AActor* Resident, float Quantity, float TauSimSeconds, float MaxUnitPrice)
{
	(void)TauSimSeconds;
	FVenueInteractionResult Result;

	if (!bAllowConsumeAction)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot consume at %s: this venue does not support consumption. Please replan."),
			*VenueName);
		return Result;
	}

	if (!ServiceZone || !TimeManagerCache.IsValid() || !ServiceZone->IsZoneActiveAtTime(TimeManagerCache->GetFloatSimTime()))
	{
		Result.Message = FString::Printf(
			TEXT("Cannot consume at %s: the venue is outside operating hours."),
			*VenueName);
		return Result;
	}

	if (!IsValid(Resident) || !ServiceZone || !ServiceZone->HasResident(Resident) || !IsEligibleResident(Resident))
	{
		Result.Message = TEXT("Cannot consume at this venue: you are outside its service area, or it does not currently offer this service to you.");
		return Result;
	}

	if (!IsResidentIdleForVenueInteraction(Resident))
	{
		Result.Message = FString::Printf(
			TEXT("Cannot consume at this venue: only Idle residents can initiate consumption; your current state is %s."),
			*GetResidentActionStateText(TongSimResidentActorUtils::GetResidentActionState(Resident)));
		return Result;
	}

	if (Quantity <= 0.0f)
	{
		Result.Message = TEXT("Consumption quantity must be greater than 0.");
		return Result;
	}

	if (MaxConsumeQuantityPerAction <= 0.0f)
	{
		Result.Message = TEXT("Cannot consume at this venue: no valid per-action quantity limit is configured.");
		return Result;
	}

	if (Quantity > MaxConsumeQuantityPerAction)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot consume at this venue: the limit is %s units per request; a request for %s units cannot be submitted."),
			*FormatVenueDisplayNumber(MaxConsumeQuantityPerAction),
			*FormatVenueDisplayNumber(Quantity));
		return Result;
	}

	if (Quantity > RuntimeState.Inventory)
	{
		const FString ResidentName = TongSimResidentActorUtils::GetResidentName(Resident).IsEmpty()
			? TEXT("Resident")
			: TongSimResidentActorUtils::GetResidentName(Resident);
		Result.Message = FString::Printf(
			TEXT("%s, %s has insufficient available inventory to accept a request for %s units. At most %s units can be reserved immediately. Please wait for restocking and try again."),
			*ResidentName,
			*VenueName,
			*FormatVenueDisplayNumber(FMath::Max(0.0f, Quantity)),
			*FormatVenueDisplayNumber(FMath::Max(0.0f, RuntimeState.Inventory)));
		return Result;
	}

	const float UnitPrice = GetEffectivePrice();
	if (MaxUnitPrice >= 0 && UnitPrice > MaxUnitPrice + KINDA_SMALL_NUMBER)
	{
		Result.Message = FString::Printf(TEXT("The current unit price %s exceeds the price %s when the venue was selected. Please select again."),
			*FormatVenueDisplayNumber(UnitPrice), *FormatVenueDisplayNumber(MaxUnitPrice));
		return Result;
	}
	const float TotalCost = UnitPrice * Quantity;
	FResidentAgentState* MutableResidentState = TongSimResidentActorUtils::GetResidentStateMutable(Resident);
	if (!MutableResidentState)
	{
		Result.Message = TEXT("Cannot consume at this venue: the resident state is not writable.");
		return Result;
	}

	if (TotalCost > 0.0f && MutableResidentState->Wealth.CurrentValue + KINDA_SMALL_NUMBER < TotalCost)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot consume at this venue: you have insufficient wealth for this purchase. Required: %s; remaining wealth: %s."),
			*FormatVenueDisplayNumber(TotalCost),
			*FormatVenueDisplayNumber(MutableResidentState->Wealth.CurrentValue));
		return Result;
	}

	if (TotalCost > 0.0f)
	{
		FResidentStateDelta ExpenseDelta;
		ExpenseDelta.ExpenseDelta = TotalCost;
		MutableResidentState->ApplyDelta(ExpenseDelta);
	}

	ReserveConsumptionDemand(Resident, Quantity, UnitPrice, UnitPrice < RuntimeState.Price ? UnitPrice : -1.0f);
	TongSimResidentActorUtils::TriggerIsConsumeEvent(Resident, this);
	SetResidentActionSelection(Resident, EVenueResidentActionType::Consume);
	SetResidentActionAutoIdleDeadline(Resident, ConsumeActionTauSimSeconds);

	const FResidentStateDelta BenefitDelta = BuildCustomerBenefitDelta();
	const FString ConsumableName = GetConsumableDisplayName();
	Result.bSuccess = true;
	Result.Message = FString::Printf(
		TEXT("Consumption request accepted for %s units, totaling %s at the current unit price. Wealth has been deducted immediately, and inventory has been reserved and deducted from the venue's available stock. The request enters economy subsystem settlement after a fixed wait of 600 seconds. At that time, Consume automatically ends and returns to Idle even if settlement is still pending. If settlement succeeds, expected changes are %s energy, %s mood, and %s health."),
		*FormatVenueDisplayNumber(Quantity),
		*FString::SanitizeFloat(TotalCost, 0),
		*FormatVenueDisplayNumber((BenefitDelta.EnergyGainDelta + BenefitDelta.EnergyDelta - BenefitDelta.EnergyCostDelta) * Quantity),
		*FormatVenueDisplayNumber((BenefitDelta.MoodGainDelta + BenefitDelta.MoodDelta - BenefitDelta.MoodCostDelta) * Quantity),
		*FormatVenueDisplayNumber((BenefitDelta.HealthDelta - BenefitDelta.HealthCostDelta) * Quantity));
	return Result;
}

FVenueInteractionResult ATongSimVenueAgent::ResidentChooseWork(AActor* Resident, float TauSimSeconds)
{
	return ResidentChooseWork(Resident, ETongSimRoleId::None, TauSimSeconds);
}

void ATongSimVenueAgent::AppendQualifiedJobOpenings(const AActor* Resident, TArray<FVenueJobOpening>& OutOpenings) const
{
	if (!bAllowWorkAction || !IsValid(Resident) || !IsValid(ServiceZone) || !TimeManagerCache.IsValid() ||
		static_cast<ECharacterType>(TongSimResidentActorUtils::GetResidentType(Resident)) != ECharacterType::Worker)
	{
		return;
	}
	const TArray<AActor*> WorkObjects = GetInteractionObjectsForAction(EVenueResidentActionType::Work, false);
	const TArray<AActor*> AvailableObjects = GetInteractionObjectsForAction(EVenueResidentActionType::Work, true);
	const bool bIsOpen = ServiceZone->IsZoneActiveAtTime(TimeManagerCache->GetFloatSimTime());
	const bool bCanHire = GetEffectiveBalance() > 0.0f;
	const int32 VenueVacancies = GetAvailableHiringSlotCount();
	const ATongSimCrowdAgent* Worker = Cast<ATongSimCrowdAgent>(Resident);
	const bool bReturning = IsEmployedHere(Worker);
	const bool bShiftAvailable = GetCurrentEmployeeCount() < RuntimeState.MaxEmployees;
	for (const FTongSimRole& OpeningRole : Roles)
	{
		FString UnmetRequirements;
		if (OpeningRole.Id == ETongSimRoleId::None || OpeningRole.RecruitmentCount <= 0 ||
			!CanResidentWorkInRole(Resident, OpeningRole, UnmetRequirements))
		{
			continue;
		}
		const FString JobName = StaticEnum<ETongSimRoleId>()->GetNameStringByValue(static_cast<int64>(OpeningRole.Id));
		const FName RoleTag(*JobName);
		const auto IsRoleWorkstation = [RoleTag](const AActor* Actor) { return Actor->ActorHasTag(RoleTag); };
		if (!WorkObjects.ContainsByPredicate(IsRoleWorkstation))
		{
			continue;
		}
		const int32 FreeWorkstations = AvailableObjects.FilterByPredicate(IsRoleWorkstation).Num();
		FVenueJobOpening& Opening = OutOpenings.Emplace_GetRef();
		Opening.VenueId = GetVenueIdentifier();
		Opening.Job = JobName;
		Opening.HourlyWage = CalculateHourlyWageForResident(Resident, OpeningRole);
		const int32 RoleVacancies = OpeningRole.RecruitmentCount - OpeningRole.CurrentCount - CountOffDutyEmployees(OpeningRole.Id);
		Opening.Vacancies = bCanHire ? FMath::Clamp(RoleVacancies, 0, FMath::Min(FreeWorkstations, VenueVacancies)) : 0;
		Opening.bCanStartShift = bReturning && Worker->Job == OpeningRole.Id && Worker->GetResidentActionState() != EResidentActionState::Work && bIsOpen && bCanHire &&
			bShiftAvailable && OpeningRole.CurrentCount < OpeningRole.RecruitmentCount && FreeWorkstations > 0;
		Opening.bIsOpen = bIsOpen;
		Opening.OpeningHours = OpeningHourText;
		Opening.Location = ServiceZone->GetComponentLocation();
	}
}

FVenueInteractionResult ATongSimVenueAgent::ResidentChooseWork(AActor* Resident, ETongSimRoleId Job, float TauSimSeconds)
{
	CleanupStaleResidentInteractions();

	FVenueInteractionResult Result;

	if (!bAllowWorkAction)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot work at %s: this venue does not support work. Please replan."),
			*VenueName);
		return Result;
	}

	if (TauSimSeconds <= 0.0f)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot work at %s: work requires continue_time greater than 0."),
			*VenueName);
		return Result;
	}

	if (!ServiceZone || !TimeManagerCache.IsValid() || !ServiceZone->IsZoneActiveAtTime(TimeManagerCache->GetFloatSimTime()))
	{
		Result.Message = FString::Printf(
			TEXT("Cannot work at %s: the venue is outside operating hours."),
			*VenueName);
		return Result;
	}

	const float CurrentSimTimeHours = TimeManagerCache->GetFloatSimTime();
	if (!ServiceZone->bAlwaysActive)
	{
		const float EndSimTimeHours = CurrentSimTimeHours + TauSimSeconds / 3600.0f;
		if (!ServiceZone->IsZoneActiveAtTime(EndSimTimeHours))
		{
			Result.Message = FString::Printf(
				TEXT("Cannot work at %s: the expected shift end reaches or exceeds closing time."),
				*VenueName);
			return Result;
		}
	}

	if (!IsValid(Resident) || !ServiceZone || !ServiceZone->HasResident(Resident))
	{
		Result.Message = TEXT("Cannot work at this venue: you are outside its service area.");
		return Result;
	}

	if (!IsResidentIdleForVenueInteraction(Resident))
	{
		Result.Message = FString::Printf(
			TEXT("Cannot work at this venue: only Idle residents can initiate work; your current state is %s."),
			*GetResidentActionStateText(TongSimResidentActorUtils::GetResidentActionState(Resident)));
		return Result;
	}

	if (static_cast<ECharacterType>(TongSimResidentActorUtils::GetResidentType(Resident)) != ECharacterType::Worker)
	{
		Result.Message = TEXT("Cannot work at this venue: only Worker residents may apply for this position.");
		return Result;
	}

	ATongSimCrowdAgent* Worker = Cast<ATongSimCrowdAgent>(Resident);
	const bool bEmployed = Worker && Worker->bAutonomousEmployment && Worker->States.HasEmploymentVenueBinding();
	if (bEmployed)
	{
		if (!IsEmployedHere(Worker) || (Job != ETongSimRoleId::None && Job != Worker->Job))
		{
			Result.Message = TEXT("You already have a job. Resign before applying at another venue or for another position.");
			return Result;
		}
		Job = Worker->Job;
	}
	if (Job == ETongSimRoleId::None)
	{
		Result.Message = TEXT("The job parameter is required");
		return Result;
	}

	FTongSimRole* TargetRole = Roles.FindByPredicate(
		[Job](const FTongSimRole& Item)
		{
			return Item.Id == Job;
		});

	if (!TargetRole)
	{
		Result.Message = FString::Printf(
			TEXT("%s does not have this position."),*VenueName);
		return Result;
	}

	const FString JobName = StaticEnum<ETongSimRoleId>()->GetNameStringByValue(static_cast<int64>(Job));
	const int32 OffDutyHires = bEmployed ? 0 : CountOffDutyEmployees(Job);
	if (TargetRole->CurrentCount + OffDutyHires >= TargetRole->RecruitmentCount)
	{
		Result.Message = FString::Printf(
			TEXT("The %s position has no vacancies."),*JobName);
		return Result;
	}

	FString RoleRequirementFailureReason;
	if (!CanResidentWorkInRole(Resident, *TargetRole, RoleRequirementFailureReason))
	{
		Result.Message = RoleRequirementFailureReason.IsEmpty()
			? TEXT("Cannot work at this venue: the job requirements are not met.")
			: RoleRequirementFailureReason;
		return Result;
	}

	if (GetEffectiveBalance() <= 0.0f)
	{
		Result.Message = FString::Printf(
			TEXT("%s has exhausted its balance and stopped production; job applications cannot be accepted right now."),
			*VenueName);
		return Result;
	}

	if (bEmployed ? GetCurrentEmployeeCount() >= RuntimeState.MaxEmployees : GetAvailableHiringSlotCount() == 0)
	{
		Result.Message = FString::Printf(
			TEXT("%s has no vacancies and cannot accept job applications right now."),
			*VenueName);
		return Result;
	}
	
	if (!TeleportResidentToInteractionObject(Resident, EVenueResidentActionType::Work, Job))
	{
		Result.Message = TEXT("Cannot work at this venue: no usable work interaction objects are configured, or all are occupied.");
		return Result;
	}
	if (Worker && Worker->IsSeekingEmployment())
	{
		Worker->RecordEmployment(GetVenueIdentifier(), VenueName, Job);
		HiredResidents.Add(Worker);
	}

	SetResidentActionSelection(Resident, EVenueResidentActionType::Work);

	ResidentWorkJobSelections.FindOrAdd(TWeakObjectPtr<AActor>(Resident)) = Job;

	TargetRole->CurrentCount = FMath::Min(TargetRole->CurrentCount + 1, TargetRole->RecruitmentCount);
	SetResidentActionAutoIdleDeadline(Resident, TauSimSeconds);

	const float HourlyWage = CalculateHourlyWageForResident(Resident, *TargetRole);
	if (MarketProfile.IsSet())
	{
		const int64 Now = ToSimTimestampSeconds(TimeManagerCache->GetSimTime());
		MarketShifts.Add(Resident, FMarketShift{HourlyWage, Now, Now + FMath::CeilToInt64(TauSimSeconds), 0});
	}
	const float WagePerSettlement = HourlyWage * GetSettlementDurationHours();
	EmitVenueDebug(
		GetWorld(),
		TEXT("ActionWork"),
		FString::Printf(TEXT("Resident selected work. Hourly wage %s, this settlement %s."), *FormatVenueDisplayNumber(HourlyWage), *FormatVenueDisplayNumber(WagePerSettlement)),
		this,
		Resident,
		TEXT("WorkIntent"),
		1.0f,
		WagePerSettlement);
	UpdateInfoText();
	Result.bSuccess = true;
	
	const float TauHours = TauSimSeconds / 3600.0f;
	const FResidentStateDelta WorkBenefitDeltaAtTau = BuildWorkBenefitDelta(TauHours);
	const float WorkEnergyCostAtTau = WorkBenefitDeltaAtTau.EnergyCostDelta - WorkBenefitDeltaAtTau.EnergyGainDelta;
	const float WorkMoodCostAtTau = WorkBenefitDeltaAtTau.MoodCostDelta - WorkBenefitDeltaAtTau.MoodGainDelta;
	const float WageAtTau = HourlyWage * TauHours;
	const FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentState(Resident);
	const FResidentAutoDecaySettings* ResidentDecaySettings = TongSimResidentActorUtils::GetResidentAutoDecaySettings(Resident);
	FString HealthDecayWarning;
	if (ResidentState)
	{	
		const FResidentStateDelta AutoCosts = ResidentDecaySettings
			? ResidentDecaySettings->BuildDelta(TauHours, EResidentActionState::Work) : FResidentStateDelta();
		const float AutoEnergyDecayAtTau = AutoCosts.EnergyCostDelta;
		const float AutoMoodDecayAtTau = AutoCosts.MoodCostDelta;
		const float TotalEnergyCostAtTau = WorkEnergyCostAtTau + AutoEnergyDecayAtTau;
		const float TotalMoodCostAtTau = WorkMoodCostAtTau + AutoMoodDecayAtTau;

		const bool bEnergyDepleted = ResidentState->Energy.CurrentValue <= TotalEnergyCostAtTau;
		const bool bMoodDepleted = ResidentState->Mood.CurrentValue  <= TotalMoodCostAtTau;

		if ((bEnergyDepleted || bMoodDepleted) && ResidentDecaySettings &&
			ResidentDecaySettings->bEnableAutomaticDecay && ResidentDecaySettings->ZeroNeedHealthDecayPerSimHour > 0)
		{
			HealthDecayWarning = FString::Printf(TEXT("Once energy or mood is depleted during work, an additional %s health is deducted per simulation hour."),
				*FormatVenueDisplayNumber(ResidentDecaySettings->ZeroNeedHealthDecayPerSimHour));
		}
	}

	Result.Message = FString::Printf(
		TEXT("Job application accepted. You have started a shift at %s as %s, earning %s per hour. Shift duration: %s seconds; expected totals: %s wages, %s energy consumed, and %s mood consumed. Any pending consumption request will still settle when due. %s"),
		*VenueName,
		*JobName,
		*FormatVenueDisplayNumber(HourlyWage),
		*FormatVenueDisplayNumber(FMath::Max(0.0f, TauSimSeconds)),
		*FormatVenueDisplayNumber(WageAtTau),
		*FormatVenueDisplayNumber(WorkEnergyCostAtTau),
		*FormatVenueDisplayNumber(WorkMoodCostAtTau),
		*HealthDecayWarning);

	return Result;
}

// Rest preserves previously accepted consumption requests awaiting settlement.
FVenueInteractionResult ATongSimVenueAgent::ResidentChooseRest(AActor* Resident, float TauSimSeconds)
{
	FVenueInteractionResult Result;

	if (!bAllowRestAction)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot rest at %s: this venue does not support rest."),
			*VenueName);
		return Result;
	}

	if (TauSimSeconds <= 0.0f)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot rest at %s: rest requires continue_time greater than 0."),
			*VenueName);
		return Result;
	}

	if (!ServiceZone || !TimeManagerCache.IsValid() || !ServiceZone->IsZoneActiveAtTime(TimeManagerCache->GetFloatSimTime()))
	{
		Result.Message = FString::Printf(
			TEXT("Cannot rest at %s: the venue is outside operating hours."),
			*VenueName);
		return Result;
	}

	const float CurrentSimTimeHours = TimeManagerCache->GetFloatSimTime();
	if (!ServiceZone->bAlwaysActive)
	{
		const float EndSimTimeHours = CurrentSimTimeHours + TauSimSeconds / 3600.0f;
		if (!ServiceZone->IsZoneActiveAtTime(EndSimTimeHours))
		{
			Result.Message = FString::Printf(
				TEXT("Cannot rest at %s: the expected rest end reaches or exceeds closing time."),
				*VenueName);
			return Result;
		}
	}

	if (!IsValid(Resident) || !ServiceZone || !ServiceZone->HasResident(Resident))
	{
		Result.Message = TEXT("Cannot rest at this venue: you are outside its service area.");
		return Result;
	}

	if (!IsResidentIdleForVenueInteraction(Resident))
	{
		Result.Message = FString::Printf(
			TEXT("Cannot rest at this venue: only Idle residents can initiate rest; your current state is %s."),
			*GetResidentActionStateText(TongSimResidentActorUtils::GetResidentActionState(Resident)));
		return Result;
	}

	const FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentState(Resident);
	if (!ResidentState)
	{
		Result.Message = TEXT("Cannot rest at this venue: the resident state is not readable.");
		return Result;
	}

	const FResidentAutoDecaySettings* ResidentDecaySettings = TongSimResidentActorUtils::GetResidentAutoDecaySettings(Resident);

	const float TauHours = TauSimSeconds / 3600.0f;
	const FResidentStateDelta RestBenefitDeltaAtTau = BuildRestBenefitDelta(TauHours);
	const float RestMoneyCostAtTau =
		RestBenefitDeltaAtTau.ExpenseDelta - RestBenefitDeltaAtTau.IncomeDelta;

	const ATongSimCrowdAgent* CrowdAgent = Cast<ATongSimCrowdAgent>(Resident);
	const float DecayMultiplier = CrowdAgent ? CrowdAgent->GetAutomaticNeedDecayMultiplier() : 1.0f;
	const float AutoWealthDecayAtTau = ResidentDecaySettings
		? ResidentDecaySettings->BuildDelta(TauHours * DecayMultiplier, EResidentActionState::Rest).ExpenseDelta
		: 0.0f;

	const float TotalRequiredWealth = RestMoneyCostAtTau + AutoWealthDecayAtTau;

	if (TotalRequiredWealth > 0.0f &&
		ResidentState->Wealth.CurrentValue + KINDA_SMALL_NUMBER < TotalRequiredWealth)
	{
		Result.Message = FString::Printf(
			TEXT("Cannot rest at %s: your wealth cannot cover continue_time=%s seconds. Rest costs %s, expected natural wealth decay is %s, and the total required is %s; remaining wealth: %s."),
			*VenueName,
			*FormatVenueDisplayNumber(FMath::Max(0.0f, TauSimSeconds)),
			*FormatVenueDisplayNumber(RestMoneyCostAtTau),
			*FormatVenueDisplayNumber(AutoWealthDecayAtTau),
			*FormatVenueDisplayNumber(TotalRequiredWealth),
			*FormatVenueDisplayNumber(ResidentState->Wealth.CurrentValue));
		return Result;
	}

	if (!TeleportResidentToInteractionObject(Resident, EVenueResidentActionType::Rest))
	{
		Result.Message = RestInteractionType == EVenueRestInteractionType::Lie
			? TEXT("Cannot rest at this venue: no usable lying interaction objects are configured, or all are occupied.")
			: TEXT("Cannot rest at this venue: no usable sitting interaction objects are configured, or all are occupied.");
		return Result;
	}

	SetResidentActionSelection(Resident, EVenueResidentActionType::Rest);
	SetResidentActionAutoIdleDeadline(Resident, TauSimSeconds);
	EmitVenueDebug(
		GetWorld(),
		TEXT("ActionRest"),
		TEXT("Resident selected rest at this venue."),
		this,
		Resident,
		TEXT("RestIntent"));
	UpdateInfoText();
	Result.bSuccess = true;
	const float RestEnergyGainAtTau = RestBenefitDeltaAtTau.EnergyGainDelta + RestBenefitDeltaAtTau.EnergyDelta - RestBenefitDeltaAtTau.EnergyCostDelta;
	const float RestMoodGainAtTau = RestBenefitDeltaAtTau.MoodGainDelta + RestBenefitDeltaAtTau.MoodDelta - RestBenefitDeltaAtTau.MoodCostDelta;
	const float RestHealthGainAtTau = RestBenefitDeltaAtTau.HealthDelta - RestBenefitDeltaAtTau.HealthCostDelta;
	Result.Message = FString::Printf(
		TEXT("Rest request accepted. You have entered the rest area at %s. This action adds no new purchases or wages; previously submitted consumption requests will still settle after their wait period. State changes from rest are settled together when continue_time=%s seconds expires. Expected gains: %s energy and %s mood; additional wealth cost: %s; expected additional natural wealth decay: %s. If wealth reaches 0, these changes stop accumulating. At the energy or mood cap, rest still costs wealth but cannot increase either value beyond its cap."),
		*VenueName,
		*FormatVenueDisplayNumber(FMath::Max(0.0f, TauSimSeconds)),
		*FormatVenueDisplayNumber(RestEnergyGainAtTau),
		*FormatVenueDisplayNumber(RestMoodGainAtTau),
		*FormatVenueDisplayNumber(RestMoneyCostAtTau),
		*FormatVenueDisplayNumber(AutoWealthDecayAtTau));
	return Result;
}

// Wait preserves pending consumption requests; TauSimSeconds is currently reserved and unused.
FVenueInteractionResult ATongSimVenueAgent::ResidentChooseWait(AActor* Resident, float TauSimSeconds)
{
	(void)TauSimSeconds;
	FVenueInteractionResult Result;

	if (!IsValid(Resident))
	{
		Result.Message = TEXT("Cannot wait: the resident reference is invalid.");
		return Result;
	}

	SetResidentActionSelection(Resident, EVenueResidentActionType::Idle);
	EmitVenueDebug(
		GetWorld(),
		TEXT("ActionWait"),
		TEXT("Resident selected wait at this venue."),
		this,
		Resident,
		TEXT("WaitIntent"));
	UpdateInfoText();

	Result.bSuccess = true;
	Result.Message = FString::Printf(
		TEXT("Wait request accepted. You will not consume, work, or rest at %s. This action no longer requires being inside the venue service area. The continue_time parameter currently receives no additional handling."),
		*VenueName);
	return Result;
}

TArray<AActor*> ATongSimVenueAgent::GetInteractionObjectsForAction(EVenueResidentActionType ActionType, bool bOnlyAvailable) const
{
	const TArray<TObjectPtr<AActor>>* SourceObjects = nullptr;
	switch (ActionType)
	{
	case EVenueResidentActionType::Work:
		SourceObjects = &WorkInteractionObjects;
		break;
	case EVenueResidentActionType::Consume:
		SourceObjects = &ConsumeInteractionObjects;
		break;
	case EVenueResidentActionType::Rest:
		SourceObjects = &RestInteractionObjects;
		break;
	default:
		break;
	}

	TArray<AActor*> Result;
	if (!SourceObjects)
	{
		return Result;
	}

	Result.Reserve(SourceObjects->Num());
	for (AActor* InteractionObject : *SourceObjects)
	{
		if (!IsValid(InteractionObject))
		{
			continue;
		}

		if (bOnlyAvailable)
		{
			const TWeakObjectPtr<AActor> InteractionKey(InteractionObject);
			if (const TWeakObjectPtr<AActor>* ExistingOccupant = InteractionObjectOccupants.Find(InteractionKey))
			{
				if (ExistingOccupant->IsValid())
				{
					continue;
				}
			}
		}

		Result.Add(InteractionObject);
	}

	return Result;
}

TArray<AActor*> ATongSimVenueAgent::GetAllConfiguredInteractionObjects(bool bOnlyAvailable) const
{
	TArray<AActor*> Result = GetInteractionObjectsForAction(EVenueResidentActionType::Work, bOnlyAvailable);

	for (AActor* InteractionObject : GetInteractionObjectsForAction(EVenueResidentActionType::Consume, bOnlyAvailable))
	{
		Result.AddUnique(InteractionObject);
	}
	for (AActor* InteractionObject : GetInteractionObjectsForAction(EVenueResidentActionType::Rest, bOnlyAvailable))
	{
		Result.AddUnique(InteractionObject);
	}

	return Result;
}

void ATongSimVenueAgent::DumpInteractionObjectOccupantsForDebug(const FString& Reason) const
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[Venue][InteractionObjectOccupants] Venue=%s Id=%s ServiceType=%s Reason=%s Occupants=%d WorkObjects=%d RestObjects=%d"),
		*VenueName,
		VenueId.IsEmpty() ? TEXT("<empty>") : *VenueId,
		*GetVenueServiceTypeDisplayName(ServiceType),
		*Reason,
		InteractionObjectOccupants.Num(),
		WorkInteractionObjects.Num(),
		RestInteractionObjects.Num());

	int32 RowIndex = 0;
	for (const TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<AActor>>& Pair : InteractionObjectOccupants)
	{
		AActor* InteractionObject = Pair.Key.Get();
		AActor* Occupant = Pair.Value.Get();
		const bool bInteractionValid = IsValid(InteractionObject);
		const bool bOccupantValid = IsValid(Occupant);
		const bool bOccupantInsideServiceZone = bOccupantValid && ServiceZone && ServiceZone->HasResident(Occupant);
		const float DistanceToObjectCm = (bInteractionValid && bOccupantValid)
			? FVector::Dist(InteractionObject->GetActorLocation(), Occupant->GetActorLocation())
			: -1.0f;
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[Venue][InteractionObjectOccupants]   #%d Object=%s Valid=%s Occupant=%s Valid=%s ResidentId=%d ResidentName=%s InsideServiceZone=%s DistanceToObjectCm=%.1f"),
			RowIndex++,
			*GetNameSafe(InteractionObject),
			bInteractionValid ? TEXT("true") : TEXT("false"),
			*GetNameSafe(Occupant),
			bOccupantValid ? TEXT("true") : TEXT("false"),
			bOccupantValid ? TongSimResidentActorUtils::GetResidentId(Occupant) : -1,
			bOccupantValid ? *TongSimResidentActorUtils::GetResidentName(Occupant) : TEXT(""),
			bOccupantInsideServiceZone ? TEXT("true") : TEXT("false"),
			DistanceToObjectCm);
	}

	if (RowIndex == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Venue][InteractionObjectOccupants]   <empty>"));
	}
}

float ATongSimVenueAgent::GetResidentActionRemainingSimHours(const AActor* Resident) const
{
	if (!IsValid(Resident))
	{
		return -1.0f;
	}

	const int64* AutoIdleDeadline = ResidentActionAutoIdleDeadlines.Find(
		TWeakObjectPtr<AActor>(const_cast<AActor*>(Resident)));
	if (!AutoIdleDeadline)
	{
		return -1.0f;
	}

	const int64 CurrentSimTimestampSeconds = BuildCurrentSimTimestampSeconds(GetWorld());
	if (CurrentSimTimestampSeconds < 0)
	{
		return -1.0f;
	}

	return static_cast<float>(FMath::Max<int64>(0, *AutoIdleDeadline - CurrentSimTimestampSeconds)) / 3600.0f;
}

// Only settle after the venue's own production period has elapsed.
bool ATongSimVenueAgent::PerformVenueSettlement(int64 CurrentSimTimestampSeconds)
{
	CleanupStaleResidentInteractions();

	if (!ServiceZone || !ServiceZone->IsZoneActiveAtTime(GetHourOfDayFromSimTimestampSeconds(CurrentSimTimestampSeconds)))
	{
		LastProductionSettlementTimestampSeconds = CurrentSimTimestampSeconds;
		ProcessResidentActionAutoIdle(CurrentSimTimestampSeconds);
		return false;
	}

	const int64 ProductionIntervalInSimSeconds = GetProductionIntervalInSimSeconds();
	if (LastProductionSettlementTimestampSeconds < 0)
	{
		LastProductionSettlementTimestampSeconds = CurrentSimTimestampSeconds;
		ProcessResidentActionAutoIdle(CurrentSimTimestampSeconds);
		return false;
	}

	if (CurrentSimTimestampSeconds - LastProductionSettlementTimestampSeconds < ProductionIntervalInSimSeconds)
	{
		ProcessResidentActionAutoIdle(CurrentSimTimestampSeconds);
		return false;
	}

	while (CurrentSimTimestampSeconds - LastProductionSettlementTimestampSeconds >= ProductionIntervalInSimSeconds)
	{
		LastProductionSettlementTimestampSeconds += ProductionIntervalInSimSeconds;
		RunVenueSettlement(LastProductionSettlementTimestampSeconds);
		ProcessResidentActionAutoIdle(LastProductionSettlementTimestampSeconds, false);
	}

	UpdateInfoText();
	return true;
}

FVenueDecision ATongSimVenueAgent::BuildVenueDecision_Implementation(int64 CurrentSimTimestampSeconds)
{
	(void)CurrentSimTimestampSeconds;

	FVenueDecision Decision;
	Decision.TargetEmployeeCount = RuntimeState.MaxEmployees;
	Decision.TargetWage = RuntimeState.Wage;
	Decision.TargetPrice = RuntimeState.Price;

	Decision.TargetPrice = FMath::Max(Decision.TargetPrice, GetMinimumPriceForCurrentBalance());

	return Decision;
}

float ATongSimVenueAgent::CalculateHourlyWageForResident(const AActor* Resident, const FTongSimRole& TargetRole) const
{
    float BaseWage = RuntimeState.Wage;
    if (MarketProfile.IsSet())
    {
        if (const float* RoleRate = MarketProfile->RoleWages.Find(TargetRole.Id))
            BaseWage *= *RoleRate / MarketProfile->ReferenceWage;
    }
    const FResidentAbilityProfile* Ability = TongSimResidentActorUtils::GetResidentAbilityProfile(Resident);

    if (!Ability)
    {
        return BaseWage;
    }

    const int32 ProfessionalGap = FMath::Max(0, Ability->ProfessionalAbility - TargetRole.Requirement.Professional);

    const float Bonus = ProfessionalGap * ProfessionalWageBonusPerLevel;
    const float WageMultiplier = 1.0f + (MarketProfile.IsSet() ? FMath::Clamp(Bonus, 0.0f, 0.30f) : Bonus);

    const float Rate = FMath::Max(0.0f, BaseWage * WageMultiplier);
    return MarketProfile.IsSet() ? FMath::RoundToFloat(Rate * 100.0f) / 100.0f : Rate;
}

float ATongSimVenueAgent::CalculateTotalHourlyEmployeeWage() const
{
    float TotalHourlyWage = 0.0f;

    for (const TPair<TWeakObjectPtr<AActor>, ETongSimRoleId>& Entry: ResidentWorkJobSelections)
    {
        AActor* Resident = Entry.Key.Get();
        if (!IsValid(Resident))
        {
            continue;
        }

		if (!IsResidentPresentForActionSettlement(Resident, EVenueResidentActionType::Work))
		{
			continue;
		}

        const EVenueResidentActionType* Action = ResidentActionSelections.Find(Entry.Key);

        if (!Action || *Action != EVenueResidentActionType::Work)
        {
            continue;
        }

        const FTongSimRole* TargetRole = Roles.FindByPredicate(
            [&Entry](const FTongSimRole& Item)
            {
                return Item.Id == Entry.Value;
            });

        if (!TargetRole)
        {
            continue;
        }

        const FMarketShift* Shift = MarketShifts.Find(Entry.Key);
        TotalHourlyWage += Shift ? Shift->HourlyWage : CalculateHourlyWageForResident(Resident, *TargetRole);
    }

    return TotalHourlyWage;
}

float ATongSimVenueAgent::GetHourlyOperatingCost() const
{
	const float EffectiveEmployeeCount = static_cast<float>(GetCurrentEmployeeCount());
	const float HourlyOutput = EconomyParams.Q0 + EconomyParams.Q1 * EffectiveEmployeeCount;
	return FMath::Max(0.0f, EconomyParams.C0 + CalculateTotalHourlyEmployeeWage() + EconomyParams.C1 * HourlyOutput);
}

float ATongSimVenueAgent::GetMinimumPriceForCurrentBalance() const
{
	return UsesFiniteBalance() && bEnableNegativeBalanceShrinkRule && RuntimeState.Balance < 0.0f
		? FMath::Max(0.0f, EconomyParams.C1 * FMath::Max(0.0f, NegativeBalanceMinPriceMultiplierOnC1)) : 0.0f;
}

float ATongSimVenueAgent::GetSettlementDurationHours() const
{
	return FMath::Max(0.0f, EconomyParams.DeltaT) / 3600.0f;
}

void ATongSimVenueAgent::ApplyNonProfitVenueFundingIfNeeded(int64 CurrentSimTimestampSeconds)
{
	if (!UsesFiniteBalance() || !bEnableNonProfitVenueRule || RuntimeState.Balance > 0.0f)
	{
		return;
	}

	const float HourlyOperatingCost = GetHourlyOperatingCost();
	if (HourlyOperatingCost <= 0.0f || NonProfitVenueFundingHours <= 0.0f)
	{
		return;
	}

	const float FundingAmount = HourlyOperatingCost * NonProfitVenueFundingHours;
	RuntimeState.Balance += FundingAmount;

	EmitVenueDebug(
		GetWorld(),
		TEXT("NonProfitFunding"),
		FString::Printf(
			TEXT("Non-profit venue rule injected %s funds at sim timestamp %lld because balance was depleted. HourlyCost=%s Hours=%s NewBalance=%s"),
			*FormatVenueDisplayNumber(FundingAmount),
			CurrentSimTimestampSeconds,
			*FormatVenueDisplayNumber(HourlyOperatingCost),
			*FormatVenueDisplayNumber(NonProfitVenueFundingHours),
			*FormatVenueDisplayNumber(RuntimeState.Balance)),
		this,
		nullptr,
		TEXT("NonProfitFunding"),
		NonProfitVenueFundingHours,
		FundingAmount);
}

// Settle in order: local decisions, wages, production, FIFO consumption, reservation release, ledger summary.
void ATongSimVenueAgent::RunVenueSettlement(int64 CurrentSimTimestampSeconds, const TSet<TWeakObjectPtr<AActor>>* ConsumeResidentFilter)
{
	UTongSimEconomySubsystem* EconomySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr;
	if (!EconomySubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[Venue] EconomySubsystem is missing. Venue settlement aborted for %s."), *VenueName);
		return;
	}

	ApplyNonProfitVenueFundingIfNeeded(CurrentSimTimestampSeconds);

	const float PreviousInventory = RuntimeState.Inventory;
	const float PreviousBalance = GetEffectiveBalance();
	const bool bCanProduceThisSettlement = PreviousBalance > 0.0f;
	const float DeltaTimeHours = FMath::Max(0.0f, EconomyParams.DeltaT) / 3600.0f;
	TArray<FVenueDemandEntry> RemainingDemands;
	TSet<TWeakObjectPtr<AActor>> ProcessedConsumeResidents;

	if (!bUseExternalLLMDecisionControl)
	{
		ApplyVenueDecision(GetOperatingRule(CurrentSimTimestampSeconds));
	}

	const bool bMarketSaleOnly = MarketProfile.IsSet() && ConsumeResidentFilter != nullptr;
	if (MarketProfile.IsSet() && !bMarketSaleOnly)
	{
		for (const auto& Entry : MarketShifts)
			PayMarketShift(Entry.Key.Get(), CurrentSimTimestampSeconds);
	}
	if (bCanProduceThisSettlement && !bMarketSaleOnly)
	{
		ApplyWorkSettlement(CurrentSimTimestampSeconds);
	}
	if (!bMarketSaleOnly)
		ApplyRestSettlement(CurrentSimTimestampSeconds);

	TArray<FVenueDemandEntry> DeferredDemands;
	const TArray<FVenueDemandEntry> SettlementDemands = BuildSettlementDemands(CurrentSimTimestampSeconds, DeferredDemands, ConsumeResidentFilter);
	RemainingDemands = MoveTemp(DeferredDemands);
	float TotalDemand = 0.0f;
	for (const FVenueDemandEntry& Demand : SettlementDemands)
	{
		TotalDemand += FMath::Max(0.0f, Demand.Quantity);
		if (IsValid(Demand.Customer.Get()))
		{
			ProcessedConsumeResidents.Add(Demand.Customer);
		}
	}

	const float EffectiveEmployeeCount = static_cast<float>(GetCurrentEmployeeCount());
	float SettlementOutput = bCanProduceThisSettlement && !bMarketSaleOnly
		? DeltaTimeHours * (EconomyParams.Q0 + EconomyParams.Q1 * EffectiveEmployeeCount)
		: 0.0f;
	if (MarketProfile.IsSet())
	{
		const float Space = FMath::Max(0.0f, MarketProfile->TargetStock - PreviousInventory);
		SettlementOutput = FMath::Clamp(SettlementOutput, 0.0f, Space);
		if (EconomyParams.C1 > 0)
			SettlementOutput = FMath::Min(SettlementOutput, FMath::Max(0.0f, GetEffectiveBalance()) / EconomyParams.C1);
	}
	const float SettlementCost = bCanProduceThisSettlement && !bMarketSaleOnly
		? DeltaTimeHours * (EconomyParams.C0 + (MarketProfile.IsSet() ? 0.0f : CalculateTotalHourlyEmployeeWage())) + EconomyParams.C1 * SettlementOutput
		: 0.0f;

	float AvailableInventory = RuntimeState.Inventory + SettlementOutput;
	float SoldQuantity = 0.0f;
	float Revenue = 0.0f;
	const FResidentStateDelta BenefitDelta = BuildCustomerBenefitDelta();

	for (const FVenueDemandEntry& Demand : SettlementDemands)
	{
		AActor* Customer = Demand.Customer.Get();
		if (!TongSimResidentActorUtils::GetResidentState(Customer))
		{
			AvailableInventory += FMath::Max(0.0f, Demand.Quantity);
			EmitVenueDebug(
				GetWorld(),
				TEXT("ReservedInventoryReleased"),
				FString::Printf(TEXT("Released reserved inventory %s because resident became invalid before consume settlement."), *FormatVenueDisplayNumber(Demand.Quantity)),
				this,
				Customer,
				TEXT("InventoryRelease"),
				FMath::Max(0.0f, Demand.Quantity),
				0.0f);
			continue;
		}

		const float RequestedQuantity = FMath::Max(0.0f, Demand.Quantity);
		if (RequestedQuantity <= 0.0f)
		{
			continue;
		}

		FEconomyConsumeTransaction ConsumeTransaction;
		ConsumeTransaction.Venue = this;
		ConsumeTransaction.Resident = Customer;
		ConsumeTransaction.RequestedQuantity = RequestedQuantity;
		// Stock was reserved on acceptance; settle only this request's own reserved quantity.
		ConsumeTransaction.AvailableInventory = RequestedQuantity;
		ConsumeTransaction.UnitPrice = Demand.ReservedPromotionUnitPrice >= 0.0f
			? Demand.ReservedPromotionUnitPrice : RuntimeState.Price;
		ConsumeTransaction.EnergyGainPerUnit = BenefitDelta.EnergyGainDelta;
		ConsumeTransaction.MoodGainPerUnit = BenefitDelta.MoodGainDelta;
		ConsumeTransaction.HealthGainPerUnit = BenefitDelta.HealthDelta;
		ConsumeTransaction.bWealthAlreadyCharged = true;

		FEconomyConsumeTransactionResult ConsumeResult;
		const bool bCommitted = EconomySubsystem->CommitConsumeTransaction(ConsumeTransaction, ConsumeResult);

		if (!bCommitted)
		{
			AvailableInventory += RequestedQuantity;
			EmitVenueDebug(
				GetWorld(),
				TEXT("ConsumeSettlementFailed"),
				FString::Printf(TEXT("Consume settlement failed for requested quantity %s. Released reserved inventory back to venue."), *FormatVenueDisplayNumber(RequestedQuantity)),
				this,
				Customer,
				TEXT("ConsumeFailed"),
				RequestedQuantity,
				ConsumeTransaction.UnitPrice * RequestedQuantity);
			continue;
		}

		SoldQuantity += ConsumeResult.FulfilledQuantity;
		Revenue += ConsumeResult.SpentAmount;
		if (ConsumeResult.RemainingInventory > 0.0f)
		{
			AvailableInventory += ConsumeResult.RemainingInventory;
			EmitVenueDebug(
				GetWorld(),
				TEXT("ReservedInventoryReleased"),
				FString::Printf(TEXT("Settled %s and released remaining reserved inventory %s back to venue."), *FormatVenueDisplayNumber(ConsumeResult.FulfilledQuantity), *FormatVenueDisplayNumber(ConsumeResult.RemainingInventory)),
				this,
				Customer,
				TEXT("InventoryRelease"),
				ConsumeResult.RemainingInventory,
				0.0f);
		}
	}

	PendingDemands = MoveTemp(RemainingDemands);
	for (const TWeakObjectPtr<AActor>& ResidentPtr : ProcessedConsumeResidents)
	{
		AActor* Resident = ResidentPtr.Get();
		if (!TongSimResidentActorUtils::GetResidentState(Resident))
		{
			continue;
		}

		const bool bStillHasPendingDemand = PendingDemands.ContainsByPredicate(
			[Resident](const FVenueDemandEntry& Entry)
			{
				return Entry.Customer == Resident;
			});
		if (bStillHasPendingDemand)
		{
			continue;
		}

		const EVenueResidentActionType* CurrentAction = ResidentActionSelections.Find(ResidentPtr);
		const int64* AutoIdleDeadline = ResidentActionAutoIdleDeadlines.Find(ResidentPtr);
		if (CurrentAction &&
			*CurrentAction == EVenueResidentActionType::Consume &&
			!AutoIdleDeadline)
		{
			SetResidentActionSelection(Resident, EVenueResidentActionType::Idle);
		}
	}

	FEconomyVenueSettlementSummary Summary;
	Summary.Venue = this;
	Summary.PreviousInventory = PreviousInventory;
	Summary.PreviousBalance = MarketProfile.IsSet() ? GetEffectiveBalance() + MarketPayrollSinceSettlement : PreviousBalance;
	Summary.Demand = TotalDemand;
	Summary.Sales = SoldQuantity;
	Summary.Output = SettlementOutput;
	Summary.Cost = SettlementCost + MarketPayrollSinceSettlement;
	MarketPayrollSinceSettlement = 0;
	Summary.Revenue = Revenue;
	Summary.NewInventory = FMath::Max(0.0f, AvailableInventory);
	EconomySubsystem->CommitVenueSettlementSummary(Summary);
}

// Accumulate wages and work costs until tau expires or the action ends, then apply them together.
void ATongSimVenueAgent::ApplyWorkSettlement(int64 CurrentSimTimestampSeconds)
{
	for (const auto& Entry : ResidentActionSelections)
	{
		AActor* Resident = Entry.Key.Get();
		if (!IsResidentPresentForActionSettlement(Resident, EVenueResidentActionType::Work))
		{
			continue;
		}

		const FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentState(Resident);
		if (!ResidentState)
		{
			continue;
		}

		const EVenueResidentActionType* CurrentAction = ResidentActionSelections.Find(TWeakObjectPtr<AActor>(Resident));
		if (!CurrentAction || *CurrentAction != EVenueResidentActionType::Work)
		{
			continue;
		}

		const int64* AutoIdleDeadline = ResidentActionAutoIdleDeadlines.Find(TWeakObjectPtr<AActor>(Resident));
		if (AutoIdleDeadline && *AutoIdleDeadline < CurrentSimTimestampSeconds)
		{
			continue;
		}

		const FResidentStateDelta WorkBenefitDelta = BuildWorkBenefitDelta(GetSettlementDurationHours());
		FResidentStateDelta DeferredDelta = WorkBenefitDelta;

		if (ResidentState->Energy.CurrentValue <= KINDA_SMALL_NUMBER || ResidentState->Mood.CurrentValue <= KINDA_SMALL_NUMBER)
		{
			DeferredDelta.HealthCostDelta += 5.0f * GetSettlementDurationHours();
		}

		const TWeakObjectPtr<AActor> ResidentKey(Resident);
		const ETongSimRoleId* Job = ResidentWorkJobSelections.Find(ResidentKey);

		if (!Job)
		{
			continue;
		}

		const FTongSimRole* TargetRole = Roles.FindByPredicate(
			[Job](const FTongSimRole& Item)
			{
				return Item.Id == *Job;
			});

		if (!TargetRole)
		{
			continue;
		}

		const float HourlyWage = CalculateHourlyWageForResident(Resident, *TargetRole);
		DeferredDelta.IncomeDelta = MarketProfile.IsSet() ? 0.0f : HourlyWage * GetSettlementDurationHours();

		AccumulateResidentDeferredActionDelta(Resident, DeferredDelta);
	}
}

void ATongSimVenueAgent::ApplyRestSettlement(int64 CurrentSimTimestampSeconds)
{
	// Rest, like Work, accumulates pending changes each cycle instead of applying them immediately.
	const FResidentStateDelta RestBenefitDelta = BuildRestBenefitDelta(GetSettlementDurationHours());
	if (RestBenefitDelta.EnergyGainDelta == 0.0f &&
		RestBenefitDelta.MoodGainDelta == 0.0f &&
		RestBenefitDelta.EnergyDelta == 0.0f &&
		RestBenefitDelta.MoodDelta == 0.0f &&
		RestBenefitDelta.ExpenseDelta == 0.0f &&
		RestBenefitDelta.IncomeDelta == 0.0f &&
		RestBenefitDelta.EnergyCostDelta == 0.0f &&
		RestBenefitDelta.MoodCostDelta == 0.0f)
	{
		return;
	}

	for (const auto& Entry : ResidentActionSelections)
	{
		AActor* Resident = Entry.Key.Get();
		if (!IsResidentPresentForActionSettlement(Resident, EVenueResidentActionType::Rest))
		{
			continue;
		}

		const FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentState(Resident);
		if (!ResidentState)
		{
			continue;
		}

		const TWeakObjectPtr<AActor> ResidentPtr(Resident);
		const EVenueResidentActionType* CurrentAction = ResidentActionSelections.Find(ResidentPtr);
		if (!CurrentAction || *CurrentAction != EVenueResidentActionType::Rest)
		{
			continue;
		}

		const int64* AutoIdleDeadline = ResidentActionAutoIdleDeadlines.Find(ResidentPtr);
		if (AutoIdleDeadline && *AutoIdleDeadline < CurrentSimTimestampSeconds)
		{
			continue;
		}

		if (ResidentState->Wealth.CurrentValue <= 0.0f)
		{
			continue;
		}

		AccumulateResidentDeferredActionDelta(Resident, RestBenefitDelta);
	}
}

TArray<FVenueDemandEntry> ATongSimVenueAgent::BuildSettlementDemands(int64 CurrentSimTimestampSeconds, TArray<FVenueDemandEntry>& OutDeferredDemands, const TSet<TWeakObjectPtr<AActor>>* ConsumeResidentFilter) const
{
	TArray<FVenueDemandEntry> Result;
	Result.Reserve(PendingDemands.Num());
	OutDeferredDemands.Reset();
	OutDeferredDemands.Reserve(PendingDemands.Num());

	for (const FVenueDemandEntry& PendingDemand : PendingDemands)
	{
		FVenueDemandEntry Demand = PendingDemand;

		if (ConsumeResidentFilter)
		{
			AActor* Customer = Demand.Customer.Get();
			if (Customer && !ConsumeResidentFilter->Contains(TWeakObjectPtr<AActor>(Customer)))
			{
				OutDeferredDemands.Add(Demand);
				continue;
			}
		}

		if (Demand.RequestedAtSimTimestampSeconds < 0)
		{
			Demand.RequestedAtSimTimestampSeconds = CurrentSimTimestampSeconds;
		}

		const double ElapsedSimSeconds = static_cast<double>(CurrentSimTimestampSeconds - Demand.RequestedAtSimTimestampSeconds);
		if (ElapsedSimSeconds >= FMath::Max(0.0, static_cast<double>(Demand.TauSimSeconds)))
		{
			Result.Add(Demand);
		}
		else
		{
			OutDeferredDemands.Add(Demand);
		}
	}
	return Result;
}

// Entering a service area updates the display without changing the resident's action state.
void ATongSimVenueAgent::HandleResidentEntered(AActor* Resident)
{
	(void)Resident;
	UpdateInfoText();
}

void ATongSimVenueAgent::HandleResidentExited(AActor* Resident)
{
	const TWeakObjectPtr<AActor> ResidentKey(Resident);
	const EVenueResidentActionType CurrentAction = ResidentActionSelections.FindRef(ResidentKey);
	if (HasClaimedInteractionObjectForAction(Resident, CurrentAction, false))
	{
		return;
	}

	ClearResidentInteractionState(Resident);
	UpdateInfoText();
}

void ATongSimVenueAgent::HandleSimTimeUpdated(const FSimDateTime& NewTime)
{
	if (!HasAuthority())
	{
		return;
	}

	if (TimeManagerCache.IsValid())
	{
		const uint64 CurrentManualTimeSetSerial = TimeManagerCache->GetManualTimeSetSerial();
		if (CurrentManualTimeSetSerial != LastObservedManualTimeSetSerial)
		{
			LastObservedManualTimeSetSerial = CurrentManualTimeSetSerial;
			return;
		}
	}

	const int64 Now = ToSimTimestampSeconds(NewTime);
	if (!ActivePromotionId.IsEmpty() && Now >= PromotionExpiresAt)
	{
		ActivePromotionId.Reset();
		UpdateInfoText();
	}
	ProcessResidentActionAutoIdle(Now);
}

// Reserve stock and enqueue FIFO demand; this helper does not change resident wealth or gains.
void ATongSimVenueAgent::AddConsumptionDemandForResident(AActor* Resident, float Quantity, float TauSimSeconds)
{
	(void)TauSimSeconds;
	const float UnitPrice = GetEffectivePrice();
	ReserveConsumptionDemand(Resident, Quantity, UnitPrice, UnitPrice < RuntimeState.Price ? UnitPrice : -1.0f);
}

void ATongSimVenueAgent::ReserveConsumptionDemand(AActor* Resident, float Quantity, float UnitPrice, float PromotionUnitPrice)
{
	if (!TongSimResidentActorUtils::GetResidentState(Resident) || Quantity <= 0.0f)
	{
		return;
	}

	const float ReservedQuantity = FMath::Min(
		FMath::Max(0.0f, Quantity),
		FMath::Max(0.0f, RuntimeState.Inventory));
	if (ReservedQuantity <= 0.0f)
	{
		return;
	}

	RuntimeState.Inventory = FMath::Max(0.0f, RuntimeState.Inventory - ReservedQuantity);

	FVenueDemandEntry& Demand = PendingDemands.AddDefaulted_GetRef();
	Demand.Customer = Resident;
	Demand.RequestedAtSimTimestampSeconds = BuildCurrentSimTimestampSeconds(GetWorld());
	if (Demand.RequestedAtSimTimestampSeconds < 0)
	{
		Demand.RequestedAtSimTimestampSeconds = FMath::Max<int64>(0, LastProductionSettlementTimestampSeconds);
	}
	Demand.Quantity = ReservedQuantity;
	Demand.TauSimSeconds = ConsumeActionTauSimSeconds;
	Demand.ReservedPromotionUnitPrice = MarketProfile.IsSet() ? UnitPrice : PromotionUnitPrice;
	EmitVenueDebug(
		GetWorld(),
		TEXT("DemandCreated"),
		FString::Printf(TEXT("Resident requested quantity %s at price %s with fixed continue_time %s seconds. Reserved quantity %s immediately."), *FormatVenueDisplayNumber(Quantity), *FString::SanitizeFloat(UnitPrice, 0), *FormatVenueDisplayNumber(Demand.TauSimSeconds), *FormatVenueDisplayNumber(ReservedQuantity)),
		this,
		Resident,
		TEXT("ConsumeIntent"),
		ReservedQuantity,
		UnitPrice * ReservedQuantity);
	UpdateInfoText();
}

TArray<AActor*> ATongSimVenueAgent::GetResidentsInServiceArea() const
{
	return ServiceZone ? ServiceZone->GetResidentsInZone() : TArray<AActor*>();
}

bool ATongSimVenueAgent::IsEligibleResident(const AActor* Resident) const
{
	if (!TongSimResidentActorUtils::IsSupportedResidentActor(Resident))
	{
		return false;
	}

	return EligibleCustomerTypes.Contains(static_cast<ECharacterType>(TongSimResidentActorUtils::GetResidentType(Resident)));
}

int32 ATongSimVenueAgent::GetCurrentEmployeeCount() const
{
	return CountActiveWorkResidents();
}

// Both active workers and off-shift employees who have not resigned occupy hiring slots.
int32 ATongSimVenueAgent::GetAvailableHiringSlotCount() const
{
	return FMath::Max(0, RuntimeState.MaxEmployees - GetCurrentEmployeeCount() - CountOffDutyEmployees());
}

bool ATongSimVenueAgent::IsEmployedHere(const ATongSimCrowdAgent* Resident) const
{
	return IsValid(Resident) && Resident->bAutonomousEmployment && Resident->States.EmploymentVenueId == GetVenueIdentifier();
}

int32 ATongSimVenueAgent::CountOffDutyEmployees(ETongSimRoleId JobFilter) const
{
	int32 Count = 0;
	for (const auto& Employee : HiredResidents)
	{
		ATongSimCrowdAgent* Worker = Employee.Get();
		if (IsEmployedHere(Worker) && Worker->States.Health.CurrentValue > 0.0f &&
			(JobFilter == ETongSimRoleId::None || Worker->Job == JobFilter) && !ResidentWorkJobSelections.Contains(Worker))
		{
			++Count;
		}
	}
	return Count;
}

bool ATongSimVenueAgent::HasOpenEmploymentDemand() const
{
	return GetEffectiveBalance() > 0.0f && GetAvailableHiringSlotCount() > 0;
}

FResidentStateDelta ATongSimVenueAgent::BuildCustomerBenefitDelta() const
{
	FResidentStateDelta Delta;
	Delta.EnergyGainDelta = CustomerEnergyGainPerUnit;
	Delta.MoodGainDelta = CustomerMoodGainPerUnit;
	Delta.HealthDelta = CustomerHealthGainPerUnit;

	return Delta;
}

FResidentStateDelta ATongSimVenueAgent::BuildRestBenefitDelta(float DeltaSimHours) const
{
	FResidentStateDelta Delta;
	Delta.EnergyGainDelta = RestEnergyGain * DeltaSimHours;
	Delta.MoodGainDelta = RestMoodGain * DeltaSimHours;
	Delta.HealthDelta = RestHealthGain * DeltaSimHours;
	Delta.ExpenseDelta = FMath::Max(0.0f, RestMoneyCostPerSettlement) * DeltaSimHours;

	return Delta;
}

bool ATongSimVenueAgent::IsResidentPresentForActionSettlement(AActor* Resident, EVenueResidentActionType ActionType) const
{
	if (!IsValid(Resident))
	{
		return false;
	}

	if (ServiceZone && ServiceZone->HasResident(Resident))
	{
		return true;
	}

	// VR may use a venue's interaction object outside its service-zone trigger.
	// Keep NPC eligibility unchanged and reuse the existing occupancy check.
	return Resident->IsA<ATongSimVRCharacterAgent>() &&
		HasClaimedInteractionObjectForAction(Resident, ActionType, true);
}

int32 ATongSimVenueAgent::CountActiveWorkResidents() const
{
	int32 ActiveWorkerCount = 0;
	for (const TPair<TWeakObjectPtr<AActor>, EVenueResidentActionType>& Pair : ResidentActionSelections)
	{
		AActor* Resident = Pair.Key.Get();
		if (!IsValid(Resident) || Pair.Value != EVenueResidentActionType::Work)
		{
			continue;
		}

		if (IsResidentPresentForActionSettlement(Resident, EVenueResidentActionType::Work))
		{
			++ActiveWorkerCount;
		}
	}

	return ActiveWorkerCount;
}

FResidentStateDelta ATongSimVenueAgent::BuildWorkBenefitDelta(float DeltaSimHours) const
{
	FResidentStateDelta Delta;
	Delta.EnergyCostDelta = FMath::Max(0.0f, WorkEnergyCostPerSettlement) * DeltaSimHours;
	Delta.MoodCostDelta = FMath::Max(0.0f, WorkMoodCostPerSettlement) * DeltaSimHours;

	return Delta;
}

bool ATongSimVenueAgent::CanResidentWorkInRole(
	const AActor* Resident,
	const FTongSimRole& TargetRole,
	FString& OutFailureReason) const
{
	OutFailureReason.Reset();

	const FResidentAbilityProfile* AbilityProfile = TongSimResidentActorUtils::GetResidentAbilityProfile(Resident);
	if (!AbilityProfile)
	{
		OutFailureReason = TEXT("Only CrowdAgent or VRCharacterAgent residents can be checked for job eligibility.");
		return false;
	}

	const FTongSimRoleRequirement& Requirement = TargetRole.Requirement;
	const FResidentAbilityProfile& Ability = *AbilityProfile;
	TArray<FString> FailureReasons;

	const auto AppendNumericRequirementFailure = [&FailureReasons](
		const TCHAR* Label,
		int32 CurrentValue,
		int32 RequiredValue)
	{
		if (CurrentValue < RequiredValue)
		{
			FailureReasons.Add(FString::Printf(
				TEXT("Insufficient %s (current %d, required %d)"),
				Label,
				CurrentValue,
				RequiredValue));
		}
	};

	if (Requirement.Skill != ETongSimSkillId::Others && Ability.Skill != Requirement.Skill)
	{
		const UEnum* SkillEnum = StaticEnum<ETongSimSkillId>();
		const FString CurrentSkillName = SkillEnum
			? SkillEnum->GetNameStringByValue(static_cast<int64>(Ability.Skill))
			: FString::FromInt(static_cast<int32>(Ability.Skill));
		const FString RequiredSkillName = SkillEnum
			? SkillEnum->GetNameStringByValue(static_cast<int64>(Requirement.Skill))
			: FString::FromInt(static_cast<int32>(Requirement.Skill));

		FailureReasons.Add(FString::Printf(
			TEXT("Skill mismatch (current %s, required %s)"),
			*CurrentSkillName,
			*RequiredSkillName));
	}

	AppendNumericRequirementFailure(TEXT("Education level"), TongSimResidentActorUtils::GetResidentEducationLevel(Resident), Requirement.Edu);
	AppendNumericRequirementFailure(TEXT("Physical ability"), Ability.PhysicalAbility, Requirement.Physical);
	AppendNumericRequirementFailure(TEXT("Cognitive ability"), Ability.CognitiveAbility, Requirement.Cognitive);
	AppendNumericRequirementFailure(TEXT("Social ability"), Ability.SocialAbility, Requirement.Social);
	AppendNumericRequirementFailure(TEXT("Service/empathy ability"), Ability.ServiceAbility, Requirement.Empathy);
	AppendNumericRequirementFailure(TEXT("Professional ability"), Ability.ProfessionalAbility, Requirement.Professional);
	AppendNumericRequirementFailure(TEXT("Creativity"), Ability.Creativity, Requirement.Creativity);

	if (FailureReasons.Num() > 0)
	{
		const UEnum* RoleEnum = StaticEnum<ETongSimRoleId>();
		const FString RoleName = RoleEnum
			? RoleEnum->GetNameStringByValue(static_cast<int64>(TargetRole.Id))
			: FString::FromInt(static_cast<int32>(TargetRole.Id));

		OutFailureReason = FString::Printf(
			TEXT("Requirements for job %s are not met: %s."),
			*RoleName,
			*FString::Join(FailureReasons, TEXT("; ")));
		return false;
	}

	return true;
}

void ATongSimVenueAgent::ApplyDefaultCustomerBenefitPerUnitForServiceType()
{
	CustomerHealthGainPerUnit = 0.0f;
	RestHealthGain = 0.0f;
	RestMoneyCostPerSettlement = 0.0f;

	switch (ServiceType)
	{
	case EVenueServiceType::FastFood:
	case EVenueServiceType::ChaChaanTeng:
		CustomerEnergyGainPerUnit = 15.0f;
		CustomerMoodGainPerUnit = 4.0f;
		RestEnergyGain = 2.0f;
		RestMoodGain = 2.0f;
		break;
	case EVenueServiceType::HotelFood:
	case EVenueServiceType::Hotel:
		CustomerEnergyGainPerUnit = 15.0f;
		CustomerMoodGainPerUnit = 6.0f;
		RestEnergyGain = 10.0f;
		RestMoodGain = 8.0f;
		break;
	case EVenueServiceType::FruitMarket:
		CustomerEnergyGainPerUnit = 10.0f;
		CustomerMoodGainPerUnit = 2.0f;
		RestEnergyGain = 1.0f;
		RestMoodGain = 1.0f;
		break;
	case EVenueServiceType::ConvenientStore:
		CustomerEnergyGainPerUnit = 8.0f;
		CustomerMoodGainPerUnit = 2.0f;
		RestEnergyGain = 1.0f;
		RestMoodGain = 1.0f;
		break;
	case EVenueServiceType::Supermarket:
		CustomerEnergyGainPerUnit = 6.0f;
		CustomerMoodGainPerUnit = 3.0f;
		RestEnergyGain = 1.0f;
		RestMoodGain = 1.0f;
		break;
	case EVenueServiceType::Cafe:
		CustomerEnergyGainPerUnit = 5.0f;
		CustomerMoodGainPerUnit = 6.0f;
		RestEnergyGain = 4.0f;
		RestMoodGain = 6.0f;
		break;
	case EVenueServiceType::SkewerShop:
		CustomerEnergyGainPerUnit = 12.0f;
		CustomerMoodGainPerUnit = 5.0f;
		RestEnergyGain = 2.0f;
		RestMoodGain = 3.0f;
		break;
	case EVenueServiceType::LuosifenShop:
		CustomerEnergyGainPerUnit = 13.0f;
		CustomerMoodGainPerUnit = 4.0f;
		RestEnergyGain = 2.0f;
		RestMoodGain = 2.0f;
		break;
	case EVenueServiceType::MassageParlor:
		CustomerEnergyGainPerUnit = 2.0f;
		CustomerMoodGainPerUnit = 12.0f;
		RestEnergyGain = 8.0f;
		RestMoodGain = 14.0f;
		break;
	case EVenueServiceType::Park:
		CustomerEnergyGainPerUnit = 4.0f;
		CustomerMoodGainPerUnit = 10.0f;
		RestEnergyGain = 6.0f;
		RestMoodGain = 12.0f;
		break;
	case EVenueServiceType::Lawn:
		CustomerEnergyGainPerUnit = 3.0f;
		CustomerMoodGainPerUnit = 8.0f;
		RestEnergyGain = 5.0f;
		RestMoodGain = 10.0f;
		break;
	case EVenueServiceType::Square:
		CustomerEnergyGainPerUnit = 2.0f;
		CustomerMoodGainPerUnit = 5.0f;
		RestEnergyGain = 2.0f;
		RestMoodGain = 4.0f;
		break;
	case EVenueServiceType::BasketballCourt:
		CustomerEnergyGainPerUnit = 8.0f;
		CustomerMoodGainPerUnit = 8.0f;
		RestEnergyGain = 5.0f;
		RestMoodGain = 7.0f;
		break;
	case EVenueServiceType::OfficeGarden:
		CustomerEnergyGainPerUnit = 3.0f;
		CustomerMoodGainPerUnit = 6.0f;
		RestEnergyGain = 4.0f;
		RestMoodGain = 7.0f;
		break;
	case EVenueServiceType::SportsGround:
		CustomerEnergyGainPerUnit = 10.0f;
		CustomerMoodGainPerUnit = 7.0f;
		RestEnergyGain = 5.0f;
		RestMoodGain = 6.0f;
		break;
	case EVenueServiceType::Hospital:
		CustomerEnergyGainPerUnit = 6.0f;
		CustomerMoodGainPerUnit = 2.0f;
		RestEnergyGain = 7.0f;
		RestMoodGain = 3.0f;
		break;
	case EVenueServiceType::Pharmacy:
		CustomerEnergyGainPerUnit = 4.0f;
		CustomerMoodGainPerUnit = 1.0f;
		RestEnergyGain = 1.0f;
		RestMoodGain = 1.0f;
		break;
	case EVenueServiceType::ActivityCenter:
		CustomerEnergyGainPerUnit = 4.0f;
		CustomerMoodGainPerUnit = 9.0f;
		RestEnergyGain = 5.0f;
		RestMoodGain = 11.0f;
		break;
	case EVenueServiceType::Apartment:
		CustomerEnergyGainPerUnit = 6.0f;
		CustomerMoodGainPerUnit = 6.0f;
		RestEnergyGain = 9.0f;
		RestMoodGain = 8.0f;
		break;
	case EVenueServiceType::Villa:
		CustomerEnergyGainPerUnit = 8.0f;
		CustomerMoodGainPerUnit = 7.0f;
		RestEnergyGain = 10.0f;
		RestMoodGain = 9.0f;
		break;
	case EVenueServiceType::VocationalSchool:
	case EVenueServiceType::School:
		CustomerEnergyGainPerUnit = 1.0f;
		CustomerMoodGainPerUnit = 2.0f;
		RestEnergyGain = 2.0f;
		RestMoodGain = 2.0f;
		break;
	case EVenueServiceType::Logistics:
	case EVenueServiceType::ReliefCenter:
	case EVenueServiceType::RepairCenter:
	case EVenueServiceType::ParcelStation:
	case EVenueServiceType::ParcelLockerArea:
	case EVenueServiceType::ChinaMobile:
	case EVenueServiceType::BikeShedZone1:
	case EVenueServiceType::BikeShedZone2:
	case EVenueServiceType::ParkingLot:
	case EVenueServiceType::Office:
	default:
		CustomerEnergyGainPerUnit = 0.0f;
		CustomerMoodGainPerUnit = 1.0f;
		RestEnergyGain = 1.0f;
		RestMoodGain = 1.0f;
		break;
	}
}

void ATongSimVenueAgent::ApplySuggestedInitialBalanceIfUsingLegacyDefault()
{
	if (!FMath::IsNearlyEqual(RuntimeState.Balance, LegacyVenueInitialBalanceDefault))
	{
		return;
	}

	RuntimeState.Balance = EconomyParams.ComputeSuggestedInitialBalanceForThreeDays();
}

void ATongSimVenueAgent::ApplyFixedBalanceIfWithoutExternalLLM()
{
	if (!UsesFiniteBalance())
	{
		RuntimeState.Balance = VenueBalanceWithoutExternalLLM;
	}
}

FString ATongSimVenueAgent::GetConsumableDisplayName() const
{
	if (MarketProfile.IsSet())
		return MarketProfile->Product;
	switch (ServiceType)
	{
	case EVenueServiceType::FruitMarket:
		return TEXT("Apples, pears, peaches, bananas, watermelons, grapes");
	case EVenueServiceType::ConvenientStore:
		return TEXT("Bento boxes, rice balls, drinks, snacks, daily necessities");
	case EVenueServiceType::Supermarket:
		return TEXT("Daily necessities, grains and cooking oil, drinks, snacks, cleaning supplies");
	case EVenueServiceType::Cafe:
		return TEXT("Coffee, lattes, sandwiches, cakes, light meal sets");
	case EVenueServiceType::ChaChaanTeng:
		return TEXT("Pineapple buns, milk tea, wonton noodles, roast meat rice, Hong Kong cafe meal sets");
	case EVenueServiceType::SkewerShop:
		return TEXT("Lamb skewers, chicken wings, grilled vegetables, grilled sausages, barbecue sets");
	case EVenueServiceType::LuosifenShop:
		return TEXT("Snail rice noodles, extra-spicy snail rice noodles, snail rice noodles with fried egg, braised snacks");
	case EVenueServiceType::MassageParlor:
		return TEXT("Massage, essential oil back massage, foot therapy, shoulder and neck therapy, acupuncture");
	case EVenueServiceType::Park:
		return TEXT("Walking, morning exercise, bench rest, lawn activities");
	case EVenueServiceType::BasketballCourt:
		return TEXT("Basketball training, shooting practice, half-court games, fitness activities");
	case EVenueServiceType::OfficeGarden:
		return TEXT("Garden maintenance, pruning, landscaping patrols, park leisure services");
	case EVenueServiceType::Hotel:
		return TEXT("Guest rooms, reception, breakfast, housekeeping, luggage storage");
	case EVenueServiceType::Hospital:
		return TEXT("Outpatient consultations, nursing, physical examinations, emergency care, rehabilitation guidance");
	case EVenueServiceType::Pharmacy:
		return TEXT("Cold medicine, fever reducers, adhesive bandages, vitamins, common prescription medicine");
	case EVenueServiceType::RepairCenter:
		return TEXT("Phone repair, computer repair, appliance inspection and repair, parts replacement");
	case EVenueServiceType::VocationalSchool:
		return TEXT("Vocational training, practical courses, certification tutoring, career guidance");
	case EVenueServiceType::School:
		return TEXT("Classes, after-school tutoring, laboratory practice, campus teaching services");
	case EVenueServiceType::ParcelStation:
		return TEXT("Parcel shipping, package sorting, pickup notifications, return and exchange shipping");
	case EVenueServiceType::ChinaMobile:
		return TEXT("Mobile plans, data packages, broadband registration, SIM card replacement, phone credit top-ups");
	case EVenueServiceType::Office:
		return TEXT("Business analysis, software development, document processing, administration");
	case EVenueServiceType::ActivityCenter:
		return TEXT("Club activities, cultural and sports classes, board and card games, community lectures");
	case EVenueServiceType::Apartment:
		return TEXT("Apartment accommodation, room rest, property maintenance requests, daily living services");
	default:
		return TEXT("Services");
	}
}

	TArray<FVenueResidentActionOption> ATongSimVenueAgent::BuildActionOptionsForResident(const AActor* Resident) const
	{
		const bool bResidentValid = IsValid(Resident);
		const bool bResidentInside = bResidentValid && ServiceZone && ServiceZone->HasResident(const_cast<AActor*>(Resident));
		const bool bResidentIdle = bResidentValid && TongSimResidentActorUtils::GetResidentActionState(Resident) == EResidentActionState::Idle;
		const bool bVenueOpen =
			ServiceZone &&
			TimeManagerCache.IsValid() &&
			ServiceZone->IsZoneActiveAtTime(TimeManagerCache->GetFloatSimTime());
		const bool bCanConsume =
			bVenueOpen &&
			bAllowConsumeAction &&
			MaxConsumeQuantityPerAction > 0.0f &&
			bResidentInside &&
			bResidentIdle &&
			IsEligibleResident(Resident) &&
			RuntimeState.Price >= 0.0f;
		const ATongSimCrowdAgent* Worker = Cast<ATongSimCrowdAgent>(Resident);
		bool bCanWork =
			bVenueOpen &&
			bAllowWorkAction &&
			bResidentInside &&
			bResidentIdle &&
			bResidentValid &&
			static_cast<ECharacterType>(TongSimResidentActorUtils::GetResidentType(Resident)) == ECharacterType::Worker;
		if (bCanWork && Worker && Worker->bAutonomousEmployment)
		{
			TArray<FVenueJobOpening> Offers;
			AppendQualifiedJobOpenings(Worker, Offers);
			const bool bSeeking = Worker->IsSeekingEmployment();
			bCanWork = Offers.ContainsByPredicate([bSeeking](const FVenueJobOpening& Offer)
			{
				return bSeeking ? Offer.Vacancies > 0 : Offer.bCanStartShift;
			});
		}
		else if (bCanWork)
		{
			bCanWork = HasOpenEmploymentDemand();
		}
		const bool bCanRest = bVenueOpen && bAllowRestAction && bResidentInside && bResidentIdle;

	TArray<FVenueResidentActionOption> Options;

	FVenueResidentActionOption& Consume = Options.AddDefaulted_GetRef();
	Consume.ActionType = EVenueResidentActionType::Consume;
	Consume.Label = TEXT("A. Purchase goods");
	Consume.Description = !bVenueOpen
		? TEXT("The venue is outside operating hours; consumption is currently unavailable.")
		: (!bAllowConsumeAction
			? TEXT("Consumption is currently disabled at this venue.")
			: (MaxConsumeQuantityPerAction <= 0.0f
				? TEXT("No valid per-action consumption quantity limit is configured; a consumption request cannot be submitted.")
				: FString::Printf(TEXT("Purchase goods/services at the current unit price of %s. Each unit grants %s energy, %s mood, and %s health. Up to %s units per request, with a fixed wait of 600 seconds before economy subsystem settlement."), *FString::SanitizeFloat(GetEffectivePrice(), 0), *FormatVenueDisplayNumber(CustomerEnergyGainPerUnit), *FormatVenueDisplayNumber(CustomerMoodGainPerUnit), *FormatVenueDisplayNumber(CustomerHealthGainPerUnit), *FormatVenueDisplayNumber(MaxConsumeQuantityPerAction))));
	Consume.bAvailable = bCanConsume;

	FVenueResidentActionOption& Work = Options.AddDefaulted_GetRef();
	Work.ActionType = EVenueResidentActionType::Work;
	Work.Label = TEXT("B. Work here");
	Work.Description = !bVenueOpen
		? TEXT("The venue is outside operating hours; work is currently unavailable.")
		: (!bAllowWorkAction
			? TEXT("Work is currently disabled at this venue.")
			: (GetEffectiveBalance() <= 0.0f
				? TEXT("The venue has exhausted its balance and stopped production; no jobs are currently available.")
					: FString::Printf(TEXT("Work pays hourly wages and consumes an additional %s energy and %s mood per hour. Base wage: %s; actual wages depend on the job and Professional. These changes accumulate until continue_time expires or Work ends, then settle together instead of being posted each settlement cycle. Remaining vacancies: %d."), *FormatVenueDisplayNumber(WorkEnergyCostPerSettlement), *FormatVenueDisplayNumber(WorkMoodCostPerSettlement), *FormatVenueDisplayNumber(RuntimeState.Wage), GetAvailableHiringSlotCount())));
	if (MarketProfile.IsSet() && bVenueOpen && bAllowWorkAction && GetEffectiveBalance() > 0)
	{
		Work.Description = FString::Printf(TEXT("Job base rate: %.2f yuan/hour. Job offers include skill bonuses and are locked when work starts. Wages accrue by simulation time worked and are settled at shift end. Additional hourly costs: %s energy and %s mood. Remaining vacancies: %d."),
			RuntimeState.Wage, *FormatVenueDisplayNumber(WorkEnergyCostPerSettlement),
			*FormatVenueDisplayNumber(WorkMoodCostPerSettlement), GetAvailableHiringSlotCount());
	}
	Work.bAvailable = bCanWork;

	FVenueResidentActionOption& Rest = Options.AddDefaulted_GetRef();
	Rest.ActionType = EVenueResidentActionType::Rest;
	Rest.Label = TEXT("C. Rest here");
	Rest.Description = !bVenueOpen
		? TEXT("The venue is outside operating hours; rest is currently unavailable.")
		: (!bAllowRestAction
			? TEXT("Rest is currently disabled at this venue.")
			: FString::Printf(TEXT("This action remains effective only while wealth is greater than 0. Hourly gains: %s energy, %s mood, and %s health; additional hourly wealth cost: %s. These changes accumulate until continue_time expires or Rest ends, then settle together instead of being posted each settlement cycle."), *FormatVenueDisplayNumber(RestEnergyGain), *FormatVenueDisplayNumber(RestMoodGain), *FormatVenueDisplayNumber(RestHealthGain), *FormatVenueDisplayNumber(RestMoneyCostPerSettlement)));
	Rest.bAvailable = bCanRest;

	FVenueResidentActionOption& Idle = Options.AddDefaulted_GetRef();
	Idle.ActionType = EVenueResidentActionType::Idle;
	Idle.Label = TEXT("D. Wait here");
	Idle.Description = TEXT("Wait for venue information to update, then replan.");
	Idle.bAvailable = bResidentValid;

	FVenueResidentActionOption& Move = Options.AddDefaulted_GetRef();
	Move.ActionType = EVenueResidentActionType::Move;
	Move.Label = TEXT("E. Leave this venue");
	Move.Description = TEXT("If you decide not to interact with this venue, move elsewhere. This action does not use Venue interaction; call the external movement tool to reach your destination.");
	Move.bAvailable = bResidentValid;

	return Options;
}

FString ATongSimVenueAgent::GetVenueIdentifier() const
{
	return VenueId != "" ? VenueId : FString::FromInt(GetUniqueID());
}

int64 ATongSimVenueAgent::GetProductionIntervalInSimSeconds() const
{
	return FMath::Max<int64>(1, FMath::RoundToInt64(FMath::Max(0.0f, EconomyParams.DeltaT)));
}

bool ATongSimVenueAgent::TeleportResidentToInteractionObject(
	AActor* Resident,
	EVenueResidentActionType ActionType,
	ETongSimRoleId Job)
{
	const FName RoleTag = Job == ETongSimRoleId::None ? NAME_None : FName(*StaticEnum<ETongSimRoleId>()->GetNameStringByValue(static_cast<int64>(Job)));
	if (!IsValid(Resident) || TongSimResidentActorUtils::GetResidentActionState(Resident) != EResidentActionState::Idle)
	{
		return false;
	}

	ReleaseInteractionObjectForResident(Resident);
	TArray<TObjectPtr<AActor>> RoleMatchedWorkObjects;
	const TArray<TObjectPtr<AActor>>* InteractionObjects = nullptr;
	switch (ActionType)
	{
	case EVenueResidentActionType::Work:
		if (RoleTag.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("%s received a work request without a target job."), *VenueName);
			return false;
		}
		for (const TObjectPtr<AActor>& Candidate : WorkInteractionObjects)
		{
			AActor* CandidateActor = Candidate.Get();

			if (!IsValid(CandidateActor))
			{
				continue;
			}

			if (CandidateActor->ActorHasTag(RoleTag))
			{
				RoleMatchedWorkObjects.Add(Candidate);
			}
		}
		InteractionObjects = &RoleMatchedWorkObjects;
		break;
	case EVenueResidentActionType::Rest:
		InteractionObjects = &RestInteractionObjects;
		break;
	default:
		return false;
	}

	if (!InteractionObjects || InteractionObjects->Num() <= 0)
	{
		return false;
	}

	AActor* InteractionObject = nullptr;
	const bool bClaimedInteractionObject = TryClaimInteractionObject(Resident, *InteractionObjects, InteractionObject);
	if (!bClaimedInteractionObject || !IsValid(InteractionObject))
	{
		const FString ActionTypeText =
			ActionType == EVenueResidentActionType::Work
				? TEXT("Work")
				: (ActionType == EVenueResidentActionType::Rest ? TEXT("Rest") : TEXT("Unknown"));
		const FString FailureReason = !bClaimedInteractionObject
			? TEXT("TryClaimInteractionObject returned false")
			: TEXT("Claimed interaction object is invalid");

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Venue [%s] failed to claim interaction object for resident [%s] (AgentId=%d, ActionType=%s): %s"),
			*VenueName,
			*TongSimResidentActorUtils::GetResidentName(Resident),
			TongSimResidentActorUtils::GetResidentId(Resident),
			*ActionTypeText,
			*FailureReason);

		EmitVenueDebug(
			GetWorld(),
			TEXT("InteractionClaimFailed"),
			FString::Printf(
				TEXT("Failed to claim interaction object. ActionType=%s, Reason=%s."),
				*ActionTypeText,
				*FailureReason),
			this,
			Resident,
			TEXT("InteractionClaimFailed"));
		return false;
	}

	SetResidentActionSelection(Resident, ActionType);

	// Blueprint handlers position the resident and manage interaction animation and collision.
	switch (ActionType)
	{
	case EVenueResidentActionType::Work:
		TongSimResidentActorUtils::TriggerIsWorkEvent(Resident, InteractionObject);
		break;
	case EVenueResidentActionType::Rest:
		if (RestInteractionType == EVenueRestInteractionType::Lie)
		{
			TongSimResidentActorUtils::TriggerSleepEvent(Resident, InteractionObject);
		}
		else
		{
			TongSimResidentActorUtils::TriggerIsSitEvent(Resident, InteractionObject);
		}
		break;
	default:
		return false;
	}

	return true;
}

void ATongSimVenueAgent::PayMarketShift(AActor* Resident, int64 Now)
{
	FMarketShift* Shift = MarketShifts.Find(Resident);
	if (!Shift || !IsValid(Resident))
		return;
	const int64 Seconds = FMath::Clamp(Now, Shift->Start, Shift->End) - Shift->Start;
	const int64 HourlyCents = FMath::RoundToInt64(static_cast<double>(Shift->HourlyWage) * 100.0);
	const int64 TotalCents = FMath::RoundToInt64(static_cast<double>(HourlyCents) * Seconds / 3600.0);
	const int64 DueCents = TotalCents - Shift->PaidCents;
	if (DueCents <= 0)
		return;
	const float Amount = static_cast<float>(DueCents / 100.0);
	auto* Economy = GetWorld()->GetSubsystem<UTongSimEconomySubsystem>();
	if (Economy && Economy->CommitWageSettlement({this, Resident, Amount}))
	{
		Shift->PaidCents = TotalCents;
		RuntimeState.Balance -= Amount;
		MarketPayrollSinceSettlement += Amount;
	}
}

void ATongSimVenueAgent::ReleaseResidentWorkJob(AActor* Resident)
{
	if (!IsValid(Resident))
	{
		return;
	}

	const TWeakObjectPtr<AActor> ResidentKey(Resident);
	const ETongSimRoleId* Job = ResidentWorkJobSelections.Find(ResidentKey);
	if (MarketShifts.Contains(ResidentKey))
	{
		PayMarketShift(Resident, BuildCurrentSimTimestampSeconds(GetWorld()));
		MarketShifts.Remove(ResidentKey);
	}
	if (!Job)
	{
		return;
	}

	if (FTongSimRole* RoleItem = Roles.FindByPredicate(
		[Job](const FTongSimRole& Item)
		{
			return Item.Id == *Job;
		}))
	{
		RoleItem->CurrentCount = FMath::Max(0, RoleItem->CurrentCount - 1);
	}

	ResidentWorkJobSelections.Remove(ResidentKey);
}

void ATongSimVenueAgent::SetResidentActionSelection(AActor* Resident, EVenueResidentActionType ActionType)
{
	if (!IsValid(Resident))
	{
		return;
	}

	const TWeakObjectPtr<AActor> ResidentKey(Resident);
	const EVenueResidentActionType PreviousAction =
		ResidentActionSelections.FindRef(ResidentKey);

	if ((PreviousAction == EVenueResidentActionType::Work || PreviousAction == EVenueResidentActionType::Rest) &&
		PreviousAction != ActionType)
	{
		FlushResidentDeferredActionSettlement(Resident, PreviousAction);
	}

	if (ActionType != EVenueResidentActionType::Work && ActionType != EVenueResidentActionType::Rest)
	{
		ReleaseInteractionObjectForResident(Resident);
	}

	if (PreviousAction == EVenueResidentActionType::Consume && ActionType != EVenueResidentActionType::Consume)
	{
		TongSimResidentActorUtils::TriggerConsumeEndEvent(Resident);
	}

	if (PreviousAction != EVenueResidentActionType::Work && ActionType == EVenueResidentActionType::Work)
	{
		RuntimeState.CurrentEmployees = FMath::Min(RuntimeState.CurrentEmployees + 1, RuntimeState.MaxEmployees);
	}
	else if (PreviousAction == EVenueResidentActionType::Work && ActionType != EVenueResidentActionType::Work)
	{
		RuntimeState.CurrentEmployees = FMath::Max(0, RuntimeState.CurrentEmployees - 1);
		ReleaseResidentWorkJob(Resident);
	}

	ResidentActionSelections.FindOrAdd(ResidentKey) = ActionType;
	TongSimResidentActorUtils::SetResidentActionState(Resident, ToResidentActionState(ActionType));
}

void ATongSimVenueAgent::SetResidentActionAutoIdleDeadline(AActor* Resident, float TauSimSeconds)
{
	if (!IsValid(Resident))
	{
		return;
	}

	const TWeakObjectPtr<AActor> ResidentKey(Resident);
	if (TauSimSeconds <= 0.0f)
	{
		ResidentActionAutoIdleDeadlines.Remove(ResidentKey);
		return;
	}

	const int64 CurrentSimTimestampSeconds = BuildCurrentSimTimestampSeconds(GetWorld());
	if (CurrentSimTimestampSeconds < 0)
	{
		ResidentActionAutoIdleDeadlines.Remove(ResidentKey);
		return;
	}

	ResidentActionAutoIdleDeadlines.FindOrAdd(ResidentKey) =
		CurrentSimTimestampSeconds + static_cast<int64>(FMath::CeilToDouble(TauSimSeconds));
}

void ATongSimVenueAgent::ProcessResidentActionAutoIdle(int64 CurrentSimTimestampSeconds, bool bAllowImmediateConsumeSettlement)
{
	if (CurrentSimTimestampSeconds < 0 || ResidentActionAutoIdleDeadlines.Num() <= 0)
	{
		return;
	}

	TArray<TWeakObjectPtr<AActor>> ResidentsToIdle;
	TSet<TWeakObjectPtr<AActor>> ConsumeResidentsToSettle;
	bool bInteractionStateChanged = false;
	for (auto It = ResidentActionAutoIdleDeadlines.CreateIterator(); It; ++It)
	{
		const TWeakObjectPtr<AActor> ResidentPtr = It.Key();
		AActor* Resident = ResidentPtr.Get();
		if (!TongSimResidentActorUtils::GetResidentState(Resident))
		{
			ResidentDeferredActionDeltas.Remove(ResidentPtr);
			It.RemoveCurrent();
			continue;
		}

		if (CurrentSimTimestampSeconds < It.Value())
		{
			continue;
		}

		const EVenueResidentActionType* CurrentAction = ResidentActionSelections.Find(ResidentPtr);
		if (CurrentAction &&
			(*CurrentAction == EVenueResidentActionType::Consume ||
			 *CurrentAction == EVenueResidentActionType::Work ||
			 *CurrentAction == EVenueResidentActionType::Rest))
		{
			ResidentsToIdle.Add(ResidentPtr);

			if (*CurrentAction == EVenueResidentActionType::Consume)
			{
				ConsumeResidentsToSettle.Add(ResidentPtr);
			}
		}

		It.RemoveCurrent();
	}
	
	if (bAllowImmediateConsumeSettlement && ConsumeResidentsToSettle.Num() > 0)
	{
		RunVenueSettlement(CurrentSimTimestampSeconds, &ConsumeResidentsToSettle);
		if (!MarketProfile.IsSet())
			LastProductionSettlementTimestampSeconds = CurrentSimTimestampSeconds;
	}

	for (const TWeakObjectPtr<AActor>& ResidentPtr : ResidentsToIdle)
	{
		if (AActor* Resident = ResidentPtr.Get())
		{
			SetResidentActionSelection(Resident, EVenueResidentActionType::Idle);
			bInteractionStateChanged = true;
		}
	}

	if (bInteractionStateChanged)
	{
		UpdateInfoText();
	}
}

void ATongSimVenueAgent::CleanupStaleResidentInteractions()
{
	for (auto It = HiredResidents.CreateIterator(); It; ++It)
	{
		if (!IsEmployedHere(It->Get()))
		{
			It.RemoveCurrent();
		}
	}
	if (!ServiceZone || ResidentActionSelections.Num() <= 0)
	{
		return;
	}

	TArray<TWeakObjectPtr<AActor>> ResidentsToClear;
	for (const TPair<TWeakObjectPtr<AActor>, EVenueResidentActionType>& Pair : ResidentActionSelections)
	{
		AActor* Resident = Pair.Key.Get();
		if (!IsValid(Resident) || !TongSimResidentActorUtils::GetResidentState(Resident))
		{
			ResidentsToClear.Add(Pair.Key);
			continue;
		}

		if (!ServiceZone->HasResident(Resident) && !HasClaimedInteractionObjectForAction(Resident, Pair.Value, true))
		{
			ResidentsToClear.Add(Pair.Key);
		}
	}

	for (const TWeakObjectPtr<AActor>& ResidentPtr : ResidentsToClear)
	{
		if (AActor* Resident = ResidentPtr.Get())
		{
			ClearResidentInteractionState(Resident);
		}
		else
		{
			MarketShifts.Remove(ResidentPtr);
			if (const ETongSimRoleId* Job = ResidentWorkJobSelections.Find(ResidentPtr))
			{
				if (FTongSimRole* RoleItem = Roles.FindByPredicate(
					[Job](const FTongSimRole& Item)
					{
						return Item.Id == *Job;
					}))
				{
					RoleItem->CurrentCount = FMath::Max(0, RoleItem->CurrentCount - 1);
				}
				ResidentWorkJobSelections.Remove(ResidentPtr);
			}
			ResidentActionSelections.Remove(ResidentPtr);
			ResidentActionAutoIdleDeadlines.Remove(ResidentPtr);
			ResidentDeferredActionDeltas.Remove(ResidentPtr);
		}
	}

	for (auto It = InteractionObjectOccupants.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || !It.Value().IsValid())
		{
			It.RemoveCurrent();
		}
	}

	RuntimeState.CurrentEmployees = GetCurrentEmployeeCount();
}

void ATongSimVenueAgent::AccumulateResidentDeferredActionDelta(AActor* Resident, const FResidentStateDelta& Delta)
{
	if (!IsValid(Resident) || IsResidentStateDeltaEmpty(Delta))
	{
		return;
	}

	FResidentStateDelta& AccumulatedDelta = ResidentDeferredActionDeltas.FindOrAdd(TWeakObjectPtr<AActor>(Resident));
	AddResidentStateDelta(AccumulatedDelta, Delta);
}

void ATongSimVenueAgent::FlushResidentDeferredActionSettlement(AActor* Resident, EVenueResidentActionType PreviousAction)
{
	if (!IsValid(Resident))
	{
		return;
	}

	const TWeakObjectPtr<AActor> ResidentKey(Resident);
	FResidentStateDelta* AccumulatedDelta = ResidentDeferredActionDeltas.Find(ResidentKey);
	if (!AccumulatedDelta)
	{
		return;
	}

	if (IsResidentStateDeltaEmpty(*AccumulatedDelta))
	{
		ResidentDeferredActionDeltas.Remove(ResidentKey);
		return;
	}

	FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentStateMutable(Resident);
	if (!ResidentState)
	{
		ResidentDeferredActionDeltas.Remove(ResidentKey);
		return;
	}

	ResidentState->ApplyDelta(*AccumulatedDelta);

	const float WealthChange = AccumulatedDelta->WealthDelta + AccumulatedDelta->IncomeDelta - AccumulatedDelta->ExpenseDelta;
	const float EnergyChange = AccumulatedDelta->EnergyDelta + AccumulatedDelta->EnergyGainDelta - AccumulatedDelta->EnergyCostDelta;
	const float MoodChange = AccumulatedDelta->MoodDelta + AccumulatedDelta->MoodGainDelta - AccumulatedDelta->MoodCostDelta;
	EmitVenueDebug(
		GetWorld(),
		TEXT("DeferredActionSettlement"),
		FString::Printf(
			TEXT("Flushed deferred %s settlement. Wealth=%s Energy=%s Mood=%s."),
			*GetResidentActionTypeText(PreviousAction),
			*FormatVenueDisplayNumber(WealthChange),
			*FormatVenueDisplayNumber(EnergyChange),
			*FormatVenueDisplayNumber(MoodChange)),
		this,
		Resident,
		TEXT("DeferredActionSettlement"),
		1.0f,
		WealthChange);

	ResidentDeferredActionDeltas.Remove(ResidentKey);
}

// Clear temporary interaction state while preserving pending consumption and the resident's main action state.
void ATongSimVenueAgent::ClearResidentInteractionState(AActor* Resident)
{
	if (!IsValid(Resident))
	{
		return;
	}

	const TWeakObjectPtr<AActor> ResidentKey(Resident);
	const EVenueResidentActionType PreviousAction = ResidentActionSelections.FindRef(ResidentKey);
	if (HasNearbyClaimedInteractionObject(Resident))
	{
		return;
	}

	if (PreviousAction == EVenueResidentActionType::Work || PreviousAction == EVenueResidentActionType::Rest)
	{
		FlushResidentDeferredActionSettlement(Resident, PreviousAction);
	}
	if (PreviousAction == EVenueResidentActionType::Work)
	{
		RuntimeState.CurrentEmployees = FMath::Max(0, RuntimeState.CurrentEmployees - 1);
		ReleaseResidentWorkJob(Resident);
	}

	ResidentActionSelections.Remove(ResidentKey);
	ResidentActionAutoIdleDeadlines.Remove(ResidentKey);
	ResidentDeferredActionDeltas.Remove(ResidentKey);
	ReleaseInteractionObjectForResident(Resident);

	EmitVenueDebug(
		GetWorld(),
		TEXT("InteractionCleared"),
		TEXT("Cleared resident interaction state at this venue while preserving pending consume settlements."),
		this,
		Resident,
		TEXT("InteractionClear"));
}

void ATongSimVenueAgent::ReleaseInteractionObjectForResident(AActor* Resident)
{
	if (!IsValid(Resident) || InteractionObjectOccupants.Num() <= 0)
	{
		return;
	}

	const auto IsConfiguredInteractionObject = [](const TArray<TObjectPtr<AActor>>& InteractionObjects, const AActor* Candidate)
	{
		return InteractionObjects.ContainsByPredicate([Candidate](const TObjectPtr<AActor>& Item)
		{
			return Item.Get() == Candidate;
		});
	};

	for (auto It = InteractionObjectOccupants.CreateIterator(); It; ++It)
	{
		AActor* InteractionObject = It.Key().Get();
		if (!It.Key().IsValid() || !It.Value().IsValid())
		{
			It.RemoveCurrent();
			continue;
		}

		if (It.Value().Get() == Resident)
		{
			if (IsValid(InteractionObject))
			{
				if (IsConfiguredInteractionObject(WorkInteractionObjects, InteractionObject))
				{
					TongSimResidentActorUtils::TriggerWorkEndEvent(Resident);
				}
				else if (IsConfiguredInteractionObject(RestInteractionObjects, InteractionObject))
				{
					if (RestInteractionType == EVenueRestInteractionType::Lie)
					{
						TongSimResidentActorUtils::TriggerSleepEndEvent(Resident);
					}
					else
					{
						TongSimResidentActorUtils::TriggerSitEndEvent(Resident);
					}
				}
			}
			It.RemoveCurrent();
		}
	}

}

bool ATongSimVenueAgent::TryClaimInteractionObject(
	AActor* Resident,
	const TArray<TObjectPtr<AActor>>& InteractionObjects,
	AActor*& OutInteractionObject)
{
	OutInteractionObject = nullptr;

	if (!IsValid(Resident))
	{
		return false;
	}

	TSet<const AActor*> CareBeds;
	if (ServiceType == EVenueServiceType::Hospital)
	{
		for (TActorIterator<ATongSimCrowdAgent> It(GetWorld()); It; ++It)
			if (const AActor* Bed = It->GetOccupiedCareBed()) CareBeds.Add(Bed);
	}

	int32 Available = 0;
	for (AActor* Object : InteractionObjects)
	{
		if (!IsValid(Object) || CareBeds.Contains(Object)) continue;
		const auto Occupant = InteractionObjectOccupants.FindRef(Object);
		if (Occupant.IsValid() && Occupant.Get() != Resident) continue;
		if (FMath::RandHelper(++Available) != 0) continue;
		OutInteractionObject = Object;
	}
	if (!OutInteractionObject) return false;
	InteractionObjectOccupants.Add(OutInteractionObject, Resident);
	return true;
}

bool ATongSimVenueAgent::HasClaimedInteractionObjectForAction(
	const AActor* Resident,
	EVenueResidentActionType ActionType,
	bool bRequireNearby) const
{
	if (!IsValid(Resident) ||
		(ActionType != EVenueResidentActionType::Work && ActionType != EVenueResidentActionType::Rest))
	{
		return false;
	}

	const TArray<TObjectPtr<AActor>>& ConfiguredInteractionObjects =
		ActionType == EVenueResidentActionType::Work ? WorkInteractionObjects : RestInteractionObjects;
	constexpr float MaxInteractionOccupancyDistanceCm = 300.0f;
	const float MaxInteractionOccupancyDistanceSq = FMath::Square(MaxInteractionOccupancyDistanceCm);

	for (const TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<AActor>>& Pair : InteractionObjectOccupants)
	{
		const AActor* InteractionObject = Pair.Key.Get();
		const AActor* Occupant = Pair.Value.Get();
		if (!IsValid(InteractionObject) || Occupant != Resident)
		{
			continue;
		}

		const bool bConfiguredForAction = ConfiguredInteractionObjects.ContainsByPredicate(
			[InteractionObject](const TObjectPtr<AActor>& Item)
			{
				return Item.Get() == InteractionObject;
			});
		if (!bConfiguredForAction)
		{
			continue;
		}

		if (!bRequireNearby)
		{
			return true;
		}

		return FVector::DistSquared(Resident->GetActorLocation(), InteractionObject->GetActorLocation()) <=
			MaxInteractionOccupancyDistanceSq;
	}

	return false;
}

bool ATongSimVenueAgent::HasNearbyClaimedInteractionObject(const AActor* Resident) const
{
	return HasClaimedInteractionObjectForAction(Resident, EVenueResidentActionType::Work, true) ||
		HasClaimedInteractionObjectForAction(Resident, EVenueResidentActionType::Rest, true);
}

void ATongSimVenueAgent::UpdateInfoText()
{
	if (!InfoTextRender)
	{
		return;
	}

	const FString ServiceName = StaticEnum<EVenueServiceType>()->GetDisplayNameTextByValue(static_cast<int64>(ServiceType)).ToString();
	const FString DecisionText = LastAppliedDecision.BulletinContent.TrimStartAndEnd();
	const FString DisplayDecisionText = DecisionText.IsEmpty() ? TEXT("None") : DecisionText;
	const int32 ResidentsInside = GetResidentsInServiceArea().Num();

	const FString DebugString = FString::Printf(
		TEXT("Venue Agent\n")
		TEXT("Service: %s\n")
		TEXT("Decision Mode: %s\n")
		TEXT("Inventory: %s  Balance: %s\n")
		TEXT("Total Sales: %s\n")
		TEXT("Cost: %s  Employees: %d/%d\n")
		TEXT("Wage: %s  Price: %s  ConsumeLimit: %s\n")
		TEXT("ConsumeGain(E/M/H): %s / %s / %s  RestGain(E/M/H): %s / %s / %s\n")
		TEXT("RestCost($): %s  ")
		TEXT("WorkCost(E/M): %s / %s\n")
		TEXT("Residents Inside: %d\n")
		TEXT("Decision: %s"),
		*ServiceName,
		bUseExternalLLMDecisionControl ? TEXT("External LLM") : TEXT("Local Rule"),
		*FormatVenueDisplayNumber(RuntimeState.Inventory),
		*FormatVenueDisplayNumber(GetEffectiveBalance()),
		*FormatVenueDisplayNumber(RuntimeState.Sales),
		*FormatVenueDisplayNumber(RuntimeState.Cost),
		GetCurrentEmployeeCount(),
		RuntimeState.MaxEmployees,
		*FormatVenueDisplayNumber(RuntimeState.Wage),
		*FString::SanitizeFloat(GetEffectivePrice(), 0),
		*FormatVenueDisplayNumber(MaxConsumeQuantityPerAction),
		*FormatVenueDisplayNumber(CustomerEnergyGainPerUnit),
		*FormatVenueDisplayNumber(CustomerMoodGainPerUnit),
		*FormatVenueDisplayNumber(CustomerHealthGainPerUnit),
		*FormatVenueDisplayNumber(RestEnergyGain),
		*FormatVenueDisplayNumber(RestMoodGain),
		*FormatVenueDisplayNumber(RestHealthGain),
		*FormatVenueDisplayNumber(RestMoneyCostPerSettlement),
		*FormatVenueDisplayNumber(WorkEnergyCostPerSettlement),
		*FormatVenueDisplayNumber(WorkMoodCostPerSettlement),
		ResidentsInside,
		*DisplayDecisionText);

	InfoTextRender->SetText(FText::FromString(DebugString));
}

FString ATongSimVenueAgent::BuildVenueSnapshotDescription(const FVenueAgentGrpcSnapshot& Snapshot) const
{
	const FString DecisionText = LastAppliedDecision.BulletinContent.TrimStartAndEnd();
	const FString DisplayDecisionText = DecisionText.IsEmpty()
		? TEXT("No current venue decision")
		: DecisionText;

	TArray<FString> ActionDescriptions;
	ActionDescriptions.Reserve(4);
	if (bAllowConsumeAction)
	{
		ActionDescriptions.Add(BuildSnapshotActionDescription(
			Snapshot, EVenueResidentActionType::Consume, MaxConsumeQuantityPerAction));
	}
	if (bAllowWorkAction)
	{
		ActionDescriptions.Add(BuildSnapshotActionDescription(
			Snapshot, EVenueResidentActionType::Work, MaxConsumeQuantityPerAction));
	}

	if (bAllowRestAction)
	{
		ActionDescriptions.Add(BuildSnapshotActionDescription(
			Snapshot, EVenueResidentActionType::Rest, MaxConsumeQuantityPerAction));
	}
	// ActionDescriptions.Add(BuildSnapshotActionDescription(
	// 	Snapshot,
	// 	EVenueResidentActionType::Idle,
	// 	bCanIdle,
	// 	MaxConsumeQuantityPerAction));
	const FString ActionDescriptionText = ActionDescriptions.Num() > 0
		? FString::Join(ActionDescriptions, TEXT("; "))
		: TEXT("No action settings are currently available for display");

	const FString ResidentCountText = Snapshot.ResidentsInServiceArea.Num() > 0
		? FString::Printf(
			TEXT("%d, IDs: %s"),
			Snapshot.VisibleResidentCount,
			*BuildResidentIdListText(Snapshot.ResidentsInServiceArea))
		: FString::Printf(TEXT("%d"), Snapshot.VisibleResidentCount);

	return FString::Printf(
		TEXT("[Current venue facts]")
		TEXT("Venue ID: %s; ")
		TEXT("Current services/goods: %s; ")
		TEXT("Current unit price: %s; ")
		TEXT("Current wage: %s; ")
		TEXT("Operating hours: %s; ")
		TEXT("Currently open: %s; ")
		TEXT("Remaining vacancies: %d; ")
		TEXT("Currently hiring: %s; ")
		TEXT("Visible queued customers/demand entries: %d; ")
		TEXT("Visible residents inside the venue: %s; ")
		TEXT("Action notes: the following actions and effects are configured for this venue; they do not guarantee this character can perform them successfully. The tool call result determines success. ")
		TEXT("Interactions at this venue include: %s; ")
		TEXT("[Venue decision]%s"),
		*Snapshot.VenueId,
		*Snapshot.ProductName,
		*FString::SanitizeFloat(Snapshot.CurrentPrice, 0),
		*FormatVenueDisplayNumber(Snapshot.CurrentWage),
		*Snapshot.OpeningHourText,
		Snapshot.bIsOpen ? TEXT("Yes") : TEXT("No"),
		Snapshot.AvailableHiringSlotCount,
		Snapshot.bHasOpenEmploymentDemand ? TEXT("Yes") : TEXT("No"),
		Snapshot.VisibleQueueLength,
		*ResidentCountText,
		*ActionDescriptionText,
		*DisplayDecisionText);
}
