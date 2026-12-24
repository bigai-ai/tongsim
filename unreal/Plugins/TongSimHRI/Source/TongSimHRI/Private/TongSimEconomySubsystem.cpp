#include "TongSimEconomySubsystem.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Engine/Engine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TongSimCrowdAgent.h"
#include "TongSimResidentActorUtils.h"
#include "TongSimResidentZoneSensorComponent.h"
#include "TongSimVenueAgent.h"

DEFINE_LOG_CATEGORY_STATIC(LogTongSimEconomyDebug, Log, All);

void UTongSimEconomySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FString MarketPath, MarketError;
	if (GetWorld()->IsGameWorld() && GetWorld()->GetNetMode() != NM_Client &&
		FParse::Value(FCommandLine::Get(), TEXT("TongSimMarketSnapshot="), MarketPath))
	{
		if (!MarketSnapshot.Load(MarketPath, MarketError))
		{
			UE_LOG(LogTongSimEconomyDebug, Error, TEXT("%s. Market run aborted."), *MarketError);
			FPlatformMisc::RequestExitWithStatus(false, 2);
			return;
		}
		UE_LOG(LogTongSimEconomyDebug, Display, TEXT("Loaded market snapshot %s (%d service types)"),
			*MarketSnapshot.Id, MarketSnapshot.Venues.Num());
	}
	RegisteredVenues.Reset();
	RegisteredResidents.Reset();
	LastSettlementTimestampSeconds = -1;
	EconomyStepCounter = 0;
	CurrentDebugStepIndex = 0;
	LastDebugSimTime = FSimDateTime();
	RecentDebugEntries.Reset();
	ScenarioReceipts.Reset();
	bCsvLedgerHeaderWritten = false;

	if (bEnableCsvLedgerOutput && bResetCsvLedgerOnInitialize)
	{
		IFileManager::Get().Delete(*GetCsvLedgerFilePath(), false, true, true);
	}

	if (bEnableCsvLedgerOutput)
	{
		EnsureCsvLedgerReady();
	}
}

void UTongSimEconomySubsystem::Deinitialize()
{
	RegisteredVenues.Reset();
	RegisteredResidents.Reset();
	RecentDebugEntries.Reset();
	ScenarioReceipts.Reset();
	bCsvLedgerHeaderWritten = false;
	LastSettlementTimestampSeconds = -1;
	Super::Deinitialize();
}

void UTongSimEconomySubsystem::RegisterVenue(ATongSimVenueAgent* Venue)
{
	if (IsValid(Venue))
	{
		RegisteredVenues.Add(Venue);
	}
}

void UTongSimEconomySubsystem::UnregisterVenue(ATongSimVenueAgent* Venue)
{
	if (Venue)
	{
		RegisteredVenues.Remove(Venue);
	}
}

void UTongSimEconomySubsystem::RegisterResident(AActor* Resident)
{
	if (IsValid(Resident) && TongSimResidentActorUtils::IsSupportedResidentActor(Resident))
	{
		RegisteredResidents.Add(Resident);
	}
}

void UTongSimEconomySubsystem::UnregisterResident(AActor* Resident)
{
	if (Resident)
	{
		RegisteredResidents.Remove(Resident);
	}
}

void UTongSimEconomySubsystem::HandleSimTimeUpdated(const FSimDateTime& NewTime)
{
	if (!bEconomyEnabled)
	{
		return;
	}

	if (GetWorld() && GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}

	const int64 CurrentTimestampSeconds = ToTimestampSeconds(NewTime);
	if (LastSettlementTimestampSeconds < 0)
	{
		LastSettlementTimestampSeconds = CurrentTimestampSeconds;
		return;
	}

	if (CurrentTimestampSeconds < LastSettlementTimestampSeconds)
	{
		LastSettlementTimestampSeconds = CurrentTimestampSeconds;
		return;
	}

	if (SettlementIntervalInSimSeconds <= 0)
	{
		return;
	}

	while (CurrentTimestampSeconds - LastSettlementTimestampSeconds >= SettlementIntervalInSimSeconds)
	{
		// Catch up economy cycles in fixed steps even after a large simulation time jump.
		LastSettlementTimestampSeconds += SettlementIntervalInSimSeconds;
		RunEconomicStep(ToSimDateTime(LastSettlementTimestampSeconds), LastSettlementTimestampSeconds);
	}
}

