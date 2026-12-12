#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_clump.h"
#include "include_asm.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_shadow.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Graphics/Model/mdlEffect.h"
#include "Kosaka/k_lbox.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/Field/k_minorIds.h"
#include "Graphics/Model/mdlEffectIds.h"
extern RwRGBA* kwlnGetFieldBaseClearColor(void);
#include "Graphics/Model/mdlManager.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "rw/rwcore.h"
#include "rw/rwTextureInternal.h"
#include "rw/rwplcore.h"
#include "temporary.h"

#include "Kosaka/k_window.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_view.h"
#include "rw/rpgeometry.h"
#include "effect_mesh_internal.h"
#include "h_dbprt.h"
#include "h_pad.h"

typedef struct KSceneListNode
{
    char name[0x40];
    struct KSceneListNode* next; // 0x40
} KSceneListNode;
static const RwV3d sKSceneDrawDefaultUp = { 0.0f, -1.0f, 0.0f }; // 00678ab8
extern RwRGBA sKskWindowColor0A;
extern RwRGBA sKskWindowColor0B;
extern RwRGBA sKskWindowColor1A;
extern RwRGBA sKskWindowColor1B;
extern RwRGBA sKskWindowColor2A;
extern RwRGBA sKskWindowColor2B;
extern RwRGBA sKskWindowColor3A;
extern RwRGBA sKskWindowColor3B;
// Provisional name: the name follows the stored role (the cursor bar's base colour); the meaning of alpha 254 was not traced; runev2 poked the word to opaque green on the party-talk menu: identical, the message-window choice bar is not the KSK list box cursor bar; the poke of the judged object would not count as evidence
extern RwRGBA sKskCursorBarColor;
extern u32 sKskListL2HoldFrames;
extern u32 sKskListR2HoldFrames;
extern char gFalseText; /* "FALSE", read through a sized object so the access is gp-relative */
static RwRGBA sKskWindowTint = { 0, 84, 0, 168 }; // 007cc1b4
extern void func_00494cc0(void* material);
extern void* K_SceneDraw_UpdateKskWindowTask(KwlnTask* task);
extern void* K_SceneDraw_CreateScreenQuads(s32 quadCount, u32 flags);
extern void* func_00494be0(void);
// Provisional name: the name follows the stored role (the window quad colour); the meaning of alpha 254 was not traced; runev2 poked the colour word to opaque red and shot the Koromaru party-talk menu: identical, because that window is the message manager's, not the KSK window (no KSK window / list box notice was on screen); the poke of the judged object would not count as evidence either way
extern RwRGBA sKskWindowQuadColor;
/* One window quad = four consecutive RwV3d of the layout geometry's morph-target verts (a view of RpMorphTarget::verts, 4 per quad). */
typedef struct KWindowQuad
{
    RwV3d vertex[4];
} KWindowQuad;
typedef struct KWindowRenderData KWindowRenderData;
struct KWindowRenderData
{
    u8 pad_0000[0x18];
    RpGeometry* layout;    // 0x18
    u8 pad_001c[0x2c];
    void (*renderHook)(KWindowRenderData* self); // 0x48. Draw callback, called with the render object
};
typedef struct KWindowCallbackArgs
{
    void* value;
    void* data;
} KWindowCallbackArgs;
extern KWindowEntry* sdkLboxFindEntry(KwlnTask* task, s32 id);
extern s32 sdkLboxGetSelectedId(KwlnTask* task);
extern void H_Dbprt_Fmt3D(RwV2d pos, const char* fmt, ...);
extern void H_Dbprt_FmtCol3D(RwV2d pos, RwRGBA color, const char* fmt, ...);
void* K_SceneDraw_UpdateKskListBoxTask(KwlnTask* task);
void K_SceneDraw_DestroyKskListBoxTask(KwlnTask* task);
void sdkLboxClearEntries(KwlnTask* task);
u32 sdkLboxAddEntry(KwlnTask* task, const char* name);
void sdkLboxSetCallback(KwlnTask* task, u32 id, KWindowEntryCallback callback);
void sdkLboxSetEntryText(KwlnTask* task, u32 id, const char* text);
void sdkLboxSetEntryToggle(KwlnTask* task, u32 id, s32 value);
void sdkLboxSetEntryFloat(KwlnTask* task, u32 id, s32 value, s32 minValue,
                   s32 maxValue);




extern void mdlDraw(Model* mdl);
extern void FldRc_ScaleMaterialColors(void* fieldData, const void* color);
extern void* func_004d1110(void* manager, void* object);
extern void* func_004d1170(void* manager, void* object);
extern void* func_004d11f0(void);
extern char* strcpy(char* destination, const char* source);
extern int printf(const char* format, ...);
extern void mdlEffectFlushInLayer(Model* effect, s32 layer);
s32 K_SceneDraw_DrawTransFldObjects(KwlnTask* task);
s32 K_SceneDraw_DrawTransFldObjPreChar(KwlnTask* task);
s32 K_SceneDraw_CompareCharCameraDistance(const void* charPtr1, const void* charPtr2);



/* Only the extra interval in K_Scene_IsDarkHourField; not the encounter range. */
enum FldDarkHourPredicate {
    FLD_SCENE_DARK_HOUR_FIRST = 30, // Provisional name: This is local to the scene classification; the function name is provisional.
    FLD_SCENE_DARK_HOUR_LAST = 38, // Provisional name: This is local to the scene classification; the function name is provisional.
};

#define SCENEDRAW_RESRC_TYPE_MODELFLD2        11
#define SCENEDRAW_MAX_SORTED_MODELS            64

// FUN_0019d410
void* K_SceneDraw_UpdateDrwOpcFldTask(KwlnTask* drwOpcFldTask)
{
    ResrcFld* fld;
    Field* field;

    fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    field = K_Field_Get();
    if (field->fldHidden == 0)
    {
        K_FldDungeon_UpdateCellVisibility();
    }

    while (fld != NULL)
    {
        if (fld->base.flags & RESRC_FLAG_VISIBLE)
        {
            K_Fldrc_DrawOpaque(kwlnGetMainCamera(), fld->fieldData);
        }

        fld = (ResrcFld*)fld->base.next;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_0019d4a0
void* K_SceneDraw_UpdateDrwTrnsFldTask(KwlnTask* drwTrnsFldTask)
{
    ResrcFld* fld;

    if (gMtScene->fldMajorId < FLD_MAJOR_BATTLE_FIELD_BASE)
    {
        fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
        while (fld != NULL)
        {
            if (fld->base.flags & RESRC_FLAG_VISIBLE)
            {
                K_Fldrc_DrawTransparent(kwlnGetMainCamera(), fld->fieldData);
            }

            fld = (ResrcFld*)fld->base.next;
        }
    }

    return KWLNTASK_CONTINUE;
}

/* Update of 'draw trans field(sort)': when the sorted node list gUnk_008668f0 is not empty, swaps in the field
 * lights, takes the secondary light out of the world and draws the list back to front
 * (K_FldFrame_DrawSortedTransNodes) in one camera update, then restores the lights. */
// FUN_0019d530
void* K_SceneDraw_UpdateDrwTrnsFldSrtTask(KwlnTask* drwTrnsFldSrtTask)
{
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;

    if (gKClumpBlendList.count == 0)
    {
        return KWLNTASK_CONTINUE;
    }

    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;

    RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
    RpLightSetColor(kwlnGetDirectionalLight(), K_Scene_GetFldDirLightColor());
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                     K_Scene_GetFldDirLightMat(),
                     rwCOMBINEREPLACE);
    kwlnGetDirectionalLight()->object.object.flags = 3;
    kwlnGetDirectionalLight();

    RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
    {
        K_FldFrame_DrawSortedTransNodes(&gKClumpBlendList);
        RwCameraEndUpdate(kwlnGetMainCamera());
    }

    RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                     &directionalMatrix,
                     rwCOMBINEREPLACE);
    kwlnGetDirectionalLight()->object.object.flags = 3;
    kwlnGetDirectionalLight();

    return KWLNTASK_CONTINUE;
}

/* Update of 'draw opac field object': swaps in the field lights, draws the visible FLD models without alpha materials
 * (and their base models), puts the lights back, draws the second model list (effects), and for majors >= 200 draws
 * the fields and the two transparent-object passes (K_SceneDraw_DrawTransFldObjPreChar /
 * K_SceneDraw_DrawTransFldObjects) too. */
// FUN_0019d780
void* K_SceneDraw_UpdateDrwOpcFldObjTask(KwlnTask* drwOpcFldObjTask)
{
    ResrcModelFld* modelFld;
    ResrcModelFld* modelFld2;
    ResrcFld* fld;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;

    modelFld = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    modelFld2 = (ResrcModelFld*)MT_Scene_GetResListHead(SCENEDRAW_RESRC_TYPE_MODELFLD2);
    fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);

    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;

    if (fld == NULL)
    {
        return KWLNTASK_CONTINUE;
    }

    RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
    RpLightSetColor(kwlnGetDirectionalLight(), K_Scene_GetFldDirLightColor());
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                     K_Scene_GetFldDirLightMat(),
                     rwCOMBINEREPLACE);

    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
    {
        while (modelFld != NULL)
        {
            if (modelFld->base.flags & RESRC_FLAG_VISIBLE)
            {
                if (K_Clump_HasBlendPassEntries(modelFld->mdl->clumpState) == 0)
                {
                    mdlDraw(modelFld->mdl);
                    if (modelFld->shadowMdl != NULL &&
                        (modelFld->base.flags & RESRC_FLAG_DRAW_BASE))
                    {
                        mdlDraw(modelFld->shadowMdl);
                    }
                }
            }

            modelFld = (ResrcModelFld*)modelFld->base.next;
        }

        RwCameraEndUpdate(kwlnGetMainCamera());
    }
    else
    {
        K_Assert("k_sceneDraw.c", 0x100);
    }

    RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                     &directionalMatrix,
                     rwCOMBINEREPLACE);

    while (modelFld2 != NULL)
    {
        if (modelFld2->base.flags & RESRC_FLAG_VISIBLE)
        {
            mdlEffectCommitAndAdvance(modelFld2->mdl);
            mdlEffectFlushInLayer(modelFld2->mdl, 3);
        }

        modelFld2 = (ResrcModelFld*)modelFld2->base.next;
    }

    if (gMtScene->fldMajorId >= FLD_MAJOR_BATTLE_FIELD_BASE)
    {
        fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
        while (fld != NULL)
        {
            if (fld->base.flags & RESRC_FLAG_VISIBLE)
            {
                K_Fldrc_DrawTransparent(kwlnGetMainCamera(), fld->fieldData);
            }

            fld = (ResrcFld*)fld->base.next;
        }

        K_SceneDraw_DrawTransFldObjPreChar(drwOpcFldObjTask);
        K_SceneDraw_DrawTransFldObjects(drwOpcFldObjTask);
    }

    return KWLNTASK_CONTINUE;
}

/* With field lights and fog set, draws the visible FLD models whose clump state has alpha material lists (and their
 * base models) in one camera update. */
// FUN_0019db10
s32 K_SceneDraw_DrawTransFldObjects(KwlnTask* task)
{
    ResrcModelFld* modelFld;
    ResrcFld* fld;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;

    modelFld = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;

    if (fld == NULL)
    {
        return 0;
    }
    
        RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
        RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
        RpLightSetColor(kwlnGetDirectionalLight(), K_Scene_GetFldDirLightColor());
        RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                         K_Scene_GetFldDirLightMat(),
                         rwCOMBINEREPLACE);

        if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
        {
            if (gFogEnabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
                RwRenderStateSet(rwRENDERSTATEFOGCOLOR,
                                  PACK_RWRGBA(gFogRed, gFogGreen, gFogBlue, gFogAlpha));
                RwRenderStateSet(rwRENDERSTATEFOGTYPE, true);
            }

            while (modelFld != NULL)
            {
                if (modelFld->base.flags & RESRC_FLAG_VISIBLE)
                {
                    if (K_Clump_HasBlendPassEntries(modelFld->mdl->clumpState) == 1)
                    {
                        mdlDraw(modelFld->mdl);
                        if (modelFld->shadowMdl != NULL &&
                            (modelFld->base.flags & RESRC_FLAG_DRAW_BASE))
                        {
                            mdlDraw(modelFld->shadowMdl);
                        }
                    }
                }

                modelFld = (ResrcModelFld*)modelFld->base.next;
            }

            RwCameraEndUpdate(kwlnGetMainCamera());
        }
        else
        {
            K_Assert("k_sceneDraw.c", 0x151);
        }

        RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
        RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
        RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
        RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                         &directionalMatrix,
                         rwCOMBINEREPLACE);
    return 0;
}

