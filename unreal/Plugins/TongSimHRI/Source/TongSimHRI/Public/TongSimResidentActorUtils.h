#pragma once

#include "CoreMinimal.h"
#include "TongSimCrowdAgent.h"

namespace TongSimResidentActorUtils
{
	bool IsSupportedResidentActor(const AActor* Actor);

	FResidentAgentState* GetResidentStateMutable(AActor* Actor);
	const FResidentAgentState* GetResidentState(const AActor* Actor);

	const FResidentAutoDecaySettings* GetResidentAutoDecaySettings(const AActor* Actor);
	const FResidentAbilityProfile* GetResidentAbilityProfile(const AActor* Actor);
	int32 GetResidentEducationLevel(const AActor* Actor);

	int32 GetResidentId(const AActor* Actor);
	int32 GetResidentType(const AActor* Actor);
	FString GetResidentName(const AActor* Actor);

	bool SetResidentActionState(AActor* Actor, EResidentActionState NewActionState);
	EResidentActionState GetResidentActionState(const AActor* Actor);

	void TriggerIsWorkEvent(AActor* Actor, AActor* InteractionObject);
	void TriggerWorkEndEvent(AActor* Actor);
	void TriggerIsConsumeEvent(AActor* Actor, AActor* InteractionObject);
	void TriggerConsumeEndEvent(AActor* Actor);
	void TriggerIsSitEvent(AActor* Actor, AActor* InteractionObject);
	void TriggerSitEndEvent(AActor* Actor);
	void TriggerSleepEvent(AActor* Actor, AActor* InteractionObject);
	void TriggerSleepEndEvent(AActor* Actor);
}