int32 UTongSimEconomySubsystem::GetRegisteredVenueCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ATongSimVenueAgent>& Venue : RegisteredVenues)
	{
		if (Venue.IsValid())
		{
			++Count;
		}
	}
	return Count;
}

int32 UTongSimEconomySubsystem::GetRegisteredResidentCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Resident : RegisteredResidents)
	{
		if (Resident.IsValid())
		{
			++Count;
		}
	}
	return Count;
}

TArray<ATongSimVenueAgent*> UTongSimEconomySubsystem::GetRegisteredVenues() const
{
	TArray<ATongSimVenueAgent*> Result;
	for (const TWeakObjectPtr<ATongSimVenueAgent>& Venue : RegisteredVenues)
	{
		if (Venue.IsValid())
		{
			Result.Add(Venue.Get());
		}
	}
	return Result;
}

TArray<AActor*> UTongSimEconomySubsystem::GetRegisteredResidents() const
{
	TArray<AActor*> Result;
	for (const TWeakObjectPtr<AActor>& Resident : RegisteredResidents)
	{
		if (Resident.IsValid())
		{
			Result.Add(Resident.Get());
		}
	}
	return Result;
}

void UTongSimEconomySubsystem::AddDebugMessage(
	const FString& Category,
	const FString& Message,
	const FString& VenueName,
	const FString& ResidentName,
	FString VenueId,
	int32 ResidentId,
	const FString& TransactionType,
	float Quantity,
	float Amount)
{
	if (!bEnableDebugOutput && !bEnableCsvLedgerOutput)
	{
		return;
	}

	FEconomyDebugEntry Entry;
	Entry.SimTime = LastDebugSimTime;
	Entry.StepIndex = CurrentDebugStepIndex;
	Entry.Category = Category;
	Entry.VenueName = VenueName;
	Entry.VenueId = VenueId;
	Entry.ResidentName = ResidentName;
	Entry.ResidentId = ResidentId;
	Entry.TransactionType = TransactionType;
	Entry.Quantity = Quantity;
	Entry.Amount = Amount;
	Entry.Message = Message;

	if (bEnableDebugOutput)
	{
		RecentDebugEntries.Add(Entry);

		if (RecentDebugEntries.Num() > MaxRecentDebugEntries)
		{
			const int32 OverflowCount = RecentDebugEntries.Num() - MaxRecentDebugEntries;
			RecentDebugEntries.RemoveAt(0, OverflowCount, EAllowShrinking::No);
		}
	}

	if (bEnableCsvLedgerOutput && ShouldWriteDebugEntryToCsv(Entry))
	{
		AppendDebugEntryToCsv(Entry);
	}

	const FString Prefix = FString::Printf(
		TEXT("[Economy][Step %d][%04d-%02d-%02d %02d:%02d:%02d][%s][%s:%s][%s:%d][Txn=%s][Qty=%.2f][Amt=%.2f]"),
		Entry.StepIndex,
		Entry.SimTime.Year,
		Entry.SimTime.Month,
		Entry.SimTime.Day,
		Entry.SimTime.Hour,
		Entry.SimTime.Minute,
		Entry.SimTime.Second,
		*Entry.Category,
		VenueName.IsEmpty() ? TEXT("-") : *VenueName,
		*Entry.VenueId,
		ResidentName.IsEmpty() ? TEXT("-") : *ResidentName,
		Entry.ResidentId,
		TransactionType.IsEmpty() ? TEXT("-") : *TransactionType,
		Quantity,
		Amount);
	const FString FullMessage = Prefix + TEXT(" ") + Message;

	if (bEnableDebugOutput && bPrintDebugToLog)
	{
		UE_LOG(LogTongSimEconomyDebug, Log, TEXT("%s"), *FullMessage);
	}

	if (bEnableDebugOutput && bPrintDebugToScreen && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.0f, FColor::Cyan, FullMessage);
	}
}

