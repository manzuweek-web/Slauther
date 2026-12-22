#include "Modes/SlaughterGameInstance.h"
#include "Graphics/SlaughterGraphicsSettings.h"
#include "SlaughterOut.h"
#include "Kismet/GameplayStatics.h"

void USlaughterGameInstance::Init()
{
    Super::Init();

#if PLATFORM_ANDROID
    ActiveGraphicsPreset = ESlaughterGraphicsPreset::AndroidHigh1080p;
#else
    ActiveGraphicsPreset = ESlaughterGraphicsPreset::PCUltraLumenHDR;
#endif

    USlaughterGraphicsSettings::ApplyGraphicsPreset(ActiveGraphicsPreset);
    UE_LOG(LogSlaughterOut, Log, TEXT("The Slaughter~out!? UE5 GameInstance initialized (Tag=%s)"), *PlayerProfile.SlugTag);
}

void USlaughterGameInstance::LaunchGameMode(ESlaughterGameModeType Mode)
{
    ActiveGameMode = Mode;

    switch (Mode)
    {
    case ESlaughterGameModeType::NuovoMondo:
        UGameplayStatics::OpenLevel(this, TEXT("L_NuovoMondoHub"));
        break;

    case ESlaughterGameModeType::ShadowSlugTournament:
    case ESlaughterGameModeType::StoryMode:
    case ESlaughterGameModeType::LockedRoomTraining:
    {
        FName MapName = TEXT("L_PostNuclearWinterPlaza");
        if (SelectedArenaWorld == EArenaWorld3DId::SlaughterHouseRedHall) MapName = TEXT("L_SlaughterHouseRedHall");
        else if (SelectedArenaWorld == EArenaWorld3DId::OrbitalCorporateRooftop) MapName = TEXT("L_OrbitalCorporateRooftop");
        UGameplayStatics::OpenLevel(this, MapName);
        break;
    }

    default:
        break;
    }
}

bool USlaughterGameInstance::TryUnlockTrainingRoom(const FString& OverrideCode)
{
    const FString Trimmed = OverrideCode.TrimStartAndEnd().ToUpper();
    if (Trimmed == TEXT("SLUG") || Trimmed == TEXT("SLAUGHTER") || Trimmed == TEXT("OVERRIDE"))
    {
        PlayerProfile.bTrainingRoomUnlocked = true;
        UE_LOG(LogSlaughterOut, Log, TEXT("[Stanza Chiusa] unlocked -> Stanza dell'allenamento!"));
        return true;
    }
    return false;
}

FString USlaughterGameInstance::OpenClassifiedDossier(FName DossierId)
{
    PlayerProfile.ReadClassifiedDossiers.AddUnique(DossierId);

    if (DossierId == TEXT("SlaughterHouseResearch"))
    {
        return TEXT("[CLASSIFIED // SLAUGHTERHOUSE RESEARCH]\nStruttura anomala emersa dopo l'inverno nucleare. Le camere interne distorcono lo spazio acustico e ospitano la Sala Rossa.");
    }
    if (DossierId == TEXT("SlugBunkerProtocol"))
    {
        return TEXT("[CLASSIFIED // SLUG BUNKER PROTOCOL]\nRifugio sotterraneo dei 7 rapper Slaughter-boy. Codice di override Stanza Chiusa: SLUG.");
    }
    if (DossierId == TEXT("TopSecretCrewFile"))
    {
        return TEXT("[CLASSIFIED // TOP SECRET CREW FILE]\nAttivi: #01 Nastysean, #03 SansQlv, #05 Aledez, #07 Manuelito El Cabron. Slot #02, #04, #06 in declassificazione.");
    }

    return TEXT("[CLASSIFIED] Dossier non trovato.");
}

void USlaughterGameInstance::SetAndApplyGraphicsPreset(ESlaughterGraphicsPreset NewPreset)
{
    ActiveGraphicsPreset = NewPreset;
    USlaughterGraphicsSettings::ApplyGraphicsPreset(NewPreset);
}
