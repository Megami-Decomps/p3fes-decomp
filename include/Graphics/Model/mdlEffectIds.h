#ifndef MDLEFFECTIDS_H
#define MDLEFFECTIDS_H

/* Ids of the model effect system (mdlEffect.c, mdlManager.c, mdlFile.c): the draw layers, the kinds and dispatch slots of gEffectRecordCallbacks, the battle EPL kinds, the
 * fade phases and the strip animation flags.
 *
 * Names and evidence: the w6-mdl enum proposals and their independent review (w6rev-mdl), docs/notes/recovery-inventory-64.md. Confidence is high unless a name says otherwise.
 * Where the two wave-6 effect lanes disagreed (the slot names), the choice and its reason are under MdlEffectPrimitiveSlot. Functions are cited by retail address where the tree
 * does not carry their final name yet. */

/* The effect draw layers: the row of the effect pools (MdlEffectPool::heads) the effects of the current layer go into, kwlnSetDrawLayer(layer) selects the row new effects are
 * queued in, mdlSetEffectLayer(mdl, layer) picks the layer a model's own effects use (Model::runtimeData.cueState.mode), and each layer has a task that draws it. The names of
 * the first eight are the retail task-name strings of mdlEffectInit ('effect_back' .. 'effect_fade'); the layer is the argument of mdlEffectDrawLayer in each task body. */
typedef enum MdlEffectLayer
{
    MDL_EFFECT_LAYER_BACK = 0,      /* 'effect_back' (priority 0x823): drawn first, behind the models */
    MDL_EFFECT_LAYER_ATTACH = 1,    /* 'effect_attach' (0x82f) */
    MDL_EFFECT_LAYER_3D = 2,        /* 'effect_3d' (0xc3d): no camera begin / end of its own; the default layer of a new model (mdlInit) */
    MDL_EFFECT_LAYER_FRONT = 3,     /* 'effect_front' (0x1056): the layer every field model puts its effects in (mdlSetEffectLayer(mdl, 3) in k_unit / k_sceneDraw / k_fldrc / k_command) */
    MDL_EFFECT_LAYER_CUSTOM = 4,    /* 'effect_custom' (0x105a): drawn only when the custom layer matrix was requested, with the camera frame swapped for it */
    MDL_EFFECT_LAYER_2D = 5,        /* 'effect_2d' (0x1492): the first layer that draws the blur filters (the blur queue functions clamp the layer to >= 5) */
    MDL_EFFECT_LAYER_BUSTUP = 6,    /* 'effect_bustup' (0x18b1) */
    MDL_EFFECT_LAYER_FADE = 7,      /* 'effect_fade' (0x1cd4): the last one */
    MDL_EFFECT_LAYER_IMMEDIATE = 8  /* Provisional name: no task draws layer 8: "immediate" is read from mdlDraw's flush right after the model draw. no task: mdlDraw flushes it right after drawing a model whose effect layer is 8 (mdlEffectDrawImmediateLayer); btlUnit and fclMisc's model task pass 8 to mdlSetEffectLayer */
} MdlEffectLayer;

#define MDL_EFFECT_LAYER_COUNT  9 /* the heads[9] rows of MdlEffectPool (one per layer); mdlEffectInit clears all of them */
#define MDL_EFFECT_BUCKET_COUNT 7 /* the heads[][7] columns of MdlEffectPool: the bucket loops of mdlEffectDrawLayer / mdlEffectClearLayerPools walk the 7 sky render states gEffectSkySettings */

/* The `kind` of an effect record (MdlEffectRecord::type / MdlEffectRecordBlock::type): the row of gEffectRecordCallbacks (0x0069be20, 13 words per row, 32 rows) every
 * `gEffectRecordCallbacks[record->type]` dispatch indexes. Rows 3, 6, 8, 11, 14, 17 .. 20, 22, 24 and 25 hold the default callbacks (the Noop / CreateNull functions) like row 0.
 * The names follow the constructors' families; the numbering was read from the retail table by both w6-mdl and its reviewer. */
