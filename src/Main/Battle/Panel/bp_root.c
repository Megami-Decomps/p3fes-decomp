#include "Main/Battle/Cmd/bp_rush.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Cmd/bp_dialog.h"
#include "nmCmdList.h"
#include "Main/Battle/Panel/bp_root.h"
#include "include_asm.h"
#include "Battle/battle.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Cmd/bcm_main.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "Main/Battle/Cmd/bsa_queries.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Main/Battle/Cmd/bpm_main.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
#include "Main/Battle/Cmd/bpd_main.h"
#include "Main/Battle/Panel/bp_persona.h"
#include "Main/OpEd/bp_select.h"
#include "Main/Battle/Panel/baus_main.h"
#include "Main/Social/gc_res.h"
#include "Main/Battle/Cmd/bse_main.h"
#include "Main/Social/bi_main.h"
#include "Main/Battle/Cmd/bpm_main.h"
#include "Main/Battle/Cmd/bpe_main.h"
#include "Main/Battle/Cmd/bai_main.h"
#include "Main/Battle/Cmd/bp_tut.h"
#include "Main/Battle/Cmd/bp_tuta.h"
#include "Main/Battle/Cmd/bpo_main.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Battle/btlUnit.h"

void basShutdown(void); // bas_main.c
void FUN_00215770();
void FUN_0021bb60();
void func_0021b940();
void bsaMainBeginAnalyze();
void FUN_00248500();
void bpRes0021bb00();
void basClearAnalyzePending(void); // bas_main.c
void FUN_0024cf00(s32 mode);
u32 baiMainIsActive(void);
u32 func_00242b80();
void FUN_00251f40(s32 mode);
void bpd00252e90();
void bpd00252ee0();
void bpDialog0025c110();
void bppMain0020edf0(void);
u32 baiMainIsActive(void);
void func_00209540(void);
void func_0023f540(void);
void func_002095a0(void);
void func_00243150(void);
void func_00242600(void*, u32);
void func_00242720(void*, u32);
void func_002453d0(s32);
u32 func_00207f70(void);
u32 func_00207fc0(void);
void func_0027bae0();










u32 FUN_002054C0(void);
u16 FUN_00205500(void);
u16 FUN_00205550(void);
u16 FUN_002055A0(void);

void datSetAiTactic(s16, s16);
const char* func_00171110(s16, s16);

void FUN_001ff890(void);
void FUN_001FFC60(void);
u32 bpRes0021bab0(void);
void func_0021bcb0(void);
void func_0021c7e0(void);
void func_0024c110(void);
void bpd00253410(void);
void func_002510d0(void);
void bpTutaUpdate(void);
u32 FUN_002053C0(void);
void FUN_00201B50(void);
void bpo00252060(void);
void func_002492b0(void);
u32 bpe00249600(void);
void func_00248620(void);
void func_0025c220(void);
void bpPersonaUpdate(void);
u32 func_00249130(void);
void FUN_001FFF40(void);

static KwlnTask* sBtlPanelTask; // 007ce2e4

void* bpRootUpdateBattlePanelTask(KwlnTask*);
void* bpRootUpdateBattlePanelDrawTask(KwlnTask*);
void FUN_00201730(void*);
void func_0023f480(void*);
void FUN_00248490(void*);
void FUN_0024a6c0(void*);
void FUN_0025bdf0(void*);
void FUN_00266eb0(void*);
void func_0027b5b0(void*);
void bppMain0020ed70(void);
void FUN_0025cf20(void);
void bpRootDestroyTask(KwlnTask*);
// FUN_001fd630
KwlnTask* bpRootCreateTasks(KwlnTask* parent)
{
    KwlnTask* task;
    BpRootWork* workData;
    KwlnTask* drawTask;

    workData = RwMalloc(sizeof(*workData), 0x40000);
    workData->flags = 0;
    workData->unk_04 = 0;
    task = kwlnTaskCreateWithAutoPriority(parent, 10, "battle panel",
                                          bpRootUpdateBattlePanelTask, bpRootDestroyTask,
                                          workData);
    drawTask = kwlnTaskInitEx("battle panel draw", 0x106f, 1, 2,
                              bpRootUpdateBattlePanelDrawTask, NULL, workData);
    workData->drawTask = drawTask;
    kwlnTaskAddChild(task, drawTask);
    sBtlPanelTask = task;
    func_00208ad0(workData->autoSupport);
    FUN_00201730(workData->command);
    bppMain0020ed50(&workData->personaMenu);
    bsaMain0020fe20(&workData->analyze);
    bseInit(&workData->selection);
    func_0021b920(&workData->selectionEffect);
    func_0023f480(workData->information);
    FUN_00242c40(&workData->battleCommand);
    FUN_00248490(workData->messagePanel);
    bpe00249240(&workData->extraPanel);
    FUN_0024a6c0(workData->statusList);
    FUN_0024c100(&workData->resultResources);
    bpTut00251050(&workData->tutWork);
    bpTutaInit(&workData->tutaWork);
    bpo00251f20(&workData->tutorialAdvance);
    bpd00252e60(&workData->operation);
    FUN_0025bdf0(workData->counter);
    FUN_0025cf00(&workData->dialog);
    FUN_00266eb0(workData->persona);
    func_0027b5b0(workData->endScreen);
    bppMain0020ed70();
    FUN_0025cf20();
    return task;
}

