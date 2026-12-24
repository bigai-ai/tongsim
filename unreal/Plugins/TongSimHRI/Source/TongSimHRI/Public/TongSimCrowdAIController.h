#pragma once

#include "AIController.h"
#include "Navigation/CrowdFollowingComponent.h"
#include "TongSimCrowdAIController.generated.h"

UCLASS()
class UTongSimCrowdFollowingComponent : public UCrowdFollowingComponent
{
	GENERATED_BODY()

public:
	virtual void GetCrowdAgentCollisions(float& CylinderRadius, float& CylinderHalfHeight) const override;
};

UCLASS()
class TONGSIMHRI_API ATongSimCrowdAIController : public AAIController
{
	GENERATED_BODY()

public:
	ATongSimCrowdAIController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
