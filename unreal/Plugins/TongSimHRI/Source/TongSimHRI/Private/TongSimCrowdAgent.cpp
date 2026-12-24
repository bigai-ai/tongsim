#include "TongSimCrowdAgent.h"
#include "TSCaptureBPLibrary.h"
#include "TSCaptureCameraActor.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/DateTime.h"
#include "Navigation/PathFollowingComponent.h"
#include "TongSimEconomySubsystem.h"
#include "TongSimCrowdAIController.h"
#include "TongSimTimeManager.h"
#include "TongSimVRCharacterAgent.h"
#include "UObject/UnrealType.h"

static FVector ConvertHandedness(const FVector& InLocation)
{
	return FVector(InLocation.X, -InLocation.Y, InLocation.Z);
}

static FVector VectorUEToROS(const FVector& Input)
{
	return 0.01f * ConvertHandedness(Input);
}

void ATongSimCrowdAgent::SetObservationCameraComponentsTickEnabled(bool bEnabled)
{
	if (IsValid(SpringArmComp))
	{
		SpringArmComp->PrimaryComponentTick.bStartWithTickEnabled = bEnabled;
		SpringArmComp->SetComponentTickEnabled(bEnabled);
	}

	if (IsValid(CameraComp))
	{
		CameraComp->PrimaryComponentTick.bStartWithTickEnabled = bEnabled;
		CameraComp->SetComponentTickEnabled(bEnabled);
	}
}

ATongSimCrowdAgent::ATongSimCrowdAgent()
{
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Hold(TEXT("/Game/Animations/Child/Body/FullBody/A_Lay_Ing"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Up(TEXT("/Game/Animations/Child/Body/FullBody/A_Lay_End"));
	// Reversing the get-up clip ends at the first frame of the lying loop.
	LieDownAnimation = Up.Object;
	LyingAnimation = Hold.Object;
	GetUpAnimation = Up.Object;
	bReplicates = true;

	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	AIControllerClass = ATongSimCrowdAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Root
	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = RootComp;

	ResidentEyes = CreateDefaultSubobject<USceneComponent>(TEXT("ResidentEyes"));
	ResidentEyes->SetupAttachment(RootComp);
	ResidentEyes->SetRelativeLocation(FVector(20.f, 0.f, 150.f));

	SkeletalMeshComp = CreateDefaultSubobject<USkeletalMeshComponentBudgeted>(TEXT("AgentMesh"));
	SkeletalMeshComp->SetupAttachment(RootComp);
	SkeletalMeshComp->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	SkeletalMeshComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SkeletalMeshComp->SetGenerateOverlapEvents(true);
	SkeletalMeshComp->SetForcedLOD(0);
	SkeletalMeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	SkeletalMeshComp->bEnableUpdateRateOptimizations = false;
	SkeletalMeshComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	MovementComponent = CreateDefaultSubobject<UTongSimAgentMovementComponent>(TEXT("MovementComponent"));
	MovementComponent->SetUpdatedComponent(RootComp);
	MovementComponent->UpdatedComponent = RootComp;
	MovementComponent->GroundProbeUpDistance = 50.0f;
	MovementComponent->bUseNavMeshGroundHeight = true;
	MovementComponent->bUseLowestNavMeshLayerForGroundHeight = true;
	MovementComponent->NavMeshGroundHeightOffset = -3.0f;

	MovementComponent->SetIsReplicated(true);

	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComp"));
	SpringArmComp->SetupAttachment(RootComponent);
	SpringArmComp->TargetArmLength = 300.0f;
	SpringArmComp->bUsePawnControlRotation = true;
	// Disable spring-arm collision to keep camera probes from affecting scene triggers.
	SpringArmComp->bDoCollisionTest = false;
	SpringArmComp->TargetOffset = FVector(0.0f, 0.0f, 70.0f);
	SpringArmComp->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("ThirdPersonCameraComp"));
	CameraComp->SetupAttachment(SpringArmComp, USpringArmComponent::SocketName);
	// The spring arm already follows the controller; the camera must not apply that rotation again.
	CameraComp->bUsePawnControlRotation = false;
	CameraComp->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));
	SetObservationCameraComponentsTickEnabled(false);

	if (bAutoApplyDecayDefaultsFromType)
	{
		ApplyDefaultAutoDecaySettingsForCurrentType();
	}

	SyncMovementGroundAdaptationSettings();
	SyncMovementSpeedLimit();
	ConfigureAIControllerMovement();
}

