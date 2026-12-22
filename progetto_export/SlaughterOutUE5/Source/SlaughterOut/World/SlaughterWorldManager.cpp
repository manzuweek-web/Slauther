#include "World/SlaughterWorldManager.h"
#include "SlaughterOut.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "NiagaraComponent.h"
#include "Kismet/GameplayStatics.h"

ASlaughterWorldManager::ASlaughterWorldManager()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ASlaughterWorldManager::BeginPlay()
{
    Super::BeginPlay();
    PopulateDefaultWorldProfilesIfEmpty();
    LoadArenaWorld(ActiveWorld);
}

void ASlaughterWorldManager::PopulateDefaultWorldProfilesIfEmpty()
{
    if (WorldProfiles.Num() > 0)
    {
        return;
    }

    FArenaWorld3DLightingProfile W0;
    W0.WorldId = EArenaWorld3DId::PostNuclearWinterPlaza;
    W0.DisplayName = TEXT("Parco Post-Nucleare / Shadow Slug Plaza");
    W0.SubLevelName = TEXT("L_PostNuclearWinterPlaza");
    W0.KeyDirectionalColor = FLinearColor(0.62f, 0.78f, 1.0f);
    W0.KeyDirectionalIntensity = 4.2f;
    W0.AccentPointLightColor = FLinearColor(1.0f, 0.74f, 0.36f);
    W0.AccentPointLightIntensity = 4200.0f;
    W0.FogInscatteringColor = FLinearColor(0.06f, 0.08f, 0.16f);
    W0.FogDensity = 0.022f;
    W0.FloorWetness = 0.48f;
    W0.bEnableSnowParticles = true;

    FArenaWorld3DLightingProfile W1;
    W1.WorldId = EArenaWorld3DId::SlaughterHouseRedHall;
    W1.DisplayName = TEXT("Sala Rossa SlaughterHouse");
    W1.SubLevelName = TEXT("L_SlaughterHouseRedHall");
    W1.KeyDirectionalColor = FLinearColor(1.0f, 0.84f, 0.76f);
    W1.KeyDirectionalIntensity = 5.0f;
    W1.AccentPointLightColor = FLinearColor(0.95f, 0.14f, 0.28f);
    W1.AccentPointLightIntensity = 5200.0f;
    W1.FogInscatteringColor = FLinearColor(0.14f, 0.03f, 0.05f);
    W1.FogDensity = 0.014f;
    W1.FloorWetness = 0.72f;
    W1.bEnableSnowParticles = false;

    FArenaWorld3DLightingProfile W2;
    W2.WorldId = EArenaWorld3DId::OrbitalCorporateRooftop;
    W2.DisplayName = TEXT("Tetto Corporativo Orbital");
    W2.SubLevelName = TEXT("L_OrbitalCorporateRooftop");
    W2.KeyDirectionalColor = FLinearColor(0.72f, 0.90f, 1.0f);
    W2.KeyDirectionalIntensity = 4.6f;
    W2.AccentPointLightColor = FLinearColor(0.22f, 0.82f, 1.0f);
    W2.AccentPointLightIntensity = 4800.0f;
    W2.FogInscatteringColor = FLinearColor(0.04f, 0.08f, 0.14f);
    W2.FogDensity = 0.018f;
    W2.FloorWetness = 0.82f;
    W2.bEnableSnowParticles = true;

    WorldProfiles.Add(W0);
    WorldProfiles.Add(W1);
    WorldProfiles.Add(W2);
}

void ASlaughterWorldManager::CycleNextArenaWorld()
{
    const int32 NextIdx = (static_cast<int32>(ActiveWorld) + 1) % 3;
    LoadArenaWorld(static_cast<EArenaWorld3DId>(NextIdx));
}

