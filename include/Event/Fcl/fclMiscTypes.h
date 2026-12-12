#ifndef FCL_MISC_TYPES_H
#define FCL_MISC_TYPES_H

#include "type.h"
#include "rw/rwplcore.h"
#include "Event/Fcl/fclMiscTwinTypes.h"
#include "Camp/_h_camp_status.h"

typedef struct KwlnTask KwlnTask;
typedef struct HCdvd HCdvd;
typedef struct Model Model;

typedef enum PsStatusLabelMode
{
    PS_LABEL_MODE_COMBINE_CONFIRM = 0x2, // Provisional name: The mode is named for its caller, not verified artwork
    PS_LABEL_MODE_BOOK_DETAIL = 0x3, // Provisional name: The mode is named for its caller, not verified artwork
    PS_LABEL_MODE_BOOK_REGISTER = 0x4, // Provisional name: The mode is named for its caller, not verified artwork
} PsStatusLabelMode;

/* Sets/clears the screen flag bits of a menu task (fclMisc.c). */
void psStatusSetPreview(KwlnTask* task, struct DatPersonaWork* persona, struct FclCombineResult* preview);
u32 psStatusSetComparePersonas(KwlnTask* task, const struct DatPersonaWork* current, const struct DatPersonaWork* alternate);
void psStatusSetPersonaTint(KwlnTask* task, u32 tint);
KwlnTask *psStatusStart(KwlnTask *parent, s32 facility, u16 fadeInFrames, u16 fadeOutFrames);
u32 psStatusIsLoaded(KwlnTask* task);
void psStatusSetStateON(KwlnTask* task, u32 flags);
void psStatusSetLabelMode(KwlnTask* task, u16 labelMode);
void psStatusSetTabs(KwlnTask* task, s8 count, s8 index);
void psStatusSetTabIndex(KwlnTask* task, s8 value);
s8 psStatusGetTabIndex(KwlnTask* task);
void psStatusSetFadeInFrames(KwlnTask* task, s16 frames);
void psStatusSetFadeOutFrames(KwlnTask* task, s16 frames);
void psStatusSetSlideFrames(KwlnTask* task, s32 unusedA, s32 unusedB);
/* Retail kwlnTaskCreate(parent, name, priority, update, destroy, workData). The scheduler passes the task,
 * not workData. Zero keeps update; nonzero replaces it. On a running task -1 requests hierarchy destruction. */
KwlnTask* FUN_00194b20();
KwlnTask* psModelCreateTask(KwlnTask* parent, s32 kind);
void psModelSetPlacementGroup(KwlnTask* task, u16 value);

void psModelFadeColor(KwlnTask* task, RwRGBA* color, s32 frames);

// Linear fades of the effect work: value = start + elapsed * (target - start) / duration, one frame per update while elapsed < duration.
typedef struct FclMiscColorFade
{
    RwRGBA target;        // 0x00
    RwRGBA start;         // 0x04
    s16 elapsed;               // 0x08
    s16 duration;              // 0x0a. 0 applies the target at once
} FclMiscColorFade;

typedef struct FclMiscLightFade
{
    RwRGBAReal target;        // 0x00
    RwRGBAReal start;         // 0x10
    s16 elapsed;               // 0x20
    s16 duration;              // 0x22
} FclMiscLightFade;

// Work block of the fclMisc effect task (0x100 bytes).
// 0x20-byte record of the effect table (datPsModelGetRecord).
typedef struct FclMiscEffectRecord
{
    s16 offset[3];             // 0x00
    u8 pad_06[2];              // 0x06
    f32 scale;                 // 0x08
    f32 angle;                 // 0x0c
    s16 opacity;               // 0x10. Alpha is scaled by opacity / 255
    u8 pad_12[10];             // 0x12
    s16 viewWidth;             // 0x1c. View offset x is viewWidth / 640
    s16 viewHeight;            // 0x1e. View offset y is viewHeight / 448
} FclMiscEffectRecord;

typedef struct FclMiscEffectWork
{
    u16 placementGroup;                 // 0x00. Record group of the effect table // Provisional name: the lookup is a Persona table keyed by group and the group may be a screen layout id and not a model group
    u8 pad_02[2];              // 0x02
    u32 flags;                 // 0x04. Bit 0: running; bits 16+: sub-flags
    u32 state;                 // 0x08
    s16 personaId;             // 0x0c. Persona the effect shows (index of the model, lighting and placement tables)
    s16 pendingPersonaId;      // 0x0e. Requested while the previous model still streams
    u8 pad_10[8];              // 0x10
    Model* handle;             // 0x18. The persona model (MDL_FLAG_FOG is cleared and MDL_FLAG_UNK200 set around the first update; psModelIsAnimEnded reads animSlots[0].anim.isAnimEnd)
    s16 offset[3];             // 0x1c. Added to the record's offset
    u8 pad_22[2];              // 0x22
    f32 scale;                 // 0x24. Added to the record's scale
    u8 pad_28[0x18];           // 0x28
    RwMatrix matrix40;         // 0x40
    RwRGBA color;         // 0x80
    RwRGBAReal ambientColor;          // 0x84
    RwRGBAReal directionalColor;          // 0x94
    FclMiscColorFade colorFade; // 0xa4
    FclMiscLightFade ambientFade;   // 0xb0
    FclMiscLightFade directionalFade;   // 0xd4
    u8 pad_f8[8];              // 0xf8
} FclMiscEffectWork;

