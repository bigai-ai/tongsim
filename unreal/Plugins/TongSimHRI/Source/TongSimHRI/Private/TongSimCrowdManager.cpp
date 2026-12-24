#include "TongSimCrowdManager.h"

#include "Async/Async.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "TongSimResidentZoneSensorComponent.h"
#include "TongSimTimeManager.h"
#include "TongSimVenueManager.h"
#include "TongSimVRCharacterAgent.h"

namespace
{
	float GetRootCapsuleGroundClearance(const AActor* Actor)
	{
		const UCapsuleComponent* CapsuleComponent = Actor ? Cast<UCapsuleComponent>(Actor->GetRootComponent()) : nullptr;
		return CapsuleComponent ? CapsuleComponent->GetScaledCapsuleHalfHeight() : 0.0f;
	}

	bool TryResolveSpawnGroundZ(UWorld* World, const AActor* ActorToIgnore, const FVector& QueryLocation, float& OutGroundZ)
	{
		if (!World)
		{
			return false;
		}

		if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
		{
			FNavLocation ProjectedLocation;
			if (NavSystem->ProjectPointToNavigation(
				QueryLocation,
				ProjectedLocation,
				FVector(120.0f, 120.0f, 5000.0f)))
			{
				OutGroundZ = ProjectedLocation.Location.Z;
				return true;
			}
		}

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TongSimCrowdAgentSpawnGroundTrace), false, ActorToIgnore);
		QueryParams.bReturnPhysicalMaterial = false;
		if (ActorToIgnore)
		{
			QueryParams.AddIgnoredActor(ActorToIgnore);
		}

		FCollisionObjectQueryParams ObjectParams;
		ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);

		FHitResult GroundHit;
		const FVector TraceStart = QueryLocation + FVector(0.0f, 0.0f, 5000.0f);
		const FVector TraceEnd = QueryLocation - FVector(0.0f, 0.0f, 5000.0f);
		if (World->LineTraceSingleByObjectType(GroundHit, TraceStart, TraceEnd, ObjectParams, QueryParams) &&
			GroundHit.bBlockingHit)
		{
			OutGroundZ = GroundHit.ImpactPoint.Z;
			return true;
		}

		return false;
	}

	void WriteThoughtTextOnReceive(ATongSimCrowdAgent* Agent, const FString& ReasonBrief)
	{
		if (IsValid(Agent))
		{
			Agent->CurrentThoughtText = ReasonBrief;
		}
	}

	ATongSimVRCharacterAgent* FindVRCharacterAgentById(UWorld* World, int32 AgentId)
	{
		if (!World)
		{
			return nullptr;
		}

		if (UTongSimEconomySubsystem* EconomySubsystem = World->GetSubsystem<UTongSimEconomySubsystem>())
		{
			for (AActor* Resident : EconomySubsystem->GetRegisteredResidents())
			{
				if (ATongSimVRCharacterAgent* VRCharacterAgent = Cast<ATongSimVRCharacterAgent>(Resident))
				{
					if (VRCharacterAgent->AgentId == AgentId)
					{
						return VRCharacterAgent;
					}
				}
			}
		}

		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(World, ATongSimVRCharacterAgent::StaticClass(), FoundActors);
		for (AActor* Actor : FoundActors)
		{
			if (ATongSimVRCharacterAgent* VRCharacterAgent = Cast<ATongSimVRCharacterAgent>(Actor))
			{
				if (VRCharacterAgent->AgentId == AgentId)
				{
					return VRCharacterAgent;
				}
			}
		}

		return nullptr;
	}
}

