#include "TongSimVRCharacterAgent.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "TongSimEconomySubsystem.h"
#include "TongSimTimeManager.h"
#include "UObject/UnrealType.h"

static FVector ConvertHandedness1(const FVector& InLocation)
{
	return FVector(InLocation.X, -InLocation.Y, InLocation.Z);
}

static FVector VectorUEToROS1(const FVector& Input)
{
	return 0.01f * ConvertHandedness1(Input);
}

ATongSimVRCharacterAgent::ATongSimVRCharacterAgent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<USkeletalMeshComponentBudgeted>(ACharacter::MeshComponentName))
{
	bReplicates = true;

	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	AbilityProfile.PhysicalAbility = 2;
	AbilityProfile.CognitiveAbility = 2;
	AbilityProfile.SocialAbility = 3;
	AbilityProfile.ServiceAbility = 3;
	AbilityProfile.ProfessionalAbility = 2;
	AbilityProfile.Creativity = 1;
	AbilityProfile.Skill = ETongSimSkillId::Sales;

	SkeletalMeshComp = Cast<USkeletalMeshComponentBudgeted>(GetMesh());
	if (IsValid(SkeletalMeshComp))
	{
		SkeletalMeshComp->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
		SkeletalMeshComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		SkeletalMeshComp->SetGenerateOverlapEvents(true);
		SkeletalMeshComp->SetForcedLOD(0);
		SkeletalMeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		SkeletalMeshComp->bEnableUpdateRateOptimizations = false;
		SkeletalMeshComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		SkeletalMeshComp->SetRelativeLocation(FVector(0.0f, 0.0f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	}

	if (bAutoApplyDecayDefaultsFromType)
	{
		ApplyDefaultAutoDecaySettingsForCurrentType();
	}

	SyncMovementSpeedLimit();
}

UPawnMovementComponent* ATongSimVRCharacterAgent::GetMovementComponent() const
{
	return Super::GetMovementComponent();
}

void ATongSimVRCharacterAgent::BecomeViewTarget(APlayerController* PC)
{
	Super::BecomeViewTarget(PC);
}

void ATongSimVRCharacterAgent::BeginPlay()
{
	Super::BeginPlay();

	SkeletalMeshComp = Cast<USkeletalMeshComponentBudgeted>(GetMesh());

	ApplyInitData();
	PreviousOrientation = GetActorQuat();

	if (UTongSimEconomySubsystem* EconomySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr)
	{
		EconomySubsystem->RegisterResident(this);
	}

	TryBindSimTimeManager();
	SyncMovementSpeedLimit();
}

void ATongSimVRCharacterAgent::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	SkeletalMeshComp = Cast<USkeletalMeshComponentBudgeted>(GetMesh());

	if (bAutoApplyDecayDefaultsFromType)
	{
		ApplyDefaultAutoDecaySettingsForCurrentType();
	}

	SyncMovementSpeedLimit();
}

void ATongSimVRCharacterAgent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindSimTimeManager();

	if (UTongSimEconomySubsystem* EconomySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr)
	{
		EconomySubsystem->UnregisterResident(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ATongSimVRCharacterAgent::EndViewTarget(APlayerController* PC)
{
	Super::EndViewTarget(PC);
}

void ATongSimVRCharacterAgent::RequestVenueSnapshot(ATongSimVenueAgent* Venue, int32 MaxBulletinMessages)
{
	if (!IsValid(Venue))
	{
		ApplyVenueSnapshotResponse(nullptr, FVenueAgentGrpcSnapshot());
		return;
	}

	if (GetNetMode() == NM_Standalone || HasAuthority())
	{
		ApplyVenueSnapshotResponse(Venue, Venue->GetVenueSnapshot(this));
		return;
	}

	ServerRequestVenueSnapshot(Venue, 0);
}

void ATongSimVRCharacterAgent::RequestVenueConsume(ATongSimVenueAgent* Venue, float Quantity, float TauSimSeconds)
{
	if (GetNetMode() == NM_Standalone || HasAuthority())
	{
		ApplyVenueInteractionResponse(
			Venue,
			EVenueResidentActionType::Consume,
			ExecuteVenueInteractionAction(Venue, EVenueResidentActionType::Consume, Quantity, TauSimSeconds));
		return;
	}

	ServerRequestVenueInteraction(Venue, EVenueResidentActionType::Consume, Quantity, TauSimSeconds);
}

void ATongSimVRCharacterAgent::RequestVenueWork(ATongSimVenueAgent* Venue, float TauSimSeconds)
{
	UE_LOG(
		LogTemp,
		Display,
		TEXT("RequestVenueWork local call. Actor=%s NetMode=%d HasAuthority=%d IsLocallyControlled=%d Venue=%s TauSimSeconds=%.3f"),
		*GetName(),
		static_cast<int32>(GetNetMode()),
		HasAuthority() ? 1 : 0,
		IsLocallyControlled() ? 1 : 0,
		IsValid(Venue) ? *Venue->GetName() : TEXT("nullptr"),
		TauSimSeconds);

	if (GetNetMode() == NM_Standalone || HasAuthority())
	{
		ApplyVenueInteractionResponse(
			Venue,
			EVenueResidentActionType::Work,
			ExecuteVenueInteractionAction(Venue, EVenueResidentActionType::Work, 0.0f, TauSimSeconds));
		return;
	}

	ServerRequestVenueInteraction(Venue, EVenueResidentActionType::Work, 0.0f, TauSimSeconds);
}

void ATongSimVRCharacterAgent::RequestVenueRest(ATongSimVenueAgent* Venue, float TauSimSeconds)
{
	if (GetNetMode() == NM_Standalone || HasAuthority())
	{
		ApplyVenueInteractionResponse(
			Venue,
			EVenueResidentActionType::Rest,
			ExecuteVenueInteractionAction(Venue, EVenueResidentActionType::Rest, 0.0f, TauSimSeconds));
		return;
	}

	ServerRequestVenueInteraction(Venue, EVenueResidentActionType::Rest, 0.0f, TauSimSeconds);
}

void ATongSimVRCharacterAgent::RequestVenueWait(ATongSimVenueAgent* Venue, float TauSimSeconds)
{
	if (GetNetMode() == NM_Standalone || HasAuthority())
	{
		ApplyVenueInteractionResponse(
			Venue,
			EVenueResidentActionType::Idle,
			ExecuteVenueInteractionAction(Venue, EVenueResidentActionType::Idle, 0.0f, TauSimSeconds));
		return;
	}

	ServerRequestVenueInteraction(Venue, EVenueResidentActionType::Idle, 0.0f, TauSimSeconds);
}

void ATongSimVRCharacterAgent::TriggerWorkEndEvent()
{
	BroadcastWorkEndEventLocally();

	if (HasAuthority() && GetNetMode() != NM_Standalone && !IsLocallyControlled())
	{
		ClientNotifyWorkEndEvent();
	}
}

void ATongSimVRCharacterAgent::TriggerConsumeEndEvent()
{
	BroadcastConsumeEndEventLocally();

	if (HasAuthority() && GetNetMode() != NM_Standalone && !IsLocallyControlled())
	{
		ClientNotifyConsumeEndEvent();
	}
}

void ATongSimVRCharacterAgent::TriggerSitEndEvent()
{
	BroadcastSitEndEventLocally();

	if (HasAuthority() && GetNetMode() != NM_Standalone && !IsLocallyControlled())
	{
		ClientNotifySitEndEvent();
	}
}

void ATongSimVRCharacterAgent::TriggerSleepEndEvent()
{
	BroadcastSleepEndEventLocally();

	if (HasAuthority() && GetNetMode() != NM_Standalone && !IsLocallyControlled())
	{
		ClientNotifySleepEndEvent();
	}
}

void ATongSimVRCharacterAgent::SetResidentActionState(EResidentActionState NewActionState)
{
	if (NewActionState == EResidentActionState::Idle && States.CurrentActionState != EResidentActionState::Idle)
	{
		CancelSoftStop();
		if (UCharacterMovementComponent* CharacterMovementComp = GetCharacterMovement())
		{
			CharacterMovementComp->StopMovementImmediately();
		}
		TargetPositionCache = GetActorLocation();
		TargetOrientationCache = GetActorQuat();
		TargetLinearVelocityCache = FVector::ZeroVector;
		TargetAngularVelocityCache = FVector::ZeroVector;
	}

	States.SetActionState(NewActionState);
}

EResidentActionState ATongSimVRCharacterAgent::GetResidentActionState() const
{
	return States.CurrentActionState;
}

int32 ATongSimVRCharacterAgent::GetResidentActionStateCode() const
{
	switch (States.CurrentActionState)
	{
	case EResidentActionState::Idle:
		return 0;
	case EResidentActionState::Moving:
		return 1;
	case EResidentActionState::Consume:
		return 2;
	case EResidentActionState::Work:
		return 3;
	case EResidentActionState::Rest:
		return 4;
	default:
		return 0;
	}
}

void ATongSimVRCharacterAgent::SyncMovementSpeedLimit()
{
	if (UCharacterMovementComponent* CharacterMovementComp = GetCharacterMovement())
	{
		const float CurrentTimeScale = TimeManagerCache.IsValid()
			? FMath::Max(TimeManagerCache->TimeScale, 0.0f)
			: 1.0f;
		const float NewMaxSpeed =
			FMath::Max(0.0f, MaxVel) * FMath::Max(0.0f, MaxLinearSpeedScaleCoefficient) * CurrentTimeScale;
		CharacterMovementComp->MaxWalkSpeed = NewMaxSpeed;
		CharacterMovementComp->MaxFlySpeed = NewMaxSpeed;
	}
}

void ATongSimVRCharacterAgent::ApplyAutomaticNeedDecay(float DeltaSimHours)
{
	States.ApplyDelta(AutoDecaySettings.BuildDelta(DeltaSimHours, States.CurrentActionState));
}

void ATongSimVRCharacterAgent::HandleSimTimeUpdated(const FSimDateTime& NewTime)
{
	static constexpr int64 AutoDecayIntervalSimSeconds = 60;

	if (GetNetMode() == NM_Client)
	{
		return;
	}

	const int64 CurrentTimestampSeconds = ToSimTimestampSeconds(NewTime);
	SyncMovementSpeedLimit();
	if (TimeManagerCache.IsValid())
	{
		const uint64 CurrentManualTimeSetSerial = TimeManagerCache->GetManualTimeSetSerial();
		if (CurrentManualTimeSetSerial != LastObservedManualTimeSetSerial)
		{
			LastObservedManualTimeSetSerial = CurrentManualTimeSetSerial;
			LastDecaySimTimestampSeconds = CurrentTimestampSeconds;
			return;
		}
	}

	if (LastDecaySimTimestampSeconds < 0 || CurrentTimestampSeconds <= LastDecaySimTimestampSeconds)
	{
		LastDecaySimTimestampSeconds = CurrentTimestampSeconds;
		return;
	}

	const int64 DeltaSimSeconds = CurrentTimestampSeconds - LastDecaySimTimestampSeconds;
	if (DeltaSimSeconds < AutoDecayIntervalSimSeconds)
	{
		return;
	}

	ApplyAutomaticNeedDecay(static_cast<float>(DeltaSimSeconds) / 3600.0f);
	LastDecaySimTimestampSeconds = CurrentTimestampSeconds;
}

void ATongSimVRCharacterAgent::ApplyDefaultAutoDecaySettingsForCurrentType()
{
	FResidentAutoDecaySettings NewSettings;
	NewSettings.bEnableAutomaticDecay = true;

	switch (static_cast<ECharacterType>(Type))
	{
	case ECharacterType::Worker:
		NewSettings.BaseEnergyDecayPerSimHour = 2.0f;
		NewSettings.BaseMoodDecayPerSimHour = 1.0f;
		NewSettings.MovingExtraEnergyDecayPerSimHour = 1.5f;
		NewSettings.MovingExtraMoodDecayPerSimHour = 0.2f;
		NewSettings.BaseWealthDecayPerSimHour = 5.0f;
		break;
	case ECharacterType::Child:
		NewSettings.BaseEnergyDecayPerSimHour = 2.5f;
		NewSettings.BaseMoodDecayPerSimHour = 0.8f;
		NewSettings.MovingExtraEnergyDecayPerSimHour = 1.8f;
		NewSettings.MovingExtraMoodDecayPerSimHour = 0.1f;
		NewSettings.BaseWealthDecayPerSimHour = 1.0f;
		break;
	case ECharacterType::Elderly:
		NewSettings.BaseEnergyDecayPerSimHour = 2.2f;
		NewSettings.BaseMoodDecayPerSimHour = 0.9f;
		NewSettings.MovingExtraEnergyDecayPerSimHour = 2.0f;
		NewSettings.MovingExtraMoodDecayPerSimHour = 0.3f;
		NewSettings.BaseWealthDecayPerSimHour = 3.0f;
		break;
	case ECharacterType::NPC:
	default:
		NewSettings.BaseEnergyDecayPerSimHour = 1.5f;
		NewSettings.BaseMoodDecayPerSimHour = 0.5f;
		NewSettings.MovingExtraEnergyDecayPerSimHour = 1.0f;
		NewSettings.MovingExtraMoodDecayPerSimHour = 0.1f;
		NewSettings.BaseWealthDecayPerSimHour = 2.0f;
		break;
	}

	AutoDecaySettings = NewSettings;
}

#if WITH_EDITOR
void ATongSimVRCharacterAgent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.Property
		? PropertyChangedEvent.Property->GetFName()
		: NAME_None;
	if ((PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVRCharacterAgent, Type) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVRCharacterAgent, bAutoApplyDecayDefaultsFromType)) &&
		bAutoApplyDecayDefaultsFromType)
	{
		ApplyDefaultAutoDecaySettingsForCurrentType();
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVRCharacterAgent, MaxVel) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimVRCharacterAgent, MaxLinearSpeedScaleCoefficient))
	{
		SyncMovementSpeedLimit();
	}
}
#endif

