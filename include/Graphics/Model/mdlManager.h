#ifndef MDLMANAGER_H
#define MDLMANAGER_H

#include "Utils.h"
#include "rw/rtquat.h"
#include "Graphics/Model/mdlCueTypes.h"

/* Field object file IDs (FOBJ000 through FOBJ002). */
#define FLD_MDL_FOBJ002 0xfffd
#define FLD_MDL_FOBJ001 0xfffe
#define FLD_MDL_FOBJ000 0xffff

typedef struct RwFrame RwFrame;
typedef struct RpClump RpClump;
typedef struct RpHAnimHierarchy RpHAnimHierarchy;
typedef struct RtAnimInterpolator RtAnimInterpolator;
typedef struct RtAnimAnimation RtAnimAnimation;

typedef struct HCdvd HCdvd;

#define MDL_READASYNC 0x00
#define MDL_READSYNC  0x01

/* Model::flags. Names and evidence of the additions: the w6-mdl enum proposals and their review (docs/notes/recovery-inventory-64.md); the low rows (one code path each) keep neutral `UNK` names: the proposed names are in their comments. */
#define MDL_FLAG_FULLSHADOW  (1 << 0)  // 0x01
#define MDL_FLAG_NODRAW      (1 << 1)  // 0x02.   Don't draw the model
#define MDL_FLAG_ATTACHED    (1 << 2)  // 0x04.   Set on every attached weapon model by the attached-weapon creators; mdlDraw skips the model's own mdlUpdate because the owner's mdlUpdate updates the weapons recursively
#define MDL_FLAG_ZTEST       (1 << 3)  // 0x08.   Depth testing
#define MDL_FLAG_ZWRITE      (1 << 4)  // 0x10
#define MDL_FLAG_SPECIAL_TRANS (1 << 5) // 0x20.  mdlSetSpecialTransparency / mdlClearSpecialTransparency (retail string 'tokushu trans on' in mt_sceneFunc.c): mdlDraw takes the mdlDrawSpecialTransparent path while it is set and the alpha is not 255; attached weapons mirror it. Was MDL_FLAG_UNK20
#define MDL_FLAG_CULLFRONT   (1 << 6)  // 0x40.   Use 'rwCULLMODEFRONT', otherwise 'rwCULLMODEBACK'
#define MDL_FLAG_KEEP_EFFECT_COLOR (1 << 7) // Provisional name: the bit is one branch in mdlDraw (colour not pushed into the effect lists): "keep" may be the inverse of the retail intent. 0x80. mdlDraw does not push the model colour into the effect lists / slot resources and does not multiply the cue tint in while it is set
#define MDL_FLAG_FOG         (1 << 8)  // 0x100.  Enable fog for the model
#define MDL_FLAG_UNK200 (1 << 9) // Neutral name, the proposed MDL_FLAG_ALPHA_TEST_BLEND is low and not applied: it would be medium with a second reader or the btlUnit setters mapped to a drawing mode (mdlDrawSpecialTransparent is the only reader). 0x200. mdlDrawSpecialTransparent, with 0x400 clear, picks the alpha-blended test (ref 79 / 8 by alpha > 200) instead of the opaque one; this bit also selects the direct visible-atomics path
#define MDL_FLAG_UNK400 (1 << 10) // Neutral name, the proposed MDL_FLAG_ENVMAP_PREPARE is low and not applied: it would be medium with the btlUnit setters mapped to a drawing mode (mdlDrawSpecialTransparent is the only reader). 0x400. mdlDrawSpecialTransparent runs mdlClumpEnableEnvMapState when it is set
#define MDL_FLAG_SPECIAL_TRANS_VISIBLE_ATOMICS (1 << 11) // Special transparency renders only the visible atomics
#define MDL_FLAG_STREAMDONE  (1 << 12) // 0x1000
#define MDL_FLAG_STREAMUNK1  (1 << 13) // 0x2000
#define MDL_FLAG_STREAMSYNC  (1 << 14) // 0x4000. Synchronous stream read
#define MDL_FLAG_UNK8000 (1 << 15) // Neutral name, the proposed MDL_FLAG_WEAPON_CHILD is low and not applied: it would be medium with a second reader (the only one skips the weapons' track update loop). 0x8000. set with MDL_FLAG_ATTACHED on the weapons the attached-weapon creators make; mdlDraw tests it to skip the weapons' track update loop

/* MdlAnim::flags. */
#define MDLANIM_FLAG_LOOP (1 << 0) // 0x01
#define MDLANIM_FLAG_LAYERED (1 << 1) // Provisional name: "layered" is read from slots 1..3 blending their pose with the previous slot's. 0x02. slots 1 .. 3 are created with it (a hierarchy cloned from slot 0): mdlAnimSlotUpdate blends their pose with the previous slot's, mdlAnimSlotRelease destroys the hierarchy when it is set
#define MDLANIM_FLAG_FRAMESET (1 << 2) // 0x04. A caller set an explicit frame
#define MDLANIM_FLAG_SCALE_KEY (1 << 4) // 0x10. Set on all four slots by mdlApplyScaleChunk; mdlAnimSlotUpdate then uses the scale-key hierarchy update
#define MDLANIM_FLAG_NO_ATTACHMENT (1 << 5) // Provisional name: read once (mdlAnimSlotSet); no setter found. 0x20. mdlAnimSlotSet leaves the slot's pending attachment NULL instead of taking resources->secondary[id]
#define MDLANIM_FLAG_NO_CUE (1 << 6) // 0x40. mdlAnimSet starts the animation's sound cue only while it is clear

