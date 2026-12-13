# Effect dispatch tables

[Engine guide and address key](engine-for-modders.md) · [Agi smoke walkthrough](engine-skill-effects.md)

These are **executable** tables, not offsets to write into a BED. Targets are hexadecimal guest VAs, labels are checkout names (some provisional), and a dash means zero, not a spare slot.

## Placement

`btlFormationUpdateEntryEffects` indexes `gBtlFormationPlaceFuncs` (VA `0x696490`) by the type byte at entry `+8`. The 16-byte parameters also serve as `BtlFormationAnchor`: bytes `+1/+2` select height/position modes; `u16 +4` is a joint or radius. Type 0 scales the unit's bounds by its scale. Side 1 reverses source and target. Types 5 and 6 have null targets even though the fade switch groups 6 with unit-following types. Counts are stored entries across 512 skill BEDs, not calls.

| Type | Cell VA | Target VA | Current symbol | Count |
|---|---|---|---|---|
| 0 | 0x696490 | 2b99d0 | btlFormationPlaceAroundUnit | 697 |
| 1 | 0x696494 | 2b9b00 | btlFormationPlaceAtHelper | 4 |
| 2 | 0x696498 | 2b9f30 | btlFormationPlaceAroundOwnSide | 0 |
| 3 | 0x69649c | 2ba000 | btlFormationPlaceAroundOpposingSide | 10 |
| 4 | 0x6964a0 | 2b9e80 | btlFormationPlaceAroundAllUnits | 48 |
| 5 | 0x6964a4 | — | - | 0 |
| 6 | 0x6964a8 | — | - | 0 |
| 7 | 0x6964ac | 2b9b00 | btlFormationPlaceAtHelper | 2 |
| 8 | 0x6964b0 | 2b9c00 | btlFormationPlaceAtWeaponHelper1 | 0 |
| 9 | 0x6964b4 | 2b9d40 | btlFormationPlaceAtWeaponHelper0 | 0 |
| 10 | 0x6964b8 | 2b9c00 | btlFormationPlaceAtWeaponHelper1 | 0 |
| 11 | 0x6964bc | 2b9d40 | btlFormationPlaceAtWeaponHelper0 | 0 |
| 12 | 0x6964c0 | 2ba0d0 | btlFormationClearAttachVector | 118 |

## Primitive

`gEffectRecordCallbacks` row VA = `0x69be20 + 0x34 × kind` (primitive `+4`). These are call shapes in [mdlEffect.c](../src/Graphics/Model/mdlEffect.c), not universal prototypes. `mdlEffectCommitTreeFrame` and `mdlEffectFlushTreeFrame` call slots 2 and 3 only with child mask 2 clear and the tested frame at or past the child's start. `mdlEffectAdvanceChild` and `mdlEffectUpdateChild` omit those tests. Formation entry timing is separate.

| Slot | Shape seen at game call sites |
|---|---|
| 0 | create(record or primitive) → payload |
| 1 | table only; no C dispatch inferred |
| 2 | advance(payload) during commit at frame ≥ start, then frame advances |
| 3 | update(payload) on flush using frame − 1; particle path can enqueue |
| 4 | destroy(payload) |
| 5 | clone(existing payload) → payload |
| 6 | table only; no C dispatch inferred |
| 7 | optional reset(payload) |
| 8 | optional position(payload, data or vector address) |
| 9 | optional orientation(payload, vector address) |
| 10 | scalar scale(payload, f32), not an integer scale word |
| 11 | vector scale(payload, &scaled, record) at the tree caller |
| 12 | color(payload, argument) or color(payload, packed child × parent tint, record) |

<details><summary>All 32 primitive rows, target VAs in slot order 0–12</summary>

