#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "Engine/NetSerialization.h"
#include "TongSimAgentMovementComponent.h"
#include "SkeletalMeshComponentBudgeted.h"
#include "TongSimEconomySubsystem.h"
#include "TongSimTimeStruct.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Misc/Guid.h"
#include "TongSimVenueTypes.h"
#include "TongSimNpcChatTypes.h"
#include "TongSimCrowdAgent.generated.h"

struct FPropertyChangedEvent;
class ATongSimTimeManager;
class ATSCaptureCameraActor;
class UAnimSequence;
class UStaticMeshComponent;
class ATongSimVRCharacterAgent;
class APlayerController;
class AAIController;
struct FPathFollowingResult;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTongSimCrowdInteractionEvent, AActor*, InteractionObject);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTongSimCrowdInteractionEndEvent);

UENUM(BlueprintType)
enum class ECharacterSkin : uint8
{
	Liqiuyue,
	Liuhaoxuan,
	Liuhaoyu,
	Liyuxia,
	Nainai,
	Shenxin,
	Weiguo,
	Yanzihao,
	Yanzihan,
	Yeye,
	Zhanghaoran,
	Zhaoyuhang,
	NPC,
};

UENUM(BlueprintType)
enum class ECharacterType : uint8
{
	Worker UMETA(DisplayName = "Worker"),
	Child UMETA(DisplayName = "Child"),
	Elderly UMETA(DisplayName = "Elderly"),
	NPC UMETA(DisplayName = "NPC")
};

USTRUCT(BlueprintType)
struct FResidentAbilityProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 PhysicalAbility = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 CognitiveAbility = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 SocialAbility = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 ServiceAbility = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 ProfessionalAbility = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 Creativity = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile")
	ETongSimSkillId Skill = ETongSimSkillId::Others;
};

USTRUCT(BlueprintType)
struct FResidentMotivationProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WorkLifeBalance = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Curiosity = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SocialTendency = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PrestigeMotivation = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SelfActualization = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Profile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SocialContribution = 0.5f;
};

USTRUCT(BlueprintType)
struct FAttributeValue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentValue = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MinValue = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxValue = 100.0f;
	
	FAttributeValue() {}
	FAttributeValue(float InVal, float InMin = 0, float InMax = 100) 
		: CurrentValue(InVal), MinValue(InMin), MaxValue(InMax) {}
	
	void AddDelta(float Delta)
	{
		CurrentValue = FMath::Clamp(CurrentValue + Delta, MinValue, MaxValue);
	}
};

USTRUCT(BlueprintType)
struct FResidentStateDelta
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float WealthDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float EnergyDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float MoodDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float ReputationDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float HealthDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float IncomeDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float ExpenseDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float EnergyCostDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float MoodCostDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float HealthCostDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float EnergyGainDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Delta")
	float MoodGainDelta = 0.0f;
};

UENUM(BlueprintType)
enum class EResidentActionState : uint8
{
	Moving UMETA(DisplayName = "Moving"),
	Idle UMETA(DisplayName = "Idle"),
	Consume UMETA(DisplayName = "Consume"),
	Work UMETA(DisplayName = "Work"),
	Rest UMETA(DisplayName = "Rest")
};