static FLinearColor GetPastelLinearColor(EPastelColor Color)
{
	auto L = [](int R, int G, int B)
	{
		return FLinearColor(R / 255.0f, G / 255.0f, B / 255.0f, 1.0f);
	};

	switch (Color)
	{
	// ---------------------------
	// ---------------------------
	case EPastelColor::Macaron_Pink: return L(255, 183, 197);
	case EPastelColor::Macaron_Blue: return L(178, 235, 244);
	case EPastelColor::Macaron_Yellow: return L(255, 249, 196);
	case EPastelColor::Macaron_Green: return L(195, 243, 210);
	case EPastelColor::Macaron_Purple: return L(220, 198, 255);
	case EPastelColor::Macaron_Orange: return L(255, 214, 170);
	case EPastelColor::Macaron_Mint: return L(189, 255, 234);

	case EPastelColor::Macaron_Rose: return L(251, 164, 181);
	case EPastelColor::Macaron_Peach: return L(248, 183, 124);
	case EPastelColor::Macaron_LemonCream: return L(255, 241, 131);
	case EPastelColor::Macaron_SkyBlue: return L(112, 193, 225);
	case EPastelColor::Macaron_Matcha: return L(130, 186, 136);
	case EPastelColor::Macaron_Pistachio: return L(231, 248, 231);
	case EPastelColor::Macaron_LavenderDeep: return L(171, 107, 193);
	case EPastelColor::Macaron_AquaMint: return L(75, 198, 149);
	case EPastelColor::Macaron_BabyPink: return L(255, 233, 244);
	case EPastelColor::Macaron_LilacSoft: return L(235, 207, 255);
	case EPastelColor::Macaron_Mauve: return L(199, 172, 196);
	case EPastelColor::Macaron_IceBlue: return L(128, 218, 231);
	case EPastelColor::Macaron_CrimsonSoft: return L(159, 33, 28);
	case EPastelColor::Macaron_PearGreen: return L(160, 217, 174);
	case EPastelColor::Macaron_EmeraldLight: return L(0, 153, 90);
	case EPastelColor::Macaron_Sakura: return L(242, 144, 181);
	case EPastelColor::Macaron_AppleGreen: return L(207, 241, 139);
	case EPastelColor::Macaron_Melon: return L(194, 220, 128);
	case EPastelColor::Macaron_LavenderGray: return L(210, 185, 223);
	case EPastelColor::Macaron_CharcoalSoft: return L(103, 78, 90);
	case EPastelColor::Macaron_Tangerine: return L(255, 132, 94);
	case EPastelColor::Macaron_VioletCream: return L(201, 187, 244);
	case EPastelColor::Macaron_HoneyGold: return L(232, 181, 79);
	case EPastelColor::Macaron_LimeYellow: return L(202, 231, 79);
	case EPastelColor::Macaron_LilacDust: return L(210, 194, 212);
	case EPastelColor::Macaron_PlumSoft: return L(192, 130, 193);

	// ---------------------------
	// ---------------------------
	case EPastelColor::Morandi_DustyRose: return L(207, 180, 180);
	case EPastelColor::Morandi_MutedLilac: return L(178, 170, 190);
	case EPastelColor::Morandi_SlateBlueGray: return L(164, 177, 192);
	case EPastelColor::Morandi_SoftSage: return L(176, 188, 170);
	case EPastelColor::Morandi_LinenCream: return L(220, 212, 196);
	case EPastelColor::Morandi_WarmTaupe: return L(156, 136, 123);
	case EPastelColor::Morandi_MutedTealGray: return L(152, 170, 179);
	case EPastelColor::Morandi_PeachClay: return L(237, 161, 149);
	case EPastelColor::Morandi_SoftAmber: return L(235, 198, 124);
	case EPastelColor::Morandi_StoneGray: return L(218, 213, 210);
	case EPastelColor::Morandi_DeepSeaTeal: return L(104, 150, 161);
	case EPastelColor::Morandi_ConcreteGray: return L(134, 134, 134);
	case EPastelColor::Morandi_AirBlue: return L(127, 154, 173);
	case EPastelColor::Morandi_PowderBlue: return L(142, 184, 200);
	case EPastelColor::Morandi_CornflowerBlue: return L(122, 164, 202);
	case EPastelColor::Morandi_SoftSky: return L(137, 199, 248);
	case EPastelColor::Morandi_BabyBlue: return L(189, 227, 250);
	case EPastelColor::Morandi_PaleIce: return L(212, 243, 248);
	case EPastelColor::Morandi_PaleBlush: return L(246, 220, 221);
	case EPastelColor::Morandi_RoseMist: return L(243, 197, 199);
	case EPastelColor::Morandi_MutedCoral: return L(232, 172, 179);
	case EPastelColor::Morandi_DustyCoral: return L(213, 162, 160);
	case EPastelColor::Morandi_PearlCream: return L(240, 244, 218);
	case EPastelColor::Morandi_PaleOlive: return L(223, 233, 208);
	case EPastelColor::Morandi_SageGreen: return L(189, 204, 175);
	case EPastelColor::Morandi_LavenderFog: return L(222, 210, 234);
	case EPastelColor::Morandi_MauveMist: return L(205, 192, 220);
	case EPastelColor::Morandi_SoftViolet: return L(188, 173, 214);
	case EPastelColor::Morandi_ApricotCream: return L(244, 217, 196);
	case EPastelColor::Morandi_DuskBlue: return L(174, 178, 213);
	case EPastelColor::Morandi_BurntOrange: return L(239, 95, 2);
	case EPastelColor::Morandi_GoldenPear: return L(245, 214, 24);
	case EPastelColor::Morandi_SoftMustard: return L(235, 204, 103);
	case EPastelColor::Morandi_CoffeeBrown: return L(135, 119, 103);
	case EPastelColor::Morandi_OliveMoss: return L(133, 163, 116);
	case EPastelColor::Morandi_DeepRedClay: return L(159, 22, 26);
	case EPastelColor::Morandi_HoneyGold: return L(233, 184, 66);
	case EPastelColor::Morandi_RoseClay: return L(205, 146, 141);

	// ---------------------------
	// ---------------------------
	case EPastelColor::Fresh_BlossomPink: return L(255, 197, 208);
	case EPastelColor::Fresh_MintGreen: return L(181, 225, 174);
	case EPastelColor::Fresh_SkyBlueLight: return L(170, 222, 255);
	case EPastelColor::Fresh_LemonCream: return L(255, 250, 205);
	case EPastelColor::Fresh_BabyBlue: return L(135, 206, 250);
	case EPastelColor::Fresh_AquaMint: return L(138, 204, 183);
	case EPastelColor::Fresh_CottonWhite: return L(250, 250, 245);

	// ---------------------------
	// ---------------------------
	case EPastelColor::Hair_SoftBrown: return L(119, 98, 85);
	case EPastelColor::Hair_DustyBrown: return L(106, 91, 91);
	case EPastelColor::Hair_DeepBrown: return L(70, 56, 51);
	case EPastelColor::Hair_OliveBrown: return L(81, 75, 60);
	case EPastelColor::Hair_SlateBlack: return L(45, 58, 67);
	case EPastelColor::Hair_ChestnutBrown: return L(91, 62, 55);
	case EPastelColor::Hair_AshBrown: return L(85, 82, 69);
	case EPastelColor::Hair_Auburn: return L(120, 63, 41);
	case EPastelColor::Hair_WarmBrown: return L(116, 80, 80);
	case EPastelColor::Hair_PureBlack: return L(31, 27, 20);
	case EPastelColor::Hair_CarbonGray: return L(48, 51, 53);
	case EPastelColor::Hair_MidnightBlack: return L(36, 46, 61);
	case EPastelColor::Hair_DarkChestnut: return L(56, 40, 30);
	case EPastelColor::Hair_DeepAuburn: return L(51, 32, 28);
	case EPastelColor::Hair_InkBlack: return L(29, 20, 17);
	case EPastelColor::Hair_CoffeeBrown: return L(44, 35, 30);
	case EPastelColor::Hair_SmokyBrown: return L(40, 36, 23);
	case EPastelColor::Hair_ShadowBlack: return L(25, 27, 36);
	}

	return FLinearColor::White;
}

static TArray<EPastelColor> PastelPool;
static FRandomStream PastelRng;

static void InitializePastelPool()
{
	int32 Count = static_cast<int32>(EPastelColor::Fresh_CottonWhite) + 1;
	PastelPool.Empty();

	for (int32 i = 0; i < Count; ++i)
	{
		PastelPool.Add(static_cast<EPastelColor>(i));
	}

	for (int32 i = Count - 1; i > 0; --i)
	{
		int32 SwapIndex = PastelRng.RandRange(0, i);
		PastelPool.Swap(i, SwapIndex);
	}
}

static FLinearColor GetRandomPastelColor()
{
	if (PastelPool.Num() == 0)
	{
		PastelRng.Initialize(FMath::Rand());
		InitializePastelPool();
	}

	EPastelColor Color = PastelPool.Last();
	PastelPool.RemoveAt(PastelPool.Num() - 1);

	return GetPastelLinearColor(Color);
}

static FLinearColor GetRandomMacaronColor()
{
	int32 Start = static_cast<int32>(EPastelColor::Macaron_Pink);
	int32 End = static_cast<int32>(EPastelColor::Macaron_PlumSoft);

	int32 Index = PastelRng.RandRange(Start, End);
	return GetPastelLinearColor(static_cast<EPastelColor>(Index));
}

static FLinearColor GetRandomMorandiColor()
{
	int32 Start = static_cast<int32>(EPastelColor::Morandi_DustyRose);
	int32 End = static_cast<int32>(EPastelColor::Morandi_RoseClay);

	int32 Index = PastelRng.RandRange(Start, End);
	return GetPastelLinearColor(static_cast<EPastelColor>(Index));
}

static FLinearColor GetRandomFreshColor()
{
	int32 Start = static_cast<int32>(EPastelColor::Fresh_BlossomPink);
	int32 End = static_cast<int32>(EPastelColor::Fresh_CottonWhite);

	int32 Index = PastelRng.RandRange(Start, End);
	return GetPastelLinearColor(static_cast<EPastelColor>(Index));
}

static FLinearColor GetRandomHairColor()
{
	int32 Start = static_cast<int32>(EPastelColor::Hair_SoftBrown);
	int32 End = static_cast<int32>(EPastelColor::Hair_ShadowBlack);

	int32 Index = PastelRng.RandRange(Start, End);
	return GetPastelLinearColor(static_cast<EPastelColor>(Index));
}

ATongSimCrowdManager::ATongSimCrowdManager()
{
	AgentClassToSpawn = ATongSimCrowdAgent::StaticClass();
	CrowdAgentDecaySettings.bEnableAutomaticDecay = true;
}

