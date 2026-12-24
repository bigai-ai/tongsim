#pragma once

#include "CoreMinimal.h"
#include "TongSimNpcChatTypes.generated.h"

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FTongSimNpcChatMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString MessageId;

	UPROPERTY(BlueprintReadOnly)
	FString Content;

	UPROPERTY(BlueprintReadOnly)
	FString SimTime;

	UPROPERTY(BlueprintReadOnly)
	int64 Sequence = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bOutgoing = false;
};

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FTongSimNpcReputation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 Score = 100;

	UPROPERTY(BlueprintReadOnly)
	int32 Kept = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Missed = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Sources = 0;
};

USTRUCT(BlueprintType)
struct TONGSIMHRI_API FTongSimNpcChatConversation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString PeerId;

	UPROPERTY(BlueprintReadOnly)
	FString PeerName;

	UPROPERTY(BlueprintReadOnly)
	bool bIsFriend = false;

	UPROPERTY(BlueprintReadOnly)
	int32 PeerSkin = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	bool bHasRelationshipScores = false;

	UPROPERTY(BlueprintReadOnly)
	float Trust = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float Affinity = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float Familiarity = 0.f;

	UPROPERTY(BlueprintReadOnly)
	FTongSimNpcReputation HeardReputation;

	UPROPERTY(BlueprintReadOnly)
	int64 TotalMessageCount = 0;

	UPROPERTY(BlueprintReadOnly)
	TArray<FTongSimNpcChatMessage> Messages;
};