USTRUCT(BlueprintType)
struct FResidentAutoDecaySettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay")
	bool bEnableAutomaticDecay = true;

	// Base energy decay per simulation hour.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "0.0"))
	float BaseEnergyDecayPerSimHour = 2.5f;

	// Base mood decay per simulation hour.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "0.0"))
	float BaseMoodDecayPerSimHour = 1.5f;

	// Additional energy decay per simulation hour while Moving.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "0.0"))
	float MovingExtraEnergyDecayPerSimHour = 1.0f;

	// Additional mood decay per simulation hour while Moving.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "0.0"))
	float MovingExtraMoodDecayPerSimHour = 0.5f;

	// Base wealth decay per simulation hour.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "0.0"))
	float BaseWealthDecayPerSimHour = 0.0f;

	// Health lost per simulation hour when either energy or mood reaches 0.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "0.0"))
	float ZeroNeedHealthDecayPerSimHour = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "0.0"))
	float UnemployedMultiplier = 1.0f / 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident Decay", meta = (ClampMin = "1"))
	int32 IntervalSimSeconds = 60;

	FResidentStateDelta BuildDelta(float DeltaSimHours, EResidentActionState CurrentActionState) const
	{
		FResidentStateDelta Delta;
		if (!bEnableAutomaticDecay || DeltaSimHours <= 0.0f)
		{
			return Delta;
		}

		float EnergyDecayPerSimHour = FMath::Max(0.0f, BaseEnergyDecayPerSimHour);
		float MoodDecayPerSimHour = FMath::Max(0.0f, BaseMoodDecayPerSimHour);
		float WelthDecayPerSimHour = FMath::Max(0.0f, BaseWealthDecayPerSimHour);

		switch (CurrentActionState)
		{
		case EResidentActionState::Moving:
			EnergyDecayPerSimHour += FMath::Max(0.0f, MovingExtraEnergyDecayPerSimHour);
			MoodDecayPerSimHour += FMath::Max(0.0f, MovingExtraMoodDecayPerSimHour);
			break;
		case EResidentActionState::Consume:
		case EResidentActionState::Rest:
		case EResidentActionState::Work:
		case EResidentActionState::Idle:
		default:
			break;
		}

		// Base wealth decay always applies; energy and mood also include action-specific costs.
		Delta.ExpenseDelta =  WelthDecayPerSimHour * DeltaSimHours;
		Delta.EnergyCostDelta = EnergyDecayPerSimHour * DeltaSimHours;
		Delta.MoodCostDelta = MoodDecayPerSimHour * DeltaSimHours;
		return Delta;
	}

	FResidentStateDelta BuildHealthDeltaFromDepletedNeeds(
		float DeltaSimHours,
		bool bEnergyDepleted,
		bool bMoodDepleted) const
	{
		FResidentStateDelta Delta;
		if (!bEnableAutomaticDecay || DeltaSimHours <= 0.0f || (!bEnergyDepleted && !bMoodDepleted))
		{
			return Delta;
		}

		Delta.HealthCostDelta = FMath::Max(0.0f, ZeroNeedHealthDecayPerSimHour) * DeltaSimHours;
		return Delta;
	}
};

USTRUCT(BlueprintType)
struct FResidentAgentState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident State")
	FAttributeValue Wealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident State")
	FAttributeValue Energy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident State")
	FAttributeValue Mood;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident State")
	FAttributeValue Health;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resident State")
	FAttributeValue Reputation;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	FString EmploymentVenueId = "";

	// Bound workplace name; empty means no workplace is assigned.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	FString EmploymentVenueName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	EResidentActionState CurrentActionState = EResidentActionState::Idle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	bool bIsMoving = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	bool bIsIdle = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	bool bIsWorking = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	bool bIsConsuming = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	bool bIsResting = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	float DeltaEnergyCost = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	float DeltaMoodCost = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	float DeltaHealthCost = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	float DeltaEnergyGain = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident State")
	float DeltaMoodGain = 0.0f;

	FResidentAgentState()
	{
		Wealth = FAttributeValue(1000.0f, 0.0f, 100000000.0f);
		Energy = FAttributeValue(100.0f, 0.0f, 100.0f);
		Mood = FAttributeValue(100.0f, 0.0f, 100.0f);
		Health = FAttributeValue(100.0f, 0.0f, 100.0f);
		Reputation = FAttributeValue(0.0f, 0.0f, 100000000.0f);
		SetActionState(EResidentActionState::Idle);
	}

	void SetActionState(EResidentActionState NewActionState)
	{
		CurrentActionState = NewActionState;
		bIsMoving = NewActionState == EResidentActionState::Moving;
		bIsIdle = NewActionState == EResidentActionState::Idle;
		bIsWorking = NewActionState == EResidentActionState::Work;
		bIsConsuming = NewActionState == EResidentActionState::Consume;
		bIsResting = NewActionState == EResidentActionState::Rest;
	}

	void ApplyDelta(const FResidentStateDelta& DeltaState)
	{
		Wealth.AddDelta(DeltaState.WealthDelta + DeltaState.IncomeDelta - DeltaState.ExpenseDelta);
		Energy.AddDelta(-DeltaState.EnergyCostDelta + DeltaState.EnergyGainDelta + DeltaState.EnergyDelta);
		Mood.AddDelta(-DeltaState.MoodCostDelta + DeltaState.MoodGainDelta + DeltaState.MoodDelta);
		Health.AddDelta(-DeltaState.HealthCostDelta + DeltaState.HealthDelta);
		Reputation.AddDelta(DeltaState.ReputationDelta);

		DeltaEnergyCost += DeltaState.EnergyCostDelta;
		DeltaMoodCost += DeltaState.MoodCostDelta;
		DeltaHealthCost += DeltaState.HealthCostDelta;
		DeltaEnergyGain += DeltaState.EnergyGainDelta;
		DeltaMoodGain += DeltaState.MoodGainDelta;
	}

	void ResetPeriodState()
	{
		DeltaEnergyCost = 0.0f;
		DeltaMoodCost = 0.0f;
		DeltaHealthCost = 0.0f;
		DeltaEnergyGain = 0.0f;
		DeltaMoodGain = 0.0f;
	}

	void BindEmploymentVenue(FString VenueId, const FString& VenueName)
	{
		EmploymentVenueId = VenueId;
		EmploymentVenueName = VenueName;
	}

	void ClearEmploymentVenueBinding()
	{
		EmploymentVenueId = "";
		EmploymentVenueName.Reset();
	}

	bool HasEmploymentVenueBinding() const
	{
		return EmploymentVenueId != "";
	}
};

