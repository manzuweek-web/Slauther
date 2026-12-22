#include "Graphics/SlaughterGraphicsSettings.h"
#include "SlaughterOut.h"
#include "HAL/IConsoleManager.h"

void USlaughterGraphicsSettings::SetIntCVar(const TCHAR* Name, int32 Value)
{
    if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
    {
        CVar->Set(Value, ECVF_SetByGameSetting);
    }
}

void USlaughterGraphicsSettings::SetFloatCVar(const TCHAR* Name, float Value)
{
    if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
    {
        CVar->Set(Value, ECVF_SetByGameSetting);
    }
}

void USlaughterGraphicsSettings::ApplyGraphicsPreset(ESlaughterGraphicsPreset Preset)
{
    // Always enforce ACES Filmic HDR tone mapper and 60 FPS fighting-game lock
    SetIntCVar(TEXT("r.ToneMapperFilm"), 1);
    SetTargetFrameRate(60);

    switch (Preset)
    {
    case ESlaughterGraphicsPreset::AndroidPerformance720p:
        SetFloatCVar(TEXT("r.MobileContentScaleFactor"), 0.85f);
        SetIntCVar(TEXT("r.MobileMSAA"), 2);
        SetIntCVar(TEXT("r.Shadow.MaxCSMResolution"), 768);
        SetIntCVar(TEXT("r.BloomQuality"), 2);
        SetIntCVar(TEXT("fx.Niagara.QualityLevel"), 1);
        break;

    case ESlaughterGraphicsPreset::AndroidHigh1080p:
        SetFloatCVar(TEXT("r.MobileContentScaleFactor"), 1.0f);
        SetIntCVar(TEXT("r.MobileMSAA"), 4);
        SetIntCVar(TEXT("r.Shadow.MaxCSMResolution"), 1024);
        SetIntCVar(TEXT("r.BloomQuality"), 3);
        SetIntCVar(TEXT("fx.Niagara.QualityLevel"), 2);
        break;

    case ESlaughterGraphicsPreset::AndroidUltraFlagshipHDR:
        SetFloatCVar(TEXT("r.MobileContentScaleFactor"), 1.15f);
        SetIntCVar(TEXT("r.MobileMSAA"), 4);
        SetIntCVar(TEXT("r.Shadow.CSM.MaxMobileCascades"), 3);
        SetIntCVar(TEXT("r.Shadow.MaxCSMResolution"), 1536);
        SetIntCVar(TEXT("r.BloomQuality"), 4);
        SetIntCVar(TEXT("fx.Niagara.QualityLevel"), 3);
        break;

    case ESlaughterGraphicsPreset::PCUltraLumenHDR:
        SetFloatCVar(TEXT("r.ScreenPercentage"), 100.0f);
        SetIntCVar(TEXT("r.DynamicGlobalIlluminationMethod"), 1); // Lumen GI
        SetIntCVar(TEXT("r.ReflectionMethod"), 1);                // Lumen Reflections
        SetIntCVar(TEXT("r.Shadow.Virtual.Enable"), 1);           // Virtual Shadow Maps
        SetIntCVar(TEXT("r.BloomQuality"), 5);
        SetIntCVar(TEXT("fx.Niagara.QualityLevel"), 3);
        break;
    }

    UE_LOG(LogSlaughterOut, Log, TEXT("Applied UE5 Graphics Preset: %d"), static_cast<int32>(Preset));
}

void USlaughterGraphicsSettings::SetBloomQuality(int32 QualityLevel)
{
    SetIntCVar(TEXT("r.BloomQuality"), FMath::Clamp(QualityLevel, 0, 5));
}

void USlaughterGraphicsSettings::SetTargetFrameRate(int32 MaxFPS)
{
    SetIntCVar(TEXT("t.MaxFPS"), FMath::Clamp(MaxFPS, 30, 120));
}
