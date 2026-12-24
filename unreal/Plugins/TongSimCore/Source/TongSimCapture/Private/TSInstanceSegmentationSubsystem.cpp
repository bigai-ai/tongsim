#include "TSInstanceSegmentationSubsystem.h"

#include "Algo/Sort.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarTSInstancePersistentStencil(
	TEXT("tongsim.Capture.Instance.PersistentStencil"),
	1,
	TEXT("Keep instance segmentation CustomDepth/Stencil enabled between captures. This avoids render-thread timing artifacts from restoring immediately after CaptureScene."));

static TAutoConsoleVariable<float> CVarTSInstanceMaxDistance(
	TEXT("tongsim.Capture.Instance.MaxDistance"),
	0.0f,
	TEXT("Maximum actor distance from the capture actor for instance stencil assignment. <= 0 disables distance filtering."));

static TAutoConsoleVariable<int32> CVarTSInstanceFrustumFilter(
	TEXT("tongsim.Capture.Instance.FrustumFilter"),
	1,
	TEXT("Only assign stencil slots to primitive components intersecting the capture camera frustum. This keeps the 255 stencil slots focused on visible objects."));

static TAutoConsoleVariable<int32> CVarTSInstanceSortMode(
	TEXT("tongsim.Capture.Instance.SortMode"),
	1,
	TEXT("Stencil slot priority. 0 = nearest first, 1 = larger projected screen area first."));

static float ComputeSquaredDistanceToBox(const FBox& Box, const FVector& Point)
{
	if (!Box.IsValid)
	{
		return TNumericLimits<float>::Max();
	}

	const double Dx = FMath::Max3(Box.Min.X - Point.X, 0.0, Point.X - Box.Max.X);
	const double Dy = FMath::Max3(Box.Min.Y - Point.Y, 0.0, Point.Y - Box.Max.Y);
	const double Dz = FMath::Max3(Box.Min.Z - Point.Z, 0.0, Point.Z - Box.Max.Z);
	return static_cast<float>(Dx * Dx + Dy * Dy + Dz * Dz);
}

static float ComputeProjectedScreenArea(const FBoxSphereBounds& Bounds, const FTransform& CaptureTransform, float FovDegrees, float AspectRatio, float MaxViewDistance)
{
	const FVector ToCenter = Bounds.Origin - CaptureTransform.GetLocation();
	const FVector Forward = CaptureTransform.GetUnitAxis(EAxis::X);
	const FVector Right = CaptureTransform.GetUnitAxis(EAxis::Y);
	const FVector Up = CaptureTransform.GetUnitAxis(EAxis::Z);
	const double Radius = static_cast<double>(Bounds.SphereRadius);
	const double Depth = FVector::DotProduct(ToCenter, Forward);

	if (Depth + Radius < 0.0)
	{
		return 0.0f;
	}

	if (MaxViewDistance > 0.0f && Depth - Radius > static_cast<double>(MaxViewDistance))
	{
		return 0.0f;
	}

	const double ClampedFov = FMath::Clamp(static_cast<double>(FovDegrees), 1.0, 170.0);
	const double TanHalfHorizontalFov = FMath::Tan(FMath::DegreesToRadians(ClampedFov * 0.5));
	const double SafeAspectRatio = FMath::Max(static_cast<double>(AspectRatio), 0.001);
	const double TanHalfVerticalFov = TanHalfHorizontalFov / SafeAspectRatio;
	const double EffectiveDepth = FMath::Max(Depth, 1.0);
	const double HalfWidth = FMath::Max(EffectiveDepth * TanHalfHorizontalFov, 1.0);
	const double HalfHeight = FMath::Max(EffectiveDepth * TanHalfVerticalFov, 1.0);
	const double CenterRight = FVector::DotProduct(ToCenter, Right);
	const double CenterUp = FVector::DotProduct(ToCenter, Up);

	const double MinX = (CenterRight - Radius) / HalfWidth;
	const double MaxX = (CenterRight + Radius) / HalfWidth;
	const double MinY = (CenterUp - Radius) / HalfHeight;
	const double MaxY = (CenterUp + Radius) / HalfHeight;

	const double ClippedMinX = FMath::Max(MinX, -1.0);
	const double ClippedMaxX = FMath::Min(MaxX, 1.0);
	const double ClippedMinY = FMath::Max(MinY, -1.0);
	const double ClippedMaxY = FMath::Min(MaxY, 1.0);

	if (ClippedMinX >= ClippedMaxX || ClippedMinY >= ClippedMaxY)
	{
		return 0.0f;
	}

	return static_cast<float>((ClippedMaxX - ClippedMinX) * (ClippedMaxY - ClippedMinY));
}