/* MdlLookAt::flags. The bits are read from one controller (mdlHierarchyUpdateWithLookAt); the low rows keep neutral `UNK` names. */
#define MDLLOOKAT_FLAG_XYZCS    (1 << 5)  // 0x20. Cutscenes
#define MDLLOOKAT_FLAG_XYZ      (1 << 6)  // 0x40
#define MDLLOOKAT_FLAG_XY       (1 << 7)  // 0x80
#define MDLLOOKAT_FLAG_NOTARGET (1 << 8)  // 0x100
#define MDLLOOKAT_FLAG_MODE_MASK (MDLLOOKAT_FLAG_XYZCS | MDLLOOKAT_FLAG_XYZ | MDLLOOKAT_FLAG_XY | MDLLOOKAT_FLAG_NOTARGET) // Provisional name: derived by this lane: the four named bits XYZCS | XYZ | XY | NOTARGET tested and cleared as a group; "mode" is the proposal's word and NOTARGET is not obviously a mode. 0x1e0. The four mode bits together: the controller tests them as a group and clears them when the look-at ends
#define MDLLOOKAT_FLAG_SNAP     (1 << 9)  // Provisional name: one controller reads and clears it; the setter mdlLookAtRequestSnap supports "snap" but the retail intent is not shown. 0x200. the controller copies the animated pose rotation straight into lookAt->rot, clears the bit and, with NOTARGET set, clears the mode bits. Was MDLLOOKAT_FLAG_UNK200
#define MDLLOOKAT_FLAG_UNK400  (1 << 10) // Neutral name, the proposed MDLLOOKAT_FLAG_STARTED is low and not applied: it would be medium with a setter other than the first run without a parent matrix. 0x400. set together with SNAP the first time the controller runs without a parent matrix; cleared when the look-at ends
#define MDLLOOKAT_FLAG_UNK800 (1 << 11) // Neutral name, the proposed MDLLOOKAT_FLAG_HOLDING_LIMIT is low and not applied: it would be medium with a second reader of the held-at-limit state. 0x800. set while the target is outside the angle limits and the rotation is held at targetRot (MDLLOOKAT_FLAG_UNK1000 enables holding)
#define MDLLOOKAT_FLAG_UNK1000 (1 << 12) // Neutral name, the proposed MDLLOOKAT_FLAG_HOLD_AT_LIMIT is low and not applied: it would be medium with a setter outside k_event.c (npc look-at) that shows the holding behaviour is the intent. 0x1000. with the target out of range the controller keeps the last in-range rotation instead of clamping. Was MDLLOOKAT_FLAG_UNK1000
#define MDLLOOKAT_FLAG_LIMIT_ROTATION (1 << 13) // Apply the rotation limit when requested
#define MDLLOOKAT_FLAG_POSE_BUILT_WITH_LOOKAT (1 << 14) // Provisional name: the name describes the data flow (set / cleared by mdlAnimSlotUpdate, read by mdlDrawPlanarShadow), not a retail word. 0x4000. mdlAnimSlotUpdate sets it when the pose was built by the look-at variant and clears it otherwise; mdlDrawPlanarShadow reads it to build the shadow pose the same way

typedef enum MdlShadowFlag
{
    MDL_SHADOW_FLAG_SKIP_FADE_IN_SETUP = 0x10, // Provisional name: Unclear whether 0x10 preserves just direction or the whole shadow state.
} MdlShadowFlag;

/* Model::shadowFlags (mdlDrawPlanarShadow). Battle fade setup also tests bit 0x10. */
#define MDL_SHADOW_FLAG_DIRECTIONAL_LIGHT (1 << 0) // Provisional name: "directional" is read from the light frame mdlDrawPlanarShadow picks (one function). 0x01. with it (and 0x20 clear) the light frame is the directional light, else the ambient light frame
#define MDL_SHADOW_FLAG_SMOOTH_LIGHT      (1 << 1) // Provisional name: "smooth" is the slerp with shadowLightBlend vs snapping (one function). 0x02. the shadow light rotation follows the light with shadowLightBlend / shadowLightMaxAngle instead of snapping to it
#define MDL_SHADOW_FLAG_STRAIGHT_DOWN     (1 << 2) // Provisional name: the fixed quaternion (0.707, 0, 0, 0.707) is read as "light straight down"; the axis convention is not checked. 0x04. with 0x02 the target light rotation is the fixed quaternion (0.707, 0, 0, 0.707): light straight down
#define MDL_SHADOW_FLAG_COLOR_SCALE       (1 << 3) // Provisional name: "colour scale" is the word of the callee mdlClumpApplyMatColorScale that receives the bit. 0x08. the colour-scale flag passed to mdlClumpApplyMatColorScale for the shadow draw
#define MDL_SHADOW_FLAG_UNK20     (1 << 5) // Neutral name, the proposed MDL_SHADOW_FLAG_AMBIENT_FRAME is low and not applied: it would be medium with why btlVoice sets it together with 0x80 (the pair's purpose). 0x20. forces the ambient light frame instead of the directional one; btlVoice sets it together with 0x80
#define MDL_SHADOW_FLAG_UNK80  (1 << 7) // Neutral name, the proposed MDL_SHADOW_FLAG_FORCE_ALPHA_TEST is low and not applied: it would be medium with why btlVoice sets it together with 0x20 (the pair's purpose). 0x80. mdlDrawPlanarShadow skips the alpha-test variant chosen by the clump state's list 2 / 5

