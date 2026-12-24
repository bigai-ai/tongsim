#include "TongSimVenueManager.h"
#include "TongSimEconomySubsystem.h"

#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TongSimResidentZoneSensorComponent.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogTongSimVenueManager, Log, All);

ATongSimVenueManager::ATongSimVenueManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ATongSimVenueManager::BeginPlay()
{
	Super::BeginPlay();

	if (bManagerEnabled && bAutoDiscoverOnBeginPlay)
	{
		DiscoverAndRegisterVenues();
		ApplyAreaLabelConfigToVenues();
	}
}

void ATongSimVenueManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bEnableVenueStatePersistence && bAutoSaveVenueStateOnEndPlay)
	{
		SaveManagedVenueStatesToDisk();
	}

	ManagedVenues.Empty();
	CachedVenueSavedStates.Reset();
	AutoRestoredVenuePersistenceKeys.Reset();
	bVenueStateCacheLoaded = false;
	Super::EndPlay(EndPlayReason);
}

void ATongSimVenueManager::DiscoverAndRegisterVenues()
{
	ManagedVenues.Empty();

	if (!bManagerEnabled)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimVenueAgent::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		RegisterVenue(Cast<ATongSimVenueAgent>(Actor));
	}
}

void ATongSimVenueManager::ApplyAreaLabelConfigToVenues()
{
	const FString FilePath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT("../examples/survival/configs/area_label.json")));

	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *FilePath))
	{
		UE_LOG(LogTongSimVenueManager, Error, TEXT("[AreaLabel] Failed to read %s"), *FilePath);
		return;
	}

	TSharedPtr<FJsonObject> AreaLabelRoot;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, AreaLabelRoot) || !AreaLabelRoot.IsValid())
	{
		UE_LOG(LogTongSimVenueManager, Error, TEXT("[AreaLabel] Failed to parse %s"), *FilePath);
		return;
	}

	for (const TPair<FString, ATongSimVenueAgent*>& Pair : ManagedVenues)
	{
		ATongSimVenueAgent* Venue = Pair.Value;
		if (!IsValid(Venue))
		{
			continue;
		}

		TSharedPtr<FJsonObject> Entry;

		if (!Venue->VenueId.IsEmpty())
		{
			const TSharedPtr<FJsonValue>* Found = AreaLabelRoot->Values.Find(Venue->VenueId);
			if (Found && Found->IsValid())
			{
				Entry = (*Found)->AsObject();
			}
		}

		if (!Entry.IsValid() && !Venue->VenueName.IsEmpty())
		{
			const TSharedPtr<FJsonValue>* Found = AreaLabelRoot->Values.Find(Venue->VenueName);
			if (Found && Found->IsValid())
			{
				Entry = (*Found)->AsObject();
			}
		}

		if (!Entry.IsValid())
		{
			continue;
		}

		int32 MaxEmployeeCount = 0;
		if (Entry->TryGetNumberField(TEXT("MaxEmployeeCount"), MaxEmployeeCount))
		{
			Venue->SetEmployeeCount(MaxEmployeeCount);
		}

		double Wage = 0.0;
		if (!Venue->HasMarketProfile() && Entry->TryGetNumberField(TEXT("Wage"), Wage))
		{
			Venue->SetWage(static_cast<float>(Wage));
		}

		FString OpeningHourText;
		if (Entry->TryGetStringField(TEXT("opening_hour"), OpeningHourText))
		{
			Venue->OpeningHourText = OpeningHourText;
		}

		FString StartTimeText;
		FString EndTimeText;
		OpeningHourText.Split(TEXT("-"), &StartTimeText, &EndTimeText);

		FString StartHourText;
		FString StartMinuteText;
		StartTimeText.Split(TEXT(":"), &StartHourText, &StartMinuteText);

		FString EndHourText;
		FString EndMinuteText;
		EndTimeText.Split(TEXT(":"), &EndHourText, &EndMinuteText);

		const float StartTime = FCString::Atoi(*StartHourText) + FCString::Atoi(*StartMinuteText) / 60.0f;
		const float EndTime = FCString::Atoi(*EndHourText) + FCString::Atoi(*EndMinuteText) / 60.0f;

		if (!Venue->ServiceZone)
		{
			continue;
		}

		Venue->ServiceZone->ActiveTimeRanges.Reset();
		if (StartTime == 0.0f && EndTime == 24.0f)
		{
			Venue->ServiceZone->bAlwaysActive = true;
		}
		else
		{
			Venue->ServiceZone->bAlwaysActive = false;
			FZoneTimeRange& OpeningRange = Venue->ServiceZone->ActiveTimeRanges.AddDefaulted_GetRef();
			OpeningRange.StartTime = StartTime;
			OpeningRange.EndTime = EndTime;
		}

		const TSharedPtr<FJsonObject>* RolesObject = nullptr;
		if (!Entry->TryGetObjectField(TEXT("roles"), RolesObject) || !RolesObject || !RolesObject->IsValid())
		{
			continue;
		}

		Venue->Roles.Reset();

		const UEnum* RoleEnum = StaticEnum<ETongSimRoleId>();
		const UEnum* SkillEnum = StaticEnum<ETongSimSkillId>();

		for (const TPair<FString, TSharedPtr<FJsonValue>>& RolePair : (*RolesObject)->Values)
		{
			const TSharedPtr<FJsonObject> RoleJson = RolePair.Value.IsValid() ? RolePair.Value->AsObject() : nullptr;
			if (!RoleJson.IsValid())
			{
				continue;
			}

			FTongSimRole ParsedRole;

			if (RoleEnum)
			{
				const int64 RoleValue = RoleEnum->GetValueByNameString(RolePair.Key);
				if (RoleValue != INDEX_NONE)
				{
					ParsedRole.Id = static_cast<ETongSimRoleId>(RoleValue);
				}
			}

			RoleJson->TryGetNumberField(TEXT("Edu"), ParsedRole.Requirement.Edu);
			RoleJson->TryGetNumberField(TEXT("Physical"), ParsedRole.Requirement.Physical);
			RoleJson->TryGetNumberField(TEXT("Cognitive"), ParsedRole.Requirement.Cognitive);
			RoleJson->TryGetNumberField(TEXT("Social"), ParsedRole.Requirement.Social);
			RoleJson->TryGetNumberField(TEXT("Empathy"), ParsedRole.Requirement.Empathy);
			RoleJson->TryGetNumberField(TEXT("Professional"), ParsedRole.Requirement.Professional);
			RoleJson->TryGetNumberField(TEXT("Creativity"), ParsedRole.Requirement.Creativity);

			FString SkillText;
			if (SkillEnum && RoleJson->TryGetStringField(TEXT("Skill"), SkillText))
			{
				const int64 SkillValue = SkillEnum->GetValueByNameString(SkillText);
				if (SkillValue != INDEX_NONE)
				{
					ParsedRole.Requirement.Skill = static_cast<ETongSimSkillId>(SkillValue);
				}
			}

			int32 RoleMaxEmployeeCount = 0;
			if (RoleJson->TryGetNumberField(TEXT("MaxEmployeeCount"), RoleMaxEmployeeCount))
			{
				ParsedRole.RecruitmentCount = RoleMaxEmployeeCount;
			}

			ParsedRole.CurrentCount = 0;
			Venue->Roles.Add(ParsedRole);
		}
	}
}

