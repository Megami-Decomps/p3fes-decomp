#include "Kernel/Kwln/kwlnTask.h"
#include "rw/std/stdlib.h"
#include "Kernel/Kwln/kwln.h"
#include "temporary.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Social/sfl_card.h"
#include "rw/rprandom.h"
#include "h_snd.h"
#include "Main/Social/gc_res.h"
#include "Main/Social/gc_model.h"
#include "Main/Social/sfl_cursor.h"
#include "Battle/btlTarget.h"
#include "Main/Social/sfl_ids.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "hsndIds.h"





/* Recovered battle-misc support prelude */
typedef struct {
    RtQuat transformed;
    u8 pad0[8];
    f32 origin[3];
    u8 pad1[4];
    f32 rotation[3];
    u8 pad2[4];
    f32 rect[4];
    f32 frame_offset;
    f32 frame_const;
    f32 scale[3];
} SflCardDrawFrame;
void sflCardDestroyNode(SflCardNode *node);
void FUN_00258140(void);
void sflCardShuffleCards(void);
void sflCardReleaseStreams(void);
extern void gcResReleasePersonaCardTexture(u16 personaId);
extern void func_0024f410(void *pose);
extern f32 pscModelPanelScale(void *value, f32 scale);
// Provisional name: 'origin' = the member name; the value looks like an up axis
extern u64 sSflCardDrawFrameOriginInit[];
extern f32 DAT_0068eab8[];

extern void func_00209f00(void* panel);
extern void func_0020a800(void* panel);
extern void func_0020ab30(void* panel);
extern void pscModelSetPersonaSpriteId(void* work, u16 value);
extern void pscModelSetSuitSpriteId(void* work, u32 a, u32 b);
extern void pscModelSetAxisScale(void* work, const f32* value);
extern void pscModelSetSpritePosition(void* work, const f32* value);
extern void pscModelSetPersonaSpriteLocked(void* work);
extern void pscModelSetPersonaSpriteRange(void* work);
extern void* func_0020e710(u32 index);
extern void gcPoseRegister(void* node);
extern void func_002503f0(void* pose, u32 index, void* value);
extern void FUN_004bdde0(f32 angle, RtQuat* quat, const f32* axis, u32 combineOp);


SflCardNode* sflCardFindFreeNode(void);
#include "Main/Battle/Panel/bp_tex.h"
#include "Graphics/Model/mdlEffect.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "Main/Battle/Cmd/gc_pose.h"
#define BCM_29_STATE(...) (*setStatePtr)(__VA_ARGS__)
#define BCM_29_QUAD(...) (*setQuadPtr)(__VA_ARGS__)
#define BCM_29_STATE2(...) (*setStatePtr2)(__VA_ARGS__)
#define BCM_2AE_STATE(...) (*pRender)(__VA_ARGS__)
#define BCM_2AE_QUAD(...) (*pQuad)(__VA_ARGS__)
typedef struct RtQuat RtQuat;
#define BP_TEX_GLOBAL gSflCard
extern void gcResRequestPersonaCardTexture(u16 value);
extern void gcPoseGetPosition(void* pose, RwV3d* output);
extern void func_0020cc80(void* panel, u8* color);
extern void pscModelSetSuitSpriteScale(void* panel, f32 value);
extern void mdlEffectFlushInLayer(void* effect, u32 layer);
extern f32 sinf(f32 value);
extern f32 cosf(f32 value);
extern f32 sqrtf(f32 value);
#define BCM_29_STATE(...) (*setStatePtr)(__VA_ARGS__)
#define BCM_29_QUAD(...) (*setQuadPtr)(__VA_ARGS__)
#define BCM_29_STATE2(...) (*setStatePtr2)(__VA_ARGS__)
#undef BCM_29_STATE
#undef BCM_29_STATE2
#undef BCM_29_QUAD
#define BCM_2AE_STATE(...) (*pRender)(__VA_ARGS__)
#define BCM_2AE_QUAD(...) (*pQuad)(__VA_ARGS__)
#undef BCM_2AE_STATE
#undef BCM_2AE_QUAD
#include "Main/Social/sfl_script.h"
#include "h_pad.h"
void sflScriptClearWork(void);
void sflScriptDispatchCommands(void);
void sflScriptAppendCommand(int opcode,const void* parameters);

static inline SflCardNode* sflCardNodeNext(SflCardNode* node)
{
    return node->next;
}
/* Removing this loses sflCardInit (MATCH nd0 -> MISMATCH nd16) - measured W161. */
#pragma push
#pragma opt_loop_invariants on
// FUN_002534D0
void sflCardInit(SflCardWork* work)
{
    s32 i;

    work->flags = 0;
    work->nodeCount = 0;
    work->rootCount = 0;
    work->head = NULL;
    work->tail = NULL;
    work->actionCount = 0;
    for (i = 0; i < 0x10; i++)
    {
        work->nodes[i].flags = 0;
        work->nodes[i].slotIndex = i;
    }
    work->fadeAlpha = 0x100;
    gSflCard = work;
}
#pragma pop

// FUN_00253560
void sflCardShutdown(void)
{
    SflCardWork *work;
    s32 i;
    SflCardNode *node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    for (i = 0; i < 0x10; i++) {
        node = &work->nodes[i];
        if ((~node->flags & 4) == 0) {
            sflCardDestroyNode(node);
        }
    }
    gSflCard = NULL;
}

// FUN_00253600
void sflCardDestroyNode(SflCardNode *node)
{
    if ((node->flags & SFL_NODE_POSE_INITIALIZED) != 0) {
        if ((node->flags & SFL_NODE_CURSED) != 0) {
            mdlEffectDestroy(node->effectHandle);
        }
        gcPoseUnregister(&node->posSum);
        gcPoseUnregister(&node->posTarget);
        gcPoseUnregister(&node->posRandom);
        gcPoseUnregister(&node->rotSum);
        gcPoseUnregister(&node->rotMotion);
        gcPoseUnregister(&node->rotRandom);
    }
    node->flags &= ~0x100;
}

/* Appends a Minor Arcana card node with its suit (0 Sword, 1 Coin, 2 Wand, 3 Cup: retail table sSflSuitNames at
 * 0x684610) and rank to the card list. */
// FUN_002536b0
SflCardNode* sflCardAddSuitNode(u32 suit, u32 rank)
{
    SflCardWork *work;
    SflCardWork *listWork;
    SflCardNode *node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    K_ASSERT(gSflCard != NULL, 0xbc);
    listWork = gSflCard;
    node = (SflCardNode *)sflCardFindFreeNode();
    if (listWork->head == NULL) {
        node->next = NULL;
        node->prev = NULL;
        listWork->head = node;
        listWork->tail = node;
    } else {
        node->next = NULL;
        node->prev = listWork->tail;
        listWork->tail->next = node;
        listWork->tail = node;
    }
    node->flags |= SFL_NODE_ALLOCATED;
    node->header.type = SFL_CARD_SUIT;
    node->header.data.blank.majorId = suit;
    node->header.data.blank.minorId = rank;
    node->index = work->nodeCount;
    work->nodeCount++;
    return node;
}

/* Appends a Persona card node (persona id) to the card list. */
// FUN_002537f0
SflCardNode* sflCardAddPersonaNode(u16 personaId)
{
    SflCardWork *work;
    SflCardWork *listWork;
    SflCardNode *node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    K_ASSERT(gSflCard != NULL, 0xbc);
    listWork = gSflCard;
    node = (SflCardNode *)sflCardFindFreeNode();
    if (listWork->head == NULL) {
        node->next = NULL;
        node->prev = NULL;
        listWork->head = node;
        listWork->tail = node;
    } else {
        node->next = NULL;
        node->prev = listWork->tail;
        listWork->tail->next = node;
        listWork->tail = node;
    }
    node->flags |= SFL_NODE_ALLOCATED;
    node->header.type = SFL_CARD_PERSONA;
    node->header.data.card.id = personaId;
    node->index = work->nodeCount;
    work->nodeCount++;
    return node;
}

/* Appends a blank (white) card node to the card list. */
// FUN_00253920
void sflCardAddBlankNode(void)
{
    SflCardWork* work;
    SflCardWork* listWork;
    SflCardNode* node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    K_ASSERT(gSflCard != NULL, 0xbc);
    listWork = gSflCard;
    node = sflCardFindFreeNode();
    if (listWork->head == NULL) {
        node->next = NULL;
        node->prev = NULL;
        listWork->head = node;
        listWork->tail = node;
    } else {
        node->next = NULL;
        node->prev = listWork->tail;
        listWork->tail->next = node;
        listWork->tail = node;
    }
    node->flags |= SFL_NODE_ALLOCATED;
    node->header.type = SFL_CARD_BLANK;
    node->index = work->nodeCount;
    work->nodeCount++;
}

#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Per-frame update of the Shuffle Time cards: cursor input, shuffle steps, deal / reveal / spin / exit animation
 * state machine and the node updates. */