typedef enum
{
    MODEL_TYPE_BTLCHAR = 1, // BC*.RMD    - "MODEL/PACK/"    (in .pac)
    MODEL_TYPE_ENEMY,       // EM*.RMD    - "MODEL/PACK/"    (in .pac)
    MODEL_TYPE_PERSONA,     // PS*.RMD    - "MODEL/PERSONA/"
    MODEL_TYPE_FLD,         // Every field models
    MODEL_TYPE_NPC,         // N*.RMD     - "MODEL/NPC/"
    MODEL_TYPE_EFFECT = 6,  // The effect's private model: mdlEffectCreateUniqueModel searches mdlSearch(6, id) for a free id and creates it with mdlCreateFromRmdMemory(6, id, ...)
    MODEL_TYPE_WEAPON = 7,  // WP*.RMD    - "MODEL/WEAPON/"
    MODEL_TYPE_ENEMYSYMBOL, // ES*.RMD    - "MODEL/SYMBOL/"
    MODEL_TYPE_FLDCHAR,     // FC_*_*.RMD - "MODEL/FIELD/"
    MODEL_TYPE_WEAPONH,     // WP*_H.RMD  - "MODEL/WEAPON/"
    MODEL_TYPE_PERSONAFCL,  // FP*.RMD    - "MODEL/FACILITYP/"

    MODEL_TYPE_MAX = 12
} ModelType;

#define MDL_ANIM_SLOT_COUNT     4 // Model::animSlots[4]: the loop bound of mdlInit, mdlUpdate, mdlCopy and mdlDraw
#define MDL_ATTACHED_WPN_COUNT  5 // Model::attachedWpns[5]: the loop bound of mdlUpdate, mdlDraw, mdlAnimSet, mdlDrawPlanarShadow, mdlSetEffectLayer and mdlSetAttachedWpnParentMatrix

/* The attached weapon slot (the index of Model::attachedWpns) the weapon attachers fill: a battle character carries its right / left hand weapons in slots 0 / 1 (mdlFileAttachBtlCharWeapons),
 * the field party and event models carry them in slots 3 / 4 (mdlFileAttachPcNpcWeapons). Slot 2 has no proposal. */
typedef enum MdlWpnSlot
{
    MDL_WPN_SLOT_BTL_RIGHT = 0,
    MDL_WPN_SLOT_BTL_LEFT = 1,
    MDL_WPN_SLOT_FLD_RIGHT = 3,
    MDL_WPN_SLOT_FLD_LEFT = 4
} MdlWpnSlot;

/* The helper id (the key of mdlGetHelperMatrix / MdlAttachedWpn::helperId) of the weapon attach points: the 'per3HelperId' user data of the model's frames provides the helper table. */
typedef enum MdlHelperId
{
    MDL_HELPER_RIGHT_HAND = 500, /* the right hand weapon's attach point of the owner (slot 3 / slot 0) */
    MDL_HELPER_LEFT_HAND = 501   /* the left hand weapon's attach point (slot 4 / slot 1) */
} MdlHelperId;

/* The chunk ids of an RMD stream: the case labels of mdlStreamParseChunks (and, for the four material animation channels, of mdlMatAnimReadChunk's switch). 0x10 .. 0x2b are
 * RenderWare stream ids, the 0xf0f000xx ids are the game's own. The same RenderWare ids also serve the field pack reader (FldRc_QueuePackChunks:
 * the chunk types of a field pack member: world 0x0b, spline 0x0c, clump 0x10, texture dictionaries 0x16 / 0x23). */
