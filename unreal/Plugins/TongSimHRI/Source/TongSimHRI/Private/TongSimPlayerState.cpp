#include "TongSimPlayerState.h"
#include "Net/UnrealNetwork.h"

void ATongSimPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATongSimPlayerState, ClientMode);
}