// FUN_00253A40
void sflCardUpdate(void)
{
    /* sflCardBuildPosition takes the node count as a u32 (the work's own field type): with an s32 parameter the call converts the
     * argument and mwcc loads it ahead of the panel pointer, where retail loads it last. */
    SflCardWork* work;
    SflCardNode* node;
    s32 panelCount;
    RwV3d position;
    f32 step;
    f32 screen[2];
    SflResultPanel* panels[6];
    SflCardNode* nodes[6];
    RtQuat rotation;
    f32 fade;
    s32 total;
    s32 i;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    {
    RwV3d axis = {0.0f, 1.0f, 0.0f};

    if ((work->flags & SFL_CARD_FLAG_STREAMS_PENDING) && gcResHasPendingRequests() == 0)
    {
        work->flags &= ~0x200;
    }
    if ((~work->flags & 1) == 0)
    {
        work->frameCounter++;
        if ((work->flags & SFL_CARD_FLAG_WAIT_DIRECTION_RELEASE) && !(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT) &&
            !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_LEFT) && !(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT) &&
            !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_RIGHT))
        {
            work->flags &= ~0x20;
        }
        if ((work->flags & SFL_CARD_FLAG_SELECTING) && (~work->flags & 8) && (~work->flags & 0x20))
        {
            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT))
            {
                if ((s32)work->selectedIndex > 0)
                {
                    work->selectedIndex--;
                    sflCursorMoveTo(work->selectedIndex);
                    if (work->selectedIndex == 0)
                    {
                        work->flags |= SFL_CARD_FLAG_WAIT_DIRECTION_RELEASE;
                    }
                }
                else
                {
                    work->selectedIndex = work->nodeCount - 1;
                    sflCursorChangeSelection(work->selectedIndex);
                }
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
            }
            else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT))
            {
                if ((s32)work->selectedIndex < (s32)work->nodeCount - 1)
                {
                    work->selectedIndex++;
                    sflCursorMoveTo(work->selectedIndex);
                    if (work->selectedIndex == work->nodeCount - 1)
                    {
                        work->flags |= SFL_CARD_FLAG_WAIT_DIRECTION_RELEASE;
                    }
                }
                else
                {
                    work->selectedIndex = 0;
                    sflCursorChangeSelection(0);
                }
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
            }
        }
        else if (work->flags & SFL_CARD_FLAG_SHUFFLING)
        {
            switch (work->shuffleTimer)
            {
            case 0:
                work->shuffleStep++;
                for (i = 0; i < (s32)work->nodeCount; i++)
                {
                    node = sflCardFindNodeByIndex(i);
                    if (!(node->flags & SFL_NODE_SHUFFLE_OFFSET))
                    {
                        if ((s32)work->shuffleStep >= (s32)(work->shuffleOrder[i] * work->shuffleDelay))
                        {
                            printf("%d  i%d c%d\n", i, work->shuffleOrder[i], work->shuffleStep);
                            sflCardCollectLeafPos(node, panels, &panelCount);
                            sflCardBuildPosition(&position.x, i, panels[0], work->nodeCount);
                            position.y += 200.0f;
                            gcPoseStartEaseInTranslation(&node->posTarget, &position, work->shuffleDuration);
                            node->flags |= SFL_NODE_MOTION_PENDING;
                            node->flags |= SFL_NODE_SHUFFLE_OFFSET;
                            sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_LONG);
                        }
                    }
                }
                for (i = 0; i < (s32)work->nodeCount; i++)
                {
                    node = sflCardFindNodeByIndex(i);
                    if ((~node->flags & 0x40) || (node->flags & SFL_NODE_MOTION_PENDING))
                    {
                        break;
                    }
                }
                if (i == (s32)work->nodeCount)
                {
                    for (i = 0; i < (s32)work->nodeCount; i++)
                    {
                        nodes[i] = sflCardFindNodeByIndex(i);
                    }
                    for (i = 0; i < (s32)work->nodeCount; i++)
                    {
                        nodes[i]->index = work->shuffleOrder[i];
                    }
                    for (i = 0; i < (s32)work->nodeCount; i++)
                    {
                        node = sflCardFindNodeByIndex(i);
                        sflCardCollectLeafPos(node, panels, &panelCount);
                        sflCardBuildPosition(&position.x, i, panels[0], work->nodeCount);
                        position.y += 400.0f;
                        gcPoseSetPosition(&node->posTarget, &position);
                    }
                    work->shuffleStep = 0;
                    work->shuffleTimer = 1;
                }
                break;
            case 1:
                work->shuffleStep++;
                for (i = 0; i < (s32)work->nodeCount; i++)
                {
                    node = sflCardFindNodeByIndex(i);
                    if (!(~node->flags & 0x40) && (s32)work->shuffleStep >= i * 3)
                    {
                        sflCardCollectLeafPos(node, panels, &panelCount);
                        sflCardBuildPosition(&position.x, i, panels[0], work->nodeCount);
                        gcPoseStartEaseOutTranslation(&node->posTarget, &position, 0xa);
                        node->flags |= SFL_NODE_MOTION_PENDING;
                        node->flags &= ~0x40;
                    }
                }
                for (i = 0; i < (s32)work->nodeCount; i++)
                {
                    if ((s32)work->shuffleStep == i * 3 + 6)
                    {
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_LONG);
                    }
                }
                for (i = 0; i < (s32)work->nodeCount; i++)
                {
                    node = sflCardFindNodeByIndex(i);
                    if ((node->flags & SFL_NODE_SHUFFLE_OFFSET) || (node->flags & SFL_NODE_MOTION_PENDING))
                    {
                        break;
                    }
                }
                if (i == (s32)work->nodeCount)
                {
                    work->flags &= ~0x10;
                }
                break;
            }
        }
        if (work->flags & SFL_CARD_FLAG_BUSY)
        {
            switch (work->state)
            {
            case SFL_CARD_STATE_IDLE:
                break;
            case SFL_CARD_STATE_REVEAL:
                switch (work->subState)
                {
                case 0:
                    break;
                case 2:
                    work->timer++;
                    fade = (f32)work->timer / 10.0f;
                    node = sflCardFindNodeByIndex(work->selectedIndex);
                    gcPoseSetRandomPositionScale(&node->posRandom, 1.0f - fade);
                    gcPoseSetRandomRotationScale(&node->rotRandom, 1.0f - fade);
                    gcPoseMarkDirty(&node->posSum);
                    gcPoseUpdate(&node->posSum);
                    gcPoseMarkDirty(&node->rotSum);
                    gcPoseUpdate(&node->rotSum);
                    break;
                }
                break;
            case SFL_CARD_STATE_SKIP:
                switch (work->cursorIndex)
                {
                case 0:
                    work->timer++;
                    fade = (f32)work->timer / 6.0f;
                    work->fadeAlpha = 256.0f * (1.0f - fade);
                    if (work->timer == 6)
                    {
                        sflCardShuffleCards();
                        work->timer = 0;
                        work->cursorIndex = 1;
                    }
                    break;
                case 1:
                    work->timer++;
                    if (work->timer == 5)
                    {
                        work->timer = 0;
                        work->cursorIndex = 2;
                    }
                    break;
                case 2:
                    work->timer++;
                    work->fadeAlpha = 256.0f * ((f32)work->timer / 6.0f);
                    if (work->timer == 6)
                    {
                        work->flags &= ~0x80;
                        work->flags &= ~0x40;
                    }
                    break;
                }
                break;
            case SFL_CARD_STATE_INTRO:
                work->timer++;
                work->fadeAlpha = 256.0f * ((f32)work->timer / 30.0f);
                if (work->timer == 30)
                {
                    work->flags &= ~0x40;
                    work->flags &= ~0x100;
                }
                break;
            case SFL_CARD_STATE_EXIT:
                work->timer++;
                fade = (f32)work->timer / 16.0f;
                work->fadeAlpha = 256.0f * (1.0f - fade);
                if (work->timer == 16)
                {
                    work->flags &= ~0x40;
                    work->flags &= ~0x800;
                }
                break;
            case SFL_CARD_STATE_SPIN:
                work->timer++;
                fade = (f32)work->timer / 30.0f;
                if (work->timer < 31)
                {
                    for (i = 0; i < (s32)work->nodeCount; i++)
                    {
                        if (i != (s32)work->selectedIndex)
                        {
                            sflCardFindNodeByIndex(i)->alpha = 256.0f * (1.0f - fade);
                        }
                    }
                }
                if (work->timer == 30)
                {
                    sflCardFindNodeByIndex(work->selectedIndex)->alpha = 0;
                    work->selectedIndex = work->shuffleTargetIndex;
                    node = sflCardFindNodeByIndex(work->selectedIndex);
                    node->alpha = 256;
                    sflCardBuildFixedPosition(&position.x, &node->panel);
                    gcPoseSetPosition(&node->posTarget, &position);
                    gcPoseSetRandomPositionScale(&node->posRandom, 0.0f);
                    gcPoseSetRandomRotationScale(&node->rotRandom, 0.0f);
                }
                node = sflCardFindNodeByIndex(work->selectedIndex);
                gcPoseGetRotation(&work->globalRotPose, &rotation);
                gcPoseSetRotation(&node->rotMotion, &rotation);
                if (work->timer == 90)
                {
                    work->flags &= ~0x40;
                    work->flags &= ~0x1000;
                }
                gcPoseMarkDirty(&node->posSum);
                gcPoseUpdate(&node->posSum);
                gcPoseMarkDirty(&node->rotSum);
                gcPoseUpdate(&node->rotSum);
                break;
            }
        }
        total = sflCardGetNodeCount();
        for (i = 0; i < total; i++)
        {
            sflCardUpdateNode(sflCardFindNodeByIndex(i));
        }
        if (work->flags & SFL_CARD_FLAG_BUSY)
        {
            switch (work->state)
            {
            case SFL_CARD_STATE_IDLE:
                for (i = 0; i < (s32)work->nodeCount; i++)
                {
                    if (gcPoseIsMoving(&sflCardFindNodeByIndex(i)->rotMotion) != 0)
                    {
                        break;
                    }
                }
                if (i == (s32)work->nodeCount)
                {
                    work->flags &= ~0x40;
                    return;
                }
                break;
            case SFL_CARD_STATE_REVEAL:
                switch (work->subState)
                {
                case 0:
                    if (gcPoseIsMoving(&sflCardFindNodeByIndex(work->selectedIndex)->rotMotion) == 0)
                    {
                        for (i = 0; i < (s32)work->nodeCount; i++)
                        {
                            if (i != (s32)work->selectedIndex)
                            {
                                node = sflCardFindNodeByIndex(i);
                                gcPoseStartRotation(&node->rotMotion, &axis, 0.0f, 3.1415927f, 0xc);
                                node->animTimer = 0;
                                node->animDuration = 0xc;
                                node->animKind = 3;
                                node->flags |= SFL_NODE_TIMED_ANIMATION;
                            }
                        }
                        work->subState = 1;
                        return;
                    }
                    break;
                case 1:
                    for (i = 0; i < (s32)work->nodeCount; i++)
                    {
                        if (i != (s32)work->selectedIndex && gcPoseIsMoving(&sflCardFindNodeByIndex(i)->rotMotion) != 0)
                        {
                            break;
                        }
                    }
                    if (i == (s32)work->nodeCount)
                    {
                        node = sflCardFindNodeByIndex(work->selectedIndex);
                        screen[0] = 320.0f;
                        screen[1] = 184.0f;
                        pscModelScreenPosHalfPixel(&node->panel, screen, pscModelPanelScale(&node->panel, 200.0f), &position.x);
                        position.y += 100.0f;
                        gcPoseStartLinearTranslation(&node->posTarget, &position, 0xa);
                        if (~work->flags & 0x2000)
                        {
                            sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_REVEAL_MOVE);
                        }
                        work->timer = 0;
                        work->subState = 2;
                        return;
                    }
                    break;
                case 2:
                    if (gcPoseIsTranslating(&node->posTarget) == 0)
                    {
                        work->flags &= ~0x40;
                    }
                    break;
                }
                break;
            }
        }
    }
    }
}
#pragma opt_lifetimes reset
#pragma pop

extern void pscModelDraw(void* panel);
#pragma push
/* measured: sflCardDraw edits 41 -> 32 with opt_loop_invariants on, then 0 with the leaf pointer local */
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Draws the card panels back to front: collects the leaves of every top-level card, bubble-sorts them by distance to
 * the main camera (farthest first) and draws each leaf panel with pscModelDraw. */
