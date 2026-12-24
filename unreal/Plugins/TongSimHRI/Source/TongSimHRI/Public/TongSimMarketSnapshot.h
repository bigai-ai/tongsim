#pragma once

#include "CoreMinimal.h"
#include "TongSimVenueTypes.h"

// Rates use CNY per simulation hour; prices and costs use CNY per sale unit.
struct FTongSimMarketProfile
{
	FString Product;
	float Price = 0;
	float UnitCost = 0;
	float ReferenceWage = 0;
	float TargetStock = 0;
	TMap<ETongSimRoleId, float> RoleWages;
};

struct FTongSimMarketSnapshot
{
	FString Id;
	TMap<EVenueServiceType, FTongSimMarketProfile> Venues;

	bool Load(const FString& Path, FString& Error);
};
