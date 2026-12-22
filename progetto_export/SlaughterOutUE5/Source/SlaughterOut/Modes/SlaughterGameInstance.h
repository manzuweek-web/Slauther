#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterGameInstance.generated.h"

/** Persistent player profile ("Id|me") and Bunker Slug unlock progression */
USTRUCT(BlueprintType)
struct FSlaughterPlayerProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
    FString SlugTag = TEXT("SLUG-01");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
    int32 Wins = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
    int32 Losses = 0;

    /** Unlocked via protocol override in [Stanza Chiusa] -> Stanza dell'allenamento */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
    bool bTrainingRoomUnlocked = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
    TArray<FName> ReadClassifiedDossiers;
};

/**
 * Global UE5 GameInstance for "The Slaughter~out!?".
 * Persists selected mode (8 official modes), active 3D world, graphics preset,
 * player profile (Id|me), [Stanza Chiusa] unlock state, and the 3 CLASSIFIED dossiers.
 */
UCLASS()
class SLAUGHTEROUT_API USlaughterGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;

    UPROPERTY(BlueprintReadWrite, Category = "SlaughterOut|State")
    ESlaughterGameModeType ActiveGameMode = ESlaughterGameModeType::ShadowSlugTournament;

    UPROPERTY(BlueprintReadWrite, Category = "SlaughterOut|State")
    EArenaWorld3DId SelectedArenaWorld = EArenaWorld3DId::PostNuclearWinterPlaza;

    UPROPERTY(BlueprintReadWrite, Category = "SlaughterOut|State")
    ESlaughterGraphicsPreset ActiveGraphicsPreset = ESlaughterGraphicsPreset::AndroidHigh1080p;

    UPROPERTY(BlueprintReadWrite, Category = "SlaughterOut|Profile")
    FSlaughterPlayerProfile PlayerProfile;

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Modes")
    void LaunchGameMode(ESlaughterGameModeType Mode);

    /** Unlocks [Stanza Chiusa] into "Stanza dell'allenamento" via Bunker Slug override code */
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Modes")
    bool TryUnlockTrainingRoom(const FString& OverrideCode);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Lore")
    FString OpenClassifiedDossier(FName DossierId);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Graphics")
    void SetAndApplyGraphicsPreset(ESlaughterGraphicsPreset NewPreset);
};
