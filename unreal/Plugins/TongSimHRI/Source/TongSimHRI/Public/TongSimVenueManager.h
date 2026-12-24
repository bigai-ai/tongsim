#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TongSimVenueAgent.h"
#include "TongSimVenueManager.generated.h"

USTRUCT(BlueprintType)
struct FManagedVenueState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager")
	FString VenueId = "";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager")
	FString VenueName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager")
	FTransform Transform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager")
	FVenueAgentGrpcSnapshot Snapshot;
};

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FManagedVenueSavedStateCollection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue Manager|Save")
	int32 Version = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue Manager|Save")
	TArray<FVenueAgentSavedState> Venues;

	// Checkpoints also preserve which shops have switched to external decisions.
	UPROPERTY(SaveGame)
	TMap<FString, bool> ExternalDecisionControl;
};

USTRUCT(BlueprintType)
struct FManagedVenuePromptResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager|GRPC")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager|GRPC")
	FString Message;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager|GRPC")
	FString VenueId = "";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager|GRPC")
	FString VenueName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager|GRPC")
	FString Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Venue Manager|GRPC")
	FVenueAgentGrpcSnapshot Snapshot;
	TOptional<FVenueEconomyDecisionContext> Economy;
};

UCLASS()
class TONGSIMHRI_API ATongSimVenueManager : public AActor
{
	GENERATED_BODY()

protected:
	ATongSimVenueManager();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue Manager")
	bool bManagerEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue Manager")
	bool bAutoDiscoverOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue Manager")
	bool bAutoRefreshBeforeGrpcQueries = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue Manager|Save")
	bool bEnableVenueStatePersistence = true;

	// Load the disk cache at BeginPlay and restore each venue after registration.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue Manager|Save", meta = (EditCondition = "bEnableVenueStatePersistence"))
	bool bAutoRestoreVenueStateOnBeginPlay = true;

	// Save all registered venues before clearing the registry at EndPlay.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue Manager|Save", meta = (EditCondition = "bEnableVenueStatePersistence"))
	bool bAutoSaveVenueStateOnEndPlay = true;

	// Venue state JSON path relative to Saved.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue Manager|Save", meta = (EditCondition = "bEnableVenueStatePersistence"))
	FString VenueStateSaveRelativePath = TEXT("Economy/VenueStates.json");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Venue Manager")
	TMap<FString, ATongSimVenueAgent*> ManagedVenues;

public:
	UFUNCTION(BlueprintCallable, Category = "Venue Manager")
	void DiscoverAndRegisterVenues();

	UFUNCTION(BlueprintCallable, Category = "Venue Manager")
	bool RegisterVenue(ATongSimVenueAgent* Venue);

	UFUNCTION(BlueprintCallable, Category = "Venue Manager")
	void UnregisterVenue(ATongSimVenueAgent* Venue);

	UFUNCTION(BlueprintPure, Category = "Venue Manager|Save")
	FString GetVenueStateSaveFilePath() const;

	UFUNCTION(BlueprintCallable, Category = "Venue Manager|Save")
	bool LoadManagedVenueStatesFromDisk();

	UFUNCTION(BlueprintCallable, Category = "Venue Manager|Save")
	bool SaveManagedVenueStatesToDisk();

	UFUNCTION(BlueprintCallable, Category = "Venue Manager|Save")
	int32 RestoreManagedVenueStatesFromCache();

	UFUNCTION(BlueprintPure, Category = "Venue Manager")
	int32 GetManagedVenueCount() const;

	UFUNCTION(BlueprintCallable, Category = "Venue Manager|GRPC")
	TArray<FString> GRPC_GetManagedVenueIds();

	UFUNCTION(BlueprintCallable, Category = "Venue Manager|GRPC")
	TArray<FManagedVenueState> GRPC_GetManagedVenueStates();
	
	UFUNCTION(BlueprintCallable, Category = "Venue Manager|GRPC")
	TArray<FManagedVenueState> GRPC_GetManagedVenueStateById(FString VenueId);

	UFUNCTION(BlueprintCallable, Category = "Venue Manager|GRPC")
	TArray<FManagedVenueState> GRPC_GetManagedVenueStatesByIds(const TArray<FString>& VenueIds);

	UFUNCTION(BlueprintCallable, Category = "Venue Manager|GRPC")
	bool GRPC_UpdateVenueDecision(FString VenueId, const FVenueDecision& Decision, const FString& Reason);
	bool ApplyVenueEconomyDecision(const FString& VenueId, const FVenueDecision& Decision, const FString& Reason,
		float ExpectedBasePrice, float ExpectedWage, bool bExpectedFixedBalance, FString& OutMessage);
	bool GRPC_StartVenuePromotion(const FString& VenueId, const FString& EventId, float DiscountFraction,
		int64 StartsAt, int64 ExpiresAt, float& OutPrice);
	ATongSimVenueAgent* FindVenueForEconomy(const FString& VenueId);

	// Return a structured Snapshot alongside Prompt so callers need not parse text.
	// MaxBulletinMessages is ignored; retained for existing blueprint pins.
	UFUNCTION(BlueprintCallable, Category = "Venue Manager|GRPC")
	FManagedVenuePromptResult GRPC_GetVenueDecisionPromptById(FString VenueId, int32 MaxBulletinMessages = 10);
	FManagedVenuePromptResult GetVenueDecisionPrompt(const FString& VenueId, bool bIncludeEconomy);

	// Preserve the venue's current MaxEmployees when updating price and wages.
	UFUNCTION(BlueprintCallable, Category = "Venue Manager|GRPC")
	bool GRPC_SetVenuePriceAndWage(FString VenueId, float NewPrice, float NewWage, const FString& Reason = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "Venue Manager")
	ATongSimVenueAgent* FindCurrentVenueForAgent(const AActor* Agent);

	// Use the existing registry without refreshing, suitable for frequent UI lookups.
	ATongSimVenueAgent* FindCurrentVenueForAgentWithoutRefresh(const AActor* Agent) const;

private:
	void RefreshManagedVenuesIfNeeded();

	void PruneInvalidVenues();

	FManagedVenueState BuildManagedVenueState(const ATongSimVenueAgent* Venue) const;

	ATongSimVenueAgent* FindManagedVenue(FString VenueId);

	// Persistence key prefers VenueId, then VenueName.
	FString BuildVenueStatePersistenceKey(const ATongSimVenueAgent* Venue) const;
	FString BuildVenueStatePersistenceKey(const FVenueAgentSavedState& SavedState) const;

	void CaptureManagedVenueStateToCache(ATongSimVenueAgent* Venue);

	bool RestoreManagedVenueStateFromCache(ATongSimVenueAgent* Venue);

	// Auto-restore each persistence key only once to avoid rolling back state on query refreshes.
	bool TryAutoRestoreManagedVenueState(ATongSimVenueAgent* Venue);

	TMap<FString, FVenueAgentSavedState> CachedVenueSavedStates;
	TSet<FString> AutoRestoredVenuePersistenceKeys;
	bool bVenueStateCacheLoaded = false;

	void ApplyAreaLabelConfigToVenues();

};