void ATongSimCrowdManager::StartForWorld(UWorld* World)
{
	if (!World || !World->IsGameWorld() || World->GetNetMode() == NM_Client)
	{
		return;
	}

	for (TActorIterator<ATongSimCrowdManager> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			It->StartSimulation();
			return;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ATongSimCrowdManager* Manager = World->SpawnActor<ATongSimCrowdManager>(Params))
	{
		Manager->StartSimulation();
	}
}

void ATongSimCrowdManager::StartSimulation()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || World->GetNetMode() == NM_Client || !HasAuthority() || bStarted)
	{
		return;
	}

	if (!bManagerEnabled)
	{
		UE_LOG(LogTemp, Log, TEXT("[TongSim][Server] CrowdManager disabled"));
		return;
	}
	bStarted = true;

	CachedTimeManager = Cast<ATongSimTimeManager>(
		UGameplayStatics::GetActorOfClass(World, ATongSimTimeManager::StaticClass()));
	DiscoverAndRegisterAgents();
}

void ATongSimCrowdManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bStarted = false;
	Super::EndPlay(EndPlayReason);
}

void ATongSimCrowdManager::ApplyCrowdManagerDecaySettingsToAgent(ATongSimCrowdAgent* Agent) const
{
	if (!bOverrideCrowdAgentDecaySettings || !IsValid(Agent) || Agent->HasEnvironmentDecay())
	{
		return;
	}

	Agent->bAutoApplyDecayDefaultsFromType = false;
	Agent->AutoDecaySettings = CrowdAgentDecaySettings;
}

void ATongSimCrowdManager::ApplyCrowdManagerZAxisAdaptationSettingsToAgent(ATongSimCrowdAgent* Agent) const
{
	if (!bOverrideCrowdAgentZAxisAdaptation || !IsValid(Agent))
	{
		return;
	}

	Agent->bEnableZAxisAdaptation = bCrowdAgentZAxisAdaptationEnabled;
	Agent->SyncMovementGroundAdaptationSettings();
}

int32 ATongSimCrowdManager::ApplyCrowdManagerDecaySettingsToManagedAgents()
{
	if (!bOverrideCrowdAgentDecaySettings)
	{
		return 0;
	}

	int32 AppliedCount = 0;
	for (const TPair<int32, ATongSimCrowdAgent*>& Pair : ManagedAgents)
	{
		if (IsValid(Pair.Value))
		{
			ApplyCrowdManagerDecaySettingsToAgent(Pair.Value);
			++AppliedCount;
		}
	}

	return AppliedCount;
}

int32 ATongSimCrowdManager::ApplyCrowdManagerZAxisAdaptationSettingsToManagedAgents()
{
	if (!bOverrideCrowdAgentZAxisAdaptation)
	{
		return 0;
	}

	int32 AppliedCount = 0;
	for (const TPair<int32, ATongSimCrowdAgent*>& Pair : ManagedAgents)
	{
		if (IsValid(Pair.Value))
		{
			ApplyCrowdManagerZAxisAdaptationSettingsToAgent(Pair.Value);
			++AppliedCount;
		}
	}

	return AppliedCount;
}