UPawnMovementComponent* ATongSimCrowdAgent::GetMovementComponent() const
{
	return MovementComponent;
}

void ATongSimCrowdAgent::BecomeViewTarget(APlayerController* PC)
{
	Super::BecomeViewTarget(PC);
	SetObservationCameraComponentsTickEnabled(true);
}

void ATongSimCrowdAgent::RegisterResidentView()
{
	if (!HasAuthority() || ResidentCapture.IsValid()) return;
	Tags.AddUnique(FName(*FString::Printf(TEXT("TongSimResident.%d"), AgentId)));
	if (const USkeletalMesh* Mesh = SkeletalMeshComp->GetSkeletalMeshAsset())
	{
		const FBoxSphereBounds Bounds = Mesh->GetBounds().TransformBy(SkeletalMeshComp->GetComponentTransform());
		// The town skins face local +Y (the movement controller applies -90 degrees to travel yaw).
		FVector Facing = GetActorRightVector();
		FVector Eyes = GetActorLocation() + 20.f * Facing;
		Eyes.Z = Bounds.Origin.Z + 0.8 * Bounds.BoxExtent.Z;
		const FName LeftEye(TEXT("cc_base_l_eye")), RightEye(TEXT("cc_base_r_eye"));
		if (SkeletalMeshComp->DoesSocketExist(LeftEye) && SkeletalMeshComp->DoesSocketExist(RightEye))
		{
			const FVector Left = SkeletalMeshComp->GetSocketLocation(LeftEye);
			const FVector Right = SkeletalMeshComp->GetSocketLocation(RightEye);
			const FVector EyeForward = FVector::CrossProduct(Right - Left, FVector::UpVector).GetSafeNormal2D();
			if (!EyeForward.IsNearlyZero())
			{
				Facing = EyeForward;
				Eyes = (Left + Right) * 0.5 + 10.f * Facing;
			}
		}
		ResidentEyes->SetWorldLocationAndRotation(Eyes, Facing.Rotation());
		// Follow the animated head while keeping the skin-calibrated eye offset.
		for (const FName Bone : {FName(TEXT("head")), FName(TEXT("Bip001_Head")), FName(TEXT("Bip001 Head"))})
		{
			if (SkeletalMeshComp->DoesSocketExist(Bone))
			{
				ResidentEyes->AttachToComponent(SkeletalMeshComp, FAttachmentTransformRules::KeepWorldTransform, Bone);
				break;
			}
		}
		ResidentViewPitch = 0.f;
	}

	FTSCaptureCameraParams Params;
	Params.Width = 480;
	Params.Height = 360;
	Params.Qps = 0.f;
	Params.bEnableDepth = false;
	Params.Performance.LumenSurfaceCacheScale = 0.5f;
	Params.Performance.LumenSceneLightingQuality = 0.5f;
	Params.Performance.LumenFinalGatherQuality = 0.5f;
	Params.Performance.LumenReflectionQuality = 0.5f;
	Params.Performance.bDisableMotionBlur = true;
	Params.Performance.bDisableDepthOfField = true;
	auto* Camera = UTSCaptureBPLibrary::CreateCaptureCamera(this, NAME_None, ResidentEyes->GetComponentTransform(), Params);
	if (Camera)
	{
		if (UTSCaptureBPLibrary::AttachCaptureCamera(Camera, this, TEXT("ResidentEyes"), false))
		{
			Camera->Tags.Add(FName(*FString::Printf(TEXT("TongSimResidentView.%d"), AgentId)));
			ResidentCapture = Camera;
		}
		else Camera->Destroy();
	}
}

void ATongSimCrowdAgent::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(SpringArmComp))
	{
		// Override any legacy Blueprint defaults at runtime.
		SpringArmComp->bDoCollisionTest = false;
	}

	ApplyInitData();
	if (AgentId > 0) RegisterResidentView();

	MovementComponent->SetUpdatedComponent(RootComponent);
	PreviousOrientation = GetActorQuat();

	if (UTongSimEconomySubsystem* EconomySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr)
	{
		EconomySubsystem->RegisterResident(this);
	}

	TryBindSimTimeManager();
	SyncMovementGroundAdaptationSettings();
	SyncMovementSpeedLimit();
	ConfigureAIControllerMovement();
}

void ATongSimCrowdAgent::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bAutoApplyDecayDefaultsFromType)
	{
		ApplyDefaultAutoDecaySettingsForCurrentType();
	}

	SyncMovementGroundAdaptationSettings();
	SyncMovementSpeedLimit();
	ConfigureAIControllerMovement();
}

