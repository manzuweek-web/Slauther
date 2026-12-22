#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterGraphicsSettings.generated.h"

/**
 * Runtime UE5 Graphics Preset controller for Android Vulkan (60 FPS tiered PBR) & PC Lumen HDR.
 * Directly tunes UE5 CVars for mobile content scale, MSAA, cascaded shadows, ACES Filmic Bloom, and Niagara.
 */
UCLASS()
class SLAUGHTEROUT_API USlaughterGraphicsSettings : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Graphics")
    static void ApplyGraphicsPreset(ESlaughterGraphicsPreset Preset);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Graphics")
    static void SetBloomQuality(int32 QualityLevel);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Graphics")
    static void SetTargetFrameRate(int32 MaxFPS = 60);

private:
    static void SetIntCVar(const TCHAR* Name, int32 Value);
    static void SetFloatCVar(const TCHAR* Name, float Value);
};
