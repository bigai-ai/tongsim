#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"

// Protobuf
#include <tongsim_lite_protobuf/common.pb.h>
#include <tongsim_lite_protobuf/object.pb.h>
#include <tongsim_lite_protobuf/arena.pb.h>
#include <tongsim_lite_protobuf/hri.pb.h>
#include "HRIGrpcSubsystem.generated.h"

class ATongSimTimeManager;

namespace tongos
{
	class ResponseStatus;
}

UCLASS()
class TONGSIMPROTOHRI_API UHRIGrpcSubsystem: public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Tickable
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHRIGrpcSubsystem, STATGROUP_Tickables); }

	// World hook
	void HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);

	static tongos::ResponseStatus SpawnAgent(
		tongsim_lite::hri::AgentSpawnRequest& Request,
		tongsim_lite::hri::AgentSpawnResponse& Response);
	static tongos::ResponseStatus RequestHealthAid(
		tongsim_lite::hri::RequestHealthAidRequest& Request,
		tongsim_lite::hri::RequestHealthAidResponse& Response);

	/** delete agent */
	static tongos::ResponseStatus DeleteAgent(
		tongsim_lite::hri::DeleteAgentRequest& Request,
		tongsim_lite::hri::DeleteAgentResponse& Response);

	/** UpdateAgentGoal*/
	static tongos::ResponseStatus UpdateAgentGoal(
	tongsim_lite::hri::UpdateAgentGoalRequest& Request,
	tongsim_lite::hri::UpdateAgentGoalReponse& Response);
	static tongos::ResponseStatus UpdateAgentLongTermGoal(
		tongsim_lite::hri::UpdateAgentLongTermGoalRequest& Request,
		tongsim_lite::hri::UpdateAgentLongTermGoalResponse& Response);

	/** get sim time*/
	static tongos::ResponseStatus GetSimTime(
		tongsim_lite::hri::GetSimTimeRequest& Request,
		tongsim_lite::hri::GetSimTimeResponse& Response);

	/** set sim time*/
	static tongos::ResponseStatus SetSimTime(
		tongsim_lite::hri::SetSimTimeRequest& Request,
		tongsim_lite::hri::SetSimTimeResponse& Response);

	/** set sim time start or pause*/
	static tongos::ResponseStatus SetSimTimePause(
		tongsim_lite::hri::SetSimTimePauseRequest& Request,
		tongsim_lite::hri::SetSimTimePauseResponse& Response);

	/**get agent state*/
	static tongos::ResponseStatus GetAgentState(
		tongsim_lite::hri::GetAgentStateRequest& Request,
		tongsim_lite::hri::GetAgentStateResponse& Response);

	/**get all agent states*/
	static tongos::ResponseStatus GetAllAgentState(
		tongsim_lite::hri::GetAllAgentStateRequest& Request,
		tongsim_lite::hri::GetAllAgentStateResponse& Response);
	static tongos::ResponseStatus RestoreTownCheckpoint(
		tongsim_lite::hri::RestoreTownCheckpointRequest& Request,
		tongsim_lite::hri::RestoreTownCheckpointResponse& Response);

	/** trigger agent LLM text event */
	static tongos::ResponseStatus LLMSpeak(
		tongsim_lite::hri::LLMSpeakRequest& Request,
		tongsim_lite::hri::LLMSpeakResponse& Response);
	/** Display-only text and conversation snapshots for NPC observation panels. */
	static tongos::ResponseStatus UpdateNpcMessageDisplay(
		tongsim_lite::hri::UpdateNpcMessageDisplayRequest& Request,
		tongsim_lite::hri::UpdateNpcMessageDisplayResponse& Response);
	/** trigger agent LLM text event */
	static tongos::ResponseStatus LLMReject(
		tongsim_lite::hri::LLMRejectRequest& Request,
		tongsim_lite::hri::LLMRejectResponse& Response);
	/** trigger agent LLM text event */
	static tongos::ResponseStatus LLMAccept(
		tongsim_lite::hri::LLMAcceptRequest& Request,
		tongsim_lite::hri::LLMAcceptResponse& Response);
	/**stop agent move**/
	static tongos::ResponseStatus StopMove(
		tongsim_lite::hri::StopMoveRequest& Request,
		tongsim_lite::hri::StopMoveResponse& Response);

	/**stay_and_do_something**/
	static tongos::ResponseStatus StayAndDoSomething(
		tongsim_lite::hri::StayAndDoSomethingRequest& Request,
		tongsim_lite::hri::StayAndDoSomethingResponse& Response);
	static tongos::ResponseStatus LendMoneyToVRCharacter(
		tongsim_lite::hri::LendMoneyToVRCharacterRequest& Request,
		tongsim_lite::hri::LendMoneyToVRCharacterResponse& Response);
	/**stop stay**/
	/**request dialog**/
	/** speaker requests dialog with receiver **/
	static tongos::ResponseStatus DlgRequest(
		tongsim_lite::hri::DlgRequestRequest& Request,
		tongsim_lite::hri::DlgRequestResponse& Response);
	/** speaker rejects receiver dialog **/
	static tongos::ResponseStatus DlgReject(
		tongsim_lite::hri::DlgRejectRequest& Request,
		tongsim_lite::hri::DlgRejectResponse& Response);
	/** speaker accepts receiver dialog **/
	static tongos::ResponseStatus DlgAccept(
		tongsim_lite::hri::DlgAcceptRequest& Request,
		tongsim_lite::hri::DlgAcceptResponse& Response);
	/** speaker sends dialog message to receiver **/
	static tongos::ResponseStatus DlgMessage(
		tongsim_lite::hri::DlgMessageRequest& Request,
		tongsim_lite::hri::DlgMessageResponse& Response);
	/** speaker ends dialog with receiver **/
	static tongos::ResponseStatus DlgEnd(
		tongsim_lite::hri::DlgEndRequest& Request,
		tongsim_lite::hri::DlgEndResponse& Response);
	/**requset agent area snapshot**/
	static tongos::ResponseStatus GetAgentAreaSnapshot(
		tongsim_lite::hri::AgentAreaSnapshotRequest& Request,
		tongsim_lite::hri::AgentAreaSnapshotResponse& Response);

	/** update venue decision **/
	static tongos::ResponseStatus UpdateVenueDecision(
		tongsim_lite::hri::UpdateVenueDecisionRequest& Request,
		tongsim_lite::hri::UpdateVenueDecisionResponse& Response);
	static tongos::ResponseStatus StartVenuePromotion(
		tongsim_lite::hri::StartVenuePromotionRequest& Request,
		tongsim_lite::hri::StartVenuePromotionResponse& Response);
	static tongos::ResponseStatus SettleEconomicTransaction(
		tongsim_lite::hri::SettleEconomicTransactionRequest& Request,
		tongsim_lite::hri::SettleEconomicTransactionResponse& Response);
	static tongos::ResponseStatus ApplyVenueEconomyDecision(
		tongsim_lite::hri::ApplyVenueEconomyDecisionRequest& Request,
		tongsim_lite::hri::UpdateVenueDecisionResponse& Response);

	/** get venue decision prompt by venue id **/
	static tongos::ResponseStatus GetVenueDecisionPromptById(
		tongsim_lite::hri::GetVenueDecisionPromptByIdRequest& Request,
		tongsim_lite::hri::GetVenueDecisionPromptByIdResponse& Response);

private:
	static UHRIGrpcSubsystem* Instance;

	float AsyncGrpcDeadline = 60.f;

	static ATongSimTimeManager* CachedTimeManager;
};
