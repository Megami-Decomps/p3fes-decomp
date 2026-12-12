#include "rw/rwcore.h"
#include "h_snd.h"
#include "rw/rpgeometry.h"
#include "Utils.h"
#include "include_asm.h"
#include "h_cdvd.h"
#include "Kosaka/Field/k_fieldRuntime.h"
#include "Graphics/Effect/effAfpackRenderTypes.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "temporary.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Graphics/Effect/eff_afpack.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Battle/Result/br_root.h"
#include "Main/Battle/Result/sfl_root.h"
#include "Graphics/Model/mdlManager.h"
#include "rwEngineCalls.h"
#include "Graphics/Effect/effAfterIds.h"
typedef struct Model Model;
#define MDL_READASYNC 0
#define MODEL_TYPE_FLD 4
extern Model* mdlCreateFromPath(u16 type, u16 id, const char* path, u32 readMode);
extern Model* mdlCreateAndResolvePath(u16 type, u16 id, u32 readMode);

typedef struct RuntimeWork RuntimeWork;
typedef struct RuntimeListNode RuntimeListNode;

typedef struct RuntimeVec3
{
    f32 x;
    f32 y;
    f32 z;
} RuntimeVec3;
    typedef struct RuntimeRenderCollection
    {
        u32 flags;
        u8* input;
        u8* entries;
        void** renderObjects;
        u8* commands;
        RuntimeVec3* worldPositions;
    } RuntimeRenderCollection;

struct RuntimeWork
{
    u32 flags;
    u32 requestFlags;
    u32 completedFlags;
    u32 state;
    u32 phase;
    u32 selection;
    u32 currentIndex;
    u32 count;
    void* owner;
    void* resource;
    void* renderData;
    void* childTask;
    RuntimeListNode* previous;
    RuntimeListNode* next;
    RuntimeVec3* positions;
    RuntimeVec3* normals;
    u32 slots[1024];
};

typedef struct RuntimeTransitionWork
{
    u32 state;
    void* windowTask;
    u32 flags;
    u32 pad_000c;
    u16 resourceId;
    u8 pad_0012[2];
    void* positionTask;
} RuntimeTransitionWork;

typedef struct RuntimeFieldEditorWork
{
    u32 state;
    void* controllerTask;
    void* noticeTask;
    void* menuTask;
    void* choiceTask;
    s32 selection;
} RuntimeFieldEditorWork;

typedef struct RuntimeControllerWork RuntimeControllerWork;
struct RuntimeControllerWork
{
    u32 state;
    void* windowTask;
    void* secondaryTask;
    u32 count;
    u16 majorId;
    u16 minorId;
    u16 resourceId;
    u8 type;
    u8 flags;
    f32 angle;
    u32 value;
    u8 sourceType;
    u8 sourceFlags;
    u8 pad_0022[2];
    f32 scale;
    void* model;
    void* controller;
};
struct RuntimeListNode
{
    u32 flags;
    AfPack* work;
    RuntimeRenderEntry* vertices;          /* 0x08 */
    RuntimeRenderObjectSlot* renderObjects; /* 0x0c */
    RuntimeResetEntry* entries;            /* 0x10 */
    u8 pad_0014[4];
    RuntimeListNode* previous;
    RuntimeListNode* next;
};
typedef struct RuntimeMatrix
{
    f32 values[16];
} RuntimeMatrix;
typedef struct RuntimeTransitionAngles
{
    u8 pad_0000[0x24];
    RuntimeVec3 value;
} RuntimeTransitionAngles;

typedef struct RuntimeResetWork
{
    u32 flags;
    u32 value;
    u32 completedFlags;
    u32 pad_000c;
    void* work;
} RuntimeResetWork;

typedef struct RuntimePathWork
{
    u32 flags;
    RuntimeVec3* firstVectors;
    RuntimeVec3* secondVectors;
    RuntimeVec3* thirdVectors;
    RuntimeMatrix* matrix;
    u32 rowCount;
    u32 columnCount;
    u32 unused001c; /* effAfterCreatePathWork (eff_after.c:94) stores 0 */
    u8 color[4];
} RuntimePathWork;

typedef struct RuntimeDistanceWork
{
    void** config;
    u8 pad_0004[4];
    s32 count;
    u8 pad_000c[4];
    RuntimeVec3* firstVectors;
    RuntimeVec3* secondVectors;
} RuntimeDistanceWork;

typedef struct RuntimeCommandWork
{
    u32 flags;
    u16* cursor;
    u8 pad_0008[8];
    RuntimeWork* target;
    u32 elapsed;
    u16 delay;
    u16 pad_001a;
    u32 duration;
} RuntimeCommandWork;




extern void func_00492d10(void* atomic, void* frame);
extern void func_00491a80(void* atomic);




extern void* func_00491880(void);
extern void func_004919b0(void* atomic, void* geometry, s32 flags);
extern void func_00493b60(void* geometry);
extern void func_00494cc0(void* material);
extern void* func_00494be0(void);
extern void func_00494d50(void* material, void* texture);
extern void* func_004caf10(void);
#define FIELD_RUNTIME_ALLOCATOR RwCalloc
#define FIELD_RUNTIME_PRIMARY_ALLOCATOR RwMalloc
extern RuntimeListNode* gAfPackNodeTail;
extern RuntimeListNode* gAfPackNodeHead;
extern void* gAfPackRenderTask;
extern RwTexture* gAfPackTexture;
extern void AfPackUpdate(RuntimeRenderCollection* work);
extern void effAfterResetCommand(RuntimeResetWork* work);
extern void effAfterRunCommands(RuntimeCommandWork* work, u32* unused);
extern void brLvpnlUpdate(void);
extern void brpPersonaUpdate(void);
extern void brpParamUpdate(void);
extern void brLvpnlCreate(void);
extern void brpPersonaOpen(struct KwlnTask *statusTask, u16 personaId);
extern void brpPersonaSetStateBit2(void);
extern void brpParamCreate(void);
extern void brpSeqStartLevelUpMessage(void);
extern void brpParamReleaseTexts(void);




/* Retail field-editor controller: menu dispatch, modal prompts, cursor updates,
 * and editor task lifetime management are reconstructed for states 0 through 8. */














/* Retail field archive loader: both asynchronous and cached-file paths now
 * build model arrays, resolve both supplemental descriptor tables, and place
 * every field record. */





































/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */




























/* Packed afterimage resource: a header, then the parameter, material, section and command records in file order. */
typedef struct AfPackHeader
{
    s32 kind;             // 0x00. 0x64: 0x18-byte section records, 0x65: 0x20-byte section records
    u32 flags;            // 0x04
    u16 sectionCount;     // 0x08
    u16 parameterCount;   // 0x0a
    u16 materialCount;    // 0x0c
    u8 pad_000e[2];
} AfPackHeader;
// 0x38 bytes. A parameter id and the parameter values
typedef struct AfPackParameterRecord
{
    u16 id;               // 0x00
    u8 pad_0002[2];
    f32 values[13];       // 0x04
} AfPackParameterRecord;
// 8 bytes. Material record; a texture word (kind 0: 4 bytes) and a colour block (kind 0: 0x10 bytes) follow it
typedef struct AfPackMaterialRecord
{
    u16 id;               // 0x00
    u16 flags;            // 0x02. Bit 0: textured
    u16 textureKind;      // 0x04
    u16 colorKind;        // 0x06
} AfPackMaterialRecord;
// 0x14 bytes. Prefix shared by both section record kinds
typedef struct AfPackSectionRecord
{
    u16 id;               // 0x00
    u16 parameter;        // 0x02
    u16 material;         // 0x04
    u8 pad_0006[2];
    s32 start;            // 0x08
    s32 end;              // 0x0c
    u16 capacity;         // 0x10
    u16 sectionCount;     // 0x12
} AfPackSectionRecord;
// 0x18 bytes
typedef struct AfPackSectionRecord64
{
    AfPackSectionRecord base;
    u32 commandBytes;     // 0x14
} AfPackSectionRecord64;
// 0x20 bytes
typedef struct AfPackSectionRecord65
{
    AfPackSectionRecord base;
    u16 mode;             // 0x14
    u8 pad_0016[2];
    f32 width;            // 0x18
    u32 commandBytes;     // 0x1c
} AfPackSectionRecord65;
typedef struct AfPackTiming
{
    s32 start;
    s32 end;
} AfPackTiming;