TArray<FEconomyDebugEntry> UTongSimEconomySubsystem::GetRecentDebugEntries(int32 MaxCount) const
{
	if (MaxCount <= 0)
	{
		return {};
	}

	if (MaxCount <= 0 || RecentDebugEntries.Num() <= MaxCount)
	{
		return RecentDebugEntries;
	}

	TArray<FEconomyDebugEntry> Result;
	const int32 StartIndex = RecentDebugEntries.Num() - MaxCount;
	Result.Reserve(MaxCount);
	for (int32 Index = StartIndex; Index < RecentDebugEntries.Num(); ++Index)
	{
		Result.Add(RecentDebugEntries[Index]);
	}
	return Result;
}

void UTongSimEconomySubsystem::ClearDebugEntries()
{
	RecentDebugEntries.Reset();
}

FString UTongSimEconomySubsystem::GetCsvLedgerFilePath() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), CsvLedgerRelativePath);
}

bool UTongSimEconomySubsystem::CommitConsumeTransaction(const FEconomyConsumeTransaction& Transaction, FEconomyConsumeTransactionResult& OutResult)
{
	OutResult = FEconomyConsumeTransactionResult();
	OutResult.RemainingInventory = FMath::Max(0.0f, Transaction.AvailableInventory);

	if (!IsValid(Transaction.Venue) || !IsValid(Transaction.Resident))
	{
		return false;
	}

	const FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentState(Transaction.Resident);
	if (!ResidentState)
	{
		return false;
	}

	const float RequestedQuantity = FMath::Max(0.0f, Transaction.RequestedQuantity);
	const float AvailableInventory = FMath::Max(0.0f, Transaction.AvailableInventory);
	if (RequestedQuantity <= 0.0f || AvailableInventory <= 0.0f)
	{
		return false;
	}

	const float AffordableQuantity = Transaction.bWealthAlreadyCharged
		? RequestedQuantity
		: (Transaction.UnitPrice > 0.0f
			? ResidentState->Wealth.CurrentValue / Transaction.UnitPrice
			: RequestedQuantity);
	const float FulfilledQuantity = FMath::Min3(RequestedQuantity, AvailableInventory, AffordableQuantity);
	if (FulfilledQuantity <= 0.0f)
	{
		return false;
	}

	FResidentStateDelta CustomerDelta;
	if (!Transaction.bWealthAlreadyCharged)
	{
		CustomerDelta.ExpenseDelta = Transaction.UnitPrice * FulfilledQuantity;
	}
	CustomerDelta.EnergyGainDelta = Transaction.EnergyGainPerUnit * FulfilledQuantity;
	CustomerDelta.MoodGainDelta = Transaction.MoodGainPerUnit * FulfilledQuantity;
	CustomerDelta.HealthDelta = Transaction.HealthGainPerUnit * FulfilledQuantity;

	FResidentAgentState* MutableResidentState = TongSimResidentActorUtils::GetResidentStateMutable(Transaction.Resident);
	if (!MutableResidentState)
	{
		return false;
	}
	MutableResidentState->ApplyDelta(CustomerDelta);

	OutResult.FulfilledQuantity = FulfilledQuantity;
	OutResult.RemainingInventory = FMath::Max(0.0f, AvailableInventory - FulfilledQuantity);
	OutResult.SpentAmount = Transaction.UnitPrice * FulfilledQuantity;
	OutResult.EnergyGain = CustomerDelta.EnergyGainDelta;
	OutResult.MoodGain = CustomerDelta.MoodGainDelta;
	OutResult.HealthGain = CustomerDelta.HealthDelta;
	OutResult.bInventoryLimited =
		FulfilledQuantity < RequestedQuantity &&
		AvailableInventory < RequestedQuantity &&
		AvailableInventory <= AffordableQuantity + KINDA_SMALL_NUMBER;

	AddDebugMessage(
		TEXT("TradeSettled"),
		FString::Printf(
			TEXT("Trade settled. Quantity=%.1f Expense=%.1f EnergyGain=%.1f MoodGain=%.1f HealthGain=%.1f"),
			OutResult.FulfilledQuantity,
			OutResult.SpentAmount,
			OutResult.EnergyGain,
			OutResult.MoodGain,
			OutResult.HealthGain),
		Transaction.Venue->VenueName,
		TongSimResidentActorUtils::GetResidentName(Transaction.Resident),
		//Transaction.Venue->VenueId >= 0 ? Transaction.Venue->VenueId : Transaction.Venue->GetUniqueID(),
		Transaction.Venue->VenueId !="" ? Transaction.Venue->VenueId : FString::FromInt(Transaction.Venue->GetUniqueID()),
		TongSimResidentActorUtils::GetResidentId(Transaction.Resident),
		TEXT("ConsumeSettlement"),
		OutResult.FulfilledQuantity,
		OutResult.SpentAmount);

	return true;
}