// FUN_001FD890
void* bpRootUpdateBattlePanelTask(KwlnTask* task)
{
    BpRootWork* work;
    u32 battleFlags;

    work = task->workData;
    func_0021bcb0();
    func_0024c110();
    bpRushUpdate();
    if (work->flags & 0x400) {
        if (bpRes0021bab0() == 0) {
            bpd00253410();
            work->flags &= ~0x400;
        } else {
            return NULL;
        }
    }
    battleFlags = gBtl->flags;
    if ((battleFlags & 0x80) && !(battleFlags & 0x800)) {
        return NULL;
    }
    bsaMain00210d90(&work->analyze);
    func_002510d0();
    bpTutaUpdate();
    if (work->flags & 4) {
        FUN_001FFF40();
        if ((FUN_002053C0() != 0) && (~work->flags & 8)) {
            FUN_00201B50();
            work->flags |= 8;
        }
    }
    bppMain0020edf0();
    if ((work->flags & 0x8000) && (baiMainIsActive() == 0)) {
        func_0021c7e0();
        work->flags &= ~0x8000;
    }
    bpo00252060();
    func_002492b0();
    if ((work->flags & 0x1000) && (bpe00249600() == 0)) {
        work->flags &= ~0x1000;
    }
    func_00248620();
    bpcUpdate();
    func_0025c220();
    bpPersonaUpdate();
    func_0027b610();
    if ((work->flags & 0x10000) && (func_00249130() == 0) && (work->flags & 0x20000)) {
        bpcClearFlag80();
        work->flags &= ~0x20000;
    }
    return NULL;
}


// FUN_001FDAC0
void* bpRootUpdateBattlePanelDrawTask(KwlnTask* task)
{
    BpRootWork* work;
    Battle* misc;
    u32 flags;

    work = (BpRootWork*)task->workData;
    misc = (Battle*)gBtl;
    if ((misc->flags & 0x80) && !(misc->flags & 0x800))
    {
        return NULL;
    }
    bsaMain00213e80(&work->analyze);
    FUN_00252f30();
    func_00209540();
    func_0023f540();
    FUN_0024cca0();
    func_002095a0();
    FUN_002532b0();
    flags = work->flags;
    if ((flags & 4) && ((~flags & 0x20) != 0))
    {
        FUN_002016B0();
    }
    bppMain0020f260();
    if ((~work->flags & 0x40000) != 0)
    {
        func_00243150();
    }
    func_00241910();
    FUN_00248bb0();
    FUN_002520f0();
    FUN_0025c9c0();
    bpRushDraw();
    func_0027b880();
    return NULL;
}

// FUN_001fdbe0
void bpRootDestroyTask(KwlnTask* btlPanelTask)
{
    bpRootDestroy(btlPanelTask);
}

// FUN_001fdc00
void bpRootDestroy(KwlnTask* btlPanelTask)
{
    u32* workData;

    workData = (u32*)btlPanelTask->workData;
    K_ASSERT((~*workData & 0x400) != 0, 0x182);
    bpPersonaShutdown();
    FUN_0025cf10();
    bpDialog0025be00();
    FUN_00252e80();
    bpo00251f30();
    FUN_002484a0();
    FUN_00251060();
    bseShutdown();
    basShutdown();
    bpe00249250();
    FUN_00242c60();
    func_0023f500();
    func_00208b20();
    FUN_00201780();
    bppMain0020edc0();
    FUN_00215770(workData + 0x466c);
    FUN_0021bb60(workData + 0x7023);
    func_0027b5d0();
    sBtlPanelTask = NULL;
    RwFree(btlPanelTask->workData);
}


