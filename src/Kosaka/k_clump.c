#include "Kosaka/k_clump.h"
#include "include_asm.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/primitive.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_field.h"
#include "Main/g_data.h"
#include "Scene/mt_scene.h"
#include "h_cdvd.h"
#include "h_snd.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include "rw/rpworldTypes.h"
#include "temporary.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_shadow.h"

typedef void* (*KClumpCallback)(void* object, void* data);

typedef struct KClumpContainer
{
    u8 reserved[0x18];
    void* resources;     // 0x18
} KClumpContainer;
typedef struct KClumpResourceList
{
    u8 reserved[0x20];
    void** materials;     // 0x20
    u32 count;            // 0x24
} KClumpResourceList;
typedef struct KClumpUserDataContext
{
    char name[0x40];
    u32 count;
} KClumpUserDataContext;
/* Callback context of the atomic material search: result flag, then the copied name. */
typedef struct KClumpAtomicSearch
{
    u32 found;
    char name[72];
} KClumpAtomicSearch;
typedef struct KClumpIntSearchContext
{
    char nameCopy[0x40];
    s32 targetIndex;
    s32 currentIndex;
    s32 found;
    KClumpIntPropertyResult result;
} KClumpIntSearchContext;


/* The retail code uses these engine entry points through the split executable. */
extern void* func_004916d0(void* object, KClumpCallback callback, void* data);
extern void* FUN_004932c0(void* object, KClumpCallback callback, void* data);
extern void* func_004cb6e0(void* object, KClumpCallback callback, void* data);
extern void* func_0048ee30(void* object, s32 index);
extern s32 func_0048ede0(void* object);
extern s32 func_0048ef30(void* object);
extern s32 func_0048a2c0(void* object);
extern s32 func_0048a480(void* object);
extern void func_0048a3f0(void* object, u32 mode);
extern void FUN_0048a2a0(void* object, void* data);
extern void func_00466640(void* data);
extern RwSphere* func_004912b0(void* object);
extern u32 sKClumpList0DrawEnabled;
extern u32 sKClumpList1DrawEnabled;
extern u32 sKClumpList3DrawEnabled;
extern u32 sKClumpList4DrawEnabled;
extern u32 sKClumpList5DrawEnabled;
extern u32 sKClumpList6DrawEnabled;
extern u32 sKClumpList7DrawEnabled;
extern u32 sKClumpList8DrawEnabled;
extern u32 sKClumpDebugSphereEnabled;

extern void* K_Clump_AtomicMatUsrDataCb(void* geometry, void* data);
extern void* K_Clump_FindIntUsrDataFrameCb(void* object, void* data);
extern void* K_Clump_IntUsrDataAtCb(void* object, void* data);
extern void func_001a71a0(u32* state, u32 kind, void* object, u32 enabled, u32 flags);
extern void* func_001a7370(void* material, void* data);
extern void* func_001a74e0(void* object, void* data);
/* Free-list set: nine independent singly linked lists of material nodes. */
extern void func_001a7710(KClumpFreeState* state);
extern void func_001a7910(void* object, f32* scale);

// FUN_001a6400
s32 K_Clump_MatUsrDataGetInt(const RpMaterial* material, const char* name)
{
    s32 i;
    s32 value;
    RpUserDataArray* userData;

    value = 0;
    for (i = 0; i < RpMaterialGetUserDataArrayCount(material); i++)
    {
        userData = RpMaterialGetUserDataArray(material, i);
        if (strcmp(RpUserDataArrayGetName(userData), name) == 0 &&
            RpUserDataArrayGetFormat(userData) == rpINTUSERDATA)
        {
            value = RpUserDataArrayGetInt(userData, 0);
            break;
        }
    }
    return value;
}

// FUN_001a64f0
u32 K_Clump_MatUsrDataHasData(const RpMaterial* material, const char* name)
{
    s32 i;
    u32 result;
    RpUserDataArray* userData;

    result = 0;
    for (i = 0; i < RpMaterialGetUserDataArrayCount(material); i++)
    {
        userData = RpMaterialGetUserDataArray(material, i);
        /* The retail function performs the accessor twice. */
        RpUserDataArrayGetName(userData);
        if (strcmp(RpUserDataArrayGetName(userData), name) == 0)
        {
            result = 1;
            break;
        }
    }
    return result;
}