bool ATongSimVenueManager::RegisterVenue(ATongSimVenueAgent* Venue)
{
	if (!IsValid(Venue))
	{
		return false;
	}

	const FString VenueId = Venue->GetVenueSnapshot(nullptr, 0).VenueId;
	if (VenueId =="")
	{
		return false;
	}

	ManagedVenues.Add(VenueId, Venue);

	if (bEnableVenueStatePersistence && bAutoRestoreVenueStateOnBeginPlay)
	{
		TryAutoRestoreManagedVenueState(Venue);
	}

	return true;
}

void ATongSimVenueManager::UnregisterVenue(ATongSimVenueAgent* Venue)
{
	if (!Venue)
	{
		return;
	}

	const FString VenueId = Venue->GetVenueSnapshot(nullptr, 0).VenueId;
	if (bEnableVenueStatePersistence)
	{
		CaptureManagedVenueStateToCache(Venue);
	}

	ManagedVenues.Remove(VenueId);
}

FString ATongSimVenueManager::GetVenueStateSaveFilePath() const
{
	const auto* Economy = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr;
	if (Economy && !Economy->GetMarketSnapshot().Id.IsEmpty())
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Market"), Economy->GetMarketSnapshot().Id, VenueStateSaveRelativePath);
	return FPaths::Combine(FPaths::ProjectSavedDir(), VenueStateSaveRelativePath);
}