// FUN_001fdd20
void bpRoot001fdd20(void)
{
    bppMain0020f3b0();
}


// FUN_001fdd40
void bpRoot001fdd40(void)
{
    bppMain0020f570();
}


// FUN_001fdd60
void bpRoot001fdd60(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    FUN_001ff890();
    *flags |= 4;
}


// FUN_001FDDA0
void FUN_001FDDA0(void)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    FUN_001FFC60();
    work->flags &= ~4u;
    work->flags &= ~8u;
}


// FUN_001FDDF0
u32 FUN_001FDDF0(void)
{
    u32 flags;

    flags = ((BpRootWork*)sBtlPanelTask->workData)->flags;
    if (flags & 4)
    {
        if (flags & 0x200)
        {
            K_ASSERT(~flags & 8, 0x1c4);
            return 1;
        }
        if (flags & 0x2000)
        {
            K_ASSERT(~flags & 8, 0x1c9);
            return 1;
        }
        return flags & 8;
    }
    K_ASSERT(0, 0x1d3);
    return 0;
}


// FUN_001fdec0
void bpRoot001fdec0(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    FUN_00201D10();
    FUN_00205410();
    *flags &= ~8;
}

// FUN_001FDF10
void FUN_001FDF10(void* out)
{
    BpRootCommandResult* result;
    BpRootWork* work;
    u32 mode;
    u16 value;

    result = (BpRootCommandResult*)out;
    work = (BpRootWork*)sBtlPanelTask->workData;
    K_ASSERT((work->flags & 4) != 0, 0x1e9);
    result->flags = 0;
    if (work->flags & 0x2000)
    {
        result->state = 10;
        result->unitId = work->analyzeUnitId;
        return;
    }
    if (work->flags & 0x200)
    {
        result->state = 4;
        mode = work->mode;
        switch (mode)
        {
        case 0:
            result->flags |= 1;
            result->value1 = 0;
            return;
        case 1:
            result->flags |= 2;
            result->value1 = 0x144;
            return;
        default:
            K_ASSERT(0, 0x200);
            break;
        }
        return;
    }
    if (func_00207f70())
    {
        result->state = 13;
        return;
    }
    if (func_00207fc0())
    {
        result->state = 7;
        return;
    }
    mode = FUN_002054C0();
    switch (mode)
    {
    case 0:
        result->state = 1;
        break;
    case 1:
        result->state = 2;
        value = FUN_00205500();
        result->value1 = value;
        break;
    case 2:
        result->state = 3;
        value = FUN_00205550();
        result->value0 = value;
        break;
    case 4:
        result->state = 5;
        value = FUN_002055A0();
        result->value2 = value;
        break;
    case 5:
        result->state = 6;
        break;
    case 6:
        result->state = 7;
        break;
    default:
        K_ASSERT(0, 0x229);
        break;
    }
}


// FUN_001fe120
void bpRoot001fe120(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    if (*flags & 4)
    {
        FUN_00201C30();
        *flags |= 0x40000;
        bppMain0020fc40();
        func_002085e0();
    }
    func_00208b30();
    *flags |= 0x10;
}


// FUN_001fe1a0
void bpRoot001fe1a0(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    if (*flags & 4)
    {
        FUN_00201E00();
        *flags &= ~0x40000;
        bppMain0020fc90();
        func_00208630();
    }
    func_002094f0();
    *flags &= ~0x10;
}


// FUN_001FE220
u32 FUN_001FE220(void)
{
    BpRootWork* work;
    u32 result;

    work = (BpRootWork*)sBtlPanelTask->workData;
    result = bcmIsCommandInputReady() != 0;
    if (!result)
    {
        result = (work->flags & 0x10000) != 0;
    }
    return result;
}


// FUN_001fe270
void bpRoot001fe270(u32 unitId)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    bppMain0020fce0();
    func_00208680();
    bsaMainBeginAnalyze(&work->analyze, 0, unitId);
    work->flags |= 0x100;
}


