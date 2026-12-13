#include "h_fade.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/g_data.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "libm.h"
#include "Graphics/Model/mdlEffect.h"
#include "h_cutin.h"
#include "g_flags.h"




typedef struct HSfdAsyncEntry HSfdAsyncEntry;



static inline f32 MaestroBig2_mulFirst(f32 left, f32 right)
{
    return right * left;
}

extern void mdlEffectFlushInLayer(struct MdlEffectRoot * effect, s32 layer);

static s16 sFadeType;                  // 007cdf08
static s16 sFadeCounter;               // 007cdf04
static s16 sFadeDuration;              // 007cdf00. In frames
static s16 sFadeState __attribute__((section(".sdata")));                 // 007cdefc
static u8 sFadeRed;                    // 007cdef8
static u8 sFadeGreen;                  // 007cdef4
static u8 sFadeBlue;                   // 007cdef0
static s16 sFadeDayEplAlphaFrame;      // 007cdeec
static HSfdAsyncEntry* sFadeDayTmxRequest; // 007cdee8
static struct RwTexture* sFadeDayTmx;  // 007cdee4
static struct MdlEffectRoot * sFadeDayEpl;        // 007cdee0
static KwlnTask* sMaestroInTask;       // 007cdedc
static KwlnTask* sMaestroOutTask;      // 007cded8
static u32 sFadeActive;                // 007cded4

static HCdvd* cdvds[8]; // 007e39d0

void H_Fade_Anim();
static void H_Fade_Transition();
static void H_Fade_White();
static void H_Fade_Day();
static void H_Fade_Custom();

// FUN_00107020
void H_Fade_ReadPak()
{
    HCdvd* cdvd;

    cdvd = H_Cdvd_Request("camp/fade_pak.pak", HCDVD_FILEARCHIVE);
    cdvds[0] = cdvd;
    H_Cdvd_ReadSync(cdvd);
}

// FUN_00107060
void H_Fade_Main()
{
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);

    if (sFadeActive)
    {
        switch (sFadeType)
        {
            case HFADE_ANMLR:   // fallthrough
            case HFADE_ANMTIME: // fallthrough
            case HFADE_ANMAREA: // fallthrough
            case HFADE_ANMMOVE: H_Fade_Anim(); break;

            case HFADE_TRANSITION:  H_Fade_Transition(); break;
            case HFADE_TRANSITION2: H_Fade_Transition(); break;

            case HFADE_WHITE:  H_Fade_White();  break;
            case HFADE_DAY:    H_Fade_Day();    break;
            case HFADE_CUSTOM: H_Fade_Custom();
        }
    }
}

// FUN_001071b0
void H_Fade_Clear(void)
{
    if (sFadeActive)
    {
        sFadeActive = false;

        if (sMaestroOutTask != NULL)
        {
            kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
            sMaestroOutTask = NULL;
        }
    }
}

/* Removing this loses FUN_001071f0 (MATCH nd0 -> MISMATCH nd144) - measured W161. */
#pragma opt_loop_invariants on
// FUN_001071f0
void H_Fade_Anim()
{
    // Retail returns from MAESTROOUT / OUT / default through one `b epilogue` stub placed before the fill-quad code; only a forward jump to that code reproduces it (EXACT).
    RwIm2DVertex vertices[4];
    f32 recipZ;
    f32 z;
    s32 i;

    switch (sFadeState)
    {
        case HFADE_STATE_INIT_OUT:
            switch (sFadeType)
            {
                case HFADE_ANMLR:
                    sMaestroOutTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_lr_0a.anm");
                    break;
                case HFADE_ANMTIME:
                    sMaestroOutTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_time_1a.anm");
                    break;
                case HFADE_ANMAREA:
                    sMaestroOutTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_area_2a.anm");
                    break;
                case HFADE_ANMMOVE:
                    sMaestroOutTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_move_4a.anm");
                    break;
            }
            H_Maestro_SetHoldAtEnd(sMaestroOutTask, 1);
            sFadeState = HFADE_STATE_MAESTROOUT;
            // fallthrough

        case HFADE_STATE_MAESTROOUT:
            if (H_Maestro_FinishedInit(sMaestroOutTask))
            {
                H_Maestro_RequestDraw(sMaestroOutTask);
                sFadeState = HFADE_STATE_OUT;
            }
            break;

        case HFADE_STATE_OUT:
            if (H_Maestro_IsNotDrawingOrNearEnd(sMaestroOutTask))
            {
                sFadeState = HFADE_STATE_HOLD;
                if (sMaestroOutTask != NULL)
                {
                    kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
                    sMaestroOutTask = NULL;
                }
            }
            break;

        case HFADE_STATE_INIT_IN:
            switch (sFadeType)
            {
                case HFADE_ANMLR:
                    sMaestroInTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_lr_0b.anm");
                    break;
                case HFADE_ANMTIME:
                    sMaestroInTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_time_1b.anm");
                    break;
                case HFADE_ANMAREA:
                    sMaestroInTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_area_2b.anm");
                    break;
                case HFADE_ANMMOVE:
                    sMaestroInTask = H_Maestro_CreateTask(NULL, KWLN_PRIO_ETC_DRAW_MINUS_10, "camp/fade/if_move_4b.anm");
                    break;
            }
            H_Maestro_SetShouldLoop(sMaestroInTask, 0);
            sFadeState = HFADE_STATE_WAIT_IN_RESOURCE;
            goto draw; /* shared exit: per-case returns + draw after the switch nd 5, draw flag nd 642 */

        case HFADE_STATE_IN:
            if (kwlnTaskGetState(sMaestroInTask) == KWLNTASK_STATE_DESTROY)
            {
                sMaestroInTask = NULL;
                sFadeActive = false;
            }
            return;

        case HFADE_STATE_WAIT_IN_RESOURCE:
            if (H_Maestro_FinishedInit(sMaestroInTask))
            {
                H_Maestro_RequestDraw(sMaestroInTask);
                if (sMaestroOutTask != NULL)
                {
                    kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
                    sMaestroOutTask = NULL;
                }
                sFadeState = HFADE_STATE_IN;
            }
            // fallthrough

        case HFADE_STATE_HOLD:
            goto draw; /* shared exit: per-case returns + draw after the switch nd 5, draw flag nd 642 */

        default:
            break;
    }
    return;

draw:
    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    i = 0;
    z = RwIm2DGetNearScreenZ() - 100.0f;
    for (; i < 4; i++)
    {
        vertices[i].u.els.scrVertex.z = z;
        vertices[i].u.els.recipZ = recipZ;
        vertices[i].u.els.color.r = 15.0f;
        vertices[i].u.els.color.g = 31.0f;
        vertices[i].u.els.color.b = 40.0f;
        vertices[i].u.els.color.a = 255.0f;
    }

    vertices[0].u.els.scrVertex.x = 0.0f;
    vertices[0].u.els.scrVertex.y = 0.0f;
    vertices[1].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[1].u.els.scrVertex.y = 0.0f;
    vertices[2].u.els.scrVertex.x = 0.0f;
    vertices[2].u.els.scrVertex.y = SCREEN_HEIGHT;
    vertices[3].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[3].u.els.scrVertex.y = SCREEN_HEIGHT;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma opt_loop_invariants off

/* Removing this loses FUN_001075b0 (MATCH nd0 -> MISMATCH nd176) and 2 more - measured W161. */
/* measured: H_Fade_Transition MATCH only with opt_loop_invariants on (MISMATCH nd 176 without); H_Fade_White MATCH only with opt_loop_invariants on (MISMATCH nd 161 without). */
#pragma opt_loop_invariants on
// FUN_001075b0
static void H_Fade_Transition()
{
    RwIm2DVertex vertices[4];
    s16 alpha;
    f32 recipZ;
    f32 z;
    s16 i;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);

    switch (sFadeState)
    {
        case HFADE_STATE_INIT_OUT:
            sFadeState = HFADE_STATE_OUT;
            sFadeCounter = 0;
            // fallthrough

        case HFADE_STATE_OUT:
            sFadeCounter++;
            if (sFadeCounter == sFadeDuration)
            {
                sFadeState = HFADE_STATE_HOLD;
            }
            break;

        case HFADE_STATE_HOLD:
            sFadeCounter = sFadeDuration;

            if (sMaestroOutTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
                sMaestroOutTask = NULL;
            }

            if (sMaestroInTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroInTask);
                sMaestroInTask = NULL;
            }
            break;

        case HFADE_STATE_INIT_IN:
            if (sMaestroOutTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
                sMaestroOutTask = NULL;
            }

            if (sMaestroInTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroInTask);
                sMaestroInTask = NULL;
            }

            sFadeCounter = sFadeDuration;
            sFadeState = HFADE_STATE_IN;
            break;

        case HFADE_STATE_IN:
            sFadeCounter--;
            if (sFadeCounter == 0)
            {
                sFadeActive = false;
            }
            break;
    }

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    alpha = (sFadeCounter * 255) / sFadeDuration;
    i = 0;
    z = RwIm2DGetNearScreenZ() - 100.0f;
    for (; i < 4; i++)
    {
        vertices[i].u.els.scrVertex.z = z;
        vertices[i].u.els.recipZ = recipZ;
        vertices[i].u.els.color.r = 15.0f;
        vertices[i].u.els.color.g = 31.0f;
        vertices[i].u.els.color.b = 40.0f;
        vertices[i].u.els.color.a = (f32)alpha;
    }

    vertices[0].u.els.scrVertex.x = 0.0f;
    vertices[0].u.els.scrVertex.y = 0.0f;
    vertices[1].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[1].u.els.scrVertex.y = 0.0f;
    vertices[2].u.els.scrVertex.x = 0.0f;
    vertices[2].u.els.scrVertex.y = SCREEN_HEIGHT;
    vertices[3].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[3].u.els.scrVertex.y = SCREEN_HEIGHT;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}

// FUN_001078a0
static void H_Fade_White()
{
    RwIm2DVertex vertices[4];
    s16 alpha;
    f32 recipZ;
    s16 i;
    f32 z;
    f32 col;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);

    switch (sFadeState)
    {
        case HFADE_STATE_INIT_OUT:
            sFadeState = HFADE_STATE_OUT;
            sFadeCounter = 0;
            // fallthrough
        case HFADE_STATE_OUT:
            sFadeCounter++;
            if (sFadeCounter == sFadeDuration)
            {
                sFadeState = HFADE_STATE_HOLD;
            }
            break;

        case HFADE_STATE_HOLD: break;
        
        case HFADE_STATE_INIT_IN: 
            sFadeCounter = sFadeDuration;
            sFadeState = HFADE_STATE_IN;
            break;

        case HFADE_STATE_IN:
            sFadeCounter--;
            if (sFadeCounter == 0)
            {
                sFadeActive = false;
            }
    }
    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    alpha = (sFadeCounter * 255) / sFadeDuration;
    i = 0;
    z = RwIm2DGetNearScreenZ() - 100.0f;
    col = 255.0f;
    for (; i < 4; i++)
    {
        vertices[i].u.els.scrVertex.z = z;
        vertices[i].u.els.recipZ = recipZ;
        vertices[i].u.els.color.r = col;
        vertices[i].u.els.color.g = col;
        vertices[i].u.els.color.b = col;
        vertices[i].u.els.color.a = (f32)alpha;
    }

    vertices[0].u.els.scrVertex.x = 0.0f;
    vertices[0].u.els.scrVertex.y = 0.0f;

    vertices[1].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[1].u.els.scrVertex.y = 0.0f;

    vertices[2].u.els.scrVertex.x = 0.0f;
    vertices[2].u.els.scrVertex.y = SCREEN_HEIGHT;

    vertices[3].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[3].u.els.scrVertex.y = SCREEN_HEIGHT;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma opt_loop_invariants reset

/* W420 sine temporary plus mixed-order mulFirst: nd30,obj1728/window1728 (rate 0.017361) -> nd28,obj1728/window1728 (rate 0.016204). */
/* W421 row classification: verify nd28, object1728/window1728, rate0.016204.
 * Offsets 0x650/0x654/0x658/0x660/0x664/0x668 are
 * mflo $a1 / mflo $a2; sra $v1,$a1,1 / sra $a1,$a2,1;
 * bgez $a1,0x108188 / bgez $a2,0x108188; addiu $v0,$a1,1 / addiu $v0,$a2,1;
 * sra $v1,$v0,1 / sra $a1,$v0,1; and negu $v0,$v1 / negu $v1,$a1.
 * Offsets 0x66c/0x670/0x674/0x678/0x67c are
 * mtc1 $v0,$f0 / addiu $v0,$zero,-0x60; nop / subu $v0,$v0,$a1;
 * cvt.s.w $f13,$f0 / mtc1 $v1,$f0; addiu $v0,$zero,-0x60 / nop;
 * subu $v0,$v0,$v1 / cvt.s.w $f13,$f0. Offset 0x694 is
 * addiu $a1,$a1,0x280 / addiu $a1,$a2,0x280 (candidate / retail):
 * travel/halfTravel register colouring and argument setup. */

/* Keep the two integer coordinates live until conversion at the draw (nd 28 -> 0). */
#pragma push
#pragma opt_dead_assignments off
/* measured: H_Fade_Day MATCH only with opt_loop_invariants on (MISMATCH nd 418 without). */
#pragma opt_loop_invariants on
// FUN_00107b20
static void H_Fade_Day()
{
    RwIm2DVertex vertices[4];
    RwV3d origin;
    RwRGBA eplColor;
    u32 fileSizeOut;
    u32 fileSizeIn;
    u32 resourceReady;
    u32 drawDayTexture;
    f32 recipZ;
    f32 z;
    s16 alpha;
    s16 i;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);

    drawDayTexture = false;
    switch (sFadeState)
    {
        case HFADE_STATE_INIT_OUT:
            sFadeState = HFADE_STATE_OUT;
            sFadeCounter = 0;
            // fallthrough

        case HFADE_STATE_OUT:
            sFadeCounter++;
            if (sFadeCounter == sFadeDuration)
            {
                sFadeState = HFADE_STATE_HOLD;
            }
            break;

        case HFADE_STATE_HOLD:
            if (sFadeDayEpl == NULL)
            {
                sFadeDayEpl = mdlEffectCreateFromResource(H_Cdvd_CacheFindFile("camp/camp/I_25.EPL", &fileSizeOut));
                sFadeDayEplAlphaFrame = 0;
            }

            origin.z = 0.0f;
            origin.y = 0.0f;
            origin.x = 0.0f;
            mdlEffectSetChildPositionVec(sFadeDayEpl, &origin.x);
            mdlEffectSetUniformScale(sFadeDayEpl, 1.0f);
            mdlEffectCommitAndAdvance(sFadeDayEpl);

            eplColor.r = 255;
            eplColor.g = 255;
            eplColor.b = 255;
            if (sFadeDayEplAlphaFrame >= 100)
            {
                eplColor.a = 255;
            }
            else
            {
                sFadeDayEplAlphaFrame++;
                eplColor.a = (u8)((sFadeDayEplAlphaFrame * 255) / 100);
            }
            mdlEffectSetPackedColor(sFadeDayEpl, &eplColor);
            mdlEffectFlushInLayer(sFadeDayEpl, 7);
            sFadeCounter = sFadeDuration;
            break;

        case HFADE_STATE_INIT_IN:
            if (sMaestroOutTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
                sMaestroOutTask = NULL;
            }

            if (sMaestroInTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroInTask);
                sMaestroInTask = NULL;
            }

            sFadeCounter = sFadeDuration;
            if (sFadeDayEpl == NULL)
            {
                sFadeDayEpl = mdlEffectCreateFromResource(H_Cdvd_CacheFindFile("camp/camp/I_25.EPL", &fileSizeIn));
                sFadeDayEplAlphaFrame = 0;
            }

            origin.z = 0.0f;
            origin.y = 0.0f;
            origin.x = 0.0f;
            mdlEffectSetChildPositionVec(sFadeDayEpl, &origin.x);
            mdlEffectSetUniformScale(sFadeDayEpl, 1.0f);
            mdlEffectCommitAndAdvance(sFadeDayEpl);
            mdlEffectFlushInLayer(sFadeDayEpl, 7);

            if (sFadeDayTmx != NULL)
            {
                RwTextureDestroy(sFadeDayTmx);
                sFadeDayTmx = NULL;
            }

            sFadeDayTmxRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "camp/camp/i_time25_01.tmx",
                                                 NULL, 0, NULL, NULL, 0, NULL,
                                                 NULL, NULL, "h_fade.c", 0x223);
            sFadeState = HFADE_STATE_WAIT_IN_RESOURCE;
            break;

        case HFADE_STATE_IN:
            sFadeCounter--;
            if (sFadeCounter == 0)
            {
                mdlEffectDestroy(sFadeDayEpl);
                sFadeDayEpl = NULL;
                sFadeActive = false;

                if (sFadeDayTmx != NULL)
                {
                    RwTextureDestroy(sFadeDayTmx);
                }
                sFadeDayTmx = NULL;
            }
            else
            {
                origin.z = 0.0f;
                origin.y = 0.0f;
                origin.x = 0.0f;
                mdlEffectSetChildPositionVec(sFadeDayEpl, &origin.x);
                mdlEffectSetUniformScale(sFadeDayEpl, 1.0f);
                mdlEffectCommitAndAdvance(sFadeDayEpl);
                drawDayTexture = true;
            }
            break;

        case HFADE_STATE_WAIT_IN_RESOURCE:
            origin.z = 0.0f;
            origin.y = 0.0f;
            origin.x = 0.0f;
            mdlEffectSetChildPositionVec(sFadeDayEpl, &origin.x);
            mdlEffectSetUniformScale(sFadeDayEpl, 1.0f);
            mdlEffectCommitAndAdvance(sFadeDayEpl);
            mdlEffectFlushInLayer(sFadeDayEpl, 7);

            sFadeDayTmx = hsfdAsyncTakeResult(sFadeDayTmxRequest, &resourceReady, 0);
            if (resourceReady == 0)
            {
                sFadeDayTmx = NULL;
            }
            else
            {
                sFadeDayTmxRequest = NULL;
                sFadeState = HFADE_STATE_IN;
            }
            break;
    }

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    alpha = (sFadeCounter * 255) / sFadeDuration;
    i = 0;
    z = RwIm2DGetNearScreenZ() - 100.0f;
    for (; i < 4; i++)
    {
        vertices[i].u.els.scrVertex.z = z;
        vertices[i].u.els.recipZ = recipZ;
        vertices[i].u.els.color.r = 15.0f;
        vertices[i].u.els.color.g = 31.0f;
        vertices[i].u.els.color.b = 40.0f;
        vertices[i].u.els.color.a = (f32)alpha;
    }

    vertices[0].u.els.scrVertex.x = 0.0f;
    vertices[0].u.els.scrVertex.y = 0.0f;
    vertices[1].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[1].u.els.scrVertex.y = 0.0f;
    vertices[2].u.els.scrVertex.x = 0.0f;
    vertices[2].u.els.scrVertex.y = SCREEN_HEIGHT;
    vertices[3].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[3].u.els.scrVertex.y = SCREEN_HEIGHT;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    if (!drawDayTexture)
    {
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
    }

    if (drawDayTexture)
    {

    {

        u32 packedColor;
        s32 halfTravel;
        s32 travel;
        s32 left;
        s32 top;
        if (sFadeState == HFADE_STATE_IN)
        {
            f32 degrees;
            f32 sine;
            s32 alphaByte;

            if (sFadeCounter != 0)
            {
                degrees = (sFadeCounter * 90) / sFadeDuration;
            }
            else
            {
                degrees = 90.0f;
            }

            sine = sinf((3.1415927f * degrees) / 180.0f);
            alphaByte = (s32)MaestroBig2_mulFirst(255.0f, sine);
            packedColor = (u32)alphaByte | 0x00242000;
        }
        else
        {
            packedColor = 0x002420FF;
        }

        travel = ((sFadeDuration - sFadeCounter) * 5000) / sFadeDuration;
        halfTravel = travel / 2;
        left = -halfTravel;
        top = (-96 - halfTravel);
        H_Maestro_DrawTexturedRect(99.0f, packedColor, (f32)left, (f32)top, travel + 640, travel + 640, sFadeDayTmx);
    }
    }
}
#pragma opt_loop_invariants reset

#pragma pop
/* measured: H_Fade_Custom MATCH only with opt_loop_invariants on (MISMATCH nd 302 without). */
#pragma opt_loop_invariants on
// FUN_001081e0
static void H_Fade_Custom()
{
    RwIm2DVertex vertices[4];
    s16 alpha;
    f32 recipZ;
    f32 z;
    u32 red;
    u32 green;
    u32 blue;
    s16 i;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);

    switch (sFadeState)
    {
        case HFADE_STATE_INIT_OUT:
            sFadeState = HFADE_STATE_OUT;
            sFadeCounter = 0;
            // fallthrough

        case HFADE_STATE_OUT:
            sFadeCounter++;
            if (sFadeCounter == sFadeDuration)
            {
                sFadeState = HFADE_STATE_HOLD;
            }
            break;

        case HFADE_STATE_HOLD:
            sFadeCounter = sFadeDuration;

            if (sMaestroOutTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
                sMaestroOutTask = NULL;
            }

            if (sMaestroInTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroInTask);
                sMaestroInTask = NULL;
            }
            break;

        case HFADE_STATE_INIT_IN:
            if (sMaestroOutTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroOutTask);
                sMaestroOutTask = NULL;
            }

            if (sMaestroInTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(sMaestroInTask);
                sMaestroInTask = NULL;
            }

            sFadeCounter = sFadeDuration;
            sFadeState = HFADE_STATE_IN;
            break;

        case HFADE_STATE_IN:
            sFadeCounter--;
            if (sFadeCounter == 0)
            {
                sFadeActive = false;
            }
            break;
    }
    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    alpha = (sFadeCounter * 255) / sFadeDuration;
    i = 0;
    red = sFadeRed;
    green = sFadeGreen;
    blue = sFadeBlue;
    z = RwIm2DGetNearScreenZ() - 100.0f;
    for (; i < 4; i++)
    {
        vertices[i].u.els.scrVertex.z = z;
        vertices[i].u.els.recipZ = recipZ;
        vertices[i].u.els.color.r = red;
        vertices[i].u.els.color.g = green;
        vertices[i].u.els.color.b = blue;
        vertices[i].u.els.color.a = alpha;
    }
    vertices[0].u.els.scrVertex.x = 0.0f;
    vertices[0].u.els.scrVertex.y = 0.0f;
    vertices[1].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[1].u.els.scrVertex.y = 0.0f;
    vertices[2].u.els.scrVertex.x = 0.0f;
    vertices[2].u.els.scrVertex.y = SCREEN_HEIGHT;
    vertices[3].u.els.scrVertex.x = SCREEN_WIDTH;
    vertices[3].u.els.scrVertex.y = SCREEN_HEIGHT;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma opt_loop_invariants reset