| Kind | Source label | Row VA | 0–3 | 4–7 | 8–12 |
|---|---|---|---|---|---|
| 0 | NONE | 0x69be20 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 1 | PARTICLE | 0x69be54 | `326510 3293d0 329350 3293a0` | `326740 3268c0 3269e0 327220` | `329430 329460 3294a0 — 329490` |
| 2 | TRACK | 0x69be88 | `332370 332f10 332b60 332e10` | `332700 332780 — 332b30` | `333020 333050 3330b0 — 333080` |
| 3 | default | 0x69bebc | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 4 | BLUR_FILTER_COPIED | 0x69bef0 | `34b1a0 34b600 34b520 34b5c0` | `34b320 34b3a0 — 34b510` | `34b680 — 34b6a0 — 34b690` |
| 5 | BLUR_FILTER_DIRECT | 0x69bf24 | `34b6b0 34bb10 34ba30 34bad0` | `34b830 34b8b0 — 34ba20` | `34bb90 — 34bbb0 — 34bba0` |
| 6 | default | 0x69bf58 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 7 | SPRITE | 0x69bf8c | `3461a0 347100 346510 346530` | `346350 3463c0 346460 346500` | `347130 347140 347160 — 347150` |
| 8 | default | 0x69bfc0 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 9 | FLARE | 0x69bff4 | `3472d0 347cb0 347390 3473b0` | `347300 347350 — 347380` | `347ce0 — — — 347cf0` |
| 10 | FLASH_QUAD | 0x69c028 | `341fd0 342380 3422d0 342330` | `3420c0 342130 — 342280` | `342410 342420 342440 342460 342430` |
| 11 | default | 0x69c05c | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 12 | RING | 0x69c090 | `3394f0 3396d0 339620 339680` | `339530 3395a0 — 3395d0` | `339760 339770 339790 3397b0 339780` |
| 13 | THUNDER | 0x69c0c4 | `337b70 337d40 337c90 337cf0` | `337bb0 337c10 — 337c40` | `337dd0 337de0 337e00 — 337df0` |
| 14 | default | 0x69c0f8 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 15 | 15 | 0x69c12c | `3325d0 332f10 332b60 332e10` | `332700 332880 — 332b30` | `333020 333050 3330b0 — 333080` |
| 16 | WIND | 0x69c160 | `345db0 3460a0 345ff0 346050` | `345ea0 345f00 — 345fa0` | `346130 346140 346160 346180 346150` |
| 17 | default | 0x69c194 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 18 | default | 0x69c1c8 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 19 | default | 0x69c1fc | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 20 | default | 0x69c230 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 21 | SHAKE | 0x69c264 | `347fc0 348300 3482b0 3482f0` | `348030 348090 — 348100` | `— — — — —` |
| 22 | default | 0x69c298 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 23 | SCREEN_SPRITE | 0x69c2cc | `350230 351250 3505b0 3505d0` | `3503e0 350450 350500 3505a0` | `— — — — 351280` |
| 24 | default | 0x69c300 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 25 | default | 0x69c334 | `324650 324630 324630 324630` | `324630 324650 324640 324630` | `324640 324640 324660 324640 324670` |
| 26 | MODEL | 0x69c368 | `34bfc0 34c5d0 34c350 34c5a0` | `34c160 34c1b0 34c250 34c320` | `34c630 34c640 34c660 — 34c650` |
| 27 | HELPER | 0x69c39c | `34c670 34d050 34cc00 34cf30` | `34c890 34c940 34c9b0 34cb60` | `34d090 34d0a0 34d0c0 — 34d0b0` |
| 28 | OBJECT_PARTICLE | 0x69c3d0 | `34d510 34e3d0 34db30 34e390` | `34d670 34d6f0 34d810 34db00` | `34e420 34e450 34e490 — 34e480` |
| 29 | DISTORT_PARTICLE | 0x69c404 | `34e4c0 34fbe0 34f6b0 34fba0` | `34e610 34e690 34e800 34e910` | `34fc30 34fc60 34fca0 — 34fc90` |
| 30 | LINE_NOVA | 0x69c438 | `352800 352b80 352ad0 352b30` | `352910 352980 — 352a80` | `352c10 — — — 352c20` |
| 31 | BATTLE | 0x69c46c | `357830 357ce0 357c10 357c80` | `357930 3579b0 — 357ba0` | `357d90 357da0 357dc0 — 357db0` |

Short labels follow `mdlEffectIds.h`. Kind 15 is not a proven synonym of 2.

</details>

## Emitter

`mdlEffectAllocTrackPath` uses the ID from record `+0xc` to index `gEffTrackKinds` at `0x69c510 + 16 × id`. Paths include `ParticleCreateFromSource`, `TrackBuildPath`, `ObjectParticleRebuildRecords` and `DistortParticleRebuildRecords`. Only the particle material/child choice at `+0x1c` described in the walkthrough is specific to kind 1. Work bytes are per primary; parameter bytes are per copy (two copies).

