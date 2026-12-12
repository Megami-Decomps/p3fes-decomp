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
#include "hsndIds.h"

#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)

/* Retail helpers used by the opening/ending result state. */

extern void *datPersonaGetHeroPersonaById(u16 personaId);
extern void brpSeqShutdown(void);
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);
#define opTexW(resource, frame) \
    ((s32)maestroBlobGetEntryWidth((u32 *)(uintptr_t)(resource), (frame)))
#define opTexH(resource, frame) \
    ((s32)maestroBlobGetEntryHeight((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (maestroBlobGetEntryRaster((u32 *)(uintptr_t)(resource), (frame)))

#define OP_WORD(base, index) (((u32 *)(base))[index])
#define OP_ALLOC(size, flags) RwMalloc((size), (flags))









// FUN_00275520
void brpRootDestroy(void)
{
    BrpRootWork *work;
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    work = gBrpRootWork;
    brpPersonaClearStateBit2();
    brpSeqShutdown();
    brResShutdown();
    brLvpnlShutdown();
    brpPersonaShutdown();
    brpParamShutdown();
    kwlnTaskDestroyWithHierarchy(work->growTask);
    kwlnTaskDestroyWithHierarchy(work->growDrawTask);
    RwFree(work);
    gBrpRootWork = NULL;
}

// Provisional name: ran 10 times in the Velvet Room fusion routes, only while task `persona grow` exists, each within 3 flips after a Cross press: it is called several times within one grow display (once per persona step: fclCombine.c:1164 passes levelUpScene.param), so it starts a sequence step (level panel, brpSeqStart, param panel, EVE_530.ADX), not the display once
// FUN_002755d0
void brpRootStart(const BrpSeqParam *param)
{
    BrpRootWork *work;
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    work = gBrpRootWork;
    brLvpnlCreate();
    brpParamReleaseTexts();
    brpSeqStart(param);
    brpParamCreate();
    H_Snd_PlayFile(HSND_CHANNEL_EVENT_ADX, "SOUND2\\EVENT\\EVE_530.ADX");
    work->flags |= BRP_ROOT_LEVEL_MESSAGE_PENDING;
    work->flags |= BRP_ROOT_RUNNING;
}

// FUN_00275670
u32 brpRootIsGrowSequenceRunning(void)
{
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    return (gBrpRootWork)->flags & BRP_ROOT_RUNNING;
}

// FUN_002756c0
void* brpRootUpdatePersonaGrowTask(KwlnTask* task)
{
    BrpRootWork *work;
    OP_MATCH_ASSERT(gBrpRootWork != NULL, 0x46);
    work = gBrpRootWork;
    brResUpdate();
    brLvpnlUpdate();
    brpSeqUpdate();
    brpPersonaUpdate();
    brpParamUpdate();
    if ((work->flags & BRP_ROOT_LEVEL_MESSAGE_PENDING) != 0 && brpSeqIsPortraitPending() == 0)
    {
        brpSeqStartLevelUpMessage();
        work->flags &= ~2u;
    }
    if ((work->flags & BRP_ROOT_RUNNING) != 0 && brpSeqIsRunning() == 0)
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

/* Validate a persona-grow resource pack (count must be 3) and hand its entries to the result resource module: entry 0
 * is copied (brResCopyData), entries 1 and 2 are the two icon textures (brResSetIconTexture slot 0 / 1). */
// Provisional name: hands the three entries of a resource pack to brResCopyData / brResSetIconTexture; 'persona grow' driver reading; ran in vfuse/vspec only
// FUN_002757e0
void brpRootLoadResources(BrpResourceHeader* resource)
{
    BrpResourceHeader *header;
    u8 *data;
    s32 i;
    header = resource;
    data = (u8*)resource;
    OP_MATCH_ASSERT(header->count == 3, 0xc9);
    for (i = 0; i < 3; i++)
    {
        switch (i)
        {
        case 0:
        {
            BrpResourceEntry *entry = header->entries;
            entry += i;
            brResCopyData(data + entry->offset, entry->size);
            break;
        }
        case 1:
        {
            brResSetIconTexture(0, data + header->entries[i].offset);
            break;
        }
        case 2:
        {
            brResSetIconTexture(1, data + header->entries[i].offset);
            break;
        }
        }
    }
}

/* Set up the persona-grow display for persona `personaId` under task `statusTask`: open the persona model, add the persona's
 * skills to the skill list, show the next unknown skill and the level it unlocks at, set the five stats (value,
 * number, gain 0) and build the parameter panel. */
// Provisional name: runev2p-bab (FORCED reachability only): patched to ret the panel body is absent and the run crashed after 17 of 29 shots, so the function is needed for the growth display, but the ablation is not clean (later calls use its state) and which of its parts (persona model, skill rows, next skill, stats) shows is not separated
// FUN_002758e0
void brpRootSetupPersonaDisplay(struct KwlnTask *statusTask, u16 personaId)
{
    u16 skills[14];
    s32 count;
    s32 i;
    void *persona;
    u16 *personaSkills;
    brpPersonaOpen(statusTask, personaId);
    brpPersonaSetStateBit2();
    persona = datPersonaGetHeroPersonaById(personaId);
    count = (s32)datPersonaCountValidSkills(persona);
    personaSkills = datPersonaGetSkills(persona);
    for (i = 0; i < count; i++)
        brpParamAddSkillText(personaSkills[i]);
    brDataGetUpcomingSkills(persona, skills, &count);
    if (brDataHasUpcomingSkill(persona) != 0)
    {
        brpParamSetLabel(skills[0]);
        brpParamSetUnlockedSkillLevel(brDataGetNextSkillLevel(persona));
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
    brpParamCreate();
}















