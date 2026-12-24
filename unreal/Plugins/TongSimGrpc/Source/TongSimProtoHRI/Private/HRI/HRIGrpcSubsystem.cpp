#include "HRI/HRIGrpcSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "EngineUtils.h"
#include "JsonObjectConverter.h"
#include "Engine/LevelStreaming.h"
#include "GameFramework/Info.h"
#include "Kismet/GameplayStatics.h"
#include "TongSimCrowdManager.h"
#include "TongSimEconomySubsystem.h"
#include "TongSimResidentZoneSensorComponent.h"
#include "TongSimTimeManager.h"
#include "TongSimVenueManager.h"
#include "Async/TaskGraphInterfaces.h"
#include "TSGrpcSubsystem.h"
#include <tongsim_lite_protobuf/demo_rl.pb.h>

using namespace tongos;

UHRIGrpcSubsystem* UHRIGrpcSubsystem::Instance = nullptr;
ATongSimTimeManager* UHRIGrpcSubsystem::CachedTimeManager = nullptr;

namespace HRIServiceHelpers
{
	void WriteHealthCare(const FResidentCareState& State, tongsim_lite::hri::AgentState* Output)
	{
		if (!State.bEnabled) return;
		auto* Care = Output->mutable_health_care();
		Care->set_episode(State.Episode);
		Care->set_phase(State.Phase == EResidentCarePhase::AwaitingAid ? "awaiting_aid" :
			State.Phase == EResidentCarePhase::InCare ? "in_care" : "active");
		Care->set_onset_at(State.OnsetAt);
		Care->set_admitted_at(State.AdmittedAt);
		Care->set_recovered_at(State.RecoveredAt);
		Care->set_helper_id(State.HelperId);
		Care->set_care_site(TCHAR_TO_UTF8(*State.CareSite));
		Care->set_assisting_until(State.AssistingUntil);
		Care->set_accompanied(State.bAccompanied);
		Care->set_getting_up(State.bGettingUp);
		auto* Location = Care->mutable_onset_location();
		Location->set_x(State.OnsetLocation.X);
		Location->set_y(State.OnsetLocation.Y);
		Location->set_z(State.OnsetLocation.Z);
	}
	void WriteEmployment(const FCrowdAgentState& State, tongsim_lite::hri::ResidentEmployment* Employment)
	{
		Employment->set_venue_id(TCHAR_TO_UTF8(*State.EmploymentVenueId));
		Employment->set_venue_name(TCHAR_TO_UTF8(*State.EmploymentVenueName));
		Employment->set_seeking_work(State.bSeekingEmployment);
		Employment->set_decay_multiplier(State.AutomaticNeedDecayMultiplier);
		if (State.Job != ETongSimRoleId::None)
		{
			const FString Job = StaticEnum<ETongSimRoleId>()->GetNameStringByValue(static_cast<int64>(State.Job));
			Employment->set_job(TCHAR_TO_UTF8(*Job));
		}
	}

