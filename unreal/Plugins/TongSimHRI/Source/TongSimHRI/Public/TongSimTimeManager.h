#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TongSimTimeStruct.h"
#include "TongSimTimeManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSimTimeUpdated, const FSimDateTime&, NewTime);

UCLASS()
class TONGSIMHRI_API ATongSimTimeManager : public AActor
{
	GENERATED_BODY()

public:
	ATongSimTimeManager();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime",ReplicatedUsing=OnRep_SimTime)
	FSimDateTime CurrentSimTime;

	// Time scale: 1.0 is real time; 60 advances one simulation minute per wall-clock second.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime", meta=(ClampMin="0.0"))
	float TimeScale = 1.0f;

	// Advance simulation time in fixed wall-clock steps instead of frame DeltaSeconds.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
	bool bUseFixedRealTimeStep = true;

	// Wall-clock seconds accumulated before each simulation update.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime", meta=(ClampMin="0.001"))
	float FixedRealTimeStepSeconds = 0.01f;

	// Maximum fixed steps per frame to limit catch-up loops after a stall.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime", meta=(ClampMin="1", ClampMax="1000"))
	int32 MaxFixedStepsPerTick = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
	bool bTimePaused = true;// Paused by default; Python starts time advancement.

	// Initialize from system time in BeginPlay; disable to use a fixed start time.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
	bool bInitializeFromSystemTime = false;

	// Broadcast whenever simulation time changes, in integer-second increments.
	UPROPERTY(BlueprintAssignable, Category="SimTime")
	FOnSimTimeUpdated OnSimTimeUpdated;

	UFUNCTION(BlueprintCallable, Category="SimTime")
	void SetSimTime(const FSimDateTime& NewTime);

	UFUNCTION(BlueprintCallable, Category="SimTime")
	void SetSimTimeFull(int32 Year, int32 Month, int32 Day,
						int32 Hour, int32 Minute, int32 Second);

	UFUNCTION(BlueprintPure, Category="SimTime")
	FSimDateTime GetSimTime() const { return CurrentSimTime; }

	// Incremented by every SetSimTime/SetSimTimeFull call.
	uint64 GetManualTimeSetSerial() const { return ManualTimeSetSerial; }
	
	UFUNCTION(BlueprintPure, Category="SimTime")
	float GetFloatSimTime() const { return CurrentSimTime.Hour+CurrentSimTime.Minute/60.0f+CurrentSimTime.Second/3600.0f; }

	UFUNCTION(BlueprintCallable, Category="SimTime")
	void PauseTime() { bTimePaused = true; }

	UFUNCTION(BlueprintCallable, Category="SimTime")
	void ResumeTime() { bTimePaused = false; }

	UFUNCTION(BlueprintCallable, Category="SimTime")
	void SetTimeScale(float NewTimeScale);
	
	UFUNCTION(BlueprintPure, Category="SimTime")
	FSimDateTime GRPC_GetSimTime();

protected:
	UFUNCTION()
	void OnRep_SimTime();
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
private:
	// Accumulated wall-clock time for fixed stepping.
	double RealTimeAccumulator = 0.0;

	// Fractional simulation time waiting to be converted to integer seconds.
	double SimTimeAccumulator = 0.0;

	// Manual time revision distinguishes time jumps/restoration from natural advancement.
	uint64 ManualTimeSetSerial = 0;
};
