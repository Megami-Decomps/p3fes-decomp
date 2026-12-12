#ifndef H_MAESTRO_H
#define H_MAESTRO_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct HCdvd HCdvd;
struct MaestroResourceWork;
typedef struct KwlnTask KwlnTask;

// Four halfwords passed by value (movie width and height plus two offsets).
typedef struct MaestroStreamDimensions
{
    s16 values[4];
} MaestroStreamDimensions;

typedef struct RwRaster RwRaster;
typedef struct RwStream RwStream;
typedef struct Rt2dMaestro Rt2dMaestro;
typedef struct Rt2dObject Rt2dObject;   // TODO: create 'rt2d.h' file

/* SPR layout (campD8UpdateSpritePack): a 0x20-byte header then 8-byte directory rows with SPR-relative
 * offsets at +4. First resourceCount TMX rows (resources[] has 32 slots; count unchecked), then
 * outputCount rows pointing to 0x80-byte records like this one. campD8SetSprite uses right-1 and bottom-1
 * for UVs. Quad size is right-left by bottom-top unless overridden per axis; nonzero scales multiply by
 * xScale/4096 or yScale/4096. x/y at +0x44/+0x48 offset the position. Only the first nonzero extension
 * (top, bottom, left, right) draws an extra strip. With flags bit 3 clear, use the texture and scale each
 * channel by 255/128, capped at 255. With it set, skip the texture and that scaling. All users of this
 * record share the crop and colors. */
typedef struct MaestroOutputRecord
{
    u8 pad_0000[0x14];    // 0x00
    s32 resourceIndex;     // 0x14
    u32 flags;             // 0x18 bit 0: flip U, bit 1: flip V
    u8 pad_001c[0x10];    // 0x1c
    u32 renderStateFlags;  // 0x2c
    u8 pad_0030[4];      // 0x30
    s32 topExtension;      // 0x34
    s32 bottomExtension;   // 0x38
    s32 leftExtension;     // 0x3c
    s32 rightExtension;    // 0x40
    s32 x;                 // 0x44
    s32 y;                 // 0x48
    u8 pad_004c[8];       // 0x4c
    s32 left;              // 0x54
    s32 top;               // 0x58
    s32 right;             // 0x5c
    s32 bottom;            // 0x60
    u32 colors[4];         // 0x64
    s16 overrideX;         // 0x74
    s16 overrideY;         // 0x76
    u8 pad_0078[8];      // 0x78
} MaestroOutputRecord;

// 0x20 bytes. Header copied from the start of a Maestro blob.
typedef struct MaestroBlobHeader
{
    u8 unused0000[0x14];      // 0x00
    u16 resourceCount;    // 0x14 number of raster resources
    u16 outputCount;      // 0x16 number of output records
    u8 unused0018[8];         // 0x18
} MaestroBlobHeader;

// 0x8 bytes. Entry of the offset table that follows the header.
typedef struct MaestroBlobEntry
{
    u32 unused0000;           // 0x00
    u32 offset;           // 0x04 offset of the data in the blob
} MaestroBlobEntry;

struct RwTexture;

// 0x1c0 bytes. Loaded sprite/blob container (H_Maestro_GetCampFontSpritePack / h_perefect2GetCampResource).
/* GS ALPHA_1 words used by the immediate-mode 2D draws in h_cutin.c. */
#define GS_ALPHA_BLEND_NORMAL 0x44 /* (Cs - Cd) * As + Cd */
#define GS_ALPHA_BLEND_SUBTRACT 0x42 /* Cd - Cs * As */
#define GS_TEST_ALPHA_GREATER_ZERO_FB_ONLY_DEPTH_GEQUAL 0x5100d
#define GS_ALPHA_BLEND_ADD    0x48 /* Cs * As + Cd */

/* GS TEST_1 words: ATE and ZTE enabled; ZTST = GREATER, AFAIL = FB_ONLY. */
#define GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER 0x717fb // Provisional name: describes the decoded tests (AREF=0x7f), not a confirmed engine preset name.
#define GS_TEST_ALPHA_NEVER_FB_ONLY        0x71801 // Provisional name: describes the decoded alpha test (AREF=0x80 is ignored by NEVER), not a confirmed engine preset name.

/* campD8UpdateSpritePack requests the file, builds the rasters, and then loads the output records. */
typedef enum CampD8SpritePackState
{
    CAMPD8_PACK_REQUEST = 0,
    CAMPD8_PACK_READ_HEADER = 1,
    CAMPD8_PACK_CREATE_RASTER = 2,
    CAMPD8_PACK_NEXT_RASTER = 3,
    CAMPD8_PACK_LOAD_OUTPUTS = 4,
    CAMPD8_PACK_LOADED = 5
} CampD8SpritePackState;

typedef struct MaestroBlobNode
{
    s16 state;                    // 0x000. See CampD8SpritePackState.
    char path[0x102];             // 0x002
    RwRaster* resources[32];      // 0x104
    MaestroOutputRecord* output;  // 0x184
    HCdvd* cdvd;                  // 0x188
    u8* source;                   // 0x18c
    u32 sourceOffset;             // 0x190
    s16 resourceIndex;            // 0x194
    s16 outputCount;              // 0x196
    MaestroBlobHeader header;     // 0x198
    struct MaestroBlobNode* next; // 0x1b8
    struct MaestroBlobNode* prev; // 0x1bc
} MaestroBlobNode;

