#include "Combat/AnimNotifyState_SlaughterHitbox.h"
#include "Combat/SlaughterFighterCharacter.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotifyState_SlaughterHitbox::NotifyBegin(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    float TotalDuration,
    const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;
    if (ASlaughterFighterCharacter* Fighter = Cast<ASlaughterFighterCharacter>(MeshComp->GetOwner()))
    {
        Fighter->SetMontageHitboxActive(true, AttachedSocketName, BoxHalfExtentsCm, bOverrideMoveHitbox);
    }
}

void UAnimNotifyState_SlaughterHitbox::NotifyTick(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    float FrameDeltaTime,
    const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;
    if (ASlaughterFighterCharacter* Fighter = Cast<ASlaughterFighterCharacter>(MeshComp->GetOwner()))
    {
        Fighter->EvaluateActiveHitbox3D();
    }
}

void UAnimNotifyState_SlaughterHitbox::NotifyEnd(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;
    if (ASlaughterFighterCharacter* Fighter = Cast<ASlaughterFighterCharacter>(MeshComp->GetOwner()))
    {
        Fighter->SetMontageHitboxActive(false, NAME_None, FVector::ZeroVector, false);
    }
}