typedef enum MdlRmdChunk
{
    MDL_RMD_CHUNK_WORLD = 0x0b,                   /* a RenderWare world (rwID_WORLD): the field pack's world member, read through the async request HSFD_ASYNC_WORLD */
    MDL_RMD_CHUNK_SPLINE = 0x0c,                  /* a RenderWare spline (rwID_SPLINE): RpSplineStreamRead */
    MDL_RMD_CHUNK_CLUMP = 0x10,                   /* RpClumpStreamRead */
    MDL_RMD_CHUNK_TEXTURE_DICTIONARY = 0x16,      /* RwTexDictionaryStreamRead / the async texture request (rwID_TEXDICTIONARY) */
    MDL_RMD_CHUNK_ANIMATION = 0x1b,               /* a hierarchical animation clip -> anim table entry (RtAnimAnimationStreamRead) */
    MDL_RMD_CHUNK_PI_TEXTURE_DICTIONARY = 0x23,   /* Provisional name: "PI" (platform independent) is read from the vendor callee RtPITexDictionaryStreamRead. RtPITexDictionaryStreamRead (platform-independent texture dictionary) */
    MDL_RMD_CHUNK_UV_ANIM_DICTIONARY = 0x2b,      /* the 'UVAnim' dictionary (the descriptor DAT_0077e4e0 holds that string and 0x2b) */
    MDL_RMD_CHUNK_EMPTY_CLIP = 0xf0f00001,        /* installs the gMdlPlaceholderAnimClip placeholder clip in the current entry */
    MDL_RMD_CHUNK_NEXT_SLOT = 0xf0f00002,         /* stream->layer++, index = 0 */
    MDL_RMD_CHUNK_CLONE_CLIP = 0xf0f00003,        /* the entry copies clip / material track / UV track / effect list of the entry named by a u16 */
    MDL_RMD_CHUNK_NEXT_ENTRY = 0xf0f00004,        /* stream->index++ */
    MDL_RMD_CHUNK_CLIP_ENTRY = 0xf0f00005,        /* a raw MdlAnimEntry record read into the table */
    MDL_RMD_CHUNK_MATRIX_TABLE = 0xf0f00006,      /* Provisional name: "matrix table" is read from one use (mdlGetHelperMatrix); runtimeData.refCountedData holds the matrix, helper id and frame id for each entry */
    MDL_RMD_CHUNK_SCALE = 0xf0f00070,             /* MdlScaleChunk (0x2b8 bytes) applied by mdlApplyScaleChunk */
    MDL_RMD_CHUNK_MATANIM_CHANNEL0 = 0xf0f00080,  /* Provisional name: "channel" is the proposal's word for the four material colour track variants of mdlMatAnimReadChunk; what distinguishes them is not read. material colour track channel 0 (mdlMatAnimReadChunk's switch) */
    MDL_RMD_CHUNK_MATANIM_CHANNEL1 = 0xf0f00081,  /* Provisional name: see CHANNEL0. channel 1 */
    MDL_RMD_CHUNK_MATANIM_CHANNEL2 = 0xf0f00082,  /* Provisional name: see CHANNEL0. channel 2 */
    MDL_RMD_CHUNK_MATANIM_CHANNEL3 = 0xf0f00083,  /* Provisional name: see CHANNEL0 (this channel has no apply function in the dispatch table). channel 3 */
    MDL_RMD_CHUNK_EFFECT_DATA = 0xf0f000e0,       /* the effect (EPL) data block for a matrix index range, added to an effect list (mdlEffectListAddData / AddSharedNode) */
    MDL_RMD_CHUNK_ATTACHMENT_DATA = 0xf0f000e1,   /* the attachment (AfPack) data: mdlCreateSharedWrapper in the slot's secondary[index] */
    MDL_RMD_CHUNK_CAPACITY = 0xf0f000f0           /* the u16 clip count of the current slot (stream->capacities[layer]) */
} MdlRmdChunk;

typedef struct Model Model;

// 80 bytes
typedef struct MdlAnimEntry
{
    RwMatrix identityMat;    // 0x00
    RtAnimAnimation* rtAnim; // 0x40
    u32 flags;                // 0x44. Bit 0 marks a borrowed animation
    u8 unkData[8];
} MdlAnimEntry;

// 16 bytes
typedef struct MdlAnimEntryTable
{
    MdlAnimEntry* entries; // 0x00
    u16 count;             // 0x04
    u16 refCount;          // 0x06. Reference count: mdlCreateAnimEntryTable sets 1, mdlCopy adds one, mdlAnimSlotRelease / mdlReleaseAnimEntryTable subtract one and release the table at 0
    u8 unkData[0x08];
} MdlAnimEntryTable;

typedef struct MdlAnimResourceSet MdlAnimResourceSet;

// 76 bytes
typedef struct MdlAnim
{
    u16 flags;                      // 0x00
    u8 isAnimEnd;                   // 0x02
    s16 id;                         // 0x04
    f32 speed;                      // 0x08. How fast the animation is playing
    f32 currTime;                   // 0x0c
    s16 oldId;                      // 0x10
    f32 oldTime;                    // 0x14
    u16 blendFrameCount;            // 0x18
    f32 blendFactor;                // 0x1c
    RpHAnimHierarchy* hierarchy;    // 0x20
    RtAnimInterpolator* oldInterp;  // 0x24. Old animation data
    RtAnimInterpolator* nextInterp; // 0x28. Animation data of the next animation to play
    MdlAnimEntryTable* table;       // 0x2c
    MdlAnimResourceSet* resources;  // 0x30. Per-animation cloned resources
    u32 keyframeIdx;                // 0x34. Unknown purpose
    RwV3d keyframeVec;              // 0x38. Unknown purpose. Used in a RtAnimKeyFrameApplyCallBack func
    f32 scaleChunkX;                     // 0x44 // Provisional name: three struct views (MdlAnim, MdlAnimKeyState, MdlHierarchyScaleState) alias the word under different names
    f32 scaleChunkY;                     // 0x48 // Provisional name: three struct views alias the word under different names
} MdlAnim;
// Variable-sized resource tables retained by an animation slot, plus its pending effect list
// and attachment (swapped in by mdlAnimResourceSetUpdate once the slot's delay has expired).
struct MdlAnimResourceSet
{
    u32 count;              // 0x00
    RwRGBA color;           // 0x04. Model colour pushed to the effect list and the attachment
    RwV3d scale;            // 0x08. Uniform scale pushed to the effect list
    void** primary;         // 0x14
    void* effects;          // 0x18. Active effect list
    void* pendingEffects;   // 0x1c
    void** secondary;       // 0x20
    void* attachment;       // 0x24. Active attachment
    void* pendingAttachment; // 0x28
    s32 attachmentDirty;    // 0x2c
    u16 delay;              // 0x30. Frames to wait before applying the above
};