void ATongSimVRCharacterAgent::UpdateState(const FVector& NewPosition, const FQuat& NewOrientation,
                                     const FVector& NewLinearVelocity, const FVector& NewAngularVelocity)
{
	if (bMovementStopped)
	{
		return;
	}

	TargetPositionCache = NewPosition;
	TargetOrientationCache = NewOrientation;
	TargetLinearVelocityCache = NewLinearVelocity;
	TargetAngularVelocityCache = NewAngularVelocity;

	if (bMovementStopping)
	{
		const float StopScale = GetMovementSpeedScale();
		const FVector CurrentPosition = GetActorLocation();
		const FQuat CurrentOrientation = GetActorQuat();
		FQuat SmoothedOrientation = FQuat::Slerp(CurrentOrientation, NewOrientation, StopScale);
		SmoothedOrientation.Normalize();
		const FVector SmoothedPosition = FMath::Lerp(CurrentPosition, NewPosition, StopScale);
		SetActorLocationAndRotation(SmoothedPosition, SmoothedOrientation, false, nullptr, ETeleportType::TeleportPhysics);
			if (UCharacterMovementComponent* CharacterMovementComp = GetCharacterMovement())
			{
				CharacterMovementComp->Velocity = NewLinearVelocity * StopScale;
			}
		return;
	}

	SetActorLocationAndRotation(NewPosition, NewOrientation, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* CharacterMovementComp = GetCharacterMovement())
	{
		CharacterMovementComp->Velocity = NewLinearVelocity;
	}
}

