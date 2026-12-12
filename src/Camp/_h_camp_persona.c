/*
 * _h_camp_persona.c: part of the h_camp.c translation unit, included by it (docs/tu_split.md).
 * One compile unit with one pooled-literal set: retail's pool holds one `__FILE__` literal per part,
 * and this part starts at or before the first user of its own. Cut at the function at
 * 0x133780, the first function of the part; moving the cut moves text between two files.
 */


/* Camp persona display control state (0x12c bytes, matching the retail task work area). */
typedef struct CampPersonaDispCtlWork
{
    u32 state;
    u32 personaId;
    u32 pad_08;
    u32 tint;
    f32 depth;
    f32 slideStep;
    f32 slideX; // Provisional name: slidePosition was not wrong and slideX only names the axis the draw call shows
    f32 y;
    void* parseRequest;
    HCdvd* cdvd;
    void* resource;
    char path[0x100];
} CampPersonaDispCtlWork;

/* Update of the persona display control task: requests camp/persona/pst_XXX.tmx for the persona, waits for the file
 * and parses it into a texture (state machine over the cdvd request and the async parse). */
// FUN_00133780
void* h_campPersonaUpdateDispCtlDrawTask(KwlnTask* task)
{
    CampPersonaDispCtlWork* work;
    u32 wasReady;
    HCdvd* cdvd;
    work = (CampPersonaDispCtlWork*)task->workData;
    switch (work->state) {
    case 0:
        if (work->personaId != 0) {
            sprintf(work->path, "camp/persona/pst_%03X.tmx", work->personaId);
            cdvd = H_Cdvd_Request(work->path, HCDVD_FILENORMAL);
            work->cdvd = cdvd;
            work->state = 1;
            work->slideX = 700.0f;
            work->y = -117.0f;
            work->slideStep = 10.0f;
        } else {
            work->state = 3;
        }
        break;
    case 1:
        cdvd = work->cdvd;
        if (H_Cdvd_IsFileLoaded(cdvd) != 0) {
            work->parseRequest = hsfdAsyncRequest(
                HSFD_ASYNC_TEXTURE, work->path, 0, 0, 0, 0, 0, 0, 0, 0,
                "_h_camp_persona.c", 0x3c0);
            work->state = 2;
        }
        break;
    case CAMP_PERSONA_DISPLAY_WAIT_PARSE:
        work->resource =
            hsfdAsyncTakeResult(work->parseRequest, &wasReady, NULL);
        if (wasReady != 0) {
            work->parseRequest = NULL;
            cdvd = work->cdvd;
            H_Cdvd_Destroy(cdvd);
            work->cdvd = NULL;
            work->state = 3;
        }
        break;
    case CAMP_PERSONA_DISPLAY_READY:
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}


typedef struct CampTextureParserWork
{
    void* stream;
    HCdvd* cdvd;
} CampTextureParserWork;

typedef struct CampCommuRootWork
{
    s32 state;                          // 0x00
    s32 selected;                       // 0x04
    s32 firstVisible;                   // 0x08
    s32 frame;                          // 0x0c
    s32 linkCount;                      // 0x10
    s32 portrait;                       // 0x14
    s32 portraitFrames[2];               // 0x18
    s32 linkIds[SOCIAL_LINK_COUNT];          // 0x20
    u8 pad_98[0xb8];
    HCdvd* cdvd;                         // 0x150
    u8 pad_154[4];
    HCdvd* cardArchives[2];              // 0x158
    u8 pad_160[4];
    struct HSfdAsyncEntry* streamRequests[2]; // 0x164
    void* cardTextures[2];               // 0x16c
    KwlnTask* portraitTask;              // 0x174: the portrait loader child (h_campComuUpdateFileSetupTask / h_campComuDestroyFileSetupTask)
    u8 pad_178[0x28];
} CampCommuRootWork;
typedef char CampCommuRootWorkSize[(sizeof(CampCommuRootWork) == 0x1a0) ? 1 : -1];


extern void h_campPersonaDestroyDispCtlDrawTask(KwlnTask* task);
extern s32 printf(const char* format, ...);


#pragma push
// FUN_00133900. Destroy callback of the "CampPersonaDispCtlDraw" task
void h_campPersonaDestroyDispCtlDrawTask(KwlnTask* task)
{
    CampPersonaDispCtlWork* work;
    work = (CampPersonaDispCtlWork*)task->workData;
    if (work->parseRequest != NULL) {
        h_campPersonaCreateDispCtlFreeTask(work->parseRequest, work->cdvd);
        work->parseRequest = NULL;
        work->cdvd = NULL;
        work->resource = NULL;
    } else {
        if (work->cdvd != NULL) {
            H_Cdvd_Destroy(work->cdvd);
            work->cdvd = NULL;
        }
        if (work->resource != NULL) {
            RwTextureDestroy(work->resource);
            work->resource = NULL;
        }
    }
    RwFree(work);
}
#pragma pop
/* measured: retail inlines the persona display creator and its slide/draw step into h_campFrStatusUpdatePersonaDrawTask (defined after them) while
 * the earlier callers call them; scoped auto_inline keeps the standalone copies. */
#pragma push
#pragma auto_inline on
// FUN_001339a0
KwlnTask* h_campPersonaCreateDispCtlDrawTask(KwlnTask* parent, u32 priority, f32 depth,
                       u32 personaId, u32 tint)
{
    f32 savedDepth;
    CampPersonaDispCtlWork* work;
    KwlnTask* task;

    savedDepth = depth;
    work = (CampPersonaDispCtlWork*)RwCalloc(1, 0x12c, 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "CampPersonaDispCtlDraw", priority, h_campPersonaUpdateDispCtlDrawTask,
                          h_campPersonaDestroyDispCtlDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->personaId = personaId;
    work->tint = tint;
    work->depth = savedDepth;
    return task;
}


/* Per-frame draw of the persona portrait of a "CampPersonaDispCtlDraw" task (slides in, then stays). */
// FUN_00133a80
void h_campPersonaDispCtlDraw(KwlnTask* task)
{
    CampPersonaDispCtlWork* work;

    work = (CampPersonaDispCtlWork*)task->workData;
    if (work->state == CAMP_PERSONA_DISPLAY_READY && work->personaId != 0) {
        if (work->slideX != 60.0f) {
            work->slideX -= work->slideStep;
            work->slideStep += 5.0f;
            if (work->slideX < 60.0f) {
                work->slideX = 60.0f;
            }
        }
        H_Maestro_DrawWideTexturedBand(work->depth, work->tint, 0x4FA4FF19,
                     work->slideX, work->y, 0x280, 0x280,
                     work->resource);
    }
}
#pragma pop

// Provisional name: the control's alpha / tint is probably 1.0 / white in the shots: a fade state is needed
// FUN_00133B40
void h_campPersonaDispCtlSetAlpha(KwlnTask* task, u32 mode)
{
    CampPersonaDispCtlWork* work;

    work = (CampPersonaDispCtlWork*)task->workData;
    work->tint = (work->tint & 0xffffff00) | (mode & 0xff);
}

// Provisional name: the control's alpha / tint is probably 1.0 / white in the shots: a fade state is needed
// FUN_00133B70
u32 h_campPersonaDispCtlGetTint(KwlnTask* task)
{
    CampPersonaDispCtlWork* work;

    work = (CampPersonaDispCtlWork*)task->workData;
    return work->tint;
}

/* Switch a persona display control task to another persona / tint, releasing the old portrait texture. */
// FUN_00133B80
void h_campPersonaDispCtlSetPersona(KwlnTask* task, u32 personaId, u32 tint)
{
    CampPersonaDispCtlWork* work;

    work = (CampPersonaDispCtlWork*)task->workData;
    if (work->personaId != personaId || work->tint != tint) {
        if (work->parseRequest != NULL) {
            h_campPersonaCreateDispCtlFreeTask(work->parseRequest, work->cdvd);
            work->parseRequest = NULL;
            work->cdvd = NULL;
            work->resource = NULL;
        } else {
            if (work->cdvd != NULL) {
                H_Cdvd_Destroy(work->cdvd);
                work->cdvd = NULL;
            }
            if (work->resource != NULL) {
                RwTextureDestroy(work->resource);
                work->resource = NULL;
            }
        }
        work->tint = tint;
        work->personaId = personaId;
        work->state = 0;
    }
}

/* Update callback of the "CampPersonaDispCtlFree" task: finishes the pending texture parse and releases the texture. */
// FUN_00133C40
void* h_campPersonaUpdateDispCtlFreeTask(KwlnTask* task)
{
    CampTextureParserWork* work;
    u32 wasReady;
    void* resource;

    work = (CampTextureParserWork*)task->workData;
    resource = hsfdAsyncTakeResult(work->stream, &wasReady, NULL);
    if (wasReady != 0) {
        if (work->cdvd != NULL) {
            printf("*** RELEASE KEY = %s \n", work->cdvd->path);
        } else {
            printf("*** RELEASE KEY  \n");
        }
        if (resource != NULL) {
            RwTextureDestroy(resource);
        }
        if (work->cdvd != NULL) {
            H_Cdvd_Destroy(work->cdvd);
        }
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00133D00
void h_campPersonaDestroyDispCtlFreeTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_00133D30
KwlnTask* h_campPersonaCreateDispCtlFreeTask(struct HSfdAsyncEntry* stream, HCdvd* cdvd)
{
    KwlnTask* task;
    CampTextureParserWork* work;

    work = (CampTextureParserWork*)RwCalloc(1, 8, 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(NULL, "CampPersonaDispCtlFree", KWLN_PRIO_ETC_DRAW, h_campPersonaUpdateDispCtlFreeTask,
                          h_campPersonaDestroyDispCtlFreeTask, work);
    if (task == NULL) {
        return NULL;
    }
    if (cdvd != NULL) {
        printf("*** REQ KEY RELEASE = %s \n", cdvd->path);
    }
    work->stream = stream;
    work->cdvd = cdvd;
    return task;
}


/* ---- Camp slice continuation ---- */

#include "Utils.h"
#include "include_asm.h"
#include "Main/Battle/Data/datPersona.h"
#include "pcId.h"
#include "GameIds/socialLinkIds.h"
#include "frFontIds.h"
#include "h_sfd_async.h"
#include "Kernel/Kwln/kwlnTask.h"

/* The draw and settle passes both form the element address base first (E.5). */
static inline CampMainDrawItem* campMainDrawItemAt(CampMainDrawItem* items, s32 index)
{
    return &items[index];
}

/* The sprite list node allocated by campD8MakeSprite. */


/* Pack the two f32 coordinates exactly as the retail ld/sd pair does. */
typedef struct CampMainQuadPosition
{
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} CampMainQuadPosition;
typedef struct CampMainListEntry
{
    s32 itemId;
    s32 cursor;
} CampMainListEntry;

void h_campStatusDrawPersonaListRecord(CampMainDrawItem* item, MaestroBlobNode* const* atlas,
                    s32 recordIndex, const s16* personaIds, s16 selected);
// FUN_00133E10
void h_campStatusDrawPersonaListRecord(CampMainDrawItem* item, MaestroBlobNode* const* atlas, s32 recordIndex,
                    const s16* personaIds, s16 selected)
{
    MaestroRenderNode* sprite;
    /* The draw helper ignores its parent; retail passes inherited s5 at 00133fa4. */
    MaestroRenderNode* parent;
    char text[256];

    switch (recordIndex) {
    case 0:
        sprite = campD8MakeSprite(NULL, atlas[0], 0);
        sprite->depth = item->spriteScale;
        sprite->x = 250.0f + item->position.x;
        sprite->y = item->position.y;
        sprite->alphaCutoff = item->alpha;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, atlas[0], 0);
        sprite->depth = item->spriteScale;
        sprite->x = 250.0f + ((f32)750 + item->position.x);
        sprite->y = item->position.y;
        sprite->alphaCutoff = item->alpha;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        item->scrollX -= 1.0f;
        if (item->scrollX < (f32)-750) {
            item->scrollX += (f32)750;
        }
        break;
    case 27:
        campD8DrawSprite(parent, atlas[0], 4, item->position.x, item->position.y, item->alpha, item->spriteScale);
        break;
    case 28:
        campD8DrawSprite(parent, atlas[2], 0, item->position.x, item->position.y, item->alpha, item->spriteScale);
        campD8DrawSprite(parent, atlas[2], 1, (50.0f + item->position.x) - 34.0f, item->position.y, item->alpha, item->spriteScale);
        campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP07], 1, (f32)431 + item->position.x, item->position.y, item->alpha, item->spriteScale);
        campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP07], 3, (f32)527 + item->position.x, item->position.y, item->alpha, item->spriteScale);
        campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP07], 4, 336.0f + item->position.x, item->position.y, item->alpha, item->spriteScale);
        break;
    case 29:
        break;
    default:
        if (recordIndex < 14) {
            DatPersonaWork* persona;
            s32 row = recordIndex - 1;
            u32 color;
            const s16* heroIndex = &personaIds[row];
            persona = datPersonaGetHeroPersona(*heroIndex);
            sprintf(text, "%s", datPersonaGetRow(persona->id));
            color = 0xff - item->alpha;
            color |= 0xffffff00u;
            frFontDrawText((s32)item->position.x, (s32)item->position.y, 100.0f, color, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0);
        } else {
            s32 row = recordIndex - 14;
            DatPersonaWork* persona = datPersonaGetHeroPersona(personaIds[row]);
            if (row == selected) {
                campD8DrawSprite(parent, atlas[1], 8, 60.0f + item->position.x, 3.0f + item->position.y, item->alpha, item->spriteScale);
                if (persona->level >= 10) {
                    campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), persona->level / 10 + 0xb,
                                  88.0f + item->position.x, 1.0f + (11.0f + item->position.y), item->alpha, item->spriteScale);
                }
                campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), persona->level % 10 + 0xb,
                              104.0f + item->position.x, 1.0f + (11.0f + item->position.y), item->alpha, item->spriteScale);
            } else {
                u16 id = persona->id;
                if (id == datGetPersonaId(PC_HERO)) {
                    campD8DrawSprite(parent, atlas[0], 5, 60.0f + item->position.x, 3.0f + item->position.y, item->alpha, item->spriteScale);
                } else {
                    campD8DrawSprite(parent, atlas[1], 7, 60.0f + item->position.x, 3.0f + item->position.y, item->alpha, item->spriteScale);
                }
                if (persona->level >= 10) {
                    campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2), persona->level / 10 + 0xb,
                                  88.0f + item->position.x, 1.0f + (11.0f + item->position.y), item->alpha, item->spriteScale);
                }
                campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2), persona->level % 10 + 0xb,
                              104.0f + item->position.x, 1.0f + (11.0f + item->position.y), item->alpha, item->spriteScale);
            }
        }
        break;
    }
}