UENUM(BlueprintType)
enum class EPastelColor : uint8
{
	Macaron_Pink          UMETA(DisplayName = "Macaron Pink"),          // 255,183,197
	Macaron_Blue          UMETA(DisplayName = "Macaron Blue"),          // 178,235,244
	Macaron_Yellow        UMETA(DisplayName = "Macaron Yellow"),        // 255,249,196
	Macaron_Green         UMETA(DisplayName = "Macaron Green"),         // 195,243,210
	Macaron_Purple        UMETA(DisplayName = "Macaron Purple"),        // 220,198,255
	Macaron_Orange        UMETA(DisplayName = "Macaron Orange"),        // 255,214,170
	Macaron_Mint          UMETA(DisplayName = "Macaron Mint"),          // 189,255,234
	Macaron_Rose           UMETA(DisplayName = "Macaron Rose"),            // 251,164,181
	Macaron_Peach          UMETA(DisplayName = "Macaron Peach"),           // 248,183,124
	Macaron_LemonCream     UMETA(DisplayName = "Macaron Lemon Cream"),     // 255,241,131
	Macaron_SkyBlue        UMETA(DisplayName = "Macaron Sky Blue"),        // 112,193,225
	Macaron_Matcha         UMETA(DisplayName = "Macaron Matcha"),          // 130,186,136
	Macaron_Pistachio      UMETA(DisplayName = "Macaron Pistachio"),       // 231,248,231
	Macaron_LavenderDeep   UMETA(DisplayName = "Macaron Deep Lavender"),   // 171,107,193
	Macaron_AquaMint       UMETA(DisplayName = "Macaron Aqua Mint"),       // 75,198,149
	Macaron_BabyPink       UMETA(DisplayName = "Macaron Baby Pink"),       // 255,233,244
	Macaron_LilacSoft      UMETA(DisplayName = "Macaron Soft Lilac"),      // 235,207,255
	Macaron_Mauve          UMETA(DisplayName = "Macaron Mauve"),           // 199,172,196
	Macaron_IceBlue        UMETA(DisplayName = "Macaron Ice Blue"),        // 128,218,231
	Macaron_CrimsonSoft    UMETA(DisplayName = "Macaron Soft Crimson"),    // 159,33,28
	Macaron_PearGreen      UMETA(DisplayName = "Macaron Pear Green"),      // 160,217,174
	Macaron_EmeraldLight   UMETA(DisplayName = "Macaron Light Emerald"),   // 0,153,90
	Macaron_Sakura         UMETA(DisplayName = "Macaron Sakura"),          // 242,144,181
	Macaron_AppleGreen     UMETA(DisplayName = "Macaron Apple Green"),     // 207,241,139
	Macaron_Melon          UMETA(DisplayName = "Macaron Melon"),           // 194,220,128
	Macaron_LavenderGray   UMETA(DisplayName = "Macaron Lavender Gray"),   // 210,185,223
	Macaron_CharcoalSoft   UMETA(DisplayName = "Macaron Soft Charcoal"),   // 103,78,90
	Macaron_Tangerine      UMETA(DisplayName = "Macaron Tangerine"),       // 255,132,94
	Macaron_VioletCream    UMETA(DisplayName = "Macaron Violet Cream"),    // 201,187,244
	Macaron_HoneyGold      UMETA(DisplayName = "Macaron Honey Gold"),      // 232,181,79
	Macaron_LimeYellow     UMETA(DisplayName = "Macaron Lime Yellow"),     // 202,231,79
	Macaron_LilacDust      UMETA(DisplayName = "Macaron Lilac Dust"),      // 210,194,212
	Macaron_PlumSoft       UMETA(DisplayName = "Macaron Soft Plum"),       // 192,130,193

