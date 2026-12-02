#ifndef K_UNIT_H
#define K_UNIT_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Data/datUnit.h"

#define FLDUNIT_PC_HERO 0
#define FLDUNIT_PC_MAX  4

#define FLDUNIT_EC_MAX 24

typedef struct HCdvd HCdvd;
typedef struct Model Model;
typedef struct ResrcModelChar ResrcModelChar;
typedef struct BtlEncountTable BtlEncountTable;
typedef struct KwlnTask KwlnTask;
typedef struct FldObject FldObject;
typedef struct ResrcVecParam ResrcVecParam;

// 8 bytes
typedef struct FldUnitMdl
{
    u16 type;   // 0x00
    u16 id;     // 0x02
    Model* mdl; // 0x04
} FldUnitMdl;

/* Unit-control bytes saved by the party/enemy tasks and cleared on unit reset. */
typedef struct FldUnitSavedState
{
    s8 spawnType;               // 0x198 in FldUnit (retail loads it signed)
    u8 packedSpawnParams;       // 0x199. Two four-bit spawn parameters
    s8 mode;                    // 0x19a
    s8 wasPcMode5;              // 0x19b. Set when saving a PC in mode 5
    s8 flag;                    // 0x19c
} FldUnitSavedState;
typedef char FldUnitSavedStateSizeCheck[(sizeof(FldUnitSavedState) == 5) ? 1 : -1];

// 272 bytes. Placement record of a unit: copied from the spawn table entry by the unit creators, FldUnit.unk_168 points at it.
typedef struct FldUnitData
{
    u8 unk_00[0x100];
    RwV3d spawnPos; // 0x100
    f32 facing;     // 0x10c. Y rotation handed to K_FldFrame_CtlRotate
} FldUnitData;
typedef char FldUnitDataSizeCheck[(sizeof(FldUnitData) == 0x110) ? 1 : -1];

// 448 bytes
typedef struct FldUnit
{
    RwMatrix matBeforeBtl;       // 0x00. Saved matrix before entering a battle
    u8 unkData1[0x04];
    s32 unk_44;                   // 0x44
    DatUnitGenusBase* genusBase; // 0x48. Either 'DatUnitPc' or 'DatUnitEc'
    BtlEncountTable* encount;    // 0x4c
    Model* mdl;                  // 0x50
    ResrcModelChar* resrc;       // 0x54
    FldUnitData data;            // 0x58
    void* unk_168;               // 0x168
    KwlnTask* unk_16c;            // 0x16c
    KwlnTask* unk_170;            // 0x170
    KwlnTask* unk_174;            // 0x174
    KwlnTask* unk_178;            // 0x178
    struct KwlnTask* unk_17c;    // 0x17c. Sprite/effect task marker
    KwlnTask* unk_180;            // 0x180
    s32 unk_184;                  // 0x184
    s32 unk_188;                  // 0x188
    s32 unk_18c;                  // 0x18c
    u32 scaleIdx;                // 0x190. Index for an array of different scale (RwV3d)
    s16 xGrid;                   // 0x194
    s16 zGrid;                   // 0x196
    FldUnitSavedState savedState; // 0x198
    u8 unk_19d;                  // 0x19d. Not cleared with savedState
    u16 wpnAnimId[5];            // 0x19e. Animation id of each attached weapon model
    u16 charId;                  // 0x1a8
    u16 heldItemId;              // 0x1aa. Item the unit picked up last
    u16 heldItemAmount;          // 0x1ac
    u8 unkData5[0x02];
    HCdvd* scrCdvd;              // 0x1b0
    void* unk_1b4;               // 0x1b4
    u32 scrSize;                 // 0x1b8
    u32 unk_1bc;                 // 0x1bc
} FldUnit;
typedef char FldUnitSizeCheck[(sizeof(FldUnit) == 0x1c0) ? 1 : -1];

/* Expanded in 001cf940, 001d7b70 and 001d7c60 to address an indexed encounter member.
 * In 001cf940 the member walk reloads genusBase at 001cfbbc, independently of the count read. */
static inline DatUnit* fldGetMember(const FldUnit* unit, u32 index)
{
    return &unit->genusBase->unit[index];
}

