# The Slaughter~out!? — Unity 3D URP Modern High-Quality 3D Fighter (Android & Desktop)

Fondamenta tecniche in **Unity 3D URP (C#)** per **The Slaughter~out!?**: picchiaduro **3D moderno ad alta qualità grafica** (*Tekken 8* × *Naruto Storm Connections*) e avventura in **mondi 3D esplorabili**, ambientato in un **inverno post-nucleare** dall'estetica **Dreamcore / Twin Peaks**, con protagonisti i **7 rapper Slaughter-boy** del **bunker segreto Slug** sulle tracce dei misteri della **SlaughterHouse**.

## Direzione Grafica 3D Moderna (Zero Retro / Zero 2D)
- **Rendering 3D PBR ad Alta Qualità** (`ModernPBR3DFighter.shader`): illuminazione fisicamente basata **Cook-Torrance GGX**, Normal Map, Metallic/Smoothness, Ambient Occlusion, Subsurface Scattering sulla pelle, ombre morbide in tempo reale, riflessi su superfici bagnate/marmoree e luci d'impatto 3D dinamiche (`ModernHDGraphicsPipeline.cs` con `Performance 720p`, `High 1080p`, `Ultra Native HDR` + MSAA 4× + ACES Filmic Bloom).
- **Modelli Umani 3D Interi ad Alta Definizione** (`Modern3DHumanBuilder.cs` + `Tools/Blender/generate_modern_3d_human.py`): proporzioni realistiche atletiche (~6,8 teste), mesh saldate continue ad alta densità, zero cubi, zero proporzioni chibi/retro.
- **3 Mondi 3D Giocabili** (`Modern3DWorldManager.cs`):
  1. **Parco Post-Nucleare / Shadow Slug Plaza** (cortile innevato riflettente, lampione volumetrico, Bunker Slug e skyline SlaughterHouse).
  2. **Sala Rossa SlaughterHouse** (interno *Twin Peaks* con marmo lucido bicolore, colonne cremisi e luci sospese).
  3. **Tetto Corporativo Orbital** (eliporto notturno ad alta quota tra grattacieli corporativi e luci aeronautiche).

## Struttura del Progetto
- `Assets/Scripts/Modes/SlaughterOutGameModeManager.cs` — Gestione delle **8 modalità ufficiali** (`~Nuovo Mondo~`, `Story Mode`, `Antico torneo Shadow Slug`, `Stanza dell’allenamento`, `Minigame online`, `Album & Trofei`, `Impostazioni`, `• Id|me`).
- `Assets/Scripts/UI/SlugBunkerTerminalMenu.cs` — Controller UI del menu tattico moderno **Slug Bunker Command Hub** (`[Stanza Chiusa]` sbloccabile, `[•] Id|me`, 3 dossier `CLASSIFIED`, barre di telemetria).
- `Assets/Scripts/Data/SlaughterBoyRosterRegistry.cs` & `FighterData.cs` — Registro dei **7 slot Slaughter-boy** (`01..07`: 4 giocabili + 3 slot classificati pronti `02`, `04`, `06`).
- `Assets/Resources/Roster/` — 7 file JSON (`01_nastysean.json`..`07_manuelito.json`) con 45 mosse uniche.
- `Assets/Scripts/Core/` — Loop deterministico 60Hz 3D (`CombatManager.cs`, `FighterController.cs` con **Sidestep 3D su asse Z**, **Sostituzione 3D a 4 barre**, **Smoke Dash Cancel 3D**, `InputBuffer.cs`, `MeterSystem.cs`, `CharacterCombatSystem.cs`).
- `Assets/Scripts/Systems/` — 4 moduli asimmetrici dedicati (`NastyseanCombatSystem`, `SansQlvCombatSystem`, `AledezCombatSystem`, `ManuelitoCombatSystem`).
- `Assets/Shaders/` — `ModernPBR3DFighter.shader` (URP PBR GGX + SSS + Dynamic Combat Lights + Aura Rim) e `ModernVolumetricLight.shader`.
- `Assets/Scripts/Visuals/` — `ModernHDGraphicsPipeline.cs`, `Modern3DWorldManager.cs`, `Modern3DHumanBuilder.cs`, `NarutoTekken3DCameraRig.cs` (`AutoHybrid` / `Tekken3DClassic` / `NarutoStorm3D` / `SelectTurntable3D` / `NuovoMondoThirdPerson`), `FighterAnimationDriver.cs`, `DreamcoreWinterEnvironment.cs`.
- `Assets/Scripts/Android/` & `Assets/Scripts/Input/` — Blocco Landscape `16:9 / 20:9`, `SafeAreaFitter` e pad touch moderno con Sidestep 3D.
