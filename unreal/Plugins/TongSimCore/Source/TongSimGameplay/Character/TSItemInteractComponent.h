#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"

#include "TSItemInteractComponent.generated.h"

class UAnimMontage;
class UAnimInstance;
class ACharacter;
class USkeletalMeshComponent;

UENUM(BlueprintType)
enum class ETSHand : uint8
{
	Right UMETA(DisplayName = "Right"),
	Left  UMETA(DisplayName = "Left"),
};

UENUM(BlueprintType)
enum class ETSItemInteractState : uint8
{
	Empty UMETA(DisplayName = "Empty"),
	PickingUp UMETA(DisplayName = "PickingUp"),
	Holding UMETA(DisplayName = "Holding"),
};

USTRUCT(BlueprintType)
struct FTSItemInteractAnimEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ETSHand Hand = ETSHand::Right;

	// Absolute horizontal angle range covered by this montage, in degrees.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float YawMinDeg = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float YawMaxDeg = 0.f;

	// Height range covered by this montage relative to the character, in cm.
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float HeightMinCm = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float HeightMaxCm = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> Montage = nullptr;
};

UCLASS(BlueprintType)
class TONGSIMGAMEPLAY_API UTSItemInteractAnimDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TongSim|Interact")
	TArray<FTSItemInteractAnimEntry> Entries;
};

USTRUCT(BlueprintType)
struct FTSItemInteractResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	bool bSuccess = false;

	UPROPERTY(BlueprintReadOnly)
	FString Message;
};

UCLASS(meta = (BlueprintSpawnableComponent))
class TONGSIMGAMEPLAY_API UTSItemInteractComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTSItemInteractComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void BeginPlay() override;

	// The caller supplies the target explicitly; UE does not search for the nearest actor.
	UFUNCTION(BlueprintCallable, Category = "TongSim|Interact")
	bool StartPickUpTargetActor(AActor* TargetActor, const FVector& TargetWorldLocationHint, ETSHand PreferredHand, FString& OutError);

	// Stops the montage; retrieve the final result through ConsumeLastResult.
	UFUNCTION(BlueprintCallable, Category = "TongSim|Interact")
	void CancelCurrentAction(const FString& Reason);

	// AnimNotify attaches the target to the hand at the montage keyframe.
	UFUNCTION(BlueprintCallable, Category = "TongSim|Interact")
	void OnGrabAttachNotify();

	// Consumes the one-shot result; returns false if no result is available.
	UFUNCTION(BlueprintCallable, Category = "TongSim|Interact")
	bool ConsumeLastResult(FTSItemInteractResult& OutResult);

	UFUNCTION(BlueprintPure, Category = "TongSim|Interact")
	bool IsBusy() const { return State == ETSItemInteractState::PickingUp; }

	UFUNCTION(BlueprintPure, Category = "TongSim|Interact")
	ETSItemInteractState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "TongSim|Interact")
	AActor* GetHeldActor(ETSHand Hand) const;

	// Current grab target in world space, readable by the animation Blueprint.
	UPROPERTY(BlueprintReadOnly, VisibleInstanceOnly, Category = "TongSim|Interact")
	FVector CurrentHandTargetWorld = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, VisibleInstanceOnly, Category = "TongSim|Interact")
	ETSHand ActiveHand = ETSHand::Right;

	UPROPERTY(BlueprintReadOnly, VisibleInstanceOnly, Category = "TongSim|Interact")
	ETSItemInteractState State = ETSItemInteractState::Empty;
protected:
	UPROPERTY(EditAnywhere, Category = "TongSim|Interact|Animation")
	TObjectPtr<UTSItemInteractAnimDataAsset> PickUpAnimConfig;

	// Prefer this socket on the target actor; otherwise use the requested position.
	UPROPERTY(EditAnywhere, Category = "TongSim|Interact|Target")
	FName TargetSocketName = NAME_None;

	UPROPERTY(EditAnywhere, Category = "TongSim|Interact|Attach")
	FName RightHandSocketName = FName(TEXT("hand_r"));

	UPROPERTY(EditAnywhere, Category = "TongSim|Interact|Attach")
	FName LeftHandSocketName = FName(TEXT("hand_l"));

private:

	TWeakObjectPtr<AActor> PendingTargetActor;
	TWeakObjectPtr<AActor> HeldActorRight;
	TWeakObjectPtr<AActor> HeldActorLeft;

	TWeakObjectPtr<UAnimMontage> ActiveMontage;
	FString CancelReason;
	bool bAttachDone = false;

	bool bHasResult = false;
	FTSItemInteractResult LastResult;

	ACharacter* GetOwnerCharacter() const;
	USkeletalMeshComponent* GetOwnerMesh() const;
	UAnimInstance* GetOwnerAnimInstance() const;

	FVector ResolveHandTargetWorld(AActor* TargetActor, const FVector& FallbackWorldLocation) const;
	const FTSItemInteractAnimEntry* SelectPickUpAnim(ETSHand Hand, const FVector& TargetWorldLocation, FString& OutError) const;

	void OnPickUpMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void SetResult(bool bSuccess, const FString& Message);
	FName GetHandSocketName(ETSHand Hand) const;
};
