#include "TongSimTimeManager.h"
#include "Misc/DateTime.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TongSimEconomySubsystem.h"

namespace
{
	void NotifyEconomySubsystem(UWorld* World, const FSimDateTime& SimTime)
	{
		if (!World)
		{
			return;
		}

		if (UTongSimEconomySubsystem* EconomySubsystem = World->GetSubsystem<UTongSimEconomySubsystem>())
		{
			EconomySubsystem->HandleSimTimeUpdated(SimTime);
		}
	}
}

ATongSimTimeManager::ATongSimTimeManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	CurrentSimTime.Year   = 2026;
	CurrentSimTime.Month  = 1;
	CurrentSimTime.Day    = 1;
	CurrentSimTime.Hour   = 7;
	CurrentSimTime.Minute = 0;
	CurrentSimTime.Second = 0;
	
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.0f);
	SetMinNetUpdateFrequency(1.0f);
}

void ATongSimTimeManager::BeginPlay()
{
	Super::BeginPlay();
	SetReplicateMovement(false);
	// Only the server initializes and advances simulation time.
	if (HasAuthority())
	{
		if (bInitializeFromSystemTime)
		{
			FDateTime Now = FDateTime::Now();

			CurrentSimTime.Year   = Now.GetYear();
			CurrentSimTime.Month  = Now.GetMonth();
			CurrentSimTime.Day    = Now.GetDay();
			CurrentSimTime.Hour   = Now.GetHour();
			CurrentSimTime.Minute = Now.GetMinute();
			CurrentSimTime.Second = Now.GetSecond();
        
			CurrentSimTime.Normalize();
		}
		OnSimTimeUpdated.Broadcast(CurrentSimTime);
		NotifyEconomySubsystem(GetWorld(), CurrentSimTime);
	}
	{
		// Clients broadcast time changes from OnRep.
	}
}

void ATongSimTimeManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	if (!HasAuthority()) return;

	if (bTimePaused || TimeScale <= 0.f)
	{
		return;
	}

	const double EffectiveRealStep = bUseFixedRealTimeStep
		? static_cast<double>(FMath::Max(FixedRealTimeStepSeconds, KINDA_SMALL_NUMBER))
		: static_cast<double>(DeltaSeconds);
	if (EffectiveRealStep <= 0.0)
	{
		return;
	}

	RealTimeAccumulator += static_cast<double>(DeltaSeconds);
	const int32 MaxStepsThisTick = bUseFixedRealTimeStep
		? FMath::Max(1, MaxFixedStepsPerTick)
		: 1;

	bool bChanged = false;
	int32 StepCount = 0;
	while (RealTimeAccumulator >= EffectiveRealStep && StepCount < MaxStepsThisTick)
	{
		RealTimeAccumulator -= EffectiveRealStep;
		SimTimeAccumulator += EffectiveRealStep * static_cast<double>(TimeScale);
		++StepCount;

		// Advance integer seconds to avoid normalizing on every fractional update.
		while (SimTimeAccumulator >= 1.0)
		{
			CurrentSimTime.AddSeconds(1);
			SimTimeAccumulator -= 1.0;
			OnSimTimeUpdated.Broadcast(CurrentSimTime);
			NotifyEconomySubsystem(GetWorld(), CurrentSimTime);
			bChanged = true;
		}
	}

	// Cap the remaining accumulator after too many steps to avoid a long catch-up stall.
	if (bUseFixedRealTimeStep && RealTimeAccumulator > EffectiveRealStep * static_cast<double>(MaxStepsThisTick))
	{
		RealTimeAccumulator = EffectiveRealStep * static_cast<double>(MaxStepsThisTick);
	}

	if (bChanged)
	{
		ForceNetUpdate();
	}
}

void ATongSimTimeManager::OnRep_SimTime()
{
	//Accumulator = 0.0; //??
	OnSimTimeUpdated.Broadcast(CurrentSimTime);
	NotifyEconomySubsystem(GetWorld(), CurrentSimTime);
}

void ATongSimTimeManager::SetSimTime(const FSimDateTime& NewTime)
{
	CurrentSimTime = NewTime;
	CurrentSimTime.Normalize();
	RealTimeAccumulator = 0.0;
	SimTimeAccumulator = 0.0;
	++ManualTimeSetSerial;
	OnSimTimeUpdated.Broadcast(CurrentSimTime);
	NotifyEconomySubsystem(GetWorld(), CurrentSimTime);
}

void ATongSimTimeManager::SetSimTimeFull(int32 Year, int32 Month, int32 Day,
                                         int32 Hour, int32 Minute, int32 Second)
{
	CurrentSimTime.Year   = Year;
	CurrentSimTime.Month  = Month;
	CurrentSimTime.Day    = Day;
	CurrentSimTime.Hour   = Hour;
	CurrentSimTime.Minute = Minute;
	CurrentSimTime.Second = Second;
	CurrentSimTime.Normalize();
	RealTimeAccumulator = 0.0;
	SimTimeAccumulator = 0.0;
	++ManualTimeSetSerial;
	OnSimTimeUpdated.Broadcast(CurrentSimTime);
	NotifyEconomySubsystem(GetWorld(), CurrentSimTime);
}

void ATongSimTimeManager::SetTimeScale(float NewTimeScale)
{
	TimeScale = FMath::Max(NewTimeScale, 0.0f);
}

FSimDateTime ATongSimTimeManager::GRPC_GetSimTime()
{
	return CurrentSimTime;
}

void ATongSimTimeManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATongSimTimeManager, CurrentSimTime);
}
