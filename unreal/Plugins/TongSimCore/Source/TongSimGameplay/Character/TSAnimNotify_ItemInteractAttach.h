#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"

#include "TSAnimNotify_ItemInteractAttach.generated.h"

// Triggers attachment through UTSItemInteractComponent at the pickup montage keyframe, independently of gRPC.
UCLASS(meta = (DisplayName = "TongSim ItemInteract Attach"))
class TONGSIMGAMEPLAY_API UTSAnimNotify_ItemInteractAttach : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;
};
