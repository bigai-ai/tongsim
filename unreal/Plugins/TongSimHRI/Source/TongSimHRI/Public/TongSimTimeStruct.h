#pragma once

#include "CoreMinimal.h"
#include "TongSimTimeStruct.generated.h"

UENUM(BlueprintType)
enum class ESimWeekDay : uint8
{
    Monday      UMETA(DisplayName = "Monday"),
    Tuesday     UMETA(DisplayName = "Tuesday"),
    Wednesday   UMETA(DisplayName = "Wednesday"),
    Thursday    UMETA(DisplayName = "Thursday"),
    Friday      UMETA(DisplayName = "Friday"),
    Saturday    UMETA(DisplayName = "Saturday"),
    Sunday      UMETA(DisplayName = "Sunday")
};

USTRUCT(BlueprintType)
struct FSimDateTime
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
    int32 Year = 2026;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
    int32 Month = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
    int32 Day = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
    int32 Hour = 12;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
    int32 Minute = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SimTime")
    int32 Second = 0;
    
    // Automatically calculated day of week; no manual update is required.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SimTime")
    ESimWeekDay WeekDay = ESimWeekDay::Monday;

public:
    bool IsLeapYear() const
    {
        if (Year % 400 == 0) return true;
        if (Year % 100 == 0) return false;
        return (Year % 4 == 0);
    }

    int32 GetDaysInMonth() const
    {
        switch (Month)
        {
        case 1:  return 31;
        case 2:  return IsLeapYear() ? 29 : 28;
        case 3:  return 31;
        case 4:  return 30;
        case 5:  return 31;
        case 6:  return 30;
        case 7:  return 31;
        case 8:  return 31;
        case 9:  return 30;
        case 10: return 31;
        case 11: return 30;
        case 12: return 31;
        default: return 30;
        }
    }
    
    void CalculateWeekDay()
    {
        // Sakamoto day-of-week calculation: 0=Sunday, ..., 6=Saturday.
        static int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
        int32 y = Year - (Month < 3);
        int32 result = (y + y / 4 - y / 100 + y / 400 + t[Month - 1] + Day) % 7;
        WeekDay = static_cast<ESimWeekDay>((result + 6) % 7);
    }

    // Normalize out-of-range date/time fields, e.g. 2024-02-30 becomes 2024-03-01.
    void Normalize()
    {
        if (Second >= 60 || Second < 0)
        {
            int32 DeltaMin = Second / 60;
            Second = Second % 60;
            if (Second < 0)
            {
                Second += 60;
                DeltaMin -= 1;
            }
            Minute += DeltaMin;
        }

        if (Minute >= 60 || Minute < 0)
        {
            int32 DeltaHour = Minute / 60;
            Minute = Minute % 60;
            if (Minute < 0)
            {
                Minute += 60;
                DeltaHour -= 1;
            }
            Hour += DeltaHour;
        }

        if (Hour >= 24 || Hour < 0)
        {
            int32 DeltaDay = Hour / 24;
            Hour = Hour % 24;
            if (Hour < 0)
            {
                Hour += 24;
                DeltaDay -= 1;
            }
            Day += DeltaDay;
        }

        while (true)
        {
            int32 DaysInMonth = GetDaysInMonth();
            if (Day > DaysInMonth)
            {
                Day -= DaysInMonth;
                Month++;
                if (Month > 12)
                {
                    Month = 1;
                    Year++;
                }
            }
            else if (Day <= 0)
            {
                Month--;
                if (Month < 1)
                {
                    Month = 12;
                    Year--;
                }
                int32 PrevMonthDays = GetDaysInMonth();
                Day += PrevMonthDays;
            }
            else
            {
                break;
            }
        }
        CalculateWeekDay();
    }

    // Add seconds; negative values move time backward.
    void AddSeconds(int32 DeltaSeconds)
    {
        Second += DeltaSeconds;
        Normalize();
    }

    void AddSecondsFloat(float DeltaSecondsFloat)
    {
        int32 WholeSeconds = static_cast<int32>(FMath::FloorToInt(DeltaSecondsFloat));
        // Advance only integer seconds to reduce accumulated error.
        AddSeconds(WholeSeconds);
    }

    FString ToString() const
    {
        const UEnum* EnumPtr = StaticEnum<ESimWeekDay>();
        
        FString WeekDayStr = TEXT("Unknown");
        if (EnumPtr)
        {
            WeekDayStr = EnumPtr->GetDisplayNameTextByValue((int64)WeekDay).ToString();
        }

        return FString::Printf(TEXT("%04d-%02d-%02d (%s) %02d:%02d:%02d"),
            Year, Month, Day, *WeekDayStr, Hour, Minute, Second);
    }
};
