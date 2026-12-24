#include "Task/TaskItemBase.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodyInstance.h"

ATaskItemBase::ATaskItemBase()
{
	PrimaryActorTick.bCanEverTick = false;

	ItemMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	SetRootComponent(ItemMeshComponent);
	// Moving task props should keep their physics collision without rebuilding NavMesh.
	ItemMeshComponent->SetCanEverAffectNavigation(false);
	ItemMeshComponent->SetMobility(EComponentMobility::Movable);
	ItemMeshComponent->SetRelativeScale3D(FVector::OneVector);
	ItemMeshComponent->SetCollisionProfileName(CollisionProfileName);
	ItemMeshComponent->SetSimulatePhysics(bSimulatePhysics);
	ItemMeshComponent->SetEnableGravity(bEnableGravity);
}

bool ATaskItemBase::SetItemStaticMesh(UStaticMesh* StaticMesh)
{
	if (!ItemMeshComponent || !IsValid(StaticMesh))
	{
		return false;
	}

	// SetStaticMesh rebuilds the geometry as needed. Physics settings belong to
	// the explicit physics API, not to mesh replacement.
	ItemMeshComponent->SetStaticMesh(StaticMesh);
	return true;
}

void ATaskItemBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyItemConfiguration();
}

void ATaskItemBase::BeginPlay()
{
	Super::BeginPlay();
	ApplyItemConfiguration();
}

void ATaskItemBase::ApplyItemConfiguration()
{
	if (!ItemMeshComponent)
	{
		return;
	}

	// Reapply for Blueprint children and after SetItemStaticMesh replaces the mesh.
	ItemMeshComponent->SetCanEverAffectNavigation(false);
	ItemMeshComponent->SetMobility(EComponentMobility::Movable);
	if (!CollisionProfileName.IsNone())
	{
		ItemMeshComponent->SetCollisionProfileName(CollisionProfileName);
	}
	ItemMeshComponent->SetSimulatePhysics(bSimulatePhysics);
	ItemMeshComponent->SetEnableGravity(bEnableGravity);
	ItemMeshComponent->SetLinearDamping(LinearDamping);
	ItemMeshComponent->SetAngularDamping(AngularDamping);
	FBodyInstance& BodyInstance = ItemMeshComponent->BodyInstance;
	BodyInstance.bLockRotation = false;
	BodyInstance.bLockXRotation = bLockRotation;
	BodyInstance.bLockYRotation = bLockRotation;
	BodyInstance.bLockZRotation = bLockRotation;
	BodyInstance.SetDOFLock(EDOFMode::SixDOF);
	if (MassKg > 0.0f)
	{
		ItemMeshComponent->SetMassOverrideInKg(NAME_None, MassKg, true);
	}

	SyncConfiguredActorTags();
}

void ATaskItemBase::SyncConfiguredActorTags()
{
	for (const FName& OldTag : SyncedActorTags)
	{
		Tags.Remove(OldTag);
	}
	SyncedActorTags.Reset();

	const auto AddConfiguredTag = [this](const FName Tag)
	{
		if (!Tag.IsNone())
		{
			Tags.AddUnique(Tag);
			SyncedActorTags.AddUnique(Tag);
		}
	};

	if (bTaskGraspable)
	{
		AddConfiguredTag(GraspableActorTag);
	}
	if (ItemCategory.IsValid())
	{
		AddConfiguredTag(FName(*ItemCategory.ToString()));
	}
	for (const FGameplayTag& SemanticTag : TaskSemanticTags.GetGameplayTagArray())
	{
		if (SemanticTag.IsValid())
		{
			AddConfiguredTag(FName(*SemanticTag.ToString()));
		}
	}
}