static bool BoundsIntersectsCaptureFrustum(const FBoxSphereBounds& Bounds, const FTransform& CaptureTransform, float FovDegrees, float AspectRatio, float MaxViewDistance)
{
	return ComputeProjectedScreenArea(Bounds, CaptureTransform, FovDegrees, AspectRatio, MaxViewDistance) > 0.0f;
}

void UTSInstanceSegmentationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IConsoleVariable* CustomDepthCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.CustomDepth")))
	{
		if (CustomDepthCVar->GetInt() < 3)
		{
			CustomDepthCVar->Set(3, ECVF_SetByCode);
		}
	}
}

void UTSInstanceSegmentationSubsystem::Deinitialize()
{
	RestorePersistentState();
	ActorToInstanceId.Empty();
	InstanceIdToActor.Empty();
	ActorToStencil.Empty();
	Super::Deinitialize();
}

uint32 UTSInstanceSegmentationSubsystem::GetOrAssignInstanceId(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return 0;
	}

	if (const uint32* Existing = ActorToInstanceId.Find(Actor))
	{
		return *Existing;
	}

	const uint32 NewId = NextInstanceId++;
	ActorToInstanceId.Add(Actor, NewId);
	InstanceIdToActor.Add(NewId, Actor);
	return NewId;
}

bool UTSInstanceSegmentationSubsystem::ShouldSegmentActor(const AActor* Actor, const AActor* CaptureActor) const
{
	if (!IsValid(Actor) || Actor == CaptureActor)
	{
		return false;
	}

	if (Actor->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject) || Actor->IsActorBeingDestroyed() || Actor->IsPendingKillPending())
	{
		return false;
	}

	return true;
}