void ATongSimCrowdAgent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseVisualProp();
	if (ResidentCapture.IsValid())
	{
		UTSCaptureBPLibrary::DestroyCaptureCamera(ResidentCapture.Get());
		ResidentCapture.Reset();
	}
	UnbindSimTimeManager();

	if (UTongSimEconomySubsystem* EconomySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr)
	{
		EconomySubsystem->UnregisterResident(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ATongSimCrowdAgent::EndViewTarget(APlayerController* PC)
{
	Super::EndViewTarget(PC);
	SetObservationCameraComponentsTickEnabled(false);
}

void ATongSimCrowdAgent::SetResidentActionState(EResidentActionState NewActionState)
{
	if (NewActionState != EResidentActionState::Idle && IsCareActionBlocked()) return;
	if (NewActionState == EResidentActionState::Idle && States.CurrentActionState != EResidentActionState::Idle)
	{
		CancelSoftStop();
		if (MovementComponent)
		{
			StopAIControllerMove();
			MovementComponent->StopAgentImmediately();
		}
	}

	States.SetActionState(NewActionState);
}

EResidentActionState ATongSimCrowdAgent::GetResidentActionState() const
{
	return States.CurrentActionState;
}

int32 ATongSimCrowdAgent::GetResidentActionStateCode() const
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

float ATongSimCrowdAgent::GetMovementTimeScale() const
{
	const float ClockScale = TimeManagerCache.IsValid() ? FMath::Max(TimeManagerCache->TimeScale, 0.f) : 1.f;
	return ClockScale / 10.f;
}

void ATongSimCrowdAgent::SyncMovementSpeedLimit()
{
	if (!MovementComponent)
	{
		return;
	}

	MovementComponent->MaxLinearSpeed =
		FMath::Max(0.0f, MaxVel) * FMath::Max(0.0f, MaxLinearSpeedScaleCoefficient) * GetMovementTimeScale();
	MovementComponent->InputMoveSpeed = MovementComponent->MaxLinearSpeed;
	MovementComponent->NavAgentProps.AgentRadius = FMath::Max(1.0f, Radius * 100.0f);
	MovementComponent->NavAgentProps.AgentHeight = FMath::Max(1.0f, 180.0f);
}

void ATongSimCrowdAgent::SyncMovementGroundAdaptationSettings()
{
	if (!MovementComponent)
	{
		return;
	}

	MovementComponent->bEnableGroundHeightAdaptation = bEnableZAxisAdaptation;
	MovementComponent->bUseLowestNavMeshLayerForGroundHeight = true;
}

bool ATongSimCrowdAgent::IsSeekingEmployment() const
{
	return bAutonomousEmployment && static_cast<ECharacterType>(Type) == ECharacterType::Worker &&
		!States.HasEmploymentVenueBinding();
}

float ATongSimCrowdAgent::GetAutomaticNeedDecayMultiplier() const
{
	return IsSeekingEmployment() ? AutoDecaySettings.UnemployedMultiplier : 1.0f;
}

void ATongSimCrowdAgent::RecordEmployment(const FString& VenueId, const FString& VenueName, ETongSimRoleId AcceptedJob)
{
	if (!IsSeekingEmployment() || VenueId.IsEmpty() || AcceptedJob == ETongSimRoleId::None)
	{
		return;
	}
	if (TimeManagerCache.IsValid())
	{
		ApplyNeedDecayUntil(TimeManagerCache->GetSimTime(), 0);
	}
	States.BindEmploymentVenue(VenueId, VenueName);
	Job = AcceptedJob;
	ForceNetUpdate();
}

bool ATongSimCrowdAgent::ResignEmployment(FString& OutMessage)
{
	if (!bAutonomousEmployment || !States.HasEmploymentVenueBinding())
	{
		OutMessage = TEXT("There is no current job to resign from.");
		return false;
	}
	if (States.CurrentActionState == EResidentActionState::Work)
	{
		OutMessage = TEXT("The current shift is still in progress. Resign after the shift has ended and been settled.");
		return false;
	}
	if (TimeManagerCache.IsValid())
	{
		ApplyNeedDecayUntil(TimeManagerCache->GetSimTime(), 0);
	}
	OutMessage = FString::Printf(TEXT("Resigned from %s, position %s, and now unemployed."),
		*States.EmploymentVenueId, *StaticEnum<ETongSimRoleId>()->GetNameStringByValue(static_cast<int64>(Job)));
	States.ClearEmploymentVenueBinding();
	Job = ETongSimRoleId::None;
	ForceNetUpdate();
	return true;
}

void ATongSimCrowdAgent::SetEnvironmentDecay(const TOptional<FResidentAutoDecaySettings>& Settings)
{
	if (!Settings.IsSet() && !OriginalSceneDecay.IsSet()) return;
	if (TimeManagerCache.IsValid()) ApplyNeedDecayUntil(TimeManagerCache->GetSimTime(), 0);
	if (Settings.IsSet())
	{
		if (!OriginalSceneDecay.IsSet()) OriginalSceneDecay = AutoDecaySettings;
		AutoDecaySettings = Settings.GetValue();
	}
	else
	{
		AutoDecaySettings = OriginalSceneDecay.GetValue();
		OriginalSceneDecay.Reset();
	}
}

void ATongSimCrowdAgent::ApplyAutomaticNeedDecay(float DeltaSimHours)
{
	if (HealthCare.Phase != EResidentCarePhase::Active) return;
	const float ScaledHours = DeltaSimHours * GetAutomaticNeedDecayMultiplier();
	States.ApplyDelta(AutoDecaySettings.BuildDelta(ScaledHours, States.CurrentActionState));

	const bool bEnergyDepleted = States.Energy.CurrentValue <= KINDA_SMALL_NUMBER;
	const bool bMoodDepleted = States.Mood.CurrentValue <= KINDA_SMALL_NUMBER;
	if (bEnergyDepleted || bMoodDepleted)
	{
		States.ApplyDelta(
			AutoDecaySettings.BuildHealthDeltaFromDepletedNeeds(ScaledHours, bEnergyDepleted, bMoodDepleted));
	}
}

void ATongSimCrowdAgent::HandleSimTimeUpdated(const FSimDateTime& NewTime)
{
	if (GetNetMode() == NM_Client)
	{
		return;
	}
	SyncMovementSpeedLimit();
	ApplyNeedDecayUntil(NewTime, AutoDecaySettings.IntervalSimSeconds);
	AdvanceHealthCare(ToSimTimestampSeconds(NewTime));
}

void ATongSimCrowdAgent::ApplyNeedDecayUntil(const FSimDateTime& NewTime, int64 MinimumElapsedSeconds)
{
	const int64 CurrentTimestampSeconds = ToSimTimestampSeconds(NewTime);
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
	if (DeltaSimSeconds < MinimumElapsedSeconds)
	{
		return;
	}

	ApplyAutomaticNeedDecay(static_cast<float>(DeltaSimSeconds) / 3600.0f);
	LastDecaySimTimestampSeconds = CurrentTimestampSeconds;
}

void ATongSimCrowdAgent::ApplyDefaultAutoDecaySettingsForCurrentType()
{
	if (HasEnvironmentDecay()) return;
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
void ATongSimCrowdAgent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.Property
		? PropertyChangedEvent.Property->GetFName()
		: NAME_None;
	if ((PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimCrowdAgent, Type) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimCrowdAgent, bAutoApplyDecayDefaultsFromType)) &&
		bAutoApplyDecayDefaultsFromType)
	{
		ApplyDefaultAutoDecaySettingsForCurrentType();
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimCrowdAgent, MaxVel) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimCrowdAgent, MaxLinearSpeedScaleCoefficient) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimCrowdAgent, Radius))
	{
		SyncMovementSpeedLimit();
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(ATongSimCrowdAgent, bEnableZAxisAdaptation))
	{
		SyncMovementGroundAdaptationSettings();
	}
}
#endif

