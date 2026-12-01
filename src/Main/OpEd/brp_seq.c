#include "Main/OpEd/op_fade.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "nmCmdList.h"
#include "Main/Battle/Result/br_lvpnl.h"
#include "Main/OpEd/brp_seq.h"
#include "Main/Battle/Result/brp_param.h"
#include "Main/Battle/Result/brp_birth.h"
#include "Main/Battle/Data/datCalc.h"
#include "h_fade.h"
#include "Main/Battle/Result/br_item.h"




typedef void (*OpFadeSetRenderState)(u32 state, u32 value);
typedef void (*OpFadeRenderQuad)(void* quad, u32 layer, u32 group, u32 pass, u32 blend);




#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
extern void func_0024b8a0(void);
extern void func_0024a7f0(void);
extern void func_0024a870(void);
extern void func_0024ac90(void);
extern u32 func_00276cc0(void);
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);
extern void sdkSndStartStream(s32, s32, s32, s32);
extern void sdkSndStartStream(s32, s32, s32, s32);
extern DatPersonaWork* FUN_001749a0(u16);
extern void FUN_00176100(DatPersonaWork*, u8*);
extern void FUN_00175ce0(DatPersonaWork*, u8*);
extern void func_001fb4b0(u8*, s32, s32, u8, u8*, u8*);
extern u8* FUN_00275050(s32);
extern s32 func_00274f00(void);
extern u32 func_002741f0(void);
extern const char* PTR_s_Strength_0068ed70[];
extern u32 gp0xffff97d0;
extern void sprintf(void*, ...);
extern u32 func_001828d0(s16 id, DatEquipment* out);
/* Unprototyped: retail passes the halfword persona id zero-extended (lhu) to these two, while their definitions take an s16. */
extern u16 func_001fb560();
extern u32 func_001fba70();
void brpSeq00273980(void);
void brpSeq00273c00(void);
void brpSeq00273c70(void);
void func_00273800(void);
void func_00273a10(void);
void func_00273b30(void);
void func_00273d50(void);
void brpSeq00273e10(void);
void func_00273e90(void);
void func_00274030(void);
void func_00274100(void);
u32 func_002741f0(void);
void func_002743a0(void);
void func_002743e0(void*, s32*);
void func_00274590(void);
void func_00274c00(void);
u32 func_00274d40(void);
u32 func_00274d90(void);
u32 func_00274e10(void);
s32 func_00274e90(void);
#include "Main/OpEd/op_fade_mid.h"
#include "rw/rprandom.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Main/Battle/Result/br_res.h"
#include "h_pad.h"
typedef int (*code)(...);
#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)
extern void func_00272330(void *task);
extern void printf(const void *message, ...);
#define opTexW(resource, frame) \
    ((s32)sflPsel00260900((u32 *)(uintptr_t)(resource), (frame)))