// FUN_001344b0
u32 h_campStatusUpdatePersonaListRecords(CampMainDrawItem* items, MaestroBlobNode* const* resources,
                 const s16* personaIds, s16 selected)
{
    s32 i;
    u32 complete;
    CampMainDrawItem* item;

    complete = 1;
    for (i = 0; i < 100; i++) {
        item = campMainDrawItemAt(items, i);
        if (item->active != 0) {
            if (h_permixefcStepTransition(item) != 0) {
                h_campStatusDrawPersonaListRecord(item, resources, i, personaIds, selected);
            }
            if (campMainDrawItemAt(items, i)->progress != campMainDrawItemAt(items, i)->endFrame) {
                complete = 0;
            }
        }
    }
    return complete;
}

/* A persona card: the stat panel (h_campStatusDrawPersonaStatPanel) and the level row 96 lines below it, faded by FADE (0 is opaque). */
static inline void campDrawPersonaCard(CampVec2 position, f32 scale, DatPersonaWork* persona, s32 fade)
{
    s32 drawAlpha;

    drawAlpha = 0xff - fade;
    h_campStatusDrawPersonaStatPanel(position, scale, NULL, persona, drawAlpha);
    position.x += 12.0f;
    position.y += 96.0f;
    h_campStatusDrawPersonaSteady(position, position, scale, persona, drawAlpha);
}

