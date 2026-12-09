#include "Kosaka/k_sequence.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_data.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"

#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_fldFilter.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_fldCamera.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/g_data.h"
#include "h_cdvd.h"
#include "temporary.h"
typedef u8 undefined1;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef struct FldrcColor
{
    f32 value[3];
} __attribute__((packed)) FldrcColor;
typedef u32 (*KFldTaskUpdateFunc)(u32 task);
typedef void (*KFldTaskDestroyFunc)(u32 task);
extern u32 FUN_001ba5f0(u32 parentTask, u16 majorId, u16 minorId,
                        u16 param4, s16 param5, s16 param6, u32 flags,
                        u8 param8, u8 param9, s16 param10,
                        s32 param11, s32 param12, s32 param13, s32 param14);
extern u32 func_001a02c0(void);
extern u32 K_FldCamera_ReadCmr(HCdvd* request, RwMatrix* matrix, f32* fov,
                         u32* type, RwV3d* posOffset, f32* xzDeadZone,
                         f32* yDeadZone);
typedef struct FldrcCloneRecord
{
    u32 words[6];
} FldrcCloneRecord;




// This field-root task creator has no recovered canonical name; see k_field.c.
KwlnTask* func_001ba5f0(KwlnTask* parentTask, u16 majorId, u16 minorId,
                        u16 fieldParam4, u16 fieldParam5, u16 fieldParam6, u32 flags,
                        u8 fieldParam8, u8 fieldParam9, s16 fieldParam10,
                        s32 eventId, s32 variantId, s32 subVariantId, s32 useAllocatedTables);

// 28-byte ADMINI_SEQ_FIELD2 payload.  The first 12 bytes are not read by this callback.
typedef struct
{
    u8 unused[0x0c];
    s32 eventId;     // 0x0c. Event id: func_001ba5f0's param eventId, evtPMFileReaderCreateTask's eventId
    s32 variantId;   // 0x10. Variant id: evtPMFileReaderCreateTask's variantId
    s32 subVariantId; // 0x14. Sub-variant id: evtPMFileReaderCreateTask's subVariantId
} SeqField2;

// FUN_001b77b0
void K_Seq_CallField(s32 isRestored, void* seqData)
{
    const s16* params;
    u32* field;
    u32 task;

    params = (const s16*)seqData;
    if (((const u16*)params)[0] == 0)
    {
        K_Assert("k_sequence.c", 0x58);
    }
    task = FUN_001ba5f0(0, ((const u16*)params)[0],
                        ((const u16*)params)[1], ((const u16*)params)[2],
                        params[3], params[4], 0, 6, 0x80, 0,
                        -1, -1, -1, -1);
    field = (u32*)K_Field_Get();
    *field = task;
}

// FUN_001b7850
s32 K_Seq_ExitField(void)
{
    if (K_Field_Get()->rootTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(K_Field_Get()->rootTask);

        K_Field_Get()->rootTask = NULL;
    }

    return 0;
}

// FUN_001b78a0
s32 K_Seq_CheckField(void)
{
    if (kwlnTaskExists(K_Field_Get()->rootTask) == true)
    {
        return false;
    }

    K_Field_Get()->rootTask = NULL;

    return true;
}

// FUN_001b7900
void K_Seq_CallField2(s32 isRestored, void* seqData)
{
    SeqField2* fieldData;

    fieldData = (SeqField2*)seqData;
    K_ASSERT(fieldData->eventId != 0, 0x91);

    K_Field_Get()->rootTask = func_001ba5f0(NULL,
                                            0, 0, 0, 0, 0,
                                            0, 0, 0, 0,
                                            fieldData->eventId,
                                            fieldData->variantId,
                                            fieldData->subVariantId,
                                            0);
}

// FUN_001b79a0
s32 K_Seq_ExitField2(void)
{
    if (K_Field_Get()->rootTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(K_Field_Get()->rootTask);
        K_Field_Get()->rootTask = NULL;
    }

    return 0;
}

// FUN_001b79f0
s32 K_Seq_CheckField2(void)
{
    if (kwlnTaskExists(K_Field_Get()->rootTask) == true)
    {
        return false;
    }

    K_Field_Get()->rootTask = NULL;
    return true;
}

// FUN_001b7a50
void K_Seq_CallDungeon(s32 isRestored, void* seqData)
{
    SeqDungeon* seq = (SeqDungeon*)seqData;

    gDungeonTask = K_FldDungeon_CreateTask(NULL, seq->floor, seq->unk_04);
}

// FUN_001b7a90
s32 K_Seq_ExitDungeon(void)
{
    if (gDungeonTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(gDungeonTask);
    }

    return 0;
}

/* K_Field_Get aliases to prevent CSE/write-sinking from folding repeated calls. */

/* Retail field-resource callbacks use fixed-width aliases in the original EE build. */

/* Unrecovered engine entry points are kept typed at the ABI boundary. */













/*
 * Reconstructed field resource selection and FPC registration paths from
 * the retail call/store sequence; duplicated K_Field_Get accesses and the
 * secondary pack path are intentional. Branch/register layout still differs
 * from retail in the large dispatch prologue.
 */
#pragma opt_loop_invariants off
/*
 * Retail keeps the field resource table as direct archive pointers.
 * The initialization phases therefore store and pass those pointers directly,
 * rather than treating each table entry as a wrapper with an a44 member.
 * Archive readiness and destruction are inlined to preserve the retail calls.
 */





// FUN_001b7ac0
s32 K_Seq_CheckDungeon(void)
{
    if (kwlnTaskExists(gDungeonTask) == true)
    {
        return false;
    }

    gDungeonTask = NULL;

    return true;
}





#pragma opt_loop_invariants reset