void ATongSimVRCharacterAgent::BeginSoftStop(float InDuration)
{
	if (InDuration > 0.0f)
	{
		SoftStopDuration = InDuration;
	}

	bMovementStopping = true;
	bMovementStopped = false;
	SoftStopElapsed = 0.0f;
	PreviousSoftStopScale = 1.0f;
}

void ATongSimVRCharacterAgent::CancelSoftStop()
{
	bMovementStopping = false;
	bMovementStopped = false;
	SoftStopElapsed = 0.0f;
	PreviousSoftStopScale = 1.0f;
}

float ATongSimVRCharacterAgent::GetMovementSpeedScale() const
{
	if (bMovementStopped)
	{
		return 0.0f;
	}

	if (!bMovementStopping)
	{
		return 1.0f;
	}

	return FMath::Clamp(1.0f - (SoftStopElapsed / FMath::Max(SoftStopDuration, KINDA_SMALL_NUMBER)), 0.0f, 1.0f);
}

bool ATongSimVRCharacterAgent::IsMovementFrozen() const
{
	return bMovementStopped;
}

FCrowdMoneyTransferResult ATongSimVRCharacterAgent::RepayMoneyToCrowdAgent(
	ATongSimCrowdAgent* CrowdAgent,
	float Amount)
{
	FCrowdMoneyTransferResult Result;
	Result.VRCharacterAgentId = AgentId;
	Result.CrowdAgentId = IsValid(CrowdAgent) ? CrowdAgent->AgentId : -1;
	Result.TransferredAmount = FMath::Max(0.0f, Amount);
	Result.VRCharacterAgentWealth = States.Wealth.CurrentValue;

	if (Amount <= 0.0f)
	{
		Result.Message = TEXT("The transfer amount must be greater than 0.");
		return Result;
	}

	if (!IsValid(CrowdAgent))
	{
		Result.Message = TEXT("CrowdAgent does not exist or is invalid.");
		return Result;
	}

	Result.CrowdAgentWealth = CrowdAgent->States.Wealth.CurrentValue;

	if (static_cast<AActor*>(CrowdAgent) == static_cast<AActor*>(this))
	{
		Result.Message = TEXT("The borrower and recipient cannot be the same Agent.");
		return Result;
	}

	UTongSimEconomySubsystem* EconomySubsystem = GetWorld()
		? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>()
		: nullptr;
	if (!EconomySubsystem)
	{
		Result.Message = TEXT("The economy subsystem is unavailable.");
		return Result;
	}

	if (States.Wealth.CurrentValue + KINDA_SMALL_NUMBER < Amount)
	{
		Result.Message = FString::Printf(
			TEXT("VRCharacterAgent %d has %.1f in wealth, which is insufficient to repay %.1f."),
			AgentId,
			States.Wealth.CurrentValue,
			Amount);
		return Result;
	}

	FEconomyResidentTransfer Transfer;
	Transfer.FromResident = this;
	Transfer.ToResident = CrowdAgent;
	Transfer.Amount = Amount;
	Transfer.TransactionType = TEXT("VRCharacterRepayToCrowd");
	Transfer.Note = FString::Printf(
		TEXT("VRCharacterAgent %d repay to CrowdAgent %d"),
		AgentId,
		CrowdAgent->AgentId);

	FEconomyResidentTransferResult TransferResult;
	if (!EconomySubsystem->CommitResidentTransfer(Transfer, TransferResult))
	{
		Result.Message = TEXT("The economy subsystem failed to transfer the repayment.");
		return Result;
	}

	Result.bSuccess = true;
	Result.TransferredAmount = TransferResult.TransferredAmount;
	Result.VRCharacterAgentWealth = TransferResult.FromResidentWealth;
	Result.CrowdAgentWealth = TransferResult.ToResidentWealth;
	Result.Message = FString::Printf(
		TEXT("VRCharacterAgent %d repaid CrowdAgent %d an amount of %.1f."),
		AgentId,
		CrowdAgent->AgentId,
		TransferResult.TransferredAmount);
	
	FDialogState dstate;
	dstate.sender=FString::FromInt(AgentId)+"_VR";
	dstate.content=FString::Printf(
		TEXT("I sent you %.1f dollars just now."),
		TransferResult.TransferredAmount);
	dstate.receiver=FString::FromInt(CrowdAgent->AgentId);
	dstate.event_type=EDialogEventType::repay_money;
	
	CrowdAgent->UpdateDialogState(dstate);
	return Result;
}

