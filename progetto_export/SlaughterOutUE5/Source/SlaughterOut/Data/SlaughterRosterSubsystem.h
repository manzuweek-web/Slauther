#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterRosterSubsystem.generated.h"

/**
 * Loads and caches all 7 Slaughter-boy JSON fighter profiles from Content/Data/Roster/*.json
 * at game startup, converting meter-based move/hitbox values into native UE5 Z-Up centimeters.
 */
UCLASS()
class SLAUGHTEROUT_API USlaughterRosterSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Roster")
    void ReloadAllRosterFiles();

    UFUNCTION(BlueprintPure, Category = "SlaughterOut|Roster")
    const TArray<FSlaughterFighterConfig>& GetAllRosterSlots() const { return RosterSlots; }

    UFUNCTION(BlueprintPure, Category = "SlaughterOut|Roster")
    bool GetFighterById(FName FighterId, FSlaughterFighterConfig& OutConfig) const;

    UFUNCTION(BlueprintPure, Category = "SlaughterOut|Roster")
    bool GetFighterBySlotNumber(int32 RosterNumber, FSlaughterFighterConfig& OutConfig) const;

    UFUNCTION(BlueprintPure, Category = "SlaughterOut|Roster")
    TArray<FSlaughterFighterConfig> GetPlayableFighters() const;

private:
    bool ParseRosterJsonFile(const FString& FilePath, FSlaughterFighterConfig& OutConfig) const;
    static FLinearColor ParseHexColor(const FString& HexString, const FLinearColor& Fallback);

    UPROPERTY()
    TArray<FSlaughterFighterConfig> RosterSlots;
};