#define opTexH(resource, frame) \
    ((s32)sflPsel00260920((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (sflPsel00260940((u32 *)(uintptr_t)(resource), (frame)))

#define OP_ALLOC(size, flags) RwMalloc((size), (flags))


// FUN_00272330
void brpSeqInit(BrpSeqWork *work)
{
    K_ASSERT(gBrpSeqWork == NULL, 0xb7);
    work->flags = 0;
    gBrpSeqWork = work;
}

// FUN_00272380
void func_00272380(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((work->flags & 0x80) != 0)
        FUN_003c77a0();
    K_ASSERT(gBrpSeqWork != NULL, 0xc8);
    gBrpSeqWork = NULL;
}

// FUN_00272400 NONMATCHING
void func_00272400(const BrpSeqParam *param)
{
    // Residual: nd 15, 6 edit instructions (operand order only). Retail computes work + i (base first: addu $s1, offset) once per row access and loads the row field at a displacement from it (lhu 0x60($v1) for the initial skills, lbu 0x5a for the stat gains, 0x1c4 + 8 * i for the unlocked skill rows), the shape of ((BrpSeqWork*)((u8*)work + i))->field: byte-offset pointer arithmetic, which was the matching form (0 edits) and is banned.
    // Tried, all nd 15 / 6 edits: work->initialSkills[i], *(work->initialSkills + i), (work->unlockedSkills + i)->skillId, in every combination of the three rows. A later pass could try a row struct whose stride equals the shift, or a table whose index is genuinely a byte offset if retail's data supports it.
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 skillIndex;
    s32 i;
    s32 resultCount;
    s32 resultIndex;
    DatPersonaLearnEntry *entry;
    const DatPersonaTableEntry *tableEntry;
    DatPersonaWork *persona;
    s32 difference;
    u32 levelDiff;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT((~work->flags & 1) != 0, 0xd6);
    K_ASSERT((~work->flags & 2) != 0, 0xd7);
    K_ASSERT((~work->flags & 0x10) != 0, 0xd8);
    K_ASSERT((~work->flags & 0x20) != 0, 0xd9);

    work->flags &= ~4u;
    work->flags &= ~8u;
    work->personaId = param->personaId;
    work->unitId = param->unitId;
    if ((~work->flags & 0x80) != 0)
    {
        nmMesWindowOpenCurrent((void *)brRes002347e0());
        work->flags |= 0x80;
    }

    work->persona = FUN_001749a0(work->personaId);
    K_ASSERT(datPersonaCanLevelUp(work->persona) != 0, 0xe8);
    persona = work->persona;
    FUN_00175ce0(persona, &work->initialLevelDiff);
    work->growthTable = &gDatPersonaLearnTable[work->personaId];

    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    skills = datPersonaGetSkills(work->persona);
    for (skillIndex = 0; skillIndex < skillCount; skillIndex++)
        work->initialSkills[skillIndex] = skills[skillIndex];
    work->initialSkillCount = skillCount;

    persona = work->persona;
    difference = (s32)persona->level -
                 (s32)gPersonaTable[persona->id].baseLevel;
    levelDiff = work->initialLevelDiff;
    func_001fb4b0((u8 *)work->growthTable->skills, 0x10, difference,
                 levelDiff, (u8 *)&work->nextGrowthIndex,
                 (u8 *)&work->growthCount);

    work->unlockedSkillCursor = 0;
    work->pendingSkillCount = func_00274f00();
    persona = work->persona;
    FUN_00176100(persona, &work->initialLevelDiff);
    if (func_002741f0() != 0)
        work->flags |= 0x10;

    work->firstStatIndex = 0;
    for (i = 0; i < 5; i++)
    {
        if (work->statGains[i] != 0)
            break;
    }
    work->firstStatIndex = i;
    work->lastStatIndex = 0;
    for (i = 0; i < 5; i++)
    {
        if (work->statGains[i] != 0)
            work->lastStatIndex = i;
    }

    resultCount = (s32)func_002751e0();
    work->unlockedSkillTotal = resultCount;
    for (resultIndex = 0; resultIndex < resultCount; resultIndex++)
    {
        entry = (DatPersonaLearnEntry *)FUN_00275050(resultIndex);
        work->unlockedSkills[resultIndex].skillId =
            entry->skillId;
        tableEntry = &gPersonaTable[work->persona->id];
        work->unlockedSkills[resultIndex].requiredLevel =
            (u32)entry->level + tableEntry->baseLevel;
    }

    work->state = 0;
    if (work->firstStatIndex < 5 && work->lastStatIndex < 5)
        func_00279660();
    func_00274c00();
    work->flags |= 0x100;
    work->flags |= 1;
}

// FUN_002727C0
u32 func_002727c0(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    return work->flags & 1;
}

extern void func_00276a80(void);
extern void func_00276b10(void);
#define brpSeqBytes() work
/* SocialBig W419 negatives: named equal=slot==last probe (without scoped slot/last locals) was nd2332/3912B, 93 worse than the retained scoped shape nd2239/3912B; removing last and re-reading brpSeqU32(0x2c) regressed nd2460/3924B. */
// FUN_00272810
void func_00272810(void)
{
    BrpSeqWork* work;
    s32 close;
    s32 index;
    u16 skillId;
    u8 text[256];

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((~work->flags & 1) == 0) {
        switch (work->state) {
        case 0:
            if ((work->flags & 0x100) != 0 && func_00276cc0() == 0) {
                work->flags &= ~0x100u;
            }
            break;
        case 1:
            switch (work->subState) {
            case 0:
                func_003c7990(0);
                if (nmMesWindowCurrentOpenState() == 0) {
                    if (work->firstStatIndex < 5 && work->lastStatIndex < 5) {
                        nmMesWindowCloseCurrent(0);
                        func_00273b30();
                    } else {
                        nmMesWindowCloseCurrent(1);
                        work->state = 2;
                        func_00273800();
                    }
                }
                break;
            }
            break;
        case 2:
            switch (work->statTimer) {
            case 0: {
                s32 slot;
                close = work->firstStatIndex == work->lastStatIndex;
                func_003c7990(close);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(close);
                    slot = work->firstStatIndex;
                    if (slot < work->lastStatIndex) {
                        slot++;
                        while (slot < 5) {
                            u8* gain = &work->statGains[slot];
                            if (*gain != 0) {
                                break;
                            }
                            slot++;
                        }
                        work->firstStatIndex = slot;
                        sprintf(text, &gp0xffff97d0, work->statGains[slot]);
                        nmMesWindowSetCurrentString(0, PTR_s_Strength_0068ed70[work->firstStatIndex]);
                        nmMesWindowSetCurrentString(1, text);
                        FUN_003c7430(1);
                        sdkSndStartStream(1, 0, 8, 1);
                    } else {
                        func_002796b0();
                        work->statTimer = 1;
                    }
                }
                break;
            }
            case 1:
                if (func_00279700() == 0) {
                    func_00273800();
                }
                break;
            }
            break;
        case 3:
            switch (work->skillTimer) {
            case 0:
                if (func_002797a0() == 0) {
                    work->initialSkills[work->initialSkillCount] = work->unlockedSkills[work->unlockedSkillCursor].skillId;
                    work->initialSkillCount++;
                    nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                    nmMesWindowSetCurrentString(1, gSkillNameTable[work->unlockedSkills[work->unlockedSkillCursor].skillId]);
                    FUN_003c7430(2);
                    work->skillTimer = 1;
                }
                break;
            case 1:
                close = work->initialSkillCount < 9;
                func_003c7990(close);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(close);
                    if (work->initialSkillCount > 8) {
                        brpSeq00273e10();
                    } else {
                        func_00274100();
                    }
                }
                break;
            case 2:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    func_002797f0();
                    work->cursorRow = 0;
                    work->cursorColumn = 0;
                    func_00279890(work->cursorRow, 0);
                    work->skillTimer = 3;
                }
                break;
            case 3:
                if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0) {
                    if (work->cursorRow == 2) {
                        index = 8;
                    } else {
                        index = work->cursorColumn + work->cursorRow * 4;
                    }
                    nmMesWindowSetCurrentString(0, gSkillNameTable[work->initialSkills[index]]);
                    FUN_003c7430(4);
                    FUN_003c74e0(5);
                    sdkSndStartStream(0, 0, 0, 1);
                    work->skillTimer = 4;
                } else {
                    if (work->cursorRow < 2 && (gPads[HPAD_PORT_1].btn[0].justReleased & 0x4000) != 0) {
                        if (work->cursorColumn < 3) {
                            work->cursorColumn++;
                        } else {
                            work->cursorColumn = 0;
                        }
                        if (work->cursorRow == 2) {
                            func_00279890(work->cursorRow, 1);
                        } else {
                            func_00279890(work->cursorRow, work->cursorColumn);
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                    } else if (work->cursorRow < 2 && (gPads[HPAD_PORT_1].btn[0].justReleased & 0x1000) != 0) {
                        if (work->cursorColumn > 0) {
                            work->cursorColumn--;
                        } else {
                            work->cursorColumn = 3;
                        }
                        if (work->cursorRow == 2) {
                            func_00279890(work->cursorRow, 1);
                        } else {
                            func_00279890(work->cursorRow, work->cursorColumn);
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                    } else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x2000) != 0) {
                        if (work->cursorRow < 2) {
                            work->cursorRow++;
                        } else {
                            work->cursorRow = 0;
                        }
                        if (work->cursorRow == 2) {
                            func_00279890(work->cursorRow, 1);
                        } else {
                            func_00279890(work->cursorRow, work->cursorColumn);
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                    } else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x8000) != 0) {
                        if (work->cursorRow > 0) {
                            work->cursorRow--;
                        } else {
                            work->cursorRow = 2;
                        }
                        if (work->cursorRow == 2) {
                            func_00279890(work->cursorRow, 1);
                        } else {
                            func_00279890(work->cursorRow, work->cursorColumn);
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                    }
                    if (work->cursorRow == 2) {
                        index = 8;
                    } else {
                        index = work->cursorColumn + work->cursorRow * 4;
                    }
                    skillId = work->initialSkills[index];
                    if (skillId != 0) {
                        gBrpCursorSkillId = skillId;
                    } else {
                        gBrpCursorSkillId = -1;
                    }
                }
                break;
            case 4:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowCurrentAnimFlag()) {
                    case 0: {
                        s32 slot;
                        nmMesWindowCloseCurrent(1);
                        if (work->cursorRow == 2) {
                            index = 8;
                        } else {
                            index = work->cursorColumn + work->cursorRow * 4;
                        }
                        skillId = work->initialSkills[index];
                        slot = index;
                        while (slot < work->initialSkillCount - 1) {
                            u16* entry = &work->initialSkills[slot];
                            entry[0] = entry[1];
                            slot++;
                        }
                        work->initialSkillCount--;
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        nmMesWindowSetCurrentString(1, gSkillNameTable[skillId]);
                        if (index == 8) {
                            FUN_003c7430(6);
                        } else {
                            FUN_003c7430(7);
                        }
                        work->skillTimer = 5;
                        break;
                    }
                    default:
                        nmMesWindowCloseCurrent(1);
                        work->skillTimer = 3;
                        break;
                    }
                }
                break;
            case 5:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    func_00274100();
                }
                break;
            }
            break;
        case 5:
            switch (work->exitTimer) {
            case 0:
                func_003c7990(0);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowCurrentAnimFlag()) {
                    case 0:
                        nmMesWindowCloseCurrent(1);
                        if ((~work->persona->flags & 8) != 0) {
                            work->evolvePersonaId = func_001fb560(work->personaId);
                            work->rewardKind = 0;
                            work->flags |= 4;
                            printf("shift %d\n", work->evolvePersonaId);
                            func_0024a7f0();
                            work->flags |= 0x40;
                            func_0024ab10(work->evolvePersonaId);
                            H_Fade_FadeOut();
                            H_Fade_SetType(2);
                            work->exitTimer = 3;
                        } else {
                            work->giftItemId = func_001fba70(work->personaId) & 0xffff;
                            work->rewardKind = 1;
                            work->flags |= 8;
                            printf("get item %d\n", work->giftItemId);
                            func_0024a7f0();
                            work->flags |= 0x40;
                            brpBirth0024abd0();
                            H_Fade_FadeOut();
                            H_Fade_SetType(2);
                            work->exitTimer = 3;
                        }
                        FUN_003c77a0();
                        break;
                    case 1:
                        nmMesWindowCloseCurrent(0);
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        FUN_003c7430(0xa);
                        work->exitTimer = 1;
                        break;
                    }
                    work->persona->flags &= 0xfffb;
                    work->persona->flags &= 0xfff7;
                }
                break;
            case 1:
                func_003c7990(0);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(0);
                    func_00273800();
                }
                break;
            case 3:
                if (brpBirth0024ac40() == 0 && H_Fade_IsFadeOutDone() != 0) {
                    func_00276a80();
                    func_002798f0();
                    brLvpnlDisableDrawing();
                    func_0024a870();
                    work->exitTimer = 4;
                }
                break;
            case 4:
                if (brpBirth0024b9e0() == 0) {
                    nmMesWindowOpenCurrent((void*)brRes002347e0());
                    switch (work->rewardKind) {
                    case 0:
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        nmMesWindowSetCurrentString(1, datPersonaGetRow(work->evolvePersonaId));
                        FUN_003c7430(0xb);
                        break;
                    case 1:
                        switch (func_00171250(work->giftItemId)) {
                        case 0:
                        case 1:
                        case 2:
                        case 3:
                            func_001828d0(work->giftItemId, &work->giftWork);
                            nmMesWindowSetCurrentString(1, func_00171110(work->giftItemId, work->giftWork.unk_08));
                            break;
                        case 4:
                            nmMesWindowSetCurrentString(1, func_00171110(work->giftItemId, 0));
                            break;
                        }
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        FUN_003c7430(0xc);
                        break;
                    }
                    work->exitTimer = 2;
                }
                break;
            case 2:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    brpBirth0024aa90();
                    work->exitTimer = 5;
                }
                break;
            case 5:
                if (brpBirth0024b9e0() == 0) {
                    func_0024ac90();
                    work->flags &= ~0x40u;
                    func_002798f0();
                    func_00276b10();
                    brLvpnlEnableDrawing();
                    work->exitTimer = 6;
                }
                break;
            case 6:
                if (H_Fade_IsFadeOutDone() != 0) {
                    func_00273800();
                }
                break;
            }
            break;
        case 4:
            switch (work->evolveTimer) {
            case 0:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    switch (nmMesWindowCurrentAnimFlag()) {
                    case 0:
                        switch (work->swapMode) {
                        case 0:
                            nmMesWindowSetCurrentString(0, gSkillNameTable[work->oldSkillId]);
                            nmMesWindowSetCurrentString(1, gSkillNameTable[work->newSkillId]);
                            FUN_003c7430(0xf);
                            sdkSndStartStream(1, 0, 8, 3);
                            break;
                        case 1:
                            nmMesWindowSetCurrentString(0, gSkillNameTable[work->oldSkillId]);
                            nmMesWindowSetCurrentString(1, gSkillNameTable[work->newSkillId]);
                            FUN_003c7430(0x10);
                            sdkSndStartStream(1, 0, 8, 3);
                            break;
                        }
                        datPersonaResetSkill(work->persona, work->oldSkillId);
                        datPersonaSetSkill(work->persona, work->newSkillId);
                        break;
                    case 1:
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        FUN_003c7430(0xe);
                        break;
                    }
                    work->evolveTimer = 1;
                }
                break;
            case 1:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    func_00273800();
                }
                break;
            }
            break;
        }
        if ((work->flags & 0x40) != 0) {
            func_0024adf0();
        }
    }
}
#undef brpSeqBytes
#undef brpSeqU32
#undef brpSeqS32
#undef brpSeqU16
#undef brpSeqS16
#undef brpSeqU8
#undef brpSeqPutU32
#undef brpSeqPutU16
#undef brpSeqPutU8
// FUN_002737a0