bool ATongSimCrowdAgent::RequestAIControllerMoveToLocation(const FVector& TargetLocation, FString& OutMessage)
{
	if (IsCareActionBlocked())
	{
		OutMessage = TEXT("Resident is receiving or providing health care.");
		return false;
	}
	if (!MovementComponent)
	{
		OutMessage = TEXT("CrowdAgent movement component is unavailable.");
		return false;
	}

	FString ResolveMessage;
	AAIController* AIController = ResolveAIController(ResolveMessage);
	if (!AIController)
	{
		OutMessage = ResolveMessage;
		return false;
	}

	UPathFollowingComponent* PathFollowing = AIController->GetPathFollowingComponent();
	if (!PathFollowing)
	{
		OutMessage = TEXT("AIController has no PathFollowingComponent.");
		return false;
	}

	CancelSoftStop();
	bMovementStopped = false;
	MovementComponent->StopAgentImmediately();
	ConfigureAIControllerMovement();
	ClearAIControllerMoveBinding();
	bAIControllerMoveInProgress = false;
	CurrentAIControllerMoveRequestId = FAIRequestID();
	AIController->StopMovement();

	// FAIMoveRequest uses cm; CrowdAgent GoalRadius uses m.
	const float AcceptanceRadius = FMath::Max(
		FMath::Max(0.0f, AIControllerMinAcceptanceRadius),
		FMath::Max(0.0f, GoalRadius) * 100.0f);

	FAIMoveRequest MoveRequest(TargetLocation);
	MoveRequest.SetUsePathfinding(bAIControllerUsePathfinding);
	MoveRequest.SetAllowPartialPath(bAIControllerAllowPartialPaths);
	MoveRequest.SetProjectGoalLocation(bAIControllerProjectGoalToNavigation);
	MoveRequest.SetAcceptanceRadius(AcceptanceRadius);
	// When true, UE reach tests also include NavAgentProps.AgentRadius.
	MoveRequest.SetReachTestIncludesAgentRadius(bAIControllerStopOnOverlap);
	MoveRequest.SetCanStrafe(false);

	PathFollowing->OnRequestFinished.RemoveAll(this);
	PathFollowing->OnRequestFinished.AddUObject(this, &ThisClass::HandleAIControllerMoveFinished);

	const FPathFollowingRequestResult RequestResult = AIController->MoveTo(MoveRequest);
	switch (RequestResult.Code)
	{
	case EPathFollowingRequestResult::RequestSuccessful:
		CurrentAIControllerMoveRequestId = RequestResult.MoveId;
		bAIControllerMoveInProgress = true;
		States.SetActionState(EResidentActionState::Moving);
		OutMessage = TEXT("AIController MoveTo request accepted.");
		return true;

	case EPathFollowingRequestResult::AlreadyAtGoal:
		ClearAIControllerMoveBinding();
		bAIControllerMoveInProgress = false;
		States.SetActionState(EResidentActionState::Idle);
		OutMessage = TEXT("AIController MoveTo already at goal.");
		return true;

	case EPathFollowingRequestResult::Failed:
	default:
		ClearAIControllerMoveBinding();
		bAIControllerMoveInProgress = false;
		States.SetActionState(EResidentActionState::Idle);
		OutMessage = FString::Printf(
			TEXT("AIController MoveTo request failed. agent=%s destination=%s request=%s"),
			*GetActorLocation().ToString(),
			*TargetLocation.ToString(),
			*MoveRequest.ToString());
		return false;
	}
}