void UTSInstanceSegmentationSubsystem::PrepareForCapture(UWorld* World, const AActor* CaptureActor, const FTransform& CaptureTransform, float FovDegrees, float AspectRatio, float MaxViewDistance, FTSInstanceSegmentationSnapshot& OutSnapshot)
{
	check(IsInGameThread());

	OutSnapshot.StencilToInstanceId.SetNumZeroed(256);
	OutSnapshot.InstanceIdToActor.Empty();
	OutSnapshot.RestoreStates.Empty();
	OutSnapshot.AssignedStencilCount = 0;
	OutSnapshot.bOverflowedStencilSlots = false;

	if (!World)
	{
		return;
	}

	struct FInstanceCandidate
	{
		AActor* Actor = nullptr;
		TArray<UPrimitiveComponent*> Components;
		float DistanceSquared = 0.0f;
		float ProjectedScreenArea = 0.0f;
	};

	const bool bPersistentStencil = CVarTSInstancePersistentStencil.GetValueOnGameThread() != 0;
	const float MaxDistance = CVarTSInstanceMaxDistance.GetValueOnGameThread();
	const float MaxDistanceSquared = MaxDistance > 0.0f ? FMath::Square(MaxDistance) : 0.0f;
	const FVector CaptureLocation = CaptureTransform.GetLocation();
	const bool bUseFrustumFilter = CVarTSInstanceFrustumFilter.GetValueOnGameThread() != 0;
	const int32 SortMode = CVarTSInstanceSortMode.GetValueOnGameThread();

	TSet<UPrimitiveComponent*> AssignedComponents;

	TArray<FInstanceCandidate> Candidates;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!ShouldSegmentActor(Actor, CaptureActor))
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		if (PrimitiveComponents.Num() == 0)
		{
			continue;
		}

		TArray<UPrimitiveComponent*> ValidComponents;
		float BestComponentDistanceSquared = TNumericLimits<float>::Max();
		float ProjectedScreenArea = 0.0f;
		for (UPrimitiveComponent* Component : PrimitiveComponents)
		{
			if (IsValid(Component) && Component->IsRegistered() && Component->IsVisible())
			{
				const float ComponentProjectedScreenArea = ComputeProjectedScreenArea(Component->Bounds, CaptureTransform, FovDegrees, AspectRatio, MaxViewDistance);
				if (bUseFrustumFilter && ComponentProjectedScreenArea <= 0.0f)
				{
					continue;
				}

				ValidComponents.Add(Component);
				BestComponentDistanceSquared = FMath::Min(
					BestComponentDistanceSquared,
					ComputeSquaredDistanceToBox(Component->Bounds.GetBox(), CaptureLocation));
				ProjectedScreenArea += ComponentProjectedScreenArea;
			}
		}

		if (ValidComponents.Num() == 0)
		{
			continue;
		}

		if (MaxDistanceSquared > 0.0f && BestComponentDistanceSquared > MaxDistanceSquared)
		{
			continue;
		}

		FInstanceCandidate& Candidate = Candidates.AddDefaulted_GetRef();
		Candidate.Actor = Actor;
		Candidate.Components = MoveTemp(ValidComponents);
		Candidate.DistanceSquared = BestComponentDistanceSquared;
		Candidate.ProjectedScreenArea = ProjectedScreenArea;
	}

	Algo::Sort(Candidates, [SortMode](const FInstanceCandidate& A, const FInstanceCandidate& B)
	{
		if (SortMode == 1 && A.ProjectedScreenArea != B.ProjectedScreenArea)
		{
			return A.ProjectedScreenArea > B.ProjectedScreenArea;
		}
		return A.DistanceSquared < B.DistanceSquared;
	});

	// Select by priority, but do not renumber actors that remain selected.
	// Reassigning all stencil slots every frame can pair GPU pixels with a
	// different frame's lookup table when the render thread lags the game thread.
	constexpr int32 MaxStencilSlots = 255;
	OutSnapshot.bOverflowedStencilSlots = Candidates.Num() > MaxStencilSlots;
	const int32 SelectedCount = FMath::Min(Candidates.Num(), MaxStencilSlots);
	TSet<TWeakObjectPtr<AActor>> SelectedActors;
	for (int32 Index = 0; Index < SelectedCount; ++Index)
	{
		SelectedActors.Add(Candidates[Index].Actor);
	}
	for (auto It = ActorToStencil.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || !SelectedActors.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
	bool UsedStencil[256] = {};
	for (const auto& Entry : ActorToStencil) { UsedStencil[Entry.Value] = true; }
	int32 NextStencil = 1;
	for (int32 Index = 0; Index < SelectedCount; ++Index)
	{
		FInstanceCandidate& Candidate = Candidates[Index];
		AActor* Actor = Candidate.Actor;
		if (!IsValid(Actor))
		{
			continue;
		}

		uint8* ExistingStencil = ActorToStencil.Find(Actor);
		if (!ExistingStencil)
		{
			while (NextStencil <= MaxStencilSlots && UsedStencil[NextStencil]) { ++NextStencil; }
			if (NextStencil > MaxStencilSlots) { break; }
			UsedStencil[NextStencil] = true;
			ExistingStencil = &ActorToStencil.Add(Actor, static_cast<uint8>(NextStencil++));
		}

		const uint32 InstanceId = GetOrAssignInstanceId(Actor);
		const uint8 StencilValue = *ExistingStencil;

		OutSnapshot.StencilToInstanceId[StencilValue] = InstanceId;
		OutSnapshot.InstanceIdToActor.Add(InstanceId, Actor);
		OutSnapshot.AssignedStencilCount++;

		for (UPrimitiveComponent* Component : Candidate.Components)
		{
			if (bPersistentStencil)
			{
				SavePersistentRestoreState(Component);
			}
			else
			{
				FTSInstanceStencilRestoreState& RestoreState = OutSnapshot.RestoreStates.AddDefaulted_GetRef();
				RestoreState.Component = Component;
				RestoreState.bRenderCustomDepth = Component->bRenderCustomDepth;
				RestoreState.CustomDepthStencilValue = Component->CustomDepthStencilValue;
				RestoreState.CustomDepthStencilWriteMask = Component->CustomDepthStencilWriteMask;
			}

			Component->SetRenderCustomDepth(true);
			Component->SetCustomDepthStencilWriteMask(ERendererStencilMask::ERSM_Default);
			Component->SetCustomDepthStencilValue(StencilValue);
			AssignedComponents.Add(Component);
		}
	}

	if (bPersistentStencil)
	{
		for (int32 Index = PersistentRestoreStates.Num() - 1; Index >= 0; --Index)
		{
			UPrimitiveComponent* Component = PersistentRestoreStates[Index].Component.Get();
			if (!IsValid(Component))
			{
				PersistentRestoreComponents.Remove(PersistentRestoreStates[Index].Component);
				PersistentRestoreStates.RemoveAtSwap(Index);
				continue;
			}

			if (AssignedComponents.Contains(Component))
			{
				continue;
			}

			Component->SetRenderCustomDepth(PersistentRestoreStates[Index].bRenderCustomDepth);
			Component->SetCustomDepthStencilWriteMask(PersistentRestoreStates[Index].CustomDepthStencilWriteMask);
			Component->SetCustomDepthStencilValue(PersistentRestoreStates[Index].CustomDepthStencilValue);
			PersistentRestoreComponents.Remove(PersistentRestoreStates[Index].Component);
			PersistentRestoreStates.RemoveAtSwap(Index);
		}
	}

	if (OutSnapshot.bOverflowedStencilSlots)
	{
		const double Now = FPlatformTime::Seconds();
		if (LastOverflowWarningTime == 0.0 || Now - LastOverflowWarningTime >= 5.0)
		{
			UE_LOG(LogTemp, Warning, TEXT("Instance segmentation encoded only the first 255 actors for this capture. Additional actors were skipped."));
			LastOverflowWarningTime = Now;
		}
	}
}

