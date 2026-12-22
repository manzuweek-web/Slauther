#include "Data/SlaughterRosterSubsystem.h"
#include "SlaughterOut.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"

void USlaughterRosterSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ReloadAllRosterFiles();
}

void USlaughterRosterSubsystem::ReloadAllRosterFiles()
{
    RosterSlots.Empty();

    const FString RosterDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Roster"));
    TArray<FString> FoundFiles;
    IFileManager::Get().FindFiles(FoundFiles, *FPaths::Combine(RosterDir, TEXT("*.json")), true, false);
    FoundFiles.Sort();

    for (const FString& FileName : FoundFiles)
    {
        const FString FullPath = FPaths::Combine(RosterDir, FileName);
        FSlaughterFighterConfig Config;
        if (ParseRosterJsonFile(FullPath, Config))
        {
            RosterSlots.Add(MoveTemp(Config));
        }
        else
        {
            UE_LOG(LogSlaughterOut, Warning, TEXT("Failed to parse Slaughter-boy roster JSON: %s"), *FullPath);
        }
    }

    RosterSlots.Sort([](const FSlaughterFighterConfig& A, const FSlaughterFighterConfig& B)
    {
        return A.RosterNumber < B.RosterNumber;
    });

    UE_LOG(LogSlaughterOut, Log, TEXT("Loaded %d Slaughter-boy roster slots from %s"), RosterSlots.Num(), *RosterDir);
}

bool USlaughterRosterSubsystem::GetFighterById(FName FighterId, FSlaughterFighterConfig& OutConfig) const
{
    for (const FSlaughterFighterConfig& Slot : RosterSlots)
    {
        if (Slot.Id == FighterId)
        {
            OutConfig = Slot;
            return true;
        }
    }
    return false;
}

bool USlaughterRosterSubsystem::GetFighterBySlotNumber(int32 RosterNumber, FSlaughterFighterConfig& OutConfig) const
{
    for (const FSlaughterFighterConfig& Slot : RosterSlots)
    {
        if (Slot.RosterNumber == RosterNumber)
        {
            OutConfig = Slot;
            return true;
        }
    }
    return false;
}

TArray<FSlaughterFighterConfig> USlaughterRosterSubsystem::GetPlayableFighters() const
{
    TArray<FSlaughterFighterConfig> Result;
    for (const FSlaughterFighterConfig& Slot : RosterSlots)
    {
        if (!Slot.bIsPlaceholderSlot && Slot.bIsUnlocked && Slot.Moves.Num() > 0)
        {
            Result.Add(Slot);
        }
    }
    return Result;
}