void ATongSimCrowdManager::DiscoverAndRegisterAgents()
{
	for (auto It = ManagedAgents.CreateIterator(); It; ++It)
	{
		if (!IsValid(It.Value()) || It.Value()->GetWorld() != GetWorld())
		{
			It.RemoveCurrent();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[TongSIMCrowdManager] Scanning world for manageable actors..."));

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATongSimCrowdAgent::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (ATongSimCrowdAgent* Agent = Cast<ATongSimCrowdAgent>(Actor))
		{
			if (Agent->AgentId > 0)
			{
				if (ATongSimCrowdAgent* ExistingAgent = ManagedAgents.FindRef(Agent->AgentId);
					ExistingAgent && ExistingAgent != Agent)
				{
					UE_LOG(
						LogTemp,
						Warning,
						TEXT(
							"[TongSIMCrowdManager] Duplicate AgentId %d found on '%s'. Existing actor '%s' will be kept."
						),
						Agent->AgentId,
						*Agent->GetName(),
						*ExistingAgent->GetName());
					continue;
				}

				ManagedAgents.Add(Agent->AgentId, Agent);
				Agent->RegisterResidentView();
				ApplyCrowdManagerDecaySettingsToAgent(Agent);
				ApplyCrowdManagerZAxisAdaptationSettingsToAgent(Agent);
			}
			else
			{
				UE_LOG(LogTemp, Warning,
				       TEXT("[TongSIMCrowdManager] Agent '%s' has an invalid ID (%d) and will not be managed."),
				       *Agent->GetName(), Agent->AgentId);
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[TongSIMCrowdManager] Agent discovery complete. Registered %d agents."),
	       ManagedAgents.Num());
}

//
bool ATongSimCrowdManager::SpawnOneOnGameThread(const FTongSimAgentSpawnParams& Params)
{
	bool bSpawnSuccess = false;

	if (!AgentClassToSpawn)
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentClassToSpawn is not set!"));
		return bSpawnSuccess;
	}
	UClass* ClassToUse = AgentClassToSpawn;

	UWorld* World = GetWorld();
	if (!World) return bSpawnSuccess;;

	if (World && ClassToUse)
	{
		FTransform FinalTransform = Params.SpawnTransform;

		if (Params.bRandomSpawnInCircle)
		{
			FVector Origin = Params.RandomCircleCenter;
			if (Origin.IsZero())
			{
				Origin = Params.SpawnTransform.GetLocation();
			}

			class UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());

			if (NavSystem)
			{
				FNavLocation ResultLocation;

				if (NavSystem->GetRandomReachablePointInRadius(Origin, Params.RandomCircleRadius, ResultLocation))
				{
					FVector ValidLoc = ResultLocation.Location;
					FinalTransform.SetLocation(ValidLoc);
					UE_LOG(LogTemp, Log, TEXT("[GRPC] Spawned at NavMesh point: %s"), *ValidLoc.ToString());
				}
				else
				{
					UE_LOG(LogTemp, Warning,
					       TEXT("[GRPC] Failed to find reachable point within Radius %.2f. Spawning at Origin."),
					       Params.RandomCircleRadius);
					FinalTransform.SetLocation(Origin);
				}
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[GRPC] No NavSystem found. Spawning at Origin directly."));
				FinalTransform.SetLocation(Origin);
			}
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Name = FName(*Params.Name);
		SpawnParams.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		FString BlueprintPath = "/Game/VR_Control/BP_NPC.BP_NPC_C";
		UClass* NPCBlueprintClass = LoadClass<ATongSimCrowdAgent>(nullptr, *BlueprintPath);
		if (!NPCBlueprintClass)
		{
			return false;
		}

		ATongSimCrowdAgent* NewAgent = World->SpawnActorDeferred<ATongSimCrowdAgent>(
			NPCBlueprintClass, //ClassToUse,
			FinalTransform,
			nullptr,
			nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn
		);
		if (!NewAgent)
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to spawn ATongSimCrowdAgent"));
			return false;
		}

		const float RootCapsuleGroundClearance = GetRootCapsuleGroundClearance(NewAgent);
		if (RootCapsuleGroundClearance > KINDA_SMALL_NUMBER)
		{
			float GroundZ = 0.0f;
			FVector SpawnLocationForGrounding = FinalTransform.GetLocation();
			if (TryResolveSpawnGroundZ(World, NewAgent, SpawnLocationForGrounding, GroundZ))
			{
				SpawnLocationForGrounding.Z = GroundZ + RootCapsuleGroundClearance;
				FinalTransform.SetLocation(SpawnLocationForGrounding);
				NewAgent->SetActorLocation(SpawnLocationForGrounding, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}

		// Deferred spawn properties must be initialized before FinishSpawning for OnConstruction/BeginPlay.
		NewAgent->AgentId = Params.AgentId;
		NewAgent->Skin = Params.Skin;
		NewAgent->Name = Params.Name;
		NewAgent->GroupId = Params.GroupId;
		NewAgent->MaxVel = Params.MaxVel;
		NewAgent->Type = Params.Type;
		NewAgent->SyncMovementSpeedLimit();
		NewAgent->bEnableZAxisAdaptation = Params.bEnableZAxisAdaptation;
		NewAgent->CachedWorld = World;
		ApplyCrowdManagerZAxisAdaptationSettingsToAgent(NewAgent);

		NewAgent->Position = FinalTransform.GetLocation();
		NewAgent->Orientation = FinalTransform.GetRotation();

		auto Round2 = [](float Value)
		{
			return FMath::RoundToFloat(Value * 100.f) / 100.f;
		};
		float SocialForceFactor = Round2(25.f * Params.MaxVel * Params.MaxVel);
		float ObstacleForceFactor = Round2(5.f * Params.MaxVel);

		NewAgent->SocialForceFactor = SocialForceFactor;
		NewAgent->ObstacleForceFactor = ObstacleForceFactor;
		NewAgent->GoalForceFactor = Params.GoalForceFactor;
		NewAgent->OtherForceFactor = Params.OtherForceFactor;
		NewAgent->States = Params.States;
		NewAgent->bAutonomousEmployment = Params.bAutonomousEmployment;
		NewAgent->CarePolicy = Params.CarePolicy;
		NewAgent->HealthCare.bEnabled = Params.CarePolicy.bEnabled;
		NewAgent->MotivationProfile = Params.MotivationProfile;
		if (bOverrideCrowdAgentDecaySettings)
		{
			ApplyCrowdManagerDecaySettingsToAgent(NewAgent);
		}
		else
		{
			NewAgent->bAutoApplyDecayDefaultsFromType = Params.bAutoApplyDecayDefaultsFromType;
			if (NewAgent->bAutoApplyDecayDefaultsFromType)
			{
				NewAgent->ApplyDefaultAutoDecaySettingsForCurrentType();
			}
			else
			{
				NewAgent->AutoDecaySettings = Params.AutoDecaySettings;
			}
		}

		FTongSimAgentInitData D = ToInitData(Params);
		D.ClothUpTint = GetRandomPastelColor();
		D.ClothUpTint2 = GetRandomPastelColor();
		D.ClothLowTint = GetRandomPastelColor();
		D.SocksTint = GetRandomMorandiColor(); //Morandi
		D.ShoesTint = GetRandomPastelColor();
		D.ShoesTint2 = GetRandomPastelColor();
		D.HairTint = GetRandomHairColor(); //Hair
		D.NPCMatIndex = PastelRng.RandRange(0, NewAgent->GetNPCMatNum() - 1);
		NewAgent->Server_SetInitData(D);

		NewAgent->FinishSpawning(FinalTransform);
		NewAgent->SetEnvironmentDecay(Params.EnvironmentDecay);

		if (NewAgent->AgentId > 0)
		{
			if (!ManagedAgents.Contains(NewAgent->AgentId))
			{
				ManagedAgents.Add(NewAgent->AgentId, NewAgent);
				NewAgent->RegisterResidentView();
				UE_LOG(LogTemp, Log, TEXT("[GRPC] Added Agent %d to Manager Map directly."), NewAgent->AgentId);
			}
			else
			{
				UE_LOG(LogTemp, Error,
				       TEXT("[GRPC] Unexpected: Agent ID %d already exists when adding to Map."),
				       NewAgent->AgentId);
				NewAgent->Destroy();
				bSpawnSuccess = false;
				return bSpawnSuccess;
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[GRPC] Spawned Agent has invalid ID (%d), not added to Map."),
			       NewAgent->AgentId);
		}

		bSpawnSuccess = true;
		UE_LOG(LogTemp, Log, TEXT("[GRPC] Successfully spawned agent: %s (ID: %d) at %s"),
		       *Params.Name, Params.AgentId, *FinalTransform.GetLocation().ToString());
	}

	return bSpawnSuccess;
}

bool ATongSimCrowdManager::GRPC_SpawnOneCrowdAgent(const FTongSimAgentSpawnParams& Params)
{
	if (IsInGameThread())
	{
		return SpawnOneOnGameThread(Params);
	}

	bool bSpawnSuccess = false;
	FTongSimAgentSpawnParams ParamsCopy = Params;

	FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, ParamsCopy, &bSpawnSuccess]()
		{
			bSpawnSuccess = SpawnOneOnGameThread(ParamsCopy);
		},
		TStatId(), nullptr, ENamedThreads::GameThread);

	FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	return bSpawnSuccess;
}

bool ATongSimCrowdManager::DeleteCrowdAgentOnGameThread(int32 AgentID)
{
	if (AgentID <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GRPC] DeleteCrowdAgent failed: invalid AgentID %d."), AgentID);
		return false;
	}

	ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentID);

	// Fall back to searching the current world by AgentId if the registry has not refreshed yet.
	if (!IsValid(Agent))
	{
		if (UWorld* World = GetWorld())
		{
			TArray<AActor*> FoundActors;
			UGameplayStatics::GetAllActorsOfClass(World, ATongSimCrowdAgent::StaticClass(), FoundActors);
			for (AActor* Actor : FoundActors)
			{
				ATongSimCrowdAgent* Candidate = Cast<ATongSimCrowdAgent>(Actor);
				if (IsValid(Candidate) && Candidate->AgentId == AgentID)
				{
					Agent = Candidate;
					break;
				}
			}
		}
	}

	if (!IsValid(Agent))
	{
		ManagedAgents.Remove(AgentID);
		UE_LOG(LogTemp, Warning, TEXT("[GRPC] DeleteCrowdAgent failed: Agent %d not found."), AgentID);
		return false;
	}

	const FString AgentName = Agent->GetName();

	const bool bAlreadyBeingDestroyed = Agent->IsActorBeingDestroyed() || Agent->IsPendingKillPending();
	const bool bDestroyIssued = bAlreadyBeingDestroyed || Agent->Destroy();
	if (!bDestroyIssued)
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] DeleteCrowdAgent failed: Destroy returned false for Agent %d (%s)."),
		       AgentID, *AgentName);
		return false;
	}

	for (auto It = ManagedAgents.CreateIterator(); It; ++It)
	{
		ATongSimCrowdAgent* ManagedAgent = It.Value();
		if (!IsValid(ManagedAgent) || ManagedAgent == Agent || ManagedAgent->AgentId == AgentID || It.Key() == AgentID)
		{
			It.RemoveCurrent();
		}
	}

	const int32 SpawnedIndex = SpawnedAgents.IndexOfByKey(Agent);
	if (SpawnedIndex != INDEX_NONE)
	{
		SpawnedAgents.RemoveAt(SpawnedIndex, 1, EAllowShrinking::No);
	}

	UE_LOG(LogTemp, Log, TEXT("[GRPC] Deleted CrowdAgent %d (%s) from environment."), AgentID, *AgentName);
	return true;
}

