#include "TongSimResidentActorUtils.h"

#include "TongSimVRCharacterAgent.h"

namespace TongSimResidentActorUtils
{
	namespace
	{
		ATongSimCrowdAgent* AsCrowdAgent(AActor* Actor)
		{
			return Cast<ATongSimCrowdAgent>(Actor);
		}

		const ATongSimCrowdAgent* AsCrowdAgent(const AActor* Actor)
		{
			return Cast<ATongSimCrowdAgent>(Actor);
		}

		ATongSimVRCharacterAgent* AsVRCharacterAgent(AActor* Actor)
		{
			return Cast<ATongSimVRCharacterAgent>(Actor);
		}

		const ATongSimVRCharacterAgent* AsVRCharacterAgent(const AActor* Actor)
		{
			return Cast<ATongSimVRCharacterAgent>(Actor);
		}
	}

	bool IsSupportedResidentActor(const AActor* Actor)
	{
		return AsCrowdAgent(Actor) != nullptr || AsVRCharacterAgent(Actor) != nullptr;
	}

	FResidentAgentState* GetResidentStateMutable(AActor* Actor)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return &CrowdAgent->States;
		}

		if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return &VRCharacterAgent->States;
		}

		return nullptr;
	}

	const FResidentAgentState* GetResidentState(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return &CrowdAgent->States;
		}

		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return &VRCharacterAgent->States;
		}

		return nullptr;
	}

	const FResidentAutoDecaySettings* GetResidentAutoDecaySettings(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return &CrowdAgent->AutoDecaySettings;
		}

		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return &VRCharacterAgent->AutoDecaySettings;
		}

		return nullptr;
	}

	const FResidentAbilityProfile* GetResidentAbilityProfile(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return &CrowdAgent->AbilityProfile;
		}
		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return &VRCharacterAgent->AbilityProfile;
		}
		return nullptr;
	}

	int32 GetResidentEducationLevel(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return CrowdAgent->EducationLevel;
		}
		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return VRCharacterAgent->EducationLevel;
		}
		return 0;
	}

	int32 GetResidentId(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return CrowdAgent->AgentId;
		}

		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return VRCharacterAgent->AgentId;
		}

		return -1;
	}

	int32 GetResidentType(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return CrowdAgent->Type;
		}

		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return VRCharacterAgent->Type;
		}

		return 0;
	}

	FString GetResidentName(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return CrowdAgent->Name.IsEmpty() ? CrowdAgent->GetName() : CrowdAgent->Name;
		}

		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return VRCharacterAgent->Name.IsEmpty() ? VRCharacterAgent->GetName() : VRCharacterAgent->Name;
		}

		return IsValid(Actor) ? Actor->GetName() : FString();
	}

	bool SetResidentActionState(AActor* Actor, EResidentActionState NewActionState)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->SetResidentActionState(NewActionState);
			return true;
		}

		if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->SetResidentActionState(NewActionState);
			return true;
		}

		return false;
	}

	EResidentActionState GetResidentActionState(const AActor* Actor)
	{
		if (const ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			return CrowdAgent->GetResidentActionState();
		}

		if (const ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			return VRCharacterAgent->GetResidentActionState();
		}

		return EResidentActionState::Idle;
	}

	void TriggerIsWorkEvent(AActor* Actor, AActor* InteractionObject)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerIsWorkEvent(InteractionObject);
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerIsWorkEvent(InteractionObject);
		}
	}

	void TriggerWorkEndEvent(AActor* Actor)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerWorkEndEvent();
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerWorkEndEvent();
		}
	}

	void TriggerIsConsumeEvent(AActor* Actor, AActor* InteractionObject)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerIsConsumeEvent(InteractionObject);
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerIsConsumeEvent(InteractionObject);
		}
	}

	void TriggerConsumeEndEvent(AActor* Actor)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerConsumeEndEvent();
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerConsumeEndEvent();
		}
	}

	void TriggerIsSitEvent(AActor* Actor, AActor* InteractionObject)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerIsSitEvent(InteractionObject);
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerIsSitEvent(InteractionObject);
		}
	}

	void TriggerSitEndEvent(AActor* Actor)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerSitEndEvent();
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerSitEndEvent();
		}
	}

	void TriggerSleepEvent(AActor* Actor, AActor* InteractionObject)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerSleepEvent(InteractionObject);
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerSleepEvent(InteractionObject);
		}
	}

	void TriggerSleepEndEvent(AActor* Actor)
	{
		if (ATongSimCrowdAgent* CrowdAgent = AsCrowdAgent(Actor))
		{
			CrowdAgent->TriggerSleepEndEvent();
		}
		else if (ATongSimVRCharacterAgent* VRCharacterAgent = AsVRCharacterAgent(Actor))
		{
			VRCharacterAgent->TriggerSleepEndEvent();
		}
	}
}
