#include "rw/rwcore.h"
#include "Battle/btlPacket.h"
#include "include_asm.h"
#include "Battle/battle.h"




#include "Battle/btlUnit.h"
#include "Battle/btlAction.h"
#include "Battle/btlBoss.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datPersona.h"
#include "Scene/mt_scene.h"
#include "Graphics/Model/mdlFile.h"
#include "h_cdvd.h"
#include "Kernel/Kwln/kwln.h"
#include "Battle/btlActorRecord.h"
#include "libc.h"


/* Recovered battle-misc support prelude */
extern void btlMainUpdateUnitLight(BtlUnit* unit);





typedef struct BtlUnitPacketBackstep
{
    RwV3d origin;          // 0x00
    RwV3d displacement;    // 0x0c
    BtlUnit* unit;         // 0x18
    u16 stepTimeDivisor;   // 0x1c
    u16 counter;           // 0x1e
    f32 phase;             // 0x20
} BtlUnitPacketBackstep;

u32 mdlAnimHasEntry(Model* mdl, u16 slotIdx, s16 id);
s16 btlUnitGetCurrentAnimId(BtlUnit* unit);
u32 btlUnitMatchesIdleAnimId(BtlUnit* unit);

// 12 bytes
typedef struct BtlUnitPacketResNullifiedAnim
{
    BtlUnit* unit; // 0x00
    f32 amplitude;     // 0x04
    u32 counter;   // 0x08
} BtlUnitPacketResNullifiedAnim;


// 24 bytes
typedef struct BtlUnitPacketArcMove
{
    RwV3d pos;     // 0x00
    BtlUnit* unit; // 0x0c
    u16 duration;    // 0x10
    u16 counter;    // 0x12
    f32 phase;     // 0x14
} BtlUnitPacketArcMove;


// 16 bytes
typedef struct BtlUnitPacketEnmDodgeAnim
{
    BtlUnit* unit; // 0x00
    s32 counter;     // 0x04
    f32 phase;     // 0x08
    f32 step;      // 0x0c
} BtlUnitPacketEnmDodgeAnim;


// 4 bytes
typedef struct BtlUnitPacketWaitIdleAnim
{
    BtlUnit* unit; // 0x00
} BtlUnitPacketWaitIdleAnim;


// 8 bytes
typedef struct BtlUnitPacketSetAnimFrame
{
    BtlUnit* unit; // 0x00
    s16 frame;     // 0x04
    u8 unkData[0x02];
} BtlUnitPacketSetAnimFrame;


// 16 bytes
typedef struct BtlUnitPacketAnimBlend
{
    BtlUnit* unit; // 0x00
    u16 blendFrameCount; // 0x04. Blend frame count handed to btlUnitAnimate (same slot as BtlUnitSpeedWork.blendFrameCount)
    f32 speed;     // 0x08. Playback speed handed to btlUnitAnimate
    u16 mode;      // 0x0c. Animation mode handed to btlUnitAnimate (BtlUnit.animMode)
} BtlUnitPacketAnimBlend;


// 16 bytes
typedef struct BtlUnitPacketModel
{
    BtlUnit* unit; // 0x00
    u16 type;      // 0x04. See enum 'ModelType'
    u16 id;        // 0x06
    u16 flags;     // 0x08
    u8 unkData[0x02];
    HCdvd* cdvd;   // 0x0c
} BtlUnitPacketModel;


// 4 bytes
typedef struct BtlUnitPacketResRelease
{
    BtlUnit* unit; // 0x00
} BtlUnitPacketResRelease;


// 20 bytes
typedef struct BtlUnitPacketColorFade
{
    BtlUnit* unit; // 0x00
    u32 startCol;  // 0x04
    u32 targetCol; // 0x08
    s16 alphaDuration; // 0x0c
    s16 rgbDuration;   // 0x0e
    u8 mode;       // 0x10
    u8 flags;      // 0x11
    s16 counter;   // 0x12
} BtlUnitPacketColorFade;


