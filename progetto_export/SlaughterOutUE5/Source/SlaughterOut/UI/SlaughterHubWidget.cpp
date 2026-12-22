#include "UI/SlaughterHubWidget.h"
#include "Modes/SlaughterGameInstance.h"
#include "Combat/SlaughterCombatGameMode.h"
#include "Combat/SlaughterFighterCharacter.h"
#include "Combat/SlaughterInputBufferComponent.h"
#include "Camera/NarutoTekkenCameraRig.h"
#include "World/SlaughterWorldManager.h"
#include "Kismet/GameplayStatics.h"

void USlaughterHubWidget::SelectMode(ESlaughterGameModeType Mode)
{
    if (USlaughterGameInstance* GI = Cast<USlaughterGameInstance>(GetGameInstance()))
    {
        GI->LaunchGameMode(Mode);
    }
}

void USlaughterHubWidget::RequestCycleArenaWorld()
{
    if (ASlaughterCombatGameMode* GM = Cast<ASlaughterCombatGameMode>(UGameplayStatics::GetGameMode(GetWorld())))
    {
        if (GM->WorldManager)
        {
            GM->WorldManager->CycleNextArenaWorld();
        }
    }
}

void USlaughterHubWidget::RequestCycleCameraMode()
{
    if (ASlaughterCombatGameMode* GM = Cast<ASlaughterCombatGameMode>(UGameplayStatics::GetGameMode(GetWorld())))
    {
        if (GM->ActiveCameraRig)
        {
            GM->ActiveCameraRig->CycleCombatCameraMode();
        }
    }
}

void USlaughterHubWidget::RouteTouchButton(ESlaughterButtonMask Button)
{
    if (ASlaughterFighterCharacter* Fighter = Cast<ASlaughterFighterCharacter>(GetOwningPlayerPawn()))
    {
        if (Fighter->InputBuffer)
        {
            Fighter->InputBuffer->QueueButtonPress(Button);
        }
    }
}

void USlaughterHubWidget::RouteTouchSidestep(int32 DirectionSign)
{
    if (ASlaughterFighterCharacter* Fighter = Cast<ASlaughterFighterCharacter>(GetOwningPlayerPawn()))
    {
        if (Fighter->InputBuffer)
        {
            Fighter->InputBuffer->QueueSidestep(DirectionSign);
        }
    }
}

void USlaughterHubWidget::RouteTouchSubstitution()
{
    if (ASlaughterFighterCharacter* Fighter = Cast<ASlaughterFighterCharacter>(GetOwningPlayerPawn()))
    {
        if (Fighter->InputBuffer)
        {
            Fighter->InputBuffer->QueueSubstitution();
        }
    }
}

void USlaughterHubWidget::RouteTouchChakraDash()
{
    if (ASlaughterFighterCharacter* Fighter = Cast<ASlaughterFighterCharacter>(GetOwningPlayerPawn()))
    {
        if (Fighter->InputBuffer)
        {
            Fighter->InputBuffer->QueueChakraDash();
        }
    }
}

void USlaughterHubWidget::TriggerClassifiedDossier(FName DossierId)
{
    if (USlaughterGameInstance* GI = Cast<USlaughterGameInstance>(GetGameInstance()))
    {
        const FString Text = GI->OpenClassifiedDossier(DossierId);
        OnClassifiedDossierOpened(DossierId, Text);
    }
}