// RpHAnimNodeInfo.nodeID of the hierarchy node the look-at controller drives (the head)
#define MDL_HANIM_NODE_ID_LOOKAT 0x1389

// 80 bytes
typedef struct MdlLookAt
{
    u16 flags;          // 0x00. See 'MDL_LOOKAT_FLAG_*'
    f32 blendRotFactor; // 0x04. ]0.0f;1.0f[ = smooth rot, 0.0f = no rot, 1.0f = instant rot
    f32 maxPitchAngle;  // 0x08. Max X rot angle (degrees)
    f32 maxYawAngle;    // 0x0c. Max Y rot angle (degrees)
    RtQuat rot;         // 0x10. Current rotation
    RtQuat targetRot;   // 0x20
    RwV3d targetScale;  // 0x30
    RwV3d targetPos;    // 0x3c
    void (*loopCallback)(s32 arg); // 0x48. Called by the slot's animation loop callback (mdlAnimSlotLoopCallback)
    s32 loopCallbackArg; // 0x4c
} MdlLookAt;

// 156 bytes. Maybe temp name
typedef struct MdlAnimSlot
{
    MdlAnim anim;      // 0x00
    MdlLookAt lookAt;  // 0x4c
} MdlAnimSlot;

// 12 bytes
typedef struct MdlAttachedWpn
{
    u8 flags;      // 0x00
    Model* wpnMdl; // 0x04
    s32 helperId;    // 0x08. Always 500, 501 (-1 is base init value)
} MdlAttachedWpn;

// 8 bytes
typedef struct MdlRmdFileMemory
{
    u8* memory;   // 0x00. Loaded .RMD file in memory
    u32 size;     // 0x04. Size of .RMD file in bytes
} MdlRmdFileMemory;

struct HSfdAsyncEntry;

// 16 bytes. A material animation chunk read from the model file, waiting for its clump to exist.
typedef struct MdlStreamMaterial
{
    u32 kind;                       // 0x00. Chunk tag
    u16 slot;                       // 0x04. Index of the track table entry that receives it
    RwStream* stream;               // 0x08. Memory stream over the chunk, closed once it is applied
    struct MdlStreamMaterial* next; // 0x0c
} MdlStreamMaterial;

// 80 bytes
typedef struct MdlStream
{
    RwStream* rws;                              // 0x00
    struct HSfdAsyncEntry* textureRequest;      // 0x04. Texture dictionary, its textures are registered in sceneList
    struct HSfdAsyncEntry* blendRequest;        // 0x08. Dictionary of the blend animations
    struct HSfdAsyncEntry** trackRequests;      // 0x0c. One request per animation index, capacities[0] of them
    struct HSfdAsyncEntry* clumpRequest;        // 0x10
    RwStream* clumpSource;                      // 0x14. Memory stream to hand to the loader as clumpRequest
    MdlStreamMaterial* materials;               // 0x18
    u16 layer;                                  // 0x1c. Animation slot the chunks currently fill
    u16 index;                                  // 0x1e. Entry of that slot
    u16 capacities[4];                          // 0x20. Animation count of each slot
    s16* cloneSlots[4];                         // 0x28. Per slot: animation index each entry copies, -1 for none
    MdlRmdFileMemory rmd; // 0x38
    struct KSceneListNode* sceneList; // 0x40. Resources registered during the stream read
    HCdvd* cdvd;          // 0x44
    u8 state;             // 0x48. Load state 0..5, see mdlStreamAdvance
    u32 isInPacFile;      // 0x4c
} MdlStream;
// 0x50 bytes. Each helper matrix is relative to the frame selected by frameId.
typedef struct MdlMatrixEntry
{
    RwMatrix matrix;  // 0x00
    s32 id;           // 0x40
    s32 frameId;      // 0x44
    u8 pad_0048[8];   // 0x48
} MdlMatrixEntry;

typedef char MdlMatrixEntrySize[sizeof(MdlMatrixEntry) == 0x50 ? 1 : -1];

// 8-byte trailer after the matrix array. Clones share it; the final release frees the array base.
typedef struct MdlRuntimeBlock
{
    u16 count;      // 0x00
    u16 references; // 0x02
    MdlMatrixEntry* memory; // 0x04
} MdlRuntimeBlock;