// FUN_001A65C0
void* K_Clump_AtomicMatUsrDataCb(void* geometry, void* data)
{
    const char** name = data;
    KClumpAtomicSearch* search = (KClumpAtomicSearch*)name;
    KClumpResourceList* resourceList;
    s32 resourceIndex;
    void* material;
    s32 materialIndex;
    u32 found;
    RpUserDataArray* userData;
    resourceList = (KClumpResourceList*)((RpAtomic*)geometry)->geometry;
    for (resourceIndex = 0; resourceIndex < (s32)resourceList->count; resourceIndex++)
    {
        material = resourceList->materials[resourceIndex];
        found = 0;
        for (materialIndex = 0; materialIndex < RpMaterialGetUserDataArrayCount((RpMaterial*)material); materialIndex++)
        {
            userData = RpMaterialGetUserDataArray((RpMaterial*)material, materialIndex);
            RpUserDataArrayGetName(userData);
            if (strcmp(RpUserDataArrayGetName(userData), search->name) == 0)
            {
                found = 1;
                break;
            }
        }
        if (found == 1)
        {
            search->found = 1;
            return NULL;
        }
    }
    return geometry;
}

// FUN_001a66f0
u32 K_Clump_ClumpHasMatUsrData(void* clump, const char* name)
{
    struct
    {
        u32 found;
        char copiedName[72];
    } context;

    context.found = 0;
    strcpy(context.copiedName, name);
    func_004916d0(clump, K_Clump_AtomicMatUsrDataCb, &context);
    return context.found;
}

// FUN_001A6740
u32 K_Clump_GeometryHasMatUsrData(void* geometry, const char* name)
{
    s32 resourceIndex;
    void* material;
    s32 materialIndex;
    u32 result;
    RpUserDataArray* userData;

    for (resourceIndex = 0; resourceIndex < (s32)(u32)((RpWorld*)geometry)->matList.numMaterials; resourceIndex++)
    {
        material = ((RpWorld*)geometry)->matList.materials[resourceIndex];
        result = 0;
        for (materialIndex = 0; materialIndex < RpMaterialGetUserDataArrayCount((RpMaterial*)material); materialIndex++)
        {
            userData = RpMaterialGetUserDataArray((RpMaterial*)material, materialIndex);
            RpUserDataArrayGetName(userData);
            if (strcmp(RpUserDataArrayGetName(userData), name) == 0)
            {
                result = 1;
                break;
            }
        }
        if (result == 1)
        {
            return 1;
        }
    }
    return 0;
}

// FUN_001a6860
void* K_Clump_FindIntUsrDataFrameCb(void* object, void* data)
{
    u32* context = data;
    s32 resourceIndex;
    s32 materialIndex;
    s32 elementIndex;
    void* material;
    RpUserDataArray* userData;

    for (resourceIndex = 0; resourceIndex < func_0048ede0(object); resourceIndex++)
    {
        material = func_0048ee30(object, resourceIndex);
        if (strcmp(RpUserDataArrayGetName((RpUserDataArray*)material), (const char*)context) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                userData = (RpUserDataArray*)material;
                if (RpUserDataArrayGetFormat(userData) == rpINTUSERDATA &&
                    RpUserDataArrayGetInt(userData, elementIndex) == (s32)context[0x11])
                {
                    context[0x10] = (u32)object;
                    return NULL;
                }
            }
        }
    }
    func_004cb6e0(object, K_Clump_FindIntUsrDataFrameCb, context);
    return object;
}

// FUN_001a69a0
void* K_Clump_FindIntUsrDataFrame(void* object, const char* name, s32 value)
{
    s32 resourceIndex;
    s32 elementIndex;
    void* geometry;
    void* material;
    struct
    {
        char nameCopy[0x40];
        void* result;
        s32 inputValue;
    } context;

    geometry = ((RwObject*)object)->parent;
    strcpy(context.nameCopy, name);
    context.result = NULL;
    context.inputValue = value;
    for (resourceIndex = 0; resourceIndex < func_0048ede0(geometry); resourceIndex++)
    {
        material = func_0048ee30(geometry, resourceIndex);
        if (strcmp(RpUserDataArrayGetName((RpUserDataArray*)material), context.nameCopy) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat((RpUserDataArray*)material) == rpINTUSERDATA &&
                    RpUserDataArrayGetInt((RpUserDataArray*)material, elementIndex) == context.inputValue)
                {
                    context.result = geometry;
                    return context.result;
                }
            }
        }
    }
    func_004cb6e0(geometry, K_Clump_FindIntUsrDataFrameCb, context.nameCopy);
    return context.result;
}