typedef enum MdlEffectPrimitiveKind
{
    MDL_EFFECT_KIND_NONE = 0,                /* the default callbacks */
    MDL_EFFECT_KIND_PARTICLE = 1,            /* constructor ParticleCreateFromSource, destroy ParticleFree, clone ParticleCreateFromParent */
    MDL_EFFECT_KIND_TRACK = 2,               /* Provisional name: named from the constructor family (TrackLoadRecord / TrackFreeInstance), no retail string. slot 0 is 0x332370 (the Track family: TrackLoadRecord / TrackFreeInstance) */
    MDL_EFFECT_KIND_BLUR_FILTER_COPIED = 4,  /* constructor effBlurFilterCopiedInstantiate; (both blur constructors memcpy the parameters, Copied passes the copy to the kind's create hook, Direct the source) */
    MDL_EFFECT_KIND_BLUR_FILTER_DIRECT = 5,  /* constructor effBlurFilterDirectInstantiate; draws through the secondary filter pool */
    MDL_EFFECT_KIND_SPRITE = 7,              /* constructor mdlEffectCreateInstance, EffSprite* setters */
    MDL_EFFECT_KIND_FLARE = 9,               /* Provisional name: "flare" is read from mdlEffectRenderFlares' lens-flare grid, no retail string. constructor mdlEffectCreateGridForObject, drawn by mdlEffectRenderFlares (the lens flare grid) */
    MDL_EFFECT_KIND_FLASH_QUAD = 10,         /* constructor 0x341fd0 (the FlashQuad family) */
    MDL_EFFECT_KIND_RING = 12,               /* RingInstanceDestroy / Stop / Advance / UpdateIfActive */
    MDL_EFFECT_KIND_THUNDER = 13,            /* ThunderInstanceDestroy / Stop / Advance */
    MDL_EFFECT_KIND_15 = 15,         /* Neutral name, the proposed MDL_EFFECT_KIND_TRACK_PAIR is low and not applied: it would be medium with a comparison of the slots in which row 15 differs from row 2. a second track row, constructor FUN_003325d0, shares most slots with kind 2; the difference is not read */
    MDL_EFFECT_KIND_WIND = 16,               /* constructor WindCreateKindEntry, WindInstanceDestroy / Stop / Advance, Wind* setters */
    MDL_EFFECT_KIND_SHAKE = 21,              /* constructor mdlEffectCreateShakeRecord (the screen shake) */
    MDL_EFFECT_KIND_SCREEN_SPRITE = 23,      /* constructor mdlEffectCreateScreenSprite, update mdlEffectUpdateScreenSprite */
    MDL_EFFECT_KIND_MODEL = 26,              /* constructor EffModelCreate, EffModelClone / Free */
    MDL_EFFECT_KIND_HELPER = 27,             /* constructor EffHelperCreate, EffHelperFree / Clone */
    MDL_EFFECT_KIND_OBJECT_PARTICLE = 28,    /* constructor ObjectParticleCreateFromSource, ObjectParticleDraw */
    MDL_EFFECT_KIND_DISTORT_PARTICLE = 29,   /* constructor DistortParticleCreateFromSource, DistortParticleDrawPass0 / 1 */
    MDL_EFFECT_KIND_LINE_NOVA = 30,          /* constructor 0x352800 (the LineNova family) */
    MDL_EFFECT_KIND_BATTLE = 31              /* constructor EffBattleCreate, EffBattleDestroy; the instance hooks are gated by gBtl (battle only): its own kinds are BtlEplKind */
} MdlEffectPrimitiveKind;