typedef char MdlRuntimeBlockSize[sizeof(MdlRuntimeBlock) == 8 ? 1 : -1];

// 48 bytes. Resources shared by model animation and attachment state.
typedef struct MdlRuntimeData
{
    MdlRuntimeBlock* refCountedData; // 0x00
    void* motionData;     // 0x04
    // The cue state occupies the whole 0x28 bytes; the boss voice scenes address its tint alpha and the
    // cue owner's flag halfword directly.
    struct
    {
        MdlCueOwner owner;  // 0x00
        u16 mode;           // 0x20. Set to 2 by mdlInit, read by the per-frame update
        RwRGBA tint;        // 0x22. Copy of Model.color taken at init
        u8 pad26[2];
    } cueState;
} MdlRuntimeData;


// 8 bytes. One keyed track of the track table; keys are sampled by mdlSampleTrack*.
typedef struct MdlTrackEntry
{
    void* track;  // 0x00
    u8 flags;     // 0x04. Bit 0 marks an entry borrowed from another animation index
    u8 pad05[3];
} MdlTrackEntry;

// Table of tracks shared (and reference counted at +0x06) between a model and its clones.
typedef struct MdlTrackTable
{
    MdlTrackEntry* entries; // 0x00
    u16 count;              // 0x04
    u16 references;         // 0x06
} MdlTrackTable;

// 8 bytes. Playback state of a track table: the table and the track currently driving the pose.
typedef struct MdlTrackPlayer
{
    MdlTrackTable* tracks; // 0x00
    void* current;         // 0x04
} MdlTrackPlayer;

// 16 bytes + entries. Blend track attached to the track animation, shared (reference counted) between a model and
// its clones; `sequence` is a container of interpolators.
typedef struct MdlBlendTrack
{
    MdlTrackEntry* entries; // 0x00. Laid out right after the header, one per animation
    void* dictionary;    // 0x04. UV animation dictionary on the 0x2b path
    u32 uvMaterials;        // 0x08 // Provisional name: MdlBlendTrack.sequence and MdlAnimResource.objects are one word under two names
    u16 count;           // 0x0c
    u16 references;      // 0x0e
} MdlBlendTrack;

// 36 bytes. Animation state driven by the track table, laid out like the head of MdlAnim.
typedef struct MdlTrackAnim
{
    u16 flags;         // 0x00
    u8 isAnimEnd;      // 0x02
    u8 pad03;
    s16 id;            // 0x04
    u8 pad06[2];
    f32 speed;         // 0x08
    f32 currTime;      // 0x0c
    f32 timeCopy;      // 0x10
    u8 pad14[4];
    MdlBlendTrack* blendTrack; // 0x18
    u16 unk_1c;        // 0x1c
    u8 unused001e;         // 0x1e. Set to 1 by mdlInit
    u8 pad1f;
    f32 unused0020;        // 0x20. Set to 1.0f by mdlInit
} MdlTrackAnim;

// 1072 bytes
struct Model
{
    RwMatrix mat;                   // 0x00
    RwMatrix identityMat;           // 0x40
    RwV3d scale;                    // 0x80
    u8 pad8c[4];
    RwMatrix attachMat;             // 0x90. Parent matrix pushed to attached weapon models
    RwRGBA color;                   // 0xd0
    u16 type;                       // 0xd4. See enum 'ModelType'
    u16 id;                         // 0xd6. Usually, ids are linear. For 'MODEL_TYPE_FLDCHAR', id is composite (see 'MDL_FLDCHAR_*' macros)
    u16 flags;                      // 0xd8. See 'MDL_FLAG_*'
    RpClump* clump;                 // 0xdc
    struct KClumpFreeState* clumpState; // 0xe0. Clump render state (K_Clump_CreateBuckets(clump), NULL when the clump has nothing to track; freed in mdlDestroy): mdlDrawPlanarShadow (planar shadow) and mdlDrawSpecialTransparent pick the alpha test from its material lists, k_sceneDraw tests it with K_Clump_HasBlendPassEntries / K_Clump_StateFlagIsSet
    u32 gsAlpha1Reg;                // 0xe4. ALPHA_1 GS register value to set
    u32 gsTest1Reg;                 // 0xe8. TEST_1 GS register value to set
    MdlAnimSlot animSlots[MDL_ANIM_SLOT_COUNT]; // 0xec
    union
    {
        void* unk_35c;              // 0x35c
        MdlTrackTable* trackTable;  // 0x35c
    };
    u32 trackCurrent;               // 0x360. The current track of trackTable (the MdlTrackPlayer pair {tracks, current} at 0x35c)
    MdlTrackAnim trackAnim;         // 0x364
    u8 shadowFlags;                 // 0x388. Shadow-light flags of mdlDrawPlanarShadow: 1 directional light frame, 2 turn toward the light frame, 4 fixed tilt instead of the frame's rotation, 0x20 overrides 1 / 2, 8 material colour scale, 0x80 no effect-list draw (mdlDraw)
    u8 pad389[3];                   // 0x389
    RtQuat shadowLightRotation;     // 0x38c. Rotation of the planar shadow's light direction: mdlDrawPlanarShadow turns it toward the light frame's rotation; the battle effect pass sets it from a matrix (RtQuatConvertFromMatrix)
    f32 shadowMinDirY;              // 0x39c. Lower bound of |light direction y| in mdlDrawPlanarShadow, eased toward shadowMinDirYTarget
    f32 shadowMinDirYTarget;        // 0x3a0. Value shadowMinDirY is eased toward
    f32 shadowMinDirYBlend;         // 0x3a4. Fraction of the remaining distance shadowMinDirY moves per frame
    u8 shadowAlpha;                 // 0x3a8. Current alpha of the planar black shadow (mdlDrawPlanarShadow steps it toward shadowAlphaTarget by shadowAlphaStep each frame and scales the shadow colour alpha by it / 255); mdlInit sets 0xa0
    u8 shadowAlphaTarget;           // 0x3a9. Alpha the shadow fades to (mdlInit 0xa0; the battle colour and fade packets in btlMain.c set 0, 0x50 or 0xa0)
    u8 shadowAlphaStep;             // 0x3aa. Alpha change per frame of the shadow fade, never stepping past the target (btlMainUpdateFadePacket sets alpha / totalFrames)
    u8 pad3ab;                      // 0x3ab
    f32 shadowLightBlend;           // 0x3ac. Per-frame slerp weight toward the light rotation (1.0 takes it at once); set by the battle code
    f32 shadowLightMaxAngle;        // 0x3b0. Largest turn per frame (radians) toward the light rotation
    MdlAttachedWpn attachedWpns[MDL_ATTACHED_WPN_COUNT]; // 0x3b4. Only for 'MODEL_TYPE_BTLCHAR'
    MdlRuntimeData runtimeData;      // 0x3f0
    Model* next;                    // 0x420
    Model* prev;                    // 0x424
    MdlStream* stream;              // 0x428
    u8 unkData4[0x04];
};