/* 0x34-byte sprite node. campD8MakeSprite links it; campD8SetSprite submits the strip immediately.
 * campD8SubmitSprite unlinks the node, repairs its neighbors and frees it. Do not retain the node after
 * submission. */
typedef struct MaestroRenderNode
{
    struct MaestroRenderNode* next; // 0x00
    struct MaestroRenderNode* prev; // 0x04: preceding node
    MaestroBlobNode* blob;          // 0x08
    s32 outputIndex;                // 0x0c
    f32 x;                          // 0x10
    f32 y;                          // 0x14
    u8 alphaCutoff;                 // 0x18
    u8 alphaLoss;                   // 0x19
    u8 pad_001a[2];               // 0x1a
    s16 extraWidth;                 // 0x1c
    s16 extraHeight;                // 0x1e
    f32 angle;                      // 0x20
    s16 pivotX;                     // 0x24
    s16 pivotY;                     // 0x26
    u16 xScale;                     // 0x28
    u16 yScale;                     // 0x2a
    f32 depth;                      // 0x2c
    u8 red;                         // 0x30
    u8 green;                       // 0x31
    u8 blue;                        // 0x32
} MaestroRenderNode;

extern MaestroBlobNode* gCampResources[14];

/* MaestroResourceWork::state of a cut-in resource task (uttmxUpdateCutInDrawTask). Names and evidence: the w6-eff enum proposals and their review (docs/notes/recovery-inventory-64.md). */
typedef enum MaestroCutInState
{
    MAESTRO_CUTIN_INIT = 0,    /* Provisional name: a one-shot setup state: the name describes the body, no retail name. state 0 of uttmxUpdateCutInDrawTask builds the parsed resources and brushes from the frame records */
    MAESTRO_CUTIN_PARSED = 1,  /* Provisional name: the state only moves to LOADED: "parsed" is the body of state 0, not of this state. only moves to LOADED */
    MAESTRO_CUTIN_LOADED = 2,  /* uttmxIsCutInLoaded tests state >= 2; uttmxStartCutIn turns it into PLAYING */
    MAESTRO_CUTIN_PLAYING = 3  /* uttmxDrawCutInFrame and uttmxAdvanceCutInFrame only act in it */
} MaestroCutInState;

typedef enum
{
    HMAESTRO_STATE_INITCDVD,
    HMAESTRO_STATE_INITSTREAM,
    HMAESTRO_STATE_INITSCENE,
    HMAESTRO_STATE_IDLE,
    HMAESTRO_STATE_DRAW,
    HMAESTRO_STATE_IDLE2
} HMaestroState;

// 308 bytes
typedef struct HMaestro
{
    s32 state;            // 0x00. See enum 'HMaestroState'
    HCdvd* cdvd;          // 0x04
    RwStream* rws;        // 0x08
    Rt2dMaestro* maestro; // 0x0c
    Rt2dObject* scene;    // 0x10
    f32 deltaTime;        // 0x14
    char path[256];       // 0x18
    u32 shouldLoop;       // 0x118
    u32 noDeltaTime;      // 0x11c
    u32 holdAtEnd;        // 0x120. Nonzero: H_Maestro_UpdateTask keeps the task alive at the last animation frame (H_Maestro_SetHoldAtEnd)
    u32 rewindAtEnd;      // 0x124. Nonzero: at the end the animation is rewound (H_Maestro_Rewind) instead of ending the task (H_Maestro_SetRewindAtEnd)
    f32 alphaMult;        // 0x128
    u32 useCdvd;          // 0x12c. Request cdvd or not
    s32 pad_0130;          // 0x130
} HMaestro;

