#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterHubWidget.generated.h"

/**
 * C++ base class for the Modern Frosted-Glass Tactical Command Hub & Android Dual-Thumb Touch HUD
 * in Unreal Engine 5 UMG / CommonUI. Exposes all 8 official modes, 3 Classified dossiers,
 * 3D world switch, camera mode switch, and touch-action routing directly to UMG Designer widgets.
 */
UCLASS(Abstract, Blueprintable)
class SLAUGHTEROUT_API USlaughterHubWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void SelectMode(ESlaughterGameModeType Mode);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void RequestCycleArenaWorld();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void RequestCycleCameraMode();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void RouteTouchButton(ESlaughterButtonMask Button);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void RouteTouchSidestep(int32 DirectionSign);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void RouteTouchSubstitution();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void RouteTouchChakraDash();

    UFUNCTION(BlueprintImplementableEvent, Category = "SlaughterOut|UI")
    void OnClassifiedDossierOpened(FName DossierId, const FString& DecryptedText);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|UI")
    void TriggerClassifiedDossier(FName DossierId);
};