bool ATongSimVRCharacterAgent::TryBindSimTimeManager()
{
	if (GetNetMode() == NM_Client)
	{
		return false;
	}

	if (TimeManagerCache.IsValid())
	{
		return true;
	}

	ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ATongSimTimeManager::StaticClass()));
	if (!IsValid(TimeManager))
	{
		return false;
	}

	TimeManager->OnSimTimeUpdated.AddUniqueDynamic(this, &ATongSimVRCharacterAgent::HandleSimTimeUpdated);
	TimeManagerCache = TimeManager;
	SyncMovementSpeedLimit();
	HandleSimTimeUpdated(TimeManager->GetSimTime());
	return true;
}

void ATongSimVRCharacterAgent::UnbindSimTimeManager()
{
	if (TimeManagerCache.IsValid())
	{
		TimeManagerCache->OnSimTimeUpdated.RemoveDynamic(this, &ATongSimVRCharacterAgent::HandleSimTimeUpdated);
		TimeManagerCache.Reset();
	}

	LastDecaySimTimestampSeconds = -1;
	LastObservedManualTimeSetSerial = 0;
}

int64 ATongSimVRCharacterAgent::ToSimTimestampSeconds(const FSimDateTime& SimTime)
{
	const FDateTime DateTime(SimTime.Year, SimTime.Month, SimTime.Day, SimTime.Hour, SimTime.Minute, SimTime.Second);
	return DateTime.ToUnixTimestamp();
}