// FUN_00108570
u32 H_Fade_FadeOut()
{
    if (!sFadeActive)
    {
        sFadeDuration = 15;
        sFadeActive = true;
        sFadeState = HFADE_STATE_INIT_OUT;
        sFadeRed = 0;
        sFadeGreen = 0;
        sFadeBlue = 0;
        sFadeType = HFADE_ANMLR;
    }
    else
    {
        return false;
    }

    return sFadeActive;
}

// FUN_001085c0
u32 H_Fade_FadeIn()
{
    if (sFadeActive && sFadeState == HFADE_STATE_HOLD)
    {
        sFadeDuration = 15;
        sFadeActive = true;
        sFadeState = HFADE_STATE_INIT_IN;

        if (datGetTime() == CALENDAR_TIME_DARK_HOUR && datGetFlag(FLG_TIME25_FADE_PENDING))
        {
            datSetFlag(FLG_TIME25_FADE_PENDING, false);

            sFadeDuration = 40;
            sFadeCounter = 40;
            sFadeType = HFADE_DAY;
        }

        return true;
    }

    return false;
}

// FUN_00108670
void H_Fade_SetType(s16 type)
{
    sFadeType = type;
}

// FUN_00108680
void H_Fade_SetCustomColor(u8 r, u8 g, u8 b)
{
    sFadeRed = r;
    sFadeGreen = g;
    sFadeBlue = b;
}

// FUN_001086a0
void H_Fade_SetDuration(s16 duration)
{
    sFadeDuration = duration;

    if (sFadeCounter > duration)
    {
        sFadeCounter = duration;
    }
}

/* True only while a fade is active AND holding (HFADE_STATE_HOLD); with no fade active it is false. Not the same as H_Fade_IsIdleOrHolding. */
// FUN_001086d0
u32 H_Fade_IsHolding()
{
    if (sFadeActive && sFadeState == HFADE_STATE_HOLD)
    {
        return true;
    }

    return false;
}

/* True when no fade is active (also after the fade was cleared) or the active fade is holding; unlike H_Fade_IsHolding it also accepts the inactive
 * state, so callers poll it after both fade directions. Upstream map name: H_Fade_IsFadeOutDone. */
// FUN_00108710
u32 H_Fade_IsIdleOrHolding()
{
    if (sFadeActive)
    {
        return sFadeState == HFADE_STATE_HOLD;
    }

    return true;
}