void ATongSimCrowdAgent::StopAIControllerMove()
{
	if (!bAIControllerMoveInProgress && !GetController())
	{
		return;
	}

	ClearAIControllerMoveBinding();
	bAIControllerMoveInProgress = false;
	CurrentAIControllerMoveRequestId = FAIRequestID();

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}
	if (MovementComponent)
	{
		MovementComponent->StopAgentImmediately();
	}
}

void ATongSimCrowdAgent::ConfigureAIControllerMovement()
{
	if (!MovementComponent)
	{
		return;
	}

	MovementComponent->bEnableVelocityInputControl = true;
	MovementComponent->bOrientRotationToVelocityInput = true;
}

void ATongSimCrowdAgent::HandleAIControllerMoveFinished(
	FAIRequestID RequestID,
	const FPathFollowingResult& Result)
{
	if (!bAIControllerMoveInProgress || RequestID != CurrentAIControllerMoveRequestId)
	{
		return;
	}

	const bool bFinishedNormally = Result.Code == EPathFollowingResult::Success;
	ClearAIControllerMoveBinding();
	bAIControllerMoveInProgress = false;
	CurrentAIControllerMoveRequestId = FAIRequestID();
	if (MovementComponent)
	{
		MovementComponent->StopAgentImmediately();
	}
	States.SetActionState(EResidentActionState::Idle);

	if (bFinishedNormally)
	{
		UE_LOG(
			LogTemp,
			Log,
			TEXT("[TongSimCrowdAgent] AIController move finished. agent_id=%d result=%s"),
			AgentId,
			*Result.ToString());
	}
	else
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[TongSimCrowdAgent] AIController move finished. agent_id=%d result=%s"),
			AgentId,
			*Result.ToString());
	}
}

