#include "Utils.h"
#include "Main/Battle/Cmd/bse_main.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "h_cdvd.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Social/gc_res.h"
#include "rwEngineCalls.h"
#include "Main/Social/sfl_suit.h"
#include "Main/Battle/Data/datPersonaTypes.h"




extern int sprintf(char* buffer, const char* format, ...);
extern char* strcpy(char* destination, const char* source);

/* The GC resource task owns this private work area (DAT_007ce2fc). */
typedef struct GcResPair
{
    u32 flags;
    s32 majorId;
    s32 minorId;
    void* raster;
    u32 refs;
} GcResPair;
typedef struct GcResPairAtWork
{
    u8 pad_00[0x4c];
    u32 flags;
    s32 majorId;
    s32 minorId;
    void* raster;
    u32 refs;
} GcResPairAtWork;

typedef struct GcResPersona
{
    u32 flags;
    s16 id;
    u16 pad06;
    void* raster;
    u32 refs;
} GcResPersona;

typedef struct GcResRequest
{
    u32 flags;
    u32 state;
    HCdvd* cdvd;
    u8 pad_0c[0x104];
    u32 type;
    u32 slot;
    u8 pad_118[0xc];
} GcResRequest;

typedef struct GcResWork
{
    u32 flags;
    void* cardRaster;
    void* miscRaster;
    u32 loadedFlags;
    u32 unused10; // 0x10. Only gcResInit stores 0, nothing reads it
    u32 unused14; // 0x14. Only gcResInit stores 0, nothing reads it
    u32 unused18; // 0x18. Only gcResInit stores 0, nothing reads it
    u8 pad_1c[4];
    void* cardResources[7];        // 0x20
    void* miscResources[2];        // 0x3c
    u32 unused44; // 0x44. Only gcResInit stores 0, nothing reads it
    u32 pendingCount;              // 0x48
    GcResPair pairs[0x10];         // 0x4c
    GcResPersona personas[0x10];   // 0x18c
    GcResRequest requests[0x20];   // 0x28c
} GcResWork;

/* Resolve the current request slot at each access; retail adds the work base first. */
static inline GcResPair* gcResPairAt(GcResWork* work, u32 index)
{
    return &work->pairs[index];
}

static inline GcResPersona* gcResPersonaAt(GcResWork* work, u32 index)
{
    return &work->personas[index];
}

// Offset table at the front of the card/misc TMX resource blob.
typedef struct GcResTmxOffset
{
    s32 offset;     // 0x00. Byte offset from the start of the resource
    u32 unused04;   // 0x04
} GcResTmxOffset;

typedef char GcResTmxOffset_size_must_be_0x08[sizeof(GcResTmxOffset) == 0x08 ? 1 : -1];

typedef struct GcResTmxResource
{
    u8 unused00[4];        // 0x00
    u16 entryCount;          // 0x04
    u8 pad_06[2];        // 0x06
    GcResTmxOffset offsets[10]; // 0x08. 7 card rasters, the card sheet, 2 misc rasters
} GcResTmxResource;

static u8* sGcRes;


s32 gcResIsSuitCardRequested(s32 majorId, s32 minorId);
void* gcResFindSuitCardSlot(s32 majorId, s32 minorId);
void gcResAddSuitCardRef(s32 majorId, s32 minorId);
s32 gcResFindFreeSuitSlot(void);
u32 gcResIsPersonaCardRequested(s16 id);
void* gcResFindPersonaCardSlot(s16 id);
s32 gcResFindFreePersonaSlot(void);
void gcResAddPersonaCardRef(s16 id);
void* gcResFindFreeRequestSlot(void);

/* Initialises the card texture resource manager (request, suit-pair and persona slot tables). */
// FUN_00219C90
void gcResInit(void* work)
{
    GcResWork* typedWork;
    GcResRequest* request;
    GcResPair* pair;
    GcResPersona* persona;
    s32 i;

    K_ASSERT(sGcRes == NULL, 0x95);
    typedWork = (GcResWork*)work;
    typedWork->flags = 0;
    typedWork->unused14 = 0;
    typedWork->unused18 = 0;
    typedWork->loadedFlags = 0;
    typedWork->unused10 = 0;
    typedWork->cardRaster = NULL;
    typedWork->miscRaster = NULL;
    typedWork->unused44 = 0;
    typedWork->pendingCount = 0;
    for (i = 0; i < 0x20; i++) {
        request = &typedWork->requests[i];
        request->flags = 0;
    }
    for (i = 0; i < 0x10; i++) {
        pair = &typedWork->pairs[i];
        pair->flags = 0;
    }
    for (i = 0; i < 0x10; i++) {
        persona = &typedWork->personas[i];
        persona->flags = 0;
    }
    sGcRes = (u8*)typedWork;
}