// FUN_00254B90
void sflCardDraw(void)
{
    s32 panelCount;
    s32 leafCount;
    RwV3d delta;
    f32 distance[6];
    SflResultPanel* panels[8];
    SflCardNode* leaves[8];
    SflCardNode* ordered[8];
    RwV3d* camera;
    SflCardNode* leaf;
    s32 total;
    s32 count;
    s32 i;
    s32 j;

    K_ASSERT(gSflCard != NULL, 0xbc);
    if ((~gSflCard->flags & 1) == 0)
    {
        camera = &RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent)->pos;
        total = sflCardGetNodeCount();
        count = 0;
        for (i = 0; i < total; i++)
        {
            sflCardCollectLeaves(sflCardFindNodeByIndex(i), &leaves[count], &leafCount);
            count++;
        }
        for (i = 0; i < total; i++)
        {
            ordered[i] = sflCardFindNodeByIndex(i);
        }
        for (i = 0; i < count; i++)
        {
            leaf = leaves[i];
            delta.x = leaf->panel.position.x - camera->x;
            delta.y = leaf->panel.position.y - camera->y;
            delta.z = leaf->panel.position.z - camera->z;
            distance[i] = RwV3dLength(&delta);
        }
        for (i = 0; i < count - 1; i++)
        {
            for (j = 0; j < count - 1; j++)
            {
                if (distance[j] < distance[j + 1])
                {
                    f32 swapDistance;
                    SflCardNode* swapNode;

                    swapDistance = distance[j];
                    distance[j] = distance[j + 1];
                    distance[j + 1] = swapDistance;
                    swapNode = leaves[j];
                    leaves[j] = leaves[j + 1];
                    leaves[j + 1] = swapNode;
                    swapNode = ordered[j];
                    ordered[j] = ordered[j + 1];
                    ordered[j + 1] = swapNode;
                }
            }
        }
        for (i = 0; i < count; i++)
        {
            sflCardCollectLeafPos(ordered[i], panels, &panelCount);
            for (j = 0; j < panelCount; j++)
            {
                pscModelDraw(panels[j]);
            }
        }
    }
}
#pragma pop
#pragma opt_lifetimes reset

/* Requests the card textures (gcRes) of every card node in use: persona cards by id, suit cards by suit and rank;
 * asserts that none of the nodes had been given streams before. */
// FUN_00254E10
void sflCardRequestNodeTextures(void)
{
    SflCardWork *work;
    s32 i;

    if (BP_TEX_GLOBAL == NULL)
    {
        K_ASSERT(false, 0xbc);
    }
    work = (SflCardWork *)BP_TEX_GLOBAL;
    for (i = 0; i < 0x10; i++)
    {
        SflCardNode *node;
        u32 flags;

        node = &work->nodes[i];
        flags = ~node->flags;
        if (!(flags & 4))
        {
            if (!(flags & 8))
            {
                K_ASSERT(false, 0x38d);
            }
            switch (node->header.type)
            {
            case SFL_CARD_PERSONA:
                gcResRequestPersonaCardTexture(node->header.data.card.id);
                break;
            case SFL_CARD_SUIT:
                gcResRequestSuitCardTexture(node->header.data.blank.majorId, node->header.data.blank.minorId);
                break;
            }
        }
    }
    work->flags |= SFL_CARD_FLAG_STREAMS_REQUESTED;
    work->flags |= SFL_CARD_FLAG_STREAMS_PENDING;
}

// FUN_00254F20
u32 sflCardIsLoadPending(void)
{
    SflCardWork* work = BP_TEX_GLOBAL;

    K_ASSERT(work != NULL, 0xbc);
    return BP_TEX_GLOBAL->flags & SFL_CARD_FLAG_STREAMS_PENDING;
}

/* Initialises the pose of every card node (sflCardInitNodePose), resets the frame counter and sets up the global
 * position and rotation pose controllers; marks the card system active. */
// FUN_00254F70
void sflCardBeginRender(void)
{
    SflCardWork *work;
    SflCardNode *node;

    K_ASSERT(BP_TEX_GLOBAL != NULL, 0xbc);
    work = (SflCardWork *)BP_TEX_GLOBAL;
    {
        RwV3d origin = {0.0f, 1.0f, 0.0f};

        for (node = work->head;
             node != NULL;
             node = node->next)
        {
            sflCardInitNodePose(node);
        }
        work->frameCounter = 0;
        gcPoseSetFixedVectorMode(&work->globalPosPose);
        gcPoseSetVector(&work->globalPosPose, &origin);
    }
    gcPoseRegister(&work->globalPosPose);
    gcPoseStart(&work->globalPosPose);
    gcPoseSetMotionRotationMode(&work->globalRotPose);
    gcPoseRegister(&work->globalRotPose);
    gcPoseStart(&work->globalRotPose);
    work->flags |= SFL_CARD_FLAG_RENDER_ACTIVE;
}


#pragma optimization_level 2

// FUN_002550B0
void sflCardEndRender(void)
{
    SflCardWork *work;

    if (BP_TEX_GLOBAL == NULL)
    {
        K_ASSERT(false, 0xbc);
    }
    work = (SflCardWork *)BP_TEX_GLOBAL;
    gcPoseUnregister(&work->globalPosPose);
    gcPoseUnregister(&work->globalRotPose);
    work->flags &= ~1;
}

// FUN_00255130 sflCardGetRootCount
s32 sflCardGetRootCount(void)
{
    K_ASSERT(BP_TEX_GLOBAL != NULL, 0xbc);
    return sflCardGetNodeCount();
}

// FUN_00255170
void sflCardSetLevelLocked(SflCardNode *node)
{
    node->flags |= SFL_NODE_LEVEL_LOCKED;
}

// FUN_00255190
void sflCardSetCursed(SflCardNode *node)
{
    node->fadeTimer = 0;
    node->flags |= SFL_NODE_CURSED;
}

// FUN_002551B0
void sflCardSetTransitionPending(u32* work)
{
    *work |= 0x400;
}

// FUN_002551D0 sflCardQueueNodePair
void sflCardQueueNodePair(u32 first, u32 second)
{
    SflCardWork* work;
    SflCardNode* left;
    SflCardNode* right;
    SflCardAction* action;
    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    sflCardDumpNodes();
    left = sflCardFindNodeByIndex(first);
    right = sflCardFindNodeByIndex(second);
    K_ASSERT((~left->flags & 0x20) != 0, 0x421);
    K_ASSERT((~right->flags & 0x20) != 0, 0x422);
    left->flags |= SFL_NODE_MOTION_PENDING;
    right->flags |= SFL_NODE_MOTION_PENDING;
    work->actions[work->actionCount].type = 0;
    work->actions[work->actionCount].list.nodes[0] = left;
    work->actions[work->actionCount].list.nodes[1] = right;
    work->actions[work->actionCount].duration = work->speed;
    work->actionCount++;
}


#pragma optimization_level 3
/* Removing this loses sflCardFindFreeNode (MATCH nd0 -> MISMATCH nd86) - measured. */
#pragma schedule off
// FUN_00255390
SflCardNode* sflCardFindFreeNode(void)
{
    SflCardWork* work;
    SflCardNode* node;
    s32 i;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    for (i = 0; i < 0x10; i++) {
        node = &work->nodes[i];
        if ((~node->flags & 4) != 0) {
            break;
        }
    }
    K_ASSERT(i < 0x10, 0x45f);
    return node;
}

#pragma optimization_level 2

/* measured: retail inlines this earlier-defined callee into sflCardQueueNodeRange (no jal, the 0xbc and 0x47a asserts sit in the caller) while sflCardUpdate, which
 * precedes the definition, still calls it; `inline` keeps the out-of-line body and leaves callers above this point unchanged. */
// FUN_00255440 sflCardFindNodeByIndex
inline SflCardNode* sflCardFindNodeByIndex(u32 index)
{
    SflCardNode* node;
    SflCardNode* result;

    K_ASSERT(gSflCard != NULL, 0xbc);
    for (node = gSflCard->head;
         node != NULL;
         node = node->next)
    {
        result = node;
        if ((node->flags & SFL_NODE_STACK_CHILD) == 0 && node->index == index)
        {
            break;
        }
    }
    K_ASSERT(node != NULL, 0x47a);
    return result;
}

/* measured: same as sflCardFindNodeByIndex, kept `inline` for the callers below this point. */
// FUN_002554F0 sflCardGetNodeCount
inline s32 sflCardGetNodeCount(void)
{
    s32 count;
    SflCardNode* node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    count = 0;
    for (node = gSflCard->head;
         node != NULL;
         node = node->next)
    {
        if ((node->flags & SFL_NODE_STACK_CHILD) == 0)
        {
            count++;
        }
    }
    return count;
}

/* measured: opt_pulloutconstants on hoists the 0x1265C head offset and the gSflCard global out of the node loops (66 edits against 0; retail reloads both each time). */
#pragma push
#pragma opt_pulloutconstants off
/* Queues a stack action (type 1): flags `count` card nodes from index `start` as pending (0x20) and records them in
 * the next SflCardAction with the script's duration; asserts start + count <= the number of cards. */
// FUN_00255570
void sflCardQueueNodeRange(s32 start, s32 count)
{
    SflCardWork* work;
    SflCardNode* selected[7];
    SflCardAction* action;
    SflCardNode** range;
    SflCardNodeList* list;
    s32 i;
    s32 total;
    SflCardNode* node;
    s32 j;
    s32 k;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    K_ASSERT(work != NULL, 0xbc);
    total = 0;
    for (node = gSflCard->head;
         node != NULL;
         node = node->next)
    {
        if ((node->flags & SFL_NODE_STACK_CHILD) == 0)
        {
            total++;
        }
    }
    K_ASSERT(total <= 6, 0x49f);
    for (i = 0; i < total; i++)
    {
        selected[i] = sflCardFindNodeByIndex(i);
    }
    K_ASSERT(start + count <= total, 0x4a4);
    j = 0;
    range = &selected[start];
    for (; j < count; j++)
    {
        node = range[j];
        node->flags |= SFL_NODE_MOTION_PENDING;
    }
    action = &work->actions[work->actionCount];
    action->type = 1;
    action->duration = work->speed;
    list = &action->list;
    list->count = 0;
    for (k = 0; k < count; k++)
    {
        node = range[k];
        list->nodes[list->count] = node;
        list->count++;
    }
    work->actionCount++;
}
#pragma pop

#pragma opt_common_subs on

/* measured: opt_loop_invariants on shares the `work + i * 4` partial sum of the root-list shift between its two element accesses (1 edit -> 0); the loop reloads stay. */
#pragma push
#pragma opt_loop_invariants on
/* Queues an open action (type 2) for the root (stack) node at `index` from the end of rootNodes: flags the node's
 * children pending (0x20), removes the root from rootNodes and records it in the next SflCardAction. */
// FUN_00255810
void sflCardRemoveNodeAt(s32 index)
{
    SflCardNode* node;
    s32 k;
    s32 childCount;
    s32 targetIndex;
    SflCardNode* children[7];
    s32 j;
    SflCardAction* action;
    SflCardWork* work;
    s32 i;
    s32 count;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    K_ASSERT(index < (s32)work->rootCount, 0x4c9);
    targetIndex = work->rootCount - 1 - index;
    node = work->rootNodes[targetIndex];
    K_ASSERT((~node->flags & 2) != 0, 0x4cf);
    count = sflCardGetNodeCount();
    K_ASSERT(count <= 6, 0x4d2);
    for (k = 0; k < count; k++)
    {
        sflCardFindNodeByIndex(k);
    }
    sflCardCollectChildNodes(node, children, &childCount);
    for (j = 0; j < childCount; j++)
    {
        SflCardNode* child = children[j];

        child->flags |= SFL_NODE_MOTION_PENDING;
    }
    for (i = targetIndex; i < (s32)work->rootCount - 1; i++)
    {
        work->rootNodes[i] = work->rootNodes[i + 1];
    }
    work->rootCount = work->rootCount - 1;
    action = &work->actions[work->actionCount];
    action->type = 2;
    action->duration = work->speed;
    action->list.nodes[0] = node;
    work->actionCount++;
}
#pragma pop