typedef char FclMiscEffectWorkSize[(sizeof(FclMiscEffectWork) == 0x100) ? 1 : -1];

// Object of a node in the manager's request context (0x30 bytes). The manager itself is FclAssistManager.
typedef struct FclMiscRequest
{
    NmNode* node; // 0x00
    /* Mask 1: waiting for sprite slots 0 and slotIndex to load. 2: dequeued, before the message opens
     * (fclMiscPruneLists prunes unstarted requests). 4: closing, waiting for the window to finish before
     * release. COMM 284 queues with argB and mode zero; the manager saves the then-current BMD. */
    u32 flags;           // 0x04
    u8 pad_08[6];        // 0x08
    u16 mode;            // 0x0e
    NmMesWindow handle; // 0x10
    s32 messageIndex;    // 0x20. Record index of the message resource
    s32 argB;            // 0x24
    struct BmdHeader *bmd; // 0x28 // Provisional name: it is only seen as a message file pointer so it could also be another resource of the request
    s32 slotIndex;       // 0x2c
} FclMiscRequest;

typedef char FclMiscRequestSize[(sizeof(FclMiscRequest) == 0x30) ? 1 : -1];

// Work of the psStatus task (kwlnTaskGetWorkData of the task): it loads three sprite sets (plus one more for some facilities) out of
// facility/pss_<facility>.pak and draws the Persona status screens of the fusion, antique and compendium facilities.
typedef struct FclMiscScreenWork
{
    s32 facility;       // 0x00. Facility 0..4: pss_battle / shuffle / combine / antique / book.pak
    s32 state;          // 0x04. 1 start, 2 request the archive, 3 wait for it, 4 running
    u32 flags;          // 0x08. 1 visible, 4 clear the Persona next update, 8 fading in, 0x10 fading out, 0x20 sprites loaded, 0x40 sliding
    s16 fadeInFrames;   // 0x0c
    s16 fadeOutFrames;  // 0x0e
    s16 fadeFrame;      // 0x10
    s16 drawAlpha;      // 0x12 // Provisional name: the old name said colour and the low byte use is the only reading so a draw with a colour in the high bytes would contradict it
    s16 slideFrames;    // 0x14
    s16 slideFrame;     // 0x16
    u32 personaTint;    // 0x18. RGBA tint of the Persona display task (its low byte is replaced by the fade alpha)
    CampStatPreview preview;          // 0x1c
    CampStatPreview alternatePreview; // 0x70
    KwlnTask *drawTask; // 0xc4
    HCdvd *archive;     // 0xc8
    const char *package; // 0xcc
    struct MaestroBlobNode* spriteA; // 0xd0
    struct MaestroBlobNode* spriteB; // 0xd4
    struct MaestroBlobNode* spriteC; // 0xd8
    void (*update)(struct FclMiscScreenWork *); /* 0xdc */
    void (*drawLowCallback)(struct FclMiscScreenWork *);  /* 0xe0 */
    void (*drawHighCallback)(struct FclMiscScreenWork *); /* 0xe4 */
    s8 index;          // 0xe8
    s8 count;          // 0xe9
    s16 labelMode;     // 0xea
} FclMiscScreenWork;

typedef char FclMiscScreenWorkSize[(sizeof(FclMiscScreenWork) == 0xec) ? 1 : -1];

void psModelDestroyTask(KwlnTask* task);

void fclMiscOrStateFlags(u32 flags);

u32 fclMiscQueueRequest(s32 slotIndex, s32 messageIndex, s32 argB, u16 mode);

void* fclBankManagerUpdateTask(KwlnTask* task);

struct FclBankTable;
struct FclBankTable* fclBankManagerCreate(void);

void psStatusSetPersonaTint(KwlnTask* task, u32 tint);

u32 psStatusIsLoaded(KwlnTask* task);

KwlnTask *psStatusStart(KwlnTask *parent, s32 facility, u16 fadeInFrames, u16 fadeOutFrames);

void psStatusSetPreview(KwlnTask* task, struct DatPersonaWork* persona, struct FclCombineResult* preview);

void psStatusSetStateON(KwlnTask* task, u32 flags);

void psStatusSetLabelMode(KwlnTask* task, u16 labelMode);

#endif