/* Per-frame update of the card texture loader: finishes the finished file requests into rasters. */
// FUN_00219D90
void gcResUpdate(void)
{
    GcResWork* work;
    GcResRequest* request;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x20; i++)
    {
        request = &work->requests[i];
        if (~request->flags & 1)
        {
            continue;
        }
        switch (request->state)
        {
        case 0:
            K_ASSERT(false, 0xc1);
            continue;
        case 1:
            if (H_Cdvd_IsFileLoaded(request->cdvd) == 0)
            {
                continue;
            }
            switch (request->type)
            {
            case 2:
                switch (request->slot)
                {
                case 0:
                    K_ASSERT((~work->loadedFlags & 1) != 0, 0xcf);
                    work->cardRaster = bpTexCreateTmxRaster(request->cdvd->fileMemory);
                    work->loadedFlags |= GC_RES_LOADED_CARD_RASTER;
                    H_Cdvd_Destroy(request->cdvd);
                    request->flags &= ~1u;
                    break;
                case 1:
                    K_ASSERT((~work->loadedFlags & 2) != 0, 0xd6);
                    work->miscRaster = bpTexCreateTmxRaster(request->cdvd->fileMemory);
                    work->loadedFlags |= GC_RES_LOADED_MISC_RASTER;
                    work->pendingCount = 1;
                    work->flags &= ~4u;
                    H_Cdvd_Destroy(request->cdvd);
                    request->flags &= ~1u;
                    break;
                }
                break;
            case 0:
                K_ASSERT((~gcResPairAt(work, request->slot)->flags & 2) != 0, 0xe3);
                {
                    void* raster = bpTexCreateTmxRaster(request->cdvd->fileMemory);
                    gcResPairAt(work, request->slot)->raster = raster;
                }
                gcResPairAt(work, request->slot)->flags |= 2;
                H_Cdvd_Destroy(request->cdvd);
                request->flags &= ~1u;
                break;
            case 1:
                K_ASSERT((~gcResPersonaAt(work, request->slot)->flags & 2) != 0, 0xeb);
                {
                    void* raster = bpTexCreateTmxRaster(request->cdvd->fileMemory);
                    gcResPersonaAt(work, request->slot)->raster = raster;
                }
                gcResPersonaAt(work, request->slot)->flags |= 2;
                H_Cdvd_Destroy(request->cdvd);
                request->flags &= ~1u;
                break;
            }
            request->state = 2;
            break;
        case 2:
            K_ASSERT(false, 0xf8);
            break;
        }
    }
}

// FUN_0021A120
u32 gcResHasPendingRequests(void)
{
    GcResWork* work;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x20; i++)
    {
        if (((GcResRequest*)&work->requests[i])->flags & 1 != 0)
        {
            break;
        }
    }
    return i < 0x20;
}

/* Shuts the card texture manager down and frees its rasters. */
// FUN_0021A1B0
void gcResShutdown(void)
{
    GcResWork* work;
    s32 resourceIndex;
    s32 rosterIndex;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    if ((work->loadedFlags & GC_RES_LOADED_CARD_RASTER) != 0)
    {
        func_004cde90(work->cardRaster);
    }
    if ((work->loadedFlags & GC_RES_LOADED_MISC_RASTER) != 0)
    {
        func_004cde90(work->miscRaster);
    }
    if ((work->loadedFlags & GC_RES_LOADED_CARD_RESOURCES) != 0)
    {
        for (resourceIndex = 0; resourceIndex < 7; resourceIndex++)
        {
            void** resource = &work->cardResources[resourceIndex];
            func_004cde90(*resource);
        }
    }
    if ((work->loadedFlags & GC_RES_LOADED_MISC_RESOURCES) != 0)
    {
        for (resourceIndex = 0; resourceIndex < 2; resourceIndex++)
        {
            void** resource = &work->miscResources[resourceIndex];
            func_004cde90(*resource);
        }
    }
    for (rosterIndex = 0; rosterIndex < 0x10; rosterIndex++)
    {
        GcResPair* pair = &work->pairs[rosterIndex];
        if ((~pair->flags & 1) == 0)
        {
            K_ASSERT((pair->flags & 2) != 0, 0x12f);
            func_004cde90(pair->raster);
        }
    }
    for (rosterIndex = 0; rosterIndex < 0x10; rosterIndex++)
    {
        GcResPersona* persona = &work->personas[rosterIndex];
        if ((~persona->flags & 1) == 0)
        {
            K_ASSERT((persona->flags & 2) != 0, 0x138);
            func_004cde90(persona->raster);
        }
    }
    sGcRes = NULL;
}