	Morandi_DustyRose          UMETA(DisplayName="Dusty Rose"),           // 207,180,180
	Morandi_MutedLilac         UMETA(DisplayName="Muted Lilac"),          // 178,170,190
	Morandi_SlateBlueGray      UMETA(DisplayName="Slate Blue Gray"),      // 164,177,192
	Morandi_SoftSage           UMETA(DisplayName="Soft Sage"),            // 176,188,170
	Morandi_LinenCream         UMETA(DisplayName="Linen Cream"),          // 220,212,196
	Morandi_WarmTaupe          UMETA(DisplayName="Warm Taupe"),           // 156,136,123
	Morandi_MutedTealGray      UMETA(DisplayName="Muted Teal Gray"),      // 152,170,179
	Morandi_PeachClay          UMETA(DisplayName="Peach Clay"),           // 237,161,149
	Morandi_SoftAmber          UMETA(DisplayName="Soft Amber"),           // 235,198,124
	Morandi_StoneGray          UMETA(DisplayName="Stone Gray"),           // 218,213,210
	Morandi_DeepSeaTeal        UMETA(DisplayName="Deep Sea Teal"),        // 104,150,161
	Morandi_ConcreteGray       UMETA(DisplayName="Concrete Gray"),        // 134,134,134
	Morandi_AirBlue            UMETA(DisplayName="Air Blue"),             // 127,154,173
	Morandi_PowderBlue         UMETA(DisplayName="Powder Blue"),          // 142,184,200
	Morandi_CornflowerBlue     UMETA(DisplayName="Cornflower Blue"),      // 122,164,202
	Morandi_SoftSky            UMETA(DisplayName="Soft Sky"),             // 137,199,248
	Morandi_BabyBlue           UMETA(DisplayName="Baby Blue"),            // 189,227,250
	Morandi_PaleIce            UMETA(DisplayName="Pale Ice"),             // 212,243,248
	Morandi_PaleBlush          UMETA(DisplayName="Pale Blush"),           // 246,220,221
	Morandi_RoseMist           UMETA(DisplayName="Rose Mist"),            // 243,197,199
	Morandi_MutedCoral         UMETA(DisplayName="Muted Coral"),          // 232,172,179
	Morandi_DustyCoral         UMETA(DisplayName="Dusty Coral"),          // 213,162,160
	Morandi_PearlCream         UMETA(DisplayName="Pearl Cream"),          // 240,244,218
	Morandi_PaleOlive          UMETA(DisplayName="Pale Olive"),           // 223,233,208
	Morandi_SageGreen          UMETA(DisplayName="Sage Green"),           // 189,204,175
	Morandi_LavenderFog        UMETA(DisplayName="Lavender Fog"),         // 222,210,234
	Morandi_MauveMist          UMETA(DisplayName="Mauve Mist"),           // 205,192,220
	Morandi_SoftViolet         UMETA(DisplayName="Soft Violet"),          // 188,173,214
	Morandi_ApricotCream       UMETA(DisplayName="Apricot Cream"),        // 244,217,196
	Morandi_DuskBlue           UMETA(DisplayName="Dusk Blue"),            // 174,178,213
	Morandi_BurntOrange        UMETA(DisplayName="Burnt Orange"),         // 239,95,2
	Morandi_GoldenPear         UMETA(DisplayName="Golden Pear"),          // 245,214,24
	Morandi_SoftMustard        UMETA(DisplayName="Soft Mustard"),         // 235,204,103
	Morandi_CoffeeBrown        UMETA(DisplayName="Coffee Brown"),         // 135,119,103
	Morandi_OliveMoss          UMETA(DisplayName="Olive Moss"),           // 133,163,116
	Morandi_DeepRedClay        UMETA(DisplayName="Deep Red Clay"),        // 159,22,26
	Morandi_HoneyGold          UMETA(DisplayName="Honey Gold"),           // 233,184,66
	Morandi_RoseClay           UMETA(DisplayName="Rose Clay"),            // 205,146,141

	Fresh_BlossomPink       UMETA(DisplayName="Blossom Pink"),        // 255,197,208
	Fresh_MintGreen         UMETA(DisplayName="Mint Green"),          // 181,225,174
	Fresh_SkyBlueLight      UMETA(DisplayName="Light Sky Blue"),      // 170,222,255
	Fresh_LemonCream        UMETA(DisplayName="Lemon Cream"),         // 255,250,205
	Fresh_BabyBlue          UMETA(DisplayName="Baby Blue"),           // 135,206,250
	Fresh_AquaMint          UMETA(DisplayName="Aqua Mint"),           // 138,204,183
	Fresh_CottonWhite       UMETA(DisplayName="Cotton White"),        // 250,250,245
	