/* The colour kind is read through `materialRecords[recordIndex]` at its use, not through the `record` cached for the texture kind: the block then holds two
 * occurrences of `recordIndex * 4` and forms its own temporary (retail's second `sll $v0,$s3,2` after the assert call); with the cached `record` the singleton
 * shared the first block's temporary, which stayed in $s3 across the call (16 edits; matching-levers F.16). */
#pragma push
/* measured: AfPackBindResource needs opt_loop_invariants and opt_lifetimes (P4 twin AfPackBindResource). */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Build the afterimage pack in one allocation, copying commands and timing and resolving section references to
 * pointers. Parameter, material and section counts must each fit 16 slots; IDs must resolve. */
// FUN_001EE2E0
RuntimeWork* AfPackBindResource(const void* resourceData)
{
    AfPackParameterRecord* parameterRecords[16];
    s32 n;
    u8* base;
    AfPackMaterialRecord* record;
    AfPack* node;
    AfPackHeader* header;
    s32 size;
    s32 copyParameterIndex;
    s32 sectionIndex;
    s32 commandIndex;
    u8* p;
    s32 materialIndex;
    AfPackMaterialRecord* materialRecords[16];
    s32 parameterIndex;
    RwRGBA* materialColors[16];
    u32 id;
    s32 j;
    s32 recordIndex;
    AfPackSectionRecord* sectionRecords[16];
    s32 sizeIndex;
    u8* commandStreams[16];

    p = (u8*)resourceData;
    header = (AfPackHeader*)p;
    p += 0x10;
    for (parameterIndex = 0; parameterIndex < header->parameterCount; parameterIndex++)
    {
        parameterRecords[parameterIndex] = (AfPackParameterRecord*)p;
        p += 0x38;
    }
    for (recordIndex = 0; recordIndex < header->materialCount; recordIndex++)
    {
        materialRecords[recordIndex] = (AfPackMaterialRecord*)p;
        p += 8;
        record = materialRecords[recordIndex];
        switch (record->textureKind)
        {
        case 0:
            p += 4;
            break;
        default:
            K_Assert("eff_afpack.c", 0x1b1);
            break;
        }
        materialColors[recordIndex] = (RwRGBA*)p;
        switch (materialRecords[recordIndex]->colorKind)
        {
        case 0:
            p += 0x10;
            break;
        default:
            K_Assert("eff_afpack.c", 0x1bd);
            break;
        }
    }
    for (recordIndex = 0; recordIndex < header->sectionCount; recordIndex++)
    {
        sectionRecords[recordIndex] = (AfPackSectionRecord*)p;
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            p += 0x18;
            break;
        case AFPACK_KIND_EXTENDED:
            p += 0x20;
            break;
        default:
            K_Assert("eff_afpack.c", 0x1cb);
            break;
        }
        commandStreams[recordIndex] = p;
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            p += ((AfPackSectionRecord64*)sectionRecords[recordIndex])->commandBytes;
            break;
        case AFPACK_KIND_EXTENDED:
            p += ((AfPackSectionRecord65*)sectionRecords[recordIndex])->commandBytes;
            break;
        }
    }
    size = 0;
    size = size + 0x24;
    size = size + header->sectionCount * 0x18;
    size = size + header->parameterCount * 0x34;
    size = size + header->materialCount * 0x18;
    size = size + header->sectionCount * 4;
    for (sizeIndex = 0; sizeIndex < header->sectionCount; sizeIndex++)
    {
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            size += ((AfPackSectionRecord64*)sectionRecords[sizeIndex])->commandBytes;
            break;
        case AFPACK_KIND_EXTENDED:
            size += ((AfPackSectionRecord65*)sectionRecords[sizeIndex])->commandBytes;
            break;
        }
    }
    size += header->sectionCount * 8;
    base = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    node = (AfPack*)base;
    base = base + 0x24;
    node->sections = (RuntimeRibbonConfig*)base;
    base += header->sectionCount * 0x18;
    node->parameters = (RuntimeRibbonParam*)base;
    base += header->parameterCount * 0x34;
    node->materials = (RuntimeRibbonMaterial*)base;
    base += header->materialCount * 0x18;
    node->commands = (u8**)base;
    base += header->sectionCount * 4;
    for (commandIndex = 0; commandIndex < header->sectionCount; commandIndex++)
    {
        node->commands[commandIndex] = base;
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            base += ((AfPackSectionRecord64*)sectionRecords[commandIndex])->commandBytes;
            break;
        case AFPACK_KIND_EXTENDED:
            base += ((AfPackSectionRecord65*)sectionRecords[commandIndex])->commandBytes;
            break;
        }
    }
    node->timing = base;
    node->flags = header->flags;
    node->sectionCount = header->sectionCount;
    node->parameterCount = header->parameterCount;
    node->materialCount = header->materialCount;
    for (copyParameterIndex = 0; copyParameterIndex < header->parameterCount; copyParameterIndex++)
    {
        RuntimeRibbonParam* dst = &node->parameters[copyParameterIndex];
        AfPackParameterRecord* src = parameterRecords[copyParameterIndex];

        dst->mid[0] = src->values[0];
        dst->mid[1] = src->values[1];
        dst->mid[2] = src->values[2];
        dst->headMid = src->values[3];
        dst->headNext = src->values[4];
        dst->tailMid = src->values[5];
        dst->tailPrev = src->values[6];
        dst->width[0] = src->values[7];
        dst->alpha[0] = src->values[8];
        dst->width[1] = src->values[9];
        dst->alpha[1] = src->values[10];
        dst->unused002c = src->values[11];
        dst->unused0030 = src->values[12];
    }
    for (materialIndex = 0; materialIndex < header->materialCount; materialIndex++)
    {
        RuntimeRibbonMaterial* dst = &node->materials[materialIndex];
        AfPackMaterialRecord* src = materialRecords[materialIndex];
        RwRGBA* colors = materialColors[materialIndex];
        u16 flags = src->flags;

        dst->flags = flags;
        if ((flags & 1) != 0)
        {
            dst->texture = gAfPackTexture;
        }
        else
        {
            dst->texture = NULL;
        }
        switch (src->colorKind)
        {
        case 0:
            for (j = 0; j < 4; j++)
            {
                RwRGBA* color = &colors[j];
                u8* d = dst->pairs[j >> 1].color[j & 1];

                d[0] = color->r;
                d[1] = color->g;
                d[2] = color->b;
                d[3] = color->a;
            }
            break;
        default:
            K_Assert("eff_afpack.c", 0x231);
            break;
        }
    }
    for (sectionIndex = 0; sectionIndex < header->sectionCount; sectionIndex++)
    {
        RuntimeRibbonConfig* dst = &node->sections[sectionIndex];
        AfPackSectionRecord* src = sectionRecords[sectionIndex];

        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            id = src->parameter;
            break;
        case AFPACK_KIND_EXTENDED:
            id = src->parameter;
            break;
        }
        j = 0;
        n = header->parameterCount;
        for (; j < n; j++)
        {
            if (id == parameterRecords[j]->id)
            {
                break;
            }
        }
        dst->param = &node->parameters[j];
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            id = src->material;
            break;
        case AFPACK_KIND_EXTENDED:
            id = src->material;
            break;
        }
        j = 0;
        n = header->materialCount;
        for (; j < n; j++)
        {
            if (id == materialRecords[j]->id)
            {
                break;
            }
        }
        dst->material = &node->materials[j];
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            dst->capacity = src->capacity;
            break;
        case AFPACK_KIND_EXTENDED:
            dst->capacity = src->capacity;
            break;
        }
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            dst->sectionCount = src->sectionCount;
            break;
        case AFPACK_KIND_EXTENDED:
            dst->sectionCount = src->sectionCount;
            break;
        }
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            dst->mode = AFTER_RIBBON_STRIP;
            break;
        case AFPACK_KIND_EXTENDED:
            dst->mode = ((AfPackSectionRecord65*)src)->mode;
            break;
        }
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            dst->width = 10.0f;
            break;
        case AFPACK_KIND_EXTENDED:
            dst->width = ((AfPackSectionRecord65*)src)->width;
            break;
        }
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            ((AfPackTiming*)node->timing)[sectionIndex].start = src->start;
            ((AfPackTiming*)node->timing)[sectionIndex].end = src->end;
            break;
        case AFPACK_KIND_EXTENDED:
            ((AfPackTiming*)node->timing)[sectionIndex].start = src->start;
            ((AfPackTiming*)node->timing)[sectionIndex].end = src->end;
            break;
        }
        switch (header->kind)
        {
        case AFPACK_KIND_BASIC:
            memcpy(node->commands[sectionIndex], commandStreams[sectionIndex], ((AfPackSectionRecord64*)src)->commandBytes);
            break;
        case AFPACK_KIND_EXTENDED:
            memcpy(node->commands[sectionIndex], commandStreams[sectionIndex], ((AfPackSectionRecord65*)src)->commandBytes);
            break;
        }
    }
    return (RuntimeWork*)node;
}
#pragma pop

