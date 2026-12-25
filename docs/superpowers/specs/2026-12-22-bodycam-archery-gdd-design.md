# Game Design Document — Project Codename: `NOCK` (Bodycam Traditional Archery)

**Status:** Approved (Final Baseline)
**Date:** 2026-12-22
**Engine:** Unreal Engine 5.9.0 (`E:/Unreal Engine/UE_5.9/`)
**Project File:** `Test1.uproject`
**Genre:** Solo PvE Stealth & Tactical Combat (Traditional Archery + Stealth Knife Fallback)
**Core Audience / Purpose:** Technical & visual portfolio showcase
**Target Hardware:** **GTX 1060 (6GB VRAM)** minimum & recommended baseline **(User Decision)** — realistic target: 1080p with **TSR (50%–67% screen percentage)** at **30–60 FPS** (aiming 45–60 FPS on trimmed Medium profile; 3GB VRAM SKU not guaranteed) **(Proposal)**.

> **Note on attribution:** Every item marked **(User Decision)** came directly from the project owner. Every item marked **(Proposal)** is a design or engineering call introduced to make the document actionable for a builder and remains open for override.

---

## 1. Intent and Why

This game is a solo portfolio experiment **(User Decision)** built to showcase three capabilities together in Unreal Engine 5.9:
1. Photorealistic real-time rendering inspired by *Bodycam* **(User Decision)**.
2. Procedural textures (zero dependency on massive hand-painted texture libraries) **(User Decision)**.
3. Procedural animation (minimal hand-keyed animation) **(User Decision)**.

The target player experience is raw, grounded, visceral immersion **(User Decision)**. The player feels the weight of drawing wood and string, hears arrows whistle through damp air, and survives tense engagements against tactical AI archers with unobtrusive aim and survival information.

---

## 2. Goals, Non-Goals, and Anti-Goals

### Goals
- Deliver a playable vertical slice of one compact misty forest-cliff sector with 5 to 8 tactical AI archers **(Proposal)**, verified in Editor PIE and packaged as a standalone Windows `.exe` at M5 **(Proposal)**.
- Achieve convincing *Bodycam* immersion using a chest-mounted camera **(User Decision)** with **decoupled deadzone free-aim** **(User Decision)**, raw lens optics, organic motion, slow auto-exposure, and a Hybrid Diegetic + Minimal Tactical HUD **(User Decision)**.
- Build environment and prop surfaces with **hybrid procedural textures**: live Substrate shader math for macro variation, wetness, moss, and puddles, combined with lightweight offline procedural bakes for heavy micro-normals **(User Decision)**.
- Allow free/engine/Fab sample assets plus **Tripo AI-generated meshes** **(User Decision)** for base geometry, locomotion, and dry foley, re-shaded with project procedural materials and driven by procedural animation.
- Drive bow flex, string deformation, arrow flight oscillation, knife swap/slash, player sway, breath/fatigue, and hit reactions procedurally via Control Rig, IK, spring solvers, and physics **(Proposal)**.
- Implement *Call of Duty*-style tactical enemy behavior (progressive sight/hearing perception, cover, peeking, flanking, alert propagation) using UE built-in AI tools, adapted strictly to traditional archery **(User Decision)**.
- Handle out-of-arrows situations via **arrow scavenging plus a lean stealth knife fallback** **(User Decision)**.
- Run smoothly on **GTX 1060 (6GB) baseline hardware** **(User Decision)** by keeping Substrate materials single-slab, leaning on offline procedural bakes + compact mipmaps, disabling Hardware RT by default, using LODs over heavy Nanite, and budgeting volumetric fog/shadows carefully (with an optional High/Epic capture preset) **(Proposal)**.
- Back up project history cleanly to GitHub with Unreal-appropriate `.gitignore` and Git LFS rules **(User Decision)**.

### Non-Goals
- Multiplayer, PvP, matchmaking, or replication.
- Modern archery hardware (compound bows, cams, laser sights, scopes, optics).
- Deep melee combat (no combos, parries, blocking trees, or dual-wielding — knife is strictly a lean stealth takedown and last-resort CQB tool).
- Open-world streaming, crafting systems, inventory grids, skill trees, or narrative cutscenes.
- Multiple enemy archetypes or boss fights in the initial vertical slice **(Proposal)**.
- CI/CD pipelines, branch protection, automated PR bots, or store-shipping packaging on GitHub **(User Decision: repo is for saving change history)**.

### Anti-Goals (Failure even if it technically works)
- **Arcade shooting gallery:** Hitscan arrows, instant draw, floating damage numbers, or glowing red enemy outlines.
- **Unplayable Chest Cam:** Bow riser or arm obscuring the center of the lens so completely that players miss at 10 meters purely due to blind guesswork.
- **Unfair AI:** Instant aimbot arrows fired through dense fog without audible draw telegraphs or realistic draw/hold time.
- **Static diorama:** Gorgeous screenshots where trees, bow, string, breath, and enemies feel stiff or disconnected in motion.
- **Unfinished bloat:** Ten half-built systems instead of one tight, stunning, fully playable ravine sector.

---

## 3. Environment & Project Constraints (Measured)