extern f32 gFrameDuration;

/* Placeholder clip an animation table entry holds when its animation is loaded but empty. */
extern RtAnimAnimation gMdlPlaceholderAnimClip;

/* Clip of animation `id` of `table`. The id is held wide and narrowed to s16 at every use: retail sign-extends it
 * (dsll32/dsra32 16) before each compare and subscript of these tests (mdlAnimSlotLoopCallback, mdlAnimSlotUpdate). */
#define MDL_ANIM_CLIP(table, id) ((table)->entries[(s16)(id)].rtAnim)

/* Animation `id` lies inside `table`. */
#define MDL_ANIM_IN_RANGE(table, id) ((s16)(id) < (table)->count && (s16)(id) >= 0)

/* Animation `id` of `table` exists and holds a real clip. */
#define MDL_ANIM_HAS_CLIP(table, id)                                                      \
    ((table) != NULL && (table)->count > (s16)(id) && MDL_ANIM_CLIP(table, id) != NULL && \
     MDL_ANIM_CLIP(table, id) != &gMdlPlaceholderAnimClip)

/* Animation `id` of `table` exists and holds the placeholder clip. */
#define MDL_ANIM_IS_PLACEHOLDER(table, id) \
    ((table) != NULL && (table)->count > (s16)(id) && MDL_ANIM_CLIP(table, id) == &gMdlPlaceholderAnimClip)

Model* mdlInit(u16 type, u16 id);
Model* mdlSearch(u16 type, u16 id, u16 flags);
Model* mdlCreateFromArchive(u16 type, u16 id, HCdvd* archive, u32 readMode);
Model* mdlCreateFromPath(u16 type, u16 id, const char* path, u32 readMode);
Model* mdlCreateFromRmdMemory(u16 type, u16 id, void* rmdMemory, u32 rmdSize, u32 readMode);
Model* mdlCreateAndResolvePath(u16 type, u16 id, u32 readMode);
u32 mdlStreamRead(Model* mdl);
u32 mdlFileAttachWeaponsForPcModel(Model* mdl);
void mdlCopy(const Model* src, Model* dst);
Model* mdlClone(const Model* mdl);
void mdlDestroy(Model* mdl);
void mdlUpdate(Model* mdl);
void mdlDraw(Model* mdl);
void mdlTransform(Model* mdl, RwMatrix* matrix, RwOpCombineType combineOp);
void mdlSetEffectLayer(Model* mdl, u16 layer);
u32 mdlAttachedWpnIsLoaded(Model* mdl, u16 wpnIdx);

u32 mdlBlendAnimInterpolators(RtAnimInterpolator* destination, RtAnimInterpolator* first,
                              RtAnimInterpolator* second, f32 blend);
u32 mdlAnimSet(Model* mdl, u16 slotIdx, s16 id, u16 blendFrameCount, u16 flags);
s16 mdlAnimGetId(Model* mdl, u16 slotIdx);
u32 mdlAnimSlotHasData(const Model* mdl, u16 slotIdx);
u32 mdlAnimHasEntry(Model* mdl, u16 slotIdx, s16 id);
void mdlAnimSetFrame(Model* mdl, u16 slotIdx, f32 frame);
f32 mdlAnimGetDurationInFrame(Model* mdl, u16 slotIdx);
f32 mdlAnimGetDurationInFrameById(Model* mdl, u16 slotIdx, s16 animId);
f32 mdlAnimGetCurrentFrame(Model* mdl, u16 slotIdx);
void mdlAnimSetSpeed(Model* mdl, u16 slotIdx, f32 speed);