// FUN_001a6af0
void* K_Clump_CountIntUsrDataCb(void* object, void* data)
{
    u32* context = data;
    s32 resourceIndex;
    s32 elementIndex;
    void* material;

    for (resourceIndex = 0; resourceIndex < func_0048ede0(object); resourceIndex++)
    {
        material = func_0048ee30(object, resourceIndex);
        if (strcmp(RpUserDataArrayGetName((RpUserDataArray*)material), (const char*)context) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat((RpUserDataArray*)material) == rpINTUSERDATA)
                {
                    context[0x10]++;
                }
            }
        }
    }
    func_004cb6e0(object, K_Clump_CountIntUsrDataCb, context);
    return object;
}

// FUN_001a6c00
s32 K_Clump_CountIntUsrData(void* object, const char* name)
{
    KClumpUserDataContext context;
    s32 resourceIndex;
    s32 elementIndex;
    void* clump;
    void* material;

    clump = ((RwObject*)object)->parent;
    strcpy(context.name, name);
    context.count = 0;
    for (resourceIndex = 0; resourceIndex < func_0048ede0(clump); resourceIndex++)
    {
        material = func_0048ee30(clump, resourceIndex);
        if (strcmp(RpUserDataArrayGetName((RpUserDataArray*)material), context.name) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat((RpUserDataArray*)material) == rpINTUSERDATA)
                {
                    context.count++;
                }
            }
        }
    }
    func_004cb6e0(clump, K_Clump_CountIntUsrDataCb, &context);
    return (s32)context.count;
}

// FUN_001a6d20
void* K_Clump_IntUsrDataAtCb(void* object, void* data)
{
    u32* context = data;
    s32 resourceIndex;
    s32 elementIndex;
    void* material;

    if (context[0x12] == 1)
    {
        return NULL;
    }
    for (resourceIndex = 0; resourceIndex < func_0048ede0(object); resourceIndex++)
    {
        material = func_0048ee30(object, resourceIndex);
        if (strcmp(RpUserDataArrayGetName((RpUserDataArray*)material), (const char*)context) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat((RpUserDataArray*)material) == rpINTUSERDATA)
                {
                    if (context[0x10] == context[0x11])
                    {
                        context[0x13] = RpUserDataArrayGetInt((RpUserDataArray*)material, elementIndex);
                        context[0x14] = (u32)object;
                        context[0x12] = 1;
                        return NULL;
                    }
                    context[0x11]++;
                }
            }
        }
    }
    func_004cb6e0(object, K_Clump_IntUsrDataAtCb, context);
    return object;
}

// FUN_001A6E90
void K_Clump_GetIntUsrDataAt(KClumpIntPropertyResult* result, void* object, const char* name, s32 index)
{
    KClumpIntSearchContext context;
    s32 resourceIndex;
    s32 elementIndex;
    void* geometry;
    void* material;
    geometry = ((RwObject*)object)->parent;
    memset(&context, 0, 0x54);
    strcpy(context.nameCopy, name);
    context.targetIndex = index;
    for (resourceIndex = 0; resourceIndex < func_0048ede0(geometry); resourceIndex++)
    {
        material = func_0048ee30(geometry, resourceIndex);
        if (strcmp(RpUserDataArrayGetName((RpUserDataArray*)material), context.nameCopy) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat((RpUserDataArray*)material) == rpINTUSERDATA)
                {
                    if (context.targetIndex == context.currentIndex)
                    {
                        context.result.value = RpUserDataArrayGetInt((RpUserDataArray*)material, elementIndex);
                        context.result.frame = geometry;
                        *result = context.result;
                        return;
                    }
                    context.currentIndex++;
                }
            }
        }
    }
    func_004cb6e0(geometry, K_Clump_IntUsrDataAtCb, &context);
    *result = context.result;
}

// FUN_001a7020
void* K_Clump_CreateMetricsDrawTask(s32 unused)
{
    return NULL;
}

// FUN_001a7030
void* K_Clump_UpdateKillMetricsTask(KwlnTask* task)
{
    kwlnTaskDestroyWithHierarchyByName("cpu draw");
    return KWLNTASK_STOP;
}

// FUN_001a7060
void K_Clump_CreateKillMetricsTask(s32 unused)
{
    kwlnTaskCreateWithAutoPriority(NULL, 10,
                                   "kill metrics",
                                   K_Clump_UpdateKillMetricsTask,
                                   NULL, NULL);
}

// FUN_001A70A0
void* K_Clump_UpdateObjectCb(void* object, void* data)
{
    s32 state;
    if (func_0048a2c0(((RpAtomic*)object)->geometry) != 0)
    {
        state = func_0048a480(object);
        if (state != 0 && state != 3)
        {
            switch (state)
            {
            case 1:
                break;
            case 2:
                func_0048a3f0(object, 2);
                break;
            default:
                func_0048a3f0(object, 2);
                break;
            }
        }
        FUN_0048a2a0(object, data);
    }
    else
    {
        func_00466640(data);
    }
    return object;
}

// FUN_001a7170
void func_001a7170(void* object, void* data)
{
    func_004916d0(object, K_Clump_UpdateObjectCb, data);
}

// FUN_001a71a0
void func_001a71a0(u32* state, u32 kind, void* object, u32 enabled, u32 flags)
{
    KClumpMaterialNode* node;

    node = (KClumpMaterialNode*)RwCalloc(1, sizeof(KClumpMaterialNode), 0x40000);
    node->object = object;
    if (enabled == 1)
    {
        state[1]++;
        node->enabled = 1;
    }
    node->flags = flags;
    node->colorScale[0] = 1.0f;
    node->colorScale[1] = 1.0f;
    node->colorScale[2] = 1.0f;
    node->colorScale[3] = 1.0f;
    switch (kind)
    {
    case 0:
    case 1:
        node->kind = 1;
        node->next = *(KClumpMaterialNode**)&state[2];
        *(KClumpMaterialNode**)&state[2] = node;
        break;
    case 2:
        node->kind = 2;
        node->next = *(KClumpMaterialNode**)&state[5];
        *(KClumpMaterialNode**)&state[5] = node;
        break;
    case 3:
        node->kind = 3;
        node->next = *(KClumpMaterialNode**)&state[9];
        *(KClumpMaterialNode**)&state[9] = node;
        break;
    case 4:
        node->kind = 4;
        node->next = *(KClumpMaterialNode**)&state[10];
        *(KClumpMaterialNode**)&state[10] = node;
        break;
    case 5:
        node->kind = 5;
        node->next = *(KClumpMaterialNode**)&state[3];
        *(KClumpMaterialNode**)&state[3] = node;
        break;
    case 6:
        node->kind = 6;
        node->next = *(KClumpMaterialNode**)&state[4];
        *(KClumpMaterialNode**)&state[4] = node;
        break;
    case 7:
        node->kind = 7;
        node->next = *(KClumpMaterialNode**)&state[6];
        *(KClumpMaterialNode**)&state[6] = node;
        break;
    case 8:
        node->kind = 8;
        node->next = *(KClumpMaterialNode**)&state[7];
        *(KClumpMaterialNode**)&state[7] = node;
        break;
    case 9:
        node->kind = 9;
        node->next = *(KClumpMaterialNode**)&state[8];
        *(KClumpMaterialNode**)&state[8] = node;
        break;
    default:
        break;
    }
    state[0]++;
}

/* Material kind priority: a kind later in this list outranks an earlier one (0x00678c00). */
static const u32 sClumpKindRank[10] = { 0, 1, 7, 8, 5, 6, 9, 2, 4, 3 };

/* measured: func_001a7370 nd 34 -> 0 with opt_loop_invariants on (the rank table base is hoisted out of both searches). */
#pragma push
#pragma opt_loop_invariants on
// FUN_001a7370
void* func_001a7370(void* material, void* data)
{
    u32* state = data;
    s32 kind;
    s32 current;
    s32 candidate;

    kind = K_Clump_MatUsrDataGetInt((RpMaterial*)material, "per3MatAlpha");
    if (K_Clump_MatUsrDataHasData((RpMaterial*)material, "per3TrnsWall"))
    {
        if (kind < 2)
        {
            kind = 2;
        }
        state[2] = 1;
    }
    for (current = 0; current < 10; current++)
    {
        if (state[0] == sClumpKindRank[current])
        {
            break;
        }
    }
    for (candidate = 0; candidate < 10; candidate++)
    {
        if (kind == sClumpKindRank[candidate])
        {
            break;
        }
    }
    if (current < candidate)
    {
        state[0] = sClumpKindRank[candidate];
    }
    if (K_Clump_MatUsrDataHasData((RpMaterial*)material, "per3FogDisable") == 1)
    {
        state[1] = 1;
    }
    return material;
}
#pragma pop

