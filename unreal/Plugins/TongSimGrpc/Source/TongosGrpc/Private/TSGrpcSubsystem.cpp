#include "TSGrpcSubsystem.h"

#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "rpc_event.h"
#include "rpc_server.h"
#include "util/channel.h"

DECLARE_STATS_GROUP(TEXT("TongSim gRPC"), STATGROUP_gRPC, STATCAT_Advanced);

DECLARE_CYCLE_STAT(TEXT("TongSim gRPC Tick Handling"), STAT_UTSGrpcSubsystem_UpdateRpcRouter, STATGROUP_gRPC)

namespace
{
	TAutoConsoleVariable<float> CVarGrpcDispatchBudgetMs(
		TEXT("tongsim.Grpc.DispatchBudgetMs"), 2.0f,
		TEXT("Game-thread RPC dispatch budget per frame in milliseconds. <= 0 disables the time limit. "
		     "A running handler is not interrupted."));
	TAutoConsoleVariable<int32> CVarGrpcMaxEventsPerTick(
		TEXT("tongsim.Grpc.MaxEventsPerTick"), 256,
		TEXT("Maximum RPC events dispatched per frame. <= 0 disables the count limit."));
}

UTSGrpcSubsystem* UTSGrpcSubsystem::Instance = nullptr;

void UTSGrpcSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	StartGrpcServer();

	Instance = this;

	// hooks
	FWorldDelegates::OnPostWorldInitialization.AddUObject(this, &ThisClass::HandlePostWorldInit);
	FWorldDelegates::OnWorldCleanup.AddUObject(this, &ThisClass::HandleWorldCleanup);
}

void UTSGrpcSubsystem::Deinitialize()
{
	FWorldDelegates::OnPostWorldInitialization.RemoveAll(this);
	FWorldDelegates::OnWorldCleanup.RemoveAll(this);

	Instance = nullptr;

	StopGrpcServer();
	Super::Deinitialize();
}

void UTSGrpcSubsystem::Tick(float DeltaTime)
{
	UpdateRpcRouter();
}

void UTSGrpcSubsystem::StartGrpcServer()
{
	// Server callbacks enqueue messages for later processing.
	auto CallBack = [this](tongos::RpcEvent RpcEvent)
	{
		EventChannel->send(std::move(RpcEvent));
	};

	EventChannel = MakeShareable(new tongos::Channel<tongos::RpcEvent>);
	RpcRouter = MakeShareable(new tongos::RpcRouter());
	int32 Port = 5726;
	FString PortText;
	if (FParse::Value(FCommandLine::Get(), TEXT("TongSimGrpcPort="), PortText) &&
		(!LexTryParseString(Port, *PortText) || Port < 1 || Port > 65535))
	{
		UE_LOG(LogTongSimGRPC, Error, TEXT("Invalid TongSimGrpcPort: %s"), *PortText);
		EventChannel->close();
		EventChannel.Reset();
		return;
	}
	const FString IP = FString::Printf(TEXT("0.0.0.0:%d"), Port);
	RpcServer = MakeShareable(new tongos::RpcServer(TCHAR_TO_UTF8(*IP), *RpcRouter));
	RpcServer->addWorker(CallBack);
	if (!RpcServer->start())
	{
		RpcServer.Reset();
		EventChannel->close();
		EventChannel.Reset();
	}
}

void UTSGrpcSubsystem::StopGrpcServer()
{
	// Callers must finish pending RPCs while their streams and completion queue
	// still belong to the live server. Subsystem deinitialization order varies.
	if (RpcServer.IsValid()) PreServerShutdown.Broadcast();
	RpcServer.Reset();
	UE_LOG(LogTongSimGRPC, Log, TEXT("[UTSGrpcSubsystem::StopGrpcServer] Server object released"));
	if (EventChannel.IsValid()) EventChannel->close();
	EventChannel.Reset();
}

void UTSGrpcSubsystem::UpdateRpcRouter()
{
	if (!EventChannel.IsValid()) return;
	SCOPE_CYCLE_COUNTER(STAT_UTSGrpcSubsystem_UpdateRpcRouter);
	const double BudgetSeconds = CVarGrpcDispatchBudgetMs.GetValueOnGameThread() * 0.001;
	const int32 MaxEvents = CVarGrpcMaxEventsPerTick.GetValueOnGameThread();
	const double StartedAt = FPlatformTime::Seconds();
	int32 HandledEvents = 0;
	while (true)
	{
		// Leave queued events in FIFO order for the next frame. Always allow at
		// least one event through, even when one handler exceeds the budget.
		if (HandledEvents > 0 &&
			((MaxEvents > 0 && HandledEvents >= MaxEvents) ||
			 (BudgetSeconds > 0.0 && FPlatformTime::Seconds() - StartedAt >= BudgetSeconds)))
		{
			break;
		}
		auto OptionalValue = EventChannel->try_receive();
		if (!OptionalValue)
		{
			break;
		}
		auto Event = std::move(OptionalValue).value();
		// Copy before dispatch: completion handling can release the stream.
		const FString Method = Event.event_type() == tongos::RpcEventType::REQUEST && Event.rpc_stream()
			? UTF8_TO_TCHAR(Event.rpc_stream()->method().c_str()) : TEXT("");
		const double EventStartedAt = FPlatformTime::Seconds();
		RpcRouter->handle(std::move(Event));
		++HandledEvents;
		const double ElapsedMs = (FPlatformTime::Seconds() - EventStartedAt) * 1000.0;
		if (!Method.IsEmpty() && ElapsedMs >= 100.0)
		{
			UE_LOG(LogTongSimGRPC, Warning, TEXT("Slow game-thread RPC %s: %.1f ms"), *Method, ElapsedMs);
		}
	}
}