bool UTongSimEconomySubsystem::CommitWageSettlement(const FEconomyWageSettlement& Settlement)
{
	if (!IsValid(Settlement.Venue) || !IsValid(Settlement.Resident) || Settlement.WageAmount <= 0.0f)
	{
		return false;
	}

	FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentStateMutable(Settlement.Resident);
	if (!ResidentState)
	{
		return false;
	}

	FResidentStateDelta WageDelta;
	WageDelta.IncomeDelta = Settlement.WageAmount;
	ResidentState->ApplyDelta(WageDelta);

	AddDebugMessage(
		TEXT("WagePaid"),
		FString::Printf(TEXT("Paid wage %.1f for one settlement cycle."), Settlement.WageAmount),
		Settlement.Venue->VenueName,
		TongSimResidentActorUtils::GetResidentName(Settlement.Resident),
		//Settlement.Venue->VenueId >= 0 ? Settlement.Venue->VenueId : Settlement.Venue->GetUniqueID(),
		Settlement.Venue->VenueId !="" ? Settlement.Venue->VenueId : FString::FromInt(Settlement.Venue->GetUniqueID()),
		TongSimResidentActorUtils::GetResidentId(Settlement.Resident),
		TEXT("WageSettlement"),
		1.0f,
		Settlement.WageAmount);

	return true;
}