// FUN_001fe2e0
void bpRoot001fe2e0(u32 unitId)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    bppMain0020fce0();
    func_00208680();
    bsaMainBeginAnalyze(&work->analyze, 1, unitId);
    work->flags |= 0x100;
}


// FUN_001fe350
void bpRoot001fe350(void)
{
    BpRootWork* work;

    work = sBtlPanelTask->workData;
    bppMain0020fd30();
    func_002086d0();
    bsaMain00210d60(&work->analyze);
    work->flags &= ~0x100;
}


// FUN_001fe3b0
void bpRoot001fe3b0(u32 arg)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    K_ASSERT(work->flags & 0x200, 0x28c);
    work->flags &= ~0x200;
    bseCompleteSelection(arg);
}


// FUN_001fe430
void bpRoot001fe430(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & 0x200, 0x29a);
    *flags &= ~0x200;
    bseCancelSelection();
}


// FUN_001fe4a0. Battle command menu's analyze request (bas_main.c) was serviced
void bpRootCompleteAnalyze(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & 0x2000, 0x2a8);
    *flags &= ~0x2000;
    basClearAnalyzePending();
}

// FUN_001fe510
void bpRoot001fe510(u32 mode)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    K_ASSERT(work->flags & 4, 0x2b1);
    work->flags |= 0x200;
    work->mode = mode;
}

// FUN_001fe580. Request the enemy analyze page (from bas_main.c)
void bpRootRequestAnalyze(u32 unitId)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & 4, 0x2ba);
    *flags |= 0x2000;
    flags[4] = unitId;
}


// FUN_001fe5f0
void bpRoot001fe5f0(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    func_0021b940();
    *flags |= 0x400;
}


// FUN_001fe630
u32 bpRoot001fe630(void)
{
    return ((BpRootWork*)sBtlPanelTask->workData)->flags & 0x400;
}


// FUN_001FE650
void FUN_001FE650(void* descriptor)
{
    BpRootEffectDesc* desc;
    void* resource;
    s32 level;

    desc = (BpRootEffectDesc*)descriptor;
    K_ASSERT(btlUnitFindFromId(desc->unitId) != NULL, 0x2d5);
    if (func_00242a60() == 0)
    {
        return;
    }
    resource = func_00242260();
    if (desc->flags & 1) func_00242320(resource, 0);
    else if (desc->flags & 2) func_00242320(resource, 1);
    else if (desc->flags & 4) func_00242320(resource, 3);
    else if (desc->flags & 8) func_00242320(resource, 2);
    func_00242a50(resource, desc->unitId);
    if (desc->flags & 0x10) func_00242600(resource, desc->value0);
    if (desc->flags & 0x20) func_00242720(resource, desc->value1);
    if (desc->flags & 0x40) func_00242a30(resource);
    level = desc->level;
    if (level > 1)
    {
        func_00242c20(resource, desc->countArg, level);
    }
    func_00242540(resource);
}


// FUN_001fe7f0
void bpRoot001fe7f0(u32 unitId)
{
    bpcAddSelectedUnit(unitId);
}


// FUN_001FE810
void FUN_001FE810(s32 id)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    if (id == -1)
    {
        func_002453d0(0);
        func_002441b0(1);
        work->flags |= 0x10000;
    }
    else
    {
        func_002453d0((u16)id);
        func_002441b0(0);
        work->flags |= 0x10000;
    }
    if (id == 0x14f || id == 0x144)
    {
        func_00208680();
    }
}


// FUN_001fe8d0
void bpRoot001fe8d0(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    FUN_002449d0();
    func_002086d0();
    *flags &= ~0x10000;
}


// FUN_001fe920
void bpRoot001fe920(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    FUN_00244a00();
    func_002086d0();
    *flags &= ~0x10000;
}


// FUN_001fe970
void bpRoot001fe970(u32 unitId)
{
    bpcSelectUnit(unitId);
}


// FUN_001fe990
u32 bpRoot001fe990(void)
{
    return bpcGetSelectedUnitId();
}


// FUN_001fe9b0
void bpRoot001fe9b0(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    FUN_00248500();
    if (*flags & 0x10000)
    {
        FUN_00245e00();
        *flags |= 0x20000;
    }
}