// 4 bytes
typedef struct BtlUnitPacketUnitPtr
{
    BtlUnit* unit; // 0x00
} BtlUnitPacketUnitPtr;













/* Find the first packet, searching every list in type order, whose masked uid equals `uid` and that has BTLPACKET_FLAG_WAIT_TARGET
 * set. The flag marks a packet that can be waited on, not its state: btlPacketCreate sets it (also for unconditional waits) and
 * btlAction clears it on the packets it has selected. */
// FUN_0027E310
BtlPacket* btlPacketFindWaitTargetByUid(u64 uid, u64 mask)
{
    BtlPacket* packet;
    Battle* btl;
    BtlPacketList* list;
    u32 i;

    i = 0;
    btl = gBtl;
    while (i < BTLPACKET_TYPE_MAX)
    {
        list = &btl->packetLists[i];
        packet = list->head;
        while (packet != NULL)
        {
            if (uid == (packet->uid & mask) &&
                (packet->flags & BTLPACKET_FLAG_WAIT_TARGET))
            {
                return packet;
            }
            packet = packet->next;
        }
        i++;
    }

    return NULL;
}

/* W389 measured: opt_loop_invariants on nd964->936, object 1260/1328 -> 1244/1328. */

/* W389 measured: opt_propagation off (replacing prior loop-invariants scope) nd871->862, object 1176/1232 -> 1168/1232. */



/* W389 measured: opt_dead_assignments off nd246->245, object 528/528 -> 528/528. */



/* Search queues in type order from each head. Return the first packet with BTLPACKET_FLAG_WAIT_TARGET set and
 * (packet->actionUID & mask) equal to actionUID, or NULL. */
// FUN_0027e390
BtlPacket* btlPacketFindFirstWaitTargetByActionUID(u64 actionUID, u64 mask)
{
    u32 i;
    Battle* btl;
    BtlPacketList* currList;
    BtlPacket* curr;

    i = 0;
    btl = gBtl;
    for (; i < BTLPACKET_TYPE_MAX; i++)
    {
        currList = &btl->packetLists[i];
        curr = currList->head;

        while (curr != NULL)
        {
            if (actionUID == (curr->actionUID & mask) &&
                curr->flags & (1 << 5))
            {
                return curr;
            }

            curr = curr->next;
        }
    }

    return NULL;
}

/* Return the total number of packets still linked across all four battle queues, regardless of state or flags. */
// FUN_0027e410
u32 btlPacketCount()
{
    u32 total;
    u32 i;
    Battle* btl;
    BtlPacketList* currList;
    BtlPacket* curr;
    
    total = 0;
    i = 0;
    btl = gBtl;
    for (; i < BTLPACKET_TYPE_MAX; i++)
    {
        currList = &btl->packetLists[i];
        curr = currList->head;

        while (curr != NULL)
        {
            total++;

            curr = curr->next;
        }
    }

    return total;
}

/* Count packets across all queues whose full stored ID equals the low 16 bits of id. Packet state and wait-target
 * flags do not affect the count. */
// FUN_0027e470
u32 btlPacketCountById(u32 id)
{
    BtlPacketList* currList;
    BtlPacket* curr;
    u32 total;
    u32 i;
    Battle* btl;

    total = 0;
    i = 0;
    btl = gBtl;
    id = (u16)id;
    for (; i < BTLPACKET_TYPE_MAX; i++)
    {
        currList = &btl->packetLists[i];
        curr = currList->head;

        while (curr != NULL)
        {
            if (curr->id == id)
            {
                total++;
            }

            curr = curr->next;
        }
    }

    return total;
}

/* Request cancellation at exit: sets BTLPACKET_FLAG_DESTROY_REQUESTED on each BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE packet. The scan
 * follows prev from each queue head (normally NULL after the head), so in practice only a flagged head is cancelled; btlPacketUpdate
 * tears a flagged packet down on its next update, and normal completion tears down independently. */