// FUN_0021a3a0
void* gcResGetCardRaster(void)
{
    GcResWork* work;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    K_ASSERT((work->loadedFlags & 1) != 0, 0x143);
    return work->cardRaster;
}

// FUN_0021a410
void* gcResGetMiscRaster(void)
{
    GcResWork* work;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    K_ASSERT((work->loadedFlags & 2) != 0, 0x14b);
    return work->miscRaster;
}

/* measured: opt_loop_invariants preserves the pair base/index split in the typed walk (nd 2 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0021A480
void* gcResGetSuitCardRaster(s32 majorId, s32 minorId)
{
    GcResWork* work;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x10; i++)
    {
        if (work->pairs[i].majorId == majorId && work->pairs[i].minorId == minorId)
        {
            break;
        }
    }
    K_ASSERT(i < 0x10, 0x15a);
    K_ASSERT((work->pairs[i].flags & 2) != 0, 0x15b);
    return work->pairs[i].raster;
}

#pragma pop
#pragma opt_loop_invariants reset
// FUN_0021A590
void* gcResGetPersonaCardRaster(u16 id)
{
    GcResWork* work;
    GcResPersona* persona;
    u32 target;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    i = 0;
    target = (u16)id;
    while (i < 0x10)
    {
        persona = &work->personas[i];
        if ((u16)persona->id == target)
        {
            break;
        }
        i++;
    }
    K_ASSERT(i < 0x10, 0x16a);
    K_ASSERT((work->personas[i].flags & 2) != 0, 0x16c);
    return work->personas[i].raster;
}

// FUN_0021A670
void gcResReleaseSuitCardTexture(s32 suit, s32 rank)
{
    GcResPair* pair;

    K_ASSERT(sGcRes != NULL, 0x7c);
    pair = (GcResPair*)gcResFindSuitCardSlot(suit, rank);
    K_ASSERT(pair->refs != 0, 0x177);
    pair->refs--;
    if (pair->refs == 0)
    {
        K_ASSERT((pair->flags & 2) != 0, 0x180);
        func_004cde90(pair->raster);
        pair->flags &= ~2u;
        pair->flags &= ~1u;
    }
}

// FUN_0021A760
void gcResReleasePersonaCardTexture(s16 personaId)
{
    GcResPersona* persona;

    K_ASSERT(sGcRes != NULL, 0x7c);
    persona = (GcResPersona*)gcResFindPersonaCardSlot(personaId);
    K_ASSERT(persona->refs != 0, 0x18e);
    persona->refs--;
    if (persona->refs == 0)
    {
        K_ASSERT((persona->flags & 2) != 0, 0x197);
        func_004cde90(persona->raster);
        persona->flags &= ~2u;
        persona->flags &= ~1u;
    }
}

// FUN_0021A840
void gcResRequestMiscCardTexture(void)
{
    GcResWork* work;
    GcResRequest* request;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    if ((work->flags & 4) != 0) {
        K_ASSERT(work->pendingCount != 0, 0x1ca);
        work->pendingCount++;
    } else {
        work->flags |= 4;
        request = (GcResRequest*)gcResFindFreeRequestSlot();
        request->type = 2;
        request->slot = 1;
        request->cdvd = H_Cdvd_Request("card/misc/w_c00.tmx", HCDVD_FILENORMAL);
        request->state = 1;
        request->flags |= GC_REQUEST_PENDING;
    }
}

/* Requests the texture file of a suit card (suit, rank): adds a reference when it is already requested, otherwise
 * takes a free pair slot and a free request slot and starts H_Cdvd_Request for the file name built with sprintf. */