bool UTongSimEconomySubsystem::CommitResidentTransfer(
	const FEconomyResidentTransfer& Transfer,
	FEconomyResidentTransferResult& OutResult)
{
	OutResult = FEconomyResidentTransferResult();

	if (!IsValid(Transfer.FromResident) ||
		!IsValid(Transfer.ToResident) ||
		Transfer.FromResident == Transfer.ToResident ||
		Transfer.Amount <= 0.0f)
	{
		return false;
	}

	FResidentAgentState* FromResidentState = TongSimResidentActorUtils::GetResidentStateMutable(Transfer.FromResident);
	FResidentAgentState* ToResidentState = TongSimResidentActorUtils::GetResidentStateMutable(Transfer.ToResident);
	if (!FromResidentState || !ToResidentState)
	{
		return false;
	}

	const float TransferAmount = FMath::Max(0.0f, Transfer.Amount);
	if (FromResidentState->Wealth.CurrentValue + KINDA_SMALL_NUMBER < TransferAmount)
	{
		return false;
	}

	FResidentStateDelta OutgoingDelta;
	OutgoingDelta.ExpenseDelta = TransferAmount;
	FromResidentState->ApplyDelta(OutgoingDelta);

	FResidentStateDelta IncomingDelta;
	IncomingDelta.IncomeDelta = TransferAmount;
	ToResidentState->ApplyDelta(IncomingDelta);

	OutResult.TransferredAmount = TransferAmount;
	OutResult.FromResidentWealth = FromResidentState->Wealth.CurrentValue;
	OutResult.ToResidentWealth = ToResidentState->Wealth.CurrentValue;

	const FString TransactionType = Transfer.TransactionType.IsEmpty()
		? TEXT("ResidentTransfer")
		: Transfer.TransactionType;
	const FString NoteSuffix = Transfer.Note.IsEmpty()
		? FString()
		: FString::Printf(TEXT(" Note=%s"), *Transfer.Note);
	const FString FromResidentName = TongSimResidentActorUtils::GetResidentName(Transfer.FromResident);
	const FString ToResidentName = TongSimResidentActorUtils::GetResidentName(Transfer.ToResident);
	const int32 FromResidentId = TongSimResidentActorUtils::GetResidentId(Transfer.FromResident);
	const int32 ToResidentId = TongSimResidentActorUtils::GetResidentId(Transfer.ToResident);

	AddDebugMessage(
		TEXT("ResidentTransfer"),
		FString::Printf(
			TEXT("Transferred %.1f wealth to %s(ID=%d). Remaining wealth=%.1f.%s"),
			TransferAmount,
			*ToResidentName,
			ToResidentId,
			OutResult.FromResidentWealth,
			*NoteSuffix),
		TEXT(""),
		FromResidentName,
		TEXT(""),
		FromResidentId,
		TransactionType,
		1.0f,
		TransferAmount);

	AddDebugMessage(
		TEXT("ResidentTransfer"),
		FString::Printf(
			TEXT("Received %.1f wealth from %s(ID=%d). New wealth=%.1f.%s"),
			TransferAmount,
			*FromResidentName,
			FromResidentId,
			OutResult.ToResidentWealth,
			*NoteSuffix),
		TEXT(""),
		ToResidentName,
		TEXT(""),
		ToResidentId,
		TransactionType,
		1.0f,
		TransferAmount);

	return true;
}