AActor* UTSGrpcSubsystem::FindActorByGuid(const FGuid& Id) const
{
	if (const TWeakObjectPtr<AActor>* P = IdToActor.Find(Id))
	{
		return P->Get();
	}
	return nullptr;
}

FGuid UTSGrpcSubsystem::FindGuidByActor(AActor* Actor) const
{
	if (!Actor)
	{
		return FGuid();
	}
	if (const FGuid* Found = ActorToId.Find(Actor))
	{
		return *Found;
	}
	return FGuid();
}

FGuid UTSGrpcSubsystem::EnsureActorRegistered(AActor* Actor)
{
	return RegisterActor(Actor);
}

bool UTSGrpcSubsystem::ShouldAddressActor(const AActor* Actor) const
{
	if (!IsValid(Actor))
	{
		return false;
	}

	if (Actor->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject) || Actor->IsActorBeingDestroyed() || Actor->IsPendingKillPending())
	{
		return false;
	}

	return true;
}

FGuid UTSGrpcSubsystem::RegisterActor(AActor* Actor)
{
	check(IsInGameThread());

	if (!ShouldAddressActor(Actor))
	{
		return FGuid();
	}

	if (const FGuid* Existing = ActorToId.Find(Actor))
	{
		return *Existing;
	}

	FGuid NewId = FGuid::NewGuid();

	IdToActor.Add(NewId, Actor);
	ActorToId.Add(Actor, NewId);

	// EndPlay
	Actor->OnEndPlay.AddUniqueDynamic(this, &ThisClass::HandleActorEndPlay);
	Actor->OnDestroyed.AddUniqueDynamic(this, &ThisClass::HandleActorDestroyed);

	UE_LOG(LogTongSimGRPC, Verbose, TEXT("Registered Actor %s -> %s"), *GetNameSafe(Actor), *NewId.ToString(EGuidFormats::DigitsWithHyphensInBraces));
	return NewId;
}

void UTSGrpcSubsystem::UnregisterActor(AActor* Actor)
{
	check(IsInGameThread());
	if (!Actor)
	{
		return;
	}

	if (const FGuid* Found = ActorToId.Find(Actor))
	{
		const FGuid Id = *Found;

		Actor->OnEndPlay.RemoveAll(this);
		Actor->OnDestroyed.RemoveAll(this);

		// Remove only Actor->Id; retain Id->Actor until its weak pointer expires.
		ActorToId.Remove(Actor);
		DestroyedIds.Add(Id);

		UE_LOG(LogTongSimGRPC, Verbose, TEXT("Marked Destroyed Actor %s <- %s"), *GetNameSafe(Actor), *Id.ToString(EGuidFormats::DigitsWithHyphensInBraces));
	}
}

void UTSGrpcSubsystem::PurgeInvalidActor()
{
	TArray<FGuid> DeadIds;
	for (const auto& Pair : IdToActor)
	{
		if (!Pair.Value.IsValid() && !DestroyedIds.Contains(Pair.Key))
		{
			DeadIds.Add(Pair.Key);
		}
	}
	for (const FGuid& Id : DeadIds)
	{
		IdToActor.Remove(Id);
	}

	TArray<TWeakObjectPtr<AActor>> DeadObjs;
	for (const auto& Pair : ActorToId)
	{
		if (!Pair.Key.IsValid())
		{
			DeadObjs.Add(Pair.Key);
		}
	}
	for (const auto& K : DeadObjs)
	{
		ActorToId.Remove(K);
	}

	if (DeadIds.Num() || DeadObjs.Num())
	{
		UE_LOG(LogTongSimGRPC, Verbose, TEXT("Purged invalid entries: %d ids, %d objs"), DeadIds.Num(), DeadObjs.Num());
	}
}

void UTSGrpcSubsystem::RefreshActorMappings()
{
	DestroyedIds.Empty();
	PurgeInvalidActor();

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		RegisterActor(*It);
	}
}

void UTSGrpcSubsystem::HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS)
{
	if (!World || World->IsPreviewWorld())
	{
		UE_LOG(LogTongSimGRPC, Warning, TEXT("[HandlePostWorldInit] World is not valid."));
		return;
	}

	DestroyedIds.Empty();
	PurgeInvalidActor();

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		RegisterActor(*It);
	}

	ActorSpawnedDelegateHandle = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &ThisClass::HandleActorSpawned));

	UE_LOG(LogTongSimGRPC, Log, TEXT("[HandlePostWorldInit] PostWorldInit scan complete. Current registered: %d"), IdToActor.Num());
}

void UTSGrpcSubsystem::HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
	DestroyedIds.Empty();
	PurgeInvalidActor();
}

void UTSGrpcSubsystem::HandleActorSpawned(AActor* Actor)
{
	if (!Actor)
	{
		UE_LOG(LogTongSimGRPC, Error, TEXT("[HandleActorSpawned] Actor is not valid."));
		return;
	}
	RegisterActor(Actor);
}

void UTSGrpcSubsystem::HandleActorEndPlay(AActor* Actor, EEndPlayReason::Type Reason)
{
	UnregisterActor(Actor);
}

void UTSGrpcSubsystem::HandleActorDestroyed(AActor* Actor)
{
	UnregisterActor(Actor);
}