/* The columns of gEffectRecordCallbacks (MdlDispatch13): which hook of the kind's row a dispatcher calls. Both wave-6 effect lanes numbered the slots alike and named them
 * differently, so the vocabulary is chosen here from what the dispatchers (mdlEffectPrimitiveCreateRecord .. mdlEffectSetChildColor and the tree walkers around 0x325c10) and the rows' own functions do:
 *   0 / 5   CREATE builds the kind's payload from a spawn record (callbacks[0](record)), CLONE builds one from another payload (callbacks[5](source->payload)): the two names that
 *           say what the dispatcher does with the result (w6-eff's CREATE_FROM_SCRIPT / CREATE_FROM_RECORD name the argument instead);
 *   2 / 3   ADVANCE and UPDATE: the rows' own functions are exactly `advance(instance); age += 1` (ThunderInstanceAdvance, RingInstanceAdvance, LineNovaInstanceAdvance, the wind
 *           and blur rows) and `if (age > 0) update(instance)` (the *UpdateIfActive functions); the tree walkers' Commit / Flush names (mdlEffectCommitChild / FlushChild) are the
 *           dispatchers' own spelling of the same two calls and keep their names;
 *   7       RESET, not STOP (both lanes' proposal, wrong): the row functions (ThunderInstanceStop, RingInstanceStop, LineNovaInstanceStop) run the kind's setup hook and set
 *           age = 0, the blur rows zero the counter, the particle rows restart the emitter ticks: the instance is re-armed, nothing stops. The public start API reaches it
 *           (the tree walkers call it from the effect start and on every animation loop restart);
 *   8 / 9   SET_POSITION / SET_ORIENTATION: the walker passes the child's world offset vector to callbacks[8] and the child's orientation quaternion to callbacks[9]
 *           (w6rev-eff checked both). w6-eff's FirstQuad / SecondQuad name the destination layout (dst[0] / dst[1] of an instance whose first two vectors are position and
 *           rotation) and stay as the names of the kind-specific store functions (ThunderSetFirstQuad, RingSetSecondQuad, ...): a function says where it stores, the slot says what
 *           the dispatcher hands over;
 *   10 .. 12 the three named fields of MdlDispatch13 (setScalarScale, setVectorScale, setColor).
 * Slot 1 (ADVANCE_AND_UPDATE, the combined 2 + 3: WindInstanceAdvanceAndUpdate, the blur rows' AdvanceAndSync, EffModelRollAndUpdate) is never dispatched by any C call site of the tree,
 * only through the table. Slot 6 (COPY_REFERENCES) is table only as well (the sprite row's mdlEffectCopyReferences, the particle row's ParticleCopyModeFromSource). */
typedef enum MdlEffectPrimitiveSlot
{
    MDL_EFFECT_SLOT_CREATE = 0,
    MDL_EFFECT_SLOT_ADVANCE_AND_UPDATE = 1, /* Provisional name: slot 1 is never dispatched from C: "advance and update" rests on the rows' function names (AdvanceAndUpdate / AdvanceAndSync / RollAndUpdate). not dispatched from C */
    MDL_EFFECT_SLOT_ADVANCE = 2,
    MDL_EFFECT_SLOT_UPDATE = 3,
    MDL_EFFECT_SLOT_DESTROY = 4,
    MDL_EFFECT_SLOT_CLONE = 5,
    MDL_EFFECT_SLOT_COPY_REFERENCES = 6,    /* Provisional name: slot 6 is never dispatched from C: "copy references" rests on two rows' functions (the sprite and particle rows). not dispatched from C */
    MDL_EFFECT_SLOT_RESET = 7,
    MDL_EFFECT_SLOT_SET_POSITION = 8,
    MDL_EFFECT_SLOT_SET_ORIENTATION = 9,
    MDL_EFFECT_SLOT_SET_SCALE = 10,         /* MdlDispatch13::setScalarScale */
    MDL_EFFECT_SLOT_SET_VECTOR_SCALE = 11,  /* Provisional name: filled for the wind, flash and ring rows only; "vector scale" is the field name setVectorScale. MdlDispatch13::setVectorScale; filled for the wind, flash and ring rows only */
    MDL_EFFECT_SLOT_SET_COLOR = 12          /* MdlDispatch13::setColor */
} MdlEffectPrimitiveSlot;

/* The rows of gEffKindBlockKinds (0x0069ccf0, 13 rows): the `kind & 0xffff` EffBattleCreate / EffBattleAllocWork index with, the MdlEffectSpawnSource::kind of a MDL_EFFECT_KIND_BATTLE
 * record. Names follow the step functions of the rows. The three names the proposal gave rows 8 .. 10 (SCALE_EFFECT, MODEL_CURVE, OVERLAY_SCALE) copied P4 module prefixes that the
 * P3 bodies contradict (w6rev-mdl P1): row 8 places units, row 9 is the EPL camera effect, row 10 writes the camera's field of view. */
