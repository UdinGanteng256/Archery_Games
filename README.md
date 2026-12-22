# NOCK — Bodycam Traditional Archery (UE 5.9)

Eksperimen portofolio game panahan tradisional bergrafis realistis ala *Bodycam* di **Unreal Engine 5.9**, menggunakan:
- **Chest Cam** dengan decoupled deadzone free-aim (*Unrecord* / *Bodycam* style)
- **Hybrid Procedural Textures** (bake prosedural mikro + single-slab Substrate shaders live)
- **Procedural Animation** (Control Rig, IK, bow limb/string flex, spring sway, ragdoll)
- **UE Built-in Tactical AI** (AI Perception dengan fog & concealment, StateTree/BT, EQS cover/flank)
- **Stealth Knife Fallback** saat panah habis atau CQB

## Dokumentasi Desain
- GDD lengkap: [`docs/superpowers/specs/2026-12-22-bodycam-archery-gdd-design.md`](docs/superpowers/specs/2026-12-22-bodycam-archery-gdd-design.md)

## Baseline Hardware & Engine
- **Engine:** Unreal Engine `5.9.0`
- **Target Hardware (Min & Rekomendasi):** GTX 1060 (6GB VRAM), 1080p TSR `50%–67%`, target `30–60 FPS` (preset default non-HWRT, CSM, single-slab Substrate)
- **Asset Pipeline:** Free/engine/Fab sample assets + Tripo AI hero props (di-material ulang ke Substrate)

## Prasyarat Build (Pendekatan Hybrid C++)
- **Git + Git LFS** (`git lfs pull` setelah clone)
- **Visual Studio 2022** dengan workload **Game development with C++** dan Windows 10/11 SDK (diperlukan saat `Source/Test1/` mulai dibuat di Milestone M0)
