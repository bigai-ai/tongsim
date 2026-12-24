#pragma once

#include "CoreMinimal.h"
#include "TongSimTimeStruct.h"
#include "TongSimVenueTypes.generated.h"

class AActor;

// Compatibility-only payload for serialized VR blueprint snapshot pins.
// Keep the reflected name /Script/TongSimHRI.TongSimBulletinMessage and its fields;
// the bulletin subsystem has been removed and snapshots no longer populate these messages.
USTRUCT(BlueprintType)
struct FTongSimBulletinMessage
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulletin")
	int32 MessageId = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulletin")
	FSimDateTime SimTime;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulletin")
	FString Sender;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulletin")
	FString Topic = TEXT("community");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulletin")
	FString Content;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulletin")
	TObjectPtr<AActor> SourceActor = nullptr;
};

UENUM(BlueprintType)
enum class EVenueServiceType : uint8
{
	// Legacy hidden values kept to avoid remapping existing assets.
	FastFood = 0 UMETA(Hidden),
	HotelFood = 1 UMETA(Hidden),
	Supermarket = 2 UMETA(DisplayName = "Supermarket"),
	Logistics = 3 UMETA(Hidden),
	ReliefCenter = 4 UMETA(Hidden),
	FruitMarket = 5 UMETA(DisplayName = "Fruit Market"),
	ConvenientStore = 6 UMETA(DisplayName = "Convenient Store"),
	Cafe = 7 UMETA(DisplayName = "Cafe"),
	ChaChaanTeng = 8 UMETA(DisplayName = "Cha Chaan Teng"),
	SkewerShop = 9 UMETA(DisplayName = "Skewer Shop"),
	LuosifenShop = 10 UMETA(DisplayName = "Luosifen Shop"),
	MassageParlor = 11 UMETA(DisplayName = "Massage"),
	Park = 12 UMETA(DisplayName = "Park"),
	Lawn = 13 UMETA(Hidden),
	Square = 14 UMETA(Hidden),
	BasketballCourt = 15 UMETA(DisplayName = "Basketball Court"),
	OfficeGarden = 16 UMETA(DisplayName = "Garden"),
	SportsGround = 17 UMETA(Hidden),
	Hotel = 18 UMETA(DisplayName = "Hotel"),
	Hospital = 19 UMETA(DisplayName = "Hospital"),
	Pharmacy = 20 UMETA(DisplayName = "Pharmacy"),
	RepairCenter = 21 UMETA(DisplayName = "Repair Center"),
	VocationalSchool = 22 UMETA(DisplayName = "Vocational School"),
	ParcelStation = 23 UMETA(DisplayName = "Parcel Station"),
	ParcelLockerArea = 24 UMETA(Hidden),
	ChinaMobile = 25 UMETA(DisplayName = "China Mobile"),
	BikeShedZone1 = 26 UMETA(Hidden),
	BikeShedZone2 = 27 UMETA(Hidden),
	ParkingLot = 28 UMETA(Hidden),
	School = 29 UMETA(DisplayName = "School"),
	Office = 30 UMETA(DisplayName = "Office"),
	ActivityCenter = 31 UMETA(DisplayName = "Activity Center"),
	Apartment = 32 UMETA(DisplayName = "Apartment"),
	Villa = 33 UMETA(Hidden)
};

USTRUCT(BlueprintType)
struct FVenueEconomyParams
{
	GENERATED_BODY()

	// Production and settlement period in simulation seconds.
	// Q0/Q1/C0/Wage remain hourly rates; scale them by DeltaT/3600 at settlement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float DeltaT = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float Q0 = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float Q1 = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float C0 = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float C1 = 16.0f;

	float ComputeBaseOperatingCostPerSimHour() const
	{
		const float BaseHourlyOutput = FMath::Max(0.0f, Q0);
		return FMath::Max(0.0f, C0) + FMath::Max(0.0f, C1) * BaseHourlyOutput;
	}

	// Three days of startup funds cover baseline production with no employees.
	float ComputeSuggestedInitialBalanceForThreeDays() const
	{
		return ComputeBaseOperatingCostPerSimHour() * 72.0f;
	}
};

USTRUCT(BlueprintType)
struct FVenueRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float Inventory = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float Balance = 1000.0f; // VenueAgent derives three days of operating funds from EconomyParams unless manually overridden.

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Venue")
	float Demand = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Venue")
	float Sales = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Venue")
	float Output = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Venue")
	float Cost = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MaxEmployees = 0;

	// Current working employee count, maintained at runtime.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Venue")
	int32 CurrentEmployees = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue", meta = (ClampMin = "0.0"))
	float Wage = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue", meta = (ClampMin = "0.0"))
	float Price = 16.0f;
};