bool ATongSimCrowdManager::GRPC_DeleteCrowdAgent(int32 AgentID)
{
	if (IsInGameThread())
	{
		return DeleteCrowdAgentOnGameThread(AgentID);
	}

	bool bDeleteSuccess = false;
	FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, AgentID, &bDeleteSuccess]()
		{
			bDeleteSuccess = DeleteCrowdAgentOnGameThread(AgentID);
		},
		TStatId(), nullptr, ENamedThreads::GameThread);

	FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	return bDeleteSuccess;
}

TArray<FCrowdAgentState> ATongSimCrowdManager::GRPC_GetManagedAgentStates()
{
	TArray<FCrowdAgentState> Result;
	Result.Reserve(ManagedAgents.Num());

	auto BuildManagedAgentState = [this](const ATongSimCrowdAgent* Agent)
	{
		FCrowdAgentState State;
		State.AgentId = Agent->AgentId;
		State.GroupId = Agent->GroupId;
		State.Name = Agent->Name;
		State.Job = Agent->Job;
		State.EducationLevel = Agent->EducationLevel;
		State.AbilityProfile = Agent->AbilityProfile;
		State.MotivationProfile = Agent->MotivationProfile;
		State.MBTI = Agent->MBTI;
		State.LongTermGoal = Agent->LongTermGoal;
		State.Location = Agent->GetActorLocation();
		State.CurrentTarget = Agent->GoalsPos.Num() > 0 ? Agent->GoalsPos[0].ToString() : FString();
		State.CurrentTime = CachedTimeManager ? CachedTimeManager->CurrentSimTime : FSimDateTime();
		State.Wealth = Agent->States.Wealth.CurrentValue;
		State.Health = Agent->States.Health.CurrentValue;
		State.HealthCare = Agent->HealthCare;
		State.Energy = Agent->States.Energy.CurrentValue;
		State.Mood = Agent->States.Mood.CurrentValue;
		State.Reputation = Agent->States.Reputation.CurrentValue;
		State.EmploymentVenueId = Agent->States.EmploymentVenueId;
		State.EmploymentVenueName = Agent->States.EmploymentVenueName;
		State.bSeekingEmployment = Agent->IsSeekingEmployment();
		State.AutomaticNeedDecayMultiplier = Agent->GetAutomaticNeedDecayMultiplier();
		State.CurrentActionState = Agent->States.CurrentActionState;
		State.dstate = Agent->DState;
		return State;
	};

	for (const auto& Pair : ManagedAgents)
	{
		const ATongSimCrowdAgent* Agent = Pair.Value;
		if (!IsValid(Agent)) continue;

		Result.Add(BuildManagedAgentState(Agent));
	}
	return Result;
}

TArray<FCrowdAgentState> ATongSimCrowdManager::GRPC_GetManagedAgentStates(int32 AgentId)
{
	TArray<FCrowdAgentState> Result;

	const ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentId);
	if (!IsValid(Agent))
	{
		return Result;
	}

	FCrowdAgentState State;
	State.AgentId = Agent->AgentId;
	State.GroupId = Agent->GroupId;
	State.Name = Agent->Name;
	State.Job = Agent->Job;
	State.EducationLevel = Agent->EducationLevel;
	State.AbilityProfile = Agent->AbilityProfile;
	State.MotivationProfile = Agent->MotivationProfile;
	State.MBTI = Agent->MBTI;
	State.LongTermGoal = Agent->LongTermGoal;
	State.Location = Agent->GetActorLocation();
	State.CurrentTarget = Agent->GoalsPos.Num() > 0 ? Agent->GoalsPos[0].ToString() : FString();
	State.CurrentTime = CachedTimeManager ? CachedTimeManager->CurrentSimTime : FSimDateTime();
	State.Wealth = Agent->States.Wealth.CurrentValue;
	State.Health = Agent->States.Health.CurrentValue;
	State.HealthCare = Agent->HealthCare;
	State.Energy = Agent->States.Energy.CurrentValue;
	State.Mood = Agent->States.Mood.CurrentValue;
	State.Reputation = Agent->States.Reputation.CurrentValue;
	State.EmploymentVenueId = Agent->States.EmploymentVenueId;
	State.EmploymentVenueName = Agent->States.EmploymentVenueName;
	State.bSeekingEmployment = Agent->IsSeekingEmployment();
	State.AutomaticNeedDecayMultiplier = Agent->GetAutomaticNeedDecayMultiplier();
	State.CurrentActionState = Agent->States.CurrentActionState;
	State.dstate = Agent->DState;

	Result.Add(State);
	return Result;
}

// Returns valid managed agents in input order, skipping missing or invalid agents without placeholders.
TArray<FCrowdAgentState> ATongSimCrowdManager::GRPC_GetManagedAgentStates(const TArray<int32>& AgentIds)
{
	TArray<FCrowdAgentState> Result;
	Result.Reserve(AgentIds.Num());

	for (int32 AgentId : AgentIds)
	{
		const ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentId);
		if (!IsValid(Agent))
		{
			continue;
		}

		FCrowdAgentState State;
		State.AgentId = Agent->AgentId;
		State.GroupId = Agent->GroupId;
		State.Name = Agent->Name;
		State.Job = Agent->Job;
		State.EducationLevel = Agent->EducationLevel;
		State.AbilityProfile = Agent->AbilityProfile;
		State.MotivationProfile = Agent->MotivationProfile;
		State.MBTI = Agent->MBTI;
		State.LongTermGoal = Agent->LongTermGoal;
		State.Location = Agent->GetActorLocation();
		State.CurrentTarget = Agent->GoalsPos.Num() > 0 ? Agent->GoalsPos[0].ToString() : FString();
		State.CurrentTime = CachedTimeManager ? CachedTimeManager->CurrentSimTime : FSimDateTime();
		State.Wealth = Agent->States.Wealth.CurrentValue;
		State.Health = Agent->States.Health.CurrentValue;
		State.HealthCare = Agent->HealthCare;
		State.Energy = Agent->States.Energy.CurrentValue;
		State.Mood = Agent->States.Mood.CurrentValue;
		State.Reputation = Agent->States.Reputation.CurrentValue;
		State.EmploymentVenueId = Agent->States.EmploymentVenueId;
		State.EmploymentVenueName = Agent->States.EmploymentVenueName;
		State.bSeekingEmployment = Agent->IsSeekingEmployment();
		State.AutomaticNeedDecayMultiplier = Agent->GetAutomaticNeedDecayMultiplier();
		State.CurrentActionState = Agent->States.CurrentActionState;
		State.dstate = Agent->DState;

		Result.Add(State);
	}

	return Result;
}

