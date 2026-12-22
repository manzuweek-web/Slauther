# The Slaughter~out!? — Modern Combat & Controls Spec (v2)

Shared spec for the WebGL prototype and the UE5 C++ project. Fixed-step 60 Hz, all timings in frames.

## 1. Control schemes
| Action | CLASSIC (Tekken 1/2/3/4) | MODERN (SF6-style) | Keyboard | Gamepad | Mobile |
|---|---|---|---|---|---|
| Attack A | LP (left punch) | LIGHT | U | X / Square | big btn 1 |
| Attack B | RP (right punch) | MEDIUM | I | Y / Triangle | big btn 2 |
| Attack C | LK (left kick) | HEAVY | J | A / Cross | big btn 3 |
| Attack D | RK (right kick) | SPECIAL (dir + SP = signature special) | K | B / Circle | big btn 4 |
| Assist (Modern only) | — | hold + A/B/C = auto-combo route | R | LT / L2 | toggle btn |
| Guard | hold Back (classic) | hold Guard btn (also hold Back) | G | LB / L1 | hold btn |
| Parry | Guard pressed ≤ 8f before hit | same | G tap | LB tap | tap guard |
| Throw | H (or LP+LK) | H | H | RB / R1 | btn |
| Heat (Burst / Smash) | E | E | E | RT / R2 | btn |
| Dash / Dash-cancel | Shift (or →→) | Shift | Shift | R3 / RS click | →→ swipe |
| Substitution | Q | Q | Q | L3 | btn |
| Style action | Space | Space | Space | Select/View | btn |
| Blue Super (slow-mo) | O (50 blue) | O | O | D-pad Up | btn |
| Green Ultimate / Rage Art | L (75 green, 50 in Rage) | L | L | D-pad Down | btn |
| Sidestep | tap Up / tap Down (or F) | same | W tap / S double-tap / F | stick up/down tap | swipe up/down on stick |

Modern SPECIAL mapping per character: neutral SP / forward SP / back SP / down SP map to the
character's 4 signature specials. Modern Assist routes: Assist+A = 3-hit light route, Assist+B = launcher route,
Assist+C = heavy ender route (auto-queued chain with 0.80x damage multiplier, like SF6's Modern penalty).

## 2. Input buffer
8-frame buffer for button presses; a buffered press is consumed the first frame the fighter can act.

## 3. Heat system (Tekken 8 style)
- One Heat per round (`heatAvailable`). Heat lasts 600f (gauge drains 1/frame).
- **Heat Burst** (Heat btn, not in Heat): startup 16, active 4, recovery 28, 35 dmg, MID, Power Crush, on hit stun 40f; always enters Heat; cinematic camera.
- **Heat Engager**: each character has flagged moves (`heatEngager`); on hit while Heat available → enter Heat + free auto-dash.
- **In Heat**: +12% damage, chip on block = 20% of damage (chip becomes defender's recoverable health), +4 blockstun, Heat Dash (Dash on hit: −150 gauge, auto-dash +advantage), aura VFX.
- **Heat Smash** (Heat btn in Heat): startup 14, 95 dmg, MID, launch, consumes the rest of the gauge and ends Heat.

## 4. Recoverable health
- 30% of each damage taken is recoverable (white bar segment between HP and missing HP).
- When a new combo starts against you (combo counter 0), previous recoverable health is lost.
- Regain: when your attacks hit, recover min(recoverable, 50% of damage dealt); when blocked, 25%.

## 5. Rage
- HP ≤ 25% → Rage: +10% damage, red aura; Green Ultimate becomes **Rage Art** (cost 50 instead of 75). Rage ends after the Rage Art.

## 6. Defense
- **Guard**: standing guard blocks HIGH/MID; crouch guard (down + guard / down-back) blocks LOW and ducks HIGH.
- **Parry**: Guard pressed ≤ 8f before a non-throw hit → 0 damage, attacker `PARRIED` 30f, defender +15 blue, 18f slow-mo. Missing the window → 20f parry cooldown (still guarding).
- **Power Crush**: moves flagged `powerCrush` absorb HIGH/MID hits during startup+active (take full damage, keep attacking). Lows and throws beat Power Crush.
- **Throw tech**: thrown fighter has 14f to press Throw or A/LP → THROW BREAK (both pushed apart, no damage). CPU break chance by difficulty.

## 7. Combo & scaling
Scaling per hit: 100, 100, 85, 75, 65, 55, 45, min 35% (supers/throws min 55%). HUD shows hits, total damage, scaling %.

## 8. Rounds
60s rounds, best of 3 (first to 2). Timeout → higher HP% wins (draw = both get a point). Match end → victory banner → back to character select.

## 9. CPU AI (EASY / NORMAL / HARD)
Reaction delay 22/14/8f; block chance 25/50/75%; punishes moves with recovery ≥ 14f on block; sidesteps linear strings/projectiles; throw break 20/45/70%; parry 0/10/25%; uses Heat when HP < 60% or on Heat Engager; uses Blue/Green when meter allows.