void ATongSimCrowdAgent::ClearAIControllerMoveBinding()
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UPathFollowingComponent* PathFollowing = AIController->GetPathFollowingComponent())
		{
			PathFollowing->OnRequestFinished.RemoveAll(this);
		}
	}
}

AAIController* ATongSimCrowdAgent::ResolveAIController(FString& OutMessage)
{
	if (!GetController())
	{
		SpawnDefaultController();
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		OutMessage = TEXT("CrowdAgent is not possessed by an AIController.");
		return nullptr;
	}

	return AIController;
}

void ATongSimCrowdAgent::BeginSoftStop(float InDuration)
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

void ATongSimCrowdAgent::CancelSoftStop()
{
	bMovementStopping = false;
	bMovementStopped = false;
	SoftStopElapsed = 0.0f;
	PreviousSoftStopScale = 1.0f;
}

float ATongSimCrowdAgent::GetMovementSpeedScale() const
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

bool ATongSimCrowdAgent::IsMovementFrozen() const
{
	return bMovementStopped || IsCareActionBlocked() || bLyingForCare;
}

FCrowdMoneyTransferResult ATongSimCrowdAgent::LendMoneyToVRCharacter(
	ATongSimVRCharacterAgent* VRCharacterAgent,
	float Amount)
{
	FCrowdMoneyTransferResult Result;
	Result.CrowdAgentId = AgentId;
	Result.VRCharacterAgentId = IsValid(VRCharacterAgent) ? VRCharacterAgent->AgentId : -1;
	Result.TransferredAmount = FMath::Max(0.0f, Amount);
	Result.CrowdAgentWealth = States.Wealth.CurrentValue;

	if (Amount <= 0.0f)
	{
		Result.Message = TEXT("The transfer amount must be greater than 0.");
		return Result;
	}

	if (!IsValid(VRCharacterAgent))
	{
		Result.Message = TEXT("VRCharacterAgent does not exist or is invalid.");
		return Result;
	}

	Result.VRCharacterAgentWealth = VRCharacterAgent->States.Wealth.CurrentValue;

	if (static_cast<AActor*>(VRCharacterAgent) == static_cast<AActor*>(this))
	{
		Result.Message = TEXT("The lender and recipient cannot be the same Agent.");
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
			TEXT("CrowdAgent %d has %.1f in wealth, which is insufficient to transfer %.1f."),
			AgentId,
			States.Wealth.CurrentValue,
			Amount);
		return Result;
	}

	FEconomyResidentTransfer Transfer;
	Transfer.FromResident = this;
	Transfer.ToResident = VRCharacterAgent;
	Transfer.Amount = Amount;
	Transfer.TransactionType = TEXT("CrowdLoanToVRCharacter");
	Transfer.Note = FString::Printf(
		TEXT("CrowdAgent %d lend to VRCharacterAgent %d"),
		AgentId,
		VRCharacterAgent->AgentId);

	FEconomyResidentTransferResult TransferResult;
	if (!EconomySubsystem->CommitResidentTransfer(Transfer, TransferResult))
	{
		Result.Message = TEXT("The economy subsystem failed to transfer the loan.");
		return Result;
	}

	Result.bSuccess = true;
	Result.TransferredAmount = TransferResult.TransferredAmount;
	Result.CrowdAgentWealth = TransferResult.FromResidentWealth;
	Result.VRCharacterAgentWealth = TransferResult.ToResidentWealth;
	Result.Message = FString::Printf(
		TEXT("CrowdAgent %d transferred to VRCharacterAgent %d an amount of %.1f."),
		AgentId,
		VRCharacterAgent->AgentId,
		TransferResult.TransferredAmount);
	return Result;
}

bool ATongSimCrowdAgent::TryBindSimTimeManager()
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

	TimeManager->OnSimTimeUpdated.AddUniqueDynamic(this, &ATongSimCrowdAgent::HandleSimTimeUpdated);
	TimeManagerCache = TimeManager;
	SyncMovementSpeedLimit();
	HandleSimTimeUpdated(TimeManager->GetSimTime());
	return true;
}

void ATongSimCrowdAgent::UnbindSimTimeManager()
{
	if (TimeManagerCache.IsValid())
	{
		TimeManagerCache->OnSimTimeUpdated.RemoveDynamic(this, &ATongSimCrowdAgent::HandleSimTimeUpdated);
		TimeManagerCache.Reset();
	}

	LastDecaySimTimestampSeconds = -1;
	LastObservedManualTimeSetSerial = 0;
}

