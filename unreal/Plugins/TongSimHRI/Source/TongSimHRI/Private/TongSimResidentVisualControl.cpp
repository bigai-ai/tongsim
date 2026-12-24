#include "TongSimCrowdAgent.h"
#include "TongSimAgentMovementComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Controller.h"
#include "NavigationSystem.h"

FVector ATongSimCrowdAgent::GetVisualHeading() const
{
	return ResidentEyes->GetForwardVector().GetSafeNormal2D();
}

bool ATongSimCrowdAgent::CanUseVisualControl() const
{
	return HasAuthority() && !IsCareActionBlocked() && !bLyingForCare &&
		GetResidentActionState() == EResidentActionState::Idle && MovementComponent;
}

bool ATongSimCrowdAgent::SetVisualMoveInput(float Forward, float Right)
{
	if (!MovementComponent) return false;
	const FVector2D Axes(Forward, Right);
	if (Axes.IsNearlyZero())
	{
		if (MovementComponent->VisualMoveSeconds > 0.f)
		{
			MovementComponent->StopAgentImmediately();
			if (GetResidentActionState() == EResidentActionState::Moving)
				SetResidentActionState(EResidentActionState::Idle);
		}
		return true;
	}
	if (!CanUseVisualControl() && !(MovementComponent->VisualMoveSeconds > 0.f &&
		GetResidentActionState() == EResidentActionState::Moving && !IsCareActionBlocked())) return false;
	CancelSoftStop();
	MovementComponent->StopAgentImmediately();
	MovementComponent->VisualMoveAxes = Axes.GetClampedToMaxSize(1.0);
	MovementComponent->VisualMoveSeconds = 1.f;
	SetResidentActionState(EResidentActionState::Moving);
	return true;
}

void UTongSimAgentMovementComponent::MoveVisualStep(float Dt, ATongSimCrowdAgent& Resident)
{
	if (Resident.IsCareActionBlocked() || Resident.GetResidentActionState() != EResidentActionState::Moving)
	{
		Resident.SetVisualMoveInput(0, 0);
		return;
	}
	const FVector Start = UpdatedComponent->GetComponentLocation();
	const FVector Forward = Resident.GetVisualHeading();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
	const FVector Direction = (Forward * VisualMoveAxes.X + Right * VisualMoveAxes.Y).GetClampedToMaxSize(1.0);
	// Visual walking uses the resident's physical speed in cm/s, independent of the town clock.
	const float Speed = FMath::Clamp(Resident.MaxVel * 100.f, 0.f, 125.f);
	const FVector Delta = Direction * Speed * FMath::Min(Dt, VisualMoveSeconds);
	auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation From, To;
	FVector Wall;
	const FVector Extent(30, 30, 150);
	const double RadiusCm = FMath::Clamp(Resident.Radius * 100.f, 10.f, 40.f);
	const FVector Chest(0, 0, 55);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ResidentVisualMove), false, &Resident);
	Query.AddIgnoredActor(Resident.GetHeldVisualProp());
	FHitResult Hit;
	if (Nav && Nav->ProjectPointToNavigation(Start, From, Extent) &&
		Nav->ProjectPointToNavigation(Start + Delta, To, Extent) &&
		FVector::DistSquared2D(Start + Delta, To.Location) < 1.0 &&
		!Nav->NavigationRaycast(GetWorld(), From.Location, To.Location, Wall, nullptr, Resident.GetController()) &&
		!GetWorld()->SweepSingleByChannel(Hit, Start + Chest, Start + Chest + Delta, FQuat::Identity,
			ECC_Pawn, FCollisionShape::MakeSphere(RadiusCm), Query))
	{
		const FVector GroundDelta(Delta.X, Delta.Y, To.Location.Z - From.Location.Z);
		SafeMoveUpdatedComponent(GroundDelta, UpdatedComponent->GetComponentQuat(), true, Hit);
	}
	Velocity = Dt > SMALL_NUMBER ? (UpdatedComponent->GetComponentLocation() - Start) / Dt : FVector::ZeroVector;
	VisualMoveSeconds -= Dt;
	if (VisualMoveSeconds <= 0.f)
	{
		StopAgentImmediately();
		Resident.SetResidentActionState(EResidentActionState::Idle);
	}
}