#pragma push
/* measured: AfPackCreateInstance nd 4 -> 0 with opt_loop_invariants on. */
#pragma opt_loop_invariants on
/* Return a render node that retains the bound pack and creates a trail, material and framed ribbon atomic for each
 * section. Material flag 1 selects the pack texture. */
// FUN_001EEB90
RuntimeWork* AfPackCreateInstance(RuntimeWork* input)
{
    AfPack* pack;
    RuntimeRenderNode* node;
    RuntimeRibbonMaterial* material;
    RpGeometry* geometry;
    RwRGBA color;
    s32 size;
    s32 i;

    pack = (AfPack*)input;
    size = 0;
    size += sizeof(RuntimeRenderNode);
    size += pack->sectionCount * sizeof(RuntimeRenderEntry);
    size += pack->sectionCount * sizeof(RuntimeRenderObjectSlot);
    size += pack->sectionCount * sizeof(RuntimeResetEntry);
    size += pack->sectionCount * sizeof(RuntimeRenderVectors);
    node = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    node->entries = (RuntimeRenderEntry*)(node + 1);
    node->renderObjects = (RuntimeRenderObjectSlot*)(node->entries + pack->sectionCount);
    node->resets = (RuntimeResetEntry*)(node->renderObjects + pack->sectionCount);
    node->vectors = (RuntimeRenderVectors*)(node->resets + pack->sectionCount);
    node->flags = 0;
    node->input = input;
    node->color.r = 0xFF;
    node->color.g = 0xFF;
    node->color.b = 0xFF;
    node->color.a = 0xFE;

    i = 0;
    if (pack->sectionCount > 0)
    {
        color.r = 0xFF;
        color.g = 0xFF;
        color.b = 0xFF;
        color.a = 0xFE;
        while (i < pack->sectionCount)
        {
            effAfterInitTrail(&node->entries[i], &pack->sections[i]);
            node->renderObjects[i].material = func_00494be0();
            material = node->entries[i].config->material;
            if ((material->flags & AFTER_RIBBON_TEXTURED) != 0)
            {
                func_00494d50(node->renderObjects[i].material, material->texture);
            }
            node->renderObjects[i].material->color = color;
            geometry = effAfterCreateRibbon((RuntimeWork*)&node->entries[i], node->renderObjects[i].material);
            node->renderObjects[i].atomic = func_00491880();
            func_004919b0(node->renderObjects[i].atomic, geometry, 0);
            func_00492d10(node->renderObjects[i].atomic, func_004caf10());
            func_00493b60(geometry);
            effAfterClearGeometry(&node->entries[i], geometry);
            RpGeometryUnlock(geometry);
            i++;
        }
    }
    return (RuntimeWork*)node;
}
#pragma pop