void ATongSimVRCharacterAgent::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetNetMode() != NM_Client && !TimeManagerCache.IsValid())
	{
		TryBindSimTimeManager();
	}

	SyncMovementSpeedLimit();

	FetchAsyncResults();

	if (bMovementStopping && !bMovementStopped)
	{
		SoftStopElapsed += DeltaTime;
		const float StopScale = GetMovementSpeedScale();
		const float ScaleRatio = PreviousSoftStopScale > KINDA_SMALL_NUMBER
			? (StopScale / PreviousSoftStopScale)
			: 0.0f;
		TargetLinearVelocityCache *= ScaleRatio;
		TargetAngularVelocityCache *= ScaleRatio;
		TargetPositionCache = FMath::Lerp(GetActorLocation(), TargetPositionCache, StopScale);
		TargetOrientationCache = FQuat::Slerp(GetActorQuat(), TargetOrientationCache, StopScale);
		TargetOrientationCache.Normalize();
			if (UCharacterMovementComponent* CharacterMovementComp = GetCharacterMovement())
			{
				CharacterMovementComp->Velocity *= ScaleRatio;
			}
		PreviousSoftStopScale = StopScale;

		if (StopScale <= KINDA_SMALL_NUMBER)
		{
			bMovementStopping = false;
			bMovementStopped = true;
			SoftStopElapsed = SoftStopDuration;
			PreviousSoftStopScale = 0.0f;
			TargetLinearVelocityCache = FVector::ZeroVector;
			TargetAngularVelocityCache = FVector::ZeroVector;
				if (UCharacterMovementComponent* CharacterMovementComp = GetCharacterMovement())
				{
					CharacterMovementComp->StopMovementImmediately();
				}
		}
	}

}

int ATongSimVRCharacterAgent::GetNPCMatNum()
{
	return NPCMatPaths.Num();
}

void ATongSimVRCharacterAgent::FetchAsyncResults()
{
	if (!CachedWorld) return;
	if (LatestLidarPoints.Num() != 0) return;

	for (int32 idx = 0; idx < PendingTraceHandles.Num(); ++idx)
	{
		const FTraceHandle& Handle = PendingTraceHandles[idx];
		if (!CachedWorld->IsTraceHandleValid(Handle, false))
		{
			LatestLidarPoints.Add(FVector(10000.0f, 10000.0f, 10000.0f));
			continue;
		}

		FTraceDatum OutDatum;
		bool bReady = CachedWorld->QueryTraceData(Handle, OutDatum);
		if (!bReady)
		{
			LatestLidarPoints.Add(FVector(10000.0f, 10000.0f, 10000.0f));
			continue;
		}
		if (OutDatum.OutHits.Num() > 0 && OutDatum.OutHits[0].bBlockingHit)
		{
			const FHitResult& Hit = OutDatum.OutHits[0];
			FVector obstacle = VectorUEToROS1(Hit.ImpactPoint);
			LatestLidarPoints.Add(obstacle);
		}
		else
		{
			LatestLidarPoints.Add(FVector(10000.0f, 10000.0f, 10000.0f));
		}
	}
	PendingTraceHandles.Reset();
}

void ATongSimVRCharacterAgent::UpdateDialogState_Implementation(const FDialogState& DS)
{
	DState = DS;
	FGuid id = FGuid::NewGuid();
	DState.dialog_id=id.ToString();
}

void ATongSimVRCharacterAgent::ServerRequestVenueSnapshot_Implementation(ATongSimVenueAgent* Venue, int32 MaxBulletinMessages)
{
	FVenueAgentGrpcSnapshot Snapshot;
	if (IsValid(Venue))
	{
		Snapshot = Venue->GetVenueSnapshot(this);
	}

	ClientReceiveVenueSnapshot(Venue, Snapshot);
}

void ATongSimVRCharacterAgent::ClientReceiveVenueSnapshot_Implementation(ATongSimVenueAgent* Venue, const FVenueAgentGrpcSnapshot& Snapshot)
{
	ApplyVenueSnapshotResponse(Venue, Snapshot);
}