// Accept new movement goals only while the agent is Idle or Moving.
bool ATongSimCrowdManager::GRPC_UpdateAgentGoalOnline(int32 AgentID, FVector NewGoalLocation, FString reason_brief)
{
	ATongSimCrowdAgent* AgentActor = FindManagedAgentById(AgentID);
	if (IsValid(AgentActor) && AgentActor->IsCareActionBlocked()) return false;
	if (!IsValid(AgentActor))
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d is invalid."), AgentID);
		return false;
	}
	WriteThoughtTextOnReceive(AgentActor, reason_brief);
	if (AgentActor->States.CurrentActionState != EResidentActionState::Idle &&
		AgentActor->States.CurrentActionState != EResidentActionState::Moving)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[GRPC] Agent %d cannot enter Moving from current state %s. Only Idle or Moving are allowed."),
			AgentID,
			*StaticEnum<EResidentActionState>()->GetNameStringByValue(static_cast<int64>(AgentActor->States.
				CurrentActionState)));
		return false;
	}

	AgentActor->SetVisualMoveInput(0.f, 0.f);
	AgentActor->CancelSoftStop();
	AgentActor->GoalsPos.Empty();
	AgentActor->GoalsOrient.Empty();

	FString MoveMessage;
	const bool bMoveAccepted = AgentActor->RequestAIControllerMoveToLocation(NewGoalLocation, MoveMessage);
	if (bMoveAccepted)
	{
		UE_LOG(
			LogTemp,
			Log,
			TEXT("[GRPC] Agent %d AIController MoveTo accepted. target=%s message=%s"),
			AgentID,
			*NewGoalLocation.ToString(),
			*MoveMessage);
	}
	else
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[GRPC] Agent %d AIController MoveTo failed. target=%s message=%s"),
			AgentID,
			*NewGoalLocation.ToString(),
			*MoveMessage);
	}
	return bMoveAccepted;
}

bool ATongSimCrowdManager::GRPC_StopMove(int32 AgentID)
{
	ATongSimCrowdAgent* AgentActor = FindManagedAgentById(AgentID);
	if (!IsValid(AgentActor) || !IsValid(AgentActor->MovementComponent))
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d is invalid or missing movement component."), AgentID);
		return false;
	}

	AgentActor->GoalsPos.Empty();
	AgentActor->GoalsOrient.Empty();
	AgentActor->CancelSoftStop();
	AgentActor->StopAIControllerMove();
	AgentActor->MovementComponent->StopAgentImmediately();
	AgentActor->SetResidentActionState(EResidentActionState::Idle);

	UE_LOG(LogTemp, Log, TEXT("[GRPC] Agent %d stopped immediately and switched to Idle."), AgentID);
	return true;
}

// Personalized venue snapshots require a stopped agent inside the venue service area.
FCrowdCurrentVenueSnapshotResult ATongSimCrowdManager::GRPC_GetCurrentVenueSnapshotForAgent(
	int32 AgentID, int32 MaxBulletinMessages)
{
	FCrowdCurrentVenueSnapshotResult Result;
	Result.AgentId = AgentID;

	ATongSimCrowdAgent* AgentActor = FindManagedAgentById(AgentID);
	if (!IsValid(AgentActor))
	{
		Result.Message = FString::Printf(TEXT("Agent %d does not exist or is invalid."), AgentID);
		return Result;
	}

	if (AgentActor->States.CurrentActionState != EResidentActionState::Idle)
	{
		Result.Message = FString::Printf(TEXT("Agent %d is not Idle and cannot inspect venue information right now."), AgentID);
		return Result;
	}

	ATongSimVenueAgent* Venue = FindCurrentVenueForAgent(AgentActor);
	if (!IsValid(Venue))
	{
		Result.Message = FString::Printf(TEXT("Agent %d is not within any Venue service area."), AgentID);
		return Result;
	}

	Result.Snapshot = Venue->GetVenueSnapshot(AgentActor);
	Result.VenueId = Result.Snapshot.VenueId;
	Result.VenueName = Result.Snapshot.VenueName;
	Result.bSuccess = true;
	Result.Message = FString::Printf(
		TEXT("Agent %d has stopped inside venue %s (ID=%s) and can read its personalized snapshot."),
		AgentID,
		*Result.VenueName,
		*Result.VenueId);
	return Result;
}

FCrowdCurrentVenueActionResult ATongSimCrowdManager::GRPC_ExecuteCurrentVenueActionForAgent(
	int32 AgentID,
	EVenueResidentActionType ActionType,
	float TauSimSeconds,
	float Quantity,
	int32 MaxBulletinMessages,
	FString reason_brief,
	ETongSimRoleId Job, FString ExpectedVenueId, float MaxUnitPrice)
{
	FCrowdCurrentVenueActionResult Result;
	Result.AgentId = AgentID;

	ATongSimCrowdAgent* AgentActor = FindManagedAgentById(AgentID);
	if (!IsValid(AgentActor))
	{
		Result.Message = FString::Printf(TEXT("Agent %d does not exist or is invalid."), AgentID);
		Result.InteractionResult.Message = Result.Message;
		return Result;
	}
	WriteThoughtTextOnReceive(AgentActor, reason_brief);

	if (ActionType != EVenueResidentActionType::Idle && AgentActor->IsCareActionBlocked())
	{
		Result.Message = TEXT("The resident is receiving or providing assistance.");
		Result.InteractionResult.Message = Result.Message;
		return Result;
	}
	if (ActionType == EVenueResidentActionType::Resign)
	{
		Result.bSuccess = AgentActor->ResignEmployment(Result.Message);
		Result.InteractionResult.bSuccess = Result.bSuccess;
		Result.InteractionResult.Message = Result.Message;
		return Result;
	}

	ATongSimVenueAgent* Venue = FindCurrentVenueForAgent(AgentActor);

	if (ActionType == EVenueResidentActionType::Idle)
	{
		if (IsValid(Venue))
		{
			Result.InteractionResult = Venue->ResidentChooseWait(AgentActor, TauSimSeconds);
			Result.UpdatedSnapshot = Venue->GetVenueSnapshot(AgentActor);
			Result.VenueId = Result.UpdatedSnapshot.VenueId;
			Result.VenueName = Result.UpdatedSnapshot.VenueName;
		}
		else
		{
			AgentActor->SetResidentActionState(EResidentActionState::Idle);
			Result.InteractionResult.bSuccess = true;
			Result.InteractionResult.Message = FString::Printf(
				TEXT("Wait request accepted. Agent %d is outside all Venue service areas, but wait/idle does not require being inside a Venue."),
				AgentID);
			Result.UpdatedSnapshot = FVenueAgentGrpcSnapshot();
			Result.VenueId = "";
			Result.VenueName.Reset();
		}

		Result.bSuccess = Result.InteractionResult.bSuccess;
		Result.Message = Result.InteractionResult.Message;
		return Result;
	}

	if (!IsValid(Venue))
	{
		Result.Message = FString::Printf(TEXT("Agent %d is not within any Venue service area."), AgentID);
		Result.InteractionResult.Message = Result.Message;
		return Result;
	}

	switch (ActionType)
	{
	case EVenueResidentActionType::Consume:
		if (!ExpectedVenueId.IsEmpty() && Venue->GetVenueIdentifier() != ExpectedVenueId)
		{
			Result.Message = FString::Printf(TEXT("This purchase selected %s, but you are currently at %s. Please select again."),
				*ExpectedVenueId, *Venue->VenueName);
			Result.InteractionResult.Message = Result.Message;
			return Result;
		}
		Result.InteractionResult = Venue->ResidentChooseConsume(AgentActor, Quantity, TauSimSeconds, MaxUnitPrice);
		break;
	case EVenueResidentActionType::Work:
		Result.InteractionResult = Venue->ResidentChooseWork(AgentActor, Job, TauSimSeconds);
		break;
	case EVenueResidentActionType::Rest:
		Result.InteractionResult = Venue->ResidentChooseRest(AgentActor, TauSimSeconds);
		break;
	case EVenueResidentActionType::Move:
		Result.InteractionResult.bSuccess = true;
		Result.InteractionResult.Message = TEXT("Move is not an internal Venue interaction. To leave this venue, call the movement tool and choose a destination based on your current state and past experience.");
		Result.bSuccess = true;
		Result.Message = Result.InteractionResult.Message;
		Result.VenueId = "";
		Result.VenueName.Reset();
		Result.UpdatedSnapshot = FVenueAgentGrpcSnapshot();
		return Result;
	case EVenueResidentActionType::Idle:
		Result.InteractionResult = Venue->ResidentChooseWait(AgentActor, TauSimSeconds);
		break;
	default:
		Result.InteractionResult.bSuccess = false;
		Result.InteractionResult.Message = FString::Printf(
			TEXT("Agent %d submitted an unsupported action type at venue %s."),
			AgentActor->AgentId,
			*Venue->GetName());
		break;
	}

	Result.UpdatedSnapshot = Venue->GetVenueSnapshot(AgentActor);
	Result.VenueId = Result.UpdatedSnapshot.VenueId;
	Result.VenueName = Result.UpdatedSnapshot.VenueName;
	Result.bSuccess = Result.InteractionResult.bSuccess;
	Result.Message = Result.InteractionResult.Message;
	return Result;
}