// FUN_001EEE40. Bind render entries and initialize their runtime state.
void AfPackStartSections(RuntimeWork* node)
{
    RuntimeRenderBinding* work;
    RuntimeResetEntry* entry;
    s32 i;
    u32 status;

    work = (RuntimeRenderBinding*)node;
    for (i = 0; i < work->config->sectionCount; i++)
    {
        entry = &((RuntimeResetEntry*)work->entries)[i];
        entry->commands = work->config->commands[i];
        entry->work = &((RuntimeRenderEntry*)work->renderObjects)[i];
        effAfterResetCommand((RuntimeResetWork*)entry);
    }
    work->flags |= 1;
    for (i = 0; i < work->config->sectionCount; i++)
    {
        entry = &((RuntimeResetEntry*)work->entries)[i];
        effAfterRunCommands((RuntimeCommandWork*)entry, &status);
    }
}

// FUN_001EEF20. Initialize the active field-runtime service.
void AfPackCreateAfterEffectRenderTask(void)
{
    void* resource;

    resource = H_Cdvd_Request("effect/z0.tmx", 0);
    H_Cdvd_ReadSync(resource);
    gAfPackTexture = RwTextureRead("effect/z0.tmx", 0);
    H_Cdvd_Destroy(resource);
    gAfPackNodeHead = NULL;
    gAfPackNodeTail = NULL;
    gAfPackRenderTask = kwlnTaskInitEx(
        "after effect render", KWLN_PRIO_AFTER_EFFECT_RENDER, 1, 2, AfPackUpdateAfterEffectRenderTask, NULL, 0);
}