void uttmxDestroyCutInDrawTask(KwlnTask* task);
struct MaestroFrameRecord;
KwlnTask* uttmxCreateCutInDrawTask(KwlnTask* parent, u32 priority, struct MaestroFrameRecord* records, u32 resourceCount);
u32 uttmxIsCutInLoaded(KwlnTask* task);
u32 uttmxStartCutIn(KwlnTask* task);
u32 uttmxAdvanceCutInFrame(KwlnTask* task);
void uttmxSetCutInRuntimeResource(KwlnTask* task, s32 index, struct RwTexture* resource);
void uttmxSetCutInColorOffset(KwlnTask* task, s16 index, s16 redOffset, s16 greenOffset, s16 blueOffset);
void uttmxFitUvToBounds(struct MaestroResourceWork* work, s32 from, s32 to);
void* H_Maestro_UpdateCutInPlayerTask(KwlnTask* task);
void H_Maestro_DestroyCutInPlayerTask(KwlnTask* task);
KwlnTask* H_Maestro_CreateCutInPlayerTask(KwlnTask* parent, MaestroStreamDimensions dimensions);
KwlnTask* H_Maestro_CreateBattleCutInPlayerTask(KwlnTask* parent, MaestroStreamDimensions dimensions);
KwlnTask* H_Maestro_CreateBattleCutInPlayerTaskFromArchive(KwlnTask* parent, MaestroStreamDimensions dimensions, HCdvd* archive);
KwlnTask* H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(KwlnTask* parent, u32 priority, MaestroStreamDimensions dimensions, HCdvd* archive);
u32 H_Maestro_IsCutInLoaded(KwlnTask* task);
s32 H_Maestro_ReleaseCutInHold(KwlnTask* task);
void H_Maestro_SetCutInHoldFrame(KwlnTask* task, s16 count);
u32 H_Maestro_StartCutIn(KwlnTask* task);
void H_Maestro_SetCutInRenderFlags(KwlnTask* task, u32 value);
void H_Maestro_SetCutInPosition(KwlnTask* task, RwV2d position);
void H_Maestro_RequestCutInDrawCancel(KwlnTask* task);
void H_Maestro_DrawCutInFrame(KwlnTask* task);
void H_Maestro_Rewind(KwlnTask* task);
void H_Maestro_SetRewindAtEnd(KwlnTask* task, u32 value);
void H_Maestro_SetNoDeltaTime(KwlnTask* task, u32 noDeltaTime);

#define CAMP_FONT_I_FONT02B 2

void H_Maestro_LoadCampFontSprites(void);
void* H_Maestro_GetCampFontSpritePack(s32 font);
void H_Maestro_DrawTexturedRect(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height,
                   const struct RwTexture* texture);
void H_Maestro_DrawTexturedRectOriented(s32 orientation, f32 depth, u32 color, f32 x, f32 y,
                   f32 textureX, f32 textureY, s32 width, s32 height,
                   const struct RwTexture* texture);
MaestroRenderNode* campD8MakeSprite(MaestroRenderNode* prev, MaestroBlobNode* blob, s32 outputIndex);
void campD8SubmitSprite(MaestroRenderNode* node);
void campD8DrawSprite(void* unused, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y, u8 alphaCutoff, f32 depth);
void campD8DrawSpriteFaded(void* unused, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y,
                   u8 alphaCutoff, u8 alphaLoss, f32 depth);
void campD8DrawSpriteTinted(void* unused, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y,
                   u8 alphaCutoff, u8 red, u8 green, u8 blue, f32 depth);
void campD8UpdateSpritePack(MaestroBlobNode* node);
void* campD8LoadSpritePack(const char* path);

void* H_Maestro_UpdateTask(KwlnTask* task);
void H_Maestro_DestroyTask(KwlnTask* task);

KwlnTask* H_Maestro_CreateTask(KwlnTask* parent, u32 priority, const char* path);
void H_Maestro_SetAlphaMult(KwlnTask* hmaestroTask, f32 alphaMult);
void H_Maestro_RequestDraw(KwlnTask* hmaestroTask);
void H_Maestro_SetShouldLoop(KwlnTask* hmaestroTask, u32 shouldLoop);
void H_Maestro_SetHoldAtEnd(KwlnTask* hmaestroTask, u32 value);

/* Head of the doubly linked list of render nodes (h_cutin appends, frees and walks it) */
extern MaestroRenderNode* gMaestroRenderList; // 007cdf3c

typedef enum MaestroBlobState
{
    MAESTRO_BLOB_SETTLE_ANGLE = 2,
    MAESTRO_BLOB_HOLD = 3,
    MAESTRO_BLOB_FADE_OUT = 4
} MaestroBlobState;

/* Signed frame selector: -2 separates resources, not the end of the whole stream. */
typedef enum MaestroFrameType
{
    MAESTRO_FRAME_END_RESOURCE = -2,
    MAESTRO_FRAME_THREE_POINTS = 2
} MaestroFrameType;

typedef enum MaestroMarkSpriteState
{
    MAESTRO_MARK_SWING_UP = 2,
    MAESTRO_MARK_SWING_BACK = 3,
    MAESTRO_MARK_HOLD_AND_FADE = 4
} MaestroMarkSpriteState;

/* Separate from the UV flip flags: renderStateFlags chooses the blend equation. */
#define MAESTRO_RENDER_ADD        0x1
#define MAESTRO_RENDER_SUBTRACT   0x2

#define MAESTRO_OUTPUT_FLIP_U     0x1
#define MAESTRO_OUTPUT_FLIP_V     0x2
#define MAESTRO_OUTPUT_UNTEXTURED 0x8

/* Scene voice selectors outside the party range, not model ids. */
typedef enum MaestroSceneVoiceId
{
    MAESTRO_SCENE_VOICE_TAKAYA = 15,
    MAESTRO_SCENE_VOICE_JIN = 16,
    MAESTRO_SCENE_VOICE_CHIDORI = 17,
    MAESTRO_SCENE_VOICE_ELIZABETH = 103,
    MAESTRO_SCENE_VOICE_METIS = 233,
    MAESTRO_SCENE_VOICE_BOSS_1B0 = 234
} MaestroSceneVoiceId;

typedef enum PartyPanelState
{
    PARTY_PANEL_READY = 2
} PartyPanelState;

#endif