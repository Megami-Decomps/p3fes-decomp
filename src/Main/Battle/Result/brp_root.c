#include "rw/rwplcore.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Main/OpEd/op_fade.h"





#include "Main/Battle/Result/br_res.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/brp_seq.h"
#include "Main/Battle/Result/br_data.h"
#include "Main/Battle/Result/brp_param.h"
#include "Main/Battle/Result/br_item.h"
#include "libc.h"
#include "Main/Battle/Data/datPersona.h"
#include "h_snd.h"

#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)

/* Retail helpers used by the opening/ending result state. */

extern void *datPersonaGetHeroPersonaById(u16 id);
extern void func_00272380(void);
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);
#define opTexW(resource, frame) \
    ((s32)sflPsel00260900((u32 *)(uintptr_t)(resource), (frame)))
#define opTexH(resource, frame) \
    ((s32)sflPsel00260920((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (sflPsel00260940((u32 *)(uintptr_t)(resource), (frame)))

#define OP_WORD(base, index) (((u32 *)(base))[index])
#define OP_ALLOC(size, flags) RwMalloc((size), (flags))









// FUN_00275520
void func_00275520(void)
{
    OpFadeSceneWork *work;
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    work = gBrpRootWork;
    func_00276c30();
    func_00272380();
    brResShutdown();
    func_00275a80();
    func_00276920();
    brpParamShutdown();
    kwlnTaskDestroyWithHierarchy(work->growTask);
    kwlnTaskDestroyWithHierarchy(work->growDrawTask);
    RwFree(work);
    gBrpRootWork = NULL;
}

// FUN_002755d0
void func_002755d0(const BrpSeqParam *param)
{
    OpFadeSceneWork *work;
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    work = gBrpRootWork;
    func_00275a90();
    func_00277070();
    func_00272400(param);
    func_00276d90();
    func_0010a370(3, "SOUND2\\EVENT\\EVE_530.ADX");
    work->flags |= 2;
    work->flags |= 1;
}

// FUN_00275670
u32 func_00275670(void)
{
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    return (gBrpRootWork)->flags & 1;
}

// FUN_002756c0
void* brpRootUpdatePersonaGrowTask(KwlnTask* task)
{
    OpFadeSceneWork *work;
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    work = gBrpRootWork;
    brResUpdate();
    brLvpnlUpdate();
    func_00272810();
    func_00276930();
    brpParamUpdate();
    if ((work->flags & 2) != 0 && func_00275370() == 0)
    {
        func_002753c0();
        work->flags &= ~2u;
    }
    if ((work->flags & 1) != 0 && func_002727c0() == 0)
        work->flags &= ~1u;
    return KWLNTASK_CONTINUE;
}

// FUN_002757A0
void* brpRootUpdatePersonaGrowDrawTask(KwlnTask* task)
{
    printf("%x\n",
                  rwGlobals.currCamera);
    brLvpnlDraw();
    brpParamDraw();
    return KWLNTASK_CONTINUE;
}

typedef struct
{
    u32 offset;
    u32 size;
} BrpResourceEntry;

typedef struct
{
    u8 unk0[4];
    u16 count;
    u16 pad6;
    BrpResourceEntry entries[3];
} BrpResourceHeader;

// FUN_002757e0
void func_002757e0(void *resource)
{
    BrpResourceHeader *header;
    u8 *data;
    s32 i;
    header = resource;
    data = resource;
    OP_MATCH_ASSERT(header->count == 3, 0xc9);
    for (i = 0; i < 3; i++)
    {
        switch (i)
        {
        case 0:
        {
            BrpResourceEntry *entry = header->entries;
            entry += i;
            brRes00234710(data + entry->offset, entry->size);
            break;
        }
        case 1:
        {
            brRes00234690(0, data + header->entries[i].offset);
            break;
        }
        case 2:
        {
            brRes00234690(1, data + header->entries[i].offset);
            break;
        }
        }
    }
}

// FUN_002758e0
void func_002758e0(struct KwlnTask *arg0, u16 arg1)
{
    u16 skills[14];
    s32 count;
    s32 i;
    void *persona;
    u16 *personaSkills;
    func_002769c0(arg0, arg1);
    func_00276ba0();
    persona = datPersonaGetHeroPersonaById(arg1);
    count = (s32)datPersonaCountValidSkills(persona);
    personaSkills = datPersonaGetSkills(persona);
    for (i = 0; i < count; i++)
        func_002791b0(personaSkills[i]);
    func_001fb1f0(persona, skills, &count);
    if (func_001fc230(persona) != 0)
    {
        func_00279330(skills[0]);
        brpParamSetUnlockedSkillLevel(func_001fc3c0(persona));
    }
    if (count > 1)
        brpParamSetUnlockedSkillIndex((u32)(count - 1));
    else
        brpParamSetUnlockedSkillIndex(0);
    {
        u32 stat;
        s32 statIndex;
        for (statIndex = 0; statIndex < 5; statIndex++)
        {
            stat = datPersonaGetTotalStat(persona, (u16)statIndex);
            brpParamSetStatNumber(statIndex, stat);
            brpParamSetStatValue(statIndex, stat);
            brpParamSetStatGain(statIndex, 0);
        }
    }
    func_00276d90();
}

// FUN_00275A70
void brLvpnlInit(BrLvpnlWork *work)
{
    work->flags = 0;
    gBrLvpnlWork = work;
}

// FUN_00275A80
void func_00275a80(void)
{
    gBrLvpnlWork = NULL;
}