void ATongSimVRCharacterAgent::ServerRequestVenueInteraction_Implementation(
	ATongSimVenueAgent* Venue,
	EVenueResidentActionType ActionType,
	float Quantity,
	float TauSimSeconds)
{
	UE_LOG(
		LogTemp,
		Display,
		TEXT("ServerRequestVenueInteraction on server. Actor=%s NetMode=%d HasAuthority=%d Owner=%s ActionType=%d Venue=%s Quantity=%.3f TauSimSeconds=%.3f"),
		*GetName(),
		static_cast<int32>(GetNetMode()),
		HasAuthority() ? 1 : 0,
		GetOwner() ? *GetOwner()->GetName() : TEXT("nullptr"),
		static_cast<int32>(ActionType),
		IsValid(Venue) ? *Venue->GetName() : TEXT("nullptr"),
		Quantity,
		TauSimSeconds);

	const FVenueInteractionResult Result = ExecuteVenueInteractionAction(Venue, ActionType, Quantity, TauSimSeconds);
	ClientReceiveVenueInteractionResult(Venue, ActionType, Result);
}

void ATongSimVRCharacterAgent::ClientReceiveVenueInteractionResult_Implementation(
	ATongSimVenueAgent* Venue,
	EVenueResidentActionType ActionType,
	const FVenueInteractionResult& Result)
{
	ApplyVenueInteractionResponse(Venue, ActionType, Result);
}

void ATongSimVRCharacterAgent::ClientNotifyWorkEndEvent_Implementation()
{
	BroadcastWorkEndEventLocally();
}

void ATongSimVRCharacterAgent::ClientNotifyConsumeEndEvent_Implementation()
{
	BroadcastConsumeEndEventLocally();
}

void ATongSimVRCharacterAgent::ClientNotifySitEndEvent_Implementation()
{
	BroadcastSitEndEventLocally();
}

void ATongSimVRCharacterAgent::ClientNotifySleepEndEvent_Implementation()
{
	BroadcastSleepEndEventLocally();
}

void ATongSimVRCharacterAgent::ApplyVenueSnapshotResponse(ATongSimVenueAgent* Venue, const FVenueAgentGrpcSnapshot& Snapshot)
{
	LastReceivedVenueSnapshotVenue = Venue;
	LastReceivedVenueSnapshot = Snapshot;
	OnVenueSnapshotReceived.Broadcast(Venue);
}

void ATongSimVRCharacterAgent::ApplyVenueInteractionResponse(
	ATongSimVenueAgent* Venue,
	EVenueResidentActionType ActionType,
	const FVenueInteractionResult& Result)
{
	LastReceivedVenueInteractionVenue = Venue;
	LastReceivedVenueInteractionActionType = ActionType;
	LastReceivedVenueInteractionResult = Result;
	OnVenueInteractionResultReceived.Broadcast(Venue, ActionType);
}

void ATongSimVRCharacterAgent::BroadcastWorkEndEventLocally()
{
	OnWorkEnd.Broadcast();
}

void ATongSimVRCharacterAgent::BroadcastConsumeEndEventLocally()
{
	OnConsumeEnd.Broadcast();
}

void ATongSimVRCharacterAgent::BroadcastSitEndEventLocally()
{
	OnSitEnd.Broadcast();
}

void ATongSimVRCharacterAgent::BroadcastSleepEndEventLocally()
{
	OnSleepEnd.Broadcast();
}

FVenueInteractionResult ATongSimVRCharacterAgent::ExecuteVenueInteractionAction(
	ATongSimVenueAgent* Venue,
	EVenueResidentActionType ActionType,
	float Quantity,
	float TauSimSeconds)
{
	FVenueInteractionResult Result;
	if (!IsValid(Venue))
	{
		Result.bSuccess = false;
		Result.Message = TEXT("The venue reference is invalid.");
		return Result;
	}

	switch (ActionType)
	{
	case EVenueResidentActionType::Consume:
		return Venue->ResidentChooseConsume(this, Quantity, TauSimSeconds);
	case EVenueResidentActionType::Work:
		return Venue->ResidentChooseWork(this, Job, TauSimSeconds);
	case EVenueResidentActionType::Rest:
		return Venue->ResidentChooseRest(this, TauSimSeconds);
	case EVenueResidentActionType::Idle:
	case EVenueResidentActionType::Move:
	default:
		return Venue->ResidentChooseWait(this, TauSimSeconds);
	}
}

void ATongSimVRCharacterAgent::SubmitAsyncLidarTraces(const FVector& AgentPosition,
                                                TMap<int32, ATongSimVRCharacterAgent*>& ManagedAgents)
{
	if (!CachedWorld) return;
	if (NumLasers <= 0 || MaxLidarDistance <= 0.0f) return;

	PendingTraceHandles.SetNumUninitialized(NumLasers);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(LidarAsync), true);
	Params.bReturnPhysicalMaterial = false;
	Params.AddIgnoredActor(this);

	for (const TPair<int32, ATongSimVRCharacterAgent*>& Elem : ManagedAgents)
	{
		if (Elem.Value)
		{
			Params.AddIgnoredActor(Elem.Value);
		}
	}

	for (int32 i = 0; i < NumLasers; ++i)
	{
		float Angle = (2.0f * PI / float(NumLasers)) * float(i);
		FVector Dir = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		FVector Start = AgentPosition;
		FVector End = Start + Dir * MaxLidarDistance;

		FTraceHandle Handle = CachedWorld->AsyncLineTraceByChannel(
			EAsyncTraceType::Single,
			Start,
			End,
			ECC_Visibility,
			Params
		);

		PendingTraceHandles[i] = Handle;
	}
}