void brpSeq002737a0(void)
{
    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    if ((gBrpSeqWork->flags & 0x40) != 0) {
        func_0024b8a0();
    }
}

// FUN_00273800
void func_00273800(void)
{
    BrpSeqWork *work;
    s32 value;
    s32 state;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    state = work->state;
    for (;;)
    {
        switch (state)
        {
        case 2:
            value = work->pendingSkillCount;
            if (value == 0)
            {
                state = 3;
                break;
            }
            if (value != 0)
            {
                brpSeq00273c00();
                return;
            }
            state = 3;
            break;
        case 3:
            func_002743a0();
            func_00274590();
            if ((work->flags & 0x20) != 0)
            {
                func_00273d50();
                return;
            }
            state = 4;
            break;
        case 4:
            if ((work->flags & 0x10) != 0)
            {
                brpSeq00273c70();
                return;
            }
            state = 5;
            break;
        case 5:
            func_00273a10();
            brpSeq00273980();
            return;
        default:
            K_ASSERT(0, 0x39b);
            K_ASSERT(0, 0x39f);
            break;
        }
    }
}

// FUN_00273980
void brpSeq00273980(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT((~work->flags & 2) != 0, 0x3a8);
    work->state = 6;
    work->flags &= ~1u;
}

// FUN_00273A10
void func_00273a10(void)
{
    BrpSeqWork *work;
    s32 exp;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((work->flags & 8) != 0)
    {
        switch (func_00171250(work->giftItemId))
        {
        case 0:
        case 1:
        case 2:
        case 3:
            func_001830c0(&work->giftWork);
            break;
        case 4:
            exp = func_00170760(1, (s16)work->giftItemId) + 1;
            if (exp > 99)
                exp = 99;
            func_00170860(1, (s16)work->giftItemId, (u16)exp);
            break;
        }
        work->flags &= ~8u;
    }
    if ((work->flags & 4) != 0)
        func_00274030();
}

// FUN_00273B30
void func_00273b30(void)
{
    u8 text[256];
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    sprintf(text, &gp0xffff97d0, work->statGains[work->firstStatIndex]);
    nmMesWindowSetCurrentString(0, PTR_s_Strength_0068ed70[work->firstStatIndex]);
    nmMesWindowSetCurrentString(1, text);
    FUN_003c7430(1);
    sdkSndStartStream(1, 0, 8, 1);
    work->statTimer = 0;
    work->state = 2;
}

// FUN_00273c00
void brpSeq00273c00(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    func_00279750();
    sdkSndStartStream(1, 0, 8, 2);
    work->skillTimer = 0;
    work->state = 3;
}

// FUN_00273c70
void brpSeq00273c70(void)
{
    BrpSeqWork *work;
    const char* name;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    work->flags &= ~0x10u;
    K_ASSERT((~work->unitId & 1) != 0, 0x3ef);
    name = datPersonaGetRow(work->personaId);
    nmMesWindowSetCurrentString(0, name);
    FUN_003c7430(8);
    FUN_003c74e0(9);
    nmMesWindowSetCurrentFlag(0);
    sdkSndStartStream(1, 0, 8, 4);
    work->exitTimer = 0;
    work->state = 5;
}

// FUN_00273D50
void func_00273d50(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
    nmMesWindowSetCurrentString(1, gSkillNameTable[work->oldSkillId]);
    FUN_003c7430(0xd);
    FUN_003c74e0(9);
    work->flags &= ~0x20u;
    work->evolveTimer = 0;
    work->state = 4;
}

// FUN_00273e10
void brpSeq00273e10(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT(work->initialSkillCount == 9, 0x40e);
    FUN_003c7430(3);
    work->skillTimer = 2;
}

// FUN_00273E90 NONMATCHING
void func_00273e90(void)
{
    // Residual: nd 107, 10 edit instructions. Retail keeps work + addIndex * 2 (base first) in a register across the inner scan and loads each row field at the displacement 0x60 from it (lhu 0x60($a1)); a typed element pointer u16* newSkill = &work->initialSkills[addIndex] folds the 0x60 into the address first (addiu $a1, $v1, 0x60) and the loop then loads at displacement 0.
    // The matching form was (BrpSeqWork*)((u8*)work + addIndex * 2) read as ->initialSkills[0] (byte-offset pointer arithmetic, banned). Tried: work->initialSkills[addIndex] in the loop test (large, the base is recomputed per iteration) and the element pointer above (nd 107, 10 edits).
    s32 existingCount;
    s32 removeIndex;
    s32 addIndex;
    s32 copyIndex;
    s32 currentIndex;
    s32 existingIndex;
    u16 *skills;
    s32 count;
    BrpSeqWork *work;
    u16 *oldSkill;
    u16 *newSkill;
    u16 current[8];

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);

    work = gBrpSeqWork;
    count = datPersonaCountValidSkills(work->persona);
    skills = datPersonaGetSkills(work->persona);
    for (copyIndex = 0; copyIndex < count; copyIndex++)
        current[copyIndex] = skills[copyIndex];
    for (removeIndex = 0; removeIndex < count; removeIndex++)
    {
        existingIndex = 0;
        oldSkill = &current[removeIndex];
        existingCount = work->initialSkillCount;
        while (existingIndex < existingCount)
        {
            u16 *existingSkill = &work->initialSkills[existingIndex];
            if (*existingSkill == *oldSkill)
                break;
            existingIndex++;
        }
        if (existingIndex >= existingCount)
            datPersonaResetSkill(work->persona, *oldSkill);
    }
    for (addIndex = 0; addIndex < work->initialSkillCount; addIndex++)
    {
        newSkill = &work->initialSkills[addIndex];
        currentIndex = 0;
        while (currentIndex < count)
        {
            if (*newSkill == current[currentIndex])
                break;
            currentIndex++;
        }
        if (currentIndex >= count)
            datPersonaSetSkill(work->persona, *newSkill);
    }
}
// FUN_00274030
void func_00274030(void)
{
    BrpSeqWork *work;
    u16 current;
    DatPersonaWork *currentPersona;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    current = (u16)FUN_001756f0();
    K_ASSERT(current < (u16)FUN_00175410(), 0x447);
    FUN_00174e20(work->evolvePersonaId);
    currentPersona = FUN_001749a0(work->personaId);
    FUN_00176d10(FUN_001749a0(work->evolvePersonaId), currentPersona);
    work->flags &= ~4u;
}