// FUN_001A74B0 MATCHING
static void* kclump_alpha_callback(void* material, void* data)
{
    if (((RpMaterial*)material)->color.a == 0xff)
    {
        *(u32*)data = 1;
    }
    return material;
}

// FUN_001a74e0
void* func_001a74e0(void* object, void* data)
{
    u32* state = data;
    u32 callbackState[3];
    void* resources;

    memset(callbackState, 0, sizeof(callbackState));
    resources = ((KClumpContainer*)object)->resources;
    if (resources != NULL)
    {
        FUN_004932c0(resources, func_001a7370, callbackState);
        func_001a71a0(state, callbackState[0], object, callbackState[1], callbackState[2]);
    }
    return object;
}

// FUN_001a7570
void* func_001a7570(void* clump)
{
    KClumpFreeState* state;

    state = RwCalloc(1, 0x2c, 0x40000);
    func_004916d0(clump, func_001a74e0, state);
    if (state->unk04 == 0 &&
        (state->active == 0 ||
         (state->lists[2] == NULL && state->lists[1] == NULL && state->lists[3] == NULL &&
          state->lists[7] == NULL && state->lists[8] == NULL && state->lists[4] == NULL &&
          state->lists[5] == NULL && state->lists[6] == NULL)))
    {
        func_001a7710(state);
        state = NULL;
    }
    return state;
}

// FUN_001a7660
u32 func_001a7660(const KClumpFreeState* state)
{
    if (state == NULL)
    {
        return 0;
    }
    if (state->active == 0 ||
        (state->lists[2] == NULL && state->lists[1] == NULL && state->lists[3] == NULL &&
         state->lists[7] == NULL && state->lists[8] == NULL))
    {
        return 0;
    }
    return 1;
}

// FUN_001a76e0
u32 K_Clump_StateFlagIsSet(const KClumpFreeState* state)
{
    if (state == NULL)
    {
        return 0;
    }
    return state->lists[6] != NULL;
}

#pragma push
#pragma opt_common_subs off /* measured: func_001a7710 nd 303 -> 0 (each list head is loaded again in the loop body) */
// FUN_001a7710
void func_001a7710(KClumpFreeState* work)
{
    KClumpMaterialNode* node;
    KClumpMaterialNode* next;

    if (work == NULL)
        return;
    while (work->lists[0] != NULL)
    {
        node = work->lists[0];
        next = node->next;
        RwFree(node);
        work->lists[0] = next;
    }
    while (work->lists[4] != NULL)
    {
        node = work->lists[4];
        next = node->next;
        RwFree(node);
        work->lists[4] = next;
    }
    while (work->lists[5] != NULL)
    {
        node = work->lists[5];
        next = node->next;
        RwFree(node);
        work->lists[5] = next;
    }
    while (work->lists[1] != NULL)
    {
        node = work->lists[1];
        next = node->next;
        RwFree(node);
        work->lists[1] = next;
    }
    while (work->lists[2] != NULL)
    {
        node = work->lists[2];
        next = node->next;
        RwFree(node);
        work->lists[2] = next;
    }
    while (work->lists[6] != NULL)
    {
        node = work->lists[6];
        next = node->next;
        RwFree(node);
        work->lists[6] = next;
    }
    while (work->lists[3] != NULL)
    {
        node = work->lists[3];
        next = node->next;
        RwFree(node);
        work->lists[3] = next;
    }
    while (work->lists[7] != NULL)
    {
        node = work->lists[7];
        next = node->next;
        RwFree(node);
        work->lists[7] = next;
    }
    while (work->lists[8] != NULL)
    {
        node = work->lists[8];
        next = node->next;
        RwFree(node);
        work->lists[8] = next;
    }
    RwFree(work);
}
#pragma pop

