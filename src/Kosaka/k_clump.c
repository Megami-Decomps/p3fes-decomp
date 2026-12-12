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
    u8 pad_0000[0x18];
    void* resources;     // 0x18
} KClumpContainer;
typedef struct KClumpResourceList
{
    u8 pad_0000[0x20];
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
extern RwSphere* func_004912b0(void* atomic);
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
extern void K_Clump_AddAtomicCategory(u32* clumpState, u32 category, void* object, u32 fogDisabled, u32 transWall);
extern void* K_Clump_CollectMaterialFlags(void* material, void* flags);
extern void* K_Clump_CollectAtomic(void* atomic, void* clumpState);
/* Free-list set: nine independent singly linked lists of material nodes. */
extern void K_Clump_FreeState(KClumpFreeState* state);
extern void K_Clump_ApplyMaterialColorScale(void* atomic, f32* tint);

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

/* RpClump atomic callback: stops (returns NULL, found = 1) at the first atomic with a material that carries user data
 * of the searched name. */
// FUN_001A65C0
void* K_Clump_AtomicMatUsrDataCb(void* geometry, void* data)
{
    const char** name = data;
    KClumpAtomicSearch* search = (KClumpAtomicSearch*)name;
    KClumpResourceList* resourceList;
    s32 resourceIndex;
    RpMaterial* material;
    s32 materialIndex;
    u32 found;
    RpUserDataArray* userData;
    resourceList = (KClumpResourceList*)((RpAtomic*)geometry)->geometry;
    for (resourceIndex = 0; resourceIndex < (s32)resourceList->count; resourceIndex++)
    {
        material = resourceList->materials[resourceIndex];
        found = 0;
        for (materialIndex = 0; materialIndex < RpMaterialGetUserDataArrayCount(material); materialIndex++)
        {
            userData = RpMaterialGetUserDataArray(material, materialIndex);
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

/* Returns 1 when any material of the geometry's material list has a user-data array with the given name. */
// FUN_001A6740
u32 K_Clump_GeometryHasMatUsrData(RpWorld* geometry, const char* name)
{
    s32 resourceIndex;
    RpMaterial* material;
    s32 materialIndex;
    u32 result;
    RpUserDataArray* userData;

    for (resourceIndex = 0; resourceIndex < (s32)(u32)geometry->matList.numMaterials; resourceIndex++)
    {
        material = geometry->matList.materials[resourceIndex];
        result = 0;
        for (materialIndex = 0; materialIndex < RpMaterialGetUserDataArrayCount(material); materialIndex++)
        {
            userData = RpMaterialGetUserDataArray(material, materialIndex);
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

/* Frame callback: looks for an integer user-data array of the searched name on the frame that holds the searched
 * value and records the frame; recurses into the children (RwFrameForAllChildren). */
// FUN_001a6860
void* K_Clump_FindIntUsrDataFrameCb(void* object, void* data)
{
    u32* context = data;
    s32 resourceIndex;
    s32 materialIndex;
    s32 elementIndex;
    RpUserDataArray* material;
    RpUserDataArray* userData;

    for (resourceIndex = 0; resourceIndex < func_0048ede0(object); resourceIndex++)
    {
        material = func_0048ee30(object, resourceIndex);
        if (strcmp(RpUserDataArrayGetName(material), (const char*)context) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                userData = material;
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

/* Finds the frame of an object (or its descendants) that carries an integer user-data element `value` under the array
 * name `name`; NULL when none. */
// FUN_001a69a0
void* K_Clump_FindIntUsrDataFrame(RpClump* object, const char* name, s32 value)
{
    s32 resourceIndex;
    s32 elementIndex;
    void* geometry;
    RpUserDataArray* material;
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
        if (strcmp(RpUserDataArrayGetName(material), context.nameCopy) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat(material) == rpINTUSERDATA &&
                    RpUserDataArrayGetInt(material, elementIndex) == context.inputValue)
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

/* Frame callback: adds the number of integer user-data elements of the searched array name on the frame to the
 * running count and recurses into the children. */
// FUN_001a6af0
void* K_Clump_CountIntUsrDataCb(void* object, void* data)
{
    u32* context = data;
    s32 resourceIndex;
    s32 elementIndex;
    RpUserDataArray* material;

    for (resourceIndex = 0; resourceIndex < func_0048ede0(object); resourceIndex++)
    {
        material = func_0048ee30(object, resourceIndex);
        if (strcmp(RpUserDataArrayGetName(material), (const char*)context) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat(material) == rpINTUSERDATA)
                {
                    context[0x10]++;
                }
            }
        }
    }
    func_004cb6e0(object, K_Clump_CountIntUsrDataCb, context);
    return object;
}

/* Counts the integer user-data elements stored under the array name `name` on the frame of an object and all its
 * descendants. */
// FUN_001a6c00
s32 K_Clump_CountIntUsrData(void* object, const char* name)
{
    KClumpUserDataContext context;
    s32 resourceIndex;
    s32 elementIndex;
    void* clump;
    RpUserDataArray* material;

    clump = ((RwObject*)object)->parent;
    strcpy(context.name, name);
    context.count = 0;
    for (resourceIndex = 0; resourceIndex < func_0048ede0(clump); resourceIndex++)
    {
        material = func_0048ee30(clump, resourceIndex);
        if (strcmp(RpUserDataArrayGetName(material), context.name) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat(material) == rpINTUSERDATA)
                {
                    context.count++;
                }
            }
        }
    }
    func_004cb6e0(clump, K_Clump_CountIntUsrDataCb, &context);
    return (s32)context.count;
}

/* Frame callback: walks the integer user-data elements of the searched name in order and, at the requested ordinal,
 * stores the value and its frame in the result. */
// FUN_001a6d20
void* K_Clump_IntUsrDataAtCb(void* object, void* data)
{
    u32* context = data;
    s32 resourceIndex;
    s32 elementIndex;
    RpUserDataArray* material;

    if (context[0x12] == 1)
    {
        return NULL;
    }
    for (resourceIndex = 0; resourceIndex < func_0048ede0(object); resourceIndex++)
    {
        material = func_0048ee30(object, resourceIndex);
        if (strcmp(RpUserDataArrayGetName(material), (const char*)context) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat(material) == rpINTUSERDATA)
                {
                    if (context[0x10] == context[0x11])
                    {
                        context[0x13] = RpUserDataArrayGetInt(material, elementIndex);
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

/* Returns, in a KClumpIntPropertyResult, the value and owning frame of the `index`-th integer user-data element named
 * `name` in the frame tree of an object. */
// FUN_001A6E90
void K_Clump_GetIntUsrDataAt(KClumpIntPropertyResult* result, void* object, const char* name, s32 index)
{
    KClumpIntSearchContext context;
    s32 resourceIndex;
    s32 elementIndex;
    void* geometry;
    RpUserDataArray* material;
    geometry = ((RwObject*)object)->parent;
    memset(&context, 0, 0x54);
    strcpy(context.nameCopy, name);
    context.targetIndex = index;
    for (resourceIndex = 0; resourceIndex < func_0048ede0(geometry); resourceIndex++)
    {
        material = func_0048ee30(geometry, resourceIndex);
        if (strcmp(RpUserDataArrayGetName(material), context.nameCopy) == 0)
        {
            for (elementIndex = 0; elementIndex < func_0048ef30(material); elementIndex++)
            {
                if (RpUserDataArrayGetFormat(material) == rpINTUSERDATA)
                {
                    if (context.targetIndex == context.currentIndex)
                    {
                        context.result.value = RpUserDataArrayGetInt(material, elementIndex);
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
    kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_GAME_ROOT_BASE,
                                   "kill metrics",
                                   K_Clump_UpdateKillMetricsTask,
                                   NULL, NULL);
}

/* RpClump atomic callback of K_Clump_UpdateObjects: when func_0048a2c0 accepts the atomic's geometry it sets an
 * atomic state that is not 0, 1 or 3 to 2 (func_0048a3f0) and passes `data` (the animation hierarchy) to
 * FUN_0048a2a0; any other atomic goes to func_00466640. */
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
void K_Clump_UpdateObjects(RpClump* clump, RpHAnimHierarchy* hierarchy)
{
    func_004916d0(clump, K_Clump_UpdateObjectCb, hierarchy);
}

/* Adds an atomic to a clump render state: allocates a KClumpMaterialNode (colour scale 1, 1, 1, 1; fogDisabled and transWall from the arguments)
 * and pushes it on the list of its category (categories 0 and 1 -> list 0, 2 -> list 3, 3 -> list 7, 4 -> list 8, 5 -> list 1, 6 -> list 2, 7 ->
 * list 4, 8 -> list 5, 9 -> list 6); the state counts the node and, for fogDisabled, the fog-disabled nodes. */
// FUN_001a71a0
void K_Clump_AddAtomicCategory(u32* clumpState, u32 category, void* object, u32 fogDisabled, u32 transWall)
{
    KClumpMaterialNode* node;

    node = (KClumpMaterialNode*)RwCalloc(1, sizeof(KClumpMaterialNode), 0x40000);
    node->object = object;
    if (fogDisabled == 1)
    {
        clumpState[1]++;
        node->fogDisabled = 1;
    }
    node->transWall = transWall;
    node->colorScale[0] = 1.0f;
    node->colorScale[1] = 1.0f;
    node->colorScale[2] = 1.0f;
    node->colorScale[3] = 1.0f;
    switch (category)
    {
    case 0:
    case 1:
        node->kind = 1;
        node->next = *(KClumpMaterialNode**)&clumpState[2];
        *(KClumpMaterialNode**)&clumpState[2] = node;
        break;
    case K_CLUMP_MAT_DUAL_PASS:
        node->kind = 2;
        node->next = *(KClumpMaterialNode**)&clumpState[5];
        *(KClumpMaterialNode**)&clumpState[5] = node;
        break;
    case K_CLUMP_MAT_ALPHA48:
        node->kind = 3;
        node->next = *(KClumpMaterialNode**)&clumpState[9];
        *(KClumpMaterialNode**)&clumpState[9] = node;
        break;
    case K_CLUMP_MAT_ALPHA42:
        node->kind = 4;
        node->next = *(KClumpMaterialNode**)&clumpState[10];
        *(KClumpMaterialNode**)&clumpState[10] = node;
        break;
    case K_CLUMP_MAT_BLEND_ZWRITE:
        node->kind = 5;
        node->next = *(KClumpMaterialNode**)&clumpState[3];
        *(KClumpMaterialNode**)&clumpState[3] = node;
        break;
    case K_CLUMP_MAT_BLEND_SHADOW_TEST:
        node->kind = 6;
        node->next = *(KClumpMaterialNode**)&clumpState[4];
        *(KClumpMaterialNode**)&clumpState[4] = node;
        break;
    case K_CLUMP_MAT_PRIMARY_NO_ZWRITE:
        node->kind = 7;
        node->next = *(KClumpMaterialNode**)&clumpState[6];
        *(KClumpMaterialNode**)&clumpState[6] = node;
        break;
    case K_CLUMP_MAT_PRIMARY_ZWRITE:
        node->kind = 8;
        node->next = *(KClumpMaterialNode**)&clumpState[7];
        *(KClumpMaterialNode**)&clumpState[7] = node;
        break;
    case K_CLUMP_MAT_SECONDARY:
        node->kind = 9;
        node->next = *(KClumpMaterialNode**)&clumpState[8];
        *(KClumpMaterialNode**)&clumpState[8] = node;
        break;
    default:
        break;
    }
    clumpState[0]++;
}

/* Material kind priority: a kind later in this list outranks an earlier one (0x00678c00). */
static const u32 sClumpKindRank[10] = { 0, 1, 7, 8, 5, 6, 9, 2, 4, 3 };

/* measured: K_Clump_CollectMaterialFlags nd 34 -> 0 with opt_loop_invariants on (the rank table base is hoisted out of both searches). */
#pragma push
#pragma opt_loop_invariants on
/* per3TrnsWall marks the node transWall and raises per3MatAlpha values below 2 to kind 2. The atomic keeps the
 * highest-ranked kind across its materials (sClumpKindRank, low to high: 0, 1, 7, 8, 5, 6, 9, 2, 4, 3) and
 * records per3FogDisable. */
// FUN_001a7370
void* K_Clump_CollectMaterialFlags(void* material, void* flags)
{
    u32* state = flags;
    s32 kind;
    s32 bestRank;
    s32 materialRank;

    kind = K_Clump_MatUsrDataGetInt((RpMaterial*)material, "per3MatAlpha");
    if (K_Clump_MatUsrDataHasData((RpMaterial*)material, "per3TrnsWall"))
    {
        if (kind < 2)
        {
            kind = 2;
        }
        state[2] = 1;
    }
    for (bestRank = 0; bestRank < 10; bestRank++)
    {
        if (state[0] == sClumpKindRank[bestRank])
        {
            break;
        }
    }
    for (materialRank = 0; materialRank < 10; materialRank++)
    {
        if (kind == sClumpKindRank[materialRank])
        {
            break;
        }
    }
    if (bestRank < materialRank)
    {
        state[0] = sClumpKindRank[materialRank];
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
void* K_Clump_CollectAtomic(void* atomic, void* clumpState)
{
    u32* state = clumpState;
    u32 callbackState[3];
    void* resources;

    memset(callbackState, 0, sizeof(callbackState));
    resources = ((KClumpContainer*)atomic)->resources;
    if (resources != NULL)
    {
        FUN_004932c0(resources, K_Clump_CollectMaterialFlags, callbackState);
        K_Clump_AddAtomicCategory(state, callbackState[0], atomic, callbackState[1], callbackState[2]);
    }
    return atomic;
}

/* Free the state and return NULL if no atomic disables fog and no node sits outside list 0 (list 0 itself is
 * not tested). In its ordinary draw path mdlDraw then calls K_Clump_RenderVisibleAtomics. */
// FUN_001a7570
void* K_Clump_CreateBuckets(RpClump* sourceClump)
{
    KClumpFreeState* state;

    state = RwCalloc(1, 0x2c, 0x40000);
    func_004916d0(sourceClump, K_Clump_CollectAtomic, state);
    if (state->fogDisabledCount == 0 &&
        (state->nodeCount == 0 ||
         (state->lists[2] == NULL && state->lists[1] == NULL && state->lists[3] == NULL &&
          state->lists[7] == NULL && state->lists[8] == NULL && state->lists[4] == NULL &&
          state->lists[5] == NULL && state->lists[6] == NULL)))
    {
        K_Clump_FreeState(state);
        state = NULL;
    }
    return state;
}

// FUN_001a7660
u32 K_Clump_HasBlendPassEntries(const KClumpFreeState* state)
{
    if (state == NULL)
    {
        return 0;
    }
    if (state->nodeCount == 0 ||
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
#pragma opt_common_subs off /* measured: K_Clump_FreeState nd 303 -> 0 (each list head is loaded again in the loop body) */
// FUN_001a7710
void K_Clump_FreeState(KClumpFreeState* state)
{
    KClumpMaterialNode* node;
    KClumpMaterialNode* nextNode;

    if (state == NULL)
        return;
    while (state->lists[0] != NULL)
    {
        node = state->lists[0];
        nextNode = node->next;
        RwFree(node);
        state->lists[0] = nextNode;
    }
    while (state->lists[4] != NULL)
    {
        node = state->lists[4];
        nextNode = node->next;
        RwFree(node);
        state->lists[4] = nextNode;
    }
    while (state->lists[5] != NULL)
    {
        node = state->lists[5];
        nextNode = node->next;
        RwFree(node);
        state->lists[5] = nextNode;
    }
    while (state->lists[1] != NULL)
    {
        node = state->lists[1];
        nextNode = node->next;
        RwFree(node);
        state->lists[1] = nextNode;
    }
    while (state->lists[2] != NULL)
    {
        node = state->lists[2];
        nextNode = node->next;
        RwFree(node);
        state->lists[2] = nextNode;
    }
    while (state->lists[6] != NULL)
    {
        node = state->lists[6];
        nextNode = node->next;
        RwFree(node);
        state->lists[6] = nextNode;
    }
    while (state->lists[3] != NULL)
    {
        node = state->lists[3];
        nextNode = node->next;
        RwFree(node);
        state->lists[3] = nextNode;
    }
    while (state->lists[7] != NULL)
    {
        node = state->lists[7];
        nextNode = node->next;
        RwFree(node);
        state->lists[7] = nextNode;
    }
    while (state->lists[8] != NULL)
    {
        node = state->lists[8];
        nextNode = node->next;
        RwFree(node);
        state->lists[8] = nextNode;
    }
    RwFree(state);
}
#pragma pop

/* Tints every material of an atomic: its per3modelMatColor user colour times a per-channel scale. */
// FUN_001a7910
void K_Clump_ApplyMaterialColorScale(void* atomic, f32* tint)
{
    KClumpResourceList* resources;
    u32 i;
    u32 packedColor;
    s32 red;
    s32 green;
    s32 blue;
    s32 alpha;
    void* material;
    RwRGBA materialColor;

    resources = (KClumpResourceList*)((KClumpContainer*)atomic)->resources;
    for (i = 0; i < resources->count; i++)
    {
        material = resources->materials[i];
        K_Fldrc_EnsureMaterialColorBackup(material);
        packedColor = (u32)K_Clump_MatUsrDataGetInt((RpMaterial*)material, "per3modelMatColor");
        red = (s32)((f32)((packedColor >> 16) & 0xff) * tint[0]);
        green = (s32)((f32)((packedColor >> 8) & 0xff) * tint[1]);
        blue = (s32)((f32)(packedColor & 0xff) * tint[2]);
        alpha = (s32)((f32)((packedColor >> 24) & 0xff) * tint[3]);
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

/* Draws the first pass of a clump render state (opaque and alpha-tested lists). */
// FUN_001A7B50
void K_Clump_DrawPrimaryPass(KClumpFreeState* state, u32 mode)
{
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    item = state->lists[0];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList0DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->fogDisabled == 1)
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
            K_Clump_ApplyMaterialColorScale(item->object, item->colorScale);
            FUN_004932c0(resources, kclump_alpha_callback, &found);
            if (item->colorScale[3] >= 1.0f && found == 1)
            {
                sphere = func_004912b0(item->object);
                if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
                {
                    if (item->fogDisabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                    }
                    if (sKClumpList0DrawEnabled == 1)
                    {
                        object = (RpAtomic*)item->object;
                        object->renderCallBack(object);
                    }
                    if (item->fogDisabled == 1)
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    item = state->lists[4];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList4DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->fogDisabled == 1)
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x715fb);
    item = state->lists[5];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList5DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
}

/* Second pass of the clump draw: with mode 1 turns Z write off, then draws list 6, only the nodes whose materials have no alpha
 * (kclump_alpha_callback finds nothing), each inside the camera frustum test with fog switched off for fogDisabled nodes. */
// FUN_001A7FC0
void K_Clump_DrawSecondaryPass(KClumpFreeState* state, u32 mode)
{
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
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
                    if (item->fogDisabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                    }
                    if (sKClumpList6DrawEnabled == 1)
                    {
                        object = (RpAtomic*)item->object;
                        object->renderCallBack(object);
                    }
                    if (item->fogDisabled == 1)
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
 * measured: K_Clump_DrawBlendPass opt_lifetimes on: nd 63 -> 0 (retail colours the state pointer $s0, the list cursor $s1 and the mode $s2). */
#pragma push
#pragma opt_lifetimes on
/* Draws the third pass of a clump render state and queues the faded nodes for the sorted blend pass. */
// FUN_001a8140
void K_Clump_DrawBlendPass(KClumpFreeState* state, u32 mode)
{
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x715fb);
    item = state->lists[1];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (sKClumpList1DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    if (gFldShadowRenderActive == 1)
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x707fd);
    }
    else
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x735fb);
    }
    item = state->lists[2];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (gFldShadowCharRenderGuard == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->fogDisabled == 1)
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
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
                    if (item->fogDisabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                    }
                    if ((item->transWall == 0 || item->colorScale[3] == 1.0f) && sKClumpList3DrawEnabled == 1)
                    {
                        object = (RpAtomic*)item->object;
                        object->renderCallBack(object);
                    }
                    if (item->fogDisabled == 1)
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x42);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    item = state->lists[8];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (item->transWall == 1 && (alpha = item->colorScale[3]) < 1.0f && !(alpha <= 0.0f))
            {
                if (sKClumpList8DrawEnabled == 1)
                {
                    K_Clump_AddMaterialNode(&gKClumpBlendList, item);
                }
            }
            else if (sKClumpList8DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    item = state->lists[7];
    while (item != NULL)
    {
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            }
            if (item->transWall == 1 && (alpha = item->colorScale[3]) < 1.0f && !(alpha <= 0.0f))
            {
                if (sKClumpList7DrawEnabled == 1)
                {
                    K_Clump_AddMaterialNode(&gKClumpBlendList, item);
                }
            }
            else if (sKClumpList7DrawEnabled == 1)
            {
                object = (RpAtomic*)item->object;
                object->renderCallBack(object);
            }
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
            }
        }
        item = item->next;
    }
    item = state->lists[3];
    while (item != NULL)
    {
        if (item->transWall == 1 && sKClumpList3DrawEnabled == 1)
        {
            alpha = item->colorScale[3];
            if (alpha < 1.0f && !(alpha <= 0.0f))
            {
                K_Clump_AddMaterialNode(&gKClumpBlendList, item);
            }
        }
        item = item->next;
    }
}
#pragma pop

/* RpClump atomic callback: renders an atomic with its own render callback when its visible flag (4) is set, it has a
 * geometry and its bounding sphere is inside the camera frustum; draws a red debug sphere when
 * sKClumpDebugSphereEnabled is 1. */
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
void K_Clump_RenderVisibleAtomics(RpClump* object)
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
// K_Clump_DrawBlendPass callback aliases: 1079/1640/1760 (0.6579) -> 1100/1656/1760 (0.6643).
