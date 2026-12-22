#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SubstitutionLogActor.generated.h"

class UStaticMeshComponent;
class UNiagaraSystem;

/**
 * 3D wooden log decoy spawned at the fighter's exact world position during a Naruto-style
 * 3D Substitution escape, complete with physics spin and Niagara smoke burst.
 */
UCLASS()
class SLAUGHTEROUT_API ASubstitutionLogActor : public AActor
{
    GENERATED_BODY()

public:
    ASubstitutionLogActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Substitution")
    TObjectPtr<UStaticMeshComponent> LogMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Substitution|VFX")
    TObjectPtr<UNiagaraSystem> SmokeBurstNiagara;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Substitution")
    float LifeTimeSeconds = 2.4f;

protected:
    virtual void BeginPlay() override;
};
