#ifndef FCL_MISC_TYPES_H
#define FCL_MISC_TYPES_H

#include "type.h"
#include "rw/rwplcore.h"
#include "Event/Fcl/fclMiscTwinTypes.h"
#include "Camp/_h_camp_status.h"

typedef struct KwlnTask KwlnTask;
typedef struct HCdvd HCdvd;
typedef struct Model Model;

/* Sets/clears the screen flag bits of a menu task (fclMisc.c). */
void fclMisc003c9b00(KwlnTask* task, void* paramA, void* block);
u32 fclMisc003c9c10(KwlnTask* task, void* paramA, void* paramB);
void fclMesWindowSetUserData(KwlnTask* window, u32 userData);
KwlnTask *psStatusStart(KwlnTask *parent, s32 facility, u16 width, u16 height);
u32 fclMisc003c9ab0(KwlnTask* task);
void psStatusSetStateON(KwlnTask* task, u32 flags);
void FUN_003c9e00(KwlnTask* task, u16 value);
void FUN_003c9e30(KwlnTask* task, s8 count, s8 index);
void FUN_003c9e70(KwlnTask* task, s8 value);
s8 FUN_003c9ee0(KwlnTask* task);
void FUN_003c9f10(KwlnTask* task, s16 value);
void FUN_003c9f60(KwlnTask* task, s16 value);
void FUN_003c9fb0(KwlnTask* task, s32 unusedA, s32 unusedB);
KwlnTask* FUN_00194b20();
KwlnTask* FUN_003cda60(KwlnTask* parent, s32 unused);
void FUN_003cdee0(KwlnTask* task, u16 value);

typedef int (*FclMiscCallback)();

void FUN_003cdf40(KwlnTask* task, RwRGBA* color, s32 mode);

// 0x34-byte parameter block copied into and out of the menu work.
typedef struct FclMiscParam
{
    u8 unk_00[2];              // 0x00
    u16 active;                // 0x02
    u8 unk_04[0x30];           // 0x04
} FclMiscParam;

// Work block of the fclMisc menu task (kwlnTaskGetWorkData of the task).
typedef struct FclMiscMenuWork
{
    u8 unk_00[8];              // 0x00
    u32 flags;                 // 0x08. Bit 0: running, bit 6: parameters set
    s16 valueC;                // 0x0c
    s16 valueE;                // 0x0e
    u8 unk_10[4];              // 0x10
    s16 step;                  // 0x14
    s16 total;                 // 0x16. index * step once parameters are set
    u8 unk_18[4];              // 0x18
    u32 unk_1c;                // 0x1c. memcpy target of a 0x54-byte block
    FclMiscParam paramA;       // 0x20
    u8 unk_54[0x20];           // 0x54
    FclMiscParam paramB;       // 0x74
    u8 unk_a8[0x38];           // 0xa8
    FclMiscCallback callbackE0; // 0xe0. Called with the work
    FclMiscCallback callbackE4; // 0xe4. Called with the work
    s8 index;                  // 0xe8
    s8 count;                  // 0xe9
    u16 unk_ea;                // 0xea
} FclMiscMenuWork;

// Work block of a message window task (kwlnTaskGetWorkData of the window); only the user data word is known.
typedef struct FclMesWindowWork
{
    u8 unk_00[0x18];           // 0x00
    u32 userData;              // 0x18
} FclMesWindowWork;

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

// Object a FclMiscEffectWork points at (only the state byte is known).
typedef struct FclMiscEffect
{
    u8 unk_00[0xd8];           // 0x00
    u16 flags;                 // 0xd8. Bit 8 cleared and bit 9 set around the first update
    u8 unk_da[0x14];           // 0xda
    u8 state;                  // 0xee
} FclMiscEffect;

// Work block of the fclMisc effect task (0x100 bytes).
// 0x20-byte record of the effect table (datPsModelGetRecord).
typedef struct FclMiscEffectRecord
{
    s16 offset[3];             // 0x00
    u8 unk_06[2];              // 0x06
    f32 scale;                 // 0x08
    f32 angle;                 // 0x0c
    s16 opacity;               // 0x10. Alpha is scaled by opacity / 255
    u8 unk_12[10];             // 0x12
    s16 viewWidth;             // 0x1c. View offset x is viewWidth / 640
    s16 viewHeight;            // 0x1e. View offset y is viewHeight / 448
} FclMiscEffectRecord;