/* Recovered battle-misc harvest: 0x00253A40-0x002594C0 */
/* W389 measured sflCardUpdate opt_lifetimes on: nd 2726 -> 2722; object 4408/4432 -> 4408/4432. */
#pragma opt_common_subs on

/* Shuffles the card order: 256 or 257 swaps of two distinct random slots, then sends the card that got id 0 to the top.
 * The pair is picked as `first = rand % n`, `pick = rand % (n - 1)` and ordered: `pick >= first` takes (first, pick + 1), otherwise
 * (pick, first) (retail 0x00255CD4..0x00255CF4; the earlier draft swapped (pick, pick + 1) in the first case, which is not the
 * function). One counter serves the fill, swap and scan loops.
 * measured: sflCardShuffleNodes edits 16 -> 0 with opt_loop_invariants on (it hoists work->nodeCount out of the id-scan loop: retail
 * loads the bound once; the fill loop keeps reloading because its store may alias it) and 24 -> 0 with opt_lifetimes on (the
 * shared counter gets its register per loop). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Starts a shuffle: derives the step delay and duration from speed, fills shuffleOrder with a random
 * permutation (0x100 or 0x101 random swaps), moves the card whose order is 0 up by 200 with an ease-in translation,
 * plays a sound and sets the shuffle-running flag. */
// FUN_00255B20
void sflCardShuffleNodes(void)
{
    u32 tmp;
    s32 pick;
    s32 first;
    s32 second;
    s32 i;
    s32 limit;
    s32 nodeCount;
    s32 leafCount;
    f32 step;
    RwV3d position;
    SflResultPanel* panels[8];
    SflCardNode* node;
    SflCardWork* work;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    printf("speed:%d\n", work->speed);
    step = (f32)((s32)work->speed - 4) / 14.0f;
    work->shuffleDelay = (s32)(step * 10.0f + 3.0f);
    work->shuffleDuration = (s32)(step * 3.0f + 5.0f);
    printf("span :%d\n", work->shuffleDelay);
    printf("frame:%d\n", work->shuffleDuration);
    for (i = 0; i < (s32)work->nodeCount; i++)
    {
        work->shuffleOrder[i] = i;
    }
    limit = 0x100;
    limit += RpRandom() & 1;
    for (i = 0; i < limit; i++)
    {
        first = RpRandom() % work->nodeCount;
        pick = RpRandom() % (work->nodeCount - 1);
        if (pick >= first)
        {
            second = pick + 1;
        }
        else
        {
            second = first;
            first = pick;
        }
        tmp = work->shuffleOrder[first];
        work->shuffleOrder[first] = work->shuffleOrder[second];
        work->shuffleOrder[second] = tmp;
    }
    nodeCount = sflCardGetNodeCount();
    for (i = 0; i < (s32)work->nodeCount; i++)
    {
        if (work->shuffleOrder[i] == 0)
        {
            break;
        }
    }
    node = sflCardFindNodeByIndex(i);
    sflCardCollectLeafPos(node, panels, &leafCount);
    sflCardBuildPosition(&position.x, i, panels[0], nodeCount);
    position.y += 200.0f;
    gcPoseStartEaseInTranslation(&node->posTarget, &position, work->shuffleDuration);
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_LONG);
    node->flags |= SFL_NODE_MOTION_PENDING;
    node->flags |= SFL_NODE_SHUFFLE_OFFSET;
    work->shuffleStep = 0;
    work->shuffleTimer = 0;
    work->flags |= SFL_CARD_FLAG_SHUFFLING;
}
#pragma pop

/* Removing this loses FUN_00258300 (MATCH nd0 -> MISMATCH nd16) - measured W161. */
// FUN_00255F30
u32 sflCardIsShuffleActive(void)
{
    SflCardWork* work = BP_TEX_GLOBAL;

    K_ASSERT(work != NULL, 0xbc);
    return BP_TEX_GLOBAL->flags & SFL_CARD_FLAG_SHUFFLING;
}

// FUN_00255F80
void sflCardStartSelection(void)
{
    SflCardWork* work;

    if (gSflCard == NULL)
    {
        K_ASSERT(false, 0xbc);
    }
    work = gSflCard;
    work->selectedIndex = 0;
    work->flags |= SFL_CARD_FLAG_SELECTING;
    work->flags &= ~8;
}

// FUN_00255FE0
void sflCardStopSelection(void)
{
    if (BP_TEX_GLOBAL == NULL)
    {
        K_ASSERT(false, 0xbc);
    }
    BP_TEX_GLOBAL->flags &= ~4;
}

// W389 residual nd13: pure call-argument evaluation scheduling; retail materializes 90.0f before the pointer addiu, while MWCCPS2 does the pointer load/addiu first. No load permutation or source-order lever applies.
/* Returns the card node whose index equals selectedIndex (asserts when there is none). */
// FUN_00256030
SflCardNode* sflCardGetCurrentNode(void)
{
    SflCardNode* node;
    SflCardNode* result;
    u32 ordinal;

    if (gSflCard == NULL)
    {
        K_ASSERT(false, 0xbc);
    }
    ordinal = gSflCard->selectedIndex;
    if (gSflCard == NULL)
    {
        K_ASSERT(false, 0xbc);
    }
    for (node = gSflCard->head;
         node != NULL;
         node = node->next)
    {
        result = node;
        if ((node->flags & SFL_NODE_STACK_CHILD) == 0 && node->index == ordinal)
        {
            break;
        }
    }
    if (node == NULL)
    {
        K_ASSERT(false, 0x47a);
    }
    return result;
}

// FUN_00256110 sflCardFindNodeById
SflCardNode* sflCardFindNodeById(u32 id)
{
    SflCardNode* node;
    SflCardNode* result;

    K_ASSERT(gSflCard != NULL, 0xbc);
    for (node = gSflCard->head;
         node != NULL;
         node = node->next)
    {
        result = node;
        if ((node->flags & SFL_NODE_STACK_CHILD) == 0 && node->index == id)
        {
            break;
        }
    }
    K_ASSERT(node != NULL, 0x47a);
    return result;
}

// FUN_002561c0
u32 sflCardIsLevelLocked(const SflCardNode *node)
{
    return node->flags & SFL_NODE_LEVEL_LOCKED;
}

// FUN_002561d0
u32 sflCardIsCursed(const SflCardNode *node)
{
    return node->flags & SFL_NODE_CURSED;
}

/* Recovered battle-misc harvest: 0x00253600-0x00258140 */
// FUN_002561E0
void sflCardApplyGlobalAlpha(f32 amount, void* node)
{
    RwRGBA rgba;
    RwRGBA color = { 255, 153, 185, 255 };
    SflResultPanel* panels[8];
    s32 count;
    s32 i;

    rgba.r = (u8)(((s32)color.r - 0xff) * amount + 255.0f);
    rgba.g = (u8)(((s32)color.g - 0xff) * amount + 255.0f);
    rgba.b = (u8)(((s32)color.b - 0xff) * amount + 255.0f);
    rgba.a = (u8)(((s32)color.a - 0xff) * amount + 255.0f);
    sflCardCollectLeafPos(node, panels, &count);
    for (i = 0; i < count; i++)
    {
        pscPanelSetColor(panels[i], &rgba);
    }
}

/* True when any card node has an action pending (node flag 0x20). */
// FUN_00256430
u32 sflCardHasPendingNode(void)
{
    SflCardNode *node;

    if (BP_TEX_GLOBAL == NULL)
    {
        K_ASSERT(false, 0xbc);
    }
    for (node = ((SflCardWork *)BP_TEX_GLOBAL)->head;
         node != NULL;
         node = node->next)
    {
        if ((node->flags & SFL_NODE_MOTION_PENDING) != 0)
        {
            break;
        }
    }
    if (node != NULL)
    {
        return true;
    }
    return false;
}














/* W357 measured bpTexCreateFromSpr: optimization_level 3 nd121/556B -> nd0/556B. */































/*
 * The command panel stores all of its render records in one work area.  The
 * retail code uses the records as packed byte arrays; keeping the addressing
 * in these small helpers makes the state-machine routines below considerably
 * easier to audit than a collection of magic pointer casts.
 */









/* Removing this loses bcmPanelRefreshOperationRows (MATCH nd0 -> MISMATCH nd19) - measured W302. */






// Previous body was a wrong-helper stub unrelated to retail (1296B window).
// Rewritten from disasm: retail dispatches per-record state via a switch
// (case 0/2 shared, case 1 loops 4 quad slots), using the same
// D_00960090/DAT_0096009c vtable style as this file's other draw
// functions. Key finding: DAT_0096009c must be re-cast to a fresh local
// inside both the state==1 loop and the case 0/2 body, matching retail's
// W389 measured first-use swap (slot0 before records): nd11/1292B -> nd16/1292B
// (window 1296B), reverted. Residual is the 2-variable register-bank swap
// (slot0/setQuad), unfixable per the declaration/statement-order floor.



/* W389 measured opt_dead_assignments off: nd1212/1760B -> nd1211/1748B (window 1792B). */

// Previous body was a wrong-helper stub unrelated to retail (1120B window).
// Rewritten from disasm: retail draws each record's icon then 2 status
// quads (state==1 draws 4), then a table3 and table1 resource pair,
// using the same D_00960090/DAT_0096009c vtable style as this
// file's other draw functions; table3 is stack-spilled (not register-
// resident) since it's needed after many intervening calls.
// nd 153->705 raw obj-growth artifact (obj 1104B/1120B, was 248B wrong
// stub); content-diff (register-agnostic) confirms 100% correct call
// sequence/offsets/constants. Residual is that MWCC does not allocate a
// persistent register to the D_00960090/DAT_0096009c casts at any
// of the 4 sites here (recomputes transiently in $v0 instead), unlike
// the otherwise-identical pattern in bcmPanelDrawOperationTexts above - 6 declaration/
// statement-reorder attempts confirmed this is unfixable from C source.



// Previous body used bcm_panel_read/write's wrong work-relative base for
// the 0x55c/0x550 count/progress fields (should be overlay0-relative,
// same bug class as bcmPanelDrawOperationTexts/bcmPanelDrawPersonaTexts) and fabricated the
// interpolated y-offset via raw integer bit-pattern arithmetic instead
// of retail's genuine float divide. The enlarged local rectangle preserves
// retail's 0x70-byte frame, while explicit temporaries preserve mul ordering.

// Previous body was a wrong-helper stub unrelated to retail (2128B window).
// Rewritten from disasm: retail computes a safe float-to-byte alpha via
// a magic-2^31 overflow-guarded cast, draws two frame quads, an N-slot
// overlay strip with a per-record colour switch, then (mode==3 only) a
// pair of icon draws whose x/y scale differs between the mode-0 (shift)
// and mode-1/2 (float multiply) paths despite sharing constants. obj
// 356B->2096B/2128B (98.5%); register-agnostic content-diff confirms
// correct call sequence/offsets/constants throughout. Residual is a
// handful of register-bank/scheduling floors, the largest being that
// the alpha byte does not keep a persistent register as far into the
// function as retail's build does at the two mode==3 tail call sites.




