#include "TSWidgetBase.h"

TSharedPtr<FSlateUser> UTSWidgetBase::GetOwnerSlateUser() const
{
	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSlateUser() : nullptr;
}