typedef struct FclMiscEffectWork
{
    u16 group;                 // 0x00. Record group of the effect table
    u8 unk_02[2];              // 0x02
    u32 flags;                 // 0x04. Bit 0: running; bits 16+: sub-flags
    u32 state;                 // 0x08
    s16 effectId;              // 0x0c
    s16 pendingId;             // 0x0e
    u8 unk_10[8];              // 0x10
    Model* handle;             // 0x18. FclMiscEffect object
    s16 offset[3];             // 0x1c. Added to the record's offset
    u8 unk_22[2];              // 0x22
    f32 scale;                 // 0x24. Added to the record's scale
    u8 unk_28[0x18];           // 0x28
    RwMatrix matrix40;         // 0x40
    RwRGBA color;         // 0x80
    RwRGBAReal ambientColor;          // 0x84
    RwRGBAReal directionalColor;          // 0x94
    FclMiscColorFade colorFade; // 0xa4
    FclMiscLightFade ambientFade;   // 0xb0
    FclMiscLightFade directionalFade;   // 0xd4
    u8 unk_f8[8];              // 0xf8
} FclMiscEffectWork;

typedef char FclMiscEffectWorkSize[(sizeof(FclMiscEffectWork) == 0x100) ? 1 : -1];

typedef char FclMiscMenuWorkOffsets[(sizeof(FclMiscMenuWork) == 0xec) ? 1 : -1];

// Object of a node in the manager's request context (0x30 bytes). The manager itself is FclAssistManager.
typedef struct FclMiscRequest
{
    NmNode* node; // 0x00
    u32 flags;           // 0x04. Bit 0: waiting for the slot, bit 1: handle open, bit 2: playing
    u8 unk_08[6];        // 0x08
    u16 mode;            // 0x0e
    NmMesWindow handle; // 0x10
    s32 argA;            // 0x20
    s32 argB;            // 0x24
    struct BmdHeader *resource; // 0x28
    s32 slotIndex;       // 0x2c
} FclMiscRequest;

typedef char FclMiscRequestSize[(sizeof(FclMiscRequest) == 0x30) ? 1 : -1];

// Work of the fclMisc screen task: it loads three sprite sets (plus one more for some kinds) out of an archive
typedef struct FclMiscScreenWork
{
    s32 kind;           // 0x00
    s32 state;          // 0x04
    u32 flags;          // 0x08
    s16 fadeInFrames;   // 0x0c
    s16 fadeOutFrames;  // 0x0e
    s16 fadeFrame;      // 0x10
    s16 drawColor;      // 0x12
    s16 slideFrames;    // 0x14
    s16 slideFrame;     // 0x16
    u32 statMode;       // 0x18
    CampStatPreview preview;          // 0x1c
    CampStatPreview alternatePreview; // 0x70
    KwlnTask *drawTask; // 0xc4
    HCdvd *archive;     // 0xc8
    const char *package; // 0xcc
    struct MaestroBlobNode* spriteA; // 0xd0
    struct MaestroBlobNode* spriteB; // 0xd4
    struct MaestroBlobNode* spriteC; // 0xd8
    void (*update)(struct FclMiscScreenWork *); /* 0xdc */
    u8 unk_e0[8];      // 0xe0
    s8 index;          // 0xe8
    s8 count;          // 0xe9
    s16 labelMode;     // 0xea
} FclMiscScreenWork;

typedef char FclMiscScreenWorkSize[(sizeof(FclMiscScreenWork) == 0xec) ? 1 : -1];

void fclCombine003cf080(KwlnTask* task);

void fclMiscOrStateFlags(u32 flags);

u32 FUN_003c8de0(s32 slotIndex, s32 argA, s32 argB, u16 mode);

void* fclBankManagerUpdateTask(KwlnTask* task);

struct FclBankTable;
struct FclBankTable* fclCombine003cf120(void);

void fclMesWindowSetUserData(KwlnTask* window, u32 userData);

u32 fclMisc003c9ab0(KwlnTask* task);

KwlnTask *psStatusStart(KwlnTask *parent, s32 facility, u16 width, u16 height);

void fclMisc003c9b00(KwlnTask* task, void* paramA, void* block);

void psStatusSetStateON(KwlnTask* task, u32 flags);

void FUN_003c9e00(KwlnTask* task, u16 value);

#endif