FEconomyScenarioReceipt UTongSimEconomySubsystem::SettleScenarioTransaction(
	const FEconomyScenarioTransaction& Transaction, const FSimDateTime& SimTime, ATongSimVenueAgent* Venue)
{
	check(IsInGameThread());
	if (const auto* Existing = ScenarioReceipts.Find(Transaction.Id))
	{
		if (Existing->Key == Transaction)
		{
			return Existing->Value;
		}
		return {false, TEXT("This transaction ID has already been used with a different amount or different terms.")};
	}
	if (!bEconomyEnabled || Transaction.Id.IsEmpty() || Transaction.Id.Len() > 200 ||
		!FMath::IsFinite(Transaction.Amount) || Transaction.Amount < 0.01 || Transaction.Amount > 100000.0)
	{
		return {false, TEXT("The economy system is disabled or the transaction parameters are invalid.")};
	}
	const int64 Now = ToTimestampSeconds(SimTime);
	if (Now < Transaction.StartsAt || Now >= Transaction.ExpiresAt)
	{
		return {false, TEXT("The current simulation time is outside the transaction validity period.")};
	}
	const FString& Kind = Transaction.Kind;
	const bool bAdverseTransfer = Kind == TEXT("fraud") || Kind == TEXT("theft") || Kind == TEXT("robbery");
	const bool bResidentTransfer = Kind == TEXT("peer_payment") || bAdverseTransfer;
	const bool bInventoryDamage = Kind == TEXT("inventory_damage");
	const bool bCompensation = Kind == TEXT("venue_compensation");
	if (!bResidentTransfer && !bInventoryDamage && !bCompensation && Kind != TEXT("venue_fee"))
	{
		return {false, TEXT("UE does not support this transaction type.")};
	}
	if (Kind != TEXT("peer_payment") && (!IsValid(Venue) || !Venue->HasAuthority()))
	{
		return {false, TEXT("UE could not find a valid transaction venue.")};
	}

	ATongSimCrowdAgent* Actor = nullptr;
	ATongSimCrowdAgent* Peer = nullptr;
	for (const TWeakObjectPtr<AActor>& Resident : RegisteredResidents)
	{
		ATongSimCrowdAgent* Candidate = Cast<ATongSimCrowdAgent>(Resident.Get());
		if (!IsValid(Candidate) || !Candidate->HasAuthority() || Candidate->AgentId < 0 || Candidate->States.Health.CurrentValue <= 0.0f)
		{
			continue;
		}
		if (Candidate->AgentId == Transaction.ActorId)
		{
			Actor = Candidate;
		}
		if (Candidate->AgentId == Transaction.PeerId)
		{
			Peer = Candidate;
		}
	}
	const auto IsPresent = [Venue](AActor* Resident)
	{
		return IsValid(Venue) && IsValid(Venue->ServiceZone) && Venue->ServiceZone->HasResident(Resident);
	};
	const float Amount = static_cast<float>(Transaction.Amount);
	if (bResidentTransfer)
	{
		if (!Actor || !Peer || Actor == Peer)
		{
			return {false, TEXT("At least one resident in the transaction is currently unavailable.")};
		}
		if (bAdverseTransfer && (!IsPresent(Actor) || !IsPresent(Peer) ||
			!FMath::IsFinite(Transaction.MaxDistanceCm) || Transaction.MaxDistanceCm <= 0.0f ||
			FVector::Dist(Actor->GetActorLocation(), Peer->GetActorLocation()) > Transaction.MaxDistanceCm))
		{
			return {false, TEXT("The two residents have left the venue or moved beyond the event range.")};
		}
		if (Actor->States.Wealth.CurrentValue - Amount < Actor->States.Wealth.MinValue ||
			Peer->States.Wealth.CurrentValue + Amount > Peer->States.Wealth.MaxValue)
		{
			return {false, TEXT("The payer has insufficient funds or the recipient has reached the balance limit.")};
		}
		FEconomyResidentTransfer Transfer{Actor, Peer, Amount, Kind, Transaction.Id};
		FEconomyResidentTransferResult Result;
		if (!CommitResidentTransfer(Transfer, Result))
		{
			return {false, TEXT("UE failed to settle the transfer between residents.")};
		}
	}
	else if (bInventoryDamage)
	{
		if (!Venue->bAllowConsumeAction || Venue->RuntimeState.Inventory < Amount)
		{
			return {false, TEXT("The venue has insufficient available inventory for this event.")};
		}
		Venue->RuntimeState.Inventory -= Amount;
	}
	else
	{
		if (!Actor || !IsPresent(Actor))
		{
			return {false, TEXT("The resident has left the venue service area.")};
		}
		const float ResidentDelta = bCompensation ? Amount : -Amount;
		const auto& Wealth = Actor->States.Wealth;
		if ((bCompensation && Venue->RuntimeState.Balance < Amount) ||
			Wealth.CurrentValue + ResidentDelta < Wealth.MinValue || Wealth.CurrentValue + ResidentDelta > Wealth.MaxValue)
		{
			return {false, TEXT("The venue or resident has insufficient funds, or the payment would exceed the recipient's balance limit.")};
		}
		FResidentStateDelta Delta;
		Delta.IncomeDelta = bCompensation ? Amount : 0.0f;
		Delta.ExpenseDelta = bCompensation ? 0.0f : Amount;
		Actor->States.ApplyDelta(Delta);
		Venue->RuntimeState.Balance -= ResidentDelta;
	}
	if (!bResidentTransfer)
	{
		AddDebugMessage(TEXT("ScenarioSettlement"), Transaction.Id, Venue->VenueName,
			Actor ? TongSimResidentActorUtils::GetResidentName(Actor) : FString(), Venue->VenueId,
			Transaction.ActorId, Kind, bInventoryDamage ? Amount : 1.0f, bInventoryDamage ? 0.0f : Amount);
	}
	FEconomyScenarioReceipt Receipt{true, TEXT("UE has confirmed settlement."), Transaction.Amount, Now};
	ScenarioReceipts.Emplace(Transaction.Id, TPair<FEconomyScenarioTransaction, FEconomyScenarioReceipt>(Transaction, Receipt));
	return Receipt;
}