int64 ATongSimCrowdAgent::ToSimTimestampSeconds(const FSimDateTime& SimTime)
{
	const FDateTime DateTime(SimTime.Year, SimTime.Month, SimTime.Day, SimTime.Hour, SimTime.Minute, SimTime.Second);
	return DateTime.ToUnixTimestamp();
}

void ATongSimCrowdAgent::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetNetMode() != NM_Client && !TimeManagerCache.IsValid())
	{
		TryBindSimTimeManager();
	}
	if (HasAuthority() && CarePolicy.bEnabled && HealthCare.Phase == EResidentCarePhase::Active &&
		States.Health.CurrentValue <= 0.f && TimeManagerCache.IsValid())
	{
		AdvanceHealthCare(ToSimTimestampSeconds(TimeManagerCache->GetSimTime()));
	}
	if (bLyingForCare || HealthCare.bGettingUp)
	{
		UpdateCareMeshPlacement();
	}

	SyncMovementSpeedLimit();

	if (!MovementComponent) return;

	FetchAsyncResults();

	if (bMovementStopping && !bMovementStopped)
	{
		SoftStopElapsed += DeltaTime;
		const float StopScale = GetMovementSpeedScale();
		const float ScaleRatio = PreviousSoftStopScale > KINDA_SMALL_NUMBER
			? (StopScale / PreviousSoftStopScale)
			: 0.0f;

		MovementComponent->TargetLinearVelocity *= ScaleRatio;
		MovementComponent->TargetAngularVelocity *= ScaleRatio;
		MovementComponent->Velocity *= ScaleRatio;
		MovementComponent->AngularVelocity *= ScaleRatio;
		MovementComponent->DesiredMovement *= ScaleRatio;
		MovementComponent->TargetPosition = FMath::Lerp(GetActorLocation(), MovementComponent->TargetPosition, StopScale);
		MovementComponent->TargetOrientation = FQuat::Slerp(
			GetActorQuat(),
			MovementComponent->TargetOrientation,
			StopScale);
		MovementComponent->TargetOrientation.Normalize();
		PreviousSoftStopScale = StopScale;

		if (StopScale <= KINDA_SMALL_NUMBER)
		{
			bMovementStopping = false;
			bMovementStopped = true;
			SoftStopElapsed = SoftStopDuration;
			PreviousSoftStopScale = 0.0f;
			MovementComponent->StopAgentImmediately();
		}
	}

}

int ATongSimCrowdAgent::GetNPCMatNum()
{
	return NPCMatPaths.Num();
}

void ATongSimCrowdAgent::FetchAsyncResults()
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
			FVector obstacle = VectorUEToROS(Hit.ImpactPoint);
			LatestLidarPoints.Add(obstacle);
		}
		else
		{
			LatestLidarPoints.Add(FVector(10000.0f, 10000.0f, 10000.0f));
		}
	}
	PendingTraceHandles.Reset();
}

void ATongSimCrowdAgent::UpdateDialogState_Implementation(const FDialogState& DS)
{
	DState = DS;
	FGuid id = FGuid::NewGuid();
	DState.dialog_id=id.ToString();
}

