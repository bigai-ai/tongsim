#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TongSimTimeStruct.h"
#include "TongSimVenueAgent.h"
#include "TongSimBlueprintFunctionLibrary.generated.h"

class ATongSimCrowdAgent;
class ATongSimTimeManager;
class ATongSimVenueManager;
class UTongSimAgentMovementComponent;
class UUserWidget;

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FTongSimNPCWidgetInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	bool bIsValid = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	int32 AgentId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString AgentName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	ETongSimRoleId Job = ETongSimRoleId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI", meta = (ClampMin = "1", ClampMax = "5"))
	int32 EducationLevel = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FResidentAbilityProfile AbilityProfile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FResidentMotivationProfile MotivationProfile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString MBTI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString LongTermGoal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	bool bHasHealth = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	float Health = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	float Energy = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	float Mood = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	float Wealth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	float Reputation = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString Action;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString Place;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString Think;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString Send;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TongSim|UI")
	FString Receive;
};

UCLASS()
class TONGSIMHRI_API UTongSimBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Add bounded scrolling to the two existing message areas before TakeWidget/AddToScreen. */
	static int32 PrepareNPCMessageTextControls(UUserWidget* Widget);

	/** Update the existing WBP_NPC message controls without modifying its layout. */
	UFUNCTION(BlueprintCallable, Category = "TongSim|UI")
	static bool ApplyNPCMessageTextToWidget(UUserWidget* Widget, const FString& SendText, const FString& ReceiveText);
	static bool ApplyNPCLongTermGoalToWidget(UUserWidget* Widget, const FString& Goal);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static ATongSimTimeManager* GetTongSimTimeManager(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static FSimDateTime GetTongSimCurrentSimTime(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static float GetTongSimTimeScale(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static bool SetTongSimTimeScale(const UObject* WorldContextObject, float NewTimeScale);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static FString GetTongSimCurrentSimTimeString(const UObject* WorldContextObject);

	// Current simulation hour as a float; 13.5 means 13:30:00.
	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static float GetTongSimCurrentHourFloat(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static int32 GetTongSimCurrentYear(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static int32 GetTongSimCurrentMonth(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static int32 GetTongSimCurrentDay(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static int32 GetTongSimCurrentHour(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static int32 GetTongSimCurrentMinute(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static int32 GetTongSimCurrentSecond(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Time", meta = (WorldContext = "WorldContextObject"))
	static ESimWeekDay GetTongSimCurrentWeekDay(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TongSim|Venue", meta = (WorldContext = "WorldContextObject"))
	static ATongSimVenueManager* GetTongSimVenueManager(const UObject* WorldContextObject);

	// Prefer VenueManager for resident venue lookup; scan directly if no manager exists.
	UFUNCTION(BlueprintPure, Category = "TongSim|Venue", meta = (WorldContext = "WorldContextObject"))
	static ATongSimVenueAgent* GetCurrentVenueForResident(const UObject* WorldContextObject, const AActor* Resident);

	UFUNCTION(BlueprintPure, Category = "TongSim|Venue|Interaction", meta = (WorldContext = "WorldContextObject"))
	static TArray<AActor*> GetCurrentVenueInteractionObjectsForResident(
		const UObject* WorldContextObject,
		const AActor* Resident,
		EVenueResidentActionType ActionType,
		bool bOnlyAvailable = false);

	UFUNCTION(BlueprintPure, Category = "TongSim|Venue|Interaction", meta = (WorldContext = "WorldContextObject"))
	static TArray<AActor*> GetAllCurrentVenueInteractionObjectsForResident(
		const UObject* WorldContextObject,
		const AActor* Resident,
		bool bOnlyAvailable = false);

	UFUNCTION(BlueprintPure, Category = "TongSim|UI")
	static FTongSimNPCWidgetInfo BuildNPCWidgetInfoFromCrowdAgent(const ATongSimCrowdAgent* CrowdAgent);

	UFUNCTION(BlueprintPure, Category = "TongSim|UI", meta = (WorldContext = "WorldContextObject"))
	static FTongSimNPCWidgetInfo GetCurrentObservedNPCWidgetInfo(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Movement")
	static void SetTongSimAgentMovementComponentEnabled(
		UTongSimAgentMovementComponent* InMovementComponent,
		bool bEnabled);
};