	void RunOnGameThread(TFunction<void()> Operation)
	{
		if (IsInGameThread())
		{
			Operation();
			return;
		}
		FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
			MoveTemp(Operation), TStatId(), nullptr, ENamedThreads::GameThread);
		FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	}

	/* ---------- GUID <-> bytes (LE) ---------- */

	void FGuidToBytesLE(const FGuid& G, uint8 Out[16])
	{
		const uint32 Parts[4] = {
			static_cast<uint32>(G.A), static_cast<uint32>(G.B),
			static_cast<uint32>(G.C), static_cast<uint32>(G.D)
		};
		for (int i = 0; i < 4; ++i)
		{
			const uint32 v = Parts[i];
			Out[i * 4 + 0] = static_cast<uint8>(v & 0xFF);
			Out[i * 4 + 1] = static_cast<uint8>((v >> 8) & 0xFF);
			Out[i * 4 + 2] = static_cast<uint8>((v >> 16) & 0xFF);
			Out[i * 4 + 3] = static_cast<uint8>((v >> 24) & 0xFF);
		}
	}

	bool BytesLEToFGuid(const uint8 In[16], FGuid& Out)
	{
		auto ReadLE32 = [](const uint8* p) -> uint32
		{
			return (uint32)p[0] | ((uint32)p[1] << 8) | ((uint32)p[2] << 16) | ((uint32)p[3] << 24);
		};
		const uint32 A = ReadLE32(In + 0);
		const uint32 B = ReadLE32(In + 4);
		const uint32 C = ReadLE32(In + 8);
		const uint32 D = ReadLE32(In + 12);
		Out = FGuid((int32)A, (int32)B, (int32)C, (int32)D);
		return Out.IsValid();
	}

	/* ---------- World & Level ---------- */

	UWorld* GetGameWorld()
	{
		if (!GEngine) return nullptr;
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			if (Ctx.WorldType == EWorldType::Game || Ctx.WorldType == EWorldType::PIE)
			{
				return Ctx.World();
			}
		}
		return nullptr;
	}

	bool IsWorldFullyLoaded(UWorld* World)
	{
		if (!World) return false;

		if (!World->PersistentLevel || !World->PersistentLevel->bIsVisible)
			return false;

		const TArray<ULevelStreaming*>& StreamingLevels = World->GetStreamingLevels();
		for (const ULevelStreaming* LS : StreamingLevels)
		{
			if (!LS) continue;
			if (!LS->HasLoadedLevel() || !LS->IsLevelVisible())
				return false;
		}

		if (!World->AreActorsInitialized())
			return false;

		return true;
	}

	/* ---------- Proto <-> UE Types ---------- */

	FVector FromProtoVector3f(const tongsim_lite::common::Vector3f& V)
	{
		return FVector(static_cast<double>(V.x()),
		               static_cast<double>(V.y()),
		               static_cast<double>(V.z()));
	}

	tongsim_lite::common::Vector3f ToProtoVector3f(const FVector& V)
	{
		tongsim_lite::common::Vector3f P;
		P.set_x(static_cast<float>(V.X));
		P.set_y(static_cast<float>(V.Y));
		P.set_z(static_cast<float>(V.Z));
		return P;
	}

	FRotator FromProtoRotatorf(const tongsim_lite::common::Rotatorf& R)
	{
		// UE rotations: Pitch(Y), Yaw(Z), Roll(X), in degrees.
		return FRotator(R.pitch_deg(), R.yaw_deg(), R.roll_deg());
	}

	tongsim_lite::common::Rotatorf ToProtoRotatorf(const FRotator& R)
	{
		tongsim_lite::common::Rotatorf Out;
		Out.set_roll_deg(R.Roll);
		Out.set_pitch_deg(R.Pitch);
		Out.set_yaw_deg(R.Yaw);
		return Out;
	}

	FTransform FromProtoTransform(const tongsim_lite::common::Transform& T)
	{
		const FVector Loc = FromProtoVector3f(T.location());
		const FRotator Rot = FromProtoRotatorf(T.rotation());
		const FVector Scl = FromProtoVector3f(T.scale());
		return FTransform(Rot, Loc, Scl);
	}

	tongsim_lite::common::Transform ToProtoTransform(const FTransform& T)
	{
		tongsim_lite::common::Transform Out;
		*Out.mutable_location() = ToProtoVector3f(T.GetLocation());
		*Out.mutable_rotation() = ToProtoRotatorf(T.Rotator());
		*Out.mutable_scale() = ToProtoVector3f(T.GetScale3D());
		return Out;
	}

	/* ---------- Object & State ---------- */

	void FillObjectInfo(const FGuid& Guid, const AActor* Actor, tongsim_lite::object::ObjectInfo& OutInfo)
	{
		uint8 GuidBytes[16] = {0};
		FGuidToBytesLE(Guid, GuidBytes);
		OutInfo.mutable_id()->set_guid(reinterpret_cast<const char*>(GuidBytes), 16);

		const FString NameStr = Actor ? Actor->GetName() : TEXT("None");
		OutInfo.set_name(TCHAR_TO_UTF8(*NameStr));

		const UClass* Cls = Actor ? Actor->GetClass() : nullptr;
		const FString ClassPath = Cls ? Cls->GetPathName() : TEXT("None");
		OutInfo.set_class_path(TCHAR_TO_UTF8(*ClassPath));
	}

	void FillActorState(const FGuid& Guid, const AActor* Actor, tongsim_lite::demo_rl::ActorState& OutState)
	{
		if (!Actor) return;

		FillObjectInfo(Guid, Actor, *OutState.mutable_object_info());

		if (Actor->IsA(AInfo::StaticClass()))
		{
			return;
		}

		const FVector Loc = Actor->GetActorLocation();
		const FVector Fwd = Actor->GetActorForwardVector().GetSafeNormal();
		const FVector Rgt = Actor->GetActorRightVector().GetSafeNormal();

		*OutState.mutable_location() = ToProtoVector3f(Loc);
		*OutState.mutable_unit_forward_vector() = ToProtoVector3f(Fwd);
		*OutState.mutable_unit_right_vector() = ToProtoVector3f(Rgt);

		const FBox B = Actor->GetComponentsBoundingBox(/*bNonColliding=*/true);
		auto* Box = OutState.mutable_bounding_box();
		*Box->mutable_min_vertex() = ToProtoVector3f(B.Min);
		*Box->mutable_max_vertex() = ToProtoVector3f(B.Max);

		FString TagStr;
		if (Actor->Tags.Num() > 0)
		{
			TagStr = Actor->Tags[0].ToString();
		}
		OutState.set_tag(TCHAR_TO_UTF8(*TagStr));

		float Speed = Actor->GetVelocity().Size();
		OutState.set_current_speed(Speed);
	}

	bool ObjectIdToGuid(const tongsim_lite::object::ObjectId& Id, FGuid& OutGuid)
	{
		const std::string& Buf = Id.guid();
		if (Buf.size() != 16) return false;
		return BytesLEToFGuid(reinterpret_cast<const uint8*>(Buf.data()), OutGuid);
	}

	AActor* FindActorByObjectId(const tongsim_lite::object::ObjectId& Id)
	{
		UTSGrpcSubsystem* GrpcSubsystem = UTSGrpcSubsystem::GetInstance();
		if (!GrpcSubsystem) return nullptr;

		FGuid G;
		if (!ObjectIdToGuid(Id, G)) return nullptr;

		const TMap<FGuid, TWeakObjectPtr<AActor>>& Map = GrpcSubsystem->GetIdToActorMap();
		if (const TWeakObjectPtr<AActor>* Found = Map.Find(G))
		{
			return Found->Get();
		}
		return nullptr;
	}

	int32 ClampProfileLevel(int32 Value)
	{
		return FMath::Clamp(Value, 1, 5);
	}

	float ClampMotivationValue(float Value)
	{
		return FMath::Clamp(Value, 0.0f, 1.0f);
	}

	ETongSimRoleId RoleIdFromString(const FString& Role)
	{
		FString NormalizedRole;
		const FString TrimmedRole = Role.TrimStartAndEnd().ToLower();

		for (const TCHAR Char : TrimmedRole)
		{
			if (FChar::IsAlnum(Char))
			{
				NormalizedRole.AppendChar(Char);
			}
		}

		if (NormalizedRole.IsEmpty())
		{
			return ETongSimRoleId::None;
		}

		static const TMap<FString, ETongSimRoleId> RoleMap = {
			{TEXT("fruitseller"), ETongSimRoleId::FruitSeller},
			{TEXT("storecashier"), ETongSimRoleId::StoreCashier},
			{TEXT("checkoutstaff"), ETongSimRoleId::CheckoutStaff},
			{TEXT("inventorystaff"), ETongSimRoleId::InventoryStaff},
			{TEXT("barista"), ETongSimRoleId::Barista},
			{TEXT("restaurantcook"), ETongSimRoleId::RestaurantCook},
			{TEXT("restaurantwaiter"), ETongSimRoleId::RestaurantWaiter},
			{TEXT("grillcook"), ETongSimRoleId::GrillCook},
			{TEXT("skewerwaiter"), ETongSimRoleId::SkewerWaiter},
			{TEXT("noodlecook"), ETongSimRoleId::NoodleCook},
			{TEXT("noodleshopwaiter"), ETongSimRoleId::NoodleshopWaiter},
			{TEXT("massagestaff"), ETongSimRoleId::MassageStaff},
			{TEXT("pharmacist"), ETongSimRoleId::Pharmacist},
			{TEXT("officestaff"), ETongSimRoleId::OfficeStaff},
			{TEXT("programmer"), ETongSimRoleId::Programmer},
			{TEXT("officemanager"), ETongSimRoleId::OfficeManager},
			{TEXT("gardener"), ETongSimRoleId::Gardener},
			{TEXT("parkpatrolstaff"), ETongSimRoleId::ParkPatrolStaff},
			{TEXT("receptionist"), ETongSimRoleId::Receptionist},
			{TEXT("hotelstaff"), ETongSimRoleId::HotelStaff},
			{TEXT("doctor"), ETongSimRoleId::Doctor},
			{TEXT("nurse"), ETongSimRoleId::Nurse},
			{TEXT("repairtechnician"), ETongSimRoleId::RepairTechnician},
			{TEXT("parcelsorter"), ETongSimRoleId::ParcelSorter},
			{TEXT("salesconsultant"), ETongSimRoleId::SalesConsultant},
			{TEXT("eventstaff"), ETongSimRoleId::EventStaff},
			{TEXT("student"), ETongSimRoleId::Student},
			{TEXT("teacher"), ETongSimRoleId::Teacher},
			{TEXT("vocationalstudent"), ETongSimRoleId::VocationalStudent},
			{TEXT("vocationalteacher"), ETongSimRoleId::VocationalTeacher},
			{TEXT("basketballplayer"), ETongSimRoleId::BasketballPlayer},
		};

		if (const ETongSimRoleId* FoundRole = RoleMap.Find(NormalizedRole))
		{
			return *FoundRole;
		}

		UE_LOG(LogTemp, Warning, TEXT("Unknown agent role '%s'; using None."), *Role);
		return ETongSimRoleId::None;
	}

	ETongSimSkillId SkillIdFromString(const FString& Skill)
	{
		const FString NormalizedSkill = Skill.TrimStartAndEnd();
		if (NormalizedSkill.IsEmpty())
		{
			return ETongSimSkillId::Others;
		}

		if (const UEnum* SkillEnum = StaticEnum<ETongSimSkillId>())
		{
			const int64 SkillValue = SkillEnum->GetValueByNameString(NormalizedSkill);
			if (SkillValue != INDEX_NONE)
			{
				return static_cast<ETongSimSkillId>(SkillValue);
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("Unknown agent skill '%s'; using Others."), *Skill);
		return ETongSimSkillId::Others;
	}

	FResidentAbilityProfile FromProtoAbilityProfile(const tongsim_lite::hri::AgentAbilityProfile& Profile)
	{
		FResidentAbilityProfile Out;
		Out.PhysicalAbility = ClampProfileLevel(Profile.physical());
		Out.CognitiveAbility = ClampProfileLevel(Profile.cognitive());
		Out.SocialAbility = ClampProfileLevel(Profile.social());
		Out.ServiceAbility = ClampProfileLevel(Profile.service());
		Out.ProfessionalAbility = Profile.professional();
		Out.Creativity = ClampProfileLevel(Profile.creativity());
		Out.Skill = SkillIdFromString(UTF8_TO_TCHAR(Profile.skill().c_str()));
		return Out;
	}

	FResidentMotivationProfile FromProtoMotivationProfile(const tongsim_lite::hri::AgentMotivationProfile& Profile)
	{
		FResidentMotivationProfile Out;
		Out.WorkLifeBalance = ClampMotivationValue(Profile.work_life_balance());
		Out.Curiosity = ClampMotivationValue(Profile.curiosity());
		Out.SocialTendency = ClampMotivationValue(Profile.social_tendency());
		Out.PrestigeMotivation = ClampMotivationValue(Profile.prestige_motivation());
		Out.SelfActualization = ClampMotivationValue(Profile.self_actualization());
		Out.SocialContribution = ClampMotivationValue(Profile.social_contribution());
		return Out;
	}

	/* ---------- Tag Conveniences ---------- */
	FName RLAgentName = FName(TEXT("RL_Agent"));
	FName RLFloorName = FName(TEXT("RL_Floor"));
}

void UHRIGrpcSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FWorldDelegates::OnPostWorldInitialization.AddUObject(this, &ThisClass::HandlePostWorldInit);
	Instance = this;
}

void UHRIGrpcSubsystem::Deinitialize()
{
	Instance = nullptr;
	FWorldDelegates::OnPostWorldInitialization.RemoveAll(this);
	Super::Deinitialize();
}

void UHRIGrpcSubsystem::Tick(float DeltaTime)
{
}

void UHRIGrpcSubsystem::HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS)
{
	UTSGrpcSubsystem* GrpcSubsystem = UTSGrpcSubsystem::GetInstance();
	if (!IsValid(GrpcSubsystem))
	{
		return;
	}

	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/SpawnAgent", &ThisClass::SpawnAgent);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/RequestHealthAid", &ThisClass::RequestHealthAid);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/DeleteAgent", &ThisClass::DeleteAgent);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/UpdateAgentGoal", &ThisClass::UpdateAgentGoal);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/UpdateAgentLongTermGoal",
	                                    &ThisClass::UpdateAgentLongTermGoal);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/GetSimTime", &ThisClass::GetSimTime);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/GetAgentState", &ThisClass::GetAgentState);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/GetAllAgentState", &ThisClass::GetAllAgentState);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/RestoreTownCheckpoint", &ThisClass::RestoreTownCheckpoint);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/SetSimTime", &ThisClass::SetSimTime);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/SetSimTimePause", &ThisClass::SetSimTimePause);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/LLMSpeak", &ThisClass::LLMSpeak);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/UpdateNpcMessageDisplay", &ThisClass::UpdateNpcMessageDisplay);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/LLMReject", &ThisClass::LLMReject);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/LLMAccept", &ThisClass::LLMAccept);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/StopMove", &ThisClass::StopMove);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/StayAndDoSomething",
	                                    &ThisClass::StayAndDoSomething);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/LendMoneyToVRCharacter",
	                                    &ThisClass::LendMoneyToVRCharacter);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/GetAgentAreaSnapshot",
	                                    &ThisClass::GetAgentAreaSnapshot);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/UpdateVenueDecision",
	                                    &ThisClass::UpdateVenueDecision);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/ApplyVenueEconomyDecision",
	                                    &ThisClass::ApplyVenueEconomyDecision);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/StartVenuePromotion",
	                                    &ThisClass::StartVenuePromotion);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/SettleEconomicTransaction",
	                                    &ThisClass::SettleEconomicTransaction);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/GetVenueDecisionPromptById",
	                                    &ThisClass::GetVenueDecisionPromptById);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/DlgRequest", &ThisClass::DlgRequest);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/DlgReject", &ThisClass::DlgReject);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/DlgAccept", &ThisClass::DlgAccept);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/DlgMessage", &ThisClass::DlgMessage);
	GrpcSubsystem->RegisterUnaryHandler("/tongsim_lite.hri.HRIService/DlgEnd", &ThisClass::DlgEnd);

	AActor* FoundActor = UGameplayStatics::GetActorOfClass(GetWorld(), ATongSimTimeManager::StaticClass());
	CachedTimeManager = Cast<ATongSimTimeManager>(FoundActor);
}