// FUN_0021A920
void gcResRequestSuitCardTexture(s32 majorId, s32 minorId)
{
    s32 index;
    GcResWork* work;
    GcResPair* record;
    GcResRequest* request;
    char prefix[16];
    char path[256];
    char suffix;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    if (gcResIsSuitCardRequested(majorId, minorId) != false) {
        gcResAddSuitCardRef(majorId, minorId);
        return;
    }

    index = gcResFindFreeSuitSlot();
    record = &work->pairs[index];
    record->majorId = majorId;
    record->minorId = minorId;
    record->raster = NULL;
    record->refs = 1;
    record->flags |= 1;

    request = (GcResRequest*)gcResFindFreeRequestSlot();
    request->type = 0;
    request->slot = index;
    switch (majorId) {
    case SFL_SUIT_SWORD:
        strcpy(prefix, "sord");
        break;
    case SFL_SUIT_COIN:
        strcpy(prefix, "coin");
        break;
    case SFL_SUIT_WAND:
        strcpy(prefix, "wand");
        break;
    case SFL_SUIT_CUP:
        strcpy(prefix, "cup");
        break;
    default:
        break;
    }
    if (record->minorId < GC_SUIT_RANK_SUFFIX_P) {
        sprintf(path, "card/sarcana/%s_c%02d.tmx", prefix, record->minorId);
    } else {
        switch (record->minorId) {
        case GC_SUIT_RANK_SUFFIX_P:
            suffix = 'p';
            break;
        case GC_SUIT_RANK_SUFFIX_N:
            suffix = 'n';
            break;
        case GC_SUIT_RANK_SUFFIX_Q:
            suffix = 'q';
            break;
        case GC_SUIT_RANK_SUFFIX_K:
            suffix = 'k';
            break;
        default:
            break;
        }
        sprintf(path, "card/sarcana/%s_c0%c.tmx", prefix, suffix);
    }
    request->cdvd = H_Cdvd_Request(path, HCDVD_FILENORMAL);
    request->state = 1;
    request->flags |= GC_REQUEST_PENDING;
}

/* Requests the texture file of a persona card: adds a reference when already requested, otherwise takes a free
 * persona slot and request slot and starts H_Cdvd_Request. */
// FUN_0021ab80
void gcResRequestPersonaCardTexture(s16 id)
{
    GcResWork* work;
    GcResPersona* persona;
    GcResRequest* request;
    char path[256];
    s32 index;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    if (gcResIsPersonaCardRequested(id) != false)
    {
        gcResAddPersonaCardRef(id);
        return;
    }
    index = gcResFindFreePersonaSlot();
    persona = &work->personas[index];
    persona->flags |= 1;
    persona->id = id;
    persona->raster = NULL;
    persona->refs = 1;

    request = (GcResRequest*)gcResFindFreeRequestSlot();
    request->type = 1;
    request->slot = index;
    sprintf(path, "card/persona/i_prc%03x.tmx", (u32)((u16)id));
    request->cdvd = H_Cdvd_Request(path, HCDVD_FILENORMAL);
    request->state = 1;
    request->flags |= GC_REQUEST_PENDING;
}

// FUN_0021AC90
s32 gcResIsSuitCardRequested(s32 majorId, s32 minorId)
{
    GcResWork* work;
    GcResPair* pair;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x10; i++)
    {
        pair = &work->pairs[i];
        if (((~pair->flags) & 1) == 0 &&
            work->pairs[i].minorId == minorId &&
            work->pairs[i].majorId == majorId)
        {
            break;
        }
    }
    return i < 0x10;
}

// FUN_0021AD40
void* gcResFindSuitCardSlot(s32 majorId, s32 minorId)
{
    GcResWork* work;
    GcResPair* pair;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x10; i++)
    {
        pair = &work->pairs[i];
        if (((~pair->flags) & 1) == 0 &&
            work->pairs[i].minorId == minorId &&
            work->pairs[i].majorId == majorId)
        {
            break;
        }
    }
    K_ASSERT(i < 0x10, 0x262);
    return &work->pairs[i];
}

// Provisional name: ran in a few runs but not matched to a deal with two cards of the same suit and rank
// FUN_0021AE30
void gcResAddSuitCardRef(s32 majorId, s32 minorId)
{
    GcResWork* work;
    GcResPair* pair;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x10; i++)
    {
        pair = &work->pairs[i];
        if (((~pair->flags) & 1) == 0 &&
            work->pairs[i].minorId == minorId &&
            work->pairs[i].majorId == majorId)
        {
            break;
        }
    }
    K_ASSERT(i < 0x10, 0x262);
    pair = &work->pairs[i];
    pair->refs++;
}

// FUN_0021AF30
s32 gcResFindFreeSuitSlot(void)
{
    GcResWork* work;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x10; i++)
    {
        if (((~((GcResPair*)&work->pairs[i])->flags) & 1) != 0)
        {
            break;
        }
    }
    K_ASSERT(i < 0x10, 0x27a);
    return i;
}