void ATongSimVRCharacterAgent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATongSimVRCharacterAgent, InitData);
	DOREPLIFETIME(ATongSimVRCharacterAgent, AgentId);
	DOREPLIFETIME(ATongSimVRCharacterAgent, Type);
	DOREPLIFETIME(ATongSimVRCharacterAgent, Name);
	DOREPLIFETIME(ATongSimVRCharacterAgent, Job);
	DOREPLIFETIME(ATongSimVRCharacterAgent, EducationLevel);
	DOREPLIFETIME(ATongSimVRCharacterAgent, AbilityProfile);
	DOREPLIFETIME(ATongSimVRCharacterAgent, MotivationProfile);
	DOREPLIFETIME(ATongSimVRCharacterAgent, MBTI);
	DOREPLIFETIME(ATongSimVRCharacterAgent, LongTermGoal);
	DOREPLIFETIME(ATongSimVRCharacterAgent, States);
	DOREPLIFETIME(ATongSimVRCharacterAgent, CurrentThoughtText);
	DOREPLIFETIME(ATongSimVRCharacterAgent, bMovementStopping);
	DOREPLIFETIME(ATongSimVRCharacterAgent, bMovementStopped);
}

void ATongSimVRCharacterAgent::Server_SetInitData(const FTongSimAgentInitData& InData)
{
	check(HasAuthority());
	InitData = InData;

	ApplyInitData();

	ForceNetUpdate();
}