bool ATongSimCrowdAgent::TurnVisualBody(float Degrees)
{
	if (!CanUseVisualControl()) return false;
	MovementComponent->StopAgentImmediately();
	const FRotator Heading(0, GetActorRotation().Yaw + Degrees, 0);
	SetActorRotation(Heading);
	if (GetController()) GetController()->SetControlRotation(Heading);
	return true;
}

bool ATongSimCrowdAgent::PitchVisualHead(float Degrees)
{
	if (!CanUseVisualControl()) return false;
	const float Pitch = FMath::Clamp(ResidentViewPitch + Degrees, -60.f, 60.f);
	ResidentEyes->AddLocalRotation(FRotator(Pitch - ResidentViewPitch, 0, 0));
	ResidentViewPitch = Pitch;
	return true;
}

bool ATongSimCrowdAgent::PickVisualProp(const FHitResult& Hit)
{
	AActor* Item = Hit.GetActor();
	auto* Root = IsValid(Item) ? Cast<UPrimitiveComponent>(Item->GetRootComponent()) : nullptr;
	if (!CanUseVisualControl() || HeldVisualProp.IsValid() || !Root || Root->Mobility != EComponentMobility::Movable ||
		!Item->ActorHasTag(TEXT("Graspable")) || Item->GetAttachParentActor() || Item->IsA<APawn>() ||
		FVector::DistSquared(ResidentEyes->GetComponentLocation(), Hit.ImpactPoint) > FMath::Square(150.0)) return false;
	const bool bSimulated = Root->IsSimulatingPhysics();
	const auto Collision = Root->GetCollisionEnabled();
	Root->SetSimulatePhysics(false);
	USceneComponent* Grip = RootComp;
	FName Socket = NAME_None;
	for (const FName Hand : {FName(TEXT("RightHandSocket")), FName(TEXT("hand_r")), FName(TEXT("Bip001 R Hand"))})
	{
		if (SkeletalMeshComp->DoesSocketExist(Hand))
		{
			Grip = SkeletalMeshComp;
			Socket = Hand;
			break;
		}
	}
	if (!Item->AttachToComponent(Grip, FAttachmentTransformRules::KeepWorldTransform, Socket))
	{
		Root->SetSimulatePhysics(bSimulated);
		return false;
	}
	Root->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Socket.IsNone())
	{
		const FVector Eyes = ResidentEyes->GetComponentLocation();
		const FVector Forward = GetVisualHeading();
		Item->SetActorLocation(Eyes + Forward * 28 + FVector::CrossProduct(FVector::UpVector, Forward) * 20 - FVector(0, 0, 42));
	}
	else Item->SetActorRelativeLocation(FVector::ZeroVector);
	HeldVisualProp = Item;
	bHeldPropSimulated = bSimulated;
	HeldPropCollision = Collision;
	return true;
}

bool ATongSimCrowdAgent::PlaceVisualProp(const FHitResult& Hit)
{
	AActor* Item = HeldVisualProp.Get();
	if (!CanUseVisualControl() || !Item || !Item->IsAttachedTo(this) || !IsValid(Hit.GetActor()) ||
		Hit.GetActor()->IsA<APawn>() || Hit.ImpactNormal.Z < 0.5 ||
		FVector::DistSquared(ResidentEyes->GetComponentLocation(), Hit.ImpactPoint) > FMath::Square(150.0)) return false;
	const FBox Box = Item->GetComponentsBoundingBox(true);
	const double BottomOffset = Item->GetActorLocation().Z - Box.Min.Z;
	Item->SetActorLocation(Hit.ImpactPoint + FVector(0, 0, BottomOffset + 1));
	ReleaseVisualProp();
	return true;
}

void ATongSimCrowdAgent::ReleaseVisualProp()
{
	if (AActor* Item = HeldVisualProp.Get(); Item && Item->IsAttachedTo(this))
	{
		Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		if (auto* Root = Cast<UPrimitiveComponent>(Item->GetRootComponent()))
		{
			Root->SetCollisionEnabled(HeldPropCollision);
			Root->SetSimulatePhysics(bHeldPropSimulated);
		}
	}
	HeldVisualProp.Reset();
}

void ATongSimCrowdAgent::ResetVisualControl()
{
	SetVisualMoveInput(0, 0);
	ResidentEyes->AddLocalRotation(FRotator(-ResidentViewPitch, 0, 0));
	ResidentViewPitch = 0.f;
	ReleaseVisualProp();
}