// FUN_001EEFC0
void AfPackListAppend(void* node)
{
    if (gAfPackNodeTail == NULL)
    {
        ((RuntimeListNode *)node)->previous = NULL;
        ((RuntimeListNode *)node)->next = NULL;
        gAfPackNodeHead = node;
        gAfPackNodeTail = node;
        return;
    }
    else
    {
        ((RuntimeListNode *)node)->previous = gAfPackNodeTail;
        ((RuntimeListNode *)node)->next = NULL;
        gAfPackNodeTail->next = node;
    }
    gAfPackNodeTail = node;
}

// FUN_001EF000
s32 AfPackIsActive(RuntimeListNode* node)
{
    RuntimeListNode* current;

    current = gAfPackNodeHead;
    while (current != NULL)
    {
        if (current == node)
        {
            break;
        }
        current = current->next;
    }
    if (current == NULL)
    {
        return 0;
    }
    return !(node->flags & AFTER_NODE_RELEASED);
}

// Update, retire, and render every active field runtime node.
// FUN_001EF060
void* AfPackUpdateAfterEffectRenderTask(KwlnTask* task)
{
    u32 active;
    RuntimeListNode* node;
    AfPack* work;
    void* context;
    s32 index;
    RuntimeListNode* current;

    for (node = gAfPackNodeHead; node != NULL; node = node->next)
    {
        if ((node->flags & AFTER_NODE_RELEASED) != 0)
        {
            AfPackUpdate((RuntimeRenderCollection*)node);
        }
        else if ((node->flags & AFTER_NODE_REQUEST_UPDATE) != 0)
        {
            AfPackUpdate((RuntimeRenderCollection*)node);
            node->flags &= ~2;
        }
    }

    current = gAfPackNodeHead;
    while (current != NULL)
    {
        node = current;
        current = current->next;
        active = 0;
        for (index = 0; index < node->work->sectionCount; index++)
        {
            active |= AfPackHasEntries(&node->entries[index]);
        }

        if (active == 0)
        {
            if (gAfPackNodeHead == NULL)
            {
                K_Assert("eff_afpack.c", 0x322);
            }
            if (gAfPackNodeTail == NULL)
            {
                K_Assert("eff_afpack.c", 0x323);
            }

            if (node->next != NULL)
            {
                node->next->previous = node->previous;
            }
            if (node->previous != NULL)
            {
                node->previous->next = node->next;
            }
            if (node == gAfPackNodeTail)
            {
                gAfPackNodeTail = node->previous;
            }
            if (node == gAfPackNodeHead)
            {
                gAfPackNodeHead = node->next;
            }

            work = node->work;
            for (index = 0; index < node->work->sectionCount; index++)
            {
                effAfterDestroyTrail(&node->vertices[index]);
                FUN_004caf80(node->renderObjects[index].atomic->parent);
                func_00491a80(node->renderObjects[index].atomic);
                {
                    RuntimeRenderObjectSlot* slot = &node->renderObjects[index];
                    func_00494cc0(slot->material);
                }
            }
            RwFree(node);
            RwFree(work);
        }
    }

    context = kwlnGetMainCamera();
    RwCameraBeginUpdate(context);
    for (node = gAfPackNodeHead; node != NULL; node = node->next)
    {
        if ((node->flags & AFTER_NODE_RELEASED) != 0)
        {
            AfPackDraw(node);
        }
        else if ((node->flags & AFTER_NODE_REQUEST_DRAW) != 0)
        {
            AfPackDraw(node);
            node->flags &= ~4;
        }
    }
    RwCameraEndUpdate(context);
    return KWLNTASK_CONTINUE;
}