// 24 bytes. Task data of the Reaper countdown task (K_FldUnit_CreateEnemyPopSchedulerTask)
typedef struct FldReaperWork
{
    s32 state;     // 0x00
    s32 unk_04;    // 0x04
    s32 unk_08;    // 0x08
    s32 limit;     // 0x0c. Time limit in seconds (0: no limit)
    u32 elapsed;   // 0x10. Frames elapsed
    s32 spawned;   // 0x14
} FldReaperWork;

// 12 bytes. Task data of the enemy material animation task (K_FldUnit_CreateEnemyMaterialAnimTask)
typedef struct FldEnemyMaterialAnimWork
{
    s32 unk_00;    // 0x00
    Model* model;  // 0x04. The enemy model whose colour is pulsed
    s32 frame;     // 0x08. 0..0x1e, the phase of the pulse
} FldEnemyMaterialAnimWork;

// 20 bytes. Task data of the status effect task of a party member (K_FldUnit_CreateBadstatCtlTask)
typedef struct FldUnitStatusWork
{
    s32 unk_00;       // 0x00
    FldUnit* unit;    // 0x04
    s32 effectShown;  // 0x08
    void* effect;     // 0x0c. Handle in the Field effect task list
    u32 lastDamage;   // 0x10. Collision controller distance at the last damage tick
} FldUnitStatusWork;


extern FldUnitMdl gFldUnitsPcMdl[FLDUNIT_PC_MAX];
extern FldUnit gFldUnitsPc[FLDUNIT_PC_MAX];

extern FldUnit gFldUnitsEc[FLDUNIT_EC_MAX];
/* The alternate party slots start four records before gFldUnitsEc. */
extern FldUnit gFldUnitRows86e6a0[];

/* The number of live enemy field units (k_unit counts creation and destruction, k_event clears it on a field reset). */
extern u32 gFldUnitsEcCount;                // 007ce28c

/* Model scale of a unit by FldUnit.scaleIdx: 1.0, 0.6, 0.9 and 1.2 on every axis. */
extern const RwV3d gFldUnitScales[4];        // 00683780

/* A loaded actor needs both the character data and its scene resource.
 * The field scaling and map cursor routines share this short-circuit check. */
static inline s32 K_FldUnit_HasResources(const FldUnit* unit)
{
    s32 ready = unit->genusBase != NULL;
    if (ready)
    {
        ready = unit->resrc != NULL;
    }
    return ready;
}

/* 1 when the party slot holds a loaded unit (character data and scene resource), else 0. Retail has an expanded copy
 * in each party scan (0x001d9350, 0x001d9510, 0x001d96e0, 0x001d9a50, 0x001dd91c): it clears the flag before it forms
 * the unit address, sets it after the two tests and then tests it as a value (`daddu $a1,$zero,$zero` ...
 * `addiu $a1,$zero,1; sltu $v0,$zero,$a1`). */
static inline s32 K_FldUnit_IsPcActive(s32 slot)
{
    return (gFldUnitsPc[slot].genusBase != NULL && gFldUnitsPc[slot].resrc != NULL) ? 1 : 0;
}

/* The same test on an encounter slot (0x001d1b60, 0x001d1c20). */
static inline s32 K_FldUnit_IsEcActive(s32 slot)
{
    return (gFldUnitsEc[slot].genusBase != NULL && gFldUnitsEc[slot].resrc != NULL) ? 1 : 0;
}

void K_FldUnit_DestroyPcMdl(s32 unitId);
FldUnit* K_FldUnit_FindFreePc();
void* func_001cd9a0(s32 charId);
KwlnTask* Y_Misc_CreateNpcThinkProcTask(KwlnTask* parent, s8 slot, FldUnit* fieldUnit);
FldUnit* K_FldUnit_CreateReaper(u32 unused, const RwV3d* spawnPos);
void K_FldUnit_Destroy(FldUnit* unit);
void K_FldUnit_DestroyAllPc(void);
void K_FldUnit_DestroyAllEc(void);