// FUN_0027e4d0
void btlPacketRequestExitCancellationAtHeads()
{
    BtlPacketList* currList;
    BtlPacket* curr;
    u32 i;
    u32 flags;

    i = 0;
    for (; i < BTLPACKET_TYPE_MAX; i++)
    {
        currList = &gBtl->packetLists[i];
        curr = currList->head;

        while (curr != NULL)
        {
            flags = curr->flags;
            if (flags & (1 << 0))
            {
                curr->flags = flags | (1 << 2);
            }

            curr = curr->prev;
        }
    }
}
/* Removing this loses FUN_0027e530 (MATCH nd0 -> MISMATCH nd860) - measured W161. */
#pragma opt_loop_invariants on
static inline BtlPacket* btlPacketFindWaitTarget(u64 value, u32 useActionUid)
{
    BtlPacket* packet;
    u32 i;
    u64 uid;

    for (i = 0; i < BTLPACKET_TYPE_MAX; i++)
    {
        for (packet = gBtl->packetLists[i].head; packet != NULL; packet = packet->next)
        {
            uid = useActionUid ? packet->actionUID : packet->uid;
            if (value == (uid & 0x3fffffffffffffffULL) &&
                (packet->flags & BTLPACKET_FLAG_WAIT_TARGET))
            {
                return packet;
            }
        }
    }
    return NULL;
}

static inline BtlPacket* btlPacketFindWaitTargetById(u16 id)
{
    BtlPacket* packet;
    u32 i;

    for (i = 0; i < BTLPACKET_TYPE_MAX; i++)
    {
        for (packet = gBtl->packetLists[i].head; packet != NULL; packet = packet->next)
        {
            if ((u16)packet->id == id &&
                (packet->flags & BTLPACKET_FLAG_WAIT_TARGET))
            {
                return packet;
            }
        }
    }
    return NULL;
}

/* Nonzero passes a wait. Frame waits test frameCount >= (s32)value. Searches take the first
 * BTLPACKET_FLAG_WAIT_TARGET match, masking stored UIDs to 62 bits. Updating and callback waits pass if absent.
 * Otherwise the former requires BTLPACKET_STATE_UPDATE; the latter returns conditionFunc(workData) or 0 without a
 * callback. */
// FUN_0027e530
u32 btlPacketCheckWaitCondition(BtlPacketWaitCondition* condition, s32 frameCount)
{
    BtlPacket* packet;
    u32 result;

    result = 0;
    switch (condition->type)
    {
    case BTLPACKET_WAIT_ALWAYS:
        result = 1;
        break;

    case BTLPACKET_WAIT_FRAME_REACHED:
    {
        s32 value;

        value = (s32)condition->value;
        if (value > frameCount)
        {
            break;
        }
        result = 1;
        break;
    }

    case BTLPACKET_WAIT_PACKET_UID_EXISTS:
        packet = btlPacketFindWaitTarget(condition->value, 0);
        if (packet == NULL)
        {
            break;
        }
        result = 1;
        break;

    case BTLPACKET_WAIT_PACKET_UID_ABSENT:
        packet = btlPacketFindWaitTarget(condition->value, 0);
        if (packet != NULL)
        {
            break;
        }
        result = 1;
        break;

    case BTLPACKET_WAIT_PACKET_UID_UPDATING_OR_ABSENT:
        result = 1;
        packet = btlPacketFindWaitTarget(condition->value, 0);
        if (packet == NULL)
        {
            break;
        }
        if (packet->state == BTLPACKET_STATE_UPDATE)
        {
            break;
        }
        result = 0;
        break;

    case BTLPACKET_WAIT_ACTION_UID_EXISTS:
        packet = btlPacketFindWaitTarget(condition->value, 1);
        if (packet == NULL)
        {
            break;
        }
        result = 1;
        break;

    case BTLPACKET_WAIT_ACTION_UID_ABSENT:
        packet = btlPacketFindWaitTarget(condition->value, 1);
        if (packet != NULL)
        {
            break;
        }
        result = 1;
        break;

    case BTLPACKET_WAIT_ACTION_UID_UPDATING_OR_ABSENT:
        result = 1;
        packet = btlPacketFindWaitTarget(condition->value, 1);
        if (packet == NULL)
        {
            break;
        }
        if (packet->state == BTLPACKET_STATE_UPDATE)
        {
            break;
        }
        result = 0;
        break;

    case BTLPACKET_WAIT_ID_EXISTS:
        packet = btlPacketFindWaitTargetById(condition->packetId);
        if (packet == NULL)
        {
            break;
        }
        result = 1;
        break;

    case BTLPACKET_WAIT_ID_ABSENT:
        packet = btlPacketFindWaitTargetById(condition->packetId);
        if (packet != NULL)
        {
            break;
        }
        result = 1;
        break;

    case BTLPACKET_WAIT_PACKET_UID_CALLBACK_OR_ABSENT:
    {
        BtlPacketConditionFunc callback;

        result = 1;
        packet = btlPacketFindWaitTarget(condition->value, 0);
        if (packet == NULL)
        {
            break;
        }
        callback = packet->conditionFunc;
        if (callback != NULL)
        {
            result = callback(packet->workData);
            break;
        }
        result = 0;
        break;
    }

    case BTLPACKET_WAIT_ACTION_UID_CALLBACK_OR_ABSENT:
    {
        BtlPacketConditionFunc callback;

        result = 1;
        packet = btlPacketFindWaitTarget(condition->value, 1);
        if (packet == NULL)
        {
            break;
        }
        callback = packet->conditionFunc;
        if (callback != NULL)
        {
            result = callback(packet->workData);
            break;
        }
        result = 0;
        break;
    }
    }
    return result;
}
#pragma opt_loop_invariants off
/* Removing this loses btlPacketCreate (MATCH nd0 -> MISMATCH nd18) - measured W161. */
#pragma opt_loop_invariants on
/* Supply a nonnegative work size in bytes; allocation must succeed. Return an unregistered packet with the given
 * ID. workData points to zeroed trailing storage or is NULL for size zero. All four waits initially pass; flags
 * start at 0x31 (auto-destroy, bit 4 and wait targeting). */
// FUN_0027ec10
BtlPacket* btlPacketCreate(u32 id, s32 workDataSize)
{
    BtlPacket* packet;
    u16 i;
    s32 size;

    size = workDataSize + sizeof(BtlPacket);
    packet = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memset(packet, 0, size);

    packet->id = id;
    for (i = 0; i < 2; i++)
    {
        ((BtlPacketWaitCondition*)packet)[i].type = BTLPACKET_WAIT_ALWAYS;
    }
    for (i = 0; i < 2; i++)
    {
        ((BtlPacket*)((BtlPacketWaitCondition*)packet + i))->postUpdateWaits[0].type = BTLPACKET_WAIT_ALWAYS;
    }
    if (workDataSize > 0)
    {
        packet->workData = &packet[1];
    }

    packet->flags |= BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE |
                      BTLPACKET_FLAG_10 |
                      BTLPACKET_FLAG_WAIT_TARGET;

    return packet;
}
#pragma opt_loop_invariants off

/* Assign and return a fresh UID, reset timing and start at the pre-update waits. Mark the packet registered and
 * run its optional initializer on workData before appending it to the selected queue. */
// FUN_0027ed20
u64 btlPacketRegister(BtlPacket* packet, u8 type)
{
    packet->uid = btlGetUID();
    packet->frameCount = 0;
    packet->elapsed = 0;
    packet->state = BTLPACKET_STATE_PRE_UPDATE_CONDITIONS;
    packet->type = type;
    packet->flags = packet->flags | BTLPACKET_FLAG_REGISTERED;

    if (packet->initFunc != NULL)
    {
        packet->initFunc(packet->workData);
    }

    packet->next = NULL;
    if (gBtl->packetLists[type].tail != NULL)
    {
        gBtl->packetLists[type].tail->next = packet;
        packet->prev = gBtl->packetLists[type].tail;
    }
    else
    {
        gBtl->packetLists[type].head = packet;
        packet->prev = NULL;
    }
    gBtl->packetLists[type].tail = packet;

    return packet->uid;
}
// FUN_0027edf0
void btlPacketInitNoop(void)
{
}


/* Wait-condition checks and teardown shared by the packet state machine (inlined twice in btlPacketUpdate). */
static inline u32 btlPacketWaitsMet(BtlPacketWaitCondition* waits, s32 frameCount)
{
    u16 i;

    for (i = 0; i < 2; i++)
    {
        if (btlPacketCheckWaitCondition(&waits[i], frameCount) == 0)
        {
            return 0;
        }
    }
    return 1;
}

/* Call the optional destroy hook on workData, unlink a registered packet from its type queue, repair the head and
 * tail as needed, then free the packet and its inline work storage. */
static inline void btlPacketTeardown(BtlPacket* packet)
{
    if (packet->destroyFunc != NULL)
    {
        packet->destroyFunc(packet->workData);
    }
    if (packet->flags & BTLPACKET_FLAG_REGISTERED)
    {
        u8 type;

        type = packet->type;
        if (packet->prev != NULL)
        {
            packet->prev->next = packet->next;
        }
        else
        {
            gBtl->packetLists[type].head = packet->next;
        }
        if (packet->next != NULL)
        {
            packet->next->prev = packet->prev;
        }
        else
        {
            gBtl->packetLists[type].tail = packet->prev;
        }
    }
    RwFree(packet);
}

// FUN_0027EE00
void btlPacketUpdate(BtlPacket* packet)
{
    s32 frameCount;
    u8 flags;

    if (packet->updateBlocked != 0)
    {
        return;
    }
    flags = packet->flags;
    if ((flags & BTLPACKET_FLAG_REGISTERED) == 0)
    {
        return;
    }
    if ((flags & BTLPACKET_FLAG_DESTROY_REQUESTED) != 0)
    {
        btlPacketTeardown(packet);
        return;
    }
    frameCount = packet->frameCount;
    packet->frameCount = frameCount + 1;
    switch (packet->state)
    {
    case BTLPACKET_STATE_PRE_UPDATE_CONDITIONS:
        if (btlPacketWaitsMet((BtlPacketWaitCondition*)packet, frameCount) == 0)
        {
            return;
        }
        packet->state = BTLPACKET_STATE_PRE_UPDATE_DELAY;
        /* fall through */
    case BTLPACKET_STATE_PRE_UPDATE_DELAY:
        if (packet->preUpdateDelay <= 0)
        {
            packet->state = BTLPACKET_STATE_UPDATE;
        }
        else
        {
            packet->preUpdateDelay--;
            return;
        }
        /* fall through */
    case BTLPACKET_STATE_UPDATE:
        if (packet->updateFunc(packet->workData) != 0)
        {
            packet->state = BTLPACKET_STATE_POST_UPDATE_CONDITIONS;
        }
        else
        {
            packet->elapsed++;
            return;
        }
        /* fall through */
    case BTLPACKET_STATE_POST_UPDATE_CONDITIONS:
        if (btlPacketWaitsMet(packet->postUpdateWaits, frameCount) == 0)
        {
            return;
        }
        packet->state = BTLPACKET_STATE_POST_UPDATE_DELAY;
        /* fall through */
    case BTLPACKET_STATE_POST_UPDATE_DELAY:
        if (packet->postUpdateDelay <= 0)
        {
            btlPacketTeardown(packet);
        }
        else
        {
            packet->postUpdateDelay--;
        }
        break;
    }
}