void ASlaughterWorldManager::LoadArenaWorld(EArenaWorld3DId WorldId)
{
    ActiveWorld = WorldId;

    for (const FArenaWorld3DLightingProfile& Profile : WorldProfiles)
    {
        if (Profile.WorldId != WorldId) continue;

        if (KeyDirectionalLight && KeyDirectionalLight->GetLightComponent())
        {
            KeyDirectionalLight->GetLightComponent()->SetLightColor(Profile.KeyDirectionalColor);
            KeyDirectionalLight->GetLightComponent()->SetIntensity(Profile.KeyDirectionalIntensity);
        }

        BaseAccentIntensity = Profile.AccentPointLightIntensity;
        if (PrimaryAccentLight && PrimaryAccentLight->PointLightComponent)
        {
            PrimaryAccentLight->PointLightComponent->SetLightColor(Profile.AccentPointLightColor);
            PrimaryAccentLight->PointLightComponent->SetIntensity(BaseAccentIntensity);
        }

        BaseFogDensity = Profile.FogDensity;
        if (AtmosphericFog && AtmosphericFog->GetComponent())
        {
            AtmosphericFog->GetComponent()->SetFogInscatteringColor(Profile.FogInscatteringColor);
            AtmosphericFog->GetComponent()->SetFogDensity(BaseFogDensity);
        }

        if (WinterSnowNiagara)
        {
            if (Profile.bEnableSnowParticles) WinterSnowNiagara->Activate(true);
            else WinterSnowNiagara->Deactivate();
        }

        if (WorldMaterialParamCollection && GetWorld())
        {
            if (UMaterialParameterCollectionInstance* MPC = GetWorld()->GetParameterCollectionInstance(WorldMaterialParamCollection))
            {
                MPC->SetScalarParameterValue(TEXT("GlobalWetness"), Profile.FloorWetness);
            }
        }

        UE_LOG(LogSlaughterOut, Log, TEXT("Switched UE5 3D Arena World to: %s (Wetness=%.2f)"), *Profile.DisplayName, Profile.FloorWetness);
        break;
    }

    OnArenaWorldSwitched.Broadcast(WorldId);
}

void ASlaughterWorldManager::TriggerCombatImpactLight(const FVector& WorldLocation, const FLinearColor& LightColor, float Intensity)
{
    ImpactLightPos = WorldLocation;
    ImpactLightColor = LightColor;
    ImpactLightIntensity = FMath::Max(ImpactLightIntensity, Intensity);

    if (DynamicCombatImpactLight)
    {
        DynamicCombatImpactLight->SetActorLocation(WorldLocation);
        if (DynamicCombatImpactLight->PointLightComponent)
        {
            DynamicCombatImpactLight->PointLightComponent->SetLightColor(LightColor);
            DynamicCombatImpactLight->PointLightComponent->SetIntensity(ImpactLightIntensity * 2800.0f);
        }
    }

    PushCombatLightToMPC();
}

void ASlaughterWorldManager::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

    // Subtle organic sodium streetlamp flicker / Twin Peaks crimson breathing
    if (PrimaryAccentLight && PrimaryAccentLight->PointLightComponent)
    {
        const float Flicker = (ActiveWorld == EArenaWorld3DId::PostNuclearWinterPlaza)
            ? (1.0f + (FMath::Sin(TimeSec * 23.0f) * 0.5f + FMath::Sin(TimeSec * 53.0f) * 0.5f) * 0.045f)
            : (0.90f + 0.10f * FMath::Sin(TimeSec * 1.9f));
        PrimaryAccentLight->PointLightComponent->SetIntensity(BaseAccentIntensity * Flicker);
    }

    if (AtmosphericFog && AtmosphericFog->GetComponent())
    {
        AtmosphericFog->GetComponent()->SetFogDensity(BaseFogDensity * (1.0f + 0.07f * FMath::Sin(TimeSec * 0.45f)));
    }

    // Decay dynamic 3D combat impact light smoothly
    if (ImpactLightIntensity > 0.01f)
    {
        ImpactLightIntensity = FMath::FInterpConstantTo(ImpactLightIntensity, 0.0f, DeltaSeconds, 7.5f);
        if (DynamicCombatImpactLight && DynamicCombatImpactLight->PointLightComponent)
        {
            DynamicCombatImpactLight->PointLightComponent->SetIntensity(ImpactLightIntensity * 2800.0f);
        }
        PushCombatLightToMPC();
    }
}

void ASlaughterWorldManager::PushCombatLightToMPC()
{
    if (!WorldMaterialParamCollection || !GetWorld()) return;

    if (UMaterialParameterCollectionInstance* MPC = GetWorld()->GetParameterCollectionInstance(WorldMaterialParamCollection))
    {
        MPC->SetVectorParameterValue(TEXT("CombatLightPos"), FLinearColor(ImpactLightPos.X, ImpactLightPos.Y, ImpactLightPos.Z, 1.0f));
        MPC->SetVectorParameterValue(TEXT("CombatLightColor"), ImpactLightColor);
        MPC->SetScalarParameterValue(TEXT("CombatLightIntensity"), ImpactLightIntensity);
    }
}
