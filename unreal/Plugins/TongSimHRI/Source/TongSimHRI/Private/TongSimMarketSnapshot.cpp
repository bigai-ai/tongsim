#include "TongSimMarketSnapshot.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	bool ReadCents(const FJsonObject& Object, const FString& Field, float& Value)
	{
		double Number = 0;
		if (!Object.TryGetNumberField(Field, Number) || !FMath::IsFinite(Number) ||
			Number < 0 || Number > 100000000 || Number != FMath::FloorToDouble(Number))
		{
			return false;
		}
		Value = static_cast<float>(Number / 100.0);
		return true;
	}

	template <typename T>
	bool ReadEnum(const FString& Name, T& Result)
	{
		const UEnum* Enum = StaticEnum<T>();
		const int64 Value = Enum->GetValueByNameString(Name);
		if (Value == INDEX_NONE || Enum->GetNameStringByValue(Value) != Name || Value == Enum->GetMaxEnumValue())
			return false;
		Result = static_cast<T>(Value);
		return true;
	}
}

bool FTongSimMarketSnapshot::Load(const FString& Path, FString& Error)
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	FTongSimMarketSnapshot Parsed;
	const TSharedPtr<FJsonObject>* VenuesObject = nullptr;
	double Version = 0;
	FString Currency;
	Error = FString::Printf(TEXT("Invalid market snapshot %s"), *Path);
	if (!FFileHelper::LoadFileToString(Text, *Path) ||
		!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid() ||
		!Root->TryGetNumberField(TEXT("schema_version"), Version) || Version != 1 ||
		!Root->TryGetStringField(TEXT("currency"), Currency) || Currency != TEXT("CNY") ||
		!Root->TryGetStringField(TEXT("snapshot_id"), Parsed.Id) || Parsed.Id.Len() != 64 ||
		!Root->TryGetObjectField(TEXT("venues"), VenuesObject) || (*VenuesObject)->Values.IsEmpty())
		return false;

	for (TCHAR Ch : Parsed.Id)
		if (!FChar::IsHexDigit(Ch))
			return false;

	for (const auto& Item : (*VenuesObject)->Values)
	{
		Error = FString::Printf(TEXT("Invalid market mapping for %s in %s"), *Item.Key, *Path);
		const TSharedPtr<FJsonObject>* Object = nullptr;
		const TSharedPtr<FJsonObject>* Wages = nullptr;
		EVenueServiceType Service;
		FTongSimMarketProfile Profile;
		FString Unit, Reference;
		double Stock = 0;
		if (!ReadEnum(Item.Key, Service) || !Item.Value->TryGetObject(Object) ||
			!(*Object)->TryGetStringField(TEXT("product"), Profile.Product) || Profile.Product.IsEmpty() ||
			!(*Object)->TryGetStringField(TEXT("unit"), Unit) || Unit.IsEmpty() ||
			!ReadCents(**Object, TEXT("price_cents"), Profile.Price) ||
			!ReadCents(**Object, TEXT("unit_cost_cents"), Profile.UnitCost) ||
			!(*Object)->TryGetNumberField(TEXT("target_stock"), Stock) || !FMath::IsFinite(Stock) || Stock <= 0 || Stock > 1000000 ||
			!(*Object)->TryGetStringField(TEXT("reference_role"), Reference) ||
			!(*Object)->TryGetObjectField(TEXT("hourly_wage_cents"), Wages))
			return false;
		Profile.TargetStock = static_cast<float>(Stock);
		Profile.Product += TEXT(" (") + Unit + TEXT(")");
		for (const auto& RoleRow : (*Wages)->Values)
		{
			ETongSimRoleId Role;
			float Wage;
			if (!ReadEnum(RoleRow.Key, Role) || Role == ETongSimRoleId::None ||
				!ReadCents(**Wages, RoleRow.Key, Wage) || Wage <= 0)
				return false;
			Profile.RoleWages.Add(Role, Wage);
			if (RoleRow.Key == Reference)
				Profile.ReferenceWage = Wage;
		}
		if (Profile.ReferenceWage <= 0)
			return false;
		Parsed.Venues.Add(Service, MoveTemp(Profile));
	}
	*this = MoveTemp(Parsed);
	Error.Reset();
	return true;
}