AActor* UTSInstanceSegmentationSubsystem::FindActorByInstanceId(uint32 InstanceId) const
{
	if (const TWeakObjectPtr<AActor>* Found = InstanceIdToActor.Find(InstanceId))
	{
		return Found->Get();
	}
	return nullptr;
}

bool UTSInstanceSegmentationSubsystem::HasPersistentRestoreState(UPrimitiveComponent* Component) const
{
	return PersistentRestoreComponents.Contains(TWeakObjectPtr<UPrimitiveComponent>(Component));
}

void UTSInstanceSegmentationSubsystem::SavePersistentRestoreState(UPrimitiveComponent* Component)
{
	if (!IsValid(Component) || HasPersistentRestoreState(Component))
	{
		return;
	}

	FTSInstanceStencilRestoreState& RestoreState = PersistentRestoreStates.AddDefaulted_GetRef();
	RestoreState.Component = Component;
	RestoreState.bRenderCustomDepth = Component->bRenderCustomDepth;
	RestoreState.CustomDepthStencilValue = Component->CustomDepthStencilValue;
	RestoreState.CustomDepthStencilWriteMask = Component->CustomDepthStencilWriteMask;
	PersistentRestoreComponents.Add(Component);
}

void UTSInstanceSegmentationSubsystem::RestorePersistentState()
{
	check(IsInGameThread());

	for (const FTSInstanceStencilRestoreState& RestoreState : PersistentRestoreStates)
	{
		UPrimitiveComponent* Component = RestoreState.Component.Get();
		if (!IsValid(Component))
		{
			continue;
		}

		Component->SetRenderCustomDepth(RestoreState.bRenderCustomDepth);
		Component->SetCustomDepthStencilWriteMask(RestoreState.CustomDepthStencilWriteMask);
		Component->SetCustomDepthStencilValue(RestoreState.CustomDepthStencilValue);
	}
	PersistentRestoreStates.Empty();
	PersistentRestoreComponents.Empty();
}

void UTSInstanceSegmentationSubsystem::RestoreAfterCapture(const FTSInstanceSegmentationSnapshot& Snapshot)
{
	check(IsInGameThread());

	for (const FTSInstanceStencilRestoreState& RestoreState : Snapshot.RestoreStates)
	{
		UPrimitiveComponent* Component = RestoreState.Component.Get();
		if (!IsValid(Component))
		{
			continue;
		}

		Component->SetRenderCustomDepth(RestoreState.bRenderCustomDepth);
		Component->SetCustomDepthStencilWriteMask(RestoreState.CustomDepthStencilWriteMask);
		Component->SetCustomDepthStencilValue(RestoreState.CustomDepthStencilValue);
	}
}