// Previous body was a wrong-helper stub (232B) unrelated to retail (1296B
// window). Rewritten from disasm: retail does a 9-entry jump-table
// resource dispatch + per-slot D_00960090/D_0096009C_u32 indirect-vtable
// quad-draw calls (matching bcmPanelDrawSkillTexts's style), not the guessed
// bcm_panel_* helpers. obj now 1292B/1296B; residual is a single
// register-bank choice (retail s3/mine s4 for `work`) cascading through
// the whole body - 2 declaration-order attempts had no effect (floor).
/* W389 measured opt_lifetimes on: nd562/1296B -> nd217/1280B (window 1296B). */



// Previous body was a wrong-helper stub unrelated to retail (1168B window).
// Rewritten from disasm: retail sets a fixed initial vtable state(9,2),
// draws a 6-slot resource strip, then 4 single quads reusing/refreshing
// the vtable casts per retail's own re-materialization points, a 4-slot
// double-quad loop, then a final 2-quad pair - all via the established
// D_00960090/DAT_0096009c style. nd 198->16 (obj 1156B/1168B);
// residual is a table0/loop-counter register-bank swap, unfixable per
// the usual declaration-order floor (2 attempts tried).




/* W389 measured opt_loop_invariants on: nd1997/2852B -> nd1941/2732B (window 3024B). */

































/* W389 measured opt_loop_invariants on: nd797/1676B -> nd716/1676B (window 1728B). */

// Previous body was a wrong-helper stub unrelated to retail (624B window).
// Rewritten from disasm: retail loops 3 quad-setter calls, then computes a
// flag from state fields 0x463c/0x4644, gating frFontDrawListEx + a resource
// draw, matching bcmPanelDrawConfirmedPanel's D_00960090/DAT_0096009c style.
// nd 89->7 (obj 612B/624B); residual is the state-1 loop's register-bank
// Fixed: swapping i and record declaration order resolved the s3/s4 register coloring.






// Previous body was a wrong-helper stub unrelated to retail (720B window).
// Rewritten from disasm: retail draws 3 rects (2 sharing a resource fetch)
// with a shared alpha255=255*weight computed once and reused, matching
















/* W389 measured opt_lifetimes on: nd442/636B -> nd441/636B (window 640B). */
/* measured: opt_loop_invariants on hoists the spread-loop bound (retail loads the leaf count once before it): 39 -> 35 edits. */
#pragma push
#pragma opt_loop_invariants on
/* Per-frame update of one card node: orbits the light of its leaves, ticks the cursed-card timer and effect, runs the
 * node's flip / stack animation (animKind, animTimer), steps its pose controllers and applies the queued actions
 * (sflCardApplyActions). */
// FUN_002564C0
void sflCardUpdateNode(SflCardNode* node)
{
    s32 childCount;
    s32 leafCount;
    u8 leafColor[4];
    RwRGBA color;
    s32 rootCount;
    RwV3d position;
    RwV3d spread;
    RwV3d target;
    RwV3d toCamera;
    SflCardNode* leaves[8];
    RtQuat rotation;
    SflCardNode* roots[8];
    SflCardNode* children[8];
    SflCardWork* work;
    RwV3d* camera;
    SflCardNode* leaf;
    SflCardNode* child;
    SflCardNode* owner;
    s32 j;
    s32 k;
    s32 n;
    f32 angle;
    f32 ratio;
    f32 leafAlpha;
    f32 globalAlpha;
    s32 i;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    angle = 3.1415927f * (2.0f * -((f32)work->frameCounter / 300.0f));
    spread.x = -1000.0f * sinf(angle);
    spread.z = -200.0f * cosf(angle) + 360.0f;
    spread.y = 100.0f * cosf(3.1415927f * (2.0f * ((f32)work->frameCounter / 80.0f))) + 120.0f;
    if (node->flags & SFL_NODE_CURSED)
    {
        node->fadeTimer++;
        node->fadeTimer = node->fadeTimer % 90;
    }
    sflCardCollectLeaves(node, leaves, &leafCount);
    for (k = 0; k < leafCount; k++)
    {
        leaf = leaves[k];
        leaf->tileMesh.lightPosition = spread;
    }
    if (node->flags & SFL_NODE_TIMED_ANIMATION)
    {
        node->animTimer++;
        switch (node->animKind)
        {
        case 0:
            ratio = (f32)node->animTimer / (f32)node->animDuration;
            sflCardCollectChildNodes(node, leaves, &childCount);
            i = 0;
            ratio = 1.0f - ratio;
            for (; i < childCount; i++)
            {
                child = leaves[i];
                gcPoseSetRandomPositionScale(&child->posRandom, ratio);
                gcPoseSetRandomRotationScale(&child->rotRandom, ratio);
                gcPoseMarkDirty(&child->posSum);
                gcPoseUpdate(&child->posSum);
                gcPoseMarkDirty(&child->rotSum);
                gcPoseUpdate(&child->rotSum);
            }
            break;
        case 1:
            ratio = (f32)node->animTimer / (f32)node->animDuration;
            gcPoseSetRandomPositionScale(&node->posRandom, ratio);
            gcPoseSetRandomRotationScale(&node->rotRandom, ratio);
            gcPoseMarkDirty(&node->posSum);
            gcPoseUpdate(&node->posSum);
            gcPoseMarkDirty(&node->rotSum);
            gcPoseUpdate(&node->rotSum);
            break;
        case 2:
            ratio = (f32)node->animTimer / (f32)node->animDuration;
            node->fadeAlpha = (s32)(256.0f * (1.0f - ratio));
            break;
        case 3:
            ratio = (f32)node->animTimer / (f32)node->animDuration;
            node->fadeAlpha = (s32)(256.0f * ratio);
            break;
        }
        if (node->animTimer == node->animDuration)
        {
            node->flags &= ~0x200;
        }
    }
    if ((~node->flags & 8) != 0)
    {
        if ((node->flags & SFL_NODE_MOTION_PENDING) && gcPoseIsTranslating(&node->posTarget) == 0)
        {
            node->flags &= ~0x20;
        }
        gcPoseGetPosition(&node->posSum, &node->panel.position);
        gcPoseGetRotation(&node->rotSum, &rotation);
        node->panel.rotation = rotation;
        sflDataUpdatePanelModel(&node->panel);
    }
    else
    {
        if (node->flags & SFL_NODE_STACK_FORMING)
        {
            K_ASSERT((node->flags & 0x20) != 0, 0x643);
            sflCardCollectChildNodes(node, leaves, &childCount);
            for (j = 0; j < childCount; j++)
            {
                leaf = leaves[j];
                if ((leaf->flags & SFL_NODE_MOTION_PENDING) && gcPoseIsTranslating(&leaf->posTarget) == 0)
                {
                    leaf->flags &= ~0x20;
                }
            }
            for (k = 0; k < childCount; k++)
            {
                if ((leaves[k]->flags & SFL_NODE_MOTION_PENDING) != 0)
                {
                    break;
                }
            }
            if (k == childCount)
            {
                node->flags &= ~0x10;
                node->flags &= ~0x20;
            }
        }
        else if ((node->flags & SFL_NODE_MOTION_PENDING) && gcPoseIsTranslating(&node->posTarget) == 0)
        {
            node->flags &= ~0x20;
        }
        sflCardCollectChildNodes(node, roots, &childCount);
        sflCardCollectLeaves(node, children, &rootCount);
        if (node->flags & SFL_NODE_STACK_FORMING)
        {
            for (i = 0; i < rootCount; i++)
            {
                owner = roots[i];
                child = children[i];
                gcPoseGetPosition(&owner->posSum, &child->panel.position);
                gcPoseGetRotation(&owner->rotSum, &rotation);
                child->panel.rotation = rotation;
                sflDataUpdatePanelModel(&child->panel);
            }
        }
        else
        {
            for (i = 0; i < rootCount; i++)
            {
                child = children[0];
                gcPoseGetPosition(&node->posSum, &child->panel.position);
                gcPoseGetRotation(&node->rotSum, &rotation);
                child->panel.rotation = rotation;
                sflDataUpdatePanelModel(&child->panel);
            }
        }
    }
    if ((node->flags & SFL_NODE_CURSED) && node->fadeAlpha != 0)
    {
        camera = &RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent)->pos;
        sflCardCollectLeaves(node, leaves, &leafCount);
        for (n = 0; n < leafCount; n++)
        {
            leaf = leaves[n];
            gcPoseGetPosition(&node->posSum, &position);
            position.y -= 50.0f;
            toCamera.x = position.x - camera->x;
            toCamera.y = position.y - camera->y;
            toCamera.z = position.z - camera->z;
            RwV3dNormalize(&toCamera, &toCamera);
            /* measured: retail copies the normalized vector onto itself member by member (lwc1/swc1 at 0xE0, 0xE4, 0xE8($sp), same slot, three pairs)
             * and the position adds read the copied registers; a whole-struct self-assignment, an inline copy taking two pointers and a helper
             * returning the vector by value all compile differently (20 edits), the member-wise copy is 0. */
            toCamera.x = toCamera.x;
            toCamera.y = toCamera.y;
            toCamera.z = toCamera.z;
            target.x = toCamera.x + position.x;
            target.y = toCamera.y + position.y;
            target.z = toCamera.z + position.z;
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            color.a = (u8)(255.0f * (f32)node->fadeAlpha / 256.0f);
            mdlEffectSetPackedColor(leaf->effectHandle, &color);
            mdlEffectSetUniformScale(leaf->effectHandle, 1.2f);
            mdlEffectSetChildPositionVec(leaf->effectHandle, &target.x);
            mdlEffectSetEulerRotation(leaf->effectHandle, -0.0f, 0.0f, 0.0f);
            mdlEffectCommitAndAdvance(leaf->effectHandle);
            mdlEffectFlushInLayer(leaf->effectHandle, 5);
        }
    }
    sflCardCollectLeaves(node, leaves, &leafCount);
    for (j = 0; j < leafCount; j++)
    {
        leaf = leaves[j];
        globalAlpha = (f32)work->fadeAlpha / 256.0f;
        leafAlpha = (f32)leaf->alpha / 256.0f;
        if (node->flags & SFL_NODE_CURSED)
        {
            sinf(3.1415927f * (2.0f * ((f32)node->fadeTimer / 90.0f)));
        }
        leafColor[0] = 0xff;
        leafColor[1] = 0xff;
        leafColor[2] = 0xff;
        leafColor[3] = (u8)(255.0f * globalAlpha * leafAlpha);
        func_0020cc80(&leaf->panel, leafColor);
        if (node->flags & SFL_NODE_CURSED)
        {
            pscModelSetSuitSpriteScale(&leaf->panel, 1.0f);
        }
    }
}
#pragma pop

/* measured: retail inlines this earlier-defined callee into sflCardApplyActions (the leaf walk and the panel pointer fill sit in the caller). */
// FUN_00256F20
inline void sflCardCollectLeafPos(SflCardNode* node, SflResultPanel** panels, s32* count)
{
    SflCardNode* children[7];
    s32 childCount;
    s32 i;

    sflCardCollectLeaves(node, children, &childCount);
    for (i = 0; i < childCount; i++)
    {
        panels[i] = &children[i]->panel;
    }
    *count = childCount;
}

/* Collects the visible leaf cards of a card node: a plain node returns itself; a group node is walked with explicit
 * stacks (sflCardCollectChildNodes), nested groups are expanded, the leaves are returned in reverse order and the
 * count is the leaf count when flag 0x10 is set, else 1; asserts the walk found as many leaves as children. */
// FUN_00256FA0
void sflCardCollectLeaves(SflCardNode *node, SflCardNode **leaves, s32 *count)
{
    struct BpTexCollectScratch
    {
        SflCardNode *stack[8];
        SflCardNode *nested[8];
        SflCardNode *leaves[6];
        s32 stackCount;
        s32 nestedCount;
    } scratch;
    s32 leafCount;
    s32 last;
    s32 i;
    s32 initialCount;

    if ((~node->flags & 8) != 0)
    {
        leaves[0] = node;
        *count = 1;
        return;
    }

    sflCardCollectChildNodes(node, scratch.stack, &scratch.stackCount);
    initialCount = scratch.stackCount;
    leafCount = 0;
    while (scratch.stackCount != 0)
    {
        SflCardNode *child;
        child = scratch.stack[--scratch.stackCount];
        if ((~child->flags & 8) != 0)
        {
            scratch.leaves[leafCount++] = child;
        }
        else
        {
            s32 stackIndex;
            sflCardCollectChildNodes(child, scratch.nested, &scratch.nestedCount);
            child = scratch.nested[0];
            stackIndex = scratch.stackCount;
            scratch.stack[stackIndex] = child;
            scratch.stackCount = stackIndex + 1;
        }
    }
    K_ASSERT(initialCount == leafCount, 0x702);
    i = 0;
    last = leafCount - 1;
    while (i < leafCount)
    {
        leaves[i] = scratch.leaves[last - i];
        i++;
    }
    if ((node->flags & SFL_NODE_STACK_FORMING) != 0)
    {
        *count = leafCount;
    }
    else
    {
        *count = 1;
    }
}

/* W310/W357 measured sflCardBeginRender: optimization_level 1 nd85/288B -> nd0/320B. */
/* W389 measured opt_propagation off: nd2266/2908B -> nd2256/2920B (window 3024B). */
static inline void sflCardCountOwned(SflCardNode* owner, s32* outCount)
{
    SflCardNode* scan;
    s32 owned;

    K_ASSERT(gSflCard != NULL, 0xbc);
    owned = 0;
    for (scan = gSflCard->head; scan != NULL; scan = scan->next)
    {
        if ((~scan->flags & 2) == 0 && scan->owner == owner)
        {
            owned++;
        }
    }
    *outCount = owned;
}

static inline void sflCardPlayMoveSound(s32 duration)
{
    if (duration >= 10)
    {
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_LONG);
    }
    else if (duration >= 5)
    {
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_MEDIUM);
    }
    else
    {
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_SHORT);
    }
}

/* Applies the queued card actions: a first pass over the list works out the node count they leave, the second moves two nodes to
 * each other's place (type 0), gathers a run of nodes under a new root (1) or releases a root's children (2); then every loose node
 * is sent to its slot.
 * measured: sflCardApplyActions edits 43 -> 0 with opt_loop_invariants on and 98 -> 0 with opt_lifetimes on. What closed the 116:
 * - opt_lifetimes on (116 -> 56) and one counter `i` for the action pass and the final pass (-> 48);
 * - both passes step the counter and then the action pointer in the loop header (0x00257278, 0x00257AFC);
 * - the swap's distance is written at each use, `abs(firstIndex - secondIndex)`: retail computes the difference once per node
 *   (0x0025734C, 0x00257478), where a `distance` local is computed once for both;
 * - the pose movers take their frame count unsigned (the action's duration is loaded after the position argument, C.10);
 * - SflCardWork::rootCount is signed (retail's `slti` at 0x0025773C; the other users already compared it through (s32)). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Applies the queued card actions: type 0 swaps two cards (directed translations), type 1 stacks the listed cards
 * under a new root node, type 2 expands a root node into its children (sflCardExpandRootNode); recomputes the slot
 * positions for the new card count (sflCardBuildPosition). */
// FUN_00257130
void sflCardApplyActions(void)
{
    s32 childCount;
    RwV3d position;
    RwV3d direction;
    SflResultPanel* panels[6];
    SflCardNode* children[8];
    RtQuat rotation;
    s32 panelCount;
    s32 firstIndex;
    SflCardNode* scan;
    s32 n;
    SflCardNode* owner;
    SflCardWork* listWork;
    SflCardWork* work;
    s32 count;
    SflCardNode* node;
    SflCardAction* action;
    s32 j;
    SflCardNodeList* list;
    s32 nodeTotal;
    SflCardAction* scanAction;
    s32 secondIndex;
    SflCardNode* child;
    s32 i;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    {
    RwV3d axis = {0.0f, 1.0f, 0.0f};

    count = work->nodeCount;
    scanAction = work->actions;
    for (n = 0; n < (s32)work->actionCount; n++, scanAction++)
    {
        switch (scanAction->type)
        {
        case 0:
            break;
        case 1:
            count -= scanAction->list.count - 1;
            break;
        case 2:
            owner = scanAction->list.nodes[0];
            sflCardCountOwned(owner, &childCount);
            count += childCount - 1;
            break;
        }
    }
    action = work->actions;
    for (i = 0; i < (s32)work->actionCount; i++, action++)
    {
        switch (action->type)
        {
        case 0:
            list = &action->list;
            firstIndex = list->nodes[0]->index;
            secondIndex = list->nodes[1]->index;
            sflCardCollectLeafPos(list->nodes[0], panels, &panelCount);
            sflCardBuildPosition(&position.x, secondIndex, panels[0], count);
            direction.x = 100.0f * (f32)abs(firstIndex - secondIndex) + 100.0f;
            direction.y = 100.0f * (f32)abs(firstIndex - secondIndex) + 400.0f;
            direction.z = 100.0f * (f32)abs(firstIndex - secondIndex) + 200.0f;
            gcPoseStartDirectedTranslation(&list->nodes[0]->posTarget, &position, action->duration, &direction);
            sflCardCollectLeafPos(list->nodes[1], panels, &panelCount);
            sflCardBuildPosition(&position.x, firstIndex, panels[0], count);
            direction.x = -100.0f - 100.0f * (f32)abs(firstIndex - secondIndex);
            direction.y = -400.0f - 100.0f * (f32)abs(firstIndex - secondIndex);
            direction.z = -200.0f - 100.0f * (f32)abs(firstIndex - secondIndex);
            gcPoseStartDirectedTranslation(&list->nodes[1]->posTarget, &position, action->duration, &direction);
            list->nodes[0]->index = secondIndex;
            list->nodes[1]->index = firstIndex;
            work->nodeCount = count;
            sflCardPlayMoveSound(action->duration);
            break;
        case 1:
            list = &action->list;
            secondIndex = list->nodes[0]->index;
            K_ASSERT(gSflCard != NULL, 0xbc);
            listWork = gSflCard;
            node = sflCardFindFreeNode();
            if (listWork->head == NULL)
            {
                node->next = NULL;
                node->prev = NULL;
                listWork->head = node;
                listWork->tail = node;
            }
            else
            {
                node->next = NULL;
                node->prev = listWork->tail;
                listWork->tail->next = node;
                listWork->tail = node;
            }
            node->flags |= SFL_NODE_ALLOCATED;
            node->flags |= SFL_NODE_STACK_NODE;
            node->flags |= SFL_NODE_STACK_FORMING;
            node->flags |= SFL_NODE_MOTION_PENDING;
            node->index = secondIndex;
            sflCardInitNodePose(node);
            RtQuatRotate(&rotation, &axis, 0.0f, rwCOMBINEREPLACE);
            gcPoseSetRotation(&node->rotMotion, &rotation);
            for (j = 0; j < (s32)list->count; j++)
            {
                child = list->nodes[j];
                child->owner = node;
                child->flags |= SFL_NODE_STACK_CHILD;
                child->index -= secondIndex;
            }
            K_ASSERT(work->rootCount < 6, 0x784);
            work->rootNodes[work->rootCount] = node;
            work->rootCount++;
            sflCardCollectLeafPos(node, panels, &panelCount);
            sflCardBuildPosition(&position.x, node->index, panels[0], count);
            gcPoseSetPosition(&node->posTarget, &position);
            for (j = 0; j < (s32)list->count; j++)
            {
                child = list->nodes[j];
                sflCardCollectLeafPos(child, panels, &panelCount);
                sflCardBuildPosition(&position.x, node->index, panels[0], count);
                gcPoseStartEaseOutTranslation(&child->posTarget, &position, action->duration);
            }
            for (scan = work->head; scan != NULL; scan = scan->next)
            {
                if ((scan->flags & SFL_NODE_STACK_CHILD) == 0 && secondIndex < (s32)scan->index)
                {
                    scan->index = scan->index - (list->count - 1);
                }
            }
            node->animTimer = 0;
            node->animDuration = action->duration;
            node->animKind = 0;
            node->flags |= SFL_NODE_TIMED_ANIMATION;
            work->nodeCount = count;
            sflCardPlayMoveSound(action->duration);
            break;
        case 2:
            owner = action->list.nodes[0];
            sflCardCollectChildNodes(owner, children, &childCount);
            sflCardExpandRootNode(owner);
            for (j = 0; j < childCount; j++)
            {
                child = children[j];
                sflCardCollectLeafPos(child, panels, &panelCount);
                sflCardBuildPosition(&position.x, child->index, panels[0], count);
                gcPoseStartEaseOutTranslation(&child->posTarget, &position, action->duration);
                child->animTimer = 0;
                child->animDuration = action->duration;
                child->animKind = 1;
                child->flags |= SFL_NODE_TIMED_ANIMATION;
            }
            sflCardPlayMoveSound(action->duration);
            break;
        }
    }
    nodeTotal = sflCardGetNodeCount();
    for (i = 0; i < nodeTotal; i++)
    {
        node = sflCardFindNodeByIndex(i);
        if ((node->flags & SFL_NODE_MOTION_PENDING) == 0)
        {
            sflCardCollectLeafPos(node, panels, &panelCount);
            sflCardBuildPosition(&position.x, node->index, panels[0], nodeTotal);
            gcPoseStartEaseOutTranslation(&node->posTarget, &position, work->speed);
        }
    }
    work->actionCount = 0;
    printf("speed: %d\n", work->speed);
    }
}
#pragma pop
// FUN_00257D00 sflCardBuildPosition
void sflCardBuildPosition(f32* output, u32 index, void* source, u32 count)
{
    f32 vector[2];
    f32 scale;

    vector[0] = pscCardSlotX(index, count);
    vector[1] = 184.0f;
    scale = pscModelPanelScale(source, 90.0f);
    pscModelScreenPosHalfPixel(source, vector, scale, output);
    output[1] += 100.0f;
}

// FUN_00257D90 sflCardBuildFixedPosition
void sflCardBuildFixedPosition(f32* output, void* source)
{
    f32 vector[2];
    f32 scale;

    vector[0] = 320.0f;
    vector[1] = 184.0f;
    scale = pscModelPanelScale(source, 200.0f);
    pscModelScreenPosHalfPixel(source, vector, scale, output);
    output[1] += 100.0f;
}

/* Debug print: 'dump' then, for every card node in list order, its slot index followed by c (leaf node), n (flag 8)
 * and a (pending action, flag 0x20) marks separated by commas. */
