#include "TongSimCrowdAgent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TimerManager.h"
#include "TongSimCrowdManager.h"
#include "TongSimResidentZoneSensorComponent.h"
#include "TongSimTimeManager.h"
#include "TongSimVenueAgent.h"

namespace
{
	constexpr float CollapseSeconds = 1.25f;
	constexpr float StandUpSeconds = 1.8f;
	constexpr float SurfaceClearance = 1.0f;
}

void ATongSimCrowdAgent::RestoreCareState(const FResidentCareState& Saved)
{
	HealthCare = Saved;
	HealthCare.bEnabled = CarePolicy.bEnabled;
	// Animation callbacks and bed actor references do not survive a world restart.
	HealthCare.bGettingUp = false;
	if (HealthCare.bEnabled && HealthCare.Phase != EResidentCarePhase::Active)
	{
		SetCarePosture(true);
	}
}

bool ATongSimCrowdAgent::IsCareActionBlocked() const
{
	return CarePolicy.bEnabled && (States.Health.CurrentValue <= 0.0f ||
		HealthCare.Phase != EResidentCarePhase::Active || HealthCare.bGettingUp || HealthCare.AssistingUntil != 0);
}

void ATongSimCrowdAgent::InterruptForCare()
{
	auto* Manager = Cast<ATongSimCrowdManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ATongSimCrowdManager::StaticClass()));
	if (Manager && Manager->FindManagedAgentById(AgentId) == this)
	{
		if (auto* Venue = Manager->FindCurrentVenueForAgent(this))
		{
			Venue->ResidentChooseWait(this);
		}
		Manager->GRPC_StopMove(AgentId);
	}
	else
	{
		StopAIControllerMove();
		SetResidentActionState(EResidentActionState::Idle);
	}
}

void ATongSimCrowdAgent::AdvanceHealthCare(int64 Now)
{
	if (!CarePolicy.bEnabled || !HasAuthority()) return;
	if (HealthCare.AssistingUntil && Now >= HealthCare.AssistingUntil)
	{
		HealthCare.AssistingUntil = 0;
	}
	if (HealthCare.Phase == EResidentCarePhase::Active && States.Health.CurrentValue <= 0.0f)
	{
		const int32 NextEpisode = HealthCare.Episode + 1;
		HealthCare = FResidentCareState();
		HealthCare.bEnabled = true;
		HealthCare.Episode = NextEpisode;
		HealthCare.Phase = EResidentCarePhase::AwaitingAid;
		HealthCare.OnsetAt = Now;
		HealthCare.OnsetLocation = GetActorLocation();
		InterruptForCare();
		SetCarePosture(true);
	}
	if (HealthCare.Phase == EResidentCarePhase::AwaitingAid &&
		Now >= HealthCare.OnsetAt + CarePolicy.PatrolDelay)
	{
		AdmitForCare(HealthCare.OnsetAt + CarePolicy.PatrolDelay, nullptr);
	}
	if (HealthCare.Phase == EResidentCarePhase::InCare)
	{
		const int64 Elapsed = FMath::Max<int64>(0, Now - HealthCare.AdmittedAt);
		const float Progress = FMath::Min(1.0, static_cast<double>(Elapsed) / CarePolicy.TreatmentDuration);
		States.Health.CurrentValue = Progress * CarePolicy.DischargeHealth;
		if (Elapsed >= CarePolicy.TreatmentDuration)
		{
			HealthCare.Phase = EResidentCarePhase::Active;
			HealthCare.RecoveredAt = HealthCare.AdmittedAt + CarePolicy.TreatmentDuration;
			SetCarePosture(false);
		}
	}
}