void ATongSimCrowdAgent::SubmitAsyncLidarTraces(const FVector& AgentPosition,
                                                const TMap<int32, ATongSimCrowdAgent*>& ManagedAgents)
{
	if (!CachedWorld) return;
	if (NumLasers <= 0 || MaxLidarDistance <= 0.0f) return;

	PendingTraceHandles.SetNumUninitialized(NumLasers);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(LidarAsync), true);
	Params.bReturnPhysicalMaterial = false;
	Params.AddIgnoredActor(this);

	for (const TPair<int32, ATongSimCrowdAgent*>& Elem : ManagedAgents)
	{
		if (Elem.Value)
		{
			Params.AddIgnoredActor(Elem.Value);
		}
	}

	FVector HorizontalVelocity = MovementComponent ? MovementComponent->Velocity : FVector::ZeroVector;
	HorizontalVelocity.Z = 0.0f;
	const bool bStationary = HorizontalVelocity.IsNearlyZero(1.0f);

	FVector Forward = HorizontalVelocity;
	Forward.Z = 0.0f;
	if (!Forward.Normalize() && MovementComponent)
	{
		Forward = MovementComponent->TargetLinearVelocity;
		Forward.Z = 0.0f;
	}
	if (!Forward.Normalize())
	{
		Forward = GetActorForwardVector();
		Forward.Z = 0.0f;
		if (!Forward.Normalize())
		{
			Forward = FVector::ForwardVector;
		}
	}

	const float EffectiveMaxLidarDistance = bStationary ? MaxLidarDistance / 5.0f : MaxLidarDistance;
	const float FieldOfViewDegrees = bStationary ? 360.0f : FMath::Clamp(LidarFieldOfViewDegrees, 0.0f, 360.0f);
	const float FirstRayOffsetDegrees = bStationary ? 0.0f : -0.5f * FieldOfViewDegrees;
	const float RayStepDegrees = bStationary
		                             ? 360.0f / static_cast<float>(NumLasers)
		                             : (NumLasers > 1 ? FieldOfViewDegrees / static_cast<float>(NumLasers - 1) : 0.0f);

	for (int32 i = 0; i < NumLasers; ++i)
	{
		const float AngleOffsetDegrees = NumLasers > 1 ? FirstRayOffsetDegrees + RayStepDegrees * static_cast<float>(i) : 0.0f;
		const FVector Dir = Forward.RotateAngleAxis(AngleOffsetDegrees, FVector::UpVector).GetSafeNormal();
		FVector Start = AgentPosition;
		FVector End = Start + Dir * EffectiveMaxLidarDistance;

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

void ATongSimCrowdAgent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATongSimCrowdAgent, InitData);
	DOREPLIFETIME(ATongSimCrowdAgent, AgentId);
	DOREPLIFETIME(ATongSimCrowdAgent, Type);
	DOREPLIFETIME(ATongSimCrowdAgent, Name);
	DOREPLIFETIME(ATongSimCrowdAgent, Job);
	DOREPLIFETIME(ATongSimCrowdAgent, EducationLevel);
	DOREPLIFETIME(ATongSimCrowdAgent, AbilityProfile);
	DOREPLIFETIME(ATongSimCrowdAgent, MotivationProfile);
	DOREPLIFETIME(ATongSimCrowdAgent, MBTI);
	DOREPLIFETIME(ATongSimCrowdAgent, LongTermGoal);
	DOREPLIFETIME(ATongSimCrowdAgent, States);
	DOREPLIFETIME(ATongSimCrowdAgent, CarePose);
	DOREPLIFETIME(ATongSimCrowdAgent, CurrentThoughtText);
	DOREPLIFETIME(ATongSimCrowdAgent, CurrentSentMessageText);
	DOREPLIFETIME(ATongSimCrowdAgent, CurrentReceivedMessageText);
	DOREPLIFETIME(ATongSimCrowdAgent, NpcChatConversations);
	DOREPLIFETIME(ATongSimCrowdAgent, ResidentReputation);
	DOREPLIFETIME(ATongSimCrowdAgent, NpcChatRevision);
	DOREPLIFETIME(ATongSimCrowdAgent, bMovementStopping);
	DOREPLIFETIME(ATongSimCrowdAgent, bMovementStopped);
}

void ATongSimCrowdAgent::Server_SetInitData(const FTongSimAgentInitData& InData)
{
	check(HasAuthority());
	InitData = InData;
	Job = InData.Job;
	EducationLevel = InData.EducationLevel;
	AbilityProfile = InData.AbilityProfile;
	MotivationProfile = InData.MotivationProfile;
	MBTI = InData.MBTI;
	LongTermGoal = InData.LongTermGoal;

	ApplyInitData();

	ForceNetUpdate();
}

void ATongSimCrowdAgent::ApplyInitData()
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

	EducationLevel = InitData.EducationLevel;
	AbilityProfile = InitData.AbilityProfile;
	MotivationProfile = InitData.MotivationProfile;
	MBTI = InitData.MBTI;
	LongTermGoal = InitData.LongTermGoal;

	if (InitData.Type == 3)
	{
		SpringArmComp->DestroyComponent();
		CameraComp->DestroyComponent();
	}

	ECharacterSkin CharaSkin = (ECharacterSkin)InitData.Skin;

	if (!MeshPathMap.Contains(CharaSkin))
	{
		CharaSkin = (ECharacterSkin)FMath::RandRange(0, MeshPathMap.Num() - 1);
	}
	FString meshPath = MeshPathMap[CharaSkin];

	if (USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *meshPath))
	{
		SkeletalMeshComp->SetSkeletalMesh(Mesh);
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

void ATongSimCrowdAgent::OnRep_InitData()
{
	ApplyInitData();
}
