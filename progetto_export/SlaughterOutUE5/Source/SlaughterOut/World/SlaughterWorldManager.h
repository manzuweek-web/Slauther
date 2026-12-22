#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterWorldManager.generated.h"

class ADirectionalLight;
class APointLight;
class AExponentialHeightFog;
class UNiagaraComponent;
class UMaterialParameterCollection;

/** Atmospheric & lighting profile for each of the 3 Modern 3D Arena Worlds */
USTRUCT(BlueprintType)
struct FArenaWorld3DLightingProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World")
    EArenaWorld3DId WorldId = EArenaWorld3DId::PostNuclearWinterPlaza;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World")
    FString DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|Streaming")
    FName SubLevelName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|Lighting")
    FLinearColor KeyDirectionalColor = FLinearColor(0.62f, 0.78f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|Lighting")
    float KeyDirectionalIntensity = 4.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|Lighting")
    FLinearColor AccentPointLightColor = FLinearColor(1.0f, 0.74f, 0.36f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|Lighting")
    float AccentPointLightIntensity = 3800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|Atmosphere")
    FLinearColor FogInscatteringColor = FLinearColor(0.06f, 0.08f, 0.16f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|Atmosphere")
    float FogDensity = 0.022f;

    /** Drives MaterialParameterCollection "GlobalWetness" (0..1) for wet stone / glossy marble / rain helipad reflections */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|PBR", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FloorWetness = 0.48f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World|VFX")
    bool bEnableSnowParticles = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnArenaWorldSwitched, EArenaWorld3DId, NewWorldId);

/**
 * Manages the 3 switchable High-Quality 3D Arena Worlds in Unreal Engine 5:
 * 1. Parco Post-Nucleare / Shadow Slug Plaza (wet stone octagon, snow, sodium lamp flicker, Bunker Slug -> SlaughterHouse)
 * 2. Sala Rossa SlaughterHouse (high-gloss black/cream checkered marble, crimson velvet pillars, Twin Peaks neon halo)
 * 3. Tetto Corporativo Orbital (rain-slick circular helipad rooftop, cyan HDR bloom ring, skyscraper aviation beacons)
 * Also drives the real-time 3D Combat Impact PointLight and MaterialParameterCollection wetness/flash parameters.
 */
UCLASS()
class SLAUGHTEROUT_API ASlaughterWorldManager : public AActor
{
    GENERATED_BODY()

public:
    ASlaughterWorldManager();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Worlds")
    TArray<FArenaWorld3DLightingProfile> WorldProfiles;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|References")
    TObjectPtr<ADirectionalLight> KeyDirectionalLight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|References")
    TObjectPtr<APointLight> PrimaryAccentLight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|References")
    TObjectPtr<APointLight> DynamicCombatImpactLight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|References")
    TObjectPtr<AExponentialHeightFog> AtmosphericFog;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|References")
    TObjectPtr<UNiagaraComponent> WinterSnowNiagara;

    /** Material Parameter Collection (MPC_SlaughterWorld) with scalars GlobalWetness, CombatLightIntensity & vectors CombatLightPos, CombatLightColor */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|PBR")
    TObjectPtr<UMaterialParameterCollection> WorldMaterialParamCollection;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Worlds")
    EArenaWorld3DId ActiveWorld = EArenaWorld3DId::PostNuclearWinterPlaza;

    UPROPERTY(BlueprintAssignable, Category = "SlaughterOut|Events")
    FOnArenaWorldSwitched OnArenaWorldSwitched;

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Worlds")
    void LoadArenaWorld(EArenaWorld3DId WorldId);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Worlds")
    void CycleNextArenaWorld();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|VFX")
    void TriggerCombatImpactLight(const FVector& WorldLocation, const FLinearColor& LightColor, float Intensity = 3.0f);

private:
    void PopulateDefaultWorldProfilesIfEmpty();
    void PushCombatLightToMPC();

    float BaseAccentIntensity = 3800.0f;
    float BaseFogDensity = 0.022f;
    FVector ImpactLightPos = FVector::ZeroVector;
    FLinearColor ImpactLightColor = FLinearColor(0.25f, 0.85f, 1.0f);
    float ImpactLightIntensity = 0.0f;
};