typedef enum BtlEplKind
{
    BTL_EPL_KIND_NONE = 0,                      /* row 0 is all zeros */
    BTL_EPL_KIND_UNIT_LIGHT_FADE = 1,           /* step btlEplStepUnitFadeInOut (0x30 bytes of work): fades the selected units' light colour and re-aims their shadow light */
    /* Battle character lights, not field lights. The 0x10-byte parameters hold total, fade-in, fade-out and two
     * packed colours. Fade ambient and directional colours in btlMainGetCharLightSet, blending back toward
     * btlMainGetCharLightSetBackup on fade-out. */
    BTL_EPL_KIND_COLOR_PAIR_FADE = 2,           /* step btlEplStepColorPairFade */
    BTL_EPL_KIND_UNIT_RGBA_FADE = 3,            /* step btlEplStepUnitRgbaFade: fades the selected units' RGBA */
    BTL_EPL_KIND_COLOR_VALUE_TARGET_FADE = 4,   /* step btlEplStepColorValueTargetFade */
    BTL_EPL_KIND_COLOR_FADE = 5,                /* step btlEplStepColorFade: fades the scene field tint */
    BTL_EPL_KIND_LIGHT_FADE = 6,                /* step btlEplStepLightFadeInOut */
    BTL_EPL_KIND_UNIT_MOTION = 7,               /* Provisional name: a row with only a step (0x3569e0); "motion" is read from that body. only a step, 0x3569e0: plays a motion on the selected, living units */
    BTL_EPL_KIND_UNIT_PLACEMENT = 8,            /* step 0x356c70: poses the effect model, takes its helper 0 matrix and puts every selected living unit there (params type BtlEplUnitPlacement) */
    BTL_EPL_KIND_CAMERA_MODEL = 9,              /* step 0x3571c0: poses the effect model and reads two of its helper matrices (joint, joint + 1) as camera position and look-at (BtlEplCameraModel / BtlEplCameraParameters) */
    BTL_EPL_KIND_CAMERA_FOV = 10,               /* reset 0x357450, step 0x357470: write BtlCamera::fovRad (default 40 degrees, interpolated in degrees) */
    BTL_EPL_KIND_DARK_EFFECT = 11,              /* Provisional name: "dark" is the tree's type name MdlEffectDarkEffect; the step is the first-frame camera set-up by style, which does not show a darkening. step 0x357550: first-frame camera set-up by style and re-placing the living units (MdlEffectDarkEffect) */
    BTL_EPL_KIND_RUMBLE = 12                    /* release 0x357710 (H_Pad_StopRumble), step mdlEffectStartRumble */
} BtlEplKind;

/* The local `mode` of the six btlEplStep*Fade steps: where in the effect's total frame count the step is. */
typedef enum BtlEplFadePhase
{
    BTL_EPL_FADE_HOLD = 0, /* while total == 0 or between the fade-in and fade-out windows: the colour is applied once at count 0 and then left alone */
    BTL_EPL_FADE_IN = 1,   /* count <= fadeIn: scale = count / fadeIn, the saved colour is blended toward the effect colour */
    BTL_EPL_FADE_OUT = 2   /* count >= total - fadeOut: scale = (total - count) / fadeOut, the colour is blended back; the saved colour is taken at count == total - fadeOut */
} BtlEplFadePhase;

/* MdlEffectFrameAnim::flags (TlpSelectFrame). The 'Tlp' vocabulary is P4's effTLP.c module (its retail assert literal 'effTLP.c' is in the P4 executable, where TlpCreate and its three siblings use it, same series order as the P3 functions); the P3 body lacks the TLP0 magic check, so the flag names stay close to what TlpSelectFrame does. */
#define TLP_FLAG_LOOP        0x1 /* the frame time wraps (frame % total), else it clamps to the last frame */
#define TLP_FLAG_DOUBLE_SIZE 0x4 /* Provisional name: the P4 "Tlp" prefix cannot be checked in P3 (no TLP0 magic test); the effect (scale 2.0 instead of 1.0) is read. result->scale = 2.0f, else 1.0f */

/* gEffectTextures holds 22 textures loaded by mdlEffectInit.
 * The filename is effect/be_%04d.tmx with the slot index plus one. */
