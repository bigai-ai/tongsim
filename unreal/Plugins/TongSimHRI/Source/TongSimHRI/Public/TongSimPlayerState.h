#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "TongSimPlayerState.generated.h"

UENUM(BlueprintType)
enum class ETongSimPlayerClientType : uint8
{
	Robot = 0 UMETA(DisplayName = "Robot"),
	VR = 1 UMETA(DisplayName = "VR"),
	Unknown = 255 UMETA(DisplayName = "Unknown"),
};

UCLASS()
class TONGSIMHRI_API ATongSimPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	UPROPERTY(Replicated)
	ETongSimPlayerClientType ClientMode = ETongSimPlayerClientType::Robot;

	UFUNCTION(BlueprintCallable, Category = "TongSim|PlayerState")
	void SetClientMode(const ETongSimPlayerClientType InMode)
	{
		ClientMode = InMode;
	}

	UFUNCTION(BlueprintPure, Category = "TongSim|PlayerState")
	bool IsVRClient() const
	{
		return ClientMode == ETongSimPlayerClientType::VR;
	}

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