bool ATongSimCrowdAgent::ReceiveHealthAid(ATongSimCrowdAgent* Helper, int32 Episode, bool bAccompany)
{
	if (!HasAuthority() || !CarePolicy.bEnabled || !CarePolicy.bResidentAidEnabled || !IsValid(Helper) || Helper == this ||
		!Helper->CarePolicy.bEnabled || HealthCare.Episode != Episode || Episode <= 0 || !TimeManagerCache.IsValid())
	{
		return false;
	}
	// A retried call gets the existing receipt without reserving the helper again.
	if (HealthCare.AdmittedAt && HealthCare.HelperId == Helper->AgentId) return true;
	const int64 Now = ToSimTimestampSeconds(TimeManagerCache->GetSimTime());
	AdvanceHealthCare(Now);
	if (HealthCare.Phase != EResidentCarePhase::AwaitingAid || Helper->IsCareActionBlocked() ||
		FVector::DistSquared(Helper->GetActorLocation(), GetActorLocation()) > FMath::Square(CarePolicy.WitnessRadius))
	{
		return false;
	}
	Helper->HealthCare.AssistingUntil = Now + (bAccompany
		? FMath::Max(CarePolicy.TreatmentDuration, CarePolicy.AidDuration) : CarePolicy.AidDuration);
	Helper->InterruptForCare();
	AdmitForCare(Now, Helper, bAccompany);
	return true;
}

void ATongSimCrowdAgent::AdmitForCare(int64 Now, ATongSimCrowdAgent* Helper, bool bAccompany)
{
	HealthCare.HelperId = Helper ? Helper->AgentId : INDEX_NONE;
	HealthCare.bAccompanied = bAccompany;
	HealthCare.AdmittedAt = Now;
	HealthCare.Phase = EResidentCarePhase::InCare;
	HealthCare.CareSite = TEXT("mobile_clinic");
	ATongSimVenueAgent* Hospital = nullptr;
	double Nearest = TNumericLimits<double>::Max();
	for (TActorIterator<ATongSimVenueAgent> It(GetWorld()); It; ++It)
	{
		if (It->ServiceType != EVenueServiceType::Hospital || !It->ServiceZone) continue;
		const double Distance = FVector::DistSquared(GetActorLocation(), It->ServiceZone->GetComponentLocation());
		if (Distance < Nearest || (Distance == Nearest && Hospital && It->GetVenueIdentifier() < Hospital->GetVenueIdentifier()))
		{
			Nearest = Distance;
			Hospital = *It;
		}
	}
	if (Hospital && Hospital->AdmitEmergencyPatient(this, bAccompany ? Helper : nullptr))
	{
		HealthCare.CareSite = Hospital->GetVenueIdentifier();
		ForceNetUpdate();
	}
}

void ATongSimCrowdAgent::TransportForCare_Implementation(FVector Destination)
{
	SetActorLocation(Destination, false, nullptr, ETeleportType::TeleportPhysics);
	if (HasAuthority() && bLyingForCare && !CarePose.bOnBed)
	{
		CarePose.Surface = FindCareFloor();
		ForceNetUpdate();
	}
}

FVector ATongSimCrowdAgent::FindCareFloor() const
{
	const FVector Location = GetActorLocation();
	const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(GetRootComponent());
	const double Clearance = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.0;
	const FVector Feet = Location - FVector(0, 0, Clearance);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ResidentCareFloor), true, this);
	Query.AddIgnoredActor(OccupiedCareBed.Get());
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Feet + FVector(0, 0, 35), Feet - FVector(0, 0, 300),
		FCollisionObjectQueryParams(ECC_WorldStatic), Query) && Hit.ImpactNormal.Z > 0.5)
	{
		return Hit.ImpactPoint;
	}
	return Feet;
}

void ATongSimCrowdAgent::RestOnCareBed(AActor* Bed, const FVector& Mattress, const FVector& HeadDirection)
{
	if (!HasAuthority() || !CarePose.bLying || !IsValid(Bed)) return;
	OccupiedCareBed = Bed;
	const FResidentCarePose Previous = CarePose;
	CarePose.bOnBed = true;
	CarePose.Surface = Mattress;
	CarePose.HeadYaw = HeadDirection.Rotation().Yaw;
	OnRep_CarePosture(Previous);
	ForceNetUpdate();
}