	// Hair Colors
	Hair_SoftBrown            UMETA(DisplayName = "Soft Brown"),             // 119,98,85
	Hair_DustyBrown           UMETA(DisplayName = "Dusty Brown"),            // 106,91,91
	Hair_DeepBrown            UMETA(DisplayName = "Deep Brown"),             // 70,56,51
	Hair_SlateBlack           UMETA(DisplayName = "Slate Black"),            // 45,58,67
	Hair_OliveBrown           UMETA(DisplayName = "Olive Brown"),            // 81,75,60
	Hair_PureBlack            UMETA(DisplayName = "Pure Black"),             // 31,27,20
	Hair_CarbonGray           UMETA(DisplayName = "Carbon Gray"),            // 48,51,53
	Hair_MidnightBlack        UMETA(DisplayName = "Midnight Black"),         // 36,46,61
	Hair_ChestnutBrown        UMETA(DisplayName = "Chestnut Brown"),         // 91,62,55
	Hair_DarkChestnut         UMETA(DisplayName = "Dark Chestnut"),          // 56,40,30
	Hair_AshBrown             UMETA(DisplayName = "Ash Brown"),              // 85,82,69
	Hair_Auburn               UMETA(DisplayName = "Auburn"),                 // 120,63,41
	Hair_WarmBrown            UMETA(DisplayName = "Warm Brown"),             // 116,80,80
	Hair_DeepAuburn           UMETA(DisplayName = "Deep Auburn"),            // 51,32,28
	Hair_InkBlack             UMETA(DisplayName = "Ink Black"),              // 29,20,17
	Hair_CoffeeBrown          UMETA(DisplayName = "Coffee Brown"),           // 44,35,30
	Hair_SmokyBrown           UMETA(DisplayName = "Smoky Brown"),            // 40,36,23
	Hair_ShadowBlack          UMETA(DisplayName = "Shadow Black"),           // 25,27,36
};

struct FClothPartParams
{
	float        BaseColorStrength  = 1.0f;
	float        BaseColorStrength2 = 1.0f;
	FLinearColor BaseColorTint      = FLinearColor::White;
	FLinearColor BaseColorTint2     = FLinearColor::White;
	bool         bInitialized       = false;
};

struct FCharacterClothParams
{
	FClothPartParams ClothUp;
	FClothPartParams ClothLow;
	FClothPartParams Socks;
	FClothPartParams Shoes;
	FClothPartParams Hair;
};

UENUM(BlueprintType)
enum class EDialogEventType : uint8
{
	no_event,
	user_interrupt,
	user_message,
	dialog_end,
	repay_money,
};

USTRUCT(BlueprintType)
struct FDialogState
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EDialogEventType event_type = EDialogEventType::no_event;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString content;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString sender;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString receiver;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString dialog_id;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool is_on_talking=false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString last_msg_time;
	
	FDialogState(){}
};

enum class EResidentCarePhase : uint8 { Active, AwaitingAid, InCare };

struct FResidentCarePolicy
{
	bool bEnabled = false;
	bool bResidentAidEnabled = true;
	int32 PatrolDelay = 1800;
	int32 TreatmentDuration = 7200;
	float DischargeHealth = 30.0f;
	float WitnessRadius = 500.0f;
	int32 AidDuration = 120;
	bool operator==(const FResidentCarePolicy&) const = default;
};

struct FResidentCareState
{
	bool bEnabled = false;
	EResidentCarePhase Phase = EResidentCarePhase::Active;
	int32 Episode = 0;
	int64 OnsetAt = 0;
	int64 AdmittedAt = 0;
	int64 RecoveredAt = 0;
	int32 HelperId = INDEX_NONE;
	FVector OnsetLocation = FVector::ZeroVector;
	FString CareSite;
	int64 AssistingUntil = 0;
	bool bAccompanied = false;
	bool bGettingUp = false;
};

USTRUCT()
struct FResidentCarePose
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize10 Surface = FVector::ZeroVector;
	UPROPERTY()
	float HeadYaw = 0.0f;
	UPROPERTY()
	bool bLying = false;
	UPROPERTY()
	bool bOnBed = false;
};

struct FCrowdAgentState
{
	int32 AgentId;
	int32 GroupId;
	FString Name;
	ETongSimRoleId Job = ETongSimRoleId::None;
	int32 EducationLevel = 3;
	FResidentAbilityProfile AbilityProfile;
	FResidentMotivationProfile MotivationProfile;
	FString MBTI;
	FString LongTermGoal;
	FVector Location;
	FString CurrentTarget;
	FSimDateTime CurrentTime;
	float Wealth;
	float Health;
	float Energy;
	float Mood;
	float Reputation;
	FResidentCareState HealthCare;
	FString EmploymentVenueId;
	FString EmploymentVenueName;
	EResidentActionState CurrentActionState = EResidentActionState::Idle;
	bool bSeekingEmployment = false;
	float AutomaticNeedDecayMultiplier = 1.0f;
	TArray<FVector> GoalsPos;
	TArray<FQuat> GoalsOrient;
	FDialogState dstate;
};

struct FTongSimAgentSpawnParams
{
	int32 AgentId = -1;
	int32 Skin = 0; // #Random[0], # Worker [1, 4, 6, 11], #Child [2, 3, 7, 8, 9, 12], #Elder [5, 10], #NPC [13]                    
	int32 Type = 0; // #0 Worker, #1 Child, #2 Elder, #3 NPC
	FString Name = TEXT("Default");
	ETongSimRoleId Job = ETongSimRoleId::None;
	int32 EducationLevel = 1;
	FResidentAbilityProfile AbilityProfile;
	FResidentMotivationProfile MotivationProfile;
	FString MBTI;
	FString LongTermGoal;
	float MaxVel = 2.0f;
	int32 GroupId = -1;
		
