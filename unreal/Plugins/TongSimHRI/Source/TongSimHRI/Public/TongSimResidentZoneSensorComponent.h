#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "TongSimZoneTypes.h"
#include "TongSimResidentZoneSensorComponent.generated.h"

class ATongSimTimeManager;
class AActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTongSimResidentEnteredZone, AActor*, Resident);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTongSimResidentExitedZone, AActor*, Resident);

// Tracks resident entry, exit, and occupancy; external agents/subsystems handle business settlement.
UCLASS(ClassGroup=(TongSim), meta=(BlueprintSpawnableComponent))
class TONGSIMHRI_API UTongSimResidentZoneSensorComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	UTongSimResidentZoneSensorComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable, Category = "Zone")
	FOnTongSimResidentEnteredZone OnResidentEnteredZone;

	UPROPERTY(BlueprintAssignable, Category = "Zone")
	FOnTongSimResidentExitedZone OnResidentExitedZone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Config")
	bool bAlwaysActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Config", meta = (EditCondition = "!bAlwaysActive"))
	TArray<FZoneTimeRange> ActiveTimeRanges;

	UFUNCTION(BlueprintPure, Category = "Zone")
	bool IsZoneActiveAtTime(float CurrentSimTime) const;

	UFUNCTION(BlueprintPure, Category = "Zone")
	TArray<AActor*> GetResidentsInZone() const;

	UFUNCTION(BlueprintPure, Category = "Zone")
	bool HasResident(AActor* Resident) const;

	// Synchronize existing overlaps to include residents present before BeginOverlap could fire.
	UFUNCTION(BlueprintCallable, Category = "Zone")
	void RefreshResidentsFromCurrentOverlaps();

private:
	TSet<TWeakObjectPtr<AActor>> ResidentsInZone;

	UPROPERTY()
	ATongSimTimeManager* TimeManagerCache = nullptr;

	bool bWasActiveLastFrame = false;

	UFUNCTION()
	void HandleOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void PruneInvalidResidents();

	void UpdateDebugColor(bool bIsActive);
};
