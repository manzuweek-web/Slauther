#include "Combat/SubstitutionLogActor.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraFunctionLibrary.h"

ASubstitutionLogActor::ASubstitutionLogActor()
{
    PrimaryActorTick.bCanEverTick = false;

    LogMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LogMesh"));
    SetRootComponent(LogMesh);
    LogMesh->SetSimulatePhysics(true);
    LogMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    LogMesh->SetMassOverrideInKg(NAME_None, 12.0f, true);
}

void ASubstitutionLogActor::BeginPlay()
{
    Super::BeginPlay();
    SetLifeSpan(LifeTimeSeconds);

    if (LogMesh)
    {
        LogMesh->AddImpulse(FVector(0.0f, 0.0f, 240.0f), NAME_None, true);
        LogMesh->AddAngularImpulseInDegrees(FVector(220.0f, 310.0f, 95.0f), NAME_None, true);
    }

    if (SmokeBurstNiagara)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(),
            SmokeBurstNiagara,
            GetActorLocation(),
            FRotator::ZeroRotator,
            FVector(1.25f),
            true,
            true
        );
    }
}