void mdlTranslate(Model* mdl, const RwV3d* translation, RwOpCombineType combineOp);
void mdlRotate(Model* mdl, const RwV3d* axis, f32 angle, RwOpCombineType combineOp);
void mdlScale(Model* mdl, const RwV3d* scale, RwOpCombineType combineOp);
void mdlSetColor(Model* mdl, const RwRGBA* color);
RwRGBA* mdlGetColor(Model* mdl);
void mdlInitIdentityMatrix(RwMatrix* matrix);
RwMatrix* mdlGetMatrix(Model* mdl);
u32 mdlGetHelperMatrix(Model* mdl, u32 key, RwMatrix* outMatrix);
s32 mdlGetHelperPosition(Model* mdl, u32 attachId, RwV3d* out);
RwFrame* mdlGetClumpFrame(Model* mdl);
RpClump* mdlGetClump(Model* mdl);
void mdlEnableFullShadow(Model* mdl);
void mdlDisableFullShadow(Model* mdl);
void mdlSetSpecialTransparency(Model* mdl);
void mdlClearSpecialTransparency(Model* mdl);
void mdlCueOwnerStartStream(MdlCueOwner* owner, u16 a, u16 b, u16 c);

void mdlLookAtSetBlendRotFactor(Model* mdl, f32 blendRotFactor);
void mdlLookAtSetMaxAngles(Model* mdl, f32 maxPitchAngle, f32 maxYawAngle);
void mdlLookAtSetTargetPosXYZ(Model* mdl, const RwV3d* target);
void mdlLookAtSetTargetPosXYZCS(Model* mdl, const RwV3d* target);
void mdlLookAtSetTargetPosXY(Model* mdl, f32 xTarget, f32 yTarget);
void mdlLookAtDisableTarget(Model* mdl);
u32 mdlLookAtIsActive(Model* mdl);
void mdlLookAtSetFlags(Model* mdl, u16 flags);
u16 mdlLookAtGetFlags(Model* mdl);
void mdlLookAtRequestSnap(Model* mdl);
void mdlLookAtSetTargetScale(Model* mdl, const RwV3d* scale);
void mdlCreateAttachedWpnFromRmdMemory(Model* mdl, u16 wpnIdx, u16 type, u16 id, void* rmdMemory, u32 rmdSize, u32 readMode);
void mdlCreateAttachedWpnFromPath(Model* parent, u16 slotIdx, u16 type, u16 id, const char* path, u32 readMode);
// Assembly-only. Retail callers: a0 the model, a1/a2/a3 the narrowed slot, type and id, t0 the read mode.
void mdlCreateAttachedWpn(Model* mdl, u16 slotIndex, u16 type, u16 id, u32 readMode);
void mdlAttachedWpnSetHelperId(Model* mdl, u16 wpnIdx, s32 value);
void mdlCreateAttachedWpnFromModel(Model* mdl, u16 wpnIdx, Model* src);
void mdlDestroyAttachedWpn(Model* mdl, u16 wpnIdx);
void mdlUpdateModelMatrix(Model* model);
u32 mdlAnimEntryIsPlaceholder(Model* mdl, u16 slotIdx, s16 id);
void mdlDraw(Model* mdl);

u32 mdlUpdatePoseMatrices(Model* mdl);

u32 mdlGetHelperCount(Model* mdl);

#define MDL_ANIM_ENTRY_BORROWED 0x1

#define MDL_ATTACHED_WPN_ENABLED 0x1

/* RenderWare MatFX pipeline selectors used by the model material setup. */
typedef enum MdlPipelineId
{
    MDL_PIPELINE_ATOMIC_SKIN_OVER_64_BONES = 0x1001f,
    MDL_PIPELINE_MATFX_DEFAULT = 0x10020,
    MDL_PIPELINE_MATFX_BUMP_MAP = 0x10021,
    MDL_PIPELINE_MATFX_ENV_MAP = 0x10022,
    MDL_PIPELINE_MATFX_BUMP_ENV_MAP = 0x10023,
    MDL_PIPELINE_MATFX_DUAL = 0x10024,
    MDL_PIPELINE_MATFX_UV_TRANSFORM = 0x1002a,
    MDL_PIPELINE_MATFX_DUAL_UV_TRANSFORM = 0x1002b
} MdlPipelineId;

typedef enum MdlStreamState
{
    MDL_STREAM_WAIT_OPEN = 0,
    MDL_STREAM_RETRY_POLL = 1,
    MDL_STREAM_PARSE_CHUNKS = 2,
    MDL_STREAM_WAIT_REQUESTS = 3,
    MDL_STREAM_TEARDOWN = 4,
    MDL_STREAM_DONE = 5
} MdlStreamState;

#define MDL_TRACK_ENTRY_BORROWED 0x1

/* Upper bound used only by GET_NPC_PC_ID. */
#define MDL_NPC_PC_ID_SCRIPT_CUTOFF 500

#endif