#include "Battle/btlFade.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Effect/effMisc.h"
#include "h_fade.h"
#include "rw/rwcore.h"
#include "Graphics/Model/mdlEffect.h"
#include "Battle/btlBossElizabeth.h"

typedef struct BtlFadeWork
{
    u8 state;     // 0x00
    u8 pad_0001;    // 0x01
    u16 timer;    // 0x02
    u16 delay;    // 0x04
    u16 fadeType; // 0x06
} BtlFadeWork;


static BtlFadeWork sBtlFadeWork;

// The render states the fade overrides, saved before it draws and restored afterwards.
static const RwRenderState sBtlFadeRenderStates[7] = {
    rwRENDERSTATEFOGENABLE,     rwRENDERSTATEVERTEXALPHAENABLE, rwRENDERSTATESHADEMODE,    rwRENDERSTATECULLMODE,
    rwRENDERSTATETEXTUREFILTER, rwRENDERSTATEZTESTENABLE,       rwRENDERSTATEZWRITEENABLE,
};

// FUN_002fed10
void* btlFadeUpdate(KwlnTask* task)
{
    s32 savedStates[7];
    RwRGBA fadeColor;
    RwRGBA centerColor;
    RwRGBA edgeColor;
    BtlFadeWork* work;
    void* result;
    u32 i;
    f32 progress;
    f32 scale;

    result = KWLNTASK_CONTINUE;
    for (i = 0; i < 7; i++)
    {
        RwRenderStateGet(sBtlFadeRenderStates[i], &savedStates[i]);
    }
    work = (BtlFadeWork*)task->workData;
    switch (work->state)
    {
    case 0:
        break;
    case 1:
        if (sBtlFadeWork.delay == 0)
        {
            sBtlFadeWork.timer++;
            progress = (f32)(u32)sBtlFadeWork.timer / 20.0f;
            RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
            RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
            RwRenderStateSet(rwRENDERSTATEFOGENABLE, NULL);
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x31801);
            mdlFileEmitMaskedFrame1Packet();
            fadeColor.r = 255;
            fadeColor.g = 255;
            fadeColor.b = 255;
            fadeColor.a = (u8)(255.0f * (1.0f - progress * progress * progress * progress * progress * progress));
            effMiscDrawScreenColor(&fadeColor, 0);
            centerColor.r = 255;
            centerColor.g = 255;
            centerColor.b = 255;
            centerColor.a = (u8)(160.0f * (1.0f - progress * progress));
            edgeColor.r = 255;
            edgeColor.g = 255;
            edgeColor.b = 255;
            edgeColor.a = fadeColor.a;
            btlScreenFadeDrawFan((f32)(u32)sBtlFadeWork.timer / 10.0f, &centerColor, &edgeColor, 0x44, 0x31801);
            mdlFileRestoreFrame1Packet();
            btlScreenFadeDrawQuad(1.0f, &gBtlWhite, 0x54, 0x31801, rwFILTERNEAREST);
            if (sBtlFadeWork.timer >= 0x14)
            {
                work->state = 3;
            }
            break;
        }
        // Still waiting: count the delay down and draw as state 2 does.
        sBtlFadeWork.delay--;
    case 2:
        btlScreenFadeDrawQuad(1.0f, &gBtlWhite, 0x44, 0x31801, rwFILTERNEAREST);
        scale = (work->fadeType == 1) ? 1.01f : 1.025f;
        fadeColor.r = 255;
        fadeColor.g = 255;
        fadeColor.b = 255;
        fadeColor.a = (work->fadeType == 1) ? 0x10 : 0x18;
        btlScreenFadeDrawQuad(scale, &fadeColor, 0x44, 0x31801, rwFILTERLINEAR);
        fadeColor.a = 5;
        btlScreenFadeDrawQuad(scale, &fadeColor, 0x48, 0x31801, rwFILTERLINEAR);
        break;
    case 3:
        if (H_Fade_IsIdleOrHolding() != 0)
        {
            H_Fade_FadeIn();
            sBtlFadeWork.state = 0;
            result = KWLNTASK_STOP;
        }
        break;
    }
    for (i = 0; i < 7; i++)
    {
        RwRenderStateSet(sBtlFadeRenderStates[i], savedStates[i]);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717FB);
    return result;
}

// FUN_002ff260
KwlnTask* btlFadeCreateTask(s32 fadeType)
{
    KwlnTask* task;

    task = kwlnTaskGetTaskByName("battle_encount_fade");

    if (task == NULL)
    {
        sBtlFadeWork.state = 2;
        sBtlFadeWork.fadeType = fadeType;

        task = kwlnTaskCreate(NULL, "battle_encount_fade", KWLN_PRIO_BATTLE_ENCOUNT_FADE, btlFadeUpdate, NULL, &sBtlFadeWork);
    }

    return task;
}

// FUN_002ff2d0
void btlFadeStart(u16 delay)
{
    sBtlFadeWork.timer = 0;
    sBtlFadeWork.delay = delay;
    sBtlFadeWork.state = 1;
}

// FUN_002ff2f0
void btlFadeStartImmediate(void)
{
    sBtlFadeWork.timer = 0;
    sBtlFadeWork.delay = 0;
    sBtlFadeWork.state = 1;
}

// FUN_002ff310
s32 btlFadeAllowsBattleTransition(void)
{
    return 1;
}

// FUN_002ff320
s32 btlFadeIsActive(void)
{
    return sBtlFadeWork.state != 0;
}

/* Always 0: the hook that would suppress the battle menu and the unit HP gauges during a fade is never active (see btlFadeIsActive for
 * the real fade state). */
// FUN_002ff330
u32 btlFadeBlocksMenuAndHpGauges(void)
{
    return 0;
}
