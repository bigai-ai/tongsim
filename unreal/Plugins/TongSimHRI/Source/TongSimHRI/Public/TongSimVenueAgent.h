#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TongSimCrowdAgent.h"
#include "TongSimVenueTypes.h"
#include "TongSimMarketSnapshot.h"
#include "TongSimVenueAgent.generated.h"

class UTextRenderComponent;
class UTongSimResidentZoneSensorComponent;
class ATongSimTimeManager;

struct FVenueEconomyDecisionContext
{
	float BasePrice = 0.0f;
	float EffectivePrice = 0.0f;
	float Wage = 0.0f;
	float OperatingBalance = 0.0f;
	bool bBalanceIsFixed = false;
	float Inventory = 0.0f;
	float LastDemand = 0.0f;
	float LastSales = 0.0f;
	float LastCost = 0.0f;
	float UnitProductionCost = 0.0f;
	float HourlyOperatingCost = 0.0f;
	int32 EmployeeCount = 0;
	int32 EmployeeLimit = 0;
	float RulePrice = 0.0f;
	float RuleWage = 0.0f;
	float MinPrice = 0.0f;
	float MaxPrice = 0.0f;
	float MinWage = 0.0f;
	float MaxWage = 0.0f;
};

struct FVenueJobOpening
{
	FString VenueId;
	FString Job;
	float HourlyWage = 0.0f;
	int32 Vacancies = 0;
	bool bIsOpen = false;
	bool bCanStartShift = false;
	FString OpeningHours;
	FVector Location = FVector::ZeroVector;
};

UENUM(BlueprintType)
enum class EVenueResidentActionType : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Consume UMETA(DisplayName = "Consume"),
	Work UMETA(DisplayName = "Work"),
	Rest UMETA(DisplayName = "Rest"),
	Move UMETA(DisplayName = "Move"),
	Resign UMETA(DisplayName = "Resign")
};

UENUM(BlueprintType)
enum class EVenueRestInteractionType : uint8
{
	Sit UMETA(DisplayName = "Sit"),
	Lie UMETA(DisplayName = "Lie")
};

USTRUCT(BlueprintType)
struct FVenueDemandEntry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue")
	TObjectPtr<AActor> Customer = nullptr;

	// Simulation timestamp in seconds when the demand was created.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue")
	int64 RequestedAtSimTimestampSeconds = -1;

	// A promotion locks the accepted price for deferred settlement.
	float ReservedPromotionUnitPrice = -1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	float Quantity = 1.0f;

	// Minimum simulation seconds before consumption demand can enter settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	float TauSimSeconds = 0.0f;
};

USTRUCT(BlueprintType)
struct FVenueResidentSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	int32 AgentId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	int32 Type = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	bool bIsMoving = false;
};

USTRUCT(BlueprintType)
struct FVenueResidentActionOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|Interaction")
	EVenueResidentActionType ActionType = EVenueResidentActionType::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|Interaction")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|Interaction")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|Interaction")
	bool bAvailable = false;
};

USTRUCT(BlueprintType)
struct FVenueAgentGrpcSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	FString VenueId = "";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	FString VenueName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	FString ProductName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	FString OpeningHourText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	bool bIsOpen = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	EVenueServiceType ServiceType = EVenueServiceType::Supermarket;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float CurrentPrice = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float CurrentWage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	int32 AvailableHiringSlotCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	bool bHasOpenEmploymentDemand = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	int32 VisibleResidentCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	int32 VisibleQueueLength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float EnergyGainPerUnit = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float MoodGainPerUnit = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float HealthGainPerUnit = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float RestEnergyGain = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float RestMoodGain = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float RestHealthGain = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float RestMoneyCostPerSettlement = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float WorkEnergyCostPerSettlement = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	float WorkMoodCostPerSettlement = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	TArray<FVenueResidentSnapshot> ResidentsInServiceArea;

	// Legacy blueprint snapshot field; always empty now that the bulletin cache is removed.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	TArray<FTongSimBulletinMessage> RecentBulletins;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	FString PublicActionGuide;

	// Personalized action list; empty when no requesting resident is specified.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|Interaction")
	TArray<FVenueResidentActionOption> AvailableActions;

	// Venue description for resident agents or external LLM prompts.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|GRPC")
	FString VenueStateDescription;
};

USTRUCT(BlueprintType)
struct FVenueInteractionResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|Interaction")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue|Interaction")
	FString Message;
};