- **Engine version:** Unreal Engine `5.9.0-61469031+++UE5+Release-5.9` installed at `E:/Unreal Engine/UE_5.9/Engine/Binaries/Win64/`.
- **Current project state:** `Test1.uproject` is a blank Blueprint project (`TP_BlankBP` redirect). No `Source/` folder exists yet. Only `ModelingToolsEditorMode` is enabled.
- **Rendering baseline (`Config/DefaultEngine.ini`) vs GTX 1060 reality:**
  - `DefaultGraphicsRHI_DX12` with `PCD3D_SM6` (Pascal supports DX12 SM6 partially but lacks RT cores and mesh shaders; benchmark DX12 vs DX11 fallback in M3 if SM6 shader/driver overhead hurts frame times).
  - `GameDefaultMap=/Engine/Maps/Templates/OpenWorld` (World Partition defaults active; **Proposal:** create `L_Ravine_Main` as a compact non-World-Partition map to keep cooking, memory, and iteration lightweight).
  - `r.AllowStaticLighting=False`
  - `r.DynamicGlobalIlluminationMethod=1` (Lumen GI) — **GTX 1060 note:** Hardware RT must stay **off** in default scalability; benchmark Software Lumen (`Medium`/`Low`) vs **Screen Space GI / SkyLight + DFAO** because Lumen can be heavy on Pascal.
  - `r.ReflectionMethod=1` (Lumen Reflections) — fallback to **Screen Space Reflections (SSR) + Sky/Capture probes** on GTX 1060 default profile if Lumen Reflections exceeds frame budget.
  - `r.Shadow.Virtual.Enable=1` (Virtual Shadow Maps) — **GTX 1060 note:** VSM is expensive on Pascal; prefer **Cascaded Shadow Maps (CSM)** + contact shadows as default baseline, keeping VSM for High/Epic capture preset.
  - `r.GenerateMeshDistanceFields=True`
  - `r.RayTracing=True` + `r.RayTracing.RayTracingProxies.ProjectEnabled=True` — **conflict with GTX 1060 baseline:** GTX 1060 has no RT cores. Disable HWRT in default config/scalability (`r.RayTracing=False` or gated behind High preset) so shader permutations, VRAM, and startup cost stay lean.
  - `r.Substrate=True` (`ProjectGBufferFormat=0`) — keep materials **single-slab / simple BSDF** only; avoid stacked multi-layer Substrate blends to protect Pascal pixel throughput.
  - Extended luminance auto-exposure enabled (`LocalExposure` contrast scales at `0.8`).
- **Input baseline (`Config/DefaultInput.ini`):** Enhanced Input is already configured as default.
- **C++ Toolchain gap (Blocker for Approach A):** Visual Studio / MSVC (`Microsoft.VisualStudio.Component.VC.Tools.x86.x64`) is **not currently installed or registered** via `vswhere`. Neither `cl.exe` nor `clang++` is on `PATH`. Must install Visual Studio 2022 (or Build Tools) with **Game development with C++** and Windows 10/11 SDK before compiling `Source/Test1`.
- **Source control environment:**
  - `git version 2.55.0.windows.3` installed; `user.email` configured.
  - `git-lfs/3.7.1` installed.
  - `gh` (GitHub CLI) is **not installed** in `PATH` or default install folders.

---

## 4. Technical Approaches Considered

| Approach | Summary | Trade-offs | Decision |
| :--- | :--- | :--- | :--- |
| **A. Hybrid C++ Core + UE Visual Systems** | Ballistics, arrow physics/retrieval, stamina/fatigue, and custom AI task/EQS helpers in C++. Materials (Substrate), Control Rig, StateTree/BT, MetaSounds, and level assembly in UE Editor. | Requires installing MSVC/VS C++ toolchain and initial compile step. Gives clean Git-readable C++ diffs, strong portfolio signal, fast simulation, and rapid visual iteration. | **Selected (User Decision)** |
| **B. Pure Blueprint + Built-in UE Systems** | Keep `Test1` BP-only. Faster zero-setup prototyping. | Binary `.uasset` logic diffs poorly on GitHub and weakens technical portfolio readability. Math-heavy ballistics and procedural springs get messy in Blueprint graphs. | Rejected |
| **C. Heavy C++ + Runtime Procedural Geometry** | Build runtime meshes, foliage, and custom anim nodes directly in C++. | Steep complexity and debug overhead; high risk of missing the visual realism target within solo scope. | Rejected |

---

## 5. High Concept & Design Pillars

**Pitch:** Stalk through a rain-soaked, fog-choked cliffside forest viewed through a raw chest-mounted camera. Track patrol archers by ear, draw a creaking wooden bow against rising fatigue, and survive lethal traditional archery skirmishes where every arrow matters.

### Pillars
1. **Tactile Realism First:** Drawing, holding, releasing, and retrieving an arrow should feel physical through tension, wood creak, recoil, and surface impact.
2. **Hybrid Diegetic + Minimal Tactical HUD (User Decision)**. No minimap or arcade health bar. State is communicated through posture, breathing, lens optics, trembling arms, audio, and visible arrows in the quiver or ground.
3. **Fair Tactical AI:** Enemies fight smart using terrain, sound, and flanking, yet stay readable and human with audible bow draw, imperfect moving shots, and realistic reload cadence.
4. **Procedural Craft:** Show what Unreal Engine 5.9 can generate mathematically across both surfaces (Substrate) and movement (Control Rig + IK + springs).

---

## 6. Core Gameplay Loop & Combat Rules

### Sector Flow **(Proposal)**
1. **Infiltrate:** Player spawns at the lower ravine edge with a limited quiver (e.g., 10 wooden arrows, tunable via DataAsset). Distant crows, wind, water drips, and faint enemy patrol footsteps set the baseline.
2. **Observe & Stalk:** Player moves between boulders, fallen trunks, cliff overhangs, and wet pines. Movement speed trades noise for tempo (crouch-walk near silent, sprint loud on gravel/mud).
3. **Engage / Ambush:** Player draws the bow, accounts for drop, wind, and chest-cam parallax, and releases. Enemies react to arrow impacts, arrow whiz, sightlines, and wounded allies.
4. **Scavenge & Reposition:** Player breaks line of sight to avoid flanking volleys, pulls spent arrows back out of trees, rocks, or downed enemies (arrow condition can break on hard stone hits at a low tunable probability).
5. **Resolution:** Clearing all 5 to 8 patrolling archers completes the sector with a subtle diegetic outcome (brief quiet fade + minimalist end overlay with shots fired, hits, time, and instant restart). Taking lethal damage triggers a raw chest-cam collapse/static drop and instant restart.

### Lethality, Armor & Unified Hit Zones **(Proposal — Builder Check Call)**
Both player and AI archers share the same 5-zone `EHitZone` mapping derived from PhysicsAsset bone names:
- **`HeadNeck`:** Instant kill.
- **`VitalTorso` (Heart/Lung):** Instant kill or short bleed-out stagger (`<1.5s`) before collapse.
- **`LowerTorso`:** Heavy wound, slow limp, forced retreat to cover; second solid hit kills.
- **`BowArm`:** Interrupts draw/reload, brief stagger; second hit kills if already wounded.
- **`Limb` (Leg/Off-arm):** Leg hit reduces speed and triggers limping; second hit kills if already wounded.
- **`PM_ArmorLeather` rule:** Hits striking leather armor/bracer/vest at low draw energy (`<0.40`) or steep glancing angles (`>60°` off normal) downgrade a `VitalTorso` hit to a `LowerTorso` wound/stagger with a muffled leather thud and dust puff. High-energy clean shots penetrate normally.
- **Player survivability (No HP bar):** Same 5-zone table. First non-vital hit triggers muffled tinnitus, brief adrenaline heart-rate spike, darkened peripheral vignette, slower draw recovery, and heavy breathing. Second solid hit while wounded kills.

