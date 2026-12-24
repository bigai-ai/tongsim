#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TongSimCrowdAgent.h"
#include "TongSimVenueAgent.h"
#include "TongSimVRCharacterAgent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTongSimVRCharacterVenueSnapshotReceived, ATongSimVenueAgent*, Venue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTongSimVRCharacterVenueInteractionResultReceived, ATongSimVenueAgent*, Venue, EVenueResidentActionType, ActionType);

UCLASS()
class TONGSIMHRI_API ATongSimVRCharacterAgent : public ACharacter
{
	GENERATED_BODY()
	
public:	
	ATongSimVRCharacterAgent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	virtual UPawnMovementComponent* GetMovementComponent() const override;
	virtual void BecomeViewTarget(APlayerController* PC) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void EndViewTarget(APlayerController* PC) override;
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void Server_SetInitData(const FTongSimAgentInitData& InData);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	USkeletalMeshComponentBudgeted* SkeletalMeshComp = nullptr;
	
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") int32 AgentId = -1;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") int32 Type = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") int32 Skin = 0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") FString Name = TEXT("Default");
	// Default worker profile matches the FruitSeller role; Blueprint children can override it.
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile")
	ETongSimRoleId Job = ETongSimRoleId::FruitSeller;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 EducationLevel = 2;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile")
	FResidentAbilityProfile AbilityProfile;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile")
	FResidentMotivationProfile MotivationProfile;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile")
	FString MBTI;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile", meta = (MultiLine = "true"))
	FString LongTermGoal;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") int32 GroupId = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float MaxVel = 1.25;
	// MaxVel uses m/s; convert to cm/s using this factor, then multiply by TimeScale for MaxLinearSpeed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties", meta = (ClampMin = "0.0"))
	float MaxLinearSpeedScaleCoefficient = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float Radius = 0.2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float GoalRadius = 1.5;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") bool CyclicGoals = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") FVector Position;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") FQuat Orientation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float Yaw;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") TArray<FVector> ClosestObs;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") uint8 BType = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") uint8 Configuration = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float SocialForceFactor = 4.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float GoalForceFactor = 5.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float ObstacleForceFactor = 1.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float OtherForceFactor = 1.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") TArray<FVector> GoalsPos;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") TArray<FQuat> GoalsOrient;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties")
	bool bMovementStopping = false;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties")
	bool bMovementStopped = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties", meta = (ClampMin = "0.05"))
	float SoftStopDuration = 0.5f;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") FResidentAgentState States;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Decay") FResidentAutoDecaySettings AutoDecaySettings;
	// Automatically apply type-specific decay defaults on type changes; disable for manual configuration.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Decay")
	bool bAutoApplyDecayDefaultsFromType = true;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Properties") FDialogState DState;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Properties")
	FString CurrentThoughtText;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OrientationSmoothingFactor = 0.1f;
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	TArray<FVector> LatestLidarPoints;
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	UWorld* CachedWorld = nullptr;
	
	void UpdateState(const FVector& NewPosition, const FQuat& NewOrientation, const FVector& NewLinearVelocity, const FVector& NewAngularVelocity);
	void BeginSoftStop(float InDuration = -1.0f);
	void CancelSoftStop();
	float GetMovementSpeedScale() const;
	bool IsMovementFrozen() const;

	// Transfer wealth back to a CrowdAgent through the economy subsystem as repayment.
	UFUNCTION(BlueprintCallable, Category = "TongSim|Economy")
	FCrowdMoneyTransferResult RepayMoneyToCrowdAgent(ATongSimCrowdAgent* CrowdAgent, float Amount);
	
	// Submit asynchronous traces for this frame without blocking.
	void SubmitAsyncLidarTraces(const FVector& AgentPosition, TMap<int32, ATongSimVRCharacterAgent*>& ManagedAgents);
	
	// Read the previous frame's trace results into LatestLidarPoints.
	void FetchAsyncResults();
	
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void UpdateDialogState(const FDialogState& DS);

	// The owning client requests venue snapshots through a server RPC; results return through a client RPC.
	// MaxBulletinMessages is ignored; retained for existing blueprint pins and RPC compatibility.
	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	void RequestVenueSnapshot(ATongSimVenueAgent* Venue, int32 MaxBulletinMessages = 10);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void RequestVenueConsume(ATongSimVenueAgent* Venue, float Quantity = 1.0f, float TauSimSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void RequestVenueWork(ATongSimVenueAgent* Venue, float TauSimSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void RequestVenueRest(ATongSimVenueAgent* Venue, float TauSimSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void RequestVenueWait(ATongSimVenueAgent* Venue, float TauSimSeconds = 0.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	FVenueAgentGrpcSnapshot LastReceivedVenueSnapshot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TongSim|LLM")
	TObjectPtr<ATongSimVenueAgent> LastReceivedVenueSnapshotVenue = nullptr;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|LLM")
	FOnTongSimVRCharacterVenueSnapshotReceived OnVenueSnapshotReceived;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TongSim|Interaction")
	FVenueInteractionResult LastReceivedVenueInteractionResult;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TongSim|Interaction")
	TObjectPtr<ATongSimVenueAgent> LastReceivedVenueInteractionVenue = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TongSim|Interaction")
	EVenueResidentActionType LastReceivedVenueInteractionActionType = EVenueResidentActionType::Idle;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction")
	FOnTongSimVRCharacterVenueInteractionResultReceived OnVenueInteractionResultReceived;

	UFUNCTION(BlueprintCallable, Category = "TongSim|State")
	void SetResidentActionState(EResidentActionState NewActionState);

	UFUNCTION(BlueprintPure, Category = "TongSim|State")
	EResidentActionState GetResidentActionState() const;

	// Stable state codes: 0=Idle, 1=Moving, 2=Consume, 3=Work, 4=Rest.
	UFUNCTION(BlueprintPure, Category = "TongSim|State")
	int32 GetResidentActionStateCode() const;

	UFUNCTION(BlueprintCallable, Category = "TongSim|State")
	void ApplyAutomaticNeedDecay(float DeltaSimHours);

	UFUNCTION(BlueprintCallable, Category = "TongSim|State")
	void ApplyDefaultAutoDecaySettingsForCurrentType();

	UFUNCTION()
	void HandleSimTimeUpdated(const FSimDateTime& NewTime);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Movement")
	void SyncMovementSpeedLimit();

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "IsWork"))
	FOnTongSimCrowdInteractionEvent OnIsWork;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "WorkEnd"))
	FOnTongSimCrowdInteractionEndEvent OnWorkEnd;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "IsConsume"))
	FOnTongSimCrowdInteractionEvent OnIsConsume;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "ConsumeEnd"))
	FOnTongSimCrowdInteractionEndEvent OnConsumeEnd;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "IsSit"))
	FOnTongSimCrowdInteractionEvent OnIsSit;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "SitEnd"))
	FOnTongSimCrowdInteractionEndEvent OnSitEnd;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "Sleep"))
	FOnTongSimCrowdInteractionEvent OnSleep;

	UPROPERTY(BlueprintAssignable, Category = "TongSim|Interaction", meta = (DisplayName = "SleepEnd"))
	FOnTongSimCrowdInteractionEndEvent OnSleepEnd;

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerIsWorkEvent(AActor* InteractionObject)
	{
		OnIsWork.Broadcast(InteractionObject);
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerWorkEndEvent();

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerIsConsumeEvent(AActor* InteractionObject)
	{
		OnIsConsume.Broadcast(InteractionObject);
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerConsumeEndEvent();

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerIsSitEvent(AActor* InteractionObject)
	{
		OnIsSit.Broadcast(InteractionObject);
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerSitEndEvent();

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerSleepEvent(AActor* InteractionObject)
	{
		OnSleep.Broadcast(InteractionObject);
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerSleepEndEvent();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	TWeakObjectPtr<ATongSimTimeManager> TimeManagerCache;

	UFUNCTION(Server, Reliable)
	void ServerRequestVenueSnapshot(ATongSimVenueAgent* Venue, int32 MaxBulletinMessages);

	UFUNCTION(Client, Reliable)
	void ClientReceiveVenueSnapshot(ATongSimVenueAgent* Venue, const FVenueAgentGrpcSnapshot& Snapshot);

	UFUNCTION(Server, Reliable)
	void ServerRequestVenueInteraction(
		ATongSimVenueAgent* Venue,
		EVenueResidentActionType ActionType,
		float Quantity,
		float TauSimSeconds);

	UFUNCTION(Client, Reliable)
	void ClientReceiveVenueInteractionResult(
		ATongSimVenueAgent* Venue,
		EVenueResidentActionType ActionType,
		const FVenueInteractionResult& Result);

	UFUNCTION(Client, Reliable)
	void ClientNotifyWorkEndEvent();

	UFUNCTION(Client, Reliable)
	void ClientNotifyConsumeEndEvent();

	UFUNCTION(Client, Reliable)
	void ClientNotifySitEndEvent();

	UFUNCTION(Client, Reliable)
	void ClientNotifySleepEndEvent();

	// Last simulation timestamp settled for decay; negative means the baseline is uninitialized.
	int64 LastDecaySimTimestampSeconds = -1;

	// Last handled manual time revision, distinguishing clock restoration from natural advancement.
	uint64 LastObservedManualTimeSetSerial = 0;
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	float MaxLidarDistance = 1000.0f;
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	int32 NumLasers = 24;
	
	// Previous frame's async trace handles, queried on the next frame.
	TArray<FTraceHandle> PendingTraceHandles;

	void ApplyVenueSnapshotResponse(ATongSimVenueAgent* Venue, const FVenueAgentGrpcSnapshot& Snapshot);
	void ApplyVenueInteractionResponse(
		ATongSimVenueAgent* Venue,
		EVenueResidentActionType ActionType,
		const FVenueInteractionResult& Result);
	void BroadcastWorkEndEventLocally();
	void BroadcastConsumeEndEventLocally();
	void BroadcastSitEndEventLocally();
	void BroadcastSleepEndEventLocally();
	FVenueInteractionResult ExecuteVenueInteractionAction(
		ATongSimVenueAgent* Venue,
		EVenueResidentActionType ActionType,
		float Quantity,
		float TauSimSeconds);
	
	UPROPERTY(EditAnywhere, Category="Mesh Path")
	TMap<ECharacterSkin,FString> MeshPathMap={
		{ECharacterSkin::Liqiuyue,TEXT("/Game/Characters/Liqiuyue/Liqiuyue.Liqiuyue")},
		{ECharacterSkin::Liuhaoxuan,TEXT("/Game/Characters/Liuhaoxuan/Liuhaoxuan.Liuhaoxuan")},
		{ECharacterSkin::Liuhaoyu,TEXT("/Game/Characters/Liuhaoxuan/Liuhaoyu.Liuhaoyu")},
		{ECharacterSkin::Liyuxia,TEXT("/Game/Characters/Liyuxia/Liyuxia_kuzi_160cm.Liyuxia_kuzi_160cm")},
		{ECharacterSkin::Nainai,TEXT("/Game/Characters/Nainai/Nainai.Nainai")},
		{ECharacterSkin::Shenxin,TEXT("/Game/Characters/Shenxin/shenxin_170cm.shenxin_170cm")},
		{ECharacterSkin::Weiguo,TEXT("/Game/Characters/Weiguo/Weiguo_V01.Weiguo_V01")},
		{ECharacterSkin::Yanzihan,TEXT("/Game/Characters/Yanzihan/Yanzihan.Yanzihan")},
		{ECharacterSkin::Yanzihao,TEXT("/Game/Characters/Yanzihao/Yanzihao.Yanzihao")},
		{ECharacterSkin::Yeye,TEXT("/Game/Characters/Yeye/Yeye_170cm.Yeye_170cm")},
		{ECharacterSkin::Zhanghaoran,TEXT("/Game/Characters/Zhanghaoran/Zhanghaoran_170cm.Zhanghaoran_170cm")},
		{ECharacterSkin::Zhaoyuhang,TEXT("/Game/Characters/Zhaoyuhang/Zhaoyuhang.Zhaoyuhang")},
		{ECharacterSkin::NPC,TEXT("/Game/Characters/LowPolygon/lowpolygon_Men.lowpolygon_Men")}

	};
	
	UPROPERTY(EditAnywhere, Category="AnimBP Path")
	TMap<ECharacterSkin,FString> AnimBPPathMap = {
		{ECharacterSkin::Liqiuyue,TEXT("/Game/Characters/Liqiuyue/ABP_Liqiuyue.ABP_Liqiuyue")},
		{ECharacterSkin::Liuhaoxuan,TEXT("/Game/Characters/Liuhaoxuan/ABP_Liuhaoxuan.ABP_Liuhaoxuan")},
		{ECharacterSkin::Liuhaoyu,TEXT("/Game/Characters/Liuhaoxuan/ABP_Liuhaoyu.ABP_Liuhaoyu")},
		{ECharacterSkin::Liyuxia,TEXT("/Game/Characters/Liyuxia/ABP_Liyuxia.ABP_Liyuxia")},
		{ECharacterSkin::Nainai,TEXT("/Game/Characters/Nainai/ABP_Nainai.ABP_Nainai")},
		{ECharacterSkin::Shenxin,TEXT("/Game/Characters/Shenxin/ABP_Shenxin.ABP_Shenxin")},
		{ECharacterSkin::Weiguo,TEXT("/Game/Characters/Weiguo/ABP_Weiguo.ABP_Weiguo")},
		{ECharacterSkin::Yanzihan,TEXT("/Game/Characters/Yanzihan/ABP_Yanzihan.ABP_Yanzihan")},
		{ECharacterSkin::Yanzihao,TEXT("/Game/Characters/Yanzihao/ABP_Yanzihao.ABP_Yanzihao")},
		{ECharacterSkin::Yeye,TEXT("/Game/Characters/Yeye/ABP_Yeye.ABP_Yeye")},
		{ECharacterSkin::Zhanghaoran,TEXT("/Game/Characters/Zhanghaoran/ABP_Zhanghaoran.ABP_Zhanghaoran")},
		{ECharacterSkin::Zhaoyuhang,TEXT("/Game/Characters/Zhaoyuhang/ABP_Zhaoyuhang.ABP_Zhaoyuhang")},
		{ECharacterSkin::NPC,TEXT("/Game/Characters/Shenxin/ABP_NPC.ABP_NPC")}
	};
	
	UPROPERTY(EditAnywhere, Category="NPC Materials")
	TArray<FString> NPCMatPaths = {
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_01.MI_LowPolygon_01"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_02.MI_LowPolygon_02"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_03.MI_LowPolygon_03"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_04.MI_LowPolygon_04"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_05.MI_LowPolygon_05"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_06.MI_LowPolygon_06"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_07.MI_LowPolygon_07"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_08.MI_LowPolygon_08"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_09.MI_LowPolygon_09"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_10.MI_LowPolygon_10"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_11.MI_LowPolygon_11"),
		TEXT("/Game/Characters/LowPolygon/Materials/MI_LowPolygon_12.MI_LowPolygon_12"),
	};
	
	UFUNCTION()
	void OnRep_InitData();
	
private:
	void ApplyInitData();
	bool TryBindSimTimeManager();
	void UnbindSimTimeManager();
	static int64 ToSimTimestampSeconds(const FSimDateTime& SimTime);
	
private:
	UPROPERTY(ReplicatedUsing=OnRep_InitData)	FTongSimAgentInitData InitData;
	float SoftStopElapsed = 0.0f;
	float PreviousSoftStopScale = 1.0f;
	FVector TargetPositionCache = FVector::ZeroVector;
	FQuat TargetOrientationCache = FQuat::Identity;
	FVector TargetLinearVelocityCache = FVector::ZeroVector;
	FVector TargetAngularVelocityCache = FVector::ZeroVector;

	// Prevent duplicate initialization from BeginPlay and OnRep.
	bool bInitApplied = false;
	
public:	
	virtual void Tick(float DeltaTime) override;

	// Called by manager / grpc side to push LLM text to this agent instance.
	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	void LLMSpeak(const FString& InText)
	{
		LLMSpeakEvent(InText);
	}
	UFUNCTION(BlueprintImplementableEvent, Category = "TongSim|LLM")
	void LLMSpeakEvent(const FString& InText);

	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	void LLMRejectDialog(const FString& InReason)
	{
		LLMRejectDialogEvent(InReason);
	}
	UFUNCTION(BlueprintImplementableEvent, Category = "TongSim|LLM")
	void LLMRejectDialogEvent(const FString& InReason);

	UFUNCTION(BlueprintCallable, Category = "TongSim|LLM")
	void LLMAcceptDialog(const FString& InReason)
	{
		LLMAcceptDialogEvent(InReason);
	}
	UFUNCTION(BlueprintImplementableEvent, Category = "TongSim|LLM")
	void LLMAcceptDialogEvent(const FString& InReason);
	
	FQuat PreviousOrientation;
	
	int GetNPCMatNum();
};