// FUN_0027f160
void btlPacketUpdateList(u8 type)
{
    BtlPacket* curr;
    BtlPacket* next;

    curr = gBtl->packetLists[type].head;
    while (curr != NULL)
    {
        next = curr->next;

        btlPacketUpdate(curr);

        curr = next;
    }
}

/* measured: default nd 26 -> nd 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0027f1c0
void btlPacketDestroyQueueHeads()
{
    // relink; indexing packetLists directly lets MWCC hoist both (8 edits, 71/71).
    BtlPacket* packet;
    BtlPacket* link;
    BtlPacket* prev;
    u32 i;
    u8 type;

    for (i = 0; i < BTLPACKET_TYPE_MAX; i++)
    {
        packet = gBtl->packetLists[i].head;
        while (packet != NULL)
        {
            prev = packet->prev;

            if (packet->destroyFunc != NULL)
            {
                packet->destroyFunc(packet->workData);
            }
            if (packet->flags & BTLPACKET_FLAG_REGISTERED)
            {
                type = packet->type;
                if (packet->prev != NULL)
                {
                    packet->prev->next = packet->next;
                }
                else
                {
                    gBtl->packetLists[type].head = packet->next;
                }

                if (packet->next != NULL)
                {
                    packet->next->prev = packet->prev;
                }
                else
                {
                    gBtl->packetLists[type].tail = packet->prev;
                }
            }
            RwFree(packet);

            packet = prev;
        }
    }
}
#pragma pop
// FUN_0027f2e0
u32 btlPacketUpdatePostUpdatePacket()
{
    return 1;
}
/* Removing this loses FUN_0027f2f0 (MATCH nd0 -> MISMATCH nd18) - measured W161. */
#pragma opt_loop_invariants on
/* Return an unregistered 0xff00 timing packet with no work data. Its update succeeds immediately, so callers
 * control its lifetime with waits and delays and can use its UID to sequence other packets. */
// FUN_0027f2f0
BtlPacket* btlPacketCreatePostUpdatePacket(void)
{
    BtlPacket* packet;
    u16 i;
    u16 j;

    packet = RwMalloc(sizeof(BtlPacket), rwMEMHINTDUR_GLOBAL);
    memset(packet, 0, sizeof(BtlPacket));
    packet->id = 0xff00;
    for (i = 0; i < 2; i++)
    {
        ((BtlPacketWaitCondition*)packet)[i].type = BTLPACKET_WAIT_ALWAYS;
    }
    {
        BtlPacketWaitCondition* wait;

        wait = packet->postUpdateWaits;
        for (j = 0; j < 2; j++)
        {
            wait[j].type = BTLPACKET_WAIT_ALWAYS;
        }
    }
    packet->flags |= BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE |
                      BTLPACKET_FLAG_10 |
                      BTLPACKET_FLAG_WAIT_TARGET;
    packet->updateFunc = btlPacketUpdatePostUpdatePacket;
    return packet;
}
#pragma opt_loop_invariants off

typedef struct BtlPacketCallbackWork
{
    BtlPacketUpdateFunc callback;
    void* data;
} BtlPacketCallbackWork;

// FUN_0027f3e0
static u32 btlPacketInvokeCallback(void* work)
{
    BtlPacketCallbackWork* callbackWork;

    callbackWork = (BtlPacketCallbackWork*)work;
    return callbackWork->callback(callbackWork->data);
}

/* Removing this loses FUN_0027f410 (MATCH nd0 -> MISMATCH nd18) - measured W161. */
#pragma opt_loop_invariants on
/* Return an unregistered 0xff01 packet that stores the callback and data pointer without copying the pointed-to
 * data. Updates call callback(data) until it returns nonzero. */