ATongSimCrowdAgent* ATongSimCrowdManager::FindManagedAgentById(int32 AgentID) const
{
	if (ATongSimCrowdAgent* const* FoundAgent = ManagedAgents.Find(AgentID))
	{
		if (IsValid(*FoundAgent) && (*FoundAgent)->AgentId == AgentID)
		{
			return *FoundAgent;
		}
	}

	for (const TPair<int32, ATongSimCrowdAgent*>& Pair : ManagedAgents)
	{
		ATongSimCrowdAgent* Agent = Pair.Value;
		if (IsValid(Agent) && Agent->AgentId == AgentID)
		{
			return Agent;
		}
	}

	return nullptr;
}

// If service areas overlap, use the venue nearest to the resident.
ATongSimVenueAgent* ATongSimCrowdManager::FindCurrentVenueForAgent(const ATongSimCrowdAgent* Agent) const
{
	if (!IsValid(Agent))
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	if (ATongSimVenueManager* VenueManager = Cast<ATongSimVenueManager>(
		UGameplayStatics::GetActorOfClass(World, ATongSimVenueManager::StaticClass())))
	{
		return VenueManager->FindCurrentVenueForAgent(Agent);
	}

	return nullptr;
}

FCrowdMoneyTransferResult ATongSimCrowdManager::GRPC_LendMoneyToVRCharacter(
	int32 CrowdAgentId,
	int32 VRCharacterAgentId,
	float Amount)
{
	if (IsInGameThread())
	{
		FCrowdMoneyTransferResult Result;
		Result.CrowdAgentId = CrowdAgentId;
		Result.VRCharacterAgentId = VRCharacterAgentId;
		Result.TransferredAmount = FMath::Max(0.0f, Amount);

		ATongSimCrowdAgent* CrowdAgent = FindManagedAgentById(CrowdAgentId);
		if (!IsValid(CrowdAgent))
		{
			Result.Message = FString::Printf(TEXT("CrowdAgent %d does not exist or is invalid."), CrowdAgentId);
			return Result;
		}

		ATongSimVRCharacterAgent* VRCharacterAgent = FindVRCharacterAgentById(GetWorld(), VRCharacterAgentId);
		if (!IsValid(VRCharacterAgent))
		{
			Result.CrowdAgentWealth = CrowdAgent->States.Wealth.CurrentValue;
			Result.Message = FString::Printf(TEXT("VRCharacterAgent %d does not exist or is invalid."), VRCharacterAgentId);
			return Result;
		}

		return CrowdAgent->LendMoneyToVRCharacter(VRCharacterAgent, Amount);
	}

	FCrowdMoneyTransferResult Result;
	FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, CrowdAgentId, VRCharacterAgentId, Amount, &Result]()
		{
			Result = GRPC_LendMoneyToVRCharacter(CrowdAgentId, VRCharacterAgentId, Amount);
		},
		TStatId(), nullptr, ENamedThreads::GameThread);

	FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	return Result;
}

FCrowdMoneyTransferResult ATongSimCrowdManager::GRPC_RepayMoneyToCrowdAgent(
	int32 VRCharacterAgentId,
	int32 CrowdAgentId,
	float Amount)
{
	if (IsInGameThread())
	{
		FCrowdMoneyTransferResult Result;
		Result.CrowdAgentId = CrowdAgentId;
		Result.VRCharacterAgentId = VRCharacterAgentId;
		Result.TransferredAmount = FMath::Max(0.0f, Amount);

		ATongSimVRCharacterAgent* VRCharacterAgent = FindVRCharacterAgentById(GetWorld(), VRCharacterAgentId);
		if (!IsValid(VRCharacterAgent))
		{
			Result.Message = FString::Printf(TEXT("VRCharacterAgent %d does not exist or is invalid."), VRCharacterAgentId);
			return Result;
		}

		ATongSimCrowdAgent* CrowdAgent = FindManagedAgentById(CrowdAgentId);
		if (!IsValid(CrowdAgent))
		{
			Result.VRCharacterAgentWealth = VRCharacterAgent->States.Wealth.CurrentValue;
			Result.Message = FString::Printf(TEXT("CrowdAgent %d does not exist or is invalid."), CrowdAgentId);
			return Result;
		}

		return VRCharacterAgent->RepayMoneyToCrowdAgent(CrowdAgent, Amount);
	}

	FCrowdMoneyTransferResult Result;
	FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, VRCharacterAgentId, CrowdAgentId, Amount, &Result]()
		{
			Result = GRPC_RepayMoneyToCrowdAgent(VRCharacterAgentId, CrowdAgentId, Amount);
		},
		TStatId(), nullptr, ENamedThreads::GameThread);

	FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	return Result;
}

bool ATongSimCrowdManager::GRPC_LLMSpeak(int32 AgentID, const FString& InText, FString reason_brief)
{
	if (IsInGameThread())
	{
		ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentID);
		if (!IsValid(Agent))
		{
			UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d does not exist or is invalid."), AgentID);
			return false;
		}

		WriteThoughtTextOnReceive(Agent, reason_brief);
		Agent->LLMSpeak(InText);
		return true;
	}

	bool bTriggered = false;
	const FString TextCopy = InText;
	const FString ReasonBriefCopy = reason_brief;

	FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, AgentID, TextCopy, ReasonBriefCopy, &bTriggered]()
		{
			ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentID);
			if (!IsValid(Agent))
			{
				UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d does not exist or is invalid."), AgentID);
				bTriggered = false;
				return;
			}

			WriteThoughtTextOnReceive(Agent, ReasonBriefCopy);
			Agent->LLMSpeak(TextCopy);
			bTriggered = true;
		},
		TStatId(), nullptr, ENamedThreads::GameThread);

	FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	return bTriggered;
}