bool USlaughterRosterSubsystem::ParseRosterJsonFile(const FString& FilePath, FSlaughterFighterConfig& OutConfig) const
{
    FString RawJson;
    if (!FFileHelper::LoadFileToString(RawJson, *FilePath))
    {
        return false;
    }

    TSharedPtr<FJsonObject> RootObj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(RawJson);
    if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
    {
        return false;
    }

    OutConfig.Id = FName(*RootObj->GetStringField(TEXT("Id")));
    OutConfig.RosterNumber = RootObj->GetIntegerField(TEXT("RosterNumber"));
    OutConfig.DisplayName = RootObj->GetStringField(TEXT("DisplayName"));
    OutConfig.Archetype = RootObj->GetStringField(TEXT("Archetype"));

    const TArray<TSharedPtr<FJsonValue>>* StylesArray = nullptr;
    if (RootObj->TryGetArrayField(TEXT("FightingStyles"), StylesArray) && StylesArray)
    {
        for (const TSharedPtr<FJsonValue>& Val : *StylesArray)
        {
            if (Val.IsValid())
            {
                OutConfig.FightingStyles.Add(Val->AsString());
            }
        }
    }

    OutConfig.AttackStat = RootObj->GetIntegerField(TEXT("AttackStat"));
    OutConfig.DefenseStat = RootObj->GetIntegerField(TEXT("DefenseStat"));
    OutConfig.StaminaStat = RootObj->GetIntegerField(TEXT("StaminaStat"));
    OutConfig.SmokeTrait = static_cast<ESmokeTraitType>(FMath::Clamp(RootObj->GetIntegerField(TEXT("SmokeTrait")), 0, 3));
    OutConfig.SmokeDrainMultiplier = static_cast<float>(RootObj->GetNumberField(TEXT("SmokeDrainMultiplier")));
    OutConfig.SmokeNote = RootObj->GetStringField(TEXT("SmokeNote"));

    FString PrimaryHex, AccentHex;
    if (RootObj->TryGetStringField(TEXT("PrimaryColorHex"), PrimaryHex))
    {
        OutConfig.PrimaryColor = ParseHexColor(PrimaryHex, OutConfig.PrimaryColor);
    }
    if (RootObj->TryGetStringField(TEXT("AccentColorHex"), AccentHex))
    {
        OutConfig.AccentColor = ParseHexColor(AccentHex, OutConfig.AccentColor);
    }

    bool bUnlocked = true;
    if (RootObj->TryGetBoolField(TEXT("IsUnlocked"), bUnlocked))
    {
        OutConfig.bIsUnlocked = bUnlocked;
    }
    bool bPlaceholder = false;
    if (RootObj->TryGetBoolField(TEXT("IsPlaceholderSlot"), bPlaceholder))
    {
        OutConfig.bIsPlaceholderSlot = bPlaceholder;
    }
    RootObj->TryGetStringField(TEXT("BunkerBio"), OutConfig.BunkerBio);
    RootObj->TryGetStringField(TEXT("SignatureStage"), OutConfig.SignatureStage);

    // Parse unique moves & convert meter coordinates into UE5 Z-Up centimeters (1 m = 100 cm)
    const TArray<TSharedPtr<FJsonValue>>* MovesArray = nullptr;
    if (RootObj->TryGetArrayField(TEXT("Moves"), MovesArray) && MovesArray)
    {
        for (const TSharedPtr<FJsonValue>& MoveVal : *MovesArray)
        {
            const TSharedPtr<FJsonObject> MoveObj = MoveVal.IsValid() ? MoveVal->AsObject() : nullptr;
            if (!MoveObj.IsValid())
            {
                continue;
            }

            FSlaughterMoveData Move;
            Move.Id = FName(*MoveObj->GetStringField(TEXT("Id")));
            Move.DisplayName = MoveObj->GetStringField(TEXT("DisplayName"));
            Move.Notation = MoveObj->GetStringField(TEXT("Notation"));
            Move.StyleTag = MoveObj->GetStringField(TEXT("StyleTag"));
            Move.Description = MoveObj->GetStringField(TEXT("Description"));

            Move.RequiredMotion = static_cast<EInputMotionType>(FMath::Clamp(MoveObj->GetIntegerField(TEXT("RequiredMotion")), 0, 6));
            Move.RequiredButtonsMask = MoveObj->GetIntegerField(TEXT("RequiredButtons"));
            const FString PrevMoveStr = MoveObj->GetStringField(TEXT("RequiredPreviousMoveId"));
            Move.RequiredPreviousMoveId = PrevMoveStr.IsEmpty() ? NAME_None : FName(*PrevMoveStr);

            Move.bUsesBlueBar = MoveObj->GetBoolField(TEXT("UsesBlueBar"));
            Move.bUsesGreenBar = MoveObj->GetBoolField(TEXT("UsesGreenBar"));
            Move.SmokeCost = static_cast<float>(MoveObj->GetNumberField(TEXT("SmokeCost")));

            Move.StartupFrames = MoveObj->GetIntegerField(TEXT("StartupFrames"));
            Move.ActiveFrames = MoveObj->GetIntegerField(TEXT("ActiveFrames"));
            Move.RecoveryFrames = MoveObj->GetIntegerField(TEXT("RecoveryFrames"));
            Move.CancelWindowStart = MoveObj->GetIntegerField(TEXT("CancelWindowStart"));
            Move.CancelWindowEnd = MoveObj->GetIntegerField(TEXT("CancelWindowEnd"));

            Move.HitLevel = static_cast<EHitLevel>(FMath::Clamp(MoveObj->GetIntegerField(TEXT("HitLevel")), 0, 3));
            Move.Damage = static_cast<float>(MoveObj->GetNumberField(TEXT("Damage")));
            Move.HitStunFrames = MoveObj->GetIntegerField(TEXT("HitStunFrames"));
            Move.BlockStunFrames = MoveObj->GetIntegerField(TEXT("BlockStunFrames"));
            Move.HitStopFrames = MoveObj->GetIntegerField(TEXT("HitStopFrames"));

            // Convert meters -> UE5 cm
            Move.PushbackCm = static_cast<float>(MoveObj->GetNumberField(TEXT("Pushback"))) * 100.0f;
            Move.LaunchVelocityZCm = static_cast<float>(MoveObj->GetNumberField(TEXT("LaunchVelocityY"))) * 100.0f;
            Move.ForwardAdvanceCm = static_cast<float>(MoveObj->GetNumberField(TEXT("ForwardAdvance"))) * 100.0f;
            Move.SpecialEffectCode = MoveObj->GetIntegerField(TEXT("SpecialEffect"));
            Move.AnimationTrigger = FName(*MoveObj->GetStringField(TEXT("AnimationTrigger")));

            // Sweeps and wide shockwaves track sidesteps; linear jabs/kicks/beams can be 3D-sidestepped!
            Move.bIsLinearTrackable = (Move.HitLevel != EHitLevel::Unblockable && Move.SpecialEffectCode != 7);

            const TSharedPtr<FJsonObject>* HitboxObj = nullptr;
            if (MoveObj->TryGetObjectField(TEXT("Hitbox"), HitboxObj) && HitboxObj && HitboxObj->IsValid())
            {
                const TSharedPtr<FJsonObject>* CenterObj = nullptr;
                if ((*HitboxObj)->TryGetObjectField(TEXT("LocalCenter"), CenterObj) && CenterObj && CenterObj->IsValid())
                {
                    const float Jx = static_cast<float>((*CenterObj)->GetNumberField(TEXT("x")));
                    const float Jy = static_cast<float>((*CenterObj)->GetNumberField(TEXT("y")));
                    const float Jz = static_cast<float>((*CenterObj)->GetNumberField(TEXT("z")));
                    // JSON (forward X, height Y, lateral Z) -> UE5 cm (+X forward, +Y right, +Z up)
                    Move.Hitbox.LocalCenterCm = FVector(Jx * 100.0f, Jz * 100.0f, Jy * 100.0f);
                }

                const TSharedPtr<FJsonObject>* ExtObj = nullptr;
                if ((*HitboxObj)->TryGetObjectField(TEXT("HalfExtents"), ExtObj) && ExtObj && ExtObj->IsValid())
                {
                    const float Ex = static_cast<float>((*ExtObj)->GetNumberField(TEXT("x")));
                    const float Ey = static_cast<float>((*ExtObj)->GetNumberField(TEXT("y")));
                    const float Ez = static_cast<float>((*ExtObj)->GetNumberField(TEXT("z")));
                    Move.Hitbox.HalfExtentsCm = FVector(Ex * 100.0f, Ez * 100.0f, Ey * 100.0f);
                }
            }

            OutConfig.Moves.Add(MoveTemp(Move));
        }
    }

    return true;
}

FLinearColor USlaughterRosterSubsystem::ParseHexColor(const FString& HexString, const FLinearColor& Fallback)
{
    if (HexString.IsEmpty())
    {
        return Fallback;
    }
    const FColor SRGB = FColor::FromHex(HexString);
    return FLinearColor(SRGB);
}
