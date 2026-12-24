#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TongSimTimeStruct.h"
#include "TongSimVenueTypes.h"
#include "TongSimMarketSnapshot.h"
#include "TongSimEconomySubsystem.generated.h"

class AActor;
class ATongSimVenueAgent;

struct FEconomyConsumeTransaction
{
	ATongSimVenueAgent* Venue = nullptr;
	AActor* Resident = nullptr;
	float RequestedQuantity = 0.0f;
	float AvailableInventory = 0.0f;
	float UnitPrice = 0.0f;
	float EnergyGainPerUnit = 0.0f;
	float MoodGainPerUnit = 0.0f;
	float HealthGainPerUnit = 0.0f;
	bool bWealthAlreadyCharged = false;
};

struct FEconomyConsumeTransactionResult
{
	float FulfilledQuantity = 0.0f;
	float RemainingInventory = 0.0f;
	float SpentAmount = 0.0f;
	float EnergyGain = 0.0f;
	float MoodGain = 0.0f;
	float HealthGain = 0.0f;
	bool bInventoryLimited = false;
};

struct FEconomyWageSettlement
{
	ATongSimVenueAgent* Venue = nullptr;
	AActor* Resident = nullptr;
	float WageAmount = 0.0f;
};

struct FEconomyResidentTransfer
{
	AActor* FromResident = nullptr;
	AActor* ToResident = nullptr;
	float Amount = 0.0f;
	FString TransactionType;
	FString Note;
};

struct FEconomyResidentTransferResult
{
	float TransferredAmount = 0.0f;
	float FromResidentWealth = 0.0f;
	float ToResidentWealth = 0.0f;
};

struct FEconomyScenarioTransaction
{
	FString Id;
	FString Kind;
	FString VenueId;
	int32 ActorId = -1;
	int32 PeerId = -1;
	double Amount = 0.0;
	int64 StartsAt = 0;
	int64 ExpiresAt = 0;
	float MaxDistanceCm = 0.0f;

	bool operator==(const FEconomyScenarioTransaction& Other) const
	{
		return Id == Other.Id && Kind == Other.Kind && VenueId == Other.VenueId &&
			ActorId == Other.ActorId && PeerId == Other.PeerId && Amount == Other.Amount &&
			StartsAt == Other.StartsAt && ExpiresAt == Other.ExpiresAt && MaxDistanceCm == Other.MaxDistanceCm;
	}
};

struct FEconomyScenarioReceipt
{
	bool bSuccess = false;
	FString Message;
	double ConfirmedAmount = 0.0;
	int64 SettledAt = 0;
};

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FCrowdMoneyTransferResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Economy")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Economy")
	FString Message;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Economy")
	int32 CrowdAgentId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Economy")
	int32 VRCharacterAgentId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Economy")
	float TransferredAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Economy")
	float CrowdAgentWealth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Economy")
	float VRCharacterAgentWealth = 0.0f;
};

struct FEconomyVenueSettlementSummary
{
	ATongSimVenueAgent* Venue = nullptr;
	float PreviousInventory = 0.0f;
	float PreviousBalance = 0.0f;
	float Demand = 0.0f;
	float Sales = 0.0f;
	float Output = 0.0f;
	float Cost = 0.0f;
	float Revenue = 0.0f;
	float NewInventory = 0.0f;
};

USTRUCT(BlueprintType)
struct FEconomyStepContext
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy")
	FSimDateTime SimTime;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy")
	int64 SimTimestampSeconds = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy")
	int32 StepIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy")
	int32 VenueCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy")
	int32 ResidentCount = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTongSimEconomyStep, const FEconomyStepContext&, Context);

USTRUCT(BlueprintType)
struct FEconomyDebugEntry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	FSimDateTime SimTime;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	int32 StepIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	FString Category;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	FString VenueName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	FString VenueId = "";

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	FString ResidentName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	int32 ResidentId = -1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	FString TransactionType;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	float Quantity = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	float Amount = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Economy|Debug")
	FString Message;
};

UCLASS()
class TONGSIMHRI_API UTongSimEconomySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const FTongSimMarketSnapshot& GetMarketSnapshot() const { return MarketSnapshot; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy")
	bool bEconomyEnabled = true;

	// Economy scheduler step in simulation seconds, defaulting to 60.
	// Each venue's DeltaT independently determines when it actually settles.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy", meta = (ClampMin = "1"))
	int32 SettlementIntervalInSimSeconds = 60;