bool ATongSimVenueManager::LoadManagedVenueStatesFromDisk()
{
	CachedVenueSavedStates.Reset();
	AutoRestoredVenuePersistenceKeys.Reset();
	bVenueStateCacheLoaded = true;

	if (!bEnableVenueStatePersistence)
	{
		return false;
	}

	const FString FilePath = GetVenueStateSaveFilePath();
	if (!FPaths::FileExists(FilePath))
	{
		return false;
	}

	FString JsonString;
	if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
	{
		return false;
	}

	FManagedVenueSavedStateCollection StateCollection;
	if (!FJsonObjectConverter::JsonObjectStringToUStruct(JsonString, &StateCollection, 0, 0))
	{
		return false;
	}

	for (const FVenueAgentSavedState& SavedState : StateCollection.Venues)
	{
		const FString Key = BuildVenueStatePersistenceKey(SavedState);
		if (!Key.IsEmpty())
		{
			CachedVenueSavedStates.FindOrAdd(Key) = SavedState;
		}
	}

	return CachedVenueSavedStates.Num() > 0;
}

bool ATongSimVenueManager::SaveManagedVenueStatesToDisk()
{
	if (!bEnableVenueStatePersistence)
	{
		return false;
	}

	for (const auto& Pair : ManagedVenues)
	{
		if (IsValid(Pair.Value) && !Pair.Value->CanSaveMarketState())
		{
			UE_LOG(LogTongSimVenueManager, Warning, TEXT("Market save deferred: %s has outstanding trades or shifts."), *Pair.Key);
			return false;
		}
	}

	for (const TPair<FString, ATongSimVenueAgent*>& Pair : ManagedVenues)
	{
		if (IsValid(Pair.Value))
		{
			CaptureManagedVenueStateToCache(Pair.Value);
		}
	}

	FManagedVenueSavedStateCollection StateCollection;
	StateCollection.Version = 1;

	TArray<FString> Keys;
	CachedVenueSavedStates.GetKeys(Keys);
	Keys.Sort();
	StateCollection.Venues.Reserve(Keys.Num());
	for (const FString& Key : Keys)
	{
		if (const FVenueAgentSavedState* SavedState = CachedVenueSavedStates.Find(Key))
		{
			StateCollection.Venues.Add(*SavedState);
		}
	}

	FString JsonString;
	if (!FJsonObjectConverter::UStructToJsonObjectString(StateCollection, JsonString))
	{
		return false;
	}

	const FString FilePath = GetVenueStateSaveFilePath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	if (!FFileHelper::SaveStringToFile(JsonString, *FilePath))
	{
		return false;
	}

	return true;
}

int32 ATongSimVenueManager::RestoreManagedVenueStatesFromCache()
{
	if (!bEnableVenueStatePersistence)
	{
		return 0;
	}

	if (!bVenueStateCacheLoaded)
	{
		LoadManagedVenueStatesFromDisk();
	}

	int32 RestoredCount = 0;
	for (const TPair<FString, ATongSimVenueAgent*>& Pair : ManagedVenues)
	{
		if (IsValid(Pair.Value) && RestoreManagedVenueStateFromCache(Pair.Value))
		{
			const FString Key = BuildVenueStatePersistenceKey(Pair.Value);
			if (!Key.IsEmpty())
			{
				AutoRestoredVenuePersistenceKeys.Add(Key);
			}
			++RestoredCount;
		}
	}

	return RestoredCount;
}

