#pragma once

#include "CoreMinimal.h"
#include "SlaughterFighterTypes.generated.h"

/** 8 official game modes of "The Slaughter~out!?" */
UENUM(BlueprintType)
enum class ESlaughterGameModeType : uint8
{
    NuovoMondo            UMETA(DisplayName = "~Nuovo Mondo~ (3D Open-World Hub)"),
    StoryMode             UMETA(DisplayName = "Story Mode"),
    ShadowSlugTournament  UMETA(DisplayName = "Antico torneo Shadow Slug"),
    LockedRoomTraining    UMETA(DisplayName = "[Stanza Chiusa] / Allenamento"),
    OnlineMinigames       UMETA(DisplayName = "Minigame online"),
    CollectionAlbum       UMETA(DisplayName = "Album, trofei e collezione"),
    Settings              UMETA(DisplayName = "Impostazioni"),
    PlayerProfileIdMe     UMETA(DisplayName = "Id|me (Profilo)")
};

/** 3 switchable modern high-quality 3D arena worlds */
UENUM(BlueprintType)
enum class EArenaWorld3DId : uint8
{
    PostNuclearWinterPlaza  UMETA(DisplayName = "Parco Post-Nucleare / Shadow Slug Plaza"),
    SlaughterHouseRedHall   UMETA(DisplayName = "Sala Rossa SlaughterHouse"),
    OrbitalCorporateRooftop UMETA(DisplayName = "Tetto Corporativo Orbital")
};

/** Dynamic 3D camera rig modes (Tekken 8 x Naruto Storm + Hub) */
UENUM(BlueprintType)
enum class ECameraMode3D : uint8
{
    AutoHybrid            UMETA(DisplayName = "Auto Hybrid (Tekken + Naruto Storm)"),
    Tekken3DClassic       UMETA(DisplayName = "Tekken 3D Classic"),
    NarutoStorm3D         UMETA(DisplayName = "Naruto Storm 3D"),
    SelectTurntable3D     UMETA(DisplayName = "Select 360 Turntable"),
    NuovoMondoThirdPerson UMETA(DisplayName = "~Nuovo Mondo~ Third-Person")
};

/** Android Vulkan & PC tiered graphics quality presets */
UENUM(BlueprintType)
enum class ESlaughterGraphicsPreset : uint8
{
    AndroidPerformance720p  UMETA(DisplayName = "Android Performance 720p (60 FPS)"),
    AndroidHigh1080p        UMETA(DisplayName = "Android High 1080p Vulkan PBR"),
    AndroidUltraFlagshipHDR UMETA(DisplayName = "Android Ultra Flagship HDR"),
    PCUltraLumenHDR         UMETA(DisplayName = "PC Ultra Lumen + VSM HDR")
};

/** 4-limb Tekken + Naruto Storm + Triple Bar action bitmask */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ESlaughterButtonMask : uint8
{
    None       = 0      UMETA(Hidden),
    LP         = 1 << 0 UMETA(DisplayName = "Left Punch (LP)"),
    RP         = 1 << 1 UMETA(DisplayName = "Right Punch (RP)"),
    LK         = 1 << 2 UMETA(DisplayName = "Left Kick (LK)"),
    RK         = 1 << 3 UMETA(DisplayName = "Right Kick (RK)"),
    BlueBar    = 1 << 4 UMETA(DisplayName = "Blue Bar (Slow-Mo Drive)"),
    GreenBar   = 1 << 5 UMETA(DisplayName = "Green Bar (Ultimate Overdrive)"),
    SmokeTrait = 1 << 6 UMETA(DisplayName = "Smoke Bar (Unique Trait)")
};
ENUM_CLASS_FLAGS(ESlaughterButtonMask);

UENUM(BlueprintType)
enum class EInputMotionType : uint8
{
    Neutral           = 0,
    Forward           = 1,
    DownForward       = 2,
    Down              = 3,
    Back              = 4,
    QuarterCircleFwd  = 5,
    MishimaCrouchDash = 6
};

UENUM(BlueprintType)
enum class EHitLevel : uint8
{
    High        = 0,
    Mid         = 1,
    Low         = 2,
    Unblockable = 3
};

UENUM(BlueprintType)
enum class ESmokeTraitType : uint8
{
    FastDrainRush     = 0 UMETA(DisplayName = "Mishima Flow (Fast Drain)"),
    StanceWeaponCQC   = 1 UMETA(DisplayName = "Street Stance Switch"),
    OverclockTechHUD  = 2 UMETA(DisplayName = "Overclock Visore HUD"),
    HeavyPowerArmor   = 3 UMETA(DisplayName = "Cabron Power Armor")
};