// FUN_001a7910
void func_001a7910(void* object, f32* scale)
{
    KClumpResourceList* resources;
    u32 i;
    u32 color;
    s32 red;
    s32 green;
    s32 blue;
    s32 alpha;
    void* material;
    RwRGBA materialColor;

    resources = (KClumpResourceList*)((KClumpContainer*)object)->resources;
    for (i = 0; i < resources->count; i++)
    {
        material = resources->materials[i];
        FUN_001b5a30(material);
        color = (u32)K_Clump_MatUsrDataGetInt((RpMaterial*)material, "per3modelMatColor");
        red = (s32)((f32)((color >> 16) & 0xff) * scale[0]);
        green = (s32)((f32)((color >> 8) & 0xff) * scale[1]);
        blue = (s32)((f32)(color & 0xff) * scale[2]);
        alpha = (s32)((f32)((color >> 24) & 0xff) * scale[3]);
        if ((u32)red > 0xff)
        {
            red = 0xff;
        }
        materialColor.r = (u8)red;
        if ((u32)green > 0xff)
        {
            green = 0xff;
        }
        materialColor.g = (u8)green;
        if ((u32)blue > 0xff)
        {
            blue = 0xff;
        }
        materialColor.b = (u8)blue;
        if ((u32)alpha > 0xff)
        {
            alpha = 0xff;
        }
        materialColor.a = (u8)alpha;
        ((RpMaterial*)material)->color = materialColor;
    }
}

// FUN_001A7B50
void func_001a7b50(void* stateData, u32 mode)
{
    KClumpFreeState* state = (KClumpFreeState*)stateData;
    KClumpMaterialNode* item;
    RwSphere* sphere;
    RpAtomic* resources;
    RpAtomic* object;
    u32 found;
    if (state == NULL)
    {
        return;
    }
    if (mode == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    }
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    item = state->lists[0];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList0DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    item = state->lists[3];
    while (item != NULL)
    {
        found = 0;
        resources = (RpAtomic*)((RpAtomic*)item->object)->geometry;
        if (resources != NULL)
        {
            func_001a7910(item->object, item->colorScale);
            FUN_004932c0(resources, kclump_alpha_callback, &found);
            if (item->colorScale[3] >= 1.0f && found == 1)
            {
                sphere = func_004912b0(item->object);
                if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
                {
                    if (item->enabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                    }
                    if (sKClumpList0DrawEnabled == 1)
                    {
                        object = (RpAtomic*)item->object;
                        object->renderCallBack(object);
                    }
                    if (item->enabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
                    }
                }
            }
        }
        item = item->next;
    }
    if (mode == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    }
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    item = state->lists[4];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList4DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    if (mode == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    }
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x715fb);
    item = state->lists[5];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList5DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
}

// FUN_001A7FC0
void func_001a7fc0(void* stateData, u32 mode)
{
    KClumpFreeState* state = (KClumpFreeState*)stateData;
    KClumpMaterialNode* item;
    RwSphere* sphere;
    RpAtomic* resources;
    RpAtomic* object;
    u32 found;
    if (state == NULL)
    {
        return;
    }
    if (mode == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    }
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    item = state->lists[6];
    while (item != NULL)
    {
        found = 0;
        resources = (RpAtomic*)((RpAtomic*)item->object)->geometry;
        if (resources != NULL)
        {
            FUN_004932c0(resources, kclump_alpha_callback, &found);
            if (found == 0)
            {
                sphere = func_004912b0(item->object);
                if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
                {
                    if (item->enabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                    }
                    if (sKClumpList6DrawEnabled == 1)
                    {
                        object = (RpAtomic*)item->object;
                        object->renderCallBack(object);
                    }
                    if (item->enabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
                    }
                }
            }
        }
        item = item->next;
    }
}

/* Draws the field clump render lists pass by pass (opaque, alpha-tested, sorted alpha) and queues the blended ones.
 * measured: func_001a8140 opt_lifetimes on: nd 63 -> 0 (retail colours the state pointer $s0, the list cursor $s1 and the mode $s2). */