// FUN_001fea10
void bpRoot001fea10(s32 handle, s32 recordIndex)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    func_00248580(handle, recordIndex);
    if (*flags & 0x10000)
    {
        FUN_00245e00();
        *flags |= 0x20000;
    }
}


// FUN_001fea70
void bpRoot001fea70(void)
{
    bpmUpdate();
}


// FUN_001fea90
u32 bpRoot001fea90(void)
{
    return bcmIsCurrentUnitTutorialPending();
}


// FUN_001FEAB0
void FUN_001FEAB0(void)
{
    u16* values;
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    values = (u16*)FUN_0030c0c0();
    K_ASSERT(values != NULL, 0x371);
    func_00249420(values[0], values[1], values[2]);
    work->flags |= 0x1000;
}


// FUN_001feb30
u32 bpRoot001feb30(void)
{
    return ((BpRootWork*)sBtlPanelTask->workData)->flags & 0x1000;
}


// FUN_001feb50
s32 bpRoot001feb50(u32 unitId)
{
    return func_00242ae0(unitId);
}


// FUN_001feb70
u32 bpRoot001feb70(void)
{
    BpRootWork* work = sBtlPanelTask->workData;
    return bsaMainIsActive(&work->analyze);
}


// FUN_001febb0
u32 bpRoot001febb0(void)
{
    BpRootWork* work = sBtlPanelTask->workData;
    return bsaMainIsTransitioning(&work->analyze);
}


// FUN_001febf0
void bpRoot001febf0(s32 mode)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    work->mode33310 = mode;
    work->flags |= 0x4000;
    bpRes0021bb00();
}


// FUN_001fec30
u32 bpRoot001fec30(void)
{
    return func_0021bb50();
}


// FUN_001fec50
void bpRoot001fec50(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & 0x4000, 0x3ac);
    FUN_0024cf00(flags[0xccc4]);
    *flags |= 0x8000;
}


// FUN_001fecc0
u32 bpRoot001fecc0(void)
{
    baiMainIsActive();
}


// FUN_001fece0
void bpRoot001fece0(void)
{
    FUN_002079C0();
}


// FUN_001fed00
void bpRoot001fed00(void)
{
    bcm00207bf0();
}

// FUN_001fed20
void bpRoot001fed20(void)
{
    bcm00207a10();
}


// FUN_001fed40
void bpRoot001fed40(void)
{
    func_00207c40();
}


// FUN_001fed60
void bpRoot001fed60(void)
{
    FUN_00207A60();
}


// FUN_001fed80
void bpRoot001fed80(void)
{
    func_00207c90();
}


// FUN_001feda0
void bpRoot001feda0(void)
{
    FUN_00207AB0();
}


// FUN_001fedc0
void bpRoot001fedc0(void)
{
    func_00207ce0();
}


// FUN_001fede0
void bpRoot001fede0(void)
{
    FUN_00207B00();
}


// FUN_001fee00
void bpRoot001fee00(void)
{
    func_00207d30();
}


// FUN_001fee20
void bpRoot001fee20(void)
{
    FUN_00207B50();
}


// FUN_001fee40
void bpRoot001fee40(void)
{
    func_00207d80();
}

// FUN_001fee60
void bpRoot001fee60(void)
{
    FUN_00207BA0();
}

// FUN_001fee80
void bpRoot001fee80(void)
{
    func_00207dd0();
}


// FUN_001feea0
void bpRoot001feea0(s16 pcId)
{
    bppMain0020f9a0(pcId);
}


// FUN_001FEEC0
u32 FUN_001FEEC0(void)
{
    u32 result;

    result = bcmIsCurrentUnitTutorialPending() != 0;
    if (!result)
    {
        result = bcmIsTacticsTutorialPending() != 0;
    }
    if (!result)
    {
        result = bcmCanStartBasicTutorial() != 0;
    }
    return result;
}


// FUN_001fef10
u32 bpRoot001fef10(u32 unitId, RwV2d* screenPosition)
{
    return func_00242b80(unitId, screenPosition);
}


// FUN_001fef30
void bpRoot001fef30(s32 mode)
{
    FUN_00251f40(mode);
}

// FUN_001fef50
void bpRoot001fef50(void)
{
    bpd00252e90();
}





/* Removing this loses FUN_00201880 (MATCH nd0 -> MISMATCH nd307) - measured W161. */





