// FUN_00274100
void func_00274100(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    work->unlockedSkillCursor += 1;
    func_00279120();
    func_002792c0();
    func_00274c00();
    func_00279840();
    if (work->unlockedSkillCursor < work->pendingSkillCount)
    {
        K_ASSERT(gBrpSeqWork != NULL, 0xb0);
        work = gBrpSeqWork;
        func_00279750();
        sdkSndStartStream(1, 0, 8, 2);
        work->skillTimer = 0;
        work->state = 3;
    }
    else
        func_00273800();
}

/* Removing this loses FUN_002741f0 (MATCH nd0 -> MISMATCH nd51) - measured W161. */
// FUN_002741F0
#pragma opt_loop_invariants on
u32 func_002741f0(void)
{
    u32 pad;
    u16 currentLevel;
    BrpSeqWork *work;
    u32 flags;
    DatPersonaWork *persona;
    s32 levelDiff;
    s8 kind;
    s32 i;
    DatPersonaLearnEntry *entry;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((work->unitId & 1) != 0)
        return 0;
    flags = ~work->persona->flags;
    if ((flags & 4) != 0)
        return 0;
    if ((flags & 8) != 0)
    {
        currentLevel = (u16)FUN_001756f0();
        K_ASSERT(currentLevel <= (u16)FUN_00175410(), 0x474);
        currentLevel = (u16)FUN_001756f0();
        if (currentLevel == (u16)FUN_00175410())
            return 0;
    }
    else if (func_0016f490(1) == 300)
        return 0;
    persona = work->persona;
    levelDiff = persona->level -
                gPersonaTable[persona->id].baseLevel;
    for (i = 0; i < 0x10; i++)
    {
        entry = &work->growthTable->skills[i];
        kind = entry->type;
        if (kind == 0)
            break;
        if (entry->level <= levelDiff && kind == 4)
            return 1;
    }
    return 0;
}
#pragma opt_loop_invariants reset

// FUN_002743A0
void func_002743a0(void)
{
    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    func_00273e90();
}