	UPROPERTY(BlueprintAssignable, Category = "Economy")
	FOnTongSimEconomyStep OnEconomyStepStarted;

	UPROPERTY(BlueprintAssignable, Category = "Economy")
	FOnTongSimEconomyStep OnEconomyStepFinished;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy|Debug")
	bool bEnableDebugOutput = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy|Debug")
	bool bPrintDebugToLog = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy|Debug")
	bool bPrintDebugToScreen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy|Debug", meta = (ClampMin = "1"))
	int32 MaxRecentDebugEntries = 2000;

	// Append valid transaction and settlement records to a CSV ledger.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy|CSV")
	bool bEnableCsvLedgerOutput = true;

	// Clear the previous CSV ledger and rewrite its header on subsystem initialization.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy|CSV")
	bool bResetCsvLedgerOnInitialize = true;

	// CSV ledger output path relative to Saved.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy|CSV")
	FString CsvLedgerRelativePath = TEXT("Economy/EconomyLedger.csv");

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void RegisterVenue(ATongSimVenueAgent* Venue);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void UnregisterVenue(ATongSimVenueAgent* Venue);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void RegisterResident(AActor* Resident);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void UnregisterResident(AActor* Resident);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void HandleSimTimeUpdated(const FSimDateTime& NewTime);

	UFUNCTION(BlueprintPure, Category = "Economy")
	int32 GetRegisteredVenueCount() const;

	UFUNCTION(BlueprintPure, Category = "Economy")
	int32 GetRegisteredResidentCount() const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	TArray<ATongSimVenueAgent*> GetRegisteredVenues() const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	TArray<AActor*> GetRegisteredResidents() const;

	UFUNCTION(BlueprintCallable, Category = "Economy|Debug")
	void AddDebugMessage(
		const FString& Category,
		const FString& Message,
		const FString& VenueName,
		const FString& ResidentName,
		FString VenueId = "",
		int32 ResidentId = -1,
		const FString& TransactionType = TEXT(""),
		float Quantity = 0.0f,
		float Amount = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Economy|Debug")
	TArray<FEconomyDebugEntry> GetRecentDebugEntries(int32 MaxCount = 50) const;

	UFUNCTION(BlueprintCallable, Category = "Economy|Debug")
	void ClearDebugEntries();

	UFUNCTION(BlueprintPure, Category = "Economy|CSV")
	FString GetCsvLedgerFilePath() const;

	bool CommitConsumeTransaction(const FEconomyConsumeTransaction& Transaction, FEconomyConsumeTransactionResult& OutResult);

	bool CommitWageSettlement(const FEconomyWageSettlement& Settlement);

	bool CommitResidentTransfer(const FEconomyResidentTransfer& Transfer, FEconomyResidentTransferResult& OutResult);
	FEconomyScenarioReceipt SettleScenarioTransaction(const FEconomyScenarioTransaction& Transaction,
		const FSimDateTime& SimTime, ATongSimVenueAgent* Venue);

	bool CommitVenueSettlementSummary(const FEconomyVenueSettlementSummary& Summary);

private:
	FTongSimMarketSnapshot MarketSnapshot;
	TSet<TWeakObjectPtr<ATongSimVenueAgent>> RegisteredVenues;
	TSet<TWeakObjectPtr<AActor>> RegisteredResidents;
	TArray<FEconomyDebugEntry> RecentDebugEntries;
	TMap<FString, TPair<FEconomyScenarioTransaction, FEconomyScenarioReceipt>> ScenarioReceipts;

	int64 LastSettlementTimestampSeconds = -1;
	int32 EconomyStepCounter = 0;
	FSimDateTime LastDebugSimTime;
	int32 CurrentDebugStepIndex = 0;
	bool bCsvLedgerHeaderWritten = false;

	void PruneInvalidRegistrations();

	void RunEconomicStep(const FSimDateTime& SimTime, int64 SimTimestampSeconds);
	int64 ToTimestampSeconds(const FSimDateTime& SimTime) const;
	FSimDateTime ToSimDateTime(int64 SimTimestampSeconds) const;
	bool ShouldWriteDebugEntryToCsv(const FEconomyDebugEntry& Entry) const;
	void EnsureCsvLedgerReady();
	void AppendDebugEntryToCsv(const FEconomyDebugEntry& Entry);
	static FString EscapeCsvField(const FString& Value);
};