tongos::ResponseStatus UHRIGrpcSubsystem::SpawnAgent(tongsim_lite::hri::AgentSpawnRequest& Request,
                                                     tongsim_lite::hri::AgentSpawnResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}
	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	FTongSimAgentSpawnParams Params;
	Params.bRandomSpawnInCircle = Request.sample_position();
	Params.SpawnTransform = HRIServiceHelpers::FromProtoTransform(Request.transform());;
	Params.AgentId = Request.agent_id();
	Params.Name = UTF8_TO_TCHAR(Request.name().c_str());

	Params.Skin = Request.skin();
	Params.Type = Request.type();
	Params.GroupId = Request.group_id();
	Params.GoalForceFactor = Request.goal_force_factor();
	Params.OtherForceFactor = Request.other_force_factor();
	Params.Job = HRIServiceHelpers::RoleIdFromString(UTF8_TO_TCHAR(Request.role().c_str()));
	if (Request.education_level() > 0)
	{
		Params.EducationLevel = HRIServiceHelpers::ClampProfileLevel(Request.education_level());
	}
	if (Request.has_ability_profile())
	{
		Params.AbilityProfile = HRIServiceHelpers::FromProtoAbilityProfile(Request.ability_profile());
	}
	if (Request.has_motivation_profile())
	{
		Params.MotivationProfile = HRIServiceHelpers::FromProtoMotivationProfile(Request.motivation_profile());
	}
	Params.MBTI = UTF8_TO_TCHAR(Request.mbti().c_str());
	Params.LongTermGoal = UTF8_TO_TCHAR(Request.long_term_goal().c_str());
	Params.bAutonomousEmployment = Request.autonomous_employment();
	if (Request.has_resident_decay())
	{
		const auto& Policy = Request.resident_decay();
		for (const float Value : {Policy.energy_per_hour(), Policy.mood_per_hour(), Policy.wealth_per_hour(),
			Policy.moving_energy_per_hour(), Policy.moving_mood_per_hour(), Policy.depleted_health_per_hour(),
			Policy.unemployed_multiplier()})
		{
			if (!FMath::IsFinite(Value) || Value < 0)
				return tongos::ResponseStatus(grpc::StatusCode::INVALID_ARGUMENT, "Invalid resident decay rate.");
		}
		if (Policy.interval_sim_seconds() < 1)
			return tongos::ResponseStatus(grpc::StatusCode::INVALID_ARGUMENT, "Invalid resident decay interval.");
		FResidentAutoDecaySettings& Decay = Params.EnvironmentDecay.Emplace();
		Decay.bEnableAutomaticDecay = Policy.enabled();
		Decay.BaseEnergyDecayPerSimHour = Policy.energy_per_hour();
		Decay.BaseMoodDecayPerSimHour = Policy.mood_per_hour();
		Decay.BaseWealthDecayPerSimHour = Policy.wealth_per_hour();
		Decay.MovingExtraEnergyDecayPerSimHour = Policy.moving_energy_per_hour();
		Decay.MovingExtraMoodDecayPerSimHour = Policy.moving_mood_per_hour();
		Decay.ZeroNeedHealthDecayPerSimHour = Policy.depleted_health_per_hour();
		Decay.UnemployedMultiplier = Policy.unemployed_multiplier();
		Decay.IntervalSimSeconds = Policy.interval_sim_seconds();
	}
	if (Request.has_health_care())
	{
		const auto& Care = Request.health_care();
		if (Care.patrol_delay_sim_seconds() <= 0 || Care.treatment_sim_seconds() <= 0 ||
			Care.aid_duration_sim_seconds() <= 0 || !FMath::IsFinite(Care.discharge_health()) ||
			Care.discharge_health() <= 0 || Care.discharge_health() > 100 ||
			!FMath::IsFinite(Care.witness_radius_cm()) || Care.witness_radius_cm() <= 0)
			return tongos::ResponseStatus(grpc::StatusCode::INVALID_ARGUMENT, "Invalid health care policy.");
		Params.CarePolicy = {true, Care.resident_aid_enabled(), Care.patrol_delay_sim_seconds(),
			Care.treatment_sim_seconds(), Care.discharge_health(), Care.witness_radius_cm(), Care.aid_duration_sim_seconds()};
	}

	const tongsim_lite::hri::ExistenceState& ExistenceState = Request.existence_state();
	Params.States.Energy.CurrentValue = ExistenceState.energy_value();
	Params.States.Mood.CurrentValue = ExistenceState.mood_value();
	Params.States.Wealth.CurrentValue = ExistenceState.wealth_value();
	Params.States.Health.CurrentValue = ExistenceState.health_value();
	Params.States.Reputation.CurrentValue = ExistenceState.reputation_value();
	UE_LOG(LogTemp, Warning, TEXT("SpawnAgent (%.3f, %.3f, %.3f, %.3f)"), Params.States.Energy.CurrentValue,
	       Params.States.Mood.CurrentValue, Params.States.Wealth.CurrentValue, Params.States.Health.CurrentValue);
	//Params.Skin, Params.Type, Params.GroupId);

	if (Request.reuse_resident())
	{
		bool bFound = false;
		HRIServiceHelpers::RunOnGameThread([&]()
		{
			auto* Resident = AgentManager->FindManagedAgentById(Params.AgentId);
			if (!IsValid(Resident)) return;
			bFound = true;
			if ((Resident->HealthCare.Phase != EResidentCarePhase::Active || Resident->HealthCare.AssistingUntil) &&
				!(Resident->CarePolicy == Params.CarePolicy))
			{
				Response.set_message("An ongoing care episode uses a different policy.");
				return;
			}
			Resident->CarePolicy = Params.CarePolicy;
			Resident->HealthCare.bEnabled = Params.CarePolicy.bEnabled;
			Resident->SetEnvironmentDecay(Params.EnvironmentDecay);
			Response.set_resident_environment_supported(true);
			Response.set_success(true);
			Response.set_health_care_enabled(Resident->CarePolicy.bEnabled);
			Response.set_message("Reattached to the existing resident.");
		});
		if (bFound) return tongos::ResponseStatus::OK;
	}
	const bool bSpawned = AgentManager->GRPC_SpawnOneCrowdAgent(Params);
	Response.set_success(bSpawned);
	Response.set_resident_environment_supported(bSpawned);
	Response.set_health_care_enabled(bSpawned && Params.CarePolicy.bEnabled);
	Response.set_message(bSpawned ? "SpawnAgent succeeded." : "SpawnAgent failed.");

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::DeleteAgent(
	tongsim_lite::hri::DeleteAgentRequest& Request,
	tongsim_lite::hri::DeleteAgentResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const int32 AgentId = Request.agent_id();
	const bool bDeleted = AgentManager->GRPC_DeleteCrowdAgent(AgentId);

	Response.set_success(bDeleted);
	Response.set_message(bDeleted ? "DeleteAgent succeeded." : "DeleteAgent failed.");

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::UpdateAgentGoal(tongsim_lite::hri::UpdateAgentGoalRequest& Request,
                                                          tongsim_lite::hri::UpdateAgentGoalReponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}
	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	FVector Loc = HRIServiceHelpers::FromProtoVector3f(Request.position());
	int agentId = Request.agent_id();

	UE_LOG(LogTemp, Warning, TEXT("GRPC_UpdateAgentGoal: Agent %d target=(%.3f, %.3f, %.3f)"), agentId, Loc[0], Loc[1],
	       Loc[2]);
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	bool is_ok = AgentManager->GRPC_UpdateAgentGoalOnline(agentId, Loc, reason_brief);
	if (!is_ok)
	{
		UE_LOG(LogTemp, Error, TEXT("GRPC_UpdateAgentGoal: Failed to update Agent %d target=(%.3f, %.3f, %.3f)"),
		       agentId, Loc[0], Loc[1], Loc[2]);
		Response.set_message("Movement request rejected. Check the resident state and route availability.");
	}

	Response.set_success(is_ok);
	FString ct = CachedTimeManager != nullptr ? CachedTimeManager->GetSimTime().ToString() : "unknow_time";
	Response.set_sim_time(TCHAR_TO_UTF8(*ct));

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::UpdateAgentLongTermGoal(
	tongsim_lite::hri::UpdateAgentLongTermGoalRequest& Request,
	tongsim_lite::hri::UpdateAgentLongTermGoalResponse& Response)
{
	const int32 AgentId = Request.agent_id();
	const FString Goal = FString(UTF8_TO_TCHAR(Request.long_term_goal().c_str())).TrimStartAndEnd();
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
		if (!IsValid(World))
		{
			return;
		}
		ATongSimCrowdManager* Manager = Cast<ATongSimCrowdManager>(
			UGameplayStatics::GetActorOfClass(World, ATongSimCrowdManager::StaticClass()));
		ATongSimCrowdAgent* Agent = Manager ? Manager->FindManagedAgentById(AgentId) : nullptr;
		if (IsValid(Agent))
		{
			if (Agent->LongTermGoal != Goal)
			{
				Agent->LongTermGoal = Goal;
				Agent->ForceNetUpdate();
			}
			Response.set_success(true);
		}
	});
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::GetSimTime(tongsim_lite::hri::GetSimTimeRequest& Request,
                                                     tongsim_lite::hri::GetSimTimeResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimTimeManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimTimeManager.");
	}
	ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(FoundActors[0]);
	if (!TimeManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimTimeManager error.");
	}
	Response.set_sim_time(TCHAR_TO_UTF8(*TimeManager->GetSimTime().ToString()));
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::SetSimTime(tongsim_lite::hri::SetSimTimeRequest& Request,
                                                     tongsim_lite::hri::SetSimTimeResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimTimeManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimTimeManager.");
	}
	ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(FoundActors[0]);
	if (!TimeManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimTimeManager error.");
	}
	int32 Year = Request.year();
	int32 Month = Request.month();
	int32 Day = Request.day();
	int32 Hour = Request.hour();
	int32 Min = Request.minute();
	int32 Second = Request.second();

	TimeManager->SetSimTimeFull(Year, Month, Day, Hour, Min, Second);
	Response.set_success(true);
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::SetSimTimePause(tongsim_lite::hri::SetSimTimePauseRequest& Request,
                                                          tongsim_lite::hri::SetSimTimePauseResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimTimeManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimTimeManager.");
	}
	ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(FoundActors[0]);
	if (!TimeManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimTimeManager error.");
	}
	if (Request.has_time_scale() && (!FMath::IsFinite(Request.time_scale()) || Request.time_scale() <= 0))
		return tongos::ResponseStatus(grpc::StatusCode::INVALID_ARGUMENT, "Invalid time scale.");
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		if (!IsValid(TimeManager)) return;
		if (Request.has_time_scale()) TimeManager->SetTimeScale(Request.time_scale());
		if (Request.pause()) TimeManager->PauseTime();
		else TimeManager->ResumeTime();
		Response.set_time_scale(TimeManager->TimeScale);
		Response.set_success(true);
	});
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::RequestHealthAid(tongsim_lite::hri::RequestHealthAidRequest& Request,
	tongsim_lite::hri::RequestHealthAidResponse& Response)
{
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
		auto* Manager = World ? Cast<ATongSimCrowdManager>(
			UGameplayStatics::GetActorOfClass(World, ATongSimCrowdManager::StaticClass())) : nullptr;
		auto* Patient = Manager ? Manager->FindManagedAgentById(Request.patient_id()) : nullptr;
		Response.set_success(IsValid(Patient) &&
			Patient->ReceiveHealthAid(Manager->FindManagedAgentById(Request.helper_id()), Request.episode(), Request.accompany()));
	});
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::GetAgentState(tongsim_lite::hri::GetAgentStateRequest& Request,
                                                        tongsim_lite::hri::GetAgentStateResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}
	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	TArray<FCrowdAgentState> State = AgentManager->GRPC_GetManagedAgentStates(Request.agent_id());
	if (!State.Num())
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No Agent Found.");

	tongsim_lite::hri::AgentState* AgentState = Response.mutable_state();
	AgentState->set_agent_id(State[0].AgentId);
	AgentState->set_long_term_goal(TCHAR_TO_UTF8(*State[0].LongTermGoal));
	FVector pos = FVector(State[0].Location.X, State[0].Location.Y, State[0].Location.Z);
	*AgentState->mutable_location() = HRIServiceHelpers::ToProtoVector3f(pos);
	tongsim_lite::hri::ExistenceState* ExistenceState = AgentState->mutable_existence_state();
	ExistenceState->set_energy_value(State[0].Energy);
	ExistenceState->set_mood_value(State[0].Mood);
	ExistenceState->set_wealth_value(State[0].Wealth);
	ExistenceState->set_health_value(State[0].Health);
	ExistenceState->set_reputation_value(State[0].Reputation);
	auto* Employment = AgentState->mutable_employment();
	HRIServiceHelpers::WriteEmployment(State[0], Employment);
	HRIServiceHelpers::WriteHealthCare(State[0].HealthCare, AgentState);
	if (Request.include_service_venue() || Request.include_venue_directory())
	{
		HRIServiceHelpers::RunOnGameThread([&]()
		{
			const AActor* Resident = AgentManager->FindManagedAgentById(Request.agent_id());
			if (Request.include_service_venue() && IsValid(Resident))
			{
				const auto* Manager = Cast<ATongSimVenueManager>(
					UGameplayStatics::GetActorOfClass(World, ATongSimVenueManager::StaticClass()));
				if (Manager)
				{
					auto* Identity = AgentState->mutable_service_venue();
					if (const auto* Venue = Manager->FindCurrentVenueForAgentWithoutRefresh(Resident))
					{
						Identity->set_id(TCHAR_TO_UTF8(*Venue->GetVenueIdentifier()));
						Identity->set_name(TCHAR_TO_UTF8(*Venue->VenueName));
					}
				}
			}
			const auto* Economy = World->GetSubsystem<UTongSimEconomySubsystem>();
			if (Request.include_venue_directory() && Economy)
			{
				auto* Directory = AgentState->mutable_venue_directory();
				for (const auto* Venue : Economy->GetRegisteredVenues())
				{
					if (!IsValid(Venue) || !Venue->bAllowConsumeAction || Venue->MaxConsumeQuantityPerAction <= 0
						|| !IsValid(Venue->ServiceZone))
					{
						continue;
					}
					const auto Facts = Venue->GetPublicServiceSnapshot();
					auto* Row = Directory->add_services();
					Row->mutable_venue()->set_id(TCHAR_TO_UTF8(*Facts.VenueId));
					Row->mutable_venue()->set_name(TCHAR_TO_UTF8(*Facts.VenueName));
					Row->set_product(TCHAR_TO_UTF8(*Facts.ProductName));
					Row->set_opening_hours(TCHAR_TO_UTF8(*Facts.OpeningHourText));
					Row->set_is_open(Facts.bIsOpen);
					Row->set_unit_price(Facts.CurrentPrice);
					Row->set_energy(Facts.EnergyGainPerUnit);
					Row->set_mood(Facts.MoodGainPerUnit);
					Row->set_health(Facts.HealthGainPerUnit);
					*Row->mutable_location() = HRIServiceHelpers::ToProtoVector3f(Venue->ServiceZone->GetComponentLocation());
				}
			}
		});
	}
	if (Request.include_job_openings())
	{
		TArray<FVenueJobOpening> Openings;
		HRIServiceHelpers::RunOnGameThread([&]()
		{
			const ATongSimCrowdAgent* Resident = IsValid(AgentManager) ? AgentManager->FindManagedAgentById(Request.agent_id()) : nullptr;
			const UTongSimEconomySubsystem* Economy = IsValid(Resident) ? Resident->GetWorld()->GetSubsystem<UTongSimEconomySubsystem>() : nullptr;
			if (Economy)
			{
				for (const ATongSimVenueAgent* Venue : Economy->GetRegisteredVenues())
				{
					Venue->AppendQualifiedJobOpenings(Resident, Openings);
				}
			}
		});
		for (const FVenueJobOpening& Opening : Openings)
		{
			auto* Row = Employment->add_job_openings();
			Row->set_venue_id(TCHAR_TO_UTF8(*Opening.VenueId));
			Row->set_job(TCHAR_TO_UTF8(*Opening.Job));
			Row->set_hourly_wage(Opening.HourlyWage);
			Row->set_vacancies(Opening.Vacancies);
			Row->set_is_open(Opening.bIsOpen);
			Row->set_can_start_shift(Opening.bCanStartShift);
			Row->set_opening_hours(TCHAR_TO_UTF8(*Opening.OpeningHours));
			*Row->mutable_location() = HRIServiceHelpers::ToProtoVector3f(Opening.Location);
		}
	}

	tongsim_lite::hri::DialogState* DS = AgentState->mutable_dialog_state();
	FString event_type = "";
	switch (State[0].dstate.event_type)
	{
	case EDialogEventType::dialog_end:
		event_type = "dialog_end";
		break;
	case EDialogEventType::user_interrupt:
		event_type = "user_interrupt";
		break;
	case EDialogEventType::user_message:
		event_type = "user_message";
		break;
	case EDialogEventType::repay_money:
		event_type = "repay_money";
		break;
	default:
		event_type = "no_dialog";
	}

	DS->set_type(TCHAR_TO_UTF8(*event_type));
	DS->set_content(TCHAR_TO_UTF8(*State[0].dstate.content));
	DS->set_sender_id(TCHAR_TO_UTF8(*State[0].dstate.sender));
	DS->set_dialog_id(TCHAR_TO_UTF8(*State[0].dstate.dialog_id));
	DS->set_is_on_talking(State[0].dstate.is_on_talking);

	AgentState->set_sim_time("");
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimTimeManager::StaticClass(), FoundActors);
	if (FoundActors.Num())
	{
		ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(FoundActors[0]);
		if (TimeManager)
		{
			AgentState->set_sim_time(TCHAR_TO_UTF8(*TimeManager->GetSimTime().ToString()));
		}
	}

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::RestoreTownCheckpoint(
	tongsim_lite::hri::RestoreTownCheckpointRequest& Request,
	tongsim_lite::hri::RestoreTownCheckpointResponse& Response)
{
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
		if (!World) { Response.set_message("World unavailable."); return; }
		auto* Clock = Cast<ATongSimTimeManager>(UGameplayStatics::GetActorOfClass(World, ATongSimTimeManager::StaticClass()));
		auto* Manager = Cast<ATongSimCrowdManager>(UGameplayStatics::GetActorOfClass(World, ATongSimCrowdManager::StaticClass()));
		if (!Clock || !Clock->bTimePaused || !Manager || !Request.residents_size())
		{
			Response.set_message("Restore requires a paused town and spawned residents.");
			return;
		}

		TMap<FString, ATongSimVenueAgent*> Venues;
		for (TActorIterator<ATongSimVenueAgent> It(World); It; ++It)
		{
			const FString Key = It->GetVenueIdentifier();
			// Match VenueManager's logical ID registry (many apartment/room actors share one ID).
			Venues.Add(Key, *It);
		}
		FManagedVenueSavedStateCollection Saved;
		if (!Request.venue_checkpoint_json().empty())
		{
			const FString Json = UTF8_TO_TCHAR(Request.venue_checkpoint_json().c_str());
			if (!FJsonObjectConverter::JsonObjectStringToUStruct(Json, &Saved, 0, 0) ||
				Saved.Version != 1 || Saved.Venues.Num() != Venues.Num())
			{
				Response.set_message("Venue snapshot version or map mismatch.");
				return;
			}
		}
		// Validate the entire batch before changing a roster or a market.
		TSet<FString> SeenVenues;
		for (const auto& Entry : Saved.Venues)
		{
			auto* Venue = Venues.FindRef(Entry.VenueId);
			if (!Venue || SeenVenues.Contains(Entry.VenueId) || Venue->HasUnsettledActions() ||
				Venue->CaptureVenueSavedState().MarketSnapshotId != Entry.MarketSnapshotId ||
				Venue->CaptureVenueSavedState().ServiceType != Entry.ServiceType)
			{
				Response.set_message("Incompatible venue, open shift, or market version.");
				return;
			}
			SeenVenues.Add(Entry.VenueId);
		}
		TSet<int32> Seen;
		for (const auto& Row : Request.residents())
		{
			auto* Resident = Manager->FindManagedAgentById(Row.agent_id());
			if (!IsValid(Resident) || Seen.Contains(Row.agent_id()) || Resident->States.HasEmploymentVenueBinding())
			{
				Response.set_message("Missing, duplicated or already-employed resident.");
				return;
			}
			if (!Row.has_location() || !FMath::IsFinite(Row.location().x()) ||
				!FMath::IsFinite(Row.location().y()) || !FMath::IsFinite(Row.location().z()))
			{
				Response.set_message("Missing or invalid resident location.");
				return;
			}
			Seen.Add(Row.agent_id());
			const auto& Job = Row.employment();
			if (!Job.venue_id().empty() && (!Resident->IsSeekingEmployment() ||
				!Venues.Contains(UTF8_TO_TCHAR(Job.venue_id().c_str())) ||
				HRIServiceHelpers::RoleIdFromString(UTF8_TO_TCHAR(Job.job().c_str())) == ETongSimRoleId::None))
			{
				Response.set_message("Invalid job or workplace.");
				return;
			}
			if (Row.has_health_care() && Row.health_care().phase() != "active" &&
				Row.health_care().phase() != "in_care" && Row.health_care().phase() != "awaiting_aid")
			{
				Response.set_message("Unknown care phase.");
				return;
			}
		}
		for (const auto& Entry : Saved.Venues)
		{
			auto* Venue = Venues.FindChecked(Entry.VenueId);
			// The local rule uses a fixed balance. Restore the control mode before
			// loading balances, including old exports which only kept the last decision.
			if (const bool* External = Saved.ExternalDecisionControl.Find(Entry.VenueId))
				Venue->bUseExternalLLMDecisionControl = *External;
			else if (Entry.MarketSnapshotId.IsEmpty() && !Entry.LastDecisionReason.IsEmpty())
				Venue->bUseExternalLLMDecisionControl = true;
			if (!Venue->RestoreVenueSavedState(Entry))
			{
				Response.set_message("Could not restore venue. Restart the level before retrying.");
				return;
			}
		}
		for (const auto& Row : Request.residents())
		{
			auto* Resident = Manager->FindManagedAgentById(Row.agent_id());
			// Spawning projects onto a walkable surface. In multistorey buildings
			// this can select a different floor. The saved position is already grounded.
			const auto& P = Row.location();
			Resident->Position = FVector(P.x(), P.y(), P.z());
			Resident->SetActorLocation(Resident->Position, false, nullptr, ETeleportType::TeleportPhysics);
			const auto& Job = Row.employment();
			if (!Job.venue_id().empty())
			{
				auto* Venue = Venues.FindChecked(UTF8_TO_TCHAR(Job.venue_id().c_str()));
				Venue->RestoreEmployment(Resident, HRIServiceHelpers::RoleIdFromString(UTF8_TO_TCHAR(Job.job().c_str())));
			}
			if (Row.has_health_care())
			{
				const auto& Input = Row.health_care();
				FResidentCareState Care;
				Care.Phase = Input.phase() == "in_care" ? EResidentCarePhase::InCare :
					Input.phase() == "awaiting_aid" ? EResidentCarePhase::AwaitingAid : EResidentCarePhase::Active;
				Care.Episode = Input.episode();
				Care.OnsetAt = Input.onset_at();
				Care.AdmittedAt = Input.admitted_at();
				Care.RecoveredAt = Input.recovered_at();
				Care.HelperId = Input.helper_id();
				Care.CareSite = UTF8_TO_TCHAR(Input.care_site().c_str());
				Care.OnsetLocation = FVector(Input.onset_location().x(), Input.onset_location().y(), Input.onset_location().z());
				Care.AssistingUntil = Input.assisting_until();
				Care.bAccompanied = Input.accompanied();
				Resident->RestoreCareState(Care);
			}
		}
		Response.set_success(true);
	});
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::GetAllAgentState(tongsim_lite::hri::GetAllAgentStateRequest& Request,
                                                           tongsim_lite::hri::GetAllAgentStateResponse& Response)
{
	if (Request.include_checkpoint())
	{
		// Residents, venue core state and the clock are sampled in one game-thread turn.
		HRIServiceHelpers::RunOnGameThread([&]()
		{
			UWorld* Town = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
			if (!Town) return;
			auto* Clock = Cast<ATongSimTimeManager>(UGameplayStatics::GetActorOfClass(Town, ATongSimTimeManager::StaticClass()));
			if (!Clock) return;
			tongsim_lite::hri::GetAllAgentStateRequest Plain;
			GetAllAgentState(Plain, Response);
			if (!Response.success()) return;
			FManagedVenueSavedStateCollection Collection;
			TMap<FString, ATongSimVenueAgent*> Venues;
			for (TActorIterator<ATongSimVenueAgent> It(Town); It; ++It)
			{
				Venues.Add(It->GetVenueIdentifier(), *It);
				if (It->HasUnsettledActions()) Response.set_checkpoint_has_unsettled_actions(true);
			}
			for (const auto& Pair : Venues)
			{
				auto Saved = Pair.Value->CaptureVenueSavedState();
				Saved.VenueId = Pair.Key;
				Collection.ExternalDecisionControl.Add(Pair.Key, Pair.Value->bUseExternalLLMDecisionControl);
				// Interrupted shifts are not reinstated as occupied workstations.
				Saved.RuntimeState.CurrentEmployees = 0;
				Collection.Venues.Add(MoveTemp(Saved));
			}
			FString Json;
			if (!FJsonObjectConverter::UStructToJsonObjectString(Collection, Json))
			{
				Response.set_success(false);
				return;
			}
			Response.set_venue_checkpoint_json(TCHAR_TO_UTF8(*Json));
			Response.set_checkpoint_time_scale(Clock->TimeScale);
		});
		return tongos::ResponseStatus::OK;
	}
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}
	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const TArray<FCrowdAgentState> States = AgentManager->GRPC_GetManagedAgentStates();
	Response.set_success(true);

	FString SimTime = "";
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimTimeManager::StaticClass(), FoundActors);
	if (FoundActors.Num())
	{
		ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(FoundActors[0]);
		if (TimeManager)
		{
			SimTime = TimeManager->GetSimTime().ToString();
		}
	}

	for (const FCrowdAgentState& State : States)
	{
		tongsim_lite::hri::AgentState* AgentState = Response.add_agent_states();
		AgentState->set_agent_id(State.AgentId);
		AgentState->set_long_term_goal(TCHAR_TO_UTF8(*State.LongTermGoal));
		HRIServiceHelpers::WriteEmployment(State, AgentState->mutable_employment());
		HRIServiceHelpers::WriteHealthCare(State.HealthCare, AgentState);
		*AgentState->mutable_location() = HRIServiceHelpers::ToProtoVector3f(
			FVector(State.Location.X, State.Location.Y, State.Location.Z)
		);
		tongsim_lite::hri::ExistenceState* ExistenceState = AgentState->mutable_existence_state();
		ExistenceState->set_energy_value(State.Energy);
		ExistenceState->set_mood_value(State.Mood);
		ExistenceState->set_wealth_value(State.Wealth);
		ExistenceState->set_health_value(State.Health);
		ExistenceState->set_reputation_value(State.Reputation);
		AgentState->set_sim_time(TCHAR_TO_UTF8(*SimTime));

		tongsim_lite::hri::DialogState* DS = AgentState->mutable_dialog_state();
		FString EventType = "";
		switch (State.dstate.event_type)
		{
		case EDialogEventType::dialog_end:
			EventType = "dialog_end";
			break;
		case EDialogEventType::user_interrupt:
			EventType = "user_interrupt";
			break;
		case EDialogEventType::user_message:
			EventType = "user_message";
			break;
		case EDialogEventType::repay_money:
			EventType = "repay_money";
			break;
		default:
			EventType = "no_dialog";
		}

		DS->set_type(TCHAR_TO_UTF8(*EventType));
		DS->set_content(TCHAR_TO_UTF8(*State.dstate.content));
		DS->set_sender_id(TCHAR_TO_UTF8(*State.dstate.sender));
		DS->set_dialog_id(TCHAR_TO_UTF8(*State.dstate.dialog_id));
		DS->set_is_on_talking(State.dstate.is_on_talking);
	}

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::UpdateVenueDecision(
	tongsim_lite::hri::UpdateVenueDecisionRequest& Request,
	tongsim_lite::hri::UpdateVenueDecisionResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimVenueManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimVenueManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimVenueManager.");
	}

	ATongSimVenueManager* VenueManager = Cast<ATongSimVenueManager>(FoundActors[0]);
	if (!VenueManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimVenueManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimVenueManager error.");
	}

	FVenueDecision Decision;
	Decision.TargetEmployeeCount = Request.decision().target_employee_count();
	Decision.TargetWage = Request.decision().target_wage();
	Decision.TargetPrice = Request.decision().target_price();
	Decision.BulletinContent = UTF8_TO_TCHAR(Request.decision().bulletin_content().c_str());

	const FString VenueId = UTF8_TO_TCHAR(Request.venue_id().c_str());
	const FString Reason = UTF8_TO_TCHAR(Request.reason().c_str());
	const bool bSuccess = VenueManager->GRPC_UpdateVenueDecision(VenueId, Decision, Reason);

	Response.set_success(bSuccess);
	Response.set_message(bSuccess ? "Venue decision updated." : "Venue not found.");

	if (!bSuccess)
	{
		return tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Venue not found.");
	}

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::StartVenuePromotion(
	tongsim_lite::hri::StartVenuePromotionRequest& Request,
	tongsim_lite::hri::StartVenuePromotionResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	ATongSimVenueManager* VenueManager = World ? Cast<ATongSimVenueManager>(
		UGameplayStatics::GetActorOfClass(World, ATongSimVenueManager::StaticClass())) : nullptr;
	if (!VenueManager)
	{
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No venue manager.");
	}
	float Price = 0.0f;
	const bool bConfirmed = VenueManager->GRPC_StartVenuePromotion(
		UTF8_TO_TCHAR(Request.venue_id().c_str()), UTF8_TO_TCHAR(Request.event_id().c_str()),
		Request.discount_fraction(), Request.starts_at(), Request.expires_at(), Price);
	Response.set_success(bConfirmed);
	Response.set_effective_price(Price);
	Response.set_message(bConfirmed ? "Promotion confirmed." : "Venue not open, time window invalid, or another promotion active.");
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::SettleEconomicTransaction(
	tongsim_lite::hri::SettleEconomicTransactionRequest& Request,
	tongsim_lite::hri::SettleEconomicTransactionResponse& Response)
{
	FEconomyScenarioTransaction Transaction;
	Transaction.Id = UTF8_TO_TCHAR(Request.transaction_id().c_str());
	Transaction.Kind = UTF8_TO_TCHAR(Request.kind().c_str());
	Transaction.VenueId = UTF8_TO_TCHAR(Request.venue_id().c_str());
	Transaction.ActorId = Request.actor_id();
	Transaction.PeerId = Request.peer_id();
	Transaction.Amount = Request.amount();
	Transaction.StartsAt = Request.starts_at();
	Transaction.ExpiresAt = Request.expires_at();
	Transaction.MaxDistanceCm = Request.max_distance_cm();
	FEconomyScenarioReceipt Receipt;
	Receipt.Message = TEXT("Simulation time or the economy subsystem is unavailable.");
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
		UTongSimEconomySubsystem* Economy = World ? World->GetSubsystem<UTongSimEconomySubsystem>() : nullptr;
		const ATongSimTimeManager* Clock = World ? Cast<ATongSimTimeManager>(
			UGameplayStatics::GetActorOfClass(World, ATongSimTimeManager::StaticClass())) : nullptr;
		if (!Economy || !Clock)
		{
			return;
		}
		ATongSimVenueManager* Manager = Transaction.VenueId.IsEmpty() ? nullptr : Cast<ATongSimVenueManager>(
			UGameplayStatics::GetActorOfClass(World, ATongSimVenueManager::StaticClass()));
		ATongSimVenueAgent* Venue = Manager ? Manager->FindVenueForEconomy(Transaction.VenueId) : nullptr;
		Receipt = Economy->SettleScenarioTransaction(Transaction, Clock->GetSimTime(), Venue);
	});
	Response.set_success(Receipt.bSuccess);
	Response.set_message(TCHAR_TO_UTF8(*Receipt.Message));
	Response.set_confirmed_amount(Receipt.ConfirmedAmount);
	Response.set_settled_at(Receipt.SettledAt);
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::ApplyVenueEconomyDecision(
	tongsim_lite::hri::ApplyVenueEconomyDecisionRequest& Request,
	tongsim_lite::hri::UpdateVenueDecisionResponse& Response)
{
	if (!Request.has_decision())
	{
		Response.set_success(false);
		Response.set_message("Venue decision is missing.");
		return tongos::ResponseStatus::OK;
	}
	FVenueDecision Decision;
	Decision.TargetEmployeeCount = Request.decision().target_employee_count();
	Decision.TargetWage = Request.decision().target_wage();
	Decision.TargetPrice = Request.decision().target_price();
	Decision.BulletinContent = UTF8_TO_TCHAR(Request.decision().bulletin_content().c_str());
	const FString VenueId = UTF8_TO_TCHAR(Request.venue_id().c_str());
	const FString Reason = UTF8_TO_TCHAR(Request.reason().c_str());
	FString Message = TEXT("No venue manager.");
	bool bApplied = false;
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
		ATongSimVenueManager* Manager = World ? Cast<ATongSimVenueManager>(
			UGameplayStatics::GetActorOfClass(World, ATongSimVenueManager::StaticClass())) : nullptr;
		if (Manager)
		{
			bApplied = Manager->ApplyVenueEconomyDecision(VenueId, Decision, Reason,
				Request.expected_base_price(), Request.expected_wage(), Request.expected_fixed_balance(), Message);
		}
	});
	Response.set_success(bApplied);
	Response.set_message(TCHAR_TO_UTF8(*Message));
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::GetVenueDecisionPromptById(
	tongsim_lite::hri::GetVenueDecisionPromptByIdRequest& Request,
	tongsim_lite::hri::GetVenueDecisionPromptByIdResponse& Response)
{
	const FString VenueId = UTF8_TO_TCHAR(Request.venue_id().c_str());
	FManagedVenuePromptResult Result;
	bool bHasManager = false;
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
		ATongSimVenueManager* Manager = World ? Cast<ATongSimVenueManager>(
			UGameplayStatics::GetActorOfClass(World, ATongSimVenueManager::StaticClass())) : nullptr;
		if (Manager)
		{
			bHasManager = true;
			Result = Manager->GetVenueDecisionPrompt(VenueId, Request.include_economy());
		}
	});
	if (!bHasManager)
	{
		Response.set_success(false);
		Response.set_message("No venue manager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No venue manager.");
	}

	Response.set_success(Result.bSuccess);
	Response.set_message(TCHAR_TO_UTF8(*Result.Message));
	Response.set_venue_id(TCHAR_TO_UTF8(*Result.VenueId));
	Response.set_venue_name(TCHAR_TO_UTF8(*Result.VenueName));
	Response.set_prompt(TCHAR_TO_UTF8(*Result.Prompt));
	Response.set_venue_state_description(TCHAR_TO_UTF8(*Result.Snapshot.VenueStateDescription));

	// Keep the legacy wire field empty; public bulletin storage has been removed.
	Response.clear_recent_bulletins();
	if (Result.Economy.IsSet())
	{
		const FVenueEconomyDecisionContext& Context = Result.Economy.GetValue();
		auto* Economy = Response.mutable_economy();
		Economy->set_base_price(Context.BasePrice);
		Economy->set_effective_price(Context.EffectivePrice);
		Economy->set_wage(Context.Wage);
		Economy->set_operating_balance(Context.OperatingBalance);
		Economy->set_balance_is_fixed(Context.bBalanceIsFixed);
		Economy->set_inventory(Context.Inventory);
		Economy->set_last_demand(Context.LastDemand);
		Economy->set_last_sales(Context.LastSales);
		Economy->set_last_cost(Context.LastCost);
		Economy->set_unit_production_cost(Context.UnitProductionCost);
		Economy->set_hourly_operating_cost(Context.HourlyOperatingCost);
		Economy->set_employee_count(Context.EmployeeCount);
		Economy->set_employee_limit(Context.EmployeeLimit);
		Economy->set_queued_requests(Result.Snapshot.VisibleQueueLength);
		Economy->set_is_open(Result.Snapshot.bIsOpen);
		Economy->set_rule_price(Context.RulePrice);
		Economy->set_rule_wage(Context.RuleWage);
		Economy->set_min_price(Context.MinPrice);
		Economy->set_max_price(Context.MaxPrice);
		Economy->set_min_wage(Context.MinWage);
		Economy->set_max_wage(Context.MaxWage);
	}

	if (!Result.bSuccess)
	{
		return tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Venue not found.");
	}

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::LLMSpeak(
	tongsim_lite::hri::LLMSpeakRequest& Request,
	tongsim_lite::hri::LLMSpeakResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const int32 AgentId = Request.agent_id();
	const FString LLMText = UTF8_TO_TCHAR(Request.text().c_str());
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_LLMSpeak(AgentId, LLMText, reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Triggered." : "Trigger failed.");

	if (!bOk)
	{
		return tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Agent not found or invalid.");
	}

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::UpdateNpcMessageDisplay(
	tongsim_lite::hri::UpdateNpcMessageDisplayRequest& Request,
	tongsim_lite::hri::UpdateNpcMessageDisplayResponse& Response)
{
	const TWeakObjectPtr<UWorld> WeakWorld(Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld());
	const int32 AgentId = Request.agent_id();
	const FString SendText = UTF8_TO_TCHAR(Request.send_text().c_str());
	const FString ReceiveText = UTF8_TO_TCHAR(Request.receive_text().c_str());
	const bool bHasChatHistory = Request.has_chat_history();
	const auto ReadReputation = [](const tongsim_lite::hri::NpcReputation& Source)
	{
		FTongSimNpcReputation Result;
		if (Source.has_score()) { Result.Score = FMath::Min<uint32>(Source.score(), 200); }
		Result.Kept = FMath::Min<uint32>(Source.kept(), MAX_int32);
		Result.Missed = FMath::Min<uint32>(Source.missed(), MAX_int32);
		Result.Sources = FMath::Min<uint32>(Source.sources(), MAX_int32);
		return Result;
	};
	const FTongSimNpcReputation ResidentReputation = ReadReputation(Request.chat_history().resident_reputation());
	TArray<FTongSimNpcChatConversation> Conversations;
	for (const auto& Source : Request.chat_history().conversations())
	{
		FTongSimNpcChatConversation Conversation;
		Conversation.PeerId = UTF8_TO_TCHAR(Source.peer_id().c_str());
		Conversation.PeerName = UTF8_TO_TCHAR(Source.peer_name().c_str());
		Conversation.bIsFriend = Source.is_friend();
		Conversation.HeardReputation = ReadReputation(Source.heard_reputation());
		Conversation.PeerSkin = Source.has_peer_skin() ? Source.peer_skin() : INDEX_NONE;
		Conversation.bHasRelationshipScores = Conversation.bIsFriend && Source.has_relationship();
		if (Conversation.bHasRelationshipScores)
		{
			const auto& Scores = Source.relationship();
			Conversation.Trust = Scores.trust();
			Conversation.Affinity = Scores.affinity();
			Conversation.Familiarity = Scores.familiarity();
		}
		const uint64 TotalCount = FMath::Max<uint64>(Source.total_message_count(), Source.messages_size());
		Conversation.TotalMessageCount = static_cast<int64>(FMath::Min<uint64>(TotalCount, MAX_int64));
		if (Conversation.PeerId.IsEmpty()) { continue; }
		for (int32 Index = FMath::Max(0, Source.messages_size() - 100); Index < Source.messages_size(); ++Index)
		{
			const auto& Entry = Source.messages(Index);
			FTongSimNpcChatMessage Message;
			Message.MessageId = UTF8_TO_TCHAR(Entry.message_id().c_str());
			Message.Content = UTF8_TO_TCHAR(Entry.content().c_str());
			Message.SimTime = UTF8_TO_TCHAR(Entry.sim_time().c_str());
			Message.Sequence = static_cast<int64>(FMath::Min<uint64>(Entry.sequence(), MAX_int64));
			Message.bOutgoing = Entry.outgoing();
			Conversation.Messages.Add(MoveTemp(Message));
		}
		if (Conversation.bIsFriend || !Conversation.Messages.IsEmpty() ||
			Conversation.HeardReputation.Kept > 0 || Conversation.HeardReputation.Missed > 0)
		{
			Conversations.Add(MoveTemp(Conversation));
		}
	}
	bool bSuccess = false;
	const auto UpdateDisplay = [WeakWorld, AgentId, SendText, ReceiveText, bHasChatHistory, ResidentReputation,
		Conversations = MoveTemp(Conversations), &bSuccess]()
	{
		UWorld* World = WeakWorld.Get();
		if (!World)
		{
			return;
		}
		ATongSimCrowdManager* Manager = Cast<ATongSimCrowdManager>(
			UGameplayStatics::GetActorOfClass(World, ATongSimCrowdManager::StaticClass()));
		ATongSimCrowdAgent* Agent = Manager ? Manager->FindManagedAgentById(AgentId) : nullptr;
		if (IsValid(Agent))
		{
			Agent->CurrentSentMessageText = SendText;
			Agent->CurrentReceivedMessageText = ReceiveText;
			if (bHasChatHistory)
			{
				Agent->NpcChatConversations = Conversations;
				Agent->ResidentReputation = ResidentReputation;
				++Agent->NpcChatRevision;
			}
			Agent->ForceNetUpdate();
			bSuccess = true;
		}
	};
	if (IsInGameThread())
	{
		UpdateDisplay();
	}
	else
	{
		FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
			UpdateDisplay, TStatId(), nullptr, ENamedThreads::GameThread);
		FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	}
	Response.set_success(bSuccess);
	Response.set_message(bSuccess ? "NPC panel messages updated." : "World or agent not found.");
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::LLMReject(tongsim_lite::hri::LLMRejectRequest& Request,
                                                    tongsim_lite::hri::LLMRejectResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const int32 AgentId = Request.agent_id();
	const FString LLMText = UTF8_TO_TCHAR(Request.text().c_str());
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_LLMReject(AgentId, LLMText, reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Triggered." : "Trigger failed.");

	if (!bOk)
	{
		return tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Agent not found or invalid.");
	}

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::LLMAccept(tongsim_lite::hri::LLMAcceptRequest& Request,
                                                    tongsim_lite::hri::LLMAcceptResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const int32 AgentId = Request.agent_id();
	const FString LLMText = UTF8_TO_TCHAR(Request.text().c_str());
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_LLMAccept(AgentId, LLMText, reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Triggered." : "Trigger failed.");

	if (!bOk)
	{
		return tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Agent not found or invalid.");
	}

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::StopMove(tongsim_lite::hri::StopMoveRequest& Request,
                                                   tongsim_lite::hri::StopMoveResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const int32 AgentId = Request.agent_id();
	bool stopSuuccess = AgentManager->GRPC_StopMove(AgentId);
	Response.set_success(stopSuuccess);

	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::StayAndDoSomething(tongsim_lite::hri::StayAndDoSomethingRequest& Request,
                                                             tongsim_lite::hri::StayAndDoSomethingResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const int32 AgentId = Request.agent_id();
	FString action = UTF8_TO_TCHAR(Request.action().c_str());
	float continue_time = Request.continue_time() * 3600; // Convert the requested duration from hours to seconds.
	int quantity = Request.quantity();
	const ETongSimRoleId Job = HRIServiceHelpers::RoleIdFromString(UTF8_TO_TCHAR(Request.job().c_str()));

	EVenueResidentActionType ActionType = EVenueResidentActionType::Idle;
	if (action.Equals(TEXT("resign"), ESearchCase::IgnoreCase))
	{
		ActionType = EVenueResidentActionType::Resign;
	}
	else if (action.Contains(TEXT("consume"), ESearchCase::IgnoreCase))
	{
		ActionType = EVenueResidentActionType::Consume;
	}
	else if (action.Contains(TEXT("work"), ESearchCase::IgnoreCase))
	{
		if (!Request.job().empty() && Job == ETongSimRoleId::None)
		{
			Response.set_success(false);
			Response.set_message(TCHAR_TO_UTF8(TEXT("Unknown job. Use a job name from the current list.")));
			return tongos::ResponseStatus::OK;
		}
		ActionType = EVenueResidentActionType::Work;
	}
	else if (action.Contains(TEXT("rest"), ESearchCase::IgnoreCase))
	{
		ActionType = EVenueResidentActionType::Rest;
	}
	else if (action.Contains(TEXT("idle"), ESearchCase::IgnoreCase) || action.Contains(TEXT("wait"), ESearchCase::IgnoreCase))
	{
		ActionType = EVenueResidentActionType::Idle;
	}
	else
	{
		Response.set_success(false);
		Response.set_message("Unknown action");

		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Unknown action.");
	}

	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	FCrowdCurrentVenueActionResult ExecResult;
	HRIServiceHelpers::RunOnGameThread([&]()
	{
		ExecResult = AgentManager->GRPC_ExecuteCurrentVenueActionForAgent(
			AgentId, ActionType, continue_time, quantity, 10, reason_brief, Job,
			UTF8_TO_TCHAR(Request.expected_venue_id().c_str()),
			Request.has_max_unit_price() ? Request.max_unit_price() : -1.0f);
	});

	UE_LOG(LogTemp, Log, TEXT("Action %s, continue_time: %.1f"), *action, continue_time);

	Response.set_success(ExecResult.bSuccess);
	Response.set_message(TCHAR_TO_UTF8(*ExecResult.Message));
	Response.set_sim_time("");
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimTimeManager::StaticClass(), FoundActors);
	if (FoundActors.Num())
	{
		ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(FoundActors[0]);
		if (TimeManager)
		{
			Response.set_sim_time(TCHAR_TO_UTF8(*TimeManager->GetSimTime().ToString()));
		}
	}
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::LendMoneyToVRCharacter(
	tongsim_lite::hri::LendMoneyToVRCharacterRequest& Request,
	tongsim_lite::hri::LendMoneyToVRCharacterResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const FCrowdMoneyTransferResult Result = AgentManager->GRPC_LendMoneyToVRCharacter(
		Request.crowd_agent_id(),
		Request.vr_character_agent_id(),
		Request.amount());

	Response.set_success(Result.bSuccess);
	Response.set_message(TCHAR_TO_UTF8(*Result.Message));
	Response.set_sim_time("");
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimTimeManager::StaticClass(), FoundActors);
	if (FoundActors.Num())
	{
		ATongSimTimeManager* TimeManager = Cast<ATongSimTimeManager>(FoundActors[0]);
		if (TimeManager)
		{
			Response.set_sim_time(TCHAR_TO_UTF8(*TimeManager->GetSimTime().ToString()));
		}
	}
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::DlgRequest(tongsim_lite::hri::DlgRequestRequest& Request,
                                                     tongsim_lite::hri::DlgRequestResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_dlg_request(
		Request.speaker_id(),
		Request.receiver_id(),
		UTF8_TO_TCHAR(Request.content().c_str()),
		reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Dialogue initiation request sent successfully." : "Cannot start a dialogue while already talking to someone else.");
	const FString SimTime = CachedTimeManager != nullptr ? CachedTimeManager->GetSimTime().ToString() : "unknown_time";
	Response.set_sim_time(TCHAR_TO_UTF8(*SimTime));
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::DlgReject(tongsim_lite::hri::DlgRejectRequest& Request,
                                                    tongsim_lite::hri::DlgRejectResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_dlg_reject(
		Request.speaker_id(),
		Request.receiver_id(),
		UTF8_TO_TCHAR(Request.content().c_str()),
		reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Triggered." : "Trigger failed.");
	const FString SimTime = CachedTimeManager != nullptr ? CachedTimeManager->GetSimTime().ToString() : "unknown_time";
	Response.set_sim_time(TCHAR_TO_UTF8(*SimTime));
	return tongos::ResponseStatus::OK;
	return bOk
		       ? tongos::ResponseStatus::OK
		       : tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Dialog reject failed.");
}

tongos::ResponseStatus UHRIGrpcSubsystem::DlgAccept(tongsim_lite::hri::DlgAcceptRequest& Request,
                                                    tongsim_lite::hri::DlgAcceptResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_dlg_accept(
		Request.speaker_id(),
		Request.receiver_id(),
		UTF8_TO_TCHAR(Request.content().c_str()),
		reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Triggered." : "Trigger failed.");
	const FString SimTime = CachedTimeManager != nullptr ? CachedTimeManager->GetSimTime().ToString() : "unknown_time";
	Response.set_sim_time(TCHAR_TO_UTF8(*SimTime));
	return tongos::ResponseStatus::OK;
	return bOk
		       ? tongos::ResponseStatus::OK
		       : tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Dialog accept failed.");
}

tongos::ResponseStatus UHRIGrpcSubsystem::DlgMessage(tongsim_lite::hri::DlgMessageRequest& Request,
                                                     tongsim_lite::hri::DlgMessageResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_dlg_message(
		Request.speaker_id(),
		Request.receiver_id(),
		UTF8_TO_TCHAR(Request.content().c_str()),
		reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Triggered." : "Trigger failed.");
	const FString SimTime = CachedTimeManager != nullptr ? CachedTimeManager->GetSimTime().ToString() : "unknown_time";
	Response.set_sim_time(TCHAR_TO_UTF8(*SimTime));
	return tongos::ResponseStatus::OK;
	return bOk
		       ? tongos::ResponseStatus::OK
		       : tongos::ResponseStatus(grpc::StatusCode::NOT_FOUND, "Dialog message failed.");
}

tongos::ResponseStatus UHRIGrpcSubsystem::DlgEnd(tongsim_lite::hri::DlgEndRequest& Request,
                                                 tongsim_lite::hri::DlgEndResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}
	FString reason_brief = UTF8_TO_TCHAR(Request.reason_brief().c_str());
	const bool bOk = AgentManager->GRPC_dlg_end(
		Request.speaker_id(),
		Request.receiver_id(),
		UTF8_TO_TCHAR(Request.content().c_str()),
		reason_brief);

	Response.set_success(bOk);
	Response.set_message(bOk ? "Triggered." : "Trigger failed.");
	const FString SimTime = CachedTimeManager != nullptr ? CachedTimeManager->GetSimTime().ToString() : "unknown_time";
	Response.set_sim_time(TCHAR_TO_UTF8(*SimTime));
	return tongos::ResponseStatus::OK;
}

tongos::ResponseStatus UHRIGrpcSubsystem::GetAgentAreaSnapshot(tongsim_lite::hri::AgentAreaSnapshotRequest& Request,
                                                               tongsim_lite::hri::AgentAreaSnapshotResponse& Response)
{
	UWorld* World = Instance ? Instance->GetWorld() : HRIServiceHelpers::GetGameWorld();
	if (!World)
	{
		Response.set_success(false);
		Response.set_message("No valid UWorld.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid UWorld.");
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdManager::StaticClass(), FoundActors);
	if (!FoundActors.Num())
	{
		Response.set_success(false);
		Response.set_message("No valid ATongSimCrowdManager.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "No valid ATongSimCrowdManager.");
	}

	ATongSimCrowdManager* AgentManager = Cast<ATongSimCrowdManager>(FoundActors[0]);
	if (!AgentManager)
	{
		Response.set_success(false);
		Response.set_message("Cast Actor to ATongSimCrowdManager error.");
		return tongos::ResponseStatus(grpc::StatusCode::UNAVAILABLE, "Cast Actor to ATongSimCrowdManager error.");
	}

	const int32 AgentId = Request.agent_id();
	auto* MetaState = Response.mutable_meta_state();
	(*MetaState)["work"] = false;
	(*MetaState)["rest"] = false;
	(*MetaState)["consume"] = false;

	FCrowdCurrentVenueSnapshotResult snap = AgentManager->GRPC_GetCurrentVenueSnapshotForAgent(AgentId);
	if (snap.bSuccess)
	{
		for (const FVenueResidentActionOption& Action : snap.Snapshot.AvailableActions)
		{
			switch (Action.ActionType)
			{
			case EVenueResidentActionType::Work:
				(*MetaState)["work"] = Action.bAvailable;
				break;
			case EVenueResidentActionType::Rest:
				(*MetaState)["rest"] = Action.bAvailable;
				break;
			case EVenueResidentActionType::Consume:
				(*MetaState)["consume"] = Action.bAvailable;
				break;
			default:
				break;
			}
		}
		Response.set_success(true);
		Response.set_message(TCHAR_TO_UTF8(*snap.Snapshot.VenueStateDescription));
		Response.mutable_venue()->set_id(TCHAR_TO_UTF8(*snap.VenueId));
		Response.mutable_venue()->set_name(TCHAR_TO_UTF8(*snap.VenueName));
	}
	else
	{
		Response.set_success(false);
		Response.set_message(TCHAR_TO_UTF8(*snap.Message));
	}

	return tongos::ResponseStatus::OK;
}