#pragma push
#pragma opt_lifetimes on
// FUN_001a8140
void func_001a8140(void* stateData, u32 mode)
{
    KClumpFreeState* state = (KClumpFreeState*)stateData;
    KClumpMaterialNode* item;
    RwSphere* sphere;
    RpAtomic* resources;
    RpAtomic* object;
    f32 alpha;
    u32 found;
    if (state == NULL)
    {
        return;
    }
    if (mode == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    }
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x715fb);
    item = state->lists[1];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList1DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    if (gFldShadowRenderActive == 1)
    {
        RpSkyRenderStateSet(2, (void*)0x44);
        RpSkyRenderStateSet(3, (void*)0x707fd);
    }
    else
    {
        RpSkyRenderStateSet(2, (void*)0x44);
        RpSkyRenderStateSet(3, (void*)0x735fb);
    }
    item = state->lists[2];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (gFldShadowCharRenderGuard == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    if (mode == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    }
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    item = state->lists[3];
    while (item != NULL)
    {
        found = 0;
        resources = (RpAtomic*)((RpAtomic*)item->object)->geometry;
        if (resources != NULL)
        {
            FUN_004932c0(resources, kclump_alpha_callback, &found);
            if (found == 0)
            {
                sphere = func_004912b0(item->object);
                if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
                {
                    if (item->enabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                    }
                    if ((item->flags == 0 || item->colorScale[3] == 1.0f) && sKClumpList3DrawEnabled == 1)
                    {
                        object = (RpAtomic*)item->object;
                        object->renderCallBack(object);
                    }
                    if (item->enabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
                    }
                }
            }
        }
        item = item->next;
    }
    if (mode == 1)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    }
    RpSkyRenderStateSet(2, (void*)0x42);
    RpSkyRenderStateSet(3, (void*)0x71801);
    item = state->lists[8];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (item->flags == 1 && (alpha = item->colorScale[3]) < 1.0f && !(alpha <= 0.0f))
            {
                if (sKClumpList8DrawEnabled == 1)
                {
                    K_Clump_AddMaterialNode(&gUnk_008668f0, item);
                }
            }
            else if (sKClumpList8DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    RpSkyRenderStateSet(2, (void*)0x48);
    RpSkyRenderStateSet(3, (void*)0x71801);
    item = state->lists[7];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (item->flags == 1 && (alpha = item->colorScale[3]) < 1.0f && !(alpha <= 0.0f))
            {
                if (sKClumpList7DrawEnabled == 1)
                {
                    K_Clump_AddMaterialNode(&gUnk_008668f0, item);
                }
            }
            else if (sKClumpList7DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->enabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    item = state->lists[3];
    while (item != NULL)
    {
        if (item->flags == 1 && sKClumpList3DrawEnabled == 1)
        {
            alpha = item->colorScale[3];
            if (alpha < 1.0f && !(alpha <= 0.0f))
            {
                K_Clump_AddMaterialNode(&gUnk_008668f0, item);
            }
        }
        item = item->next;
    }
}
#pragma pop

// FUN_001A8820
void* K_Clump_RenderAtomicIfVisibleCb(void* item, void* data)
{
    RwSphere* sphere;
    if ((((RpAtomic*)item)->object.object.flags & 4) == 0)
    {
        return item;
    }
    if (((RpAtomic*)item)->geometry != NULL)
    {
        sphere = func_004912b0(item);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            ((RpAtomic*)item)->renderCallBack((RpAtomic*)item);
            if (sKClumpDebugSphereEnabled == 1)
            {
                RwRGBA debugColor = { 255, 0, 0, 255 };
                RwSphere* sphere2;
                sphere2 = func_004912b0(item);
                primSphereLine3D((RwV3d*)sphere2, sphere2->radius, &debugColor, 0);
            }
        }
    }
    return item;
}

// FUN_001a88e0
void K_Clump_RenderVisibleAtomics(void* object)
{
    func_004916d0(object, K_Clump_RenderAtomicIfVisibleCb, NULL);
}

// FUN_001a8910
void K_Clump_ClearNodeList(KClumpNodeList* list)
{
    list->count = 0;
}
// FUN_001a8920
void K_Clump_AddMaterialNode(KClumpNodeList* entries, const KClumpMaterialNode* source)
{
    if (entries->count >= 0x80)
    {
        K_Assert("k_clump.c", 0x3eb);
    }
    entries->items[entries->count] = *source;
    entries->count++;
}




/* One commutative address add remains. */
















// Retail offsets 0x000-0x730: scene/time/date dispatch and 13 audio-table branches; 0x734-0x73f is tail padding.




// W419 rejected probes (verify.py; nd/object/window and nd/object rate):
// func_001a8140 callback aliases: 1079/1640/1760 (0.6579) -> 1100/1656/1760 (0.6643).