int32 ATongSimVenueManager::GetManagedVenueCount() const
{
	int32 Count = 0;
	for (const TPair<FString, ATongSimVenueAgent*>& Pair : ManagedVenues)
	{
		if (IsValid(Pair.Value))
		{
			++Count;
		}
	}
	return Count;
}

TArray<FString> ATongSimVenueManager::GRPC_GetManagedVenueIds()
{
	RefreshManagedVenuesIfNeeded();

	TArray<FString> Result;
	ManagedVenues.GetKeys(Result);
	Result.Sort();
	return Result;
}

TArray<FManagedVenueState> ATongSimVenueManager::GRPC_GetManagedVenueStates()
{
	RefreshManagedVenuesIfNeeded();

	TArray<FManagedVenueState> Result;
	Result.Reserve(ManagedVenues.Num());

	for (const TPair<FString, ATongSimVenueAgent*>& Pair : ManagedVenues)
	{
		if (!IsValid(Pair.Value))
		{
			continue;
		}

		Result.Add(BuildManagedVenueState(Pair.Value));
	}

	return Result;
}

TArray<FManagedVenueState> ATongSimVenueManager::GRPC_GetManagedVenueStateById(FString VenueId)
{
	RefreshManagedVenuesIfNeeded();

	TArray<FManagedVenueState> Result;
	if (ATongSimVenueAgent* Venue = FindManagedVenue(VenueId))
	{
		Result.Add(BuildManagedVenueState(Venue));
	}
	return Result;
}

TArray<FManagedVenueState> ATongSimVenueManager::GRPC_GetManagedVenueStatesByIds(const TArray<FString>& VenueIds)
{
	RefreshManagedVenuesIfNeeded();

	TArray<FManagedVenueState> Result;
	Result.Reserve(VenueIds.Num());

	for (FString VenueId : VenueIds)
	{
		if (ATongSimVenueAgent* Venue = FindManagedVenue(VenueId))
		{
			Result.Add(BuildManagedVenueState(Venue));
		}
	}

	return Result;
}
bool ATongSimVenueManager::GRPC_UpdateVenueDecision(FString VenueId, const FVenueDecision& Decision, const FString& Reason)
{
	RefreshManagedVenuesIfNeeded();

	if (ATongSimVenueAgent* Venue = FindManagedVenue(VenueId))
	{
		Venue->ApplyExternalLLMDecision(Decision, Reason);
		return true;
	}

	return false;
}

bool ATongSimVenueManager::GRPC_StartVenuePromotion(const FString& VenueId, const FString& EventId,
	float DiscountFraction, int64 StartsAt, int64 ExpiresAt, float& OutPrice)
{
	RefreshManagedVenuesIfNeeded();
	ATongSimVenueAgent* Venue = FindManagedVenue(VenueId);
	return Venue && Venue->StartPromotion(EventId, DiscountFraction, StartsAt, ExpiresAt, OutPrice);
}

ATongSimVenueAgent* ATongSimVenueManager::FindVenueForEconomy(const FString& VenueId)
{
	RefreshManagedVenuesIfNeeded();
	if (ATongSimVenueAgent* Exact = FindManagedVenue(VenueId))
	{
		return Exact;
	}
	const auto Normalize = [](const FString& Value)
	{
		FString Key;
		for (TCHAR Character : Value)
		{
			if (FChar::IsAlnum(Character))
			{
				Key.AppendChar(FChar::ToLower(Character));
			}
		}
		return Key;
	};
	const FString Key = Normalize(VenueId);
	ATongSimVenueAgent* Match = nullptr;
	for (const auto& Entry : ManagedVenues)
	{
		if (IsValid(Entry.Value) && Normalize(Entry.Key) == Key)
		{
			if (Match)
			{
				return nullptr;
			}
			Match = Entry.Value;
		}
	}
	return Match;
}