// FUN_00257E20
void sflCardDumpNodes(void)
{
    SflCardWork* work;
    SflCardNode* node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    printf("dump\n");
    for (node = work->head;
         node != NULL;
         node = sflCardNodeNext(node))
    {
        printf("%d", node->slotIndex);
        if ((node->flags & SFL_NODE_STACK_CHILD) != 0)
        {
            printf("c");
        }
        if ((node->flags & SFL_NODE_STACK_NODE) != 0)
        {
            printf("n");
        }
        if ((node->flags & SFL_NODE_MOTION_PENDING) != 0)
        {
            printf("a");
        }
        printf(",");
    }
    printf("\n\n");
}

#pragma push
#pragma opt_propagation off
/* Starts the 12-frame half turn of every card (rotation pose from pi to 0 about Y, animKind 2, animation flag 0x200),
 * then sets the busy bit and state 0. */
// FUN_00257F10
void sflCardPrepareNodes(void)
{
    // measured: opt_propagation off nd 5 -> 0.
    SflCardWork *work;
    s32 i;
    SflCardNode *node;
    SflCardNode *scan;

    if (BP_TEX_GLOBAL == NULL)
    {
        K_Assert("sfl_card.c", 0xbc);
    }
    work = (SflCardWork *)BP_TEX_GLOBAL;
    {
        RwV3d origin = {0.0f, 1.0f, 0.0f};

        for (i = 0; i < (s32)work->nodeCount; i++)
        {
            if (BP_TEX_GLOBAL == NULL)
            {
                K_Assert("sfl_card.c", 0xbc);
            }
            scan = ((SflCardWork *)BP_TEX_GLOBAL)->head;
            while (scan != NULL)
            {
                node = scan;
                if ((scan->flags & SFL_NODE_STACK_CHILD) == 0 &&
                    scan->index == (u32)i)
                {
                    break;
                }
                scan = scan->next;
            }
            if (scan == NULL)
            {
                K_Assert("sfl_card.c", 0x47a);
            }
            gcPoseStartRotation(&node->rotMotion,
                          &origin,
                          3.1415927f,
                          0.0f,
                          0xc);
            node->animTimer = 0;
            node->animDuration = 0xc;
            node->animKind = 2;
            node->flags |= SFL_NODE_TIMED_ANIMATION;
        }
    }
    work->flags |= SFL_CARD_FLAG_FACE_DOWN_PHASE;
    work->state = SFL_CARD_STATE_IDLE;
    work->flags |= SFL_CARD_FLAG_BUSY;
}
#pragma pop

/* W357 measured sflCardFindFreeNode: optimization_level 3 nd18/168B -> nd0/168B. */
// FUN_00258090
void sflCardRevealSelectedSilent(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    gSflCard->flags |= SFL_CARD_FLAG_SILENT_REVEAL;
    FUN_00258140();
}
// FUN_002580e0
void sflCardRevealSelected(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    gSflCard->flags &= ~(u32)SFL_CARD_FLAG_SILENT_REVEAL;
    FUN_00258140();
}

/* Starts the turn-over of the selected card (12-frame half turn about Y) and puts the card system in state 1, where
 * sflCardUpdate then turns the other cards and moves the selected one to the middle of the screen. */
// FUN_00258140
void sflCardStartReturnAnim(void)
{
    u32 selectedIndex;
    SflCardWork *work;
    SflCardNode *scan;
    SflCardNode *node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = (SflCardWork *)gSflCard;
    {
        RwV3d target = {0.0f, 1.0f, 0.0f};
        selectedIndex = work->selectedIndex;
        K_ASSERT(work != NULL, 0xbc);
        scan = ((SflCardWork *)gSflCard)->head;
        while (scan != NULL)
        {
            node = scan;
            if ((scan->flags & SFL_NODE_STACK_CHILD) == 0 && scan->index == selectedIndex)
            {
                break;
            }
            scan = scan->next;
        }
        K_ASSERT(scan != NULL, 0x47a);
        gcPoseStartRotation(&node->rotMotion, &target, 0.0f, 3.1415927f, 0xc);
        node->animTimer = 0;
        node->animDuration = 0xc;
        node->animKind = 3;
        node->flags |= SFL_NODE_TIMED_ANIMATION;
        work->flags |= SFL_CARD_FLAG_BUSY;
        work->state = SFL_CARD_STATE_REVEAL;
        work->subState = 0;
        work->flags &= ~2;
    }
}

/* Retail queueing performs its root census and action-record writes inline. */
/* W310 measured: opt_common_subs off nd434->407, object 668/672; reset nd434. */
// FUN_002582b0
u32 sflCardIsBusy(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    return gSflCard->flags & SFL_CARD_FLAG_BUSY;
}
#pragma opt_loop_invariants on
/* Resets every card node in use: stops the effect of cursed cards (mdlEffectDestroy), unregisters the node's pose
 * controllers and releases the card textures (sflCardReleaseStreams). */
// FUN_00258300
void sflCardResetAllNodes(void)
{
    s32 i;
    u32 flags;
    SflCardWork *work;
    SflCardNode *node;
    s32 j;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = (SflCardWork *)gSflCard;
    for (i = 0; i < 0x10; i++)
    {
        node = &work->nodes[i];
        flags = node->flags;
        if ((~flags & 4) == 0)
        {
            if ((flags & 0x100) != 0)
            {
                if ((flags & 0x80) != 0)
                {
                    mdlEffectDestroy(node->effectHandle);
                }
                gcPoseUnregister(&node->posSum);
                gcPoseUnregister(&node->posTarget);
                gcPoseUnregister(&node->posRandom);
                gcPoseUnregister(&node->rotSum);
                gcPoseUnregister(&node->rotMotion);
                gcPoseUnregister(&node->rotRandom);
            }
            node->flags &= ~0x100;
        }
    }
    sflCardReleaseStreams();
    work->nodeCount = 0;
    work->rootCount = 0;
    work->head = NULL;
    work->tail = NULL;
    work->actionCount = 0;
    for (j = 0; j < 0x10; j++)
    {
        node = &work->nodes[j];
        node->flags = 0;
        node->slotIndex = j;
    }
}
#pragma opt_loop_invariants reset
// FUN_00258490
void sflCardConfirmSelection(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    gSflCard->flags |= SFL_CARD_FLAG_SELECTION_CONFIRMED;
}

// FUN_002584e0
void sflCardSetSpeed(u32 speed)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    ((SflCardWork *)gSflCard)->speed = speed;
}

// FUN_00258540
void sflCardSetNodePos(u32 index, RwV3d *outPos)
{
    SflCardNode *scan;
    SflCardNode *node;

    K_ASSERT(gSflCard != NULL, 0xbc);
    K_ASSERT(gSflCard != NULL, 0xbc);
    scan = ((SflCardWork *)gSflCard)->head;
    while (scan != NULL)
    {
        node = scan;
        if ((scan->flags & SFL_NODE_STACK_CHILD) == 0 && scan->index == index)
        {
            break;
        }
        scan = scan->next;
    }
    K_ASSERT(scan != NULL, 0x47a);
    gcPoseGetPosition(&node->posSum, outPos);
}

#pragma push
#pragma opt_propagation off
/* Prepares a card node for display: builds its panel for the card type (persona, suit or blank), applies the
 * level-locked and range-card marks, sets scale 10, the slot position for the current card count and the 180-degree
 * turn, attaches the tile mesh, creates the position and rotation pose controllers and, for a cursed card, its
 * effect. */
// FUN_00258630
void sflCardInitNodePose(SflCardNode *node)
{
    // measured: opt_propagation off nd 5 -> 0.
    u32 flags;
    SflCardNode *scan;
    s32 count;
    SflCardDrawFrame local;
    f32 frame;
    u64 originPair;
    f32 originZ;


    originPair = sSflCardDrawFrameOriginInit[0];
    originZ = DAT_0068eab8[0];
    *(u64 *)local.origin = originPair;
    local.origin[2] = originZ;
    flags = node->flags;
    node->flags = flags | 0x100;
    if ((~(flags | 0x100) & 8) != 0)
    {
        switch (node->header.type)
        {
        case SFL_CARD_SUIT:
            func_0020a800(&node->panel);
            pscModelSetSuitSpriteId(&node->panel, node->header.data.blank.majorId, node->header.data.blank.minorId);
            break;
        case SFL_CARD_PERSONA:
            func_00209f00(&node->panel);
            pscModelSetPersonaSpriteId(&node->panel, node->header.data.card.id);
            if ((node->flags & SFL_NODE_LEVEL_LOCKED) != 0)
            {
                pscModelSetPersonaSpriteLocked(&node->panel);
            }
            if ((node->flags & SFL_NODE_RANGE_CARD_MARK) != 0)
            {
                pscModelSetPersonaSpriteRange(&node->panel);
            }
            break;
        case SFL_CARD_BLANK:
            func_0020ab30(&node->panel);
            break;
        default:
            K_ASSERT(0, 0x8de);
            break;
        }

        local.scale[0] = 10.0f;
        local.scale[1] = 10.0f;
        local.scale[2] = 10.0f;
        pscModelSetAxisScale(&node->panel, local.scale);

        K_ASSERT(gSflCard != NULL, 0xbc);
        count = 0;
        for (scan = ((SflCardWork *)gSflCard)->head;
             scan != NULL;
             scan = scan->next)
        {
            if ((scan->flags & SFL_NODE_STACK_CHILD) == 0)
            {
                count++;
            }
        }

        local.frame_offset = pscCardSlotX(node->index, count);
        local.frame_const = 184.0f;
        frame = pscModelPanelScale(&node->panel, 90.0f);
        pscModelScreenPosHalfPixel(&node->panel, &local.frame_offset, frame, local.rect);
        local.rect[1] += 100.0f;
        pscModelSetSpritePosition(&node->panel, local.rect);

        local.rotation[0] = 0.0f;
        local.rotation[1] = 1.0f;
        local.rotation[2] = 0.0f;
        FUN_004bdde0(180.0f, &node->panel.rotation, local.rotation, 0);
        pscModelSetSpriteMesh(&node->panel, &node->tileMesh);
    }

    gcPoseSetTranslationPositionMode(&node->posTarget);
    gcPoseSetPosition(&node->posTarget, local.rect);
    gcPoseRegister(&node->posTarget);
    gcPoseStart(&node->posTarget);
    gcPoseSetRandomPositionMode(&node->posRandom);
    gcPoseSetRandomPositionParams(&node->posRandom, 3.0f, 0x3c, 6.0f);
    gcPoseRegister(&node->posRandom);
    gcPoseStart(&node->posRandom);
    gcPoseSetCompositePositionMode(&node->posSum);
    func_002503f0(&node->posSum, 0, &node->posTarget);
    func_002503f0(&node->posSum, 1, &node->posRandom);
    gcPoseRegister(&node->posSum);
    gcPoseStart(&node->posSum);
    gcPoseSetMotionRotationMode(&node->rotMotion);
    FUN_004bdde0(180.0f, &local.transformed, local.origin, 0);
    gcPoseSetRotation(&node->rotMotion, &local.transformed);
    gcPoseRegister(&node->rotMotion);
    gcPoseStart(&node->rotMotion);
    gcPoseSetRandomRotationMode(&node->rotRandom);
    gcPoseRegister(&node->rotRandom);
    gcPoseStart(&node->rotRandom);
    gcPoseSetCompositeRotationMode(&node->rotSum);
    gcPoseRegister(&node->rotSum);
    gcPoseStart(&node->rotSum);
    gcPoseSetCompositeRotationSource(&node->rotSum, 0, &node->rotMotion);
    gcPoseSetCompositeRotationSource(&node->rotSum, 1, &node->rotRandom);
    if ((node->flags & SFL_NODE_CURSED) != 0)
    {
        node->effectHandle = mdlEffectCreateFromResource(func_0020e710(0));
        node->fadeAlpha = 0x100;
    }
    node->alpha = 0x100;
}
#pragma pop
// FUN_00258A50
void sflCardSkipShuffle(void)
{
    SflCardWork* work;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
    work->timer = 0;
    work->cursorIndex = 0;
    work->state = SFL_CARD_STATE_SKIP;
    work->flags |= SFL_CARD_FLAG_BUSY;
    work->flags |= SFL_CARD_FLAG_SKIPPING;
}