// Remove and destroy every field entry owned by an object.
// FUN_001EF340
void AfPackReleaseByOwner(void* owner)
{
    RuntimeListNode* current;
    RuntimeListNode* node;
    AfPack* work;
    s32 index;

    current = gAfPackNodeHead;
    while (current != NULL)
    {
        node = current;
        current = current->next;
        if (node->work->owner == owner)
        {
            if (gAfPackNodeHead == NULL)
            {
                K_Assert("eff_afpack.c", 0x322);
            }
            if (gAfPackNodeTail == NULL)
            {
                K_Assert("eff_afpack.c", 0x323);
            }

            if (node->next != NULL)
            {
                node->next->previous = node->previous;
            }
            if (node->previous != NULL)
            {
                node->previous->next = node->next;
            }
            if (node == gAfPackNodeTail)
            {
                gAfPackNodeTail = node->previous;
            }
            if (node == gAfPackNodeHead)
            {
                gAfPackNodeHead = node->next;
            }

            work = node->work;
            for (index = 0; index < node->work->sectionCount; index++)
            {
                effAfterDestroyTrail(&node->vertices[index]);
                FUN_004caf80(node->renderObjects[index].atomic->parent);
                func_00491a80(node->renderObjects[index].atomic);
                {
                    RuntimeRenderObjectSlot* slot = &node->renderObjects[index];
                    func_00494cc0(slot->material);
                }
            }
            RwFree(node);
            RwFree(work);
        }
    }
}


/* Retail request completion and all thirteen top-level runtime states are
 * reconstructed, including the nested result and persona resource flows. */