bool ATongSimVenueManager::ApplyVenueEconomyDecision(const FString& VenueId, const FVenueDecision& Decision,
	const FString& Reason, float ExpectedBasePrice, float ExpectedWage, bool bExpectedFixedBalance, FString& OutMessage)
{
	RefreshManagedVenuesIfNeeded();
	if (ATongSimVenueAgent* Venue = FindManagedVenue(VenueId))
	{
		return Venue->ApplyVenueEconomyDecision(Decision, Reason, ExpectedBasePrice, ExpectedWage, bExpectedFixedBalance, OutMessage);
	}
	OutMessage = FString::Printf(TEXT("Venue not found: %s"), *VenueId);
	return false;
}

FManagedVenuePromptResult ATongSimVenueManager::GRPC_GetVenueDecisionPromptById(
	FString VenueId,
	int32 MaxBulletinMessages)
{
	return GetVenueDecisionPrompt(VenueId, false);
}

FManagedVenuePromptResult ATongSimVenueManager::GetVenueDecisionPrompt(
	const FString& VenueId, bool bIncludeEconomy)
{
	RefreshManagedVenuesIfNeeded();

	FManagedVenuePromptResult Result;
	if (ATongSimVenueAgent* Venue = FindManagedVenue(VenueId))
	{
		Result.bSuccess = true;
		Result.Message = TEXT("OK");
		Result.Snapshot = Venue->GetVenueSnapshot(nullptr);
		Result.VenueId = Result.Snapshot.VenueId;
		Result.VenueName = Result.Snapshot.VenueName;
		if (bIncludeEconomy)
		{
			Result.Economy = Venue->GetEconomyDecisionContext();
		}
		else
		{
			Result.Prompt = Venue->BuildExternalLLMDecisionPrompt();
		}
		return Result;
	}

	Result.Message = FString::Printf(TEXT("Venue not found: %s"), *VenueId);
	return Result;
}

bool ATongSimVenueManager::GRPC_SetVenuePriceAndWage(
	FString VenueId,
	float NewPrice,
	float NewWage,
	const FString& Reason)
{
	RefreshManagedVenuesIfNeeded();

	if (ATongSimVenueAgent* Venue = FindManagedVenue(VenueId))
	{
		FVenueDecision Decision = Venue->LastAppliedDecision;
		Decision.TargetPrice = NewPrice;
		Decision.TargetWage = NewWage;

		// Preserve MaxEmployees when updating only price and wages.
		Decision.TargetEmployeeCount = Venue->RuntimeState.MaxEmployees;
		Venue->ApplyExternalLLMDecision(Decision, Reason);
		return true;
	}

	return false;
}

ATongSimVenueAgent* ATongSimVenueManager::FindCurrentVenueForAgent(const AActor* Agent)
{
	RefreshManagedVenuesIfNeeded();

	return FindCurrentVenueForAgentWithoutRefresh(Agent);
}

ATongSimVenueAgent* ATongSimVenueManager::FindCurrentVenueForAgentWithoutRefresh(const AActor* Agent) const
{
	if (!IsValid(Agent))
	{
		return nullptr;
	}

	ATongSimVenueAgent* BestVenue = nullptr;
	double BestDistanceSquared = TNumericLimits<double>::Max();
	for (const TPair<FString, ATongSimVenueAgent*>& Pair : ManagedVenues)
	{
		ATongSimVenueAgent* Venue = Pair.Value;
		if (!IsValid(Venue) || !IsValid(Venue->ServiceZone) || !Venue->ServiceZone->HasResident(const_cast<AActor*>(Agent)))
		{
			continue;
		}

		const double DistanceSquared = FVector::DistSquared(Venue->GetActorLocation(), Agent->GetActorLocation());
		if (DistanceSquared < BestDistanceSquared)
		{
			BestDistanceSquared = DistanceSquared;
			BestVenue = Venue;
		}
	}

	return BestVenue;
}