void ATongSimCrowdAgent::SetCarePosture(bool bLying)
{
	if (CarePose.bLying == bLying) return;
	const FResidentCarePose Previous = CarePose;
	CarePose.bLying = bLying;
	CarePose.bOnBed = false;
	CarePose.Surface = FindCareFloor();
	OnRep_CarePosture(Previous);
	ForceNetUpdate();
}

bool ATongSimCrowdAgent::CanPlayCareClip(const UAnimSequence* Clip) const
{
	const USkeletalMesh* Mesh = SkeletalMeshComp ? SkeletalMeshComp->GetSkeletalMeshAsset() : nullptr;
	return Clip && Mesh && Mesh->GetSkeleton() && Mesh->GetSkeleton() == Clip->GetSkeleton() && Clip->GetPlayLength() > 0.f;
}

void ATongSimCrowdAgent::OnRep_CarePosture(const FResidentCarePose& Previous)
{
	bLyingForCare = CarePose.bLying;
	if (Previous.bLying == CarePose.bLying && Previous.bOnBed == CarePose.bOnBed) return;

	HealthCare.bGettingUp = !bLyingForCare;
	const bool bAnimateMesh = GetNetMode() != NM_DedicatedServer && SkeletalMeshComp;
	if (bAnimateMesh && bLyingForCare && !bCareMeshActive)
	{
		PreCareAnimClass = SkeletalMeshComp->GetAnimClass();
		UprightCareMeshTransform = SkeletalMeshComp->GetRelativeTransform();
		bCareMeshActive = true;
	}
	GetWorldTimerManager().ClearTimer(CareAnimationTimer);
	if (CarePose.bOnBed)
	{
		FinishCareAnimation();
		return;
	}
	CareWakeBedPose = !bLyingForCare ? Previous : FResidentCarePose();
	UAnimSequence* Clip = bLyingForCare ? LieDownAnimation.Get() : GetUpAnimation.Get();
	const float Duration = bLyingForCare ? CollapseSeconds : StandUpSeconds;
	bUseCareMeshTilt = !CanPlayCareClip(Clip);
	CareTransitionSeconds = bUseCareMeshTilt ? Duration : FMath::Min(Clip->GetPlayLength(), Duration);
	if (bAnimateMesh && !bUseCareMeshTilt)
	{
		SkeletalMeshComp->PlayAnimation(Clip, false);
		if (UAnimSingleNodeInstance* Instance = SkeletalMeshComp->GetSingleNodeInstance())
		{
			const float Rate = Clip->GetPlayLength() / CareTransitionSeconds;
			const bool bReverse = bLyingForCare && Clip == GetUpAnimation;
			Instance->PlayAnim(false, bReverse ? -Rate : Rate, bReverse ? Clip->GetPlayLength() : 0.f);
		}
		SkeletalMeshComp->RefreshBoneTransforms();
	}
	GetWorldTimerManager().SetTimer(CareAnimationTimer, this, &ATongSimCrowdAgent::FinishCareAnimation,
		CareTransitionSeconds, false);
	UpdateCareMeshPlacement();
}

void ATongSimCrowdAgent::FinishCareAnimation()
{
	CareTransitionSeconds = 0.f;
	HealthCare.bGettingUp = false;
	if (!bLyingForCare) OccupiedCareBed.Reset();
	if (!bCareMeshActive || !SkeletalMeshComp) return;
	if (bLyingForCare)
	{
		bUseCareMeshTilt = !CanPlayCareClip(LyingAnimation);
		if (!bUseCareMeshTilt)
		{
			SkeletalMeshComp->PlayAnimation(LyingAnimation, true);
			if (UAnimSingleNodeInstance* Instance = SkeletalMeshComp->GetSingleNodeInstance())
			{
				Instance->PlayAnim(true, 1.f, 0.f);
			}
			SkeletalMeshComp->RefreshBoneTransforms();
		}
		UpdateCareMeshPlacement();
	}
	else
	{
		SkeletalMeshComp->SetRelativeTransform(UprightCareMeshTransform);
		SkeletalMeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		if (PreCareAnimClass) SkeletalMeshComp->SetAnimInstanceClass(PreCareAnimClass);
		bCareMeshActive = false;
	}
}