### Out-of-Arrows Flow & Stealth Knife Fallback **(User Decision)**
- When the player runs low or hits 0 arrows, no automatic defeat triggers.
- Players can **scavenge embedded or dropped arrows** around the ravine and on downed archers.
- Players can switch to or trigger a **Stealth Knife** (`IA_Knife`) for two grounded actions only **(Proposal)**:
  - **Quiet Rear/Unaware Takedown:** Close range (`<=1.6m`) against unaware or investigating enemies kills silently and recovers any arrows on their body.
  - **Desperate CQB Slash/Stab:** Close-range defensive strike with short cooldown and stamina cost; deals heavy stagger and takes 2 hits on healthy targets (1 hit on wounded/unaware). No combo system or parry tree.

---

## 7. Traditional Archery Mechanics & Ballistics

### Bow Handling (Enhanced Input) **(Proposal)**
- `IA_Move`, `IA_Look`: Grounded acceleration/deceleration, subtle momentum when changing direction.
- `IA_Crouch`: Lower silhouette, quieter footsteps, steadier bow sway.
- `IA_Sprint`: Short burst stamina drain, heavy camera bob, cannot draw bow.
- `IA_Draw` (Hold & Release): Pulls bowstring back smoothly along draw curve (`0.0 -> 1.0`). Releasing before minimum threshold (`0.25`) performs a weak dry-drop/short lob; releasing past threshold fires proportionally to draw energy.
- `IA_CancelDraw` (Right Click / dedicated key): Slowly eases the string down without firing and without dry-fire sound.
- `IA_Interact`: Retrieve embedded arrows from surfaces or bodies, inspect quiver count subtly (brief glance-down gesture if desired).
- `IA_Knife`: Quick draw/swap or context melee strike with stealth hunting knife (rear silent takedown when behind unaware target, desperate stab/slash in CQB).
- `IA_BreathHold`: Short breath-hold during draw to stabilize tremor for ~2.5s; releasing causes brief gasp recoil and sway rebound.

### Draw Tension & Fatigue **(Proposal)**
- Full draw takes ~`0.75s` to `0.95s` (tunable).
- Holding at full draw drains arm stamina after ~`2.0s` comfort window.
- Beyond comfort window, procedural forearm tremor, chest-cam breathing, and wood creak intensity ramp up until forced release or cancel.

### Ballistics Model (C++ Core)
Fixed-step substepped projectile simulation (not simple `ProjectileMovementComponent` straight-line hacks) so long shots, wind, and thin hitboxes behave accurately:
- **Gravity:** Standard `9.81 m/s²` scaled cleanly to UE units (`981 cm/s²`).
- **Quadratic Air Drag:** Velocity-dependent deceleration aligned with arrow mass and fletching drag coefficient.
- **Wind Field:** Global ravine wind vector sampled from a lightweight `UWindSubsystem` or MPC + local gust noise (also drives foliage sway and mist drift for visual wind reading).
- **Swept Segment Trace per Substep:** Continuous line trace from `PrevPos` to `NextPos` against complex physics materials (`PM_Wood`, `PM_Stone`, `PM_Mud`, `PM_Flesh`, `PM_ArmorLeather`).
- **Surface Impact Rules:**
  - `PM_Wood` / `PM_Flesh` / `PM_Mud`: Embeds along impact tangent with micro-jiggle spring oscillation; arrow becomes interactable for retrieval.
  - `PM_Stone`: High-angle glancing hits ricochet with spark burst and metallic/flint ping; perpendicular hits break or deflect the shaft.