// FUN_00258af0
u32 sflCardIsSkipping(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    return gSflCard->flags & SFL_CARD_FLAG_SKIPPING;
}
/* Skip step of the shuffle: expands any stacked cards, draws a random order with RpRandom and moves each card to its
 * slot (pscCardSlotX, y 184) with the pose controllers. */
// FUN_00258B40
void sflCardShuffleCards(void)
{
    SflCardWork *work;
    SflCardNode *scan;
    SflCardNode *secondScan;
    u32 count;
    s32 iInit;
    s32 iAssign;
    u32 idxA;
    u32 idxB;
    u32 idxSwap;
    s32 swapValue;
    SflCardNode *matchedNode;
    SflCardNode *targetNode;
    s32 i;
    f32 panelScale;
    SflResultPanel *firstPanel;
    f32 scaleArg;
    SflCardNode *nodes[6];
    s32 indices[8];
    struct { f32 x; f32 y; f32 z; } transformed;
    struct { f32 x; f32 y; } origin;
    s32 leafCount;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;

    for (i = 0; i < (s32)work->rootCount; i++)
    {
        SflCardNode** root = &work->rootNodes[work->rootCount - 1U - (u32)i];
        sflCardExpandRootNode(*root);
    }

    iInit = 0;
    count = work->nodeCount;
    while (iInit < (s32)count)
    {
        indices[iInit] = iInit;
        iInit++;
    }

    count = 0x400;
    count = count + (RpRandom() & 0xf);
    for (i = 0; i < (s32)count; i++)
    {
        idxA = RpRandom();
        idxA = idxA % (s32)work->nodeCount;
        idxB = RpRandom();
        idxB = idxB % (s32)(work->nodeCount - 1);
        if ((s32)idxB >= (s32)idxA)
        {
            idxSwap = idxB + 1;
        }
        else
        {
            idxSwap = idxA;
            idxA = idxB;
        }
        swapValue = indices[idxA];
        indices[idxA] = indices[idxSwap];
        indices[idxSwap] = swapValue;
    }

    for (count = 0; (s32)count < (s32)work->nodeCount; count++)
    {
        K_ASSERT(gSflCard != NULL, 0xbc);
        for (scan = (gSflCard)->head;
             scan != NULL;
             scan = scan->next)
        {
            matchedNode = scan;
            if (((scan->flags & SFL_NODE_STACK_CHILD) == 0) && (scan->index == count))
            {
                break;
            }
        }
        K_ASSERT(scan != NULL, 0x47a);
        nodes[count] = matchedNode;
    }

    for (iAssign = 0; iAssign < (s32)work->nodeCount; iAssign++)
    {
        nodes[iAssign]->index = indices[iAssign];
    }

    work->flags &= ~0x10;

    for (count = 0; (s32)count < (s32)work->nodeCount; count++)
    {
        K_ASSERT(gSflCard != NULL, 0xbc);
        for (secondScan = (gSflCard)->head;
             secondScan != NULL;
             secondScan = secondScan->next)
        {
            targetNode = secondScan;
            if (((secondScan->flags & SFL_NODE_STACK_CHILD) == 0) && (secondScan->index == count))
            {
                break;
            }
        }
        K_ASSERT(secondScan != NULL, 0x47a);

        sflCardCollectLeaves(targetNode, nodes, &leafCount);
        origin.x = pscCardSlotX(targetNode->index, work->nodeCount);
        origin.y = 184.0f;
        firstPanel = &nodes[0]->panel;
        scaleArg = 90.0f;
        panelScale = pscModelPanelScale(firstPanel, scaleArg);
        pscModelScreenPosHalfPixel(&nodes[0]->panel, (const f32 *)&origin, panelScale, &transformed);
        transformed.y += 100.0f;

        gcPoseStopTranslation(&targetNode->posTarget);
        gcPoseSetPosition(&targetNode->posTarget, &transformed);
        gcPoseStopMotion(&targetNode->rotMotion);
        func_0024f410(&targetNode->posRandom);
        gcPoseSampleRandomRotation(&targetNode->rotRandom);
        gcPoseSetRandomPositionScale(&targetNode->posRandom, 1.0f);
        gcPoseSetRandomRotationScale(&targetNode->rotRandom, 1.0f);
    }
}

/* Replaces a stack (root) node by its child nodes: the children take the root's index and position, later cards shift
 * by childCount - 1, the root is unlinked and destroyed. */
// FUN_00258F80
void sflCardExpandRootNode(SflCardNode *node)
{
    SflCardWork *work;
    SflCardNode *scan;
    SflCardWork *listWork;
    s32 i;
    SflCardNode *children[8];
    RwV3d pos;
    s32 childCount;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    sflCardCollectChildNodes(node, children, &childCount);

    for (scan = work->head; scan != NULL; scan = scan->next)
    {
        if (((scan->flags & SFL_NODE_STACK_CHILD) == 0) && ((s32)scan->index > (s32)node->index))
        {
            scan->index = scan->index + (childCount - 1);
        }
    }

    for (i = 0; i < childCount; i++)
    {
        scan = children[i];
        scan->flags &= ~2;
        scan->index = scan->index + node->index;
        gcPoseGetPosition(&node->posTarget, &pos);
        gcPoseSetPosition(&scan->posTarget, &pos);
    }

    K_ASSERT(gSflCard != NULL, 0xbc);
    listWork = gSflCard;
    if (node->next != NULL)
    {
        node->next->prev = node->prev;
    }
    if (node->prev != NULL)
    {
        node->prev->next = node->next;
    }
    if (listWork->head == node)
    {
        listWork->head = node->next;
    }
    if (listWork->tail == node)
    {
        listWork->tail = node->prev;
    }

    sflCardDestroyNode(node);
    node->flags &= ~4;
    work->nodeCount = (childCount - 1) + work->nodeCount;
}

/* W357 debt: sflCardUpdateNode at honest -O2 is 2860B vs 2656B window
 * (nd2145), 204B over. optimization_level 3 measures 2516B/2656
 * (nd1915) and preserves link layout; real repair needs retail frame
 * comparison, ordered helper call census, and the ABS_f32 stub sweep. */
// Provisional name: either it does not draw (state / bookkeeping) or the shots missed it
// FUN_00259190
void sflCardCollectChildNodes(SflCardNode *owner, SflCardNode **outNodes, s32 *outCount)
{
    SflCardNode *scan;
    s32 count;

    K_ASSERT(gSflCard != NULL, 0xbc);
    count = 0;
    for (scan = (gSflCard)->head; scan != NULL; scan = scan->next)
    {
        if ((~scan->flags & 2) == 0 && scan->owner == owner)
        {
            outNodes[scan->index] = scan;
            count++;
        }
    }
    *outCount = count;
}
// FUN_00259250
void sflCardStartIntro(void)
{
    SflCardWork* work;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    work->timer = 0;
    work->flags |= SFL_CARD_FLAG_BUSY;
    work->state = SFL_CARD_STATE_INTRO;
    work->flags |= SFL_CARD_FLAG_INTRO;
}

// FUN_002592c0
u32 sflCardIsIntroPlaying(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    return gSflCard->flags & SFL_CARD_FLAG_INTRO;
}

/*
 * Retail offsets 0x9ec-0xbc4 count unowned roots, locate each by index, and redraw leaves.
 */
/* W310 measured: opt_loop_invariants on nd2267->2266, object 2908/3024; reset nd2267. */
// FUN_00259310
void sflCardStartExit(void)
{
    SflCardWork* work;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    work->timer = 0;
    work->flags |= SFL_CARD_FLAG_BUSY;
    work->state = SFL_CARD_STATE_EXIT;
    work->flags |= SFL_CARD_FLAG_EXIT;
}


// FUN_00259380
u32 sflCardIsExiting(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    return gSflCard->flags & SFL_CARD_FLAG_EXIT;
}

/* Releases the card textures of every node in use whose flag 8 is clear (persona cards by id, suit cards by suit and
 * rank) and clears the streams-requested bit. */
// FUN_002593D0
void sflCardReleaseStreams(void)
{
    SflCardWork *work;
    SflCardNode *node;
    s32 i;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    for (i = 0; i < 0x10; i++)
    {
        node = &work->nodes[i];
        if ((~node->flags & 4) != 0 || (node->flags & SFL_NODE_STACK_NODE) != 0)
        {
            continue;
        }
        switch (node->header.type)
        {
        case SFL_CARD_PERSONA:
            gcResReleasePersonaCardTexture(node->header.data.card.id);
            break;
        case SFL_CARD_SUIT:
            gcResReleaseSuitCardTexture(node->header.data.blank.majorId, node->header.data.blank.minorId);
            break;
        }
    }
    work->flags &= ~0x400;
}

// FUN_002594C0
void sflCardStartShuffleSpin(void)
{
    SflCardWork *work;
    u32 rng;

    K_ASSERT(gSflCard != NULL, 0xbc);
    work = gSflCard;
    {
        RwV3d target = {0.0f, 1.0f, 0.0f};
        rng = RpRandom();
        work->shuffleTargetIndex = rng % work->nodeCount;
        gcPoseStartRotation(&work->globalRotPose, &target, 3.1415927f, 9.424778f, 0x5a);
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 2, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_LONG);
        work->timer = 0;
        work->flags |= SFL_CARD_FLAG_BUSY;
        work->state = SFL_CARD_STATE_SPIN;
        work->flags |= SFL_CARD_FLAG_LAST_CHANCE_SPIN;
    }
}

// Provisional name: either it does not draw (state / bookkeeping) or the shots missed it
// FUN_002595c0
u32 sflCardIsShuffleSpinning(void)
{
    K_ASSERT(gSflCard != NULL, 0xbc);
    return (gSflCard)->flags & SFL_CARD_FLAG_LAST_CHANCE_SPIN;
}
/*
 * The command-panel work area lives in the same GP slot used by bcm_panel.c.
 */



/* Recovered battle-misc support prelude */































/* Recovered battle-misc harvest: 0x00259850-0x00259850 */
#pragma schedule on
#pragma opt_common_subs reset
#pragma opt_common_subs reset