#define MDL_EFFECT_TEX_BE_0019 18
#define MDL_EFFECT_TEX_BE_0020 19
#define MDL_EFFECT_TEX_WIND_DEFAULT 0x14 /* Provisional name: texture 0x14 is the fallback of three wind creators: "wind" and "default" rest on those callers. the strip texture the funnel / falling funnel / spiral wind creators use when the source supplies none */
#define MDL_EFFECT_TEX_DISTORT      0x15 /* Provisional name: one reader (DistortParticleProjectRecords): "distort" is that function's family. the distortion quad texture of DistortParticleProjectRecords */

/* The row index of the kind tables of three effect families: the `kind` of their instances (MdlEffectVectorInstance::kind, EffThunderInstance::kind) indexes gEffFlashQuadKinds (0x69c850),
 * gEffThunderKinds (0x69c5d0) and gEffRingKinds (0x69c650). All carry a `Provisional name` tag: the stem of each name is the state type of the row's own create function (FlashRotatingState ..
 * FlashCenteredStripState, the ThunderBolt* / ThunderOrbitBolt* / ThunderPaired* and Ring* function families). The tree has no literal use of these kinds yet. */
typedef enum FlashQuadKind
{
    FLASH_KIND_ROTATING = 1, /* Provisional name: named from the state type of the row's create function (FlashRotatingState); no code names the kind. */
    FLASH_KIND_RADIAL = 2, /* Provisional name: named from the row's create function state type; no code names the kind. */
    FLASH_KIND_EVOLVING_RADIAL = 3, /* Provisional name: named from the row's create function state type; no code names the kind. */
    FLASH_KIND_DIRECTIONAL = 4,    /* Provisional name: named from the row's create function state type; no code names the kind. kind 5's advance keeps its existing name FlashTexturedEmitDirectionalQuads: that function belongs to the textured kind */
    FLASH_KIND_TEXTURED = 5, /* Provisional name: named from the row's create function state type; no code names the kind. */
    FLASH_KIND_CENTERED_STRIP = 6, /* Provisional name: named from the row's create function state type (FlashCenteredStripState); no code names the kind. */
    FLASH_KIND_BOX = 7, /* Provisional name: named from the row's create function state type; no code names the kind. */
    FLASH_KIND_AGED_BOX = 8, /* Provisional name: named from the row's create function state type; no code names the kind. */
    FLASH_KIND_TEXTURED_STRIP = 9 /* Provisional name: named from the row's create function state type; no code names the kind. */
} FlashQuadKind;

typedef enum ThunderKind /* rows 0 and 2 are empty */
{
    THUNDER_KIND_BOLT = 1, /* Provisional name: named from the ThunderBolt* function family of the row; no code names the kind. */
    THUNDER_KIND_ORBIT_BOLT = 3, /* Provisional name: named from the ThunderOrbitBolt* function family of the row; no code names the kind. */
    THUNDER_KIND_PAIRED = 4 /* Provisional name: named from the ThunderPaired* function family of the row; no code names the kind. */
} ThunderKind;

typedef enum RingKind
{
    RING_KIND_CIRCLE = 1,        /* Provisional name: named from RingRebuildCircle / RingWriteLineColour of the row; no code names the kind. RingRebuildCircle / RingWriteLineColour */
    RING_KIND_LINE = 2,          /* Provisional name: named from RingUpdateLineSegment of the row; no code names the kind. RingUpdateLineSegment */
    RING_KIND_SCALED_CIRCLE = 3  /* Provisional name: named from RingRebuildCircleScaled of the row; no code names the kind. RingRebuildCircleScaled */
} RingKind;

/* Capacity caps the particle creators enforce. */
#define MDL_EFFECT_PARTICLE_MAX        300 /* ParticleCreateFromSource / ParticleCreateFromParent cap the record count (P4: 'capped at 300') */
#define MDL_EFFECT_OBJECT_PARTICLE_MAX 100 /* ObjectParticleCreateFromSource / DistortParticleCreateFromSource cap their record tables (P4 comments) */

/* WaveSpawnEmitter: transform on draw rather than on spawn. */
#define EFF_EMITTER_LOCAL_SPACE 0x1

/* Strip and grid geometry: prelit vertices, optionally with texture coordinates. */
#define EFF_GEOMETRY_FORMAT_BASE_PRELIT     0x48
#define EFF_GEOMETRY_FORMAT_TEXTURED_PRELIT 0x4c