USTRUCT(BlueprintType)
struct FTongSimRole
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	ETongSimRoleId Id = ETongSimRoleId::FruitSeller;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	FTongSimRoleRequirement Requirement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 RecruitmentCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 CurrentCount = 0;
};

// ServiceZone handles occupancy; EconomySubsystem drives periodic settlement.
UCLASS()
class TONGSIMHRI_API ATongSimVenueAgent : public AActor
{
	GENERATED_BODY()

public:
	ATongSimVenueAgent();

	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue")
	UTongSimResidentZoneSensorComponent* ServiceZone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	TArray<FTongSimRole> Roles;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue")
	UTextRenderComponent* InfoTextRender;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	EVenueServiceType ServiceType = EVenueServiceType::Supermarket;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	FVenueEconomyParams EconomyParams;

	// Wage bonus per Professional level above the job requirement; 0.1 means 10% per level.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Wage", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProfessionalWageBonusPerLevel = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	FVenueRuntimeState RuntimeState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	TArray<ECharacterType> EligibleCustomerTypes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue")
	TArray<FVenueDemandEntry> PendingDemands;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue|LLM")
	FVenueDecision LastAppliedDecision;

	// Nonprofit venues refill exhausted balances by a fixed multiple of hourly operating costs.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Decision Rule")
	bool bEnableNonProfitVenueRule = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Decision Rule", meta = (ClampMin = "0.0", EditCondition = "bEnableNonProfitVenueRule", EditConditionHides))
	float NonProfitVenueFundingHours = 36.0f;

	// When the balance becomes negative, raise the price to at least the configured multiple of C1.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Decision Rule")
	bool bEnableNegativeBalanceShrinkRule = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Decision Rule", meta = (ClampMin = "0.0", EditCondition = "bEnableNegativeBalanceShrinkRule", EditConditionHides))
	float NegativeBalanceMinPriceMultiplierOnC1 = 1.1f;

	// When enabled, skip local default decisions and wait for external UpdateVenueDecision results.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|LLM")
	bool bUseExternalLLMDecisionControl = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue|LLM")
	FString LastDecisionReason;

	// Stable venue ID; falls back to Actor UniqueID when unset.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	FString VenueId = "";
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	FString VenueName = "";
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue")
	FString OpeningHourText = "";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction")
	TArray<TObjectPtr<AActor>> WorkInteractionObjects;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction")
	TArray<TObjectPtr<AActor>> RestInteractionObjects;

	// Optional customer interaction objects exposed to Blueprint queries.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction")
	TArray<TObjectPtr<AActor>> ConsumeInteractionObjects;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction")
	EVenueRestInteractionType RestInteractionType = EVenueRestInteractionType::Sit;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction")
	bool bAllowConsumeAction = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction", meta = (ClampMin = "0.0"))
	float MaxConsumeQuantityPerAction = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction")
	bool bAllowWorkAction = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Interaction")
	bool bAllowRestAction = true;

	// Energy gain per consumed unit; ServiceType changes reset the default, which can then be edited.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit")
	float CustomerEnergyGainPerUnit = 15.0f;

	// Mood gain per consumed unit; ServiceType changes reset the default, which can then be edited.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit")
	float CustomerMoodGainPerUnit = 1.0f;

	// Health gain per consumed unit; ServiceType changes reset the default, which can then be edited.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit")
	float CustomerHealthGainPerUnit = 0.0f;

	// Rest energy gain per simulation hour, scaled by DeltaT at settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit", meta = (DisplayName = "Rest Energy Gain Per Sim Hour"))
	float RestEnergyGain = 0.0f;

	// Rest mood gain per simulation hour, scaled by DeltaT at settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit", meta = (DisplayName = "Rest Mood Gain Per Sim Hour"))
	float RestMoodGain = 0.0f;

	// Rest health gain per simulation hour, scaled by DeltaT at settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit", meta = (DisplayName = "Rest Health Gain Per Sim Hour"))
	float RestHealthGain = 0.0f;

	// Additional rest wealth cost per simulation hour, scaled by DeltaT at settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit", meta = (ClampMin = "0.0", DisplayName = "Rest Money Cost Per Sim Hour"))
	float RestMoneyCostPerSettlement = 0.0f;

	// Additional work energy cost per simulation hour, scaled by DeltaT at settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit", meta = (ClampMin = "0.0", DisplayName = "Work Energy Cost Per Sim Hour"))
	float WorkEnergyCostPerSettlement = 0.0f;

