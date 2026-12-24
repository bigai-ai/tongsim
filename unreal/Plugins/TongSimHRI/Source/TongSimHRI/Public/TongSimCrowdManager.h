#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TongSimCrowdAgent.h"
#include "TongSimEconomySubsystem.h"
#include "TongSimVenueAgent.h"
#include "TongSimCrowdManager.generated.h"

class ATongSimTimeManager;

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FCrowdCurrentVenueSnapshotResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FString Message;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	int32 AgentId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FString VenueId = "";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FString VenueName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FVenueAgentGrpcSnapshot Snapshot;
};

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FCrowdCurrentVenueActionResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FString Message;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	int32 AgentId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FString VenueId = "";

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FString VenueName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FVenueInteractionResult InteractionResult;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FVenueAgentGrpcSnapshot UpdatedSnapshot;
};

UCLASS()
class TONGSIMHRI_API ATongSimCrowdManager : public AActor
{
	GENERATED_BODY()

protected:
	// Init Class
	ATongSimCrowdManager();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|Crowd|Control",
		meta = (DisplayName = "Enable Crowd Manager"))
	bool bManagerEnabled = true;

	UPROPERTY(EditAnywhere, Category = "TongSim|Crowd|Spawning", meta = (DisplayName = "Agent Class To Spawn"))
	TSubclassOf<ATongSimCrowdAgent> AgentClassToSpawn; //=ATongSimCrowdAgent::StaticClass();
	UPROPERTY(VisibleAnywhere, Category = "TongSim|Crowd|Runtime", meta = (DisplayName = "Spawned Agent Instances"))
	TArray<ATongSimCrowdAgent*> SpawnedAgents;

	// Override all CrowdAgents' decay settings from this manager.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|Crowd|Agent Decay")
	bool bOverrideCrowdAgentDecaySettings = false;

	// When overrides are enabled, these defaults apply to both spawned and discovered CrowdAgents.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|Crowd|Agent Decay", meta = (EditCondition = "bOverrideCrowdAgentDecaySettings"))
	FResidentAutoDecaySettings CrowdAgentDecaySettings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|Crowd|Agent Movement")
	bool bOverrideCrowdAgentZAxisAdaptation = true;

	// When overrides are enabled, this ground-adaptation setting applies to spawned and discovered CrowdAgents.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|Crowd|Agent Movement", meta = (EditCondition = "bOverrideCrowdAgentZAxisAdaptation"))
	bool bCrowdAgentZAxisAdaptationEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<int32, ATongSimCrowdAgent*> ManagedAgents;

	UPROPERTY()
	ATongSimTimeManager* CachedTimeManager;

private:
	void DiscoverAndRegisterAgents();
	bool bStarted = false;

	bool SpawnOneOnGameThread(const FTongSimAgentSpawnParams& Params);
	bool DeleteCrowdAgentOnGameThread(int32 AgentID);
	void ApplyCrowdManagerDecaySettingsToAgent(ATongSimCrowdAgent* Agent) const;
	void ApplyCrowdManagerZAxisAdaptationSettingsToAgent(ATongSimCrowdAgent* Agent) const;

public:
	/** Starts the placed or newly spawned manager on the server. */
	static void StartForWorld(UWorld* World);

	void StartSimulation();

	bool GRPC_SpawnOneCrowdAgent(const FTongSimAgentSpawnParams& Params);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Crowd|Runtime")
	bool GRPC_DeleteCrowdAgent(int32 AgentID);

	TArray<FCrowdAgentState> GRPC_GetManagedAgentStates();
	TArray<FCrowdAgentState> GRPC_GetManagedAgentStates(int32 AgentId);
	TArray<FCrowdAgentState> GRPC_GetManagedAgentStates(const TArray<int32>& AgentIds);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Crowd|Agent Decay")
	int32 ApplyCrowdManagerDecaySettingsToManagedAgents();

	UFUNCTION(BlueprintCallable, Category = "TongSim|Crowd|Agent Movement")
	int32 ApplyCrowdManagerZAxisAdaptationSettingsToManagedAgents();

	bool GRPC_UpdateAgentGoalOnline(int32 AgentID, FVector NewGoalLocation, FString reason_brief);

	bool GRPC_StopMove(int32 AgentID);

	// Requires a stopped agent inside a Venue service area.
	// MaxBulletinMessages is ignored; retained for existing blueprint pins.
	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	FCrowdCurrentVenueSnapshotResult
	GRPC_GetCurrentVenueSnapshotForAgent(int32 AgentID, int32 MaxBulletinMessages = 10);

	// MaxBulletinMessages is ignored; retained to preserve blueprint pins and positional callers.
	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	FCrowdCurrentVenueActionResult GRPC_ExecuteCurrentVenueActionForAgent(
		int32 AgentID,
		EVenueResidentActionType ActionType,
		float TauSimSeconds = 0.0f,
		float Quantity = 1.0f,
		int32 MaxBulletinMessages = 10, FString reason_brief="",
		ETongSimRoleId Job = ETongSimRoleId::None, FString ExpectedVenueId = "", float MaxUnitPrice = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	bool GRPC_LLMSpeak(int32 AgentID, const FString& InText, FString reason_brief);
	bool GRPC_LLMReject(int32 AgentID, const FString& InText, FString reason_brief);
	bool GRPC_LLMAccept(int32 AgentID, const FString& InText, FString reason_brief);
	bool GRPC_dlg_request(int32 AID, int32 BID, const FString& InText, FString reason_brief);
	bool GRPC_dlg_reject(int32 BID, int32 CID, const FString& InText, FString reason_brief);
	bool GRPC_dlg_accept(int32 BID, int32 AID, const FString& InText, FString reason_brief);
	bool GRPC_dlg_end(int32 AID, int32 BID, const FString& InText, FString reason_brief);
	bool GRPC_dlg_message(int32 AID, int32 BID, const FString& InText, FString reason_brief);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Economy")
	FCrowdMoneyTransferResult GRPC_LendMoneyToVRCharacter(int32 CrowdAgentId, int32 VRCharacterAgentId, float Amount);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Economy")
	FCrowdMoneyTransferResult GRPC_RepayMoneyToCrowdAgent(int32 VRCharacterAgentId, int32 CrowdAgentId, float Amount);

	// Find a valid resident in the managed registry by AgentID.
	ATongSimCrowdAgent* FindManagedAgentById(int32 AgentID) const;

	// If venue service areas overlap, return the venue nearest to the resident.
	ATongSimVenueAgent* FindCurrentVenueForAgent(const ATongSimCrowdAgent* Agent) const;

private:
};