- **Arrow Flight Alignment:** Arrow rotates smoothly along velocity vector with subtle pitch settling and sinusoidal shaft vibration (**archer's paradox**) early in flight.

### Core Data Shapes (C++ Foundation)
```cpp
UENUM(BlueprintType)
enum class EArrowState : uint8
{
    Nocked,
    InFlight,
    Embedded,
    Broken
};

UENUM(BlueprintType)
enum class EHitZone : uint8
{
    HeadNeck,
    VitalTorso,
    LowerTorso,
    BowArm,
    Limb
};

USTRUCT(BlueprintType)
struct FArrowBallisticParams
{
    GENERATED_BODY()
    float MassKg = 0.032f;
    float DragCoefficient = 0.45f;
    float MaxLaunchSpeedCmS = 6500.f;   // ~65 m/s traditional recurve/longbow
    float MinDrawToFire = 0.25f;
    float OptimalDrawTimeSec = 0.85f;
    float StoneBreakProbability = 0.35f;
};

USTRUCT(BlueprintType)
struct FArrowSimState
{
    GENERATED_BODY()
    FVector Position = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    float AgeSec = 0.f;
    float OscillationPhase = 0.f;
    EArrowState State = EArrowState::Nocked;
};

USTRUCT(BlueprintType)
struct FSurfaceImpactResponse
{
    GENERATED_BODY()
    float PenetrationDepthCm = 6.f;
    float RicochetAngleThresholdDeg = 22.f;
    float BreakChance = 0.f;
    float NoiseRadiusCm = 1200.f;
    bool bRetrievable = true;
};

UENUM(BlueprintType)
enum class EArcherAIState : uint8
{
    Patrol,
    Investigate,
    CoverEngage,
    Flank,
    Wounded,
    Dead
};

USTRUCT(BlueprintType)
struct FKnifeAttackParams
{
    GENERATED_BODY()
    float ReachCm = 160.f;
    float StealthBackDotThreshold = 0.55f; // ~56 deg rear cone
    float AttackCooldownSec = 0.65f;
    float NoiseRadiusCm = 450.f;
};
```

---

## 8. Chest Cam Perspective & Immersion System

The camera mount is a **Chest Cam** **(User Decision)**, attached to the character skeleton's upper sternum/clavicle mount rather than eye level.

### Decoupled Deadzone Free-Aim (*Unrecord* / *Bodycam* Style) **(User Decision)**
Camera yaw/pitch is **not rigidly locked** 1:1 to mouse movement:
- Moving the mouse first steers the **upper torso, arms, and bow/knife** smoothly within a configurable **free-aim deadzone box** (e.g., ±`18°` yaw, ±`12°` pitch, tuned in M2).
- When the aim vector pushes past the deadzone edge, the **chest camera and lower torso/pelvis** follow smoothly with spring damping and slight rotational lag.
- **Steep Pitch Handling **(Proposal)**:** When aiming steeply upward or downward (e.g., creek bed looking up at east cliff ledge), vertical deadzone compresses smoothly and spine/clavicle bend splits between hips and thoracic bones (`±65°` total) so the chest lens never clips into the neck or collar.
- **Centering:** Soft spring return biases the camera back toward the weapon heading during walking/sprinting so navigation always feels natural.

### Mitigating Blind-Aim Frustration **(Proposal)**
Because the chest lens sits ~20–25 cm below the eyes:
- Mount the camera at the **upper sternum** slightly forward of the chest harness so limbs and straps stay visible at the bottom corners without burying the sightline.
- Use a **canted traditional bow posture** (~20°–30° tilt while drawing) so the bow riser frames the lower-left while the drawn arrow shaft points visibly through the lower-center toward the target plane.
- During full draw, let the character subtly tuck the bow-shoulder and draw elbow into the camera's natural wide FOV so instinctive parallax can be learned reliably after a few shots.
- Include a **practice log / tree stump target** right behind the player spawn area so players calibrate chest-cam free-aim parallax in 10 seconds before entering the patrol ravine.

### Optical & Post-Process Stack (*Bodycam* Look) **(Proposal)**
- Wide FOV (`95°–105°` horizontal) with subtle barrel lens distortion in a Post Process Material.
- Mild chromatic aberration toward lens edges, subtle film grain scaled slightly higher in dark shadows, and light moisture/mist droplets near the edges when standing under dripping trees or heavy fog.
- Real-time physical camera auto-exposure tuned slightly slow (`SpeedUp`/`SpeedDown`) so stepping out from deep cliff shadow into misty overcast sky produces authentic exposure adjustment.
- Desaturated overcast grading with cold mossy greens, wet slate greys, and muted warm wood/leather tones.
- **Unstabilized motion:** Spring-damped rotational lag driven by pelvis/chest motion, footsteps, breathing, draw effort, heartbeat pulse when injured or holding breath, and abrupt jolt on arrow release or nearby impact.

---

## 9. Procedural Texture, Asset & Material Pipeline

### Asset Sourcing Strategy **(User Decision)**
- **Allowed:** Free/engine/Fab sample assets (e.g., UE5 Mannequin/Manny/Quinn, starter locomotion loops, Megascans/Fab foliage & rock bases, dry foley WAVs).
- **Custom Hero Props via Tripo AI:** Generate bespoke traditional bow, arrows, quiver, hunting knife, and key cliff/stump hero props using the owner's **Tripo AI subscription**. Clean topology, generate proper UVs/collision, strip mismatched baked diffuse colors, and **re-material everything onto the project's cohesive Substrate Master Materials** so the scene looks unified rather than AI-kitbashed.

### Hybrid Procedural Texture Strategy **(User Decision)**
To keep *Bodycam*-style realism while running smoothly on **GTX 1060 (6GB VRAM)**:
- **Offline Procedural Bake (heavy micro-detail):** Author tileable micro-normal, AO, roughness, and fine bark/grain/strata detail maps procedurally (via **UE Texture Graph** or equivalent procedural tool) into compact mipmapped textures (`512`–`1024` for props/environment, `1024`–`2048` hero bow/knife only) to stay comfortably within a 6GB VRAM budget.
- **Live Substrate Shader Math (macro variation & dynamics):** Use **single-slab Substrate BSDF** graphs for world-aligned macro breakup, slope-masked moss, height-driven wetness, puddle masks with subtle animated mist ripples, and bow/knife wear controlled by `MPC_Environment`. Avoid stacked/multi-layer Substrate blends or expensive multi-octave per-pixel Voronoi/fBM.

### Master Material Families
1. **`MM_Substrate_CliffRock`:** Baked procedural strata normal + live world-aligned macro breakup, slope-masked moss accumulation (`VertexNormalWS.Z`), height-driven wet darkening near ground/puddle plane.
2. **`MM_Substrate_ForestFloor`:** Baked procedural grit/needle maps + live mud/moss slope blend and dynamic puddle mask carving flat water normals (roughness ~`0.02`, animated drip ripples).
3. **`MM_Substrate_BarkWood`:** Baked fissure/bark grain + live directional north-side moss mask and rain-slick specular streaks tied to global dampness MPC.
4. **`MM_Substrate_BowCraft`:** Procedural wood grain / oil sheen / wear gradient along bow riser and limbs, twisted hemp/sinew normal for bowstring, procedural leather grain for bracer/quiver, brushed damp steel for stealth knife blade.
5. **`MM_Substrate_MossFoliage`:** Two-sided subsurface scattering for overcast backlit ferns/leaves/moss tufts, vertex wind sway synced to `UWindSubsystem` / MPC vector.

### Shared Control (`MPC_Environment`)
Single Material Parameter Collection controlling:
- `GlobalWetness` (`0..1`)
- `WindDirectionAndStrength` (`Vector4`)
- `FogDensityHint` (`float`)
- `AmbientTempColor` (overcast shift)

### Performance Rule for GTX 1060 (Foliage, Fog, Shadows)
- Prefer dense hero tree trunks, boulders, fallen logs, and cliff ledges for cover and silhouette readability over heavy overlapping alpha-masked canopies.
- Use **traditional static mesh LODs** instead of relying on Nanite (Pascal lacks modern mesh-shader / SM6.6 wave performance benefits).
- Use **Exponential Height Fog + lightweight distance fog cards** instead of ultra-dense volumetric fog grids; restrict Volumetric Fog resolution (`r.VolumetricFog.GridPixelSize=16` or higher) to protect Pascal GPU time.
- Limit WPO grass/fern layers to stealth corridors and eye-level framing; lean heavily on *Bodycam* lighting contrast, slow auto-exposure, reflections, and post-process optics for realism rather than raw polygon/ray-trace cost.

---

## 10. Procedural Animation & Rig Pipeline

Minimal keyframed base locomotion (walk/crouch/idle base loop if desired); **all archery, weapon mechanics, camera sway, and combat reactions are driven procedurally** **(Proposal)**.

### Player Character (True First-Person Full Body)
- **Upper-Body Aim & Draw (Control Rig):**
  - Left hand (bow grip) locks to bow riser grip socket; right hand (nock hand) drives along a spline/arc from arrow rest back to jaw/anchor point by `DrawAlpha`.
  - Shoulder/clavicle twist and torso cant adapt smoothly to look pitch, yaw, and bow cant angle.
  - Two-Bone IK / Full-Body IK resolves elbows naturally inside the chest-cam frame with no popping or wrist clipping.
- **Bow & String Deformation:**
  - Bow limbs bend procedurally via morph target, bone chain curvature, or Control Rig angle rotation proportional to `DrawAlpha` (plus tiny vibration ringdown post-release).
  - Bowstring rendered as dynamic 3-point curve/bone rig or `Cable`/procedural spline following upper limb tip, nock hand (while drawn) or release-point spring (while recoiling), and lower limb tip.
  - Arrow flexes subtly when nocked under tremor and vibrates with damped harmonic spring upon release.
- **Secondary Motion & Biometrics:**
  - Chest breathing oscillator (amplitude and frequency scale with stamina depletion and injury).
  - Hand tremor Perlin/multi-frequency noise activated past comfortable full-draw window.
  - Footstep pelvis dip and chest-cam counter-lag damped by critically damped spring solver (`SpringInterp`).

### Enemy AI Character
- Shared procedural bow draw, limb flex, and string rig.
- Upper-body procedural **Aim Offset** tracking player or predicted lead point (traditional archers visibly lead moving targets subtly or miss when player weaves).
- **Physical Animation + Hit Impulse:** Arrows apply directional impulse on the hit bone, triggering brief physical flinch/stagger before transitioning to full ragdoll on death (with arrow remaining embedded in the hit bone socket!).
- Grounded foot IK / lean into slopes on cliff terrain.

---

## 11. Tactical Enemy AI (UE Built-in, CoD-Style Traditional Archery)

One core archetype for the vertical slice: **`BP_AI_ForestArcher` (`Skirmisher`)** **(Proposal)**. All tactical brains use Unreal Engine's built-in AI stack **(User Decision)**.

### AI Stack
- **Navigation:** Runtime/static `NavMeshBoundsVolume` covering ravine floor, rock passes, and cliff ledges.
- **Perception & Progressive Stealth Awareness **(Proposal — Builder Check Call)**:** `UAIPerceptionComponent`
  - **Sight:** Feeds a **progressive awareness meter** (`0.0 -> 1.0`, invisible diegetic state) rather than instant binary detection. Fill rate scales with distance, `FogSightScale` (coupled to volumetric fog density), and player stance (crouch lowers rate). Subtle audio cue (branch rustle / sharp inhale / faint callout) telegraphs rising suspicion before switching to `CoverEngage`.
  - **Foliage Concealment:** Use lightweight **concealment volumes / custom trace channel (`ECC_Concealment`)** on dense fern/shrub patches instead of unreliable per-leaf alpha-mask visibility traces. Inside concealment, sight fill rate drops sharply unless within close proximity (`<5m`).
  - **Hearing:** Detects footsteps (surface + speed scaled), twig snaps, bow wood creak up close, knife slash, arrow whiz past head, arrow impact on tree/stone, and ally vocal callouts.
- **Decision Brain:** **StateTree** (modern UE5 built-in, clean state modeling) with Blackboard-style context data — or Behavior Tree + Blackboard if builder prefers a classic UE setup **(Builder Call)**.
- **Spatial Tactics:** **EQS (Environment Query System)**
  - `EQS_FindCover`: Scores positions near boulders/trunks/ledges occluded from player line-of-sight yet within short lateral peek distance.
  - `EQS_FindFlankArc`: Scores lateral nodes ~45°–90° around the player's last known direction to pressure static cover players.
  - `EQS_FindRetreat`: Used when wounded or arrow-suppressed at close range.

### State Machine (`EArcherAIState`)
1. **`Patrol`:** Walks linked patrol points along the ravine, checks sightlines, pauses to scan fog.
2. **`Investigate`:** Triggered by sound (footstep, impact) or brief glimpse. Moves cautiously toward `LastKnownLocation`, pauses, listens, raises bow half-draw while scanning. Returns to `Patrol` after timeout if nothing found.
3. **`CoverEngage`:** Player confirmed. Alerts nearby allies within shout radius (diegetic callout audio!). Moves to best EQS cover node, peeks sideways around trunk/rock, draws bow (`0.9s–1.3s` with audible creak), fires with realistic lead/spread, ducks back into cover.
4. **`Flank`:** If player pins the same angle or another ally is already pinning from front, one archer picks an `EQS_FindFlankArc` route to shift angle and catch player exposed.
5. **`Wounded`:** Leg/torso hit slows movement, induces limp animation, lowers fire cadence, biases toward retreat cover.
6. **`Dead`:** Physical ragdoll collapse; drops remaining retrievable arrows near body.

### Fairness Constraints
- Enemy bow draw emits a spatialized creak and subtle shoulder silhouette lean before release.
- Enemies do not shoot through solid foliage walls they cannot see through; brief peek exposure gives observant players a counter-shot window.
- Maximum simultaneous flankers capped (e.g., max 2 flankers at once) so engagements stay readable and tense rather than chaotic dogpiles.

---

## 12. Audio & Acoustic Immersion

Built with **MetaSounds** for procedural sound synthesis paired with minimal dry foley samples if needed **(Proposal)**.
- **Bow Foley:** Layered procedural wood creak tied directly to `DrawAlpha` + hold tension rate; taut string twang scaled by release velocity; subtle leather palm rustle.
- **Arrow Flight:** Velocity-mapped Doppler wind-whistle (`MetaSound` filtered noise) audible both on player shots and terrifyingly clear on near-miss enemy arrows.
- **Impact Synthesis:** Distinct pitch/resonance profiles for wood thud, stone flint-ping, wet mud squelch, and muffled flesh impact.
- **Environment Bed:** Dynamic damp-forest bed with wind howling across cliff faces, sparse rain drips, distant bird/crow calls (crows can subtly react when startled by sprint/combat), and spatialized canyon/cliff echo reverb triggered by proximity to rock walls.
- **Player Biometrics:** Low muffled heartbeat & controlled breathing during breath-hold, fatigue, or wounded states.
- **AI Callouts:** Short guttural/quiet whistles or tactical low calls (no cheesy arcade voice lines) to signal ally alert and flanking maneuvers while keeping traditional tone.

---

## 13. Level Design & Vertical Slice Layout

One handcrafted compact **Misty Forest-Cliff Ravine** sector (~`120m x 80m` playable envelope) **(Proposal)**:
- **Spawn & Calibration Clearing (South):** Safe shadowed overhang with a moss-covered stump/bark target ~12m away so players test chest-cam parallax, draw feel, and arrow retrieval before engaging.
- **Three-Lane Tactical Topology:**
  - *Low Creek / Mud Bed (Center):* Fast direct sightlines, wet puddles reflecting overcast sky, sparse fallen trunks for risky movement.
  - *Dense Pine Slope (West):* Strong stealth approach, close-quarters trunk cover, noisy dry/wet twig pockets.
  - *Elevated Cliff Ledge (East):* High-ground risk/reward vantage overlooking the ravine with limited escape routes and exposed silhouette.
- **Enemy Placement (6 Archers baseline):** 2 near creek bend, 2 patrolling west pines, 1 high-ground lookout on east cliff, 1 roving flanker near north exit clearing.
- **Lighting Direction:** Low overcast late afternoon sun cutting weakly through volumetric fog across the ravine ridge, delivering crisp rim silhouettes against misty shadows.

---

## 14. Technical Architecture & Repo Layout

### Code Module (`Source/Test1/`)
- `Archery/`:
  - `ArrowProjectile` (Actor/pooled struct runner driving `FArrowSimState` substepped ballistics, hit zone lookup, embed/ricochet, retrieval).
  - `BowComponent` (draw state machine, fatigue, breath-hold, recoil triggers, exposes `DrawAlpha`, `TremorAmount`, `TensionSoundParam` to Control Rig & MetaSounds).
  - `WindSubsystem` (world subsystem providing deterministic wind vector + gust noise synced to `MPC_Environment`).
- `Character/`:
  - `ArcheryCharacterBase` (shared player/AI base with unified 5-zone hit-zone capsule/bone mapping, `PM_ArmorLeather` attenuation, wound state, physical animation trigger).
  - `PlayerArcheryCharacter` (Chest Cam **decoupled deadzone free-aim** spring controller, Enhanced Input bindings, arrow retrieval trace, stealth knife trigger/swap, stamina/biometrics).
- `Weapons/` (or inside `Archery/`):
  - `StealthKnifeComponent` (lean rear takedown & CQB slash trace using `FKnifeAttackParams`, procedural grip/arm swing trigger).
- `AI/`:
  - `ArcherAIController` (Perception sight/hearing setup, fog density sight modifier, squad alert broadcaster).
  - `EQS` custom tests or C++ helper generators (cover occlusion & flank scoring if built-in EQS contexts need tuning).
  - `StateTree` tasks/conditions (C++ lightweight nodes for `DrawAndFire`, `PeekCover`, `CheckSuppress`).
- `Core/`:
  - `Test1GameMode` / `SectorDirector` (tracks remaining archers, instant restart, minimalist end stats).
  - `ArcheryDataAssets` (`UBowConfigDataAsset`, `UArrowConfigDataAsset`, `USurfaceResponseDataAsset`).

### Content Folder Convention (`Content/`)
```text
Content/
├── Core/            # GameMode, Input Actions, IMC, DataAssets, MPC_Environment
├── Characters/      # Mannequin/Hero meshes, ControlRigs, AnimBPs, PhysicalAnim profiles
├── Weapons/         # Traditional bow, arrows, quiver, cable/string rigs
├── Materials/       # Substrate Master Materials (MM_Substrate_*), Functions, Instances
├── Environment/     # Ravine cliffs, boulders, trees, foliage, decals
├── AI/              # StateTree (or BT), EQS queries, Patrol points
├── Audio/           # MetaSounds graphs, Reverb zones, Attenuation settings
├── FX/              # Niagara mist drips, flint sparks, bark chips, water ripples
└── Maps/            # L_Ravine_Main, L_Gym_ArcheryTest
```

---

## 15. GitHub Backup Repository Setup Plan

Per user instruction, the GitHub repo exists primarily to **save change history and backups** **(User Decision)** — keep setup clean and minimal:
1. Initialize Git locally inside `e:\Coba Coba UE\Test1`.
2. Add Unreal Engine 5 `.gitignore` excluding `Binaries/`, `DerivedDataCache/`, `Intermediate/`, `Saved/`, `.vs/`, `*.sln`, `*.VC.db`, build artifacts.
3. Add `.gitattributes` using **Git LFS** (already installed: `git-lfs/3.7.1`) for binary UE assets: `*.uasset`, `*.umap`, `*.ubulk`, `*.uexp`, `*.png`, `*.tga`, `*.exr`, `*.wav`, `*.fbx`, `*.blend`, `*.mp4`.
4. Add a concise `README.md` summarizing the portfolio concept, engine version (`UE 5.9`), setup prerequisites (Visual Studio MSVC workload), and link to this GDD.
5. Make initial commit on `main`.
6. Create/push to GitHub: either install/authenticate `gh` CLI (if desired) or push to a blank repo URL provided by the user.

---

## 16. Milestones (Verifiable Vertical Slice Sequence)

1. **M0 — Toolchain & Repo Backup:** Verify/install VS 2022 C++ toolchain, convert `Test1` to Hybrid C++, configure Git + LFS + GitHub backup push. *Verify:* Project compiles clean and initial commit appears on GitHub.
2. **M1 — Greybox Archery & Knife Gym (`L_Gym_ArcheryTest`):** Player moves with temporary chest-cam + decoupled deadzone free-aim, draws/releases substepped ballistic arrow with wind/drop/embed/retrieve, tests wood/stone/leather/target hit zones, plus basic stealth knife takedown/slash. *Verify:* Arrows drop realistically, embed on wood, ricochet/break on stone, can be picked back up, and knife takedown works from behind.
3. **M2 — Procedural Animation & Chest Cam Feel:** Full-body Control Rig (with Tripo AI/sample bow, arrow, knife meshes cleaned & rigged), bow limb flex, string tracking, arrow flex, canted posture, free-aim spine split, breathing/tremor, lens distortion/auto-exposure post-process. *Verify:* 10-second draw-and-shoot clip feels weighty and readable from chest cam free-aim with the projected sight.
4. **M3 — Procedural Texture Ravine (`L_Ravine_Main`):** Non-World-Partition compact ravine, hybrid single-slab Substrate master materials (baked `512`–`1024` micro-detail + live macro/wetness/moss/puddles), LOD static meshes, tuned overcast fog, 3-lane stealth ravine layout, calibration target at spawn. *Verify:* GTX 1060-equivalent scalability profile runs smoothly (target 45–60 FPS @ 1080p TSR 50%–67%, VRAM < 4.5GB) while materials show zero obvious tiling repetition.
5. **M4 — Tactical AI Archers:** `AI Perception` (progressive fog-adjusted sight + concealment volumes + hearing), `StateTree`/BT, `EQS` cover + flanking, shared procedural bow draw, physical hit reactions & ragdoll. *Verify:* Shooting near an archer triggers investigate/cover/flank loops; wounding slows them; killing leaves embedded arrow in ragdoll; stealth knife kills unaware targets quietly.
6. **M5 — MetaSounds, Packaging & Portfolio Polish:** Procedural wood creak, arrow Doppler whistle, knife foley, cliff echo reverb, biometrics, minimal sector clear/death restart loop, plus standalone Windows `.exe` cook/package check with PSO precaching. *Verify:* Full playthrough of 6 archers from stealth spawn to clear/restart runs smoothly in both PIE and packaged `.exe` with headphones.

---

## 17. What's Left to the Builder

- Exact Tripo AI vs Fab/sample mesh breakdown (keep hero bow/arrow/knife silhouettes consistent and re-shaded with project Substrate materials).
- Choosing between `StateTree` (preferred) vs classic `Behavior Tree` + `Blackboard` depending on builder familiarity with UE 5.9 StateTree API stability.
- Specific spline/bone count for bow limb bend and cable/string vibration damping constants.
- Exact Texture Graph bake recipes, noise frequencies, and Substrate node graph topology inside each Master Material.
- Final `DrawTime`, arrow count, free-aim deadzone angles (`±18° / ±12°`), wind strength, and post-process lens distortion values via playtesting in `L_Gym_ArcheryTest`.
- Exact GTX 1060 scalability split (CSM + SSR/SSGI vs trimmed Software Lumen, Volumetric Fog grid size, TSR screen percentage `50%`–`67%`) validated by profiling in M3; keep an optional High/Epic preset for stronger GPUs.

---

## 18. Key Risks & Mitigations

| Risk | Impact | Mitigation |
| :--- | :--- | :--- |
| **Decoupled Chest Cam free-aim feels hard or nauseating** | High | Tune deadzone angles, soft return spring, canted bow posture, and spawn calibration stump in M1/M2 before building ravine. |
| **Missing MSVC blocks C++ compile (Approach A)** | High | Install Visual Studio 2022 (`Game development with C++`) in M0 before generating `Source/Test1`. |
| **GTX 1060 bottleneck from UE 5.9 defaults (HWRT, VSM, Lumen, Substrate, Fog)** | High | Disable HWRT in default config; prefer CSM + single-slab Substrate + compact `512`–`1024` baked procedural maps + LODs + coarse fog grid + TSR `50%–67%`; benchmark SWRT Lumen vs SSGI/SkyLight early in M3 and target VRAM `< 4.5GB` for 6GB SKU safety. |
| **Tripo AI meshes have noisy topology / mismatched textures** | Medium | Clean/decimate meshes in Blender or UE Modeling Mode, verify clean UVs/collisions, and override textures with project Substrate Master Materials. |
| **Knife fallback expands into full melee scope creep** | Low-Med | Strictly cap to 1 rear silent takedown + 1 desperate CQB slash/stab; no combos, parries, or weapon-switching trees. |
| **AI shoots through fog unfairly or feels blind** | Medium | Progressive awareness meter scaled by `FogSightScale` and `ECC_Concealment`, audible draw telegraph (`0.9s+`), cap simultaneous flankers to 2. |
| **Large UE binary history bloats GitHub repo** | Low-Med | Configure Git LFS from commit 1; keep baked procedural maps compact (`1024`–`2048`). |

## Hybrid Diegetic + Minimal Tactical HUD (User Decision)

Posture, breathing, string tension and radial optics carry the physical cues. A small sight projects the same muzzle ray used on release, including tremor exactly once. It indicates direction before drop and wind. Draw below 25%, usable tension, overhold, held breath, empty quiver and knife have distinct geometry. Show quiver, draw, arm stamina, breath, stance, concealment, wound icon and remaining archers at the safe edges. Show [E] Retrieve Arrow and [F] Stealth Takedown only on valid targets. Keep hitscan arrows, damage numbers and glowing enemy outlines out.

Pause opens over play. Settings persist mouse sensitivity, shake, reduced flashing and reduced camera motion. SECTOR CLEARED or SIGNAL LOST takes priority with shots, hits, elapsed time and [R] restart. Reserve bone on opaque slate for readable text, moss for emphasis. Minimum gameplay contrast 4.5 to 1 and 18 px at 1080p.

### OpenGameUI selection before implementation

On 22 December the [MCP endpoint](https://gui.opengame.io/mcp) returned HTTP 500 on initialize and tools/list. Searched the same public /v1/search and /v1/sets catalog for stealth, sniper and archery and inspected the following generated game-inspired studies. The catalog labels them as generated design studies.

- [Lens Zero Breach, Bodycam](https://opengame.io/gui?set=lens-zero-breach&screen=fisheye-bodycam-porch-gun-game-tactical-hud) uses a minute center point, fine uppercase telemetry and negative space. Combine this with [Rooftop Service Route, Hitman 3](https://opengame.io/gui?set=rooftop-service-route&screen=rooftop-stealth-hud) corner equipment and concealment indicators. Add a moving tension arc or recurve ticks for archery.
- [Roofline Quiet Route, Sly Cooper](https://opengame.io/gui?set=roofline-quiet-route&screen=noir-pause-screen) gives pause a short vertical list with one strong selection. [Hitman 3 options study](https://opengame.io/gui?set=rooftop-service-route&screen=options-and-guidance-settings) aligns sans labels and values across a darkened scene. Use a single moss selection with a pointer.
- [Lanterns over Kiso, Tenchu](https://opengame.io/gui?set=lanterns-over-kiso&screen=debrief) leads with a bold condensed outcome above smaller aligned details, leaving the scene visible. Keep one restart instruction and omit scores and rewards.

### Pre-change instrumentation

Standalone UE 5.9, RTX 4060 8 GB, offscreen 1920 x 1080, screen percentage 60, stat unit enabled, CSV profile median frames 196 through 495 of 550, initial spawn, audio off. Game / Draw / GPU in ms were 2.777 / 7.106 / 6.550 in Gym and 3.837 / 7.840 / 7.119 in Ravine. The GTX 1060 budget requires a separate run.

### FigCraft and implementation (User Decision)

[NOCK.figcraft](../../figcraft/NOCK.figcraft) holds the gameplay, menu and result flows plus a sight comparison board. [NockIcons.figcraft](../../figcraft/NockIcons.figcraft) supplies the seven icon textures imported under /Game/Core/UI. [Controls and test instructions](../../figcraft/README.md) cover the prototype and runtime. UMG handles focus and state changes, Slate draws in DPI-adjusted coordinates and a camera material instance controls the single lens pass. A stack in the local widget handles the two menus. Gameplay remains keyboard and mouse only.

Inspected UE mesh descriptions before placing the rig. Bounds below are in cm in imported local space at scale 1.

| Forma asset | Center | Full size | Registration |
| --- | --- | --- | --- |
| RecurveBow | 0.88, -0.03, 0 | 12.90 ? 3.95 ? 125.59 | Grip near origin, limbs along Z. Yaw 180? puts the hemp ends at X -6 and Z ?62. Mask only hemp_string, keep walnut, leather_grip and shelf. |
| WoodArrow | -33.10, -0.55, 0 | 77.80 ? 3.50 ? 4.04 | Local +X. Feather end at -72, steel point at +5.8, wood shaft. |
| HuntingKnife | 1.46, -0.55, 0 | 26.61 ? 3.20 ? 2.10 | Blade extends +X from the guard, handle and pommel extend -X. |

The muzzle lies on the shaft axis at a plane 48 cm ahead of the pivot. The player sends the final tremor-bearing direction directly to the bow. AI continues to use its existing release interface. Stance and equipment changes publish events. Context queries run every 80 ms and the action validates again. The KBM map now swizzles W and S into Y, negates S and A, and sums opposed keys.

### Gym experiments (Proposal, pending player preference)

- **Snappy** is the initial tuning. At a scripted 60 Hz, 250 ms into a 30? turn it reached 29.48? versus 25.24? for **weighty**. At 500 ms the 18? free-aim offset had decayed to 3.59? versus 9.16?. Both stayed on the correct side of the target over two seconds. Snappy loses less tracking time on reversal. The weighty profile retains more offset while walking. These were scripted solver trials in Gym.
- **Dot and arc** is the initial sight. On the 12 m bullseye the dot occupies a 3 px center with a 6 px dark surround at 1080p. At full tension the arc sits 11 px from center. The alternative leaves the inner 7 px clear but places four hooks across the rim. The dot gives a more explicit release point and displays continuous tension. Both are selectable.
- Straight visibility traces hit CalibBullseye_12m on the stump. Neutral and paired negative and positive 18? yaw / 12? pitch edges measured 1.05, 1.06 and 1.04 px between projected muzzle-ray aim and projected impact. Applying the material's inverse radial UV model to the impact gave 1.05, 3.06 and 0.81 px. These are computed screen distances before gravity and wind, without reading back individual shader pixels.
- The clock test merged 0.05 and 0.15 speeds 30 ms apart, held 0.05 through 110 ms and restored the initial 0.73 by 131 ms. Decay reached zero within 1/1.8 seconds at 0.05. Travel during a large cue entered Ravine with dilation 1, trauma and angular offset zero, and 100? FOV. The sprint, knife and expired-buffer cases exercised native handlers. A controller flush tested cancellation.
- PIE instantiated BP_PlayerArcher, NockPlayerController, NockHUD and exactly one visible NockDisplay in each map. Standalone captures covered 1280 ? 720, 1920 ? 1080 and 2560 ? 1080, including both menu levels. No overlapping labels or clipped menus were observed. Minimum type is 14 pt (about 18.7 px at 96 DPI) at reference size. Linear luminance gives over 9:1 for the dimmest gameplay text against slate. The muted 720p wound run used all three reductions.

### Post-change frame times

Same stat unit and 300-frame CSV median protocol on the RTX 4060 with the editor open in the background. Game and Draw can overlap GPU work. The numbers are milliseconds per frame.

| Map and run | Game | Draw | GPU | GPU change vs original |
| --- | ---: | ---: | ---: | ---: |
| Gym original | 2.777 | 7.106 | 6.550 | ? |
| Gym final | 2.477 | 7.157 | 6.736 | +0.186 |
| Ravine original | 3.837 | 7.840 | 7.119 | ? |
| Ravine final | 3.241 | 11.464 | 11.225 | +4.106 |
| Ravine final code with original environment materials in a test copy | 3.601 | 7.529 | 7.130 | +0.011 |
| Ravine final, GI, reflection and shadow groups set to Medium | 2.897 | 6.118 | 4.835 | -2.284 |

The initial project logged missing Nanite and instanced mesh usage flags and rendered default materials. Saved the engine-generated usage flags for BowCraft, BarkWood, MossFoliage and CliffRock. The extra Ravine cost follows the three environment materials in the controlled rerun. A second final run with the editor closed measured 11.199 ms GPU. Medium used only launch-time overrides for sg.GlobalIlluminationQuality, sg.ReflectionQuality and sg.ShadowQuality at 1. Project defaults are unchanged. Repeat on a physical GTX 1060 before signing off the target.

A first ultrawide probe assumed that 25 frames after knife activation must still be inside cooldown. Screenshot I/O invalidated that assumption. The corrected probe starts a fresh swing and advances to 100 ms before recovery. Both the queued action and expired request passed on rerun. Physical focus loss, player preference, and a muted end-to-end takedown with all accessibility options enabled still need a hands-on pass.