bool ATongSimCrowdManager::GRPC_LLMReject(int32 AgentID, const FString& InText, FString reason_brief)
{
	if (IsInGameThread())
	{
		ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentID);
		if (!IsValid(Agent))
		{
			UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d does not exist or is invalid."), AgentID);
			return false;
		}

		WriteThoughtTextOnReceive(Agent, reason_brief);
		Agent->LLMRejectDialog(InText);
		return true;
	}

	bool bTriggered = false;
	const FString TextCopy = InText;
	const FString ReasonBriefCopy = reason_brief;

	FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, AgentID, TextCopy, ReasonBriefCopy, &bTriggered]()
		{
			ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentID);
			if (!IsValid(Agent))
			{
				UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d does not exist or is invalid."), AgentID);
				bTriggered = false;
				return;
			}

			WriteThoughtTextOnReceive(Agent, ReasonBriefCopy);
			Agent->LLMRejectDialog(TextCopy);
			bTriggered = true;
		},
		TStatId(), nullptr, ENamedThreads::GameThread);

	FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	return bTriggered;
}

bool ATongSimCrowdManager::GRPC_LLMAccept(int32 AgentID, const FString& InText, FString reason_brief)
{
	if (IsInGameThread())
	{
		ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentID);
		if (!IsValid(Agent))
		{
			UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d does not exist or is invalid."), AgentID);
			return false;
		}

		WriteThoughtTextOnReceive(Agent, reason_brief);
		Agent->LLMAcceptDialog(InText);
		return true;
	}

	bool bTriggered = false;
	const FString TextCopy = InText;
	const FString ReasonBriefCopy = reason_brief;

	FGraphEventRef Task = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, AgentID, TextCopy, ReasonBriefCopy, &bTriggered]()
		{
			ATongSimCrowdAgent* Agent = FindManagedAgentById(AgentID);
			if (!IsValid(Agent))
			{
				UE_LOG(LogTemp, Error, TEXT("[GRPC] AgentID %d does not exist or is invalid."), AgentID);
				bTriggered = false;
				return;
			}

			WriteThoughtTextOnReceive(Agent, ReasonBriefCopy);
			Agent->LLMAcceptDialog(TextCopy);
			bTriggered = true;
		},
		TStatId(), nullptr, ENamedThreads::GameThread);

	FTaskGraphInterface::Get().WaitUntilTaskCompletes(Task);
	return bTriggered;
}

bool ATongSimCrowdManager::GRPC_dlg_request(int32 AID, int32 BID, const FString& InText, FString reason_brief)
{
	ATongSimCrowdAgent* AAgent = FindManagedAgentById(AID);
	ATongSimCrowdAgent* BAgent = FindManagedAgentById(BID);
	if (!AAgent || !BAgent)
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] Dialog request failed: AID %d or BID %d does not exist."), AID, BID);
		return false;
	}

	WriteThoughtTextOnReceive(AAgent, reason_brief);

	if (BAgent->DState.is_on_talking)
	{
		return false;
	}

	AAgent->DState.is_on_talking = true;
	AAgent->DState.last_msg_time = CachedTimeManager->CurrentSimTime.ToString();

	BAgent->DState.event_type = EDialogEventType::user_interrupt;
	BAgent->DState.content = InText;
	BAgent->DState.dialog_id = FGuid::NewGuid().ToString();
	BAgent->DState.sender = FString::FromInt(AID);

	BAgent->DState.last_msg_time = AAgent->DState.last_msg_time;

	return true;
}

bool ATongSimCrowdManager::GRPC_dlg_reject(int32 BID, int32 CID, const FString& InText, FString reason_brief)
{
	ATongSimCrowdAgent* CAgent = FindManagedAgentById(CID);
	ATongSimCrowdAgent* BAgent = FindManagedAgentById(BID);
	if (!BAgent || !CAgent)
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] Dialog reject failed: BID %d or CID %d does not exist."), BID, CID);
		return false;
	}

	WriteThoughtTextOnReceive(BAgent, reason_brief);

	CAgent->DState.is_on_talking = false;

	CAgent->DState.event_type = EDialogEventType::dialog_end;
	CAgent->DState.content = InText;
	CAgent->DState.dialog_id = FGuid::NewGuid().ToString();

	return true;
}

bool ATongSimCrowdManager::GRPC_dlg_accept(int32 BID, int32 AID, const FString& InText, FString reason_brief)
{
	ATongSimCrowdAgent* AAgent = FindManagedAgentById(AID);
	ATongSimCrowdAgent* BAgent = FindManagedAgentById(BID);
	if (!AAgent || !BAgent)
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] Dialog accept failed: AID %d or BID %d does not exist."), AID, BID);
		return false;
	}

	WriteThoughtTextOnReceive(BAgent, reason_brief);

	BAgent->DState.is_on_talking = true;
	BAgent->DState.sender = FString::FromInt(AID);
	BAgent->DState.last_msg_time = CachedTimeManager->CurrentSimTime.ToString();

	AAgent->DState.sender = FString::FromInt(BID);

	AAgent->DState.event_type = EDialogEventType::user_message;
	AAgent->DState.content = InText;
	AAgent->DState.dialog_id = FGuid::NewGuid().ToString();

	AAgent->DState.last_msg_time = BAgent->DState.last_msg_time;
	return true;
}

bool ATongSimCrowdManager::GRPC_dlg_end(int32 AID, int32 BID, const FString& InText, FString reason_brief)
{
	ATongSimCrowdAgent* AAgent = FindManagedAgentById(AID);
	ATongSimCrowdAgent* BAgent = FindManagedAgentById(BID);
	if (!AAgent || !BAgent)
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] Dialog end failed: AID %d or BID %d does not exist."), AID, BID);
		return false;
	}

	WriteThoughtTextOnReceive(AAgent, reason_brief);

	AAgent->DState.is_on_talking = false;

	BAgent->DState.is_on_talking = false;

	BAgent->DState.event_type = EDialogEventType::dialog_end;
	BAgent->DState.content = InText;
	BAgent->DState.dialog_id = FGuid::NewGuid().ToString();

	return true;
}

bool ATongSimCrowdManager::GRPC_dlg_message(int32 AID, int32 BID, const FString& InText, FString reason_brief)
{
	ATongSimCrowdAgent* AAgent = FindManagedAgentById(AID);
	ATongSimCrowdAgent* BAgent = FindManagedAgentById(BID);
	if (!AAgent || !BAgent)
	{
		UE_LOG(LogTemp, Error, TEXT("[GRPC] Dialog message failed: AID %d or BID %d does not exist."), AID, BID);
		return false;
	}

	WriteThoughtTextOnReceive(AAgent, reason_brief);

	AAgent->DState.last_msg_time = CachedTimeManager->CurrentSimTime.ToString();

	BAgent->DState.event_type = EDialogEventType::user_message;
	BAgent->DState.content = InText;
	BAgent->DState.sender = FString::FromInt(AID);
	BAgent->DState.dialog_id = FGuid::NewGuid().ToString();

	BAgent->DState.last_msg_time = AAgent->DState.last_msg_time;

	return true;
}