void ATongSimVenueManager::RefreshManagedVenuesIfNeeded()
{
	if (!bManagerEnabled)
	{
		return;
	}

	if (bAutoRefreshBeforeGrpcQueries)
	{
		DiscoverAndRegisterVenues();
	}
	else
	{
		PruneInvalidVenues();
	}
}

void ATongSimVenueManager::PruneInvalidVenues()
{
	for (auto It = ManagedVenues.CreateIterator(); It; ++It)
	{
		if (!IsValid(It.Value()))
		{
			It.RemoveCurrent();
		}
	}
}

FManagedVenueState ATongSimVenueManager::BuildManagedVenueState(const ATongSimVenueAgent* Venue) const
{
	FManagedVenueState State;
	if (!IsValid(Venue))
	{
		return State;
	}

	State.Snapshot = Venue->GetVenueSnapshot(nullptr);
	State.VenueId = State.Snapshot.VenueId;
	State.VenueName = State.Snapshot.VenueName;
	State.Location = Venue->GetActorLocation();
	State.Transform = Venue->GetActorTransform();
	return State;
}

ATongSimVenueAgent* ATongSimVenueManager::FindManagedVenue(FString VenueId)
{
	if (ATongSimVenueAgent** FoundVenue = ManagedVenues.Find(VenueId))
	{
		return IsValid(*FoundVenue) ? *FoundVenue : nullptr;
	}

	return nullptr;
}

FString ATongSimVenueManager::BuildVenueStatePersistenceKey(const ATongSimVenueAgent* Venue) const
{
	if (!IsValid(Venue))
	{
		return FString();
	}

	if (!Venue->VenueId.IsEmpty())
	{
		return FString::Printf(TEXT("id:%s"), *Venue->VenueId);
	}

	if (!Venue->VenueName.IsEmpty())
	{
		return FString::Printf(TEXT("name:%s"), *Venue->VenueName);
	}

	return FString();
}

FString ATongSimVenueManager::BuildVenueStatePersistenceKey(const FVenueAgentSavedState& SavedState) const
{
	if (!SavedState.VenueId.IsEmpty())
	{
		return FString::Printf(TEXT("id:%s"), *SavedState.VenueId);
	}

	if (!SavedState.VenueName.IsEmpty())
	{
		return FString::Printf(TEXT("name:%s"), *SavedState.VenueName);
	}

	return FString();
}

void ATongSimVenueManager::CaptureManagedVenueStateToCache(ATongSimVenueAgent* Venue)
{
	if (!IsValid(Venue))
	{
		return;
	}

	const FString Key = BuildVenueStatePersistenceKey(Venue);
	if (Key.IsEmpty())
	{
		return;
	}

	CachedVenueSavedStates.FindOrAdd(Key) = Venue->CaptureVenueSavedState();
}

bool ATongSimVenueManager::RestoreManagedVenueStateFromCache(ATongSimVenueAgent* Venue)
{
	if (!IsValid(Venue))
	{
		return false;
	}

	const FString Key = BuildVenueStatePersistenceKey(Venue);
	if (Key.IsEmpty())
	{
		return false;
	}

	const FVenueAgentSavedState* SavedState = CachedVenueSavedStates.Find(Key);
	if (!SavedState)
	{
		return false;
	}

	return Venue->RestoreVenueSavedState(*SavedState);
}

bool ATongSimVenueManager::TryAutoRestoreManagedVenueState(ATongSimVenueAgent* Venue)
{
	if (!IsValid(Venue))
	{
		return false;
	}

	const FString Key = BuildVenueStatePersistenceKey(Venue);
	if (Key.IsEmpty() || AutoRestoredVenuePersistenceKeys.Contains(Key))
	{
		return false;
	}

	if (!RestoreManagedVenueStateFromCache(Venue))
	{
		return false;
	}

	AutoRestoredVenuePersistenceKeys.Add(Key);
	return true;
}
