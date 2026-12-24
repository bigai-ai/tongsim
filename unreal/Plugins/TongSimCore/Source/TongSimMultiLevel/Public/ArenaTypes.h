#pragma once
#include "CoreMinimal.h"
#include "ArenaTypes.generated.h"

// Actors inside an arena can implement this optional interface to customize soft resets.
UINTERFACE(BlueprintType)
class UArenaResettable : public UInterface
{
	GENERATED_BODY()
};
class IArenaResettable
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void OnArenaReset();
};

USTRUCT(BlueprintType)
struct FArenaDescriptor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FGuid Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FString AssetPath;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FTransform Anchor;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bIsLoaded = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bIsVisible = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 NumActors = 0;
};
