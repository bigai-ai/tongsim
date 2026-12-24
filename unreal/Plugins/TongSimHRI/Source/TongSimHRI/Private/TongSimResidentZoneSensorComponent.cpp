#include "TongSimResidentZoneSensorComponent.h"

#include "Kismet/GameplayStatics.h"
#include "TongSimResidentActorUtils.h"
#include "TongSimTimeManager.h"

UTongSimResidentZoneSensorComponent::UTongSimResidentZoneSensorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Initialize collision data directly to avoid virtual component calls during construction.
	BodyInstance.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BodyInstance.SetResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	BodyInstance.SetResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	SetGenerateOverlapEvents(true);
	InitBoxExtent(FVector(200.f, 200.f, 100.f));
	ShapeColor = FColor::White;
}

void UTongSimResidentZoneSensorComponent::BeginPlay()
{
	Super::BeginPlay();

	OnComponentBeginOverlap.AddDynamic(this, &UTongSimResidentZoneSensorComponent::HandleOverlapBegin);
	OnComponentEndOverlap.AddDynamic(this, &UTongSimResidentZoneSensorComponent::HandleOverlapEnd);

	TimeManagerCache = Cast<ATongSimTimeManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ATongSimTimeManager::StaticClass()));
	const float CurrentSimTime = TimeManagerCache ? TimeManagerCache->GetFloatSimTime() : 0.0f;
	bWasActiveLastFrame = IsZoneActiveAtTime(CurrentSimTime);
	UpdateDebugColor(bWasActiveLastFrame);
}

void UTongSimResidentZoneSensorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ResidentsInZone.Reset();
	Super::EndPlay(EndPlayReason);
}

void UTongSimResidentZoneSensorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	PruneInvalidResidents();

	const float CurrentSimTime = TimeManagerCache ? TimeManagerCache->GetFloatSimTime() : 0.0f;
	const bool bIsActive1 = IsZoneActiveAtTime(CurrentSimTime);
	if (bIsActive1 != bWasActiveLastFrame)
	{
		UpdateDebugColor(bIsActive1);
		bWasActiveLastFrame = bIsActive1;
	}
}

bool UTongSimResidentZoneSensorComponent::IsZoneActiveAtTime(float CurrentSimTime) const
{
	if (bAlwaysActive)
	{
		return true;
	}

	for (const FZoneTimeRange& Range : ActiveTimeRanges)
	{
		if (CurrentSimTime >= Range.StartTime && CurrentSimTime < Range.EndTime)
		{
			return true;
		}
	}

	return false;
}

TArray<AActor*> UTongSimResidentZoneSensorComponent::GetResidentsInZone() const
{
	TArray<AActor*> Result;
	for (const TWeakObjectPtr<AActor>& Resident : ResidentsInZone)
	{
		if (Resident.IsValid())
		{
			Result.Add(Resident.Get());
		}
	}
	return Result;
}

bool UTongSimResidentZoneSensorComponent::HasResident(AActor* Resident) const
{
	return ResidentsInZone.Contains(TWeakObjectPtr<AActor>(Resident));
}

void UTongSimResidentZoneSensorComponent::RefreshResidentsFromCurrentOverlaps()
{
	UpdateOverlaps();

	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors);

	for (AActor* OverlappingActor : OverlappingActors)
	{
		if (TongSimResidentActorUtils::IsSupportedResidentActor(OverlappingActor))
		{
			const TWeakObjectPtr<AActor> ResidentPtr(OverlappingActor);
			if (!ResidentsInZone.Contains(ResidentPtr))
			{
				ResidentsInZone.Add(ResidentPtr);
				OnResidentEnteredZone.Broadcast(OverlappingActor);
			}
		}
	}
}

void UTongSimResidentZoneSensorComponent::HandleOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (TongSimResidentActorUtils::IsSupportedResidentActor(OtherActor))
	{
		const TWeakObjectPtr<AActor> ResidentPtr(OtherActor);
		// Track each resident once to prevent duplicate overlap events from creating duplicate orders.
		if (!ResidentsInZone.Contains(ResidentPtr))
		{
			ResidentsInZone.Add(ResidentPtr);
			OnResidentEnteredZone.Broadcast(OtherActor);
		}
	}
}

void UTongSimResidentZoneSensorComponent::HandleOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (TongSimResidentActorUtils::IsSupportedResidentActor(OtherActor))
	{
		const bool bRemoved = ResidentsInZone.Remove(TWeakObjectPtr<AActor>(OtherActor)) > 0;
		if (bRemoved)
		{
			OnResidentExitedZone.Broadcast(OtherActor);
		}
	}
}

void UTongSimResidentZoneSensorComponent::PruneInvalidResidents()
{
	for (auto It = ResidentsInZone.CreateIterator(); It; ++It)
	{
		if (!It->IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

void UTongSimResidentZoneSensorComponent::UpdateDebugColor(bool bIsActive1)
{
	ShapeColor = bIsActive1 ? FColor(0, 255, 0, 100) : FColor(255, 0, 0, 100);
	MarkRenderStateDirty();
}