| ID | Advance VA | Apply-scale VA | Work bytes | Param bytes | Advance symbol |
|---|---|---|---|---|---|
| 0 | — | — | 0x0 | 0x0 | - |
| 1 | 32af30 | 32b990 | 0x3c | 0xf0 | EffWaveUpdate |
| 2 | 32ba30 | 32c2b0 | 0x1c | 0xe0 | EffMotionEmitterUpdate |
| 3 | 32c340 | 32cd70 | 0x40 | 0xf4 | mdlEffectUpdateHelixEmitter |
| 4 | 32ce10 | 32d7c0 | 0x34 | 0xe8 | mdlEffectUpdateOrbitEmitter |
| 5 | 32d840 | 32e110 | 0x1c | 0xe8 | EffConeEmitterUpdate |
| 6 | 32e1a0 | 32eab0 | 0x1c | 0xec | EffConeAngleEmitterUpdate |
| 7 | 32eb40 | 32f8b0 | 0x4c | 0x124 | EffBezierEmitterUpdate |
| 8 | 32f910 | 330100 | 0xf8 | 0xf8 | mdlEffectUpdateFloorEmitter |
| 9 | 330190 | 330bb0 | 0xe8 | 0xe8 | mdlEffectUpdateBoundedEmitter |
| 10 | 330c40 | 3315d0 | 0x24 | 0xf8 | mdlEffectUpdateSwirlEmitter |
| 11 | 331650 | 331fd0 | 0x40 | 0x110 | EffSwayParticleUpdate |

## Battle subkind

For kind 31, `EffBattleAllocWork` uses `gEffKindBlockKinds` at `0x69ccf0 + 28 × (subkind & 0xffff)`. Words: setup, create, release, clone from record, advance, update, allocation/copy length. Setup and update are zero throughout and omitted below. Agi's `O-LCHAR` at BED `0x15ad0` selects 31/2: row VA `0x69cd28`, advance cell `0x69cd38`. Parameters at BED `0x15afc` (30 total, 2 in, 20 out) affect battle character lights, not field lighting.

| Subkind | Create | Release | Clone | Advance | Bytes | Advance symbol |
|---|---|---|---|---|---|---|
| 0 | — | — | — | — | 0x0 | - |
| 1 | 352e10 | 352f20 | 352eb0 | 352f70 | 0x30 | btlEplStepUnitFadeInOut |
| 2 | 353960 | 353990 | — | 3539c0 | 0x10 | btlEplStepColorPairFade |
| 3 | — | 354290 | — | 3542a0 | 0x10 | btlEplStepUnitRgbaFade |
| 4 | 354b20 | 354b50 | — | 354b80 | 0x10 | btlEplStepFieldLightPairFade |
| 5 | 355670 | 3556a0 | — | 3556d0 | 0x10 | btlEplStepColorFade |
| 6 | 355dd0 | 355ee0 | 355e70 | 355f30 | 0x28 | btlEplStepLightFadeInOut |
| 7 | — | — | — | 3569e0 | 0x20 | btlEplUnitApplyMotion |
| 8 | 356b00 | 356c20 | 356ba0 | 356c70 | 0x30 | btlEplStepUnitPlacement |
| 9 | 356fd0 | 357170 | 3570b0 | 3571c0 | 0x58 | btlEplStepCameraModel |
| 10 | — | 357450 | — | 357470 | 0x6c | btlEplStepCameraFov |
| 11 | — | 357540 | — | 357550 | 0x28 | btlEplAdvanceCameraSetup |
| 12 | — | 357710 | — | 357730 | 0x30 | mdlEffectStartRumble |

## Draw buckets

Agi smoke at BED `0x4460` selects **bucket 2**, not a texture. Empty or unticked emitters can skip queueing. Battle draw (2081) precedes `effect_3d` (`0xc3d`) for layer 2. `mdlEffectDrawLayer` drains queues in `gEffectSkyBucketOrder` (VA `0x7cca30`), reading `gEffectSkySettings` at `0x69bb90 + 8 × bucket`. Word 0 (`atest1`) feeds ATEST, word 1 (`alpha1`) ALPHA. Object bucket 0 uses ATEST `0x70003` and toggles Z writes. Render states are saved; Sky resets to row 0.

| Order index | Bucket | First word | Second word |
|---|---|---|---|
| 0 | 0 | 0x717fb | 0x44 |
| 1 | 1 | 0x71801 | 0x44 |
| 2 | 4 | 0x71801 | 0x42 |
| 3 | 6 | 0x71801 | 0x6 |
| 4 | 2 | 0x71801 | 0x48 |
| 5 | 3 | 0x71801 | 0x42 |
| 6 | 5 | 0x71801 | 0x6 |