UENUM(BlueprintType)
enum class EFighterCombatState : uint8
{
    Idle,
    Moving,
    Sidestepping,
    Crouching,
    Jumping,
    Startup,
    Active,
    Recovery,
    BlockingHigh,
    BlockingLow,
    Hitstun,
    Blockstun,
    Launched,
    Knockdown,
    SubstitutionWarp,
    ChakraDashHoming,
    OverdriveCinematic,
    KO
};

/** 3D hitbox geometry stored in native UE5 Z-Up centimeters */
USTRUCT(BlueprintType)
struct FSlaughterHitbox3D
{
    GENERATED_BODY()

    /** Local offset from character root in UE5 cm (+X forward, +Y right, +Z up) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Hitbox")
    FVector LocalCenterCm = FVector(90.0f, 0.0f, 130.0f);

    /** Box half-extents in UE5 cm */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Hitbox")
    FVector HalfExtentsCm = FVector(45.0f, 40.0f, 28.0f);
};

/** Single unique move definition loaded from Content/Data/Roster/*.json */
USTRUCT(BlueprintType)
struct FSlaughterMoveData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
    FString DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
    FString Notation;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
    FString StyleTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
    FString Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Input")
    EInputMotionType RequiredMotion = EInputMotionType::Neutral;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Input")
    int32 RequiredButtonsMask = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Input")
    FName RequiredPreviousMoveId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Resources")
    bool bUsesBlueBar = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Resources")
    bool bUsesGreenBar = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Resources")
    float SmokeCost = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Frames")
    int32 StartupFrames = 8;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Frames")
    int32 ActiveFrames = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Frames")
    int32 RecoveryFrames = 12;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Frames")
    int32 CancelWindowStart = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Frames")
    int32 CancelWindowEnd = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Impact")
    EHitLevel HitLevel = EHitLevel::Mid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Impact")
    float Damage = 40.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Impact")
    int32 HitStunFrames = 18;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Impact")
    int32 BlockStunFrames = 11;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Impact")
    int32 HitStopFrames = 5;

    /** Pushback impulse in UE5 cm */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Physics")
    float PushbackCm = 50.0f;

    /** Vertical launch speed in UE5 cm/s (+Z) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Physics")
    float LaunchVelocityZCm = 0.0f;

    /** Forward step advance in UE5 cm */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Physics")
    float ForwardAdvanceCm = 40.0f;

    /** True if linear attack that can be evaded cleanly via 3D Z-Sidestep */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Physics")
    bool bIsLinearTrackable = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Special")
    int32 SpecialEffectCode = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Animation")
    FName AnimationTrigger;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Hitbox")
    FSlaughterHitbox3D Hitbox;

    int32 GetTotalFrames() const
    {
        return FMath::Max(1, StartupFrames + ActiveFrames + RecoveryFrames);
    }
};

/** Full asymmetric Slaughter-boy fighter profile */
USTRUCT(BlueprintType)
struct FSlaughterFighterConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
    int32 RosterNumber = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
    FString DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
    FString Archetype;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
    TArray<FString> FightingStyles;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Stats")
    int32 AttackStat = 3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Stats")
    int32 DefenseStat = 3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Stats")
    int32 StaminaStat = 3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Smoke")
    ESmokeTraitType SmokeTrait = ESmokeTraitType::FastDrainRush;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Smoke")
    float SmokeDrainMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Smoke")
    FString SmokeNote;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Visuals")
    FLinearColor PrimaryColor = FLinearColor(0.92f, 0.35f, 0.05f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Visuals")
    FLinearColor AccentColor = FLinearColor(0.22f, 0.74f, 0.97f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Unlock")
    bool bIsUnlocked = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Unlock")
    bool bIsPlaceholderSlot = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Lore")
    FString BunkerBio;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Lore")
    FString SignatureStage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster|Moves")
    TArray<FSlaughterMoveData> Moves;

    float ComputeMaxHealth() const
    {
        return 920.0f + static_cast<float>(DefenseStat) * 45.0f;
    }
};

/** Live Tripla Barra + Naruto 4-bar Substitution state */
USTRUCT(BlueprintType)
struct FSlaughterMetersState
{
    GENERATED_BODY()

    /** Blue Bar (0..100): Slow-Mo Drive */
    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    float BlueBar = 50.0f;

    /** Green Bar (0..100): Ultimate Overdrive */
    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    float GreenBar = 50.0f;

    /** Smoke Bar (0..100): Asymmetric character mechanic */
    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    float SmokeBar = 80.0f;

    /** Naruto 3D Substitution gauge (0.0..4.0 bars, 1.0 per escape) */
    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    float SubstitutionGauge = 4.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    bool bBlueSlowMoActive = false;

    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    bool bGreenOverdriveActive = false;

    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    float BlueActiveRemainingSec = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Meters")
    float GreenActiveRemainingSec = 0.0f;
};