/* Persona list page draw callback: the selected and the compared persona cards, the list frames and the footer. */
// FUN_001345b0
void h_campStatusDrawPersonaDetailRecord(CampMainDrawItem* item, MaestroBlobNode* const* resources, s32 recordIndex, const s16* personaIds, s16 selected,
                  s16 personaIndex)
{
    /* Retail passes the unset s0 as the sprite parent, which the draw API ignores. */
    MaestroRenderNode* inheritedParent;
    DatPersonaWork* persona;
    s32 fade;

    switch (recordIndex) {
    case 0:
        persona = datPersonaGetHeroPersona(personaIds[selected]);
        fade = 0xff - item->alpha;
        campDrawPersonaCard(item->position, item->spriteScale, persona, fade);
        break;
    case 1:
        persona = datPersonaGetHeroPersona(personaIds[personaIndex]);
        fade = 0xff - item->alpha;
        campDrawPersonaCard(item->position, item->spriteScale, persona, fade);
        break;
    case 2:
        campD8DrawSprite(inheritedParent, resources[0], 2, item->position.x, item->position.y, item->alpha, item->spriteScale);
        break;
    case 3:
        campD8DrawSprite(inheritedParent, resources[0], 3, item->position.x, item->position.y, item->alpha, item->spriteScale);
        break;
    case 4:
        campD8DrawSprite(inheritedParent, resources[0], 1, item->position.x, item->position.y, item->alpha, item->spriteScale);
        break;
    case 5:
        campD8DrawSprite(inheritedParent, resources[2], 0, item->position.x, item->position.y, item->alpha, item->spriteScale);
        campD8DrawSprite(inheritedParent, resources[2], 2, (50.0f + item->position.x) - 34.0f, item->position.y, item->alpha,
                      item->spriteScale);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP07], 2, (f32)433 + item->position.x, item->position.y, item->alpha,
                      item->spriteScale);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP07], 3, ((f32)561 + item->position.x) - 34.0f, item->position.y, item->alpha,
                      item->spriteScale);
        break;
    }
}

/* Draw the Persona page detail records and report whether all have settled. */
// FUN_00134900
u32 h_campStatusUpdatePersonaDetailRecords(CampMainDrawItem* items, MaestroBlobNode* const* resources,
                 const s16* personaIds, s16 selected, s16 personaIndex)
{
    s32 i;
    u32 complete;
    CampMainDrawItem* item;

    complete = 1;
    for (i = 0; i < 10; i++) {
        item = campMainDrawItemAt(items, i);
        if (item->active != 0) {
            if (h_permixefcStepTransition(item) != 0) {
                h_campStatusDrawPersonaDetailRecord(item, resources, i, personaIds,
                                 selected, personaIndex);
            }
            if (campMainDrawItemAt(items, i)->progress != campMainDrawItemAt(items, i)->endFrame) {
                complete = 0;
            }
        }
    }
    return complete;
}