	// Additional work mood cost per simulation hour, scaled by DeltaT at settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Benefit", meta = (ClampMin = "0.0", DisplayName = "Work Mood Cost Per Sim Hour"))
	float WorkMoodCostPerSettlement = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "Venue")
	void AddConsumptionDemandForResident(AActor* Resident, float Quantity = 1.0f, float TauSimSeconds = 0.0f);

	// Called frequently by EconomySubsystem; settles only after this venue's DeltaT has elapsed.
	UFUNCTION(BlueprintCallable, Category = "Venue")
	bool PerformVenueSettlement(int64 CurrentSimTimestampSeconds);

	UFUNCTION(BlueprintCallable, Category = "Venue")
	TArray<AActor*> GetResidentsInServiceArea() const;

	UFUNCTION(BlueprintCallable, Category = "Venue")
	void ApplyVenueDecision(const FVenueDecision& Decision);

	UFUNCTION(BlueprintCallable, Category = "Venue")
	void SetEmployeeCount(int32 NewEmployeeCount);

	UFUNCTION(BlueprintPure, Category = "Venue|Employment")
	int32 GetCurrentEmployeeCount() const;

	UFUNCTION(BlueprintPure, Category = "Venue|Employment")
	int32 GetAvailableHiringSlotCount() const;

	UFUNCTION(BlueprintPure, Category = "Venue|Employment")
	bool HasOpenEmploymentDemand() const;

	// Uses a fixed large balance when external LLM control is disabled.
	UFUNCTION(BlueprintPure, Category = "Venue")
	float GetEffectiveBalance() const;
	bool UsesFiniteBalance() const { return MarketProfile.IsSet() || bUseExternalLLMDecisionControl; }
	bool HasMarketProfile() const { return MarketProfile.IsSet(); }
	bool CanSaveMarketState() const { return !HasMarketProfile() || (MarketShifts.IsEmpty() && PendingDemands.IsEmpty()); }
	bool HasUnsettledActions() const { return !MarketShifts.IsEmpty() || !PendingDemands.IsEmpty() || !ResidentActionSelections.IsEmpty(); }
	void RestoreEmployment(ATongSimCrowdAgent* Worker, ETongSimRoleId SavedRole);

	UFUNCTION(BlueprintCallable, Category = "Venue")
	void SetWage(float NewWage);

	UFUNCTION(BlueprintCallable, Category = "Venue")
	void SetPrice(float NewPrice);

	bool StartPromotion(const FString& EventId, float DiscountFraction, int64 StartsAt, int64 ExpiresAt, float& OutPrice);

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "TongSim|LLM")
	void UpdateVenueDecision(const FVenueDecision& Decision, const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	void ApplyExternalLLMDecision(const FVenueDecision& Decision, const FString& Reason);
	FVenueEconomyDecisionContext GetEconomyDecisionContext();
	bool ApplyVenueEconomyDecision(const FVenueDecision& Decision, const FString& Reason,
		float ExpectedBasePrice, float ExpectedWage, bool bExpectedFixedBalance, FString& OutMessage);

	// MaxBulletinMessages is ignored; retained for existing blueprint pins.
	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	FVenueAgentGrpcSnapshot GetVenueSnapshot(AActor* RequestResident, int32 MaxBulletinMessages = 10) const;
	// Returns a public snapshot without personalized actions when no resident is specified.
	FVenueAgentGrpcSnapshot GetVenueSnapshot(int32 MaxBulletinMessages) const;

	FVenueAgentGrpcSnapshot GetPublicServiceSnapshot() const;
	FString GetVenueIdentifier() const;
	bool AdmitEmergencyPatient(ATongSimCrowdAgent* Patient, ATongSimCrowdAgent* Companion);

	// MaxBulletinMessages is ignored; retained for existing blueprint pins.
	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	FString BuildExternalLLMDecisionPrompt(int32 MaxBulletinMessages = 10) const;

	UFUNCTION(BlueprintCallable, Category = "Venue|Save")
	FVenueAgentSavedState CaptureVenueSavedState() const;

	// Restore only core venue values; resident queues and interaction state are not restored.
	UFUNCTION(BlueprintCallable, Category = "Venue|Save")
	bool RestoreVenueSavedState(const FVenueAgentSavedState& SavedState);

	UFUNCTION(BlueprintCallable, Category = "Venue|Interaction")
	FVenueInteractionResult ResidentChooseConsume(AActor* Resident, float Quantity = 1.0f, float TauSimSeconds = 0.0f, float MaxUnitPrice = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Venue|Interaction")
	FVenueInteractionResult ResidentChooseWork(AActor* Resident, ETongSimRoleId Job, float TauSimSeconds = 0.0f);
	FVenueInteractionResult ResidentChooseWork(AActor* Resident, float TauSimSeconds = 0.0f);
	void AppendQualifiedJobOpenings(const AActor* Resident, TArray<FVenueJobOpening>& OutOpenings) const;

	UFUNCTION(BlueprintCallable, Category = "Venue|Interaction")
	FVenueInteractionResult ResidentChooseRest(AActor* Resident, float TauSimSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Venue|Interaction")
	FVenueInteractionResult ResidentChooseWait(AActor* Resident, float TauSimSeconds = 0.0f);

	UFUNCTION(BlueprintPure, Category = "Venue|Interaction")
	TArray<AActor*> GetInteractionObjectsForAction(EVenueResidentActionType ActionType, bool bOnlyAvailable = false) const;

	UFUNCTION(BlueprintPure, Category = "Venue|Interaction")
	TArray<AActor*> GetAllConfiguredInteractionObjects(bool bOnlyAvailable = false) const;

	UFUNCTION(BlueprintCallable, Category = "Venue|Debug")
	void DumpInteractionObjectOccupantsForDebug(const FString& Reason) const;

	// Simulation hours until the resident automatically returns to Idle; negative means no deadline.
	UFUNCTION(BlueprintPure, Category = "Venue|Interaction")
	float GetResidentActionRemainingSimHours(const AActor* Resident) const;

	// Includes occupied work/rest objects outside the service-zone trigger for location display.
	bool HasNearbyClaimedInteractionObject(const AActor* Resident) const;

	UFUNCTION(BlueprintNativeEvent, Category = "Venue")
	FVenueDecision BuildVenueDecision(int64 CurrentSimTimestampSeconds);
	virtual FVenueDecision BuildVenueDecision_Implementation(int64 CurrentSimTimestampSeconds);
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TOptional<FTongSimMarketProfile> MarketProfile;
	FString MarketSnapshotId;
	void InitializeMarketProfile();
	FVenueDecision GetOperatingRule(int64 SimSeconds);
	struct FMarketShift
	{
		float HourlyWage;
		int64 Start;
		int64 End;
		int64 PaidCents;
	};
	TMap<TWeakObjectPtr<AActor>, FMarketShift> MarketShifts;
	float MarketPayrollSinceSettlement = 0;
	void PayMarketShift(AActor* Resident, int64 Now);
	FString ActivePromotionId;
	float ActiveDiscountFraction = 0.0f;
	int64 PromotionStartsAt = -1;
	int64 PromotionExpiresAt = -1;
	bool HasActivePromotion(int64 SimTimestampSeconds) const;
	float GetEffectivePrice() const;
	void ReserveConsumptionDemand(AActor* Resident, float Quantity, float UnitPrice, float PromotionUnitPrice);

	TMap<TWeakObjectPtr<AActor>, EVenueResidentActionType> ResidentActionSelections;

	TMap<TWeakObjectPtr<AActor>, ETongSimRoleId> ResidentWorkJobSelections;
	TSet<TWeakObjectPtr<ATongSimCrowdAgent>> HiredResidents;
	bool IsEmployedHere(const ATongSimCrowdAgent* Resident) const;
	int32 CountOffDutyEmployees(ETongSimRoleId JobFilter = ETongSimRoleId::None) const;

	// Simulation-second deadlines for automatic return to Idle; negative disables automatic expiry.
	TMap<TWeakObjectPtr<AActor>, int64> ResidentActionAutoIdleDeadlines;

	// Pending Work/Rest deltas accumulated during tau and applied at deferred settlement.
	TMap<TWeakObjectPtr<AActor>, FResidentStateDelta> ResidentDeferredActionDeltas;

	TWeakObjectPtr<ATongSimTimeManager> TimeManagerCache;

	uint64 LastObservedManualTimeSetSerial = 0;

	// Simulation timestamp in seconds of the last production, wage, and sales settlement.
	int64 LastProductionSettlementTimestampSeconds = -1;

	UFUNCTION()
	void HandleResidentEntered(AActor* Resident);

	UFUNCTION()
	void HandleResidentExited(AActor* Resident);

	// Check expiry on each simulation second rather than waiting for the next venue settlement.
	UFUNCTION()
	void HandleSimTimeUpdated(const FSimDateTime& NewTime);

	void RunVenueSettlement(int64 CurrentSimTimestampSeconds, const TSet<TWeakObjectPtr<AActor>>* ConsumeResidentFilter = nullptr);

	float GetHourlyOperatingCost() const;
	float GetMinimumPriceForCurrentBalance() const;

	float CalculateHourlyWageForResident(const AActor* Resident, const FTongSimRole& TargetRole) const;

	float CalculateTotalHourlyEmployeeWage() const;

	// Current settlement period in simulation hours.
	float GetSettlementDurationHours() const;

	// Inject operating funds automatically when a nonprofit venue exhausts its balance.
	void ApplyNonProfitVenueFundingIfNeeded(int64 CurrentSimTimestampSeconds);

	// Check whether the resident type is an eligible customer for this venue.
	bool IsEligibleResident(const AActor* Resident) const;

	bool CanResidentWorkInRole(const AActor* Resident, const FTongSimRole& Role, FString& OutFailureReason) const;

	FResidentStateDelta BuildCustomerBenefitDelta() const;
	FResidentStateDelta BuildRestBenefitDelta(float DeltaSimHours) const;
	void ApplyDefaultCustomerBenefitPerUnitForServiceType();

	// Convert legacy default balances into three days of startup funding based on production costs.
	void ApplySuggestedInitialBalanceIfUsingLegacyDefault();

	// Use a fixed large balance without external LLM control.
	void ApplyFixedBalanceIfWithoutExternalLLM();

	FString GetConsumableDisplayName() const;

	TArray<FVenueResidentActionOption> BuildActionOptionsForResident(const AActor* Resident) const;

	// DeltaT is the venue production period in simulation seconds.
	int64 GetProductionIntervalInSimSeconds() const;

	bool TeleportResidentToInteractionObject(AActor* Resident, EVenueResidentActionType ActionType, ETongSimRoleId Job = ETongSimRoleId::None);

	void SetResidentActionSelection(AActor* Resident, EVenueResidentActionType ActionType);

	void ReleaseResidentWorkJob(AActor* Resident);

	// Record the automatic Idle deadline; Tau<=0 clears automatic expiry.
	void SetResidentActionAutoIdleDeadline(AActor* Resident, float TauSimSeconds);

	void ProcessResidentActionAutoIdle(int64 CurrentSimTimestampSeconds, bool bAllowImmediateConsumeSettlement = true);

	void CleanupStaleResidentInteractions();

	void ClearResidentInteractionState(AActor* Resident);

	// Accumulate deferred deltas until the action ends or tau expires.
	void AccumulateResidentDeferredActionDelta(AActor* Resident, const FResidentStateDelta& Delta);

	void FlushResidentDeferredActionSettlement(AActor* Resident, EVenueResidentActionType PreviousAction);

	// Accumulate work wages for one economy cycle.
	void ApplyWorkSettlement(int64 CurrentSimTimestampSeconds);

	bool IsResidentPresentForActionSettlement(AActor* Resident, EVenueResidentActionType ActionType) const;

	// Accumulate rest gains for one economy cycle.
	void ApplyRestSettlement(int64 CurrentSimTimestampSeconds);

	FResidentStateDelta BuildWorkBenefitDelta(float DeltaSimHours) const;

	void UpdateInfoText();

	// Return explicit consumption demands due this cycle and separately retain demands still waiting for tau.
	TArray<FVenueDemandEntry> BuildSettlementDemands(int64 CurrentSimTimestampSeconds, TArray<FVenueDemandEntry>& OutDeferredDemands, const TSet<TWeakObjectPtr<AActor>>* ConsumeResidentFilter = nullptr) const;
	
	FString BuildVenueSnapshotDescription(const FVenueAgentGrpcSnapshot& Snapshot) const;

	void ReleaseInteractionObjectForResident(AActor* Resident);

	int32 CountActiveWorkResidents() const;

	bool TryClaimInteractionObject(
		AActor* Resident,
		const TArray<TObjectPtr<AActor>>& InteractionObjects,
		AActor*& OutInteractionObject);

	bool HasClaimedInteractionObjectForAction(
		const AActor* Resident,
		EVenueResidentActionType ActionType,
		bool bRequireNearby) const;

	// Runtime interaction-object occupancy table; not serialized.
	TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<AActor>> InteractionObjectOccupants;
};
