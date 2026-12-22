#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Data/SlaughterFighterTypes.h"
#include "AnimNotifyState_SlaughterHitbox.generated.h"

/**
 * Authorable directly inside UE5 Anim Montages (Tekken 8 / AAA workflow) to synchronize
 * bone-attached or root-relative 3D active hitboxes with skeletal combat animations.
 */
UCLASS(meta = (DisplayName = "Slaughter 3D Combat Hitbox Window"))
class SLAUGHTEROUT_API UAnimNotifyState_SlaughterHitbox : public UAnimNotifyState
{
    GENERATED_BODY()

public:
    /** Optional socket/bone name on the skeletal mesh (e.g. hand_r, foot_l); if None, uses MoveData root-relative offset */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hitbox")
    FName AttachedSocketName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hitbox")
    FVector BoxHalfExtentsCm = FVector(38.0f, 34.0f, 28.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hitbox")
    bool bOverrideMoveHitbox = false;

    virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
    virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
    virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