void ATongSimCrowdAgent::UpdateCareMeshPlacement()
{
	if (!bCareMeshActive || !SkeletalMeshComp->GetSkeletalMeshAsset()) return;
	const USceneComponent* Parent = SkeletalMeshComp->GetAttachParent();
	FTransform MeshWorld = Parent ? UprightCareMeshTransform * Parent->GetComponentTransform() : UprightCareMeshTransform;
	const float Elapsed = GetWorldTimerManager().GetTimerElapsed(CareAnimationTimer);
	const float Alpha = CareTransitionSeconds > 0.f && Elapsed >= 0.f
		? FMath::SmoothStep(0.f, CareTransitionSeconds, Elapsed) : 1.f;
	if (bUseCareMeshTilt)
	{
		const float Tilt = (bLyingForCare ? Alpha : 1.f - Alpha) * -HALF_PI;
		MeshWorld.SetRotation(MeshWorld.GetRotation() * FQuat(FVector::RightVector, Tilt));
	}

	const FResidentCarePose& BedPose = CarePose.bOnBed ? CarePose : CareWakeBedPose;
	const float BedWeight = CarePose.bOnBed ? 1.f : (CareWakeBedPose.bOnBed ? 1.f - Alpha : 0.f);
	if (BedWeight > 0.f)
	{
		const int32 Head = SkeletalMeshComp->GetBoneIndex(TEXT("head"));
		const int32 Pelvis = SkeletalMeshComp->GetBoneIndex(TEXT("pelvis"));
		const FVector AlongBody = Head != INDEX_NONE && Pelvis != INDEX_NONE
			? SkeletalMeshComp->GetBoneTransform(Head, MeshWorld).GetLocation() -
			  SkeletalMeshComp->GetBoneTransform(Pelvis, MeshWorld).GetLocation()
			: -MeshWorld.GetUnitAxis(EAxis::X);
		if (AlongBody.SizeSquared2D() > UE_SMALL_NUMBER)
		{
			const double YawCorrection = FMath::FindDeltaAngleDegrees(AlongBody.Rotation().Yaw, BedPose.HeadYaw) * BedWeight;
			MeshWorld.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(YawCorrection)) * MeshWorld.GetRotation());
		}
	}

	// Match the animated body's collision bounds to the actual support surface.
	FBox Bounds(ForceInit);
	if (const UPhysicsAsset* Physics = SkeletalMeshComp->GetPhysicsAsset())
	{
		Bounds = Physics->CalcAABB(SkeletalMeshComp, MeshWorld);
	}
	if (!Bounds.IsValid)
	{
		Bounds = SkeletalMeshComp->GetSkeletalMeshAsset()->GetBounds().GetBox().TransformBy(MeshWorld);
	}
	const FVector BedShift = (BedPose.Surface - Bounds.GetCenter()) * BedWeight;
	const double FloorZ = FMath::Lerp(CarePose.Surface.Z, BedPose.Surface.Z, BedWeight);
	const float GroundWeight = bLyingForCare ? 1.f : 1.f - FMath::SmoothStep(0.8f, 1.f, Alpha);
	MeshWorld.AddToTranslation(FVector(BedShift.X, BedShift.Y, (FloorZ + SurfaceClearance - Bounds.Min.Z) * GroundWeight));
	SkeletalMeshComp->SetWorldLocationAndRotation(MeshWorld.GetLocation(), MeshWorld.GetRotation());
}