// FUN_002743E0
void func_002743e0(void *destination, s32 *count)
{
    s32 outCount;
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 copyIndex;
    s32 i;
    DatPersonaLearnEntry *growth;
    s8 kind;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    outCount = 0;
    for (copyIndex = 0; copyIndex < skillCount; copyIndex++)
        ((u16 *)destination)[outCount++] = skills[copyIndex];
    for (i = work->nextGrowthIndex; i < 0x10; i++)
    {
        growth = &work->growthTable->skills[i];
        kind = growth->type;
        switch (kind)
        {
        case 2:
            K_ASSERT(0, 0x4bc);
            break;
        case 0:
        case 4:
            break;
        case 1:
            K_ASSERT(outCount < 16, 0x4c4);
            ((u16 *)destination)[outCount++] = growth->skillId;
            break;
        case 3:
            K_ASSERT(0, 0x4cc);
            break;
        default:
            break;
        }
    }
    *count = outCount;
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Measured nd 205 -> 0: scoped opt_loop_invariants + opt_lifetimes; the table scans are top-tested loops; signed picks; each pass has its own loop counters (retail uses different registers per pass). */
// FUN_00274590
void func_00274590(void)
{
    BrpSeqWork* work;
    u16* skills;
    s32 skillCount;
    s32 slotIndex[8];
    u16 newSkills[8];
    s32 order[2];
    s32 candidateCount;
    u16 candidates[16];
    u32 roll;
    s32 level;
    s32 change;
    s32 i;
    char* rankMap;
    BrpSkillUpgrade* upgrade;
    s32 count;
    s32 skillIndex;
    s32 candidateIndex;
    s32 candidateIndexB;
    s32 skillIndexB;
    s32 pick;
    u16 oldSkill;
    u16 newSkill;
    s32 rank;
    char* mapEntry;
    s32 candidateIndexC;
    s32 mapIndex;
    s32 seen;
    s32 mapIndexB;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    rankMap = fclCombineMisc003d5c90();
    func_002743e0(candidates, &candidateCount);
    printf("skill power up change check\n");
    roll = RpRandom() % 100U;
    level = datGetLevel(1);
    printf("player lv : %d\n", level);
    printf("%d > %d\n", level, 10);
    if (level <= 10)
    {
        printf("through\n");
        return;
    }
    printf("hit\n");
    printf("%d<%d\n", roll, 12);
    if (roll >= 12U)
    {
        printf("through\n");
        return;
    }
    printf("hit\n");
    change = RpRandom() & 0xff;
    printf("rand_change : %d < %d\n", change, 1);
    if (change == 0)
    {
        order[0] = 0;
        order[1] = 1;
    }
    else
    {
        order[0] = 1;
        order[1] = 0;
    }
    for (i = 0; i < 2; i++)
    {
        switch (order[i])
        {
        case 0:
            count = 0;
            upgrade = gBrpSkillUpgrades;
            while (true)
            {
                if (upgrade->from == 0 && upgrade->to == 0)
                {
                    break;
                }
                for (skillIndex = 0; skillIndex < skillCount; skillIndex++)
                {
                    if (upgrade->from == skills[skillIndex])
                    {
                        break;
                    }
                }
                if (skillIndex < skillCount)
                {
                    for (candidateIndex = 0; candidateIndex < candidateCount; candidateIndex++)
                    {
                        if (upgrade->to == candidates[candidateIndex])
                        {
                            break;
                        }
                    }
                    if (candidateIndex == candidateCount)
                    {
                        slotIndex[count] = skillIndex;
                        newSkills[count] = upgrade->to;
                        count++;
                    }
                }
                upgrade++;
            }
            printf("skill num %d\n", count);
            if (count == 0)
            {
                printf("through\n");
                break;
            }
            printf("hit\n");
            pick = (s32)RpRandom() % count;
            printf("skill index : %d\n", pick);
            oldSkill = skills[slotIndex[pick]];
            newSkill = newSkills[pick];
            printf("skill power up %x -> %x\n", oldSkill, newSkill);
            work->oldSkillId = oldSkill;
            work->newSkillId = newSkill;
            work->swapMode = 0;
            work->flags |= 0x20;
            return;
        case 1:
            count = 0;
            upgrade = gBrpSkillUpgrades;
            while (true)
            {
                if (upgrade->from == 0 && upgrade->to == 0)
                {
                    break;
                }
                for (skillIndexB = 0; skillIndexB < skillCount; skillIndexB++)
                {
                    if (upgrade->from == skills[skillIndexB])
                    {
                        break;
                    }
                }
                if (skillIndexB < skillCount)
                {
                    for (candidateIndexB = 0; candidateIndexB < candidateCount; candidateIndexB++)
                    {
                        if (upgrade->to == candidates[candidateIndexB])
                        {
                            break;
                        }
                    }
                    if (candidateIndexB == candidateCount)
                    {
                        slotIndex[count] = skillIndexB;
                        newSkills[count] = upgrade->to;
                        count++;
                    }
                }
                upgrade++;
            }
            printf("skill num %d\n", count);
            if (count == 0)
            {
                printf("through\n");
                break;
            }
            printf("hit\n");
            pick = (s32)RpRandom() % count;
            printf("skill index : %d\n", pick);
            oldSkill = skills[slotIndex[pick]];
            rank = rankMap[oldSkill] + 1;
            mapEntry = rankMap;
            count = 0;
            mapIndex = 0;
            while (mapIndex < 0x270)
            {
                if (*mapEntry == rank)
                {
                    for (candidateIndexC = 0; candidateIndexC < candidateCount; candidateIndexC++)
                    {
                        if (mapIndex == candidates[candidateIndexC])
                        {
                            break;
                        }
                    }
                    if (candidateIndexC == candidateCount)
                    {
                        count++;
                    }
                }
                mapIndex++;
                mapEntry++;
            }
            printf("skill num : %d\n", count);
            if (count == 0)
            {
                printf("through\n");
                break;
            }
            printf("hit\n");
            pick = (s32)RpRandom() % count;
            seen = 0;
            mapIndexB = 0;
            while (mapIndexB < 0x270)
            {
                if (*rankMap == rank)
                {
                    for (candidateIndexB = 0; candidateIndexB < candidateCount; candidateIndexB++)
                    {
                        if (mapIndexB == candidates[candidateIndexB])
                        {
                            break;
                        }
                    }
                    if (candidateIndexB == candidateCount)
                    {
                        if (seen == pick)
                        {
                            break;
                        }
                        seen++;
                    }
                }
                mapIndexB++;
                rankMap++;
            }
            newSkill = mapIndexB;
            printf("skill change %x -> %x\n", oldSkill, newSkill);
            work->oldSkillId = oldSkill;
            work->newSkillId = newSkill;
            work->swapMode = 1;
            work->flags |= 0x20;
            return;
        }
    }
}
#pragma pop

/* Removing this loses func_00274c00 (MATCH nd0 -> MISMATCH nd8) - measured W161. */
// FUN_00274C00
#pragma optimization_level 1
void func_00274c00(void)
{
    s32 i;
    BrpSeqWork *work;
    DatPersonaWork *persona;
    u16 stat;
    u32 value;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    for (i = 0; i < work->initialSkillCount; i++)
    {
        u16 *skill = &work->initialSkills[i];
        func_002791b0(*skill);
    }
    if (func_00274d40() != 0)
    {
        func_00279330(func_00274d90());
        brpParamSetUnlockedSkillLevel(func_00274e10());
    }
    brpParamSetUnlockedSkillIndex((u32)func_00274e90());
    for (i = 0; i < 5; i++)
    {
        u8 *gain;
        stat = (u16)i;
        persona = work->persona;
        value = (u8)datPersonaGetTotalStat(persona, stat);
        func_00279510(i, value);
        func_00279580(i, value);
        gain = &work->statGains[i];
        func_002795f0(i, *gain);
    }
}
#pragma optimization_level 2

// FUN_00274D40
u32 func_00274d40(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    return work->unlockedSkillCursor < work->unlockedSkillTotal;
}

// FUN_00274D90
u32 func_00274d90(void)
{
    BrpSeqWork *work;
    s32 idx;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT(work->unlockedSkillCursor < work->unlockedSkillTotal, 0x5de);
    idx = work->unlockedSkillCursor;
    return work->unlockedSkills[idx].skillId;
}

// FUN_00274E10
u32 func_00274e10(void)
{
    BrpSeqWork *work;
    s32 idx;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT(work->unlockedSkillCursor < work->unlockedSkillTotal, 0x5e6);
    idx = work->unlockedSkillCursor;
    return work->unlockedSkills[idx].requiredLevel;
}

// FUN_00274E90
s32 func_00274e90(void)
{
    BrpSeqWork *work;
    s32 remaining;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    remaining = work->unlockedSkillTotal - work->unlockedSkillCursor;
    return remaining < 2 ? 0 : remaining - 1;
}

// FUN_00274F00
s32 func_00274f00(void)
{
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 i;
    s32 j;
    s32 count;
    s8 kind;
    DatPersonaLearnEntry *entry;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    if (work->growthCount == 0)
        return 0;
    i = 0;
    count = 0;
    do
    {
        s32 idx = work->nextGrowthIndex + (u32)i;
        entry = &work->growthTable->skills[idx];
        kind = entry->type;
        if (kind == 0)
            break;
        if (kind == 4)
            continue;
        if (kind != 1)
        {
            K_ASSERT(0, 0x612);
            continue;
        }
        j = 0;
        while (j < skillCount)
        {
            if (skills[j] == entry->skillId)
                break;
            j++;
        }
        if (j == skillCount)
            count++;
    } while (++i != work->growthCount);
    return count;
}




/* Retail helpers used by the opening/ending result state. */



// FUN_00275050
DatPersonaLearnEntry* func_00275050(s32 index)
{
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 slot;
    s32 skillIndex;
    s32 recordIndex;
    s32 unavailable;
    s8 kind;
    DatPersonaLearnEntry *entry;

    if (gBrpSeqWork == NULL)
        K_Assert("brp_seq.c", 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    OP_MATCH_ASSERT(index < work->unlockedSkillTotal, 0x638);
    slot = 0;
    unavailable = 0;

    for (;;)
    {
        recordIndex = work->nextGrowthIndex + slot;
        entry = &work->growthTable->skills[recordIndex];
        kind = entry->type;
        if (kind != 4)
        {
            if (kind != 1)
            {
                K_Assert("brp_seq.c", 0x644);
            }
            else
            {
                skillIndex = 0;
                while (skillIndex < skillCount)
                {
                    if (skills[skillIndex] == entry->skillId)
                        break;
                    skillIndex++;
                }
                if (skillIndex == skillCount)
                {
                    if (unavailable == index)
                        return entry;
                    unavailable++;
                }
            }
        }
        slot++;
        if (work->nextGrowthIndex + slot >= 0x10)
            K_Assert("brp_seq.c", 0x65b);
    }
}

// FUN_002751e0
s32 func_002751e0(void)
{
    s32 remaining;
    s32 slot;
    s32 unavailable;
    s32 i;
    u16 *skills;
    s32 skillCount;
    BrpSeqWork *work;
    DatPersonaLearnEntry *entry;
    DatPersonaWork *persona;

    if (gBrpSeqWork == NULL)
        K_Assert("brp_seq.c", 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    slot = 0;
    unavailable = 0;
    persona = work->persona;
    remaining = persona->level -
                gPersonaTable[persona->id].baseLevel -
                work->initialLevelDiff;

    for (;;)
    {
        s32 idx = work->nextGrowthIndex + slot;
        entry = &work->growthTable->skills[idx];
        if (entry->type == 0)
            break;
        switch (entry->type)
        {
        default:
            K_Assert("brp_seq.c", 0x686);
            break;
        case 1:
            if (remaining < (s32)entry->level)
            {
                for (i = 0; i < skillCount; i++)
                {
                    if (entry->skillId == skills[i])
                        break;
                }
                if (i == skillCount)
                    unavailable++;
            }
            break;
        case 4:
            break;
        }
        slot++;
        if (work->nextGrowthIndex + slot == 0x10)
            break;
    }
    return unavailable;
}

// FUN_00275370
u32 func_00275370(void)
{
    OP_MATCH_ASSERT(gBrpSeqWork != NULL, 0xb0);
    return gBrpSeqWork->flags & 0x100;
}

// FUN_002753c0
void func_002753c0(void)
{
    BrpSeqWork *work;
    OP_MATCH_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    brLvpnlStartEntranceAnimation();
    nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
    FUN_003c7430(0);
    work->subState = 0;
    work->state = 1;
}

// FUN_00275440
void func_00275440(void)
{
    OpFadeSceneWork *work = (OpFadeSceneWork *)OP_ALLOC(0x4510, 0x40000);
    work->flags = 0;
    func_00272330(&work->seq);
    brRes00233970(&work->res);
    func_00275a70(&work->lvpnl);
    func_00276910(&work->persona);
    func_00276d10(&work->brpParam);
    work->growTask = kwlnTaskCreateWithAutoPriority(NULL, 10, "persona grow",
                                       (KwlnTaskUpdateFunc)brpRootUpdatePersonaGrowTask, NULL, NULL);
    work->growDrawTask = kwlnTaskInitEx("persona grow draw", 0x18ab,
                                      1, 2, (KwlnTaskUpdateFunc)brpRootUpdatePersonaGrowDrawTask, NULL, NULL);
    gBrpRootWork = work;
}



























