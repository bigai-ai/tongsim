#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "TaskItemBase.generated.h"

class UStaticMeshComponent;
class UStaticMesh;

/**
 * Reusable base actor for task objects such as toys, utensils, and rubbish.
 * Configure the mesh and task properties on a Blueprint child. The configured
 * category/semantic tags are mirrored into Actor.Tags for existing gRPC queries.
 */
UCLASS(Blueprintable)
class TONGSIMGAMEPLAY_API ATaskItemBase : public AActor
{
	GENERATED_BODY()

public:
	ATaskItemBase();

	UFUNCTION(BlueprintPure, Category="Task Item")
	UStaticMeshComponent* GetItemMeshComponent() const { return ItemMeshComponent; }

	/** Replace the placeholder-free item mesh and then apply its physics setup. */
	UFUNCTION(BlueprintCallable, Category="Task Item")
	bool SetItemStaticMesh(UStaticMesh* StaticMesh);

	UFUNCTION(BlueprintPure, Category="Task Item")
	FGameplayTag GetItemCategory() const { return ItemCategory; }

	UFUNCTION(BlueprintPure, Category="Task Item|Grasp")
	bool IsTaskGraspable() const { return bTaskGraspable; }

	UFUNCTION(BlueprintPure, Category="Task Item")
	const FGameplayTagContainer& GetTaskSemanticTags() const { return TaskSemanticTags; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Mesh is configured on a Blueprint child and shared as a normal UE asset. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Task Item", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> ItemMeshComponent;

	/** Stable category used by task definitions and task evaluators. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Identity")
	FGameplayTag ItemCategory;

	/** Extra semantics, mirrored to Actor.Tags for existing tag-based queries. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Identity")
	FGameplayTagContainer TaskSemanticTags;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Grasp")
	bool bTaskGraspable = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Grasp")
	FName GraspableActorTag = TEXT("Graspable");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Physics")
	FName CollisionProfileName = TEXT("PhysicsActor");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Physics")
	bool bSimulatePhysics = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Physics")
	bool bEnableGravity = true;

	/** Keep task props upright while still allowing them to translate and be grasped. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Physics")
	bool bLockRotation = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Physics", meta=(ClampMin="0.001", Units="kg"))
	float MassKg = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Physics", meta=(ClampMin="0.0"))
	float LinearDamping = 0.01f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Task Item|Physics", meta=(ClampMin="0.0"))
	float AngularDamping = 0.05f;

private:
	void ApplyItemConfiguration();
	void SyncConfiguredActorTags();

	/** Tags owned by this class so editor changes can replace stale configured tags. */
	TArray<FName> SyncedActorTags;
};