/* RpGeometry.lockedSinceLastInst: the mesh index data changed. */
#define EFF_GEOMETRY_LOCK_MESH 0x1

/* RpGeometryLock components. */
#define MDL_EFFECT_LOCK_VERTICES 2
#define MDL_EFFECT_LOCK_PRELIGHT 8

/* PTank access, data streams and instance update bits are separate words. */
#define EFF_PTANK_LOCK_WRITE 0x40000000

#define EFF_PTANK_DATA_COLOR    0x2
#define EFF_PTANK_DATA_SIZE     0x4
#define EFF_PTANK_DATA_ROTATION 0x20
#define EFF_PTANK_DATA_UV_PAIR  0x80

#define EFF_PTANK_UPDATE_CONSTANT_UV 0x80000
#define EFF_PTANK_UPDATE_ACTIVE_COUNT 0x800000 // Provisional name: The PTank callback may refresh more than the active count.
#define EFF_PTANK_UPDATE_BLEND 0x10000000 // Provisional name: Which blend fields the callback refreshes is unknown.
#define EFF_PTANK_UPDATE_CONSTANT_COLOR 0x40000 // Provisional name: The color association is inferred from adjacent writes.
#define EFF_PTANK_UPDATE_CONSTANT_SIZE 0x4000 // Provisional name: The size association is inferred from adjacent writes.

/* Track interpretation of MdlEffectEmitter.flags (apply the path transform on draw). */
#define EFF_TRACK_APPLY_PATH_TRANSFORM 0x1

typedef enum MdlCameraTexturePhase
{
    MDL_CAMERA_TEXTURE_CAPTURE = 2,
    MDL_CAMERA_TEXTURE_FADE = 3,
    MDL_CAMERA_TEXTURE_RELEASE = 4
} MdlCameraTexturePhase;

/* The resource bound to a particle or track. Child trees have their own roots and nodes. */
typedef enum MdlEffectBinding
{
    MDL_EFFECT_BIND_TRACK = 2,
    MDL_EFFECT_BIND_CLUMP = 3,
    MDL_EFFECT_BIND_TEXTURE_ID = 4,
    MDL_EFFECT_BIND_CHILD_RECORDS = 5,
    MDL_EFFECT_BIND_CHILD_TREES = 6,
    MDL_EFFECT_BIND_TLP = 7
} MdlEffectBinding;

/* Effect state. The aim masks test for any of the selected bits. */
#define MDL_EFFECT_FIX_ORIGIN_Y          0x4
#define MDL_EFFECT_AIM_OFFSET_HORIZONTAL 0x10
#define MDL_EFFECT_AIM_OFFSET_MASK       0x18
#define MDL_EFFECT_AIM_ZERO_PITCH        0x40
#define MDL_EFFECT_AIM_ORIENTATION_MASK  0x60
#define MDL_EFFECT_SCALE_OFFSET          0x80
#define MDL_EFFECT_VECTOR_SCALE          0x100
#define MDL_EFFECT_TRANSFORMS_COMMITTED  0x80000000U

/* GS CLAMP_1: region clamp U to 0..639 and V to 0..447. */
#define MDL_GS_CLAMP_1_SCREEN_640X448 0x6fc009fc00a

/* Sequential track controls. The output mode is a selector, not a blend operation. */
#define MDL_TRACK_HAS_FRAME_VALUES      0x1
#define MDL_TRACK_SELECT_OUTPUT_MODE_2  0x2
#define MDL_TRACK_SELECT_OUTPUT_MODE_3 0x4 // Provisional name: No scanned track used this bit and the mode reader is unidentified.
#define MDL_TRACK_CLAMP_AND_STOP_AT_END 0x10

#define MDL_TRACK_GROUP 0x10000000

typedef enum MdlEffectNodeFlag
{
    MDL_EFFECT_NODE_INHERIT_SCALE       = 0x1,
    MDL_EFFECT_NODE_SKIP_FRAME_DISPATCH = 0x2
} MdlEffectNodeFlag;

/* Either flag selects two adjacent tracks outside group mode. */
#define MDL_TRACK_PAIR_MASK 0xc0

#endif