// FUN_0021AFE0
u32 gcResIsPersonaCardRequested(s16 id)
{
    GcResWork* work;
    GcResPersona* persona;
    u32 target;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    i = 0;
    target = (u16)id;
    while (i < 0x10)
    {
        persona = &work->personas[i];
        if (((~persona->flags) & 1) == 0 && (u16)work->personas[i].id == target)
        {
            break;
        }
        i++;
    }
    return i < 0x10;
}

// FUN_0021B080
void* gcResFindPersonaCardSlot(s16 id)
{
    GcResWork* work;
    GcResPersona* persona;
    u32 target;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    i = 0;
    target = (u16)id;
    while (i < 0x10)
    {
        persona = &work->personas[i];
        if (((~persona->flags) & 1) == 0 && (u16)work->personas[i].id == target)
        {
            break;
        }
        i++;
    }
    K_ASSERT(i < 0x10, 0x29f);
    return &work->personas[i];
}

// FUN_0021B150
s32 gcResFindFreePersonaSlot(void)
{
    GcResWork* work;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x10; i++)
    {
        if (((~((GcResPersona*)&work->personas[i])->flags) & 1) != 0)
        {
            break;
        }
    }
    K_ASSERT(i < 0x10, 0x2af);
    return i;
}

// Provisional name: ran in 1 run, not matched to two identical Persona cards
// FUN_0021B1F0
void gcResAddPersonaCardRef(s16 id)
{
    GcResWork* work;
    GcResPersona* persona;
    u32 target;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    i = 0;
    target = (u16)id;
    while (i < 0x10)
    {
        persona = &work->personas[i];
        if (((~persona->flags) & 1) == 0 && (u16)work->personas[i].id == target)
        {
            break;
        }
        i++;
    }
    K_ASSERT(i < 0x10, 0x29f);
    ((GcResPersona*)&work->personas[i])->refs++;
}

// FUN_0021B2D0
void* gcResFindFreeRequestSlot(void)
{
    GcResWork* work;
    s32 i;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    for (i = 0; i < 0x20; i++)
    {
        /* Retail forms the request address base first (E.5). */
        GcResRequest* request = &work->requests[i];
        if (((~request->flags) & 1) != 0)
        {
            break;
        }
    }
    K_ASSERT(i < 0x20, 0x2d0);
        {
        GcResRequest* request = &work->requests[i];
        return request;
    }
}

// FUN_0021B3A0
void* gcResGetCardResourceRaster(s32 index)
{
    GcResWork* work;


    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    K_ASSERT((work->loadedFlags & 4) != 0, 0x2eb);
    return work->cardResources[index];
}

// FUN_0021B420
void* gcResGetMiscResourceRaster(s32 index)
{
    GcResWork* work;


    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    K_ASSERT((work->loadedFlags & 8) != 0, 0x2f3);
    return work->miscResources[index];
}

/* Builds the card textures from a loaded TMX pack (10 entries: 7 card resources, the card raster, 2 misc rasters). */
// FUN_0021B4A0
void gcResLoadResourcePack(void* resourceData)
{
    u8* resource = resourceData;
    GcResWork* work;
    GcResTmxResource* tmx;
    GcResTmxOffset* entry;
    s32 i;
    s32 j;

    K_ASSERT(sGcRes != NULL, 0x7c);
    work = (GcResWork*)sGcRes;
    K_ASSERT((~work->loadedFlags & 4) != 0, 0x317);
    K_ASSERT((~work->loadedFlags & 8) != 0, 0x318);
    K_ASSERT((~work->loadedFlags & 1) != 0, 0x319);
    tmx = (GcResTmxResource*)resource;
    K_ASSERT(tmx->entryCount == 10, 0x31a);

    for (i = 0; i < 7; i++)
    {
        void** card = &work->cardResources[i];

        *card = bpTexCreateTmxRaster(resource + tmx->offsets[i].offset);
    }
    entry = tmx->offsets;
    work->cardRaster = bpTexCreateTmxRaster(resource + tmx->offsets[7].offset);
    for (j = 0; j < 2; j++)
    {
        void** misc = &work->miscResources[j];

        /* Form the record address as a value: retail adds the table base first. */
        GcResTmxOffset* miscEntry = entry + 8 + j;

        *misc = bpTexCreateTmxRaster(resource + miscEntry->offset);
    }
    work->loadedFlags |= GC_RES_LOADED_CARD_RASTER;
    work->loadedFlags |= GC_RES_LOADED_CARD_RESOURCES;
    work->loadedFlags |= GC_RES_LOADED_MISC_RESOURCES;
}
#pragma opt_loop_invariants reset







