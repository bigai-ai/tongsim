#include "TongSimCrowdAIController.h"

#include "TongSimCrowdAgent.h"

void UTongSimCrowdFollowingComponent::GetCrowdAgentCollisions(float& CylinderRadius, float& CylinderHalfHeight) const
{
	Super::GetCrowdAgentCollisions(CylinderRadius, CylinderHalfHeight);

	const ATongSimCrowdAIController* Controller = Cast<ATongSimCrowdAIController>(GetOwner());
	const ATongSimCrowdAgent* Agent = Controller ? Cast<ATongSimCrowdAgent>(Controller->GetPawn()) : nullptr;
	if (Agent)
	{
		const float AgentRadiusCm = Agent->Radius * 100.0f;
		CylinderRadius = FMath::Max(CylinderRadius, AgentRadiusCm) + FMath::Max(0.0f, Agent->AIControllerAvoidanceMargin);
	}
}

ATongSimCrowdAIController::ATongSimCrowdAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UTongSimCrowdFollowingComponent>(TEXT("PathFollowingComponent")))
{
	if (UCrowdFollowingComponent* CrowdFollowing = Cast<UCrowdFollowingComponent>(GetPathFollowingComponent()))
	{
		CrowdFollowing->SetCrowdAvoidanceQuality(ECrowdAvoidanceQuality::Medium);
		CrowdFollowing->SetCrowdAvoidanceRangeMultiplier(1.5f);
		CrowdFollowing->SetCrowdCollisionQueryRange(600.0f);
		CrowdFollowing->SetCrowdAnticipateTurns(true);
		CrowdFollowing->SetCrowdObstacleAvoidance(true);
		// Separation tends to fight the velocity obstacle solution in a dense
		// head-on test and can create left/right oscillation.
		CrowdFollowing->SetCrowdSeparation(false);
		CrowdFollowing->SetCrowdSeparationWeight(0.15f);
		CrowdFollowing->SetCrowdRotateToVelocity(true);
	}
}