	FTransform SpawnTransform = FTransform::Identity;
		
	float GoalForceFactor = 3.0f;
	float OtherForceFactor = 1.5f;
	bool bEnableZAxisAdaptation = false;
		
	bool bRandomSpawnInCircle = false;
	FVector RandomCircleCenter = FVector::ZeroVector;
	float RandomCircleRadius = 200.0;
		
	FResidentAgentState States = FResidentAgentState();

	FResidentAutoDecaySettings AutoDecaySettings = FResidentAutoDecaySettings();

	// Apply default decay settings for the resident type automatically.
	bool bAutoApplyDecayDefaultsFromType = false;
	TOptional<FResidentAutoDecaySettings> EnvironmentDecay;
	bool bAutonomousEmployment = false;
	FResidentCarePolicy CarePolicy;
};

USTRUCT(BlueprintType)
struct FTongSimAgentInitData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AgentId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Skin = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Type = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString Name=TEXT("Default");

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ETongSimRoleId Job = ETongSimRoleId::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1", ClampMax = "5"))
	int32 EducationLevel = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FResidentAbilityProfile AbilityProfile;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FResidentMotivationProfile MotivationProfile;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString MBTI;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString LongTermGoal;

	// The server assigns appearance results to ensure global uniqueness.
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor ClothUpTint  = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor ClothUpTint2 = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor ClothLowTint = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor SocksTint    = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor ShoesTint    = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor ShoesTint2   = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor HairTint     = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 NPCMatIndex = -1;
};

static FTongSimAgentInitData ToInitData(const FTongSimAgentSpawnParams& P)
{
	FTongSimAgentInitData D;
	D.AgentId = P.AgentId;
	D.Skin = P.Skin;
	D.Type = P.Type;
	D.Name = P.Name;
	D.Job = P.bAutonomousEmployment && static_cast<ECharacterType>(P.Type) == ECharacterType::Worker
		? ETongSimRoleId::None : P.Job;
	D.EducationLevel = P.EducationLevel;
	D.AbilityProfile = P.AbilityProfile;
	D.MotivationProfile = P.MotivationProfile;
	D.MBTI = P.MBTI;
	D.LongTermGoal = P.LongTermGoal;
	return D;
}

UCLASS()
class TONGSIMHRI_API ATongSimCrowdAgent : public APawn
{
	GENERATED_BODY()
	
public:	
	ATongSimCrowdAgent();
	void RegisterResidentView();
	FVector GetVisualHeading() const;
	virtual UPawnMovementComponent* GetMovementComponent() const override;
	virtual void BecomeViewTarget(APlayerController* PC) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void EndViewTarget(APlayerController* PC) override;
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void Server_SetInitData(const FTongSimAgentInitData& InData);
	int32 GetResidentSkin() const { return InitData.Skin; }
	