/* Removing this loses FUN_00204480 (MATCH nd0 -> MISMATCH nd341) - measured W308. */



















/* Removing this loses FUN_002063F0 (MATCH nd0 -> MISMATCH nd128) - measured W308. */

















// FUN_001fef70
void bpRoot001fef70(void)
{
    bpd00252ee0();
}

// FUN_001FEF90
void FUN_001FEF90(u32 id)
{
    u32 first;
    u32 second;
    u32 third;

    switch ((u16)id)
    {
    case 2:
        first = 0xe3; second = 0xe4; third = 0xe5;
        break;
    case 3:
        if (datGetFlag(0xdf) == 0)
        {
            first = 0xe6;
        }
        else
        {
            first = 0xe7;
        }
        second = 0xe8; third = 0xe9;
        break;
    case 4:
        first = 0xea; second = 0xeb; third = 0xec;
        break;
    case 5:
        first = 0xed; second = 0xee; third = 0xef;
        break;
    case 7:
        first = 0xf0; second = 0xf1; third = 0xf2;
        break;
    case 8:
        first = 0xf3; second = 0xf4; third = 0xf5;
        break;
    case 9:
        if (datGetScenarioMode() == 0)
        {
            first = 0xf6; second = 0xf7; third = 0xf8;
        }
        else
        {
            first = 0xfc; second = 0xfd; third = 0xfe;
        }
        break;
    case 10:
        first = 0xf9; second = 0xfa; third = 0xfb;
        break;
    default:
        K_ASSERT(0, 0x468);
        break;
    }
    FUN_0025be60(first, second, third);
}

// FUN_001ff100
u32 bpRoot001ff100(void)
{
    return bpDialog0025c190();
}

// FUN_001ff120
u32 bpRoot001ff120(void)
{
    return bpDialog0025c1e0();
}

// FUN_001ff140
void bpRoot001ff140(void)
{
    bpDialog0025c110();
}

// FUN_001FF160
void FUN_001FF160(u32 id)
{
    u32 first;
    u32 second;
    u32 third;

    switch ((u16)id)
    {
    case 2:
        first = 0xff; second = 0x100; third = 0x101;
        break;
    case 3:
        first = 0x102; second = 0x103; third = 0x104;
        break;
    case 4:
        first = 0x105; second = 0x106; third = 0x107;
        break;
    case 5:
        first = 0x108; second = 0x109; third = 0x10a;
        break;
    case 7:
        first = 0x10b; second = 0x10c; third = 0x10d;
        break;
    case 8:
        first = 0x10e; second = 0x10f; third = 0x110;
        break;
    case 9:
        if (datGetScenarioMode() == 0)
        {
            first = 0x111; second = 0x112; third = 0x113;
        }
        else
        {
            first = 0x117; second = 0x118; third = 0x119;
        }
        break;
    case 10:
        first = 0x114; second = 0x115; third = 0x116;
        break;
    default:
        K_ASSERT(0, 0x4be);
        break;
    }
    FUN_0025be60(first, second, third);
}

 
// FUN_001ff2b0
u32 bpRoot001ff2b0(void)
{
    return bpDialog0025c190();
}

// FUN_001ff2d0
u32 bpRoot001ff2d0(void)
{
    return bpDialog0025c1e0();
}

// FUN_001ff2f0
void bpRoot001ff2f0(void)
{
    bpDialog0025c110();
}


// FUN_001ff310
void bpRoot001ff310()
{
    bpRushShowSpinner();
}

// FUN_001ff330
void bpRoot001ff330()
{
    bpRushHideSpinner();
}

// FUN_001ff350
void bpRoot001ff350(void)
{
    bpRushRequestSecondaryHide();
}

// FUN_001FF370
void FUN_001FF370(void)
{
    bpRushClearSecondaryHideRequest();
}

// FUN_001FF390
void FUN_001FF390(void)
{
    bppMain0020fd80();
}

// FUN_001FF3B0
void FUN_001FF3B0(void)
{
    bppMain0020fdd0();
}

// FUN_001FF3D0
void FUN_001FF3D0(void)
{
    func_0027b9f0();
}

// FUN_001FF3F0
void FUN_001FF3F0(void)
{
    func_0027ba90();
}

// FUN_001FF410
void FUN_001FF410(void)
{
    func_0027bae0();
}