// FUN_0027f410
BtlPacket* btlPacketCreateCallbackPacket(BtlPacketUpdateFunc callback, void* data)
{
    BtlPacket* packet;
    BtlPacketCallbackWork* callbackWork;
    u16 i;
    u16 j;
    u8 waitType;
    s32 size;

    size = sizeof(BtlPacket) + sizeof(BtlPacketCallbackWork);
    packet = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memset(packet, 0, size);
    packet->id = 0xff01;
    waitType = BTLPACKET_WAIT_ALWAYS;
    for (i = 0; i < 2; i++)
    {
        ((BtlPacketWaitCondition*)packet)[i].type = waitType;
    }
    {
        BtlPacketWaitCondition* wait;

        wait = packet->postUpdateWaits;
        for (j = 0; j < 2; j++)
        {
            wait[j].type = waitType;
        }
    }
    packet->workData = &packet[1];
    packet->flags |= BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE |
                      BTLPACKET_FLAG_10 |
                      BTLPACKET_FLAG_WAIT_TARGET;
    packet->updateFunc = btlPacketInvokeCallback;
    callbackWork = (BtlPacketCallbackWork*)packet->workData;
    callbackWork->callback = callback;
    callbackWork->data = data;
    return packet;
}
#pragma opt_loop_invariants off


/* Set unit scale to 1, position and offset to zero and rotation to identity. Set color slots 0, 1, 3 and 4 to
 * opaque white, clear the fade timer and reset the effect light to the origin with color (0, 0, 0, 0.5). */
// FUN_0027F530
void btlPacketResetUnit(BtlUnit* unit)
{
    unit->scale = 1.0f;
    unit->pos = gZeroVector3;
    unit->posOffset = gZeroVector3;

    unit->rot.real = 1.0f;
    unit->rot.imag.x = 0.0f;
    unit->rot.imag.y = 0.0f;
    unit->rot.imag.z = 0.0f;

    unit->cols[0].r = 0xff;
    unit->cols[0].g = 0xff;
    unit->cols[0].b = 0xff;
    unit->cols[0].a = 0xff;
    unit->cols[1] = unit->cols[0];
    unit->cols[3] = unit->cols[0];
    unit->cols[4] = unit->cols[0];

    unit->fadeFrames = 0;
    unit->lightPos = gZeroVector3;
    unit->lightColorQuat.imag.x = 0.0f;
    unit->lightColorQuat.imag.y = 0.0f;
    unit->lightColorQuat.imag.z = 0.0f;
    unit->lightColorQuat.real = 0.5f;
}










/* Removing this loses btlUnitGetPersonaAlphaColor (MATCH nd0 -> MISMATCH nd18) - measured W161. */




































// 8 bytes
typedef struct BtlUnitPacketReturnToIdleAnim
{
    BtlUnit* unit; // 0x00
    s16 blendFrameCount;     // 0x04
    u8 unkData[0x02];
} BtlUnitPacketReturnToIdleAnim;














































































/* W389 measured: opt_propagation off nd742->707, object 988/992 -> 984/992. */


/* Data tables used by the retail animation and character helpers. */














typedef struct BtlUnitPacketResource
{
    BtlUnit* unit;
    u16 type;
    u16 id;
    u16 flags;
    u8 unkData[2];
    u32 state;
} BtlUnitPacketResource;





/* W389 measured: opt_propagation off nd2216->2197, object 3760/3776 -> 3672/3776. */
extern void mdlSetSpecialTransparency(Model* mdl);
extern void mdlClearSpecialTransparency(Model* mdl);
extern void mdlLookAtRequestSnap(Model* mdl);









/* Recovered battle-misc harvest: 0x00287EA0-0x00289650 */




typedef struct BtlUnitSortEntry
{
    u8 unused0000[0x128]; // the BtlUnit snapshot that the sort helper copies whole; only mdl is read afterwards
    Model* mdl;
} BtlUnitSortEntry;


/* W389 measured: opt_lifetimes on + opt_propagation off nd503->498, object 1136/1136 -> 1116/1136. */

// W295: NOT a floor - retail loads the lhu (persona id) before `move $a0,$s1`;
// a qualifier-cast temp for the id reproduces it.

/* Recovered battle-misc harvest: 0x00287B20-0x00287CF0 */
#pragma opt_loop_invariants reset