	UPROPERTY(VisibleAnywhere)
	USceneComponent* RootComp;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	USkeletalMeshComponentBudgeted* SkeletalMeshComp = nullptr;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category="Movement")
	UTongSimAgentMovementComponent* MovementComponent;
	
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") 
	int32 AgentId = -1;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") 
	int32 Type = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") 
	int32 Skin = 0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") 
	FString Name = TEXT("Default");
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile")
	ETongSimRoleId Job = ETongSimRoleId::None;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 EducationLevel = 3;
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
	// MaxVel uses m/s; convert to cm/s, then apply the movement time scale.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties", meta = (ClampMin = "0.0"))
	float MaxLinearSpeedScaleCoefficient = 100.0f;
	// When disabled, the movement component does not actively adjust Z to the ground.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Movement")
	bool bEnableZAxisAdaptation = false;
	// MoveTo acceptance radius in cm: max(this value, GoalRadius in m * 100).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Movement|AIController", meta = (ClampMin = "0.0", Units = "cm"))
	float AIControllerMinAcceptanceRadius = 80.0f;
	/** Extra radius used by Detour Crowd for local avoidance, in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agent Properties|Movement|AIController", meta = (ClampMin = "0.0", Units = "cm"))
	float AIControllerAvoidanceMargin = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Movement|AIController")
	bool bAIControllerUsePathfinding = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Movement|AIController")
	bool bAIControllerProjectGoalToNavigation = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Movement|AIController")
	bool bAIControllerAllowPartialPaths = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties|Movement|AIController")
	bool bAIControllerStopOnOverlap = true;
	// Agent radius in m; convert to cm for UE NavAgentProps.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties") float Radius = 0.2;
	// Goal radius in m; convert to cm for AIController MoveTo acceptance.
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
	// NPC messages shown by WBP_NPC; separate from the VR dialog state.
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Properties|NPC Messages")
	FString CurrentSentMessageText;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Properties|NPC Messages")
	FString CurrentReceivedMessageText;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Properties|NPC Messages")
	TArray<FTongSimNpcChatConversation> NpcChatConversations;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NPC Chat")
	FTongSimNpcReputation ResidentReputation;
	UPROPERTY(Replicated)
	uint32 NpcChatRevision = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OrientationSmoothingFactor = 0.1f;
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	TArray<FVector> LatestLidarPoints;
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	UWorld* CachedWorld = nullptr;
	
	UFUNCTION(BlueprintCallable, Category = "TongSim|Movement")
	bool RequestAIControllerMoveToLocation(const FVector& TargetLocation, FString& OutMessage);
	UFUNCTION(BlueprintCallable, Category = "TongSim|Movement")
	void StopAIControllerMove();
	void BeginSoftStop(float InDuration = -1.0f);
	void CancelSoftStop();
	float GetMovementSpeedScale() const;
	bool IsMovementFrozen() const;
	bool CanUseVisualControl() const;
	void ResetVisualControl();
	bool SetVisualMoveInput(float Forward, float Right);
	bool TurnVisualBody(float Degrees);
	bool PitchVisualHead(float Degrees);
	bool PickVisualProp(const FHitResult& Hit);
	bool PlaceVisualProp(const FHitResult& Hit);
	AActor* GetHeldVisualProp() const { return HeldVisualProp.Get(); }

	FResidentCarePolicy CarePolicy;
	FResidentCareState HealthCare;
	bool IsCareActionBlocked() const;
	bool ReceiveHealthAid(ATongSimCrowdAgent* Helper, int32 Episode, bool bAccompany = false);
	void AdvanceHealthCare(int64 Now);
	void RestoreCareState(const FResidentCareState& Saved);
	UFUNCTION(NetMulticast, Reliable)
	void TransportForCare(FVector Destination);
	void RestOnCareBed(AActor* Bed, const FVector& Mattress, const FVector& HeadDirection);
	AActor* GetOccupiedCareBed() const { return OccupiedCareBed.Get(); }

	UPROPERTY(BlueprintReadOnly, Category="Health Care")
	bool bLyingForCare = false;

	UPROPERTY(EditDefaultsOnly, Category="Health Care|Animation")
	TObjectPtr<UAnimSequence> LieDownAnimation;
	UPROPERTY(EditDefaultsOnly, Category="Health Care|Animation")
	TObjectPtr<UAnimSequence> LyingAnimation;
	UPROPERTY(EditDefaultsOnly, Category="Health Care|Animation")
	TObjectPtr<UAnimSequence> GetUpAnimation;

	// Transfer wealth to a VRCharacterAgent through the economy subsystem as a loan.
	UFUNCTION(BlueprintCallable, Category = "TongSim|Economy")
	FCrowdMoneyTransferResult LendMoneyToVRCharacter(ATongSimVRCharacterAgent* VRCharacterAgent, float Amount);
	
	// Submit asynchronous traces for this frame without blocking.
	void SubmitAsyncLidarTraces(const FVector& AgentPosition, const TMap<int32, ATongSimCrowdAgent*>& ManagedAgents);
	
	// Read the previous frame's trace results into LatestLidarPoints.
	void FetchAsyncResults();
	
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void UpdateDialogState(const FDialogState& DS);

	UFUNCTION(BlueprintCallable, Category = "TongSim|State")
	void SetResidentActionState(EResidentActionState NewActionState);

	UFUNCTION(BlueprintPure, Category = "TongSim|State")
	EResidentActionState GetResidentActionState() const;

	// Stable state codes: 0=Idle, 1=Moving, 2=Consume, 3=Work, 4=Rest.
	UFUNCTION(BlueprintPure, Category = "TongSim|State")
	int32 GetResidentActionStateCode() const;

	UFUNCTION(BlueprintCallable, Category = "TongSim|State")
	void ApplyAutomaticNeedDecay(float DeltaSimHours);
	void SetEnvironmentDecay(const TOptional<FResidentAutoDecaySettings>& Settings);
	bool HasEnvironmentDecay() const { return OriginalSceneDecay.IsSet(); }
	bool bAutonomousEmployment = false;
	bool IsSeekingEmployment() const;
	float GetAutomaticNeedDecayMultiplier() const;
	void RecordEmployment(const FString& VenueId, const FString& VenueName, ETongSimRoleId AcceptedJob);
	bool ResignEmployment(FString& OutMessage);

	UFUNCTION(BlueprintCallable, Category = "TongSim|State")
	void ApplyDefaultAutoDecaySettingsForCurrentType();

	UFUNCTION()
	void HandleSimTimeUpdated(const FSimDateTime& NewTime);

	UFUNCTION(BlueprintCallable, Category = "TongSim|Movement")
	void SyncMovementGroundAdaptationSettings();

	float GetMovementTimeScale() const;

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
	void TriggerWorkEndEvent()
	{
		OnWorkEnd.Broadcast();
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerIsConsumeEvent(AActor* InteractionObject)
	{
		OnIsConsume.Broadcast(InteractionObject);
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerConsumeEndEvent()
	{
		OnConsumeEnd.Broadcast();
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerIsSitEvent(AActor* InteractionObject)
	{
		OnIsSit.Broadcast(InteractionObject);
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerSitEndEvent()
	{
		OnSitEnd.Broadcast();
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerSleepEvent(AActor* InteractionObject)
	{
		OnSleep.Broadcast(InteractionObject);
	}

	UFUNCTION(BlueprintCallable, Category = "TongSim|Interaction")
	void TriggerSleepEndEvent()
	{
		OnSleepEnd.Broadcast();
	}

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	TWeakObjectPtr<ATongSimTimeManager> TimeManagerCache;
	void InterruptForCare();
	void AdmitForCare(int64 Now, ATongSimCrowdAgent* Helper, bool bAccompany = false);
	void SetCarePosture(bool bLying);
	UFUNCTION()
	void OnRep_CarePosture(const FResidentCarePose& Previous);
	void FinishCareAnimation();
	void UpdateCareMeshPlacement();
	FVector FindCareFloor() const;
	bool CanPlayCareClip(const UAnimSequence* Clip) const;
	UPROPERTY(ReplicatedUsing=OnRep_CarePosture)
	FResidentCarePose CarePose;
	FResidentCarePose CareWakeBedPose;
	TWeakObjectPtr<AActor> OccupiedCareBed;
	FTransform UprightCareMeshTransform;
	float CareTransitionSeconds = 0.0f;
	bool bCareMeshActive = false;
	bool bUseCareMeshTilt = false;
	FTimerHandle CareAnimationTimer;
	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> PreCareAnimClass;

	// Last simulation timestamp settled for decay; negative means the baseline is uninitialized.
	int64 LastDecaySimTimestampSeconds = -1;
	TOptional<FResidentAutoDecaySettings> OriginalSceneDecay;

	// Last handled manual time revision, distinguishing clock restoration from natural advancement.
	uint64 LastObservedManualTimeSetSerial = 0;
	void ApplyNeedDecayUntil(const FSimDateTime& NewTime, int64 MinimumElapsedSeconds);
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	float MaxLidarDistance = 1000.0f;
	
	UPROPERTY(EditAnywhere, Category="Lidar")
	int32 NumLasers = 24;

	// Horizontal Lidar field of view in degrees, centered on the agent's forward direction.
	UPROPERTY(EditAnywhere, Category="Lidar", meta=(ClampMin="0.0", ClampMax="360.0"))
	float LidarFieldOfViewDegrees = 120.0f;

	// Previous frame's async trace handles, queried on the next frame.
	TArray<FTraceHandle> PendingTraceHandles;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	USpringArmComponent* SpringArmComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* CameraComp;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	USceneComponent* ResidentEyes;
	float ResidentViewPitch = 0.f;
	TWeakObjectPtr<AActor> HeldVisualProp;
	TWeakObjectPtr<ATSCaptureCameraActor> ResidentCapture;
	bool bHeldPropSimulated = false;
	ECollisionEnabled::Type HeldPropCollision = ECollisionEnabled::NoCollision;
	void ReleaseVisualProp();

	void SetObservationCameraComponentsTickEnabled(bool bEnabled);
	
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
	void ConfigureAIControllerMovement();
	void HandleAIControllerMoveFinished(FAIRequestID RequestID, const FPathFollowingResult& Result);
	void ClearAIControllerMoveBinding();
	AAIController* ResolveAIController(FString& OutMessage);
	bool TryBindSimTimeManager();
	void UnbindSimTimeManager();
	static int64 ToSimTimestampSeconds(const FSimDateTime& SimTime);
	
private:
	UPROPERTY(ReplicatedUsing=OnRep_InitData)	FTongSimAgentInitData InitData;
	float SoftStopElapsed = 0.0f;
	float PreviousSoftStopScale = 1.0f;

	// Prevent duplicate initialization from BeginPlay and OnRep.
	bool bInitApplied = false;
	bool bAIControllerMoveInProgress = false;
	FAIRequestID CurrentAIControllerMoveRequestId;
	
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