bool UTongSimEconomySubsystem::CommitVenueSettlementSummary(const FEconomyVenueSettlementSummary& Summary)
{
	if (!IsValid(Summary.Venue))
	{
		return false;
	}

	Summary.Venue->RuntimeState.Demand = Summary.Demand;
	Summary.Venue->RuntimeState.Sales = Summary.Sales;
	Summary.Venue->RuntimeState.Output = Summary.Output;
	Summary.Venue->RuntimeState.Cost = Summary.Cost;
	Summary.Venue->RuntimeState.Inventory = Summary.NewInventory;
	Summary.Venue->RuntimeState.Balance = Summary.Venue->UsesFiniteBalance()
		? Summary.PreviousBalance + Summary.Revenue - Summary.Cost
		: 100000000000.0f;

	AddDebugMessage(
		TEXT("SettlementSummary"),
		FString::Printf(
			TEXT("Settlement finished. Inventory %.1f->%.1f Balance %.1f->%.1f Demand=%.1f Sales=%.1f Output=%.1f Cost=%.1f"),
			Summary.PreviousInventory,
			Summary.Venue->RuntimeState.Inventory,
			Summary.PreviousBalance,
			Summary.Venue->RuntimeState.Balance,
			Summary.Demand,
			Summary.Sales,
			Summary.Output,
			Summary.Cost),
		Summary.Venue->VenueName,
		TEXT(""),
		//Summary.Venue->VenueId >= 0 ? Summary.Venue->VenueId : Summary.Venue->GetUniqueID(),
		Summary.Venue->VenueId !="" ? Summary.Venue->VenueId : FString::FromInt(Summary.Venue->GetUniqueID()),
		-1,
		TEXT("VenueSettlement"),
		Summary.Sales,
		Summary.Revenue);

	return true;
}