// FUN_0019de40
void* K_SceneDraw_UpdateDrwTrnsFldObjTask(KwlnTask* drwTrnsFldObjTask)
{
    if (gMtScene->fldMajorId < FLD_MAJOR_BATTLE_FIELD_BASE)
    {
        K_SceneDraw_DrawTransFldObjects(drwTrnsFldObjTask);
    }

    return KWLNTASK_CONTINUE;
}
/* The same draw loop for the FLD models flagged for the pass before the characters (clump state list 6). */
// FUN_0019de80
s32 K_SceneDraw_DrawTransFldObjPreChar(KwlnTask* task)
{
    ResrcModelFld* modelFld;
    ResrcFld* fld;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;

    modelFld = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;

    if (fld == NULL)
    {
        return 0;
    }
        RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
        RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
        RpLightSetColor(kwlnGetDirectionalLight(), K_Scene_GetFldDirLightColor());
        RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                         K_Scene_GetFldDirLightMat(),
                         rwCOMBINEREPLACE);

        if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
        {
            if (gFogEnabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
                RwRenderStateSet(rwRENDERSTATEFOGCOLOR,
                                  PACK_RWRGBA(gFogRed, gFogGreen, gFogBlue, gFogAlpha));
                RwRenderStateSet(rwRENDERSTATEFOGTYPE, true);
            }

            while (modelFld != NULL)
            {
                if (modelFld->base.flags & RESRC_FLAG_VISIBLE)
                {
                    if (K_Clump_StateFlagIsSet(modelFld->mdl->clumpState) == 1)
                    {
                        mdlDraw(modelFld->mdl);
                        if (modelFld->shadowMdl != NULL &&
                            (modelFld->base.flags & RESRC_FLAG_DRAW_BASE))
                        {
                            mdlDraw(modelFld->shadowMdl);
                        }
                    }
                }

                modelFld = (ResrcModelFld*)modelFld->base.next;
            }

            RwCameraEndUpdate(kwlnGetMainCamera());
        }
        else
        {
            K_Assert("k_sceneDraw.c", 0x198);
        }

        RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
        RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
        RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
        RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                         &directionalMatrix,
                         rwCOMBINEREPLACE);

    return 0;
}
/* Task "draw trans field obj preChar" (priority 2095): the transparent field objects drawn before the character models; "PreChar" is the retail string, not the player character. */
// FUN_0019e1b0
void* K_SceneDraw_UpdateDrwTrnsFldObjPreCharTask(KwlnTask* drwTrnsFldObjPreCharTask)
{
    if (gMtScene->fldMajorId < FLD_MAJOR_BATTLE_FIELD_BASE)
    {
        K_SceneDraw_DrawTransFldObjPreChar(drwTrnsFldObjPreCharTask);
    }

    return KWLNTASK_CONTINUE;
}

/* qsort comparator over two ResrcModelChar pointers: orders by distance of the model to the main camera. */
// FUN_0019e1f0
s32 K_SceneDraw_CompareCharCameraDistance(const void* charPtr1, const void* charPtr2)
{
    RwFrame* cameraFrame;
    const ResrcModelChar* char1;
    const ResrcModelChar* char2;
    RwV3d diffToCam1;
    RwV3d diffToCam2;
    RwV3d cameraPos;

    cameraFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
    cameraPos = RwFrameGetLTM(cameraFrame)->pos;

    char1 = *(const ResrcModelChar**)charPtr1;
    char2 = *(const ResrcModelChar**)charPtr2;

    diffToCam1.x = mdlGetMatrix(char1->mdl)->pos.x - cameraPos.x;
    diffToCam1.y = mdlGetMatrix(char1->mdl)->pos.y - cameraPos.y;
    diffToCam1.z = mdlGetMatrix(char1->mdl)->pos.z - cameraPos.z;

    diffToCam2.x = mdlGetMatrix(char2->mdl)->pos.x - cameraPos.x;
    diffToCam2.y = mdlGetMatrix(char2->mdl)->pos.y - cameraPos.y;
    diffToCam2.z = mdlGetMatrix(char2->mdl)->pos.z - cameraPos.z;

    return (s32)(RwV3dLength(&diffToCam1) - RwV3dLength(&diffToCam2));
}

#pragma push
/* Keep the loop-invariant values out of the model/effect loops, as in K_SceneDraw_UpdateDrwTrnsNpcSrtTask (measured: 156 -> 32 -> 0 with the block-local effect counters). */
#pragma opt_loop_invariants on
/* Update of 'draw character model': collects the character resources (assert beyond the sort limit), sorts them far
 * to near when shouldSortChars is set, and draws each with the character light, its custom light or directional-only
 * light, then draws the NPCs and other models and restores all lights. */
// FUN_0019e330
void* K_SceneDraw_UpdateDrwChrMdlTask(KwlnTask* drwChrMdlTask)
{
    ResrcModelChar* charRes;
    ResrcModelNpc* npcRes;
    ResrcModelNpc* customNpcRes;
    ResrcModelUnk* modelUnk;
    ResrcLightNpc* npcLight;
    ResrcLightChar* charLight;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;
    RwRGBAReal secondaryDirectionalColor;
    RwMatrix secondaryDirectionalMatrix;
    RwV3d position;
    u32 charCount;
    s32 index;
    u32 flags;
    ResrcModelChar* charList[SCENEDRAW_MAX_SORTED_MODELS];

    charRes = (ResrcModelChar*)MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    npcRes = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    modelUnk = (ResrcModelUnk*)MT_Scene_GetResListHead(RESRC_TYPE_MODELUNK);
    npcLight = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    charLight = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    secondaryDirectionalColor = kwlnGetSecondaryLight()->color;
    secondaryDirectionalMatrix = ((RwFrame*)kwlnGetSecondaryLight()->object.object.parent)->modelling;
    memset(charList, 0, sizeof(charList));

    charCount = 0;
    while (charRes != NULL)
    {
        if (charCount >= SCENEDRAW_MAX_SORTED_MODELS)
        {
            K_Assert("k_sceneDraw.c", 0x1d7);
        }

        charList[charCount] = charRes;
        charRes = (ResrcModelChar*)charRes->base.next;
        charCount++;
    }

    if (gMtScene->shouldSortChars == true)
    {
        qsort(charList, charCount, sizeof(charList[0]), K_SceneDraw_CompareCharCameraDistance);
    }

    for (index = charCount - 1; index >= 0; index--)
    {
        RpLightSetColor(kwlnGetAmbientLight(), &charLight->ambientColor);
        RpLightSetColor(kwlnGetSecondaryLight(), &charLight->directionalColor);
        RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                         &charLight->directionalMat,
                         rwCOMBINEREPLACE);
        flags = charList[index]->base.flags;
        if (flags & RESRC_FLAG_CUSTOM_LIGHT)
        {
            RpLightSetColor(kwlnGetAmbientLight(), &charList[index]->ambientColor);
            RpLightSetColor(kwlnGetSecondaryLight(), &charList[index]->customDirColor);
            RpLightSetColor(kwlnGetDirectionalLight(), &charList[index]->lightColor);
            RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                             &charList[index]->customDirMat,
                             rwCOMBINEREPLACE);
            RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                             &charList[index]->directionalMat,
                             rwCOMBINEREPLACE);
        }
        else if (flags & RESRC_FLAG_DIRECTIONAL_ONLY)
        {
            RpLightSetColor(kwlnGetDirectionalLight(), &charList[index]->lightColor);
            RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                             &charList[index]->directionalMat,
                             rwCOMBINEREPLACE);
        }
        else
        {
            RpLightSetColor(kwlnGetDirectionalLight(), &charLight->secondDirColor);
            RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                             &charLight->secondDirMat,
                             rwCOMBINEREPLACE);
        }

        if (charList[index]->base.flags & RESRC_FLAG_VISIBLE)
        {
            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
            {
                s32 slot;

                mdlDraw(charList[index]->mdl);
                if (charList[index]->baseMdl != NULL &&
                    (charList[index]->base.flags & RESRC_FLAG_DRAW_BASE))
                {
                    mdlDraw(charList[index]->baseMdl);
                }

                for (slot = 0; slot < 3; slot++)
                {
                    if (charList[index]->effects[slot] != NULL)
                    {
                        if (mdlGetHelperPosition(charList[index]->mdl, 2, &position) == 0)
                        {
                            position = mdlGetMatrix(charList[index]->mdl)->pos;
                            position.y += 175.0f;
                        }

                        mdlEffectSetChildPositionVec(charList[index]->effects[slot], &position.x);
                        mdlEffectFlushInLayer((Model*)charList[index]->effects[slot], 5);
                    }
                }

                RwCameraEndUpdate(kwlnGetMainCamera());
            }
            else
            {
                K_Assert("k_sceneDraw.c", 0x225);
            }
        }
    }

    /* The NPC passes here (priority 2084) require RESRC_FLAG_VISIBLE and alpha 255: shared NPC light first,
     * then RESRC_FLAG_CUSTOM_LIGHT with each NPC's own light. Both draw baseMdl for RESRC_FLAG_DRAW_BASE and
     * flush up to three effects (helper 2, layer 5). NPCs below 255 go to 'draw trans NPC(sort)' (4183), which
     * sorts only when shouldSortNpcs is set and draws no baseMdl. mdlDraw still requires STREAMDONE, no NODRAW
     * and positive alpha. */
    if (npcRes != NULL)
    {
        RpLightSetColor(kwlnGetAmbientLight(), &npcLight->ambColor);
        RpLightSetColor(kwlnGetSecondaryLight(), &npcLight->dirColor);
        RpLightSetColor(kwlnGetDirectionalLight(), &npcLight->secondDirColor);
        RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                         &npcLight->dirMat,
                         rwCOMBINEREPLACE);
        RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                         &npcLight->secondDirMat,
                         rwCOMBINEREPLACE);

        if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
        {
            while (npcRes != NULL)
            {
                if (mdlGetColor(npcRes->mdl)->a < 255)
                {
                    npcRes = (ResrcModelNpc*)npcRes->base.next;
                    continue;
                }

                flags = npcRes->base.flags;
                if (!(flags & RESRC_FLAG_CUSTOM_LIGHT) && (flags & RESRC_FLAG_VISIBLE))
                {
                    s32 slot;

                    mdlDraw(npcRes->mdl);
                    if (npcRes->baseMdl != NULL && (npcRes->base.flags & RESRC_FLAG_DRAW_BASE))
                    {
                        mdlDraw(npcRes->baseMdl);
                    }

                    for (slot = 0; slot < 3; slot++)
                    {
                        if (npcRes->effects[slot] != NULL)
                        {
                            if (mdlGetHelperPosition(npcRes->mdl, 2, &position) == 0)
                            {
                                position = mdlGetMatrix(npcRes->mdl)->pos;
                                position.y += 175.0f;
                            }

                            mdlEffectSetChildPositionVec(npcRes->effects[slot], &position.x);
                            mdlEffectFlushInLayer((Model*)npcRes->effects[slot], 5);
                        }
                    }
                }

                npcRes = (ResrcModelNpc*)npcRes->base.next;
            }

            RwCameraEndUpdate(kwlnGetMainCamera());
        }
        else
        {
            K_Assert("k_sceneDraw.c", 0x262);
        }
    }

    customNpcRes = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    while (customNpcRes != NULL)
    {
        if (mdlGetColor(customNpcRes->mdl)->a < 255)
        {
            customNpcRes = (ResrcModelNpc*)customNpcRes->base.next;
            continue;
        }

        flags = customNpcRes->base.flags;
        if ((flags & RESRC_FLAG_CUSTOM_LIGHT) && (flags & RESRC_FLAG_VISIBLE))
        {
            RpLightSetColor(kwlnGetAmbientLight(), &customNpcRes->ambientColor);
            RpLightSetColor(kwlnGetSecondaryLight(), &customNpcRes->customDirColor);
            RpLightSetColor(kwlnGetDirectionalLight(), &customNpcRes->lightColor);
            RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                             &customNpcRes->customDirMat,
                             rwCOMBINEREPLACE);
            RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                             &customNpcRes->directionalMat,
                             rwCOMBINEREPLACE);

            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
            {
                s32 slot;

                mdlDraw(customNpcRes->mdl);
                if (customNpcRes->baseMdl != NULL && (customNpcRes->base.flags & RESRC_FLAG_DRAW_BASE))
                {
                    mdlDraw(customNpcRes->baseMdl);
                }

                for (slot = 0; slot < 3; slot++)
                {
                    if (customNpcRes->effects[slot] != NULL)
                    {
                        if (mdlGetHelperPosition(customNpcRes->mdl, 2, &position) == 0)
                        {
                            position = mdlGetMatrix(customNpcRes->mdl)->pos;
                            position.y += 175.0f;
                        }

                        mdlEffectSetChildPositionVec(customNpcRes->effects[slot], &position.x);
                        mdlEffectFlushInLayer((Model*)customNpcRes->effects[slot], 5);
                    }
                }

                RwCameraEndUpdate(kwlnGetMainCamera());
            }
            else
            {
                K_Assert("k_sceneDraw.c", 0x299);
            }
        }

        customNpcRes = (ResrcModelNpc*)customNpcRes->base.next;
    }

    while (modelUnk != NULL)
    {
        flags = modelUnk->base.flags;
        if ((flags & RESRC_FLAG_VISIBLE) && (flags & RESRC_FLAG_PERSONA))
        {
            RpLightSetColor(kwlnGetAmbientLight(), &modelUnk->ambientColor);
            RpLightSetColor(kwlnGetSecondaryLight(), &modelUnk->secondaryColor);
            RpLightSetColor(kwlnGetDirectionalLight(), &modelUnk->directionalColor);
            RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                             &modelUnk->secondaryMat,
                             rwCOMBINEREPLACE);
            RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                             &modelUnk->directionalMat,
                             rwCOMBINEREPLACE);

            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
            {
                mdlSetEffectLayer(modelUnk->mdl, MDL_EFFECT_LAYER_FRONT);
                mdlDraw(modelUnk->mdl);
                RwCameraEndUpdate(kwlnGetMainCamera());
            }
            else
            {
                K_Assert("k_sceneDraw.c", 0x2b7);
            }
        }

        modelUnk = (ResrcModelUnk*)modelUnk->base.next;
    }

    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetSecondaryLight(), &secondaryDirectionalColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                     &secondaryDirectionalMatrix,
                     rwCOMBINEREPLACE);
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                     &directionalMatrix,
                     rwCOMBINEREPLACE);

    return KWLNTASK_CONTINUE;
}
#pragma pop

/* qsort comparator over two ResrcModelNpc pointers: orders by distance of the model to the main camera. */
// FUN_0019ee40
s32 K_SceneDraw_CompareNpcDistToCamera(const void* npcPtr1, const void* npcPtr2)
{
    RwFrame* camFrame;
    const ResrcModelNpc* npc1;
    const ResrcModelNpc* npc2;
    RwV3d diffToCam1;
    RwV3d diffToCam2;
    RwV3d camPos;

    camFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
    camPos = RwFrameGetLTM(camFrame)->pos;

    npc1 = *(const ResrcModelNpc**)npcPtr1;
    npc2 = *(const ResrcModelNpc**)npcPtr2;

    diffToCam1.x = mdlGetMatrix(npc1->mdl)->pos.x - camPos.x;
    diffToCam1.y = mdlGetMatrix(npc1->mdl)->pos.y - camPos.y;
    diffToCam1.z = mdlGetMatrix(npc1->mdl)->pos.z - camPos.z;

    diffToCam2.x = mdlGetMatrix(npc2->mdl)->pos.x - camPos.x;
    diffToCam2.y = mdlGetMatrix(npc2->mdl)->pos.y - camPos.y;
    diffToCam2.z = mdlGetMatrix(npc2->mdl)->pos.z - camPos.z;

    return (s32)(RwV3dLength(&diffToCam1) - RwV3dLength(&diffToCam2));
}

#pragma push
/* Keep the loop-invariant values out of the model/effect loops (nd 862 -> 0). */
#pragma opt_loop_invariants on
/* Update of 'draw trans NPC(sort)': collects the npc resources whose model alpha is below 255, sorts them by camera
 * distance when shouldSortNpcs is set and draws the visible ones back to front with their custom light or the npc
 * light resource's lights, then draws their three attached effects. */
// FUN_0019EF80
void* K_SceneDraw_UpdateDrwTrnsNpcSrtTask(KwlnTask* drwTrnsNpcSrtTask)
{
    ResrcModelNpc* npcRes;
    ResrcLightNpc* npcLight;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;
    RwRGBAReal secondaryDirectionalColor;
    RwMatrix secondaryDirectionalMatrix;
    RwV3d position;
    s32 npcCount;
    s32 slot;
    u32 flags;
    ResrcModelNpc* npcList[SCENEDRAW_MAX_SORTED_MODELS];

    npcRes = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    npcLight = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    secondaryDirectionalColor = kwlnGetSecondaryLight()->color;
    secondaryDirectionalMatrix = ((RwFrame*)kwlnGetSecondaryLight()->object.object.parent)->modelling;
    memset(npcList, 0, sizeof(npcList));

    npcCount = 0;
    while (npcRes != NULL)
    {
        if (mdlGetColor(npcRes->mdl)->a < 255)
        {
            npcList[npcCount] = npcRes;
            npcCount++;
        }

        npcRes = (ResrcModelNpc*)npcRes->base.next;
    }

    if (gMtScene->shouldSortNpcs == true)
    {
        qsort(npcList, npcCount, sizeof(npcList[0]), K_SceneDraw_CompareNpcDistToCamera);
    }

    for (npcCount--; npcCount >= 0; npcCount--)
    {
        flags = npcList[npcCount]->base.flags;
        if (flags & RESRC_FLAG_VISIBLE)
        {
            if (flags & RESRC_FLAG_CUSTOM_LIGHT)
            {
                RpLightSetColor(kwlnGetAmbientLight(), &npcList[npcCount]->ambientColor);
                RpLightSetColor(kwlnGetSecondaryLight(), &npcList[npcCount]->customDirColor);
                RpLightSetColor(kwlnGetDirectionalLight(), &npcList[npcCount]->lightColor);
                RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                                 &npcList[npcCount]->customDirMat,
                                 rwCOMBINEREPLACE);
                RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                                 &npcList[npcCount]->directionalMat,
                                 rwCOMBINEREPLACE);
            }
            else
            {
                RpLightSetColor(kwlnGetAmbientLight(), &npcLight->ambColor);
                RpLightSetColor(kwlnGetSecondaryLight(), &npcLight->dirColor);
                RpLightSetColor(kwlnGetDirectionalLight(), &npcLight->secondDirColor);
                RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                                 &npcLight->dirMat,
                                 rwCOMBINEREPLACE);
                RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                                 &npcLight->secondDirMat,
                                 rwCOMBINEREPLACE);
            }

            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
            {
                mdlDraw(npcList[npcCount]->mdl);
                for (slot = 0; slot < 3; slot++)
                {
                    if (npcList[npcCount]->effects[slot] != NULL)
                    {
                        if (mdlGetHelperPosition(npcList[npcCount]->mdl, 2, &position) == 0)
                        {
                            position = mdlGetMatrix(npcList[npcCount]->mdl)->pos;
                            position.y += 175.0f;
                        }

                        mdlEffectSetChildPositionVec(npcList[npcCount]->effects[slot], &position.x);
                        mdlEffectFlushInLayer((Model*)npcList[npcCount]->effects[slot], 5);
                    }
                }

                RwCameraEndUpdate(kwlnGetMainCamera());
            }
            else
            {
                K_Assert("k_sceneDraw.c", 0x335);
            }
        }
    }

    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetSecondaryLight(), &secondaryDirectionalColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                     &secondaryDirectionalMatrix,
                     rwCOMBINEREPLACE);
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                     &directionalMatrix,
                     rwCOMBINEREPLACE);

    return KWLNTASK_CONTINUE;
}
#pragma pop

/* Update of 'draw persona model': for every visible RESRC_TYPE_MODELUNK resource that is not flagged persona it swaps
 * in that resource's own ambient / directional / secondary lights, draws the model in a camera update and then
 * restores the scene lights. */
// FUN_0019f470
void* K_SceneDraw_UpdateDrwPrsnaMdlTask(KwlnTask* drwPrsnaMdlTask)
{
    ResrcModelUnk* modelUnk;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;
    RwRGBAReal secondaryDirectionalColor;
    RwMatrix secondaryDirectionalMatrix;
    u32 flags;

    modelUnk = (ResrcModelUnk*)MT_Scene_GetResListHead(RESRC_TYPE_MODELUNK);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    secondaryDirectionalColor = kwlnGetSecondaryLight()->color;
    secondaryDirectionalMatrix = ((RwFrame*)kwlnGetSecondaryLight()->object.object.parent)->modelling;

    while (modelUnk != NULL)
    {
        flags = modelUnk->base.flags;
        if ((flags & RESRC_FLAG_VISIBLE) &&
            !(flags & RESRC_FLAG_PERSONA))
        {
            RpLightSetColor(kwlnGetAmbientLight(), &modelUnk->ambientColor);
            RpLightSetColor(kwlnGetSecondaryLight(), &modelUnk->secondaryColor);
            RpLightSetColor(kwlnGetDirectionalLight(), &modelUnk->directionalColor);
            RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                             &modelUnk->secondaryMat,
                             rwCOMBINEREPLACE);
            RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                             &modelUnk->directionalMat,
                             rwCOMBINEREPLACE);

            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
            {
                mdlSetEffectLayer(modelUnk->mdl, MDL_EFFECT_LAYER_FRONT);
                mdlDraw(modelUnk->mdl);
                RwCameraEndUpdate(kwlnGetMainCamera());
            }
            else
            {
                K_Assert("k_sceneDraw.c", 0x36b);
            }
        }

        modelUnk = (ResrcModelUnk*)modelUnk->base.next;
    }

    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetSecondaryLight(), &secondaryDirectionalColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent,
                     &secondaryDirectionalMatrix,
                     rwCOMBINEREPLACE);
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent,
                     &directionalMatrix,
                     rwCOMBINEREPLACE);

    return KWLNTASK_CONTINUE;
}

// FUN_0019f730
KwlnTask* K_SceneDraw_CreateTasks(KwlnTask* rootProcTask)
{
    KwlnTask* sceneDrawTask;

    sceneDrawTask = kwlnTaskCreateWithAutoPriority(rootProcTask, KWLN_PRIO_GAME_ROOT_BASE, "scene draw CTL", NULL, NULL, NULL);

    K_FldShadow_CreateShadowMapTask(sceneDrawTask);
    kwlnTaskCreate(sceneDrawTask, "draw opac field", KWLN_PRIO_DRAW_FIRST, K_SceneDraw_UpdateDrwOpcFldTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw opac field object", KWLN_PRIO_FIELD_OPAQUE_OBJECT, K_SceneDraw_UpdateDrwOpcFldObjTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw character model", KWLN_PRIO_DRAW_CHARACTER_MODEL, K_SceneDraw_UpdateDrwChrMdlTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw trans field obj preChar", KWLN_PRIO_EFFECT_ATTACH, K_SceneDraw_UpdateDrwTrnsFldObjPreCharTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw persona model", KWLN_PRIO_DRAW_PERSONA_MODEL, K_SceneDraw_UpdateDrwPrsnaMdlTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw trans field object", KWLN_PRIO_FIELD_TRANS_OBJECT, K_SceneDraw_UpdateDrwTrnsFldObjTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw trans field", KWLN_PRIO_FIELD_TRANS, K_SceneDraw_UpdateDrwTrnsFldTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw trans field(sort)", KWLN_PRIO_FIELD_TRANS_SORT, K_SceneDraw_UpdateDrwTrnsFldSrtTask, NULL, NULL);
    kwlnTaskCreate(sceneDrawTask, "draw trans NPC(sort)", KWLN_PRIO_FIELD_TRANS_SORT, K_SceneDraw_UpdateDrwTrnsNpcSrtTask, NULL, NULL);

    return sceneDrawTask;
}

/* Applies an RGBA colour scale to every FLD resource (FldRc_ScaleMaterialColors), hides the field resources when the
 * scale is zero, and scales the clear colour and the fog colour (from gFldFogBase*) by it. */
// FUN_0019f8f0
void K_Scene_SetFieldColorScale(const RwRGBAReal* color)
{
    ResrcFld* fld;
    RwRGBA clearColor;
    u32 fogColor;
    s32 clearRed;
    s32 clearGreen;
    s32 clearBlue;
    s32 clearAlpha;
    s32 fogRed;
    s32 fogGreen;
    s32 fogBlue;
    s32 fogAlpha;

    fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    while (fld != NULL)
    {
        FldRc_ScaleMaterialColors(fld->fieldData, color);
        fld = (ResrcFld*)fld->base.next;
    }

    if ((color->r <= 0.0f && color->g <= 0.0f && color->b <= 0.0f) || color->a <= 0.0f)
    {
        K_Scene_SetFieldResVisible(0, 1);
    }
    else
    {
        K_Scene_SetFieldResVisible(1, 1);
    }

    clearColor = *kwlnGetFieldBaseClearColor();
    fogColor = ((u32)gFldFogBaseAlpha << 24) |
               ((u32)gFldFogBaseRed << 16) |
               ((u32)gFldFogBaseGreen << 8) |
               (u32)gFldFogBaseBlue;

    clearRed = (s32)((f32)clearColor.r * color->r);
    clearGreen = (s32)((f32)clearColor.g * color->g);
    clearBlue = (s32)((f32)clearColor.b * color->b);
    clearAlpha = (s32)((f32)clearColor.a * color->a);

    if ((u32)clearAlpha > 0xff) clearAlpha = 0xff;
    if ((u32)clearBlue > 0xff) clearBlue = 0xff;
    if ((u32)clearGreen > 0xff) clearGreen = 0xff;
    if ((u32)clearRed > 0xff) clearRed = 0xff;
    kwlnSetClearColor((u8)clearRed, (u8)clearGreen, (u8)clearBlue, (u8)clearAlpha);

    fogRed = (s32)((f32)((fogColor >> 16) & 0xff) * color->r);
    fogGreen = (s32)((f32)((fogColor >> 8) & 0xff) * color->g);
    fogBlue = (s32)((f32)(fogColor & 0xff) * color->b);
    fogAlpha = (s32)((f32)((fogColor >> 24) & 0xff) * color->a);

    if ((u32)fogRed > 0xff) fogRed = 0xff;
    gFogRed = (u8)fogRed;
    if ((u32)fogGreen > 0xff) fogGreen = 0xff;
    gFogGreen = (u8)fogGreen;
    if ((u32)fogBlue > 0xff) fogBlue = 0xff;
    gFogBlue = (u8)fogBlue;
    if ((u32)fogAlpha > 0xff) fogAlpha = 0xff;
    gFogAlpha = (u8)fogAlpha;
}

// FUN_0019fd40
RwRGBAReal* K_Scene_GetFldAmbLightColor(void)
{
    ResrcFld* res;

    res = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    return &res->ambLightColor;
}

// FUN_0019fd70
RwRGBAReal* K_Scene_GetFldDirLightColor(void)
{
    ResrcFld* res;

    res = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    return &res->dirLightColor;
}

// FUN_0019fda0
RwMatrix* K_Scene_GetFldDirLightMat(void)
{
    ResrcFld* res;

    res = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    return &res->dirLightMat;
}

// FUN_0019fdd0
void K_Scene_SetFilterIndex(s32 value)
{
    MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    K_Fldrc_SetFilterIndex(gMtScene->fldFilterTask, value);
}
// FUN_0019fe20
void K_Scene_SetFilterType(u32 value)
{
    MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    K_Fldrc_SetFilterType(gMtScene->fldFilterTask, value);
}

// FUN_0019fe70
void K_Scene_SetFilterDuration(s32 value)
{
    MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    K_Fldrc_SetFilterDuration(gMtScene->fldFilterTask, value);
}

// FUN_0019fec0
void K_Scene_SetFilterAlpha(u32 value)
{
    MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    K_Fldrc_SetFilterAlpha(gMtScene->fldFilterTask, value);
}

/* Gives the first FLD resource ambient 0.3, directional 0.5 and a directional matrix turned -180 degrees about Y and
 * -45 degrees about X. */
// FUN_0019ff10
void K_Scene_SetDefaultFieldLight(void)
{
    ResrcFld* res;
    RwRGBAReal* ambientColor;
    RwRGBAReal* directionalColor;
    RwMatrix* directionalMatrix;
    f32 ambientValue;
    f32 directionalValue;
    RwV3d axis;
    res = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    ambientColor = &res->ambLightColor;
    res = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    directionalColor = &res->dirLightColor;
    res = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    directionalMatrix = &res->dirLightMat;
    ambientValue = 0.3f;
    directionalValue = 0.5f;

    ambientColor->r = ambientValue;
    ambientColor->g = ambientValue;
    ambientColor->b = ambientValue;
    ambientColor->a = 0.0f;
    directionalColor->r = directionalValue;
    directionalColor->g = directionalValue;
    directionalColor->b = directionalValue;
    directionalColor->a = 0.0f;
    RwMatrixSetIdentity(directionalMatrix);

    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    RwMatrixRotate(directionalMatrix, &axis, -180.0f, rwCOMBINEPOSTCONCAT);
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    RwMatrixRotate(directionalMatrix, &axis, -45.0f, rwCOMBINEPOSTCONCAT);
}

/* measured: K_Scene_SetFieldResVisible nd 61 -> 0 with opt_loop_invariants on (retail hoists the -3 mask and the 1 compare ahead of the model loop). */
#pragma push
#pragma opt_loop_invariants on
/* Shows or hides every FLD resource (and Field.unk_34 = !visible); with updateField = 1 also every FLD model
 * resource. */
// FUN_001a0040
void K_Scene_SetFieldResVisible(u32 visible, u32 updateField)
{
    ResrcFld* fld;
    ResrcModelFld* modelFld;

    fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    modelFld = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    for (; fld != NULL; fld = (ResrcFld*)fld->base.next)
    {
        if (visible == 1)
        {
            fld->base.flags |= RESRC_FLAG_VISIBLE;
            K_Field_Get()->fldHidden = 0;
        }
        else
        {
            fld->base.flags &= ~RESRC_FLAG_VISIBLE;
            K_Field_Get()->fldHidden = 1;
        }
    }

    if (updateField == 1)
    {
        for (; modelFld != NULL; modelFld = (ResrcModelFld*)modelFld->base.next)
        {
            if (visible == 1)
            {
                modelFld->base.flags |= RESRC_FLAG_VISIBLE;
            }
            else
            {
                modelFld->base.flags &= ~RESRC_FLAG_VISIBLE;
            }
        }
    }
}
#pragma pop

// FUN_001a0150
void SceneDraw_SetResVisible(u16 resTypeId, u32 visible)
{
    Resrc* res;

    res = MT_Scene_GetRes(resTypeId);
    if (res != NULL)
    {
        if (visible == 1)
        {
            res->flags |= RESRC_FLAG_VISIBLE;
        }
        else
        {
            res->flags &= ~RESRC_FLAG_VISIBLE;
        }
    }
}

// Provisional name: 'DarkHour': the set (random floors, boss floors, majors 30..38) is exact but the group name is a gloss; no retail name for the group
// FUN_001a01c0
u32 K_Scene_IsDarkHourField()
{
    if (K_Scene_IsRandomDungeonFloor() == 1)
    {
        return true;
    }
    if (K_Scene_IsBossFloor() == 1)
    {
        return true;
    }
    if (gMtScene->fldMajorId >= FLD_SCENE_DARK_HOUR_FIRST && gMtScene->fldMajorId <= FLD_SCENE_DARK_HOUR_LAST)
    {
        return true;
    }
    return false;
}

// FUN_001a0250
u32 K_Scene_IsRandomDungeonFloor(void)
{
    s32 fldMajor;

    fldMajor = gMtScene->fldMajorId;

    if ((fldMajor >= FLD_MAJOR_JOURNEY_BLOCK_FIRST && fldMajor <= FLD_MAJOR_JOURNEY_BLOCK_LAST && gMtScene->fldMinorId == 0) ||
        (fldMajor >= FLD_MAJOR_ANSWER_BLOCK_FIRST && fldMajor <= FLD_MAJOR_ANSWER_BLOCK_LAST && gMtScene->fldMinorId == 0))
    {
        return true;
    }

    return false;
}

// FUN_001a02c0
u32 K_Scene_IsBossFloor(void)
{
    s32 fldMajor;

    fldMajor = gMtScene->fldMajorId;
    if ((fldMajor >= FLD_MAJOR_BOSS_FIRST && fldMajor <= FLD_MAJOR_BOSS_LAST) || (fldMajor >= FLD_MAJOR_ANSWER_BOSS_FIRST && fldMajor <= FLD_MAJOR_ANSWER_BOSS_LAST))
    {
        return true;
    }

    return false;
}

// Provisional name: runev2 wn1 (50 wide-net runs): returns 1 in f004_010 (Answer dorm), f008_003 (Velvet Room) and f032_002 (Tartarus entrance) and 0 in the 26 other visited fields, exactly the set of the body; the consumers (k_unit.c:1119 destroys the follower models gFldUnitsPcMdl[1..3] in these fields, k_unit.c:222 selects the hero's own model variant (type 9, id 0x104) in these fields) make the meaning 'no following party', but party members stand at the Tartarus pad in f032_002 (two fixtures) while it returns 1, so 'HeroAlone' is not 'no party member in the field'
// FUN_001a0310
u32 K_Scene_IsHeroAloneField()
{
    if ((gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_VELVET_ROOM) ||
        (gMtScene->fldMajorId == FLD_MAJOR_DUNGEON && gMtScene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR) ||
        (gMtScene->fldMajorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
        (gMtScene->fldMajorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_52) ||
        (gMtScene->fldMajorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_53) ||
        (gMtScene->fldMajorId == FLD_MAJOR_MOONLIGHT_BRIDGE && gMtScene->fldMinorId == 1) ||
        (gMtScene->fldMajorId == FLD_MAJOR_UNDERGROUND && gMtScene->fldMinorId == 1) ||
        gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM ||
        gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL)
    {
        return true;
    }

    return false;
}

// FUN_001a0410
void K_Scene_SetShouldSortChars(u32 shouldSortChars)
{
    gMtScene->shouldSortChars = shouldSortChars;
}

// FUN_001a0420
void K_Scene_SetShouldSortNpcs(u32 shouldSortNpcs)
{
    gMtScene->shouldSortNpcs = shouldSortNpcs;
}

/* Sets or clears the custom-light flag of a character / npc / unk model resource (`customLight == 1` sets it,
 * anything else clears it). */
// FUN_001a0430
void SceneDraw_SetCustomLight(u16 resTypeId, u32 customLight)
{
    Resrc* res;
    u32 type;

    type = RESRC_GET_TYPE(resTypeId);
    if (type == RESRC_TYPE_MODELCHAR)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        if (res == NULL) return;
        if (customLight == 1)
        {
            res->flags |= RESRC_FLAG_CUSTOM_LIGHT;
            return;
        }
        else
        {
            res->flags &= ~RESRC_FLAG_CUSTOM_LIGHT;
            return;
        }
    }
    if (type == RESRC_TYPE_MODELNPC)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        if (res == NULL) return;
        if (customLight == 1)
        {
            res->flags |= RESRC_FLAG_CUSTOM_LIGHT;
            return;
        }
        else
        {
            res->flags &= ~RESRC_FLAG_CUSTOM_LIGHT;
            return;
        }
    }
    if (type == RESRC_TYPE_MODELUNK)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        if (res == NULL) return;
        if (customLight == 1) res->flags |= RESRC_FLAG_CUSTOM_LIGHT;
        else res->flags &= ~RESRC_FLAG_CUSTOM_LIGHT;
    }
}
/* Sets or clears the directional-light-only flag of a character / npc / unk model resource. */
// FUN_001a0590
void SceneDraw_SetDirectionalOnly(u16 resTypeId, u32 directionalOnly)
{
    Resrc* res;
    u32 type;

    type = RESRC_GET_TYPE(resTypeId);
    if (type == RESRC_TYPE_MODELCHAR)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        if (res == NULL) return;
        if (directionalOnly == 1)
        {
            res->flags |= RESRC_FLAG_DIRECTIONAL_ONLY;
            return;
        }
        else
        {
            res->flags &= ~RESRC_FLAG_DIRECTIONAL_ONLY;
            return;
        }
    }
    if (type == RESRC_TYPE_MODELNPC)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        if (res == NULL) return;
        if (directionalOnly == 1)
        {
            res->flags |= RESRC_FLAG_DIRECTIONAL_ONLY;
            return;
        }
        else
        {
            res->flags &= ~RESRC_FLAG_DIRECTIONAL_ONLY;
            return;
        }
    }
    if (type == RESRC_TYPE_MODELUNK)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        if (res == NULL) return;
        if (directionalOnly == 1) res->flags |= RESRC_FLAG_DIRECTIONAL_ONLY;
        else res->flags &= ~RESRC_FLAG_DIRECTIONAL_ONLY;
    }
}

// FUN_001a0700
void* K_Scene_GetResAmbLightColor(u16 resTypeId)
{
    Resrc* res;
    u32 type;

    type = RESRC_GET_TYPE(resTypeId);
    if (type == RESRC_TYPE_MODELCHAR)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelChar*)res)->ambientColor;
    }
    if (type == RESRC_TYPE_MODELNPC)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelNpc*)res)->ambientColor;
    }
    if (type == RESRC_TYPE_MODELUNK)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelUnk*)res)->ambientColor;
    }
    return NULL;
}

// FUN_001a07f0
RwRGBAReal* K_Scene_GetResDirLightColor(u16 resTypeId)
{
    Resrc* res;
    u32 type;

    type = RESRC_GET_TYPE(resTypeId);
    if (type == RESRC_TYPE_MODELCHAR)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelChar*)res)->lightColor;
    }
    if (type == RESRC_TYPE_MODELNPC)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelNpc*)res)->lightColor;
    }
    if (type == RESRC_TYPE_MODELUNK)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelUnk*)res)->directionalColor;
    }
    return NULL;
}

// FUN_001a08e0
void* K_Scene_GetResDirLightMat(u16 resTypeId)
{
    Resrc* res;
    u32 type;

    type = RESRC_GET_TYPE(resTypeId);
    if (type == RESRC_TYPE_MODELCHAR)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelChar*)res)->directionalMat;
    }
    if (type == RESRC_TYPE_MODELNPC)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelNpc*)res)->directionalMat;
    }
    if (type == RESRC_TYPE_MODELUNK)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
        return res == NULL ? NULL : &((ResrcModelUnk*)res)->directionalMat;
    }
    return NULL;
}

// FUN_001a09d0
RwRGBAReal* K_Scene_GetCharAmbLightColor(void)
{
    ResrcLightChar* res;

    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        return &res->ambientColor;
    }
    return NULL;
}

// FUN_001a0a10
RwRGBAReal* K_Scene_GetCharDirLightColor()
{
    ResrcLightChar* res;

    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        return &res->directionalColor;
    }

    return NULL;
}

// FUN_001a0a50
RwMatrix* K_Scene_GetCharDirLightMat()
{
    ResrcLightChar* res;

    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        return &res->directionalMat;
    }
    return NULL;
}

/* Resets the character light resource (RESRC_TYPE_LIGHTCHAR) to its defaults: ambient 0.7 grey, directional 0.8 grey,
 * the second directional colour black, and both directional matrices turned -180 degrees about Y and -45 degrees
 * about X. */
// FUN_001a0a90
void K_Scene_InitCharLight()
{
    RwRGBAReal* ambientColor;
    RwRGBAReal* directionalColor;
    RwMatrix* directionalMat;
    RwRGBAReal* secondDirColor;
    RwMatrix* secondDirMat;
    ResrcLightChar* res;
    f32 ambientValue;
    f32 directionalValue;
    RwV3d axis;

    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        ambientColor = &res->ambientColor;
    }
    else
    {
        ambientColor = NULL;
    }
    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        directionalColor = &res->directionalColor;
    }
    else
    {
        directionalColor = NULL;
    }
    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        directionalMat = &res->directionalMat;
    }
    else
    {
        directionalMat = NULL;
    }
    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        secondDirColor = &res->secondDirColor;
    }
    else
    {
        secondDirColor = NULL;
    }
    res = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    if (res != NULL)
    {
        secondDirMat = &res->secondDirMat;
    }
    else
    {
        secondDirMat = NULL;
    }
    ambientValue = 0.7f;

    ambientColor->r = ambientValue;
    ambientColor->g = ambientValue;
    ambientColor->b = ambientValue;
    ambientColor->a = 0.0f;
    directionalValue = 0.8f;
    directionalColor->r = directionalValue;
    directionalColor->g = directionalValue;
    directionalColor->b = directionalValue;
    directionalColor->a = 0.0f;
    secondDirColor->r = 0.0f;
    secondDirColor->g = 0.0f;
    secondDirColor->b = 0.0f;
    secondDirColor->a = 0.0f;
    RwMatrixSetIdentity(directionalMat);
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    RwMatrixRotate(directionalMat, &axis, -180.0f, rwCOMBINEPOSTCONCAT);
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    RwMatrixRotate(directionalMat, &axis, -45.0f, rwCOMBINEPOSTCONCAT);
    RwMatrixSetIdentity(secondDirMat);
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    RwMatrixRotate(secondDirMat, &axis, -180.0f, rwCOMBINEPOSTCONCAT);
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    RwMatrixRotate(secondDirMat, &axis, -45.0f, rwCOMBINEPOSTCONCAT);
}

// FUN_001a0d00
RwRGBAReal* K_Scene_GetNpcAmbLightColor(void)
{
    ResrcLightNpc* res;

    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        return &res->ambColor;
    }
    return NULL;
}

// FUN_001a0d40
RwRGBAReal* K_Scene_GetNpcDirLightColor(void)
{
    ResrcLightNpc* res;

    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        return &res->dirColor;
    }
    return NULL;
}

// FUN_001a0d80
RwMatrix* K_Scene_GetNpcDirLightMat(void)
{
    ResrcLightNpc* res;

    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        return &res->dirMat;
    }
    return NULL;
}

// FUN_001A0DC0
void SceneDraw_SetResVisibleChecked(u16 resTypeId, u32 visible)
{
    Resrc* res;

    // behind gotos; the guard-clause spelling folds the second into the first.
    if (gMtScene->resManager != NULL)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
    }
    else
    {
        return;
    }
    if (visible == 1)
    {
        res->flags |= RESRC_FLAG_VISIBLE;
    }
    else
    {
        res->flags &= ~RESRC_FLAG_VISIBLE;
    }
}

// FUN_001A0E50
void SceneDraw_SetResPersona(u16 resTypeId, u32 persona)
{
    Resrc* res;

    // behind gotos; the guard-clause spelling folds the second into the first.
    if (gMtScene->resManager != NULL)
    {
        res = resrcMngGetRes(gMtScene->resManager, resTypeId);
    }
    else
    {
        return;
    }
    if (persona == 1)
    {
        res->flags |= RESRC_FLAG_PERSONA;
    }
    else
    {
        res->flags &= ~RESRC_FLAG_PERSONA;
    }
}

/* Resets the npc light resource (RESRC_TYPE_LIGHTNPC) to its defaults: ambient 0.3 grey, directional 0.5 grey, and
 * its directional matrices turned -180 degrees about Y and -45 degrees about X. */
// FUN_001a0ee0
void K_Scene_InitNpcLight()
{
    RwRGBAReal* ambientColor;
    RwRGBAReal* directionalColor;
    RwMatrix* directionalMat;
    RwRGBAReal* secondDirColor;
    RwMatrix* secondDirMat;
    ResrcLightNpc* res;
    f32 ambientValue;
    f32 directionalValue;
    RwV3d axis;

    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        ambientColor = &res->ambColor;
    }
    else
    {
        ambientColor = NULL;
    }
    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        directionalColor = &res->dirColor;
    }
    else
    {
        directionalColor = NULL;
    }
    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        directionalMat = &res->dirMat;
    }
    else
    {
        directionalMat = NULL;
    }
    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        secondDirColor = &res->secondDirColor;
    }
    else
    {
        secondDirColor = NULL;
    }
    res = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    if (res != NULL)
    {
        secondDirMat = &res->secondDirMat;
    }
    else
    {
        secondDirMat = NULL;
    }
    ambientValue = 0.3f;

    ambientColor->r = ambientValue;
    ambientColor->g = ambientValue;
    ambientColor->b = ambientValue;
    ambientColor->a = 0.0f;
    directionalValue = 0.5f;
    directionalColor->r = directionalValue;
    directionalColor->g = directionalValue;
    directionalColor->b = directionalValue;
    directionalColor->a = 0.0f;
    secondDirColor->r = 0.0f;
    secondDirColor->g = 0.0f;
    secondDirColor->b = 0.0f;
    secondDirColor->a = 0.0f;
    RwMatrixSetIdentity(directionalMat);
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    RwMatrixRotate(directionalMat, &axis, -180.0f, rwCOMBINEPOSTCONCAT);
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    RwMatrixRotate(directionalMat, &axis, -45.0f, rwCOMBINEPOSTCONCAT);
    RwMatrixSetIdentity(secondDirMat);
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    RwMatrixRotate(secondDirMat, &axis, -180.0f, rwCOMBINEPOSTCONCAT);
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    RwMatrixRotate(secondDirMat, &axis, -45.0f, rwCOMBINEPOSTCONCAT);
}
// FUN_001a1150
RwMatrix* K_Scene_GetCameraResMatrix(void)
{
    ResrcType20* res;
    RwMatrix* value;

    res = (ResrcType20*)MT_Scene_GetResListHead(RESRC_TYPE_20);
    value = NULL;
    if (res != NULL)
    {
        value = res->fieldMatrix;
    }
    return value;
}

// FUN_001a1190
f32 K_Scene_GetCameraResFov(void)
{
    ResrcType20* res;
    f32 value;

    res = (ResrcType20*)MT_Scene_GetResListHead(RESRC_TYPE_20);
    value = 0.0f;
    if (res != NULL)
    {
        value = res->value104;
    }
    return value;
}

// FUN_001a11d0
u32 K_Scene_IsCameraResFixed()
{
    ResrcType20* res;
    u32 value;

    res = (ResrcType20*)MT_Scene_GetResListHead(RESRC_TYPE_20);
    value = (res != NULL);
    if (value != 0)
    {
        value = res->state == 1;
    }
    return value;
}



/* measured: retail keeps the global load in its own destination instead of propagating it. */
#pragma opt_propagation off
/* Aims a camera from `position` at `target`: at = normalised (target - position), right = at x up, up = at x right
 * (up defaults to +Y), written into the camera frame's matrix. */
// FUN_001a1210
void K_CameraLookAtBasis(RwCamera* camera, const RwV3d* position, const RwV3d* target, const RwV3d* referenceUp)
{
    RwV3d defaultUp;
    RwFrame* record;
    RwMatrix* matrix;
    RwV3d* refVec;
    f32 forwardY;
    f32 forwardX;

    defaultUp = sKSceneDrawDefaultUp;
    if (referenceUp == NULL)
    {
        refVec = &defaultUp;
    }
    else
    {
        refVec = (RwV3d*)referenceUp;
    }
    record = camera->object.object.parent;
    matrix = &record->modelling;
    record->modelling.pos = *position;
    record->modelling.at.x = target->x - record->modelling.pos.x;
    record->modelling.at.y = target->y - record->modelling.pos.y;
    record->modelling.at.z = target->z - record->modelling.pos.z;
    RwV3dNormalize(&matrix->at, &matrix->at);
    matrix->right.x = matrix->at.y * refVec->z - matrix->at.z * refVec->y;
    matrix->right.y = matrix->at.z * refVec->x - matrix->at.x * refVec->z;
    forwardY = matrix->at.y;
    forwardX = matrix->at.x;
    matrix->right.z = forwardX * refVec->y - forwardY * refVec->x;
    RwV3dNormalize(&matrix->right, &matrix->right);
    matrix->up.x = matrix->at.y * matrix->right.z - matrix->at.z * matrix->right.y;
    matrix->up.y = matrix->at.z * matrix->right.x - matrix->at.x * matrix->right.z;
    matrix->up.z = matrix->at.x * matrix->right.y - matrix->at.y * matrix->right.x;
    RwV3dNormalize(&matrix->up, &matrix->up);
    RwMatrixUpdate(matrix);
    RwFrameUpdateObjects(record);
}
#pragma opt_propagation reset

/* RwTexDictionaryForAllTextures callback: prints the texture's name and filter mode, registers the texture with the
 * texture manager when it is not known yet and appends its name to the list in `data` (KSceneListNode). */
// FUN_001a13b0
RwTexture* K_Scene_AppendTextureToList(RwTexture* texture, void* data)
{
    KSceneListNode** listHead = data;
    KSceneListNode* allocation;
    KSceneListNode** tail;
    u8 filterMode;

    filterMode = texture->filterAddressing;
    printf("%s filter mode = %x\n", texture->name, filterMode);
    if (func_004d1170(func_004d11f0(), texture->name) != NULL)
    {
        return texture;
    }

    func_004d1110(func_004d11f0(), texture);
    allocation = RwCalloc(1, sizeof(*allocation), rwMEMHINTDUR_GLOBAL);
    strcpy(allocation->name, texture->name);
    if (*listHead == NULL)
    {
        *listHead = allocation;
    }
    else
    {
        tail = &(*listHead)->next;
        while (*tail != NULL)
        {
            tail = &(*tail)->next;
        }
        *tail = allocation;
    }

    return texture;
}

/* Each K_Scene_AppendTextureToList node begins with the texture name. Look it up again in the texture manager
 * (func_004d11f0 / func_004d1170), pass the result to RwTextureDestroy and free the node. Names already
 * registered when the list was built were not added. */
// FUN_001a14c0
void K_Scene_DestroyTextureList(KSceneListNode* list)
{
    KSceneListNode* next;
    void* manager;
    void* resource;
    KSceneListNode* current;

    current = list;
    while (current != NULL)
    {
        next = current->next;
        manager = func_004d11f0();
        resource = func_004d1170(manager, current);
        RwTextureDestroy(resource);
        RwFree(current);
        current = next;
    }
}

// FUN_001a1540
/* Retail ignores the arguments and returns 0; callers pass a K_Assert-like
 * (value, unused, line, file) set, so the prototype accepts four. */
void* K_SceneDraw_ShowDebugText(s32 value, s32 unused, s32 line, const char* file)
{
    return KWLNTASK_CONTINUE;
}








// Retail state 5 converts alphaStep to a clamped byte, increments alpha by alphaStep/8 until the target, then advances the state; the final test in state 7 reads colorB twice.
#pragma push
#pragma opt_lifetimes on /* measured: K_SceneDraw_UpdateKskWindowTask 217 -> 16 edit instructions (task, work and counter are coloured in retail's order) */
/* States: 0 builds the five screen quads (K_SceneDraw_CreateScreenQuads), 1-4 grow the four border strips (top, right, bottom, left),
 * 5 fades the fill in, 6 idle (K_SceneDraw_LayoutKskWindow redraws it when the rect or the fov changes), 7 fades out,
 * 8 stops; the quads are rendered in the 3D pass while the request flag is 1. */
// FUN_001a1550
void* K_SceneDraw_UpdateKskWindowTask(KwlnTask* task)
{
    KWindowTaskWork* work;
    KWindowQuad* quad;
    RwV3d* vertex;
    RwRGBA* colors;
    RwRGBA color;
    RwRGBA lastColor;
    s32 i;
    s32 quadIndex;
    f32 alpha;

    work = (KWindowTaskWork*)task->workData;
    switch (work->state)
    {
    case 0:
        work->renderData = K_SceneDraw_CreateScreenQuads(5, 0x48);
        work->colorDataA = func_00494be0();
        work->colorDataA->color = work->colorA;
        work->colorDataB = func_00494be0();
        work->alphaStep = (f32)work->colorB.a;
        work->colorB.a = 0;
        work->colorDataB->color = work->colorB;
        for (i = 0; i < 4; i++)
        {
            K_SceneDraw_SetScreenQuadMaterial(work->renderData, i, work->colorDataA);
            quadIndex = i * 4;
            colors = (RwRGBA*)((KWindowRenderData*)work->renderData)->layout->preLitLum + quadIndex;
            color = sKskWindowQuadColor;
            colors[0] = color;
            colors[1] = color;
            colors[2] = color;
            colors[3] = color;
            vertex = (RwV3d*)((KWindowRenderData*)work->renderData)->layout->morphTarget->verts + quadIndex;
            vertex[0].x = 0.0f;
            vertex[0].y = 0.0f;
            vertex[1].x = 0.0f;
            vertex[1].y = 0.0f;
            vertex[2].x = 0.0f;
            vertex[2].y = 0.0f;
            vertex[3].x = 0.0f;
            vertex[3].y = 0.0f;
            K_SceneDraw_ProjectScreenQuad(vertex, K_SceneDraw_DepthToViewZ(0xffd0));
        }
        K_SceneDraw_SetScreenQuadMaterial(work->renderData, 4, work->colorDataB);
        colors = (RwRGBA*)((KWindowRenderData*)work->renderData)->layout->preLitLum + 16;
        lastColor = sKskWindowQuadColor;
        colors[0] = lastColor;
        colors[1] = lastColor;
        colors[2] = lastColor;
        colors[3] = lastColor;
        quad = (KWindowQuad*)((KWindowRenderData*)work->renderData)->layout->morphTarget->verts + 4;
        quad->vertex[0].x = (f32)work->rect.x;
        quad->vertex[0].y = (f32)work->rect.y;
        quad->vertex[1].x = (f32)(work->rect.x + work->rect.w);
        quad->vertex[1].y = (f32)work->rect.y;
        quad->vertex[2].x = (f32)work->rect.x;
        quad->vertex[2].y = (f32)(work->rect.y + work->rect.h);
        quad->vertex[3].x = (f32)(work->rect.x + work->rect.w);
        quad->vertex[3].y = (f32)(work->rect.y + work->rect.h);
        K_SceneDraw_ProjectScreenQuad(quad->vertex, K_SceneDraw_DepthToViewZ(0xffc0));
        RpGeometryUnlock(((KWindowRenderData*)work->renderData)->layout);
        work->state++;
        /* fall through */
    default:
        break;
    case 1:
        RpGeometryLock(((KWindowRenderData*)work->renderData)->layout, 2);
        if (!(work->horizontalOffset < (f32)work->rect.w))
        {
            work->horizontalOffset = (f32)work->rect.w;
            work->state++;
        }
        quad = (KWindowQuad*)((KWindowRenderData*)work->renderData)->layout->morphTarget->verts;
        quad->vertex[0].x = (f32)work->rect.x;
        quad->vertex[0].y = (f32)work->rect.y;
        quad->vertex[1].x = (f32)work->rect.x + work->horizontalOffset;
        quad->vertex[1].y = (f32)work->rect.y;
        quad->vertex[2].x = (f32)work->rect.x;
        quad->vertex[2].y = (f32)(work->rect.y + 2);
        quad->vertex[3].x = (f32)work->rect.x + work->horizontalOffset;
        quad->vertex[3].y = (f32)(work->rect.y + 2);
        K_SceneDraw_ProjectScreenQuad(quad->vertex, K_SceneDraw_DepthToViewZ(0xffd0));
        work->horizontalOffset = work->horizontalOffset + (f32)work->rect.w / 2.0f;
        RpGeometryUnlock(((KWindowRenderData*)work->renderData)->layout);
        break;
    case K_WINDOW_DRAW_RIGHT_EDGE:
        RpGeometryLock(((KWindowRenderData*)work->renderData)->layout, 2);
        if (!(work->verticalOffset < (f32)work->rect.h))
        {
            work->verticalOffset = (f32)work->rect.h;
            work->state++;
        }
        quad = (KWindowQuad*)((KWindowRenderData*)work->renderData)->layout->morphTarget->verts + 1;
        quad->vertex[0].x = (f32)(work->rect.x + work->rect.w - 2);
        quad->vertex[0].y = (f32)work->rect.y;
        quad->vertex[1].x = (f32)(work->rect.x + work->rect.w);
        quad->vertex[1].y = (f32)work->rect.y;
        quad->vertex[2].x = (f32)(work->rect.x + work->rect.w - 2);
        quad->vertex[2].y = (f32)work->rect.y + work->verticalOffset;
        quad->vertex[3].x = (f32)(work->rect.x + work->rect.w);
        quad->vertex[3].y = (f32)work->rect.y + work->verticalOffset;
        K_SceneDraw_ProjectScreenQuad(quad->vertex, K_SceneDraw_DepthToViewZ(0xffd0));
        work->verticalOffset = work->verticalOffset + (f32)work->rect.h / 2.0f;
        RpGeometryUnlock(((KWindowRenderData*)work->renderData)->layout);
        break;
    case K_WINDOW_DRAW_BOTTOM_EDGE:
        RpGeometryLock(((KWindowRenderData*)work->renderData)->layout, 2);
        if (!(work->horizontalInset < (f32)work->rect.w))
        {
            work->horizontalInset = (f32)work->rect.w;
            work->state++;
        }
        quad = (KWindowQuad*)((KWindowRenderData*)work->renderData)->layout->morphTarget->verts + 2;
        quad->vertex[0].x = (f32)(work->rect.x + work->rect.w) - work->horizontalInset;
        quad->vertex[0].y = (f32)(work->rect.y + work->rect.h - 2);
        quad->vertex[1].x = (f32)(work->rect.x + work->rect.w);
        quad->vertex[1].y = (f32)(work->rect.y + work->rect.h - 2);
        quad->vertex[2].x = (f32)(work->rect.x + work->rect.w) - work->horizontalInset;
        quad->vertex[2].y = (f32)(work->rect.y + work->rect.h);
        quad->vertex[3].x = (f32)(work->rect.x + work->rect.w);
        quad->vertex[3].y = (f32)(work->rect.y + work->rect.h);
        K_SceneDraw_ProjectScreenQuad(quad->vertex, K_SceneDraw_DepthToViewZ(0xffd0));
        work->horizontalInset = work->horizontalInset + (f32)work->rect.w / 2.0f;
        RpGeometryUnlock(((KWindowRenderData*)work->renderData)->layout);
        break;
    case K_WINDOW_DRAW_LEFT_EDGE:
        RpGeometryLock(((KWindowRenderData*)work->renderData)->layout, 2);
        if (!(work->verticalInset < (f32)work->rect.h))
        {
            work->verticalInset = (f32)work->rect.h;
            work->state++;
        }
        quad = (KWindowQuad*)((KWindowRenderData*)work->renderData)->layout->morphTarget->verts + 3;
        quad->vertex[0].x = (f32)work->rect.x;
        quad->vertex[0].y = (f32)(work->rect.y + work->rect.h) - work->verticalInset;
        quad->vertex[1].x = (f32)(work->rect.x + 2);
        quad->vertex[1].y = (f32)(work->rect.y + work->rect.h) - work->verticalInset;
        quad->vertex[2].x = (f32)work->rect.x;
        quad->vertex[2].y = (f32)(work->rect.y + work->rect.h);
        quad->vertex[3].x = (f32)(work->rect.x + 2);
        quad->vertex[3].y = (f32)(work->rect.y + work->rect.h);
        K_SceneDraw_ProjectScreenQuad(quad->vertex, K_SceneDraw_DepthToViewZ(0xffd0));
        work->verticalInset = work->verticalInset + (f32)work->rect.h / 2.0f;
        RpGeometryUnlock(((KWindowRenderData*)work->renderData)->layout);
        break;
    case K_WINDOW_FADE_IN:
        i = (u8)work->alphaStep; /* target alpha shares the scratch int; a separate local hoists the colorB.a load above the conversion */
        if (work->colorB.a < i)
        {
            alpha = (f32)work->colorB.a;
            work->colorB.a = (u8)(alpha + work->alphaStep / 8.0f);
        }
        else
        {
            work->colorB.a = (u8)work->alphaStep;
            work->state++;
        }
        work->colorDataB->color = work->colorB;
        break;
    case K_WINDOW_LAYOUT:
        K_SceneDraw_LayoutKskWindow(task, &work->rect);
        break;
    case K_WINDOW_FADE_OUT:
        if (work->colorB.a > 0)
        {
            work->colorB.a--;
        }
        if (work->colorA.a > 0)
        {
            work->colorA.a--;
        }
        work->colorDataA->color = work->colorA;
        work->colorDataB->color = work->colorB;
        if (work->colorB.a == 0 && work->colorB.a == 0)
        {
            work->state++;
        }
        break;
    case K_WINDOW_STOP:
        return KWLNTASK_STOP;
    }
    if (work->fieldOfView != K_View_GetFov(kwlnGetMainCamera()))
    {
        K_SceneDraw_LayoutKskWindow(task, &work->rect);
    }
    if (kwlnTaskIsPriorityGateBOpen() == 1 && work->request == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        ((KWindowRenderData*)work->renderData)->renderHook(((KWindowRenderData*)work->renderData));
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop


 

// FUN_001A2170
void K_SceneDraw_DestroyKskWindowTask(KwlnTask* task)
{
    KWindowTaskWork* work;

    work = (KWindowTaskWork*)task->workData;
    func_00494cc0(work->colorDataA);
    func_00494cc0(work->colorDataB);
    K_SceneDraw_DestroyScreenQuads(work->renderData);
    RwFree(work->buffer);
    RwFree(task->workData);
}

/* Creates the "ksk window" frame task (priority 0x106f): keeps the rectangle and the two colours and a work buffer of
 * (x / 8) * (y / 8) + 0x20 bytes; the update task draws a bordered translucent box that grows out of the corner and
 * fades. */
// FUN_001A2200
KwlnTask* K_SceneDraw_CreateKskWindowTask(KwlnTask* parent, const RwRect* rect, const RwRGBA* colorA, const RwRGBA* colorB)
{
    KwlnTask* task;
    KWindowTaskWork* work;
    s32* bufferSize;
    void** buffer;

    work = RwCalloc(1, sizeof(KWindowTaskWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                                          "ksk window",
                                          K_SceneDraw_UpdateKskWindowTask,
                                          K_SceneDraw_DestroyKskWindowTask,
                                          work);
    work->request = 1;
    work->rect = *rect;
    work->colorA = *colorA;
    work->colorB = *colorB;
    bufferSize = &work->bufferSize;
    *bufferSize = (rect->x / 8) * (rect->y / 8) + 0x20;
    buffer = &work->buffer;
    *buffer = RwCalloc(1, *bufferSize, rwMEMHINTDUR_GLOBAL);
    work->bufferAlias = *buffer;

    return task;
}

// Provisional name: 'Animating': states other than 6 and 8 of the ksk window (state meanings unnamed); never ran
// FUN_001A2390
u32 K_SceneDraw_IsKskWindowAnimating(const KwlnTask* task)
{
    const KWindowTaskWork* work;

    work = (const KWindowTaskWork*)task->workData;
    if (work->state == K_WINDOW_LAYOUT || work->state == K_WINDOW_STOP)
    {
        return 0;
    }
    return 1;
}

// FUN_001A23D0
void K_SceneDraw_SetKskWindowRequest(KwlnTask* task, u32 request)
{
    KWindowTaskWork* work;

    work = (KWindowTaskWork*)task->workData;
    work->request = request;
}

/* measured: staged borders with propagation and constant pullout off, nd 478 -> 0. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Lays out the border and fill quads of a ksk window for a new rectangle. */
// FUN_001A23E0
void K_SceneDraw_LayoutKskWindow(KwlnTask* task, const RwRect* rect)
{
    KWindowTaskWork* work;
    RwRect localRect;
    s32 right;
    s32 bottom;

    localRect = *rect;
    work = (KWindowTaskWork*)task->workData;
    if (work->state != K_WINDOW_LAYOUT)
    {
        return;
    }

    RpGeometryLock(((KWindowRenderData*)work->renderData)->layout, 2); /* rpGEOMETRYLOCKVERTICES */

    /* Top border. */
    {
        KWindowQuad* quad;
        f32 leftX;
        f32 topY;
        f32 rightX;
        f32 bottomY;

        quad = (KWindowQuad*)
            ((KWindowRenderData*)work->renderData)->layout->morphTarget->verts;
        leftX = (f32)localRect.x;
        quad[0].vertex[0].x = leftX;
        topY = (f32)localRect.y;
        quad[0].vertex[0].y = topY;
        right = localRect.x + localRect.w;
        rightX = (f32)right;
        quad[0].vertex[1].x = rightX;
        quad[0].vertex[1].y = topY;
        quad[0].vertex[2].x = leftX;
        bottomY = (f32)(localRect.y + 2);
        quad[0].vertex[2].y = bottomY;
        quad[0].vertex[3].x = rightX;
        quad[0].vertex[3].y = bottomY;
        K_SceneDraw_ProjectScreenQuad(quad[0].vertex, K_SceneDraw_DepthToViewZ(0xfff0));
    }

    /* Right border. */
    {
        KWindowQuad* quad;
        KWindowQuad* border;
        f32 leftX;
        f32 topY;
        f32 rightX;
        f32 bottomY;

        quad = (KWindowQuad*)
            ((KWindowRenderData*)work->renderData)->layout->morphTarget->verts;
        border = &quad[1];
        leftX = (f32)(right - 2);
        quad[1].vertex[0].x = leftX;
        topY = (f32)localRect.y;
        quad[1].vertex[0].y = topY;
        rightX = (f32)right;
        quad[1].vertex[1].x = rightX;
        quad[1].vertex[1].y = topY;
        quad[1].vertex[2].x = leftX;
        bottom = localRect.y + localRect.h;
        bottomY = (f32)bottom;
        quad[1].vertex[2].y = bottomY;
        quad[1].vertex[3].x = rightX;
        quad[1].vertex[3].y = bottomY;
        K_SceneDraw_ProjectScreenQuad(border->vertex, K_SceneDraw_DepthToViewZ(0xfff0));
    }

    /* Bottom border. */
    {
        KWindowQuad* quad;
        KWindowQuad* border;
        f32 leftX;
        f32 topY;
        f32 rightX;
        f32 bottomY;

        quad = (KWindowQuad*)
            ((KWindowRenderData*)work->renderData)->layout->morphTarget->verts;
        border = &quad[2];
        leftX = (f32)localRect.x;
        quad[2].vertex[0].x = leftX;
        topY = (f32)(bottom - 2);
        quad[2].vertex[0].y = topY;
        rightX = (f32)right;
        quad[2].vertex[1].x = rightX;
        quad[2].vertex[1].y = topY;
        quad[2].vertex[2].x = leftX;
        bottomY = (f32)bottom;
        quad[2].vertex[2].y = bottomY;
        quad[2].vertex[3].x = rightX;
        quad[2].vertex[3].y = bottomY;
        K_SceneDraw_ProjectScreenQuad(border->vertex, K_SceneDraw_DepthToViewZ(0xfff0));
    }

    /* Left border. */
    {
        KWindowQuad* quad;
        KWindowQuad* border;
        f32 leftX;
        f32 topY;
        f32 rightX;
        f32 bottomY;

        quad = (KWindowQuad*)
            ((KWindowRenderData*)work->renderData)->layout->morphTarget->verts;
        border = &quad[3];
        leftX = (f32)localRect.x;
        quad[3].vertex[0].x = leftX;
        topY = (f32)localRect.y;
        quad[3].vertex[0].y = topY;
        rightX = (f32)(localRect.x + 2);
        quad[3].vertex[1].x = rightX;
        quad[3].vertex[1].y = topY;
        quad[3].vertex[2].x = leftX;
        bottomY = (f32)bottom;
        quad[3].vertex[2].y = bottomY;
        quad[3].vertex[3].x = rightX;
        quad[3].vertex[3].y = bottomY;
        K_SceneDraw_ProjectScreenQuad(border->vertex, K_SceneDraw_DepthToViewZ(0xfff0));
    }

    /* Window fill. */
    {
        KWindowQuad* quad;
        KWindowQuad* border;
        f32 leftX;
        f32 topY;
        f32 rightX;
        f32 bottomY;

        quad = (KWindowQuad*)
            ((KWindowRenderData*)work->renderData)->layout->morphTarget->verts;
        border = &quad[4];
        leftX = (f32)localRect.x;
        quad[4].vertex[0].x = leftX;
        topY = (f32)localRect.y;
        quad[4].vertex[0].y = topY;
        rightX = (f32)right;
        quad[4].vertex[1].x = rightX;
        quad[4].vertex[1].y = topY;
        quad[4].vertex[2].x = leftX;
        bottomY = (f32)bottom;
        quad[4].vertex[2].y = bottomY;
        quad[4].vertex[3].x = rightX;
        quad[4].vertex[3].y = bottomY;
        K_SceneDraw_ProjectScreenQuad(border->vertex, K_SceneDraw_DepthToViewZ(0xffe0));
    }

    RpGeometryUnlock(((KWindowRenderData*)work->renderData)->layout);
}
#pragma pop

/*
 * The task below owns the small text/value editor used by the debug window.
 * Its work area is deliberately kept separate from KWindowTaskWork above:
 * the retail task stores the manager at KwlnTask::workData and all offsets
 * below are relative to that manager block.
 */








static RwRGBA sWindowValueColor = { 128, 255, 128, 255 };
static char sWindowEntryFormat[4] = "%s";
static char sWindowStringFormat[8] = " %s";
static char sWindowTrueLabel[8] = "  TRUE";
static char sWindowFalseLabel[8] = " FALSE";
static char sWindowIntFormat[8] = " %8d";
static char sWindowHexFormat[8] = " 0x%08X";
static char sWindowFloatFormat[8] = " %4.2f";

/* Draws the rows of a ksk list box with their values. */
// FUN_001A2720
void K_SceneDraw_DrawKskListBoxEntries(KwlnTask* task)
{
    KWindowManagerWork* work = task->workData;
    KWindowEntry* entry = work->entries;
    RwV2d pos;
    s32 index;

    pos.x = work->x + 2;
    pos.y = work->y + 2;
    index = 0;
    while (entry != NULL) {
        if (index < work->firstVisible) {
            entry = entry->next;
        } else {
            if (index > (work->firstVisible + work->visibleRows) - 1) {
                break;
            }
            H_Dbprt_Fmt3D(pos, sWindowEntryFormat, entry->name);
            switch (entry->type) {
            case KLBOX_ENTRY_LABEL:
                break;
            case KLBOX_ENTRY_TEXT:
                pos.x = work->x + work->width - 2 - (strlen(entry->text) + 1) * 12;
                H_Dbprt_FmtCol3D(pos, sWindowValueColor, sWindowStringFormat, entry->text);
                break;
            case KLBOX_ENTRY_ON_OFF: {
                s32 right = work->x + work->width - 2;
                pos.x = right - (strlen(&gFalseText) + 1) * 12;
                if (entry->intValue == 1) {
                    H_Dbprt_FmtCol3D(pos, sWindowValueColor, sWindowTrueLabel);
                } else {
                    H_Dbprt_FmtCol3D(pos, sWindowValueColor, sWindowFalseLabel);
                }
                break;
            }
            case KLBOX_ENTRY_INT:
                if (entry->flags == 0) {
                    pos.x = work->x + work->width - 110;
                    H_Dbprt_FmtCol3D(pos, sWindowValueColor, sWindowIntFormat, entry->intValue);
                } else {
                    pos.x = work->x + work->width - 134;
                    H_Dbprt_FmtCol3D(pos, sWindowValueColor, sWindowHexFormat, entry->intValue);
                }
                break;
            case KLBOX_ENTRY_FLOAT:
                pos.x = work->x + work->width - 98;
                H_Dbprt_FmtCol3D(pos, sWindowValueColor, sWindowFloatFormat, (double)entry->floatValue);
                break;
            }
            pos.x = work->x + 2;
            pos.y += 12.0f;
            entry = entry->next;
        }
        index++;
    }
}

/* The list-box manager task: opens the window, then edits the selected entry from the pad. */
// FUN_001A2A80
void* K_SceneDraw_UpdateKskListBoxTask(KwlnTask* task)
{
    KWindowManagerWork* manager;
    KWindowEntry* entry;
    RpGeometry* layout;
    KWindowQuad* quad;
    RwRGBA* tile;
    RwRGBA tint;
    u32 step;
    s32 visible;

    manager = (KWindowManagerWork*)task->workData;
    switch (manager->state)
    {
    case 0:
        if (manager->request == 1)
        {
            manager->state++;
        }
        break;
    case 1:
        switch (manager->mode)
        {
        case 0:
        {
            /* retail loads the four values right to left into $a3..$a0 before it clears and fills the rect */
            s32 height = manager->height;
            s32 width = manager->width;
            s32 y = manager->y;
            s32 x = manager->x;
            RwRect rect = { x, y, width, height };
            RwRGBA colorA = sKskWindowColor0A;
            RwRGBA colorB = sKskWindowColor0B;

            manager->windowTask = K_SceneDraw_CreateKskWindowTask(task, &rect, &colorA, &colorB);
            sKskWindowTint.r = 0xe3;
            sKskWindowTint.g = 0x4a;
            sKskWindowTint.b = 0;
            sKskWindowTint.a = 0xff;
            break;
        }
        case 1:
        {
            s32 height = manager->height;
            s32 width = manager->width;
            s32 y = manager->y;
            s32 x = manager->x;
            RwRect rect = { x, y, width, height };
            RwRGBA colorA = sKskWindowColor1A;
            RwRGBA colorB = sKskWindowColor1B;

            manager->windowTask = K_SceneDraw_CreateKskWindowTask(task, &rect, &colorA, &colorB);
            sKskWindowTint.r = 0x54;
            sKskWindowTint.g = 0;
            sKskWindowTint.b = 0;
            sKskWindowTint.a = 0xff;
            break;
        }
        case 2:
        {
            s32 height = manager->height;
            s32 width = manager->width;
            s32 y = manager->y;
            s32 x = manager->x;
            RwRect rect = { x, y, width, height };
            RwRGBA colorA = sKskWindowColor2A;
            RwRGBA colorB = sKskWindowColor2B;

            manager->windowTask = K_SceneDraw_CreateKskWindowTask(task, &rect, &colorA, &colorB);
            sKskWindowTint.r = 0xe3;
            sKskWindowTint.g = 0x4a;
            sKskWindowTint.b = 0;
            sKskWindowTint.a = 0xff;
            break;
        }
        case 3:
        {
            s32 height = manager->height;
            s32 width = manager->width;
            s32 y = manager->y;
            s32 x = manager->x;
            RwRect rect = { x, y, width, height };
            RwRGBA colorA = sKskWindowColor3A;
            RwRGBA colorB = sKskWindowColor3B;

            manager->windowTask = K_SceneDraw_CreateKskWindowTask(task, &rect, &colorA, &colorB);
            sKskWindowTint.r = 0x40;
            sKskWindowTint.g = 0x40;
            sKskWindowTint.b = 0x40;
            sKskWindowTint.a = 0xff;
            break;
        }
        }
        manager->renderData = K_SceneDraw_CreateScreenQuads(1, 0x48);
        manager->colorData = func_00494be0();
        ((KWindowColorData*)manager->colorData)->color = sKskCursorBarColor;
        K_SceneDraw_SetScreenQuadMaterial(manager->renderData, 0, manager->colorData);
        layout = ((KWindowRenderData*)manager->renderData)->layout;
        tile = layout->preLitLum;
        tint = sKskWindowTint;
        tile[0] = tint;
        tile[1] = tint;
        tile[2] = tint;
        tile[3] = tint;
        quad = (KWindowQuad*)((KWindowRenderData*)manager->renderData)->layout->morphTarget->verts;
        quad->vertex[0].x = 0.0f;
        quad->vertex[0].y = 0.0f;
        quad->vertex[1].x = 0.0f;
        quad->vertex[1].y = 0.0f;
        quad->vertex[2].x = 0.0f;
        quad->vertex[2].y = 0.0f;
        quad->vertex[3].x = 0.0f;
        quad->vertex[3].y = 0.0f;
        K_SceneDraw_ProjectScreenQuad(quad->vertex, K_SceneDraw_DepthToViewZ(0xfff0));
        RpGeometryUnlock(((KWindowRenderData*)manager->renderData)->layout);
        manager->state++;
        break;
    case K_LIST_BOX_WAIT_WINDOW:
        if (K_SceneDraw_IsKskWindowAnimating(manager->windowTask) != 1)
        {
            K_SceneDraw_LayoutKskWindow(manager->windowTask, (RwRect*)&manager->x);
            manager->state++;
        }
        break;
    case K_LIST_BOX_INPUT:
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_L2)
        {
            sKskListL2HoldFrames++;
        }
        else
        {
            sKskListL2HoldFrames = 0;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_R2)
        {
            sKskListR2HoldFrames++;
        }
        else
        {
            sKskListR2HoldFrames = 0;
        }
        if (manager->request == 1 && manager->entryCount != 0)
        {
            if (!(manager->flags & 1))
            {
                layout = ((KWindowRenderData*)manager->renderData)->layout;
                RpGeometryLock(layout, 2);
                quad = (KWindowQuad*)((KWindowRenderData*)manager->renderData)->layout->morphTarget->verts;
                quad->vertex[0].x = (f32)(manager->x + 2);
                quad->vertex[0].y = (f32)(manager->y + 2 + manager->cursor * 12);
                quad->vertex[1].x = (f32)(manager->x + 2 + (manager->width - 4));
                quad->vertex[1].y = (f32)(manager->y + 2 + manager->cursor * 12);
                quad->vertex[2].x = (f32)(manager->x + 2);
                quad->vertex[2].y = (f32)(manager->y + 0xe + manager->cursor * 12);
                quad->vertex[3].x = (f32)(manager->x + 2 + (manager->width - 4));
                quad->vertex[3].y = (f32)(manager->y + 0xe + manager->cursor * 12);
                K_SceneDraw_ProjectScreenQuad(quad->vertex, K_SceneDraw_DepthToViewZ(0xfff0));
                RpGeometryUnlock(((KWindowRenderData*)manager->renderData)->layout);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                ((KWindowRenderData*)manager->renderData)->renderHook((KWindowRenderData*)manager->renderData);
            }
            K_SceneDraw_DrawKskListBoxEntries(task);
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP)
            {
                visible = (manager->visibleRows > manager->entryCount) ? manager->entryCount : manager->visibleRows;
                manager->cursor--;
                if (manager->cursor < 0)
                {
                    manager->cursor = 0;
                    manager->firstVisible--;
                    if (manager->firstVisible < 0)
                    {
                        manager->cursor = visible - 1;
                        manager->firstVisible = manager->entryCount - visible;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN)
            {
                visible = (manager->visibleRows > manager->entryCount) ? manager->entryCount : manager->visibleRows;
                manager->cursor++;
                if (manager->cursor >= visible)
                {
                    manager->cursor = visible - 1;
                    manager->firstVisible++;
                    if (manager->firstVisible + visible > manager->entryCount)
                    {
                        manager->cursor = 0;
                        manager->firstVisible = 0;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT)
            {
                entry = sdkLboxFindEntry(task, sdkLboxGetSelectedId(task));
                if (entry != NULL)
                {
                    switch (entry->type)
                    {
                    case KLBOX_ENTRY_LABEL:
                    case KLBOX_ENTRY_TEXT:
                        break;
                    case KLBOX_ENTRY_ON_OFF:
                        entry->intValue = entry->intValue != 1;
                        break;
                    case KLBOX_ENTRY_INT:
                        entry->intValue++;
                        if (entry->intValue > entry->maxValue)
                        {
                            entry->intValue = entry->minValue;
                        }
                        break;
                    case KLBOX_ENTRY_FLOAT:
                        entry->floatValue += 0.01f;
                        if (entry->floatValue > (f32)entry->maxValue)
                        {
                            entry->floatValue = (f32)entry->minValue;
                        }
                        break;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT)
            {
                entry = sdkLboxFindEntry(task, sdkLboxGetSelectedId(task));
                if (entry != NULL)
                {
                    switch (entry->type)
                    {
                    case KLBOX_ENTRY_LABEL:
                    case KLBOX_ENTRY_TEXT:
                        break;
                    case KLBOX_ENTRY_ON_OFF:
                        entry->intValue = entry->intValue != 1;
                        break;
                    case KLBOX_ENTRY_INT:
                        entry->intValue--;
                        if (entry->intValue < entry->minValue)
                        {
                            entry->intValue = entry->maxValue;
                        }
                        break;
                    case KLBOX_ENTRY_FLOAT:
                        entry->floatValue -= 0.01f;
                        if (entry->floatValue < (f32)entry->minValue)
                        {
                            entry->floatValue = (f32)entry->maxValue;
                        }
                        break;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1)
            {
                entry = sdkLboxFindEntry(task, sdkLboxGetSelectedId(task));
                if (entry != NULL)
                {
                    switch (entry->type)
                    {
                    case KLBOX_ENTRY_LABEL:
                    case KLBOX_ENTRY_TEXT:
                        break;
                    case KLBOX_ENTRY_ON_OFF:
                        entry->intValue = entry->intValue != 1;
                        break;
                    case KLBOX_ENTRY_INT:
                        entry->intValue += 10;
                        if (entry->intValue > entry->maxValue)
                        {
                            entry->intValue = entry->minValue;
                        }
                        break;
                    case KLBOX_ENTRY_FLOAT:
                        entry->floatValue += 0.1f;
                        if (entry->floatValue > (f32)entry->maxValue)
                        {
                            entry->floatValue = (f32)entry->minValue;
                        }
                        break;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1)
            {
                entry = sdkLboxFindEntry(task, sdkLboxGetSelectedId(task));
                if (entry != NULL)
                {
                    switch (entry->type)
                    {
                    case KLBOX_ENTRY_LABEL:
                    case KLBOX_ENTRY_TEXT:
                        break;
                    case KLBOX_ENTRY_ON_OFF:
                        entry->intValue = entry->intValue != 1;
                        break;
                    case KLBOX_ENTRY_INT:
                        entry->intValue -= 10;
                        if (entry->intValue < entry->minValue)
                        {
                            entry->intValue = entry->maxValue;
                        }
                        break;
                    case KLBOX_ENTRY_FLOAT:
                        entry->floatValue -= 0.1f;
                        if (entry->floatValue < (f32)entry->minValue)
                        {
                            entry->floatValue = (f32)entry->maxValue;
                        }
                        break;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2)
            {
                entry = sdkLboxFindEntry(task, sdkLboxGetSelectedId(task));
                step = 1;
                if (entry != NULL)
                {
                    if (sKskListL2HoldFrames >= 0x96)
                    {
                        step = 10;
                    }
                    switch (entry->type)
                    {
                    case KLBOX_ENTRY_LABEL:
                    case KLBOX_ENTRY_TEXT:
                        break;
                    case KLBOX_ENTRY_ON_OFF:
                        entry->intValue = entry->intValue != 1;
                        break;
                    case KLBOX_ENTRY_INT:
                        entry->intValue += step * 100;
                        if (entry->intValue > entry->maxValue)
                        {
                            entry->intValue = entry->minValue;
                        }
                        break;
                    case KLBOX_ENTRY_FLOAT:
                        entry->floatValue += (f32)step;
                        if (entry->floatValue > (f32)entry->maxValue)
                        {
                            entry->floatValue = (f32)entry->minValue;
                        }
                        break;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2)
            {
                entry = sdkLboxFindEntry(task, sdkLboxGetSelectedId(task));
                step = 1;
                if (entry != NULL)
                {
                    if (sKskListR2HoldFrames >= 0x96)
                    {
                        step = 10;
                    }
                    switch (entry->type)
                    {
                    case KLBOX_ENTRY_LABEL:
                    case KLBOX_ENTRY_TEXT:
                        break;
                    case KLBOX_ENTRY_ON_OFF:
                        entry->intValue = entry->intValue != 1;
                        break;
                    case KLBOX_ENTRY_INT:
                        entry->intValue -= step * 100;
                        if (entry->intValue < entry->minValue)
                        {
                            entry->intValue = entry->maxValue;
                        }
                        break;
                    case KLBOX_ENTRY_FLOAT:
                        entry->floatValue -= (f32)step;
                        if (entry->floatValue < (f32)entry->minValue)
                        {
                            entry->floatValue = (f32)entry->maxValue;
                        }
                        break;
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
            {
                entry = sdkLboxFindEntry(task, sdkLboxGetSelectedId(task));
                if (entry != NULL && entry->callback != NULL)
                {
                    KWindowCallbackArgs args;

                    switch (entry->type)
                    {
                    case KLBOX_ENTRY_LABEL:
                        if (entry->callbackValue != NULL)
                        {
                            args.value = NULL;
                            args.data = entry->callbackValue;
                            entry->callback(&args);
                        }
                        else
                        {
                            entry->callback(NULL);
                        }
                        break;
                    case KLBOX_ENTRY_TEXT:
                        if (entry->callbackValue != NULL)
                        {
                            args.value = entry->text;
                            args.data = entry->callbackValue;
                            entry->callback(&args);
                        }
                        else
                        {
                            entry->callback(entry->text);
                        }
                        break;
                    case KLBOX_ENTRY_ON_OFF:
                    case KLBOX_ENTRY_INT:
                        if (entry->callbackValue != NULL)
                        {
                            args.value = &entry->intValue;
                            args.data = entry->callbackValue;
                            entry->callback(&args);
                        }
                        else
                        {
                            entry->callback(&entry->intValue);
                        }
                        break;
                    case KLBOX_ENTRY_FLOAT:
                        if (entry->callbackValue != NULL)
                        {
                            args.value = &entry->floatValue;
                            args.data = entry->callbackValue;
                            entry->callback(&args);
                        }
                        else
                        {
                            entry->callback(&entry->floatValue);
                        }
                        break;
                    }
                }
            }
        }
        break;
    case 4: /* a table entry of its own in retail's jump table */
        break;
    case K_LIST_BOX_STOP:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
 
// FUN_001A3A60
void K_SceneDraw_DestroyKskListBoxTask(KwlnTask* task)
{
    KWindowManagerWork* manager;

    manager = (KWindowManagerWork*)task->workData;
    sdkLboxClearEntries(task);
    if (manager->colorData != NULL)
    {
        func_00494cc0(manager->colorData);
    }
    if (manager->renderData != NULL)
    {
        K_SceneDraw_DestroyScreenQuads(manager->renderData);
    }
    RwFree(task->workData);
}

// FUN_001A3AE0
KwlnTask* sdkLboxCreate(KwlnTask* parent, u32 x, u32 y)
{
    return K_SceneDraw_CreateKskListBoxTask(parent, x, y, 0);
}

/* Creates the "ksk list box" task at (x, y): allocates a KWindowManagerWork of 0x80 x 0x80 with 10 visible rows and the given mode, updated by
 * K_SceneDraw_UpdateKskListBoxTask and freed by K_SceneDraw_DestroyKskListBoxTask. */
// FUN_001A3B10
KwlnTask* K_SceneDraw_CreateKskListBoxTask(KwlnTask* parent, u32 x, u32 y, u32 mode)
{
    KWindowManagerWork* manager;
    KwlnTask* task;

    manager = (KWindowManagerWork*)RwCalloc(1, sizeof(KWindowManagerWork),
                                             rwMEMHINTDUR_GLOBAL);
    if (manager == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                                          "ksk list box",
                                          K_SceneDraw_UpdateKskListBoxTask,
                                          K_SceneDraw_DestroyKskListBoxTask,
                                          manager);
    manager->x = (s32)x;
    manager->y = (s32)y;
    manager->width = 0x80;
    manager->height = 0x80;
    manager->visibleRows = 10;
    manager->mode = (s32)mode;
    return task;
}

// Provisional name: the 'list box' role of bit 0 (no cursor highlight); never ran
// FUN_001A3BE0
void K_SceneDraw_SetKskListBoxFlags(KwlnTask* task, u32 flags)
{
    ((KWindowManagerWork*)task->workData)->flags = flags;
}

// FUN_001A3BF0
void sdkLboxSetRequest(KwlnTask* task, u32 request)
{
    KWindowManagerWork* manager;

    manager = (KWindowManagerWork*)task->workData;
    manager->request = request;
    if (manager->windowTask != NULL)
    {
        K_SceneDraw_SetKskWindowRequest(manager->windowTask, request);
    }
}

/* Resizes a list-box window to fit its rows. */
// FUN_001A3C30
void sdkLboxFitToEntries(KwlnTask* task)
{
    KWindowManagerWork* manager;
    KWindowEntry* entry;
    u32 maxWidth;
    s32 width;
    s32 height;
    s32 lineCount;

    manager = (KWindowManagerWork*)task->workData;
    entry = manager->entries;
    maxWidth = 0;
    while (entry != NULL)
    {
        width = strlen(entry->name);
        switch (entry->type)
        {
            case KLBOX_ENTRY_LABEL:
                break;
            case KLBOX_ENTRY_TEXT:
                width += strlen(entry->text) + 1;
                break;
            case KLBOX_ENTRY_ON_OFF:
                width += strlen(&gFalseText) + 1;
                break;
            case KLBOX_ENTRY_INT:
                if (entry->flags == 0)
                {
                    width += 9;
                }
                else
                {
                    width += 11;
                }
                break;
            case KLBOX_ENTRY_FLOAT:
                width += 8;
                break;
        }
        if (maxWidth < (u32)width)
        {
            maxWidth = (u32)width;
        }
        entry = entry->next;
    }

    manager->width = maxWidth * 12 + 4;
    lineCount = manager->entryCount * 12 + 4;
    height = manager->visibleRows * 12 + 4;
    manager->height = height;
    if (lineCount < height)
    {
        manager->height = lineCount;
    }
    if (manager->windowTask != NULL)
    {
        K_SceneDraw_LayoutKskWindow(manager->windowTask, (RwRect*)&manager->x);
    }
}

/* Adds `count` rows from a KWindowEntryDescriptor table: the name row (sdkLboxAddEntry), then by descriptor type the
 * text / TRUE-FALSE / integer / float value and the optional callback. */
// FUN_001A3DC0
void sdkLboxAddDescriptors(KwlnTask* task, const KWindowEntryDescriptor* descriptors,
                   u32 count)
{
    u32 i;
    u32 id;

    i = 0;
    while (i < count)
    {
        id = sdkLboxAddEntry(task, descriptors->name);
        switch (descriptors->type)
        {
            case KLBOX_ENTRY_LABEL:
                break;
            case KLBOX_ENTRY_TEXT:
                sdkLboxSetEntryText(task, id, descriptors->text);
                break;
            case KLBOX_ENTRY_ON_OFF:
                sdkLboxSetEntryToggle(task, id, descriptors->value);
                break;
            case KLBOX_ENTRY_INT:
                sdkLboxSetEntryInt(task, id, descriptors->value,
                              descriptors->minValue, descriptors->maxValue,
                              descriptors->flags);
                break;
            case KLBOX_ENTRY_FLOAT:
                sdkLboxSetEntryFloat(task, id, descriptors->value,
                              descriptors->minValue, descriptors->maxValue);
                break;
        }
        if (descriptors->callback != NULL)
        {
            sdkLboxSetCallback(task, id, descriptors->callback);
        }
        i++;
        descriptors++;
    }
}