USTRUCT(BlueprintType)
struct FVenueDecision
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue", meta = (ClampMin = "-1"))
	int32 TargetEmployeeCount = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float TargetWage = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	float TargetPrice = 16.0f;

	// Venue decision text shown in resident snapshots; independent of the removed bulletin cache.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue")
	FString BulletinContent;
};

// Checkpoint of core venue values only; excludes resident references and queues.
USTRUCT(BlueprintType)
struct FVenueAgentSavedState
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString MarketSnapshotId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	FString VenueId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	FString VenueName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	EVenueServiceType ServiceType = EVenueServiceType::Supermarket;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	FVenueEconomyParams EconomyParams;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	FVenueRuntimeState RuntimeState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	FVenueDecision LastAppliedDecision;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	FString LastDecisionReason;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Venue|Save")
	int64 LastProductionSettlementTimestampSeconds = -1;
};

UENUM(BlueprintType)
enum class ETongSimSkillId : uint8
{   
    Others = 0 UMETA(DisplayName = "Others"),
	Service = 1 UMETA(DisplayName = "Service"),
	HealthCare = 2 UMETA(DisplayName = "HealthCare"),
	Business = 3 UMETA(DisplayName = "Business"),
	Program = 4 UMETA(DisplayName = "Program"),
	Education = 5 UMETA(DisplayName = "Education"),
	Logistics = 6 UMETA(DisplayName = "Logistics"),
	Environment = 7 UMETA(DisplayName = "Environment"),
	PublicSafety = 8 UMETA(DisplayName = "PublicSafety"),
	Management = 9 UMETA(DisplayName = "Management"),
	Cook = 10 UMETA(DisplayName = "Cook"),
	Sport = 11 UMETA(DisplayName = "Sport"),
	Engineering = 12 UMETA(DisplayName = "Engineering"),
    Sales = 13 UMETA(DisplayName = "Sales"),
};

UENUM(BlueprintType)
enum class ETongSimRoleId : uint8
{
	None = 0 UMETA(DisplayName = "Unemployed"),
	FruitSeller = 1 UMETA(DisplayName = "FruitSeller"),
	StoreCashier = 2 UMETA(DisplayName = "StoreCashier"),
	CheckoutStaff = 3 UMETA(DisplayName = "CheckoutStaff"),
	InventoryStaff = 4 UMETA(DisplayName = "InventoryStaff"),
	Barista = 5 UMETA(DisplayName = "Barista"),
	RestaurantCook = 6 UMETA(DisplayName = "RestaurantCook"),
	RestaurantWaiter = 7 UMETA(DisplayName = "RestaurantWaiter"),
	GrillCook = 8 UMETA(DisplayName = "GrillCook"),
	SkewerWaiter = 9 UMETA(DisplayName = "SkewerWaiter"),
	NoodleCook = 10 UMETA(DisplayName = "NoodleCook"),
	NoodleshopWaiter = 11 UMETA(DisplayName = "NoodleshopWaiter"),
	MassageStaff = 12 UMETA(DisplayName = "MassageStaff"),
	Pharmacist = 13 UMETA(DisplayName = "Pharmacist"),
	OfficeStaff = 14 UMETA(DisplayName = "OfficeStaff"),
	Programmer = 15 UMETA(DisplayName = "Programmer"),
	OfficeManager = 16 UMETA(DisplayName = "OfficeManager"),
	Gardener = 17 UMETA(DisplayName = "Gardener"),
	ParkPatrolStaff = 18 UMETA(DisplayName = "ParkPatrolStaff"),
	Receptionist = 19 UMETA(DisplayName = "Receptionist"),
	HotelStaff = 20 UMETA(DisplayName = "HotelStaff"),
	Doctor = 21 UMETA(DisplayName = "Doctor"),
	Nurse = 22 UMETA(DisplayName = "Nurse"),
	RepairTechnician = 23 UMETA(DisplayName = "RepairTechnician"),
	ParcelSorter = 24 UMETA(DisplayName = "ParcelSorter"),
	SalesConsultant = 25 UMETA(DisplayName = "SalesConsultant"),
	EventStaff = 26 UMETA(DisplayName = "EventStaff"),
	Student = 27 UMETA(DisplayName = "Student"),
	Teacher = 28 UMETA(DisplayName = "Teacher"),
	VocationalStudent = 29 UMETA(DisplayName = "VocationalStudent"),
	VocationalTeacher = 30 UMETA(DisplayName = "VocationalTeacher"),
	BasketballPlayer = 31 UMETA(DisplayName = "BasketballPlayer"),
};

USTRUCT(BlueprintType)
struct FTongSimRoleRequirement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 Edu = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 Physical = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 Cognitive = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 Social = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 Empathy = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 Professional = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	int32 Creativity = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Venue|Role")
	ETongSimSkillId Skill = ETongSimSkillId::Others;
};
