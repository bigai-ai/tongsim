#pragma once

#include "CoreMinimal.h"
#include "TongSimZoneTypes.generated.h"

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FZoneTimeRange
{
	GENERATED_BODY()

	// Activation start hour; 8.0 means 08:00.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StartTime = 0.0f;

	// Activation end hour; 18.0 means 18:00.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EndTime = 24.0f;
};