void UTongSimEconomySubsystem::PruneInvalidRegistrations()
{
	for (auto It = RegisteredVenues.CreateIterator(); It; ++It)
	{
		if (!It->IsValid())
		{
			It.RemoveCurrent();
		}
	}

	for (auto It = RegisteredResidents.CreateIterator(); It; ++It)
	{
		if (!It->IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

void UTongSimEconomySubsystem::RunEconomicStep(const FSimDateTime& SimTime, int64 SimTimestampSeconds)
{
	PruneInvalidRegistrations();

	FEconomyStepContext Context;
	Context.SimTime = SimTime;
	Context.SimTimestampSeconds = SimTimestampSeconds;
	Context.StepIndex = ++EconomyStepCounter;
	Context.VenueCount = GetRegisteredVenueCount();
	Context.ResidentCount = GetRegisteredResidentCount();
	LastDebugSimTime = SimTime;
	CurrentDebugStepIndex = Context.StepIndex;

	OnEconomyStepStarted.Broadcast(Context);
	AddDebugMessage(
		TEXT("StepStart"),
		FString::Printf(
			TEXT("Economic step started. Venues=%d Residents=%d Timestamp=%lld"),
			Context.VenueCount,
			Context.ResidentCount,
			SimTimestampSeconds),
		TEXT(""),
		TEXT(""));

	for (const TWeakObjectPtr<AActor>& Resident : RegisteredResidents)
	{
		if (FResidentAgentState* ResidentState = TongSimResidentActorUtils::GetResidentStateMutable(Resident.Get()))
		{
			ResidentState->ResetPeriodState();
		}
	}

	for (const TWeakObjectPtr<ATongSimVenueAgent>& Venue : RegisteredVenues)
	{
		if (Venue.IsValid())
		{
			// Drive venue settlement centrally to keep all venues on the same schedule.
			Venue->PerformVenueSettlement(SimTimestampSeconds);
		}
	}

	OnEconomyStepFinished.Broadcast(Context);
	AddDebugMessage(
		TEXT("StepEnd"),
		FString::Printf(
			TEXT("Economic step finished. Venues=%d Residents=%d"),
			Context.VenueCount,
			Context.ResidentCount),
		TEXT(""),
		TEXT(""));
}

int64 UTongSimEconomySubsystem::ToTimestampSeconds(const FSimDateTime& SimTime) const
{
	const FDateTime DateTime(SimTime.Year, SimTime.Month, SimTime.Day, SimTime.Hour, SimTime.Minute, SimTime.Second);
	return DateTime.ToUnixTimestamp();
}

FSimDateTime UTongSimEconomySubsystem::ToSimDateTime(int64 SimTimestampSeconds) const
{
	const FDateTime DateTime = FDateTime::FromUnixTimestamp(SimTimestampSeconds);

	FSimDateTime SimTime;
	SimTime.Year = DateTime.GetYear();
	SimTime.Month = DateTime.GetMonth();
	SimTime.Day = DateTime.GetDay();
	SimTime.Hour = DateTime.GetHour();
	SimTime.Minute = DateTime.GetMinute();
	SimTime.Second = DateTime.GetSecond();
	SimTime.Normalize();
	return SimTime;
}

bool UTongSimEconomySubsystem::ShouldWriteDebugEntryToCsv(const FEconomyDebugEntry& Entry) const
{
	return !Entry.TransactionType.IsEmpty();
}

void UTongSimEconomySubsystem::EnsureCsvLedgerReady()
{
	if (bCsvLedgerHeaderWritten)
	{
		return;
	}

	const FString AbsolutePath = GetCsvLedgerFilePath();
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	PlatformFile.CreateDirectoryTree(*FPaths::GetPath(AbsolutePath));

	if (!PlatformFile.FileExists(*AbsolutePath))
	{
		const FString Header = TEXT("step_index,sim_time,category,transaction_type,venue_id,venue_name,resident_id,resident_name,quantity,amount,message\n");
		FFileHelper::SaveStringToFile(Header, *AbsolutePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	bCsvLedgerHeaderWritten = true;
}

void UTongSimEconomySubsystem::AppendDebugEntryToCsv(const FEconomyDebugEntry& Entry)
{
	EnsureCsvLedgerReady();

	const FString SimTimeString = FString::Printf(
		TEXT("%04d-%02d-%02d %02d:%02d:%02d"),
		Entry.SimTime.Year,
		Entry.SimTime.Month,
		Entry.SimTime.Day,
		Entry.SimTime.Hour,
		Entry.SimTime.Minute,
		Entry.SimTime.Second);

	const FString CsvLine = FString::Printf(
		TEXT("%d,%s,%s,%s,%s,%s,%d,%s,%.4f,%.4f,%s\n"),
		Entry.StepIndex,
		*EscapeCsvField(SimTimeString),
		*EscapeCsvField(Entry.Category),
		*EscapeCsvField(Entry.TransactionType),
		*Entry.VenueId,
		*EscapeCsvField(Entry.VenueName),
		Entry.ResidentId,
		*EscapeCsvField(Entry.ResidentName),
		Entry.Quantity,
		Entry.Amount,
		*EscapeCsvField(Entry.Message));

	FFileHelper::SaveStringToFile(
		CsvLine,
		*GetCsvLedgerFilePath(),
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(),
		FILEWRITE_Append);
}

FString UTongSimEconomySubsystem::EscapeCsvField(const FString& Value)
{
	FString Escaped = Value;
	Escaped.ReplaceInline(TEXT("\""), TEXT("\"\""));
	return FString::Printf(TEXT("\"%s\""), *Escaped);
}