void func_001d0270(void);
void func_001d03f0(u16 charId);
s32 func_001d0720(s32 targetCount);
FldUnitData* func_001d0880(s32 ordinal, s32 targetCount);
void func_001d0bc0(ResrcVecParam* output, u32 count);
s32 func_001d0e40(void);
void func_001d0e50(s32 isDungeon);
void func_001d11b0(void);
u32 func_001d12d0(void);
void func_001d1360(void);
void func_001d1640(FldUnit* unit, s32 destroyModel);
void func_001d1780(s32 includeHero);
void func_001d17f0(s32 destroyModel);
void func_001d1860(u32 value);
void func_001d1910(void);
void func_001d19d0(void);
u32 func_001d1a90(void);
void func_001d1b60(void);
void func_001d1c20(void);
u32 func_001d1ce0(void);
void func_001d1db0(FldObject* object, const ResrcVecParam* source, u32 resourceId);
void func_001d1fa0(void);
void func_001d2210(void);
void func_001d22a0(FldObject* object);
ResrcVecParam* func_001d2300(s32 ordinal, s32 maxCount);
void func_001d2610(void);
void func_001d2a10(void);
void* K_FldUnit_UpdateEnemyPopSchedulerTask(KwlnTask* task);
void K_FldUnit_DestroyEnemyPopSchedulerTask(KwlnTask* task);
KwlnTask* K_FldUnit_CreateEnemyPopSchedulerTask(KwlnTask* parent);
u32 func_001d3790(KwlnTask* task);
void func_001d37f0(KwlnTask* task, u32 value);
void func_001d3810(KwlnTask* task, u32 value);
s32 func_001d3830(KwlnTask* task);
s32 func_001d38a0(KwlnTask* task);
void func_001d38d0(KwlnTask* task, s32 multiplier);
void func_001d39c0(KwlnTask* task);
void* K_FldUnit_UpdateEnemyMaterialAnimTask(KwlnTask* task);
void K_FldUnit_DestroyEnemyMaterialAnimTask(KwlnTask* task);
KwlnTask* K_FldUnit_CreateEnemyMaterialAnimTask(KwlnTask* parent, Model* model);
void* K_FldUnit_UpdateBadstatCtlTask(KwlnTask* task);
void K_FldUnit_DestroyBadstatCtlTask(KwlnTask* task);
KwlnTask* K_FldUnit_CreateBadstatCtlTask(KwlnTask* parent, FldUnit* unit);
void func_001d4180(void);
void func_001d4290(void);

/* Existing callers use the auto-generated uppercase spellings. */
#define func_001d0270 func_001d0270
#define func_001d03f0 func_001d03f0
#define func_001d0720 func_001d0720
#define func_001d0880 func_001d0880
#define func_001d0bc0 func_001d0bc0
#define func_001d0e40 func_001d0e40
#define func_001d0e50 func_001d0e50
#define func_001d11b0 func_001d11b0
#define func_001d12d0 func_001d12d0
#define func_001d1360 func_001d1360
#define func_001d1640 func_001d1640
#define func_001d1780 func_001d1780
#define func_001d17f0 func_001d17f0
#define func_001d1860 func_001d1860
#define func_001d1910 func_001d1910
#define func_001d19d0 func_001d19d0
#define func_001d1a90 func_001d1a90
#define func_001d1b60 func_001d1b60
#define func_001d1c20 func_001d1c20
#define func_001d1ce0 func_001d1ce0
#define func_001d1db0 func_001d1db0
#define func_001d1fa0 func_001d1fa0
#define func_001d2210 func_001d2210
#define func_001d22a0 func_001d22a0
#define func_001d2300 func_001d2300
#define func_001d2610 func_001d2610
#define func_001d2a10 func_001d2a10
#define func_001d32a0 func_001d32a0
#define func_001d36c0 func_001d36c0
#define func_001d36f0 func_001d36f0
#define func_001d3790 func_001d3790
#define func_001d37f0 func_001d37f0
#define func_001d3810 func_001d3810
#define func_001d3830 func_001d3830
#define func_001d38a0 func_001d38a0
#define func_001d38d0 func_001d38d0
#define func_001d39c0 func_001d39c0
#define func_001d3a30 func_001d3a30
#define func_001d3c10 func_001d3c10
#define func_001d3c40 func_001d3c40
#define func_001d3ce0 func_001d3ce0
#define func_001d40b0 func_001d40b0
#define func_001d40e0 func_001d40e0
#define func_001d4180 func_001d4180
#define func_001d4290 func_001d4290
#define func_001d43e0 func_001d43e0
void func_001cd8e0(void);

#endif