void ATongSimVRCharacterAgent::ApplyInitData()
{
	if (bInitApplied)
	{
		return;
	}

	// Client BeginPlay can precede server InitData replication; defer initialization until data arrives.
	if (InitData.AgentId < 0)
	{
		return;
	}

	bInitApplied = true;

	ECharacterSkin CharaSkin = (ECharacterSkin)InitData.Skin;

	if (!MeshPathMap.Contains(CharaSkin))
	{
		CharaSkin = (ECharacterSkin)FMath::RandRange(0, MeshPathMap.Num() - 1);
	}
	FString meshPath = MeshPathMap[CharaSkin];

	if (USkeletalMesh* LoadedMesh = LoadObject<USkeletalMesh>(nullptr, *meshPath))
	{
		SkeletalMeshComp->SetSkeletalMesh(LoadedMesh);
		SkeletalMeshComp->SetAutoRegisterWithBudgetAllocator(false);
		SkeletalMeshComp->SetAutoCalculateSignificance(false);
		FCharacterClothParams CharParams;
		static const FName Param_BaseColorStrength(TEXT("Base Color Strength"));
		static const FName Param_BaseColorStrength2(TEXT("Base Color Strength2"));
		static const FName Param_BaseColorTint(TEXT("Base Color Tint"));
		static const FName Param_BaseColorTint2(TEXT("Base Color Tint2"));

		const int32 MaterialCount = SkeletalMeshComp->GetNumMaterials();

		for (int32 i = 0; i < MaterialCount; ++i)
		{
			const TArray<FName>& SlotNames = SkeletalMeshComp->GetMaterialSlotNames();
			const FName SlotName = SlotNames.IsValidIndex(i) ? SlotNames[i] : NAME_None;

			if (!(SlotName == TEXT("cloth_up") ||
				SlotName == TEXT("cloth_low") ||
				SlotName == TEXT("Socks") ||
				SlotName == TEXT("Shoes") ||
				SlotName == TEXT("Hair")))
			{
				continue;
			}

			UMaterialInterface* Mat = SkeletalMeshComp->GetMaterial(i);
			if (!Mat) continue;

			float ScalarValue = 1.0f;
			FLinearColor ColorValue = FLinearColor::White;

			FClothPartParams* PartParams = nullptr;
			if (SlotName == TEXT("cloth_up")) PartParams = &CharParams.ClothUp;
			else if (SlotName == TEXT("cloth_low")) PartParams = &CharParams.ClothLow;
			else if (SlotName == TEXT("Socks")) PartParams = &CharParams.Socks;
			else if (SlotName == TEXT("Shoes")) PartParams = &CharParams.Shoes;
			else if (SlotName == TEXT("Hair")) PartParams = &CharParams.Hair;

			if (!PartParams) continue;

			if (Mat->GetScalarParameterValue(Param_BaseColorStrength, ScalarValue))
			{
				PartParams->BaseColorStrength = ScalarValue;
			}
			if (Mat->GetScalarParameterValue(Param_BaseColorStrength2, ScalarValue))
			{
				PartParams->BaseColorStrength2 = ScalarValue;
			}
			if (Mat->GetVectorParameterValue(Param_BaseColorTint, ColorValue))
			{
				PartParams->BaseColorTint = ColorValue;
			}
			if (Mat->GetVectorParameterValue(Param_BaseColorTint2, ColorValue))
			{
				PartParams->BaseColorTint2 = ColorValue;
			}

			PartParams->bInitialized = true;
		}

		if (CharaSkin == ECharacterSkin::NPC)
		{
			FString Path = NPCMatPaths[InitData.NPCMatIndex];
			UMaterialInterface* NewMaterial = LoadObject<UMaterialInterface>(nullptr, *Path);
			if (NewMaterial)
			{
				SkeletalMeshComp->SetMaterial(0, NewMaterial);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Failed to load material at path: %s"), *Path);
			}
		}
		else
		{
			FClothPartParams& Up = CharParams.ClothUp;
			FClothPartParams& Low = CharParams.ClothLow;
			FClothPartParams& Sock = CharParams.Socks;
			FClothPartParams& Shoe = CharParams.Shoes;

			Up.BaseColorStrength *= 1.0f;
			Up.BaseColorStrength2 *= 1.0f;
			Up.BaseColorTint = InitData.ClothUpTint;
			Up.BaseColorTint2 = InitData.ClothUpTint2;

			Low.BaseColorStrength *= 1.0f;
			Low.BaseColorTint = InitData.ClothLowTint;

			Sock.BaseColorStrength *= 1.0f;
			Sock.BaseColorTint = InitData.SocksTint;

			Shoe.BaseColorStrength *= 1.0f;
			Shoe.BaseColorStrength2 *= 1.0f;
			Shoe.BaseColorTint = InitData.ShoesTint;
			Shoe.BaseColorTint2 = InitData.ShoesTint2;

			if (CharaSkin == ECharacterSkin::Liqiuyue ||
				CharaSkin == ECharacterSkin::Liyuxia ||
				CharaSkin == ECharacterSkin::Shenxin ||
				CharaSkin == ECharacterSkin::Zhanghaoran ||
				CharaSkin == ECharacterSkin::Liyuxia)
			{
				FClothPartParams& Hair = CharParams.Hair;
				Hair.BaseColorTint = InitData.HairTint;
			}
		}

		for (int32 i = 0; i < MaterialCount; ++i)
		{
			const TArray<FName>& SlotNames = SkeletalMeshComp->GetMaterialSlotNames();
			const FName SlotName = SlotNames.IsValidIndex(i) ? SlotNames[i] : NAME_None;

			if (!(SlotName == TEXT("cloth_up") ||
				SlotName == TEXT("cloth_low") ||
				SlotName == TEXT("Socks") ||
				SlotName == TEXT("Shoes") ||
				SlotName == TEXT("Hair")))
			{
				continue;
			}

			UMaterialInterface* Mat = SkeletalMeshComp->GetMaterial(i);
			if (!Mat) continue;

			UMaterialInstanceDynamic* DynMat =
				SkeletalMeshComp->CreateAndSetMaterialInstanceDynamic(i);
			if (!DynMat) continue;

			const FClothPartParams* PartParams = nullptr;
			if (SlotName == TEXT("cloth_up")) PartParams = &CharParams.ClothUp;
			else if (SlotName == TEXT("cloth_low")) PartParams = &CharParams.ClothLow;
			else if (SlotName == TEXT("Socks")) PartParams = &CharParams.Socks;
			else if (SlotName == TEXT("Shoes")) PartParams = &CharParams.Shoes;
			else if (SlotName == TEXT("Hair")) PartParams = &CharParams.Hair;

			if (!PartParams) continue;

			float DummyScalar;
			if (DynMat->GetScalarParameterValue(Param_BaseColorStrength, DummyScalar))
			{
				DynMat->SetScalarParameterValue(Param_BaseColorStrength,
				                                PartParams->BaseColorStrength);
			}
			if (DynMat->GetScalarParameterValue(Param_BaseColorStrength2, DummyScalar))
			{
				DynMat->SetScalarParameterValue(Param_BaseColorStrength2,
				                                PartParams->BaseColorStrength2);
			}

			FLinearColor DummyColor;
			if (DynMat->GetVectorParameterValue(Param_BaseColorTint, DummyColor))
			{
				DynMat->SetVectorParameterValue(Param_BaseColorTint,
				                                PartParams->BaseColorTint);
			}
			if (DynMat->GetVectorParameterValue(Param_BaseColorTint2, DummyColor))
			{
				DynMat->SetVectorParameterValue(Param_BaseColorTint2,
				                                PartParams->BaseColorTint2);
			}
		}
	}

	// All CrowdAgents share the NPC animation Blueprint regardless of Skin.
	if (SkeletalMeshComp &&
		SkeletalMeshComp->GetAnimationMode() == EAnimationMode::AnimationBlueprint)
	{
		if (const FString* AnimBPPath = AnimBPPathMap.Find(ECharacterSkin::NPC))
		{
			const FString AnimClassPath = *AnimBPPath + TEXT("_C");
			if (UClass* AnimClass = LoadClass<UAnimInstance>(nullptr, *AnimClassPath))
			{
				SkeletalMeshComp->SetAnimInstanceClass(AnimClass);
			}
		}
	}
}

void ATongSimVRCharacterAgent::OnRep_InitData()
{
	ApplyInitData();
}
