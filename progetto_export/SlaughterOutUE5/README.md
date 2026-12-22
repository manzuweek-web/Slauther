# The Slaughter~out!? — Unreal Engine 5.5 (C++) Project

Picchiaduro 3D moderno ad alta qualità (**Tekken 8 × Naruto Storm**) & Hub 3D esplorabile (`~Nuovo Mondo~`) ambientato in **3 mondi 3D post-nucleari**, configurato nativamente per **Android Vulkan (60 FPS Landscape)** e **PC (Lumen + Virtual Shadow Maps HDR)**.

## Architettura C++ Principale (`Source/SlaughterOut/`)

| Modulo | Classi Chiave | Responsabilità |
|---|---|---|
| **Data** | `SlaughterFighterTypes.h`, `USlaughterRosterSubsystem` | Tipi UE5 (`UENUM`/`USTRUCT`) per 8 modalità, 3 mondi 3D, 5 telecamere, Tripla Barra + caricamento runtime dei **7 JSON del Roster** (`Content/Data/Roster/*.json`, **45 mosse uniche**) con conversione automatica in centimetri Z-Up di UE5 |
| **Combat** | `ASlaughterFighterCharacter`, `USlaughterInputBufferComponent`, `ASlaughterCombatGameMode`, `ASubstitutionLogActor`, `UAnimNotifyState_SlaughterHitbox` | Loop deterministico a **60 Hz**, buffer input a 16 frame + **Just-Frame Electric (+25%)**, **Sidestep 3D orbitale** (`3D EVADE!`), **Sostituzione 3D Naruto** (4 barre ricaricabili + tronco fisico 3D + fumo Niagara), **Scatto Homing 3D**, pushbox radiale `XY` e hitbox agganciate agli `AnimMontage` |
| **Camera** | `ANarutoTekkenCameraRig` | 5 modalità live: `AutoHybrid`, `Tekken3DClassic`, `NarutoStorm3D`, `SelectTurntable3D` (360°), `NuovoMondoThirdPerson` |
| **World** | `ASlaughterWorldManager` | Gestione dei **3 Mondi 3D** (*Parco Post-Nucleare*, *Sala Rossa SlaughterHouse*, *Tetto Corporativo Orbital*), luci real-time, `AExponentialHeightFog`, `MaterialParameterCollection` (`GlobalWetness` + luce dinamica d'impatto 3D) e particelle Niagara |
| **Graphics** | `USlaughterGraphicsSettings` + `Config/Android/AndroidDeviceProfiles.ini` | Preset **Android Vulkan** (`720p`, `1080p`, `Ultra Flagship HDR`) e **PC Ultra Lumen HDR** con ACES Filmic Bloom a 60 FPS |
| **Modes & UI** | `USlaughterGameInstance`, `USlaughterHubWidget` | 8 modalità ufficiali, sblocco `[Stanza Chiusa]` (`SLUG`), 3 Dossier `CLASSIFIED`, profilo `• Id\|me` e routing controlli touch Android Landscape |

## Avvio Rapido in Unreal Engine 5.5
1. Apri `SlaughterOut.uproject` con **Unreal Engine 5.5** (con Visual Studio 2022 / Rider e Android NDK r26+ installati).
2. Genera i file di progetto (`Generate Visual Studio project files`) e compila il target `SlaughterOutEditor`.
3. Crea il `MaterialParameterCollection` `/Game/Materials/MPC_SlaughterWorld` con parametri `GlobalWetness` (Scalar), `CombatLightIntensity` (Scalar), `CombatLightPos` (Vector) e `CombatLightColor` (Vector) e collegalo a `ASlaughterWorldManager`.
4. Genera la base mesh umana realistica con scheletro UE5 Control Rig in Blender 4.x:
   ```bash
   blender --background --python Tools/Blender/generate_ue5_slaughter_human.py
   ```
5. Per il packaging mobile Android: **Platforms → Android → ASTC (arm64, Vulkan SM5)** (`SensorLandscape`, 60 FPS).
