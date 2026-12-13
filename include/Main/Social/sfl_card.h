#ifndef SFL_CARD_H
#define SFL_CARD_H

#include "Main/Battle/Cmd/gc_pose.h"
#include "Main/Social/gc_model.h"
#include "Main/Social/sfl_result.h"
#include "Utils.h"

typedef struct SflCardNode
{
    u32 flags;                          // 0x0000
    SflResultEntryHeader header;        // 0x0004. header.type: 0=persona, 1=suit (Minor Arcana), 2=blank; stack membership is a node flag (SFL_NODE_STACK_*), not a card type
    u32 index;                          // 0x0010
    u32 slotIndex;                      // 0x0014
    SflResultPanel panel;               // 0x0018
    PanelTileMesh tileMesh;             // 0x0618. sflCardUpdate sets tileMesh.lightPosition (the orbiting light) of every leaf each frame
    struct SflCardNode *prev;           // 0x0fc0
    struct SflCardNode *next;           // 0x0fc4
    struct SflCardNode *owner;          // 0x0fc8
    GcPosePositionController posSum;    // 0x0fcc
    GcPosePositionController posRandom; // 0x1030
    GcPosePositionController posTarget; // 0x1094
    GcPoseController rotSum;            // 0x10f8
    GcPoseController rotMotion;         // 0x1168
    GcPoseController rotRandom;         // 0x11d8
    void *effectHandle;                 // 0x1248
    u32 animKind;                       // 0x124c
    s32 animTimer;                      // 0x1250
    s32 animDuration;                   // 0x1254
    s32 fadeTimer;                      // 0x1258
    s32 fadeAlpha;                      // 0x125c
    s32 alpha;                          // 0x1260
} SflCardNode;

typedef char SflCardNode_size_must_be_0x1264[
    sizeof(SflCardNode) == 0x1264 ? 1 : -1];

typedef struct SflCardNodeList
{
    SflCardNode *nodes[6];              // 0x00
    u32 count;                          // 0x18
} SflCardNodeList;

typedef struct SflCardAction
{
    u32 type;                           // 0x00
    u32 duration;                       // 0x04
    SflCardNodeList list;               // 0x08
} SflCardAction;

typedef char SflCardAction_size_must_be_0x24[
    sizeof(SflCardAction) == 0x24 ? 1 : -1];

typedef struct SflCardWork
{
    u32 flags;                          // 0x00000
    SflCardNode nodes[16];              // 0x00004
    u8 pad_0x12644[0x18];               // 0x12644
    SflCardNode *head;                  // 0x1265c
    SflCardNode *tail;                  // 0x12660
    SflCardNode *stackNodes[6];         // 0x12664. Newly formed stack nodes only (appended when a stack is made, removed by sflCardQueueOpenStack, expanded in reverse order by the skip); ordinary suit creation increments nodeCount instead
    u32 nodeCount;                      // 0x1267c
    s32 frameCounter;                   // 0x12680. Bumped every update
    s32 stackCount;                     // 0x12684. Entries of stackNodes (signed); not the top-level cardinality, which sflCardCountRootNodes counts over all non-children
    SflCardAction actions[8];           // 0x12688
    u32 actionCount;                    // 0x127a8
    u32 selectedIndex;                  // 0x127ac
    u32 speed;                          // 0x127b0. Frames per card move, set by SFL_SCRIPT_SET_MOVE_FRAMES through sflCardSetSpeed (a smaller value is faster); queued moves use it directly, the shuffle derives its own timing, and sflCardShuffleNodes prints it as 'speed:%d'
    u32 shuffleStep;                    // 0x127b4
    u32 shuffleTimer;                   // 0x127b8
    u32 shuffleOrder[6];                // 0x127bc. Visiting order picked by sflCardShuffleNodes
    GcPoseVectorController globalPosPose; // 0x127d4
    GcPoseController globalRotPose;     // 0x12800
    u32 state;                          // 0x12870
    u32 subState;                       // 0x12874
    u32 skipStep;                       // 0x12878. Step of the SFL_CARD_STATE_SKIP sequence: 0 six-frame fade down and shuffle, 1 five-frame delay, 2 six-frame fade up; not shuffleStep and not a selected slot
    s32 timer;                          // 0x1287c
    s32 fadeAlpha;                      // 0x12880. Screen fade alpha, 0..256
    u32 shuffleTargetIndex;             // 0x12884
    u32 shuffleDelay;                   // 0x12888. Frames between two cards leaving the deck
    u32 shuffleDuration;                // 0x1288c
    u8 scriptBuffer[0x400];             // 0x12890. Command buffer of the shuffle script
} SflCardWork;

typedef char SflCardWork_size_must_be_0x12c90[
    sizeof(SflCardWork) == 0x12c90 ? 1 : -1];

extern SflCardWork *gSflCard; // 0x007ce354
void sflCardInit(SflCardWork *work);
void sflCardStartSelection(void);
void sflCardStopSelection(void);
void sflCardPrepareNodes(void);
void sflCardResetAllNodes(void);
void sflCardStartShuffleSpin(void);
void sflCardRequestNodeTextures(void);
u32 sflCardIsLoadPending(void);
void sflCardBeginRender(void);
SflCardNode *sflCardGetCurrentNode(void);
void sflCardEndRender(void);
void sflCardGetRootPosition(u32 index, RwV3d *outPos); /* position of the root (non stack child) node with this index; a standalone card counts as a root */
void sflCardShutdown(void);
u32 sflCardIsLevelLocked(const SflCardNode *node);
u32 sflCardIsCursed(const SflCardNode *node);
void sflCardStartExit(void);
u32 sflCardIsLastChanceSpinning(void);
SflCardNode *sflCardAddSuitNode(u32 suit, u32 rank);
SflCardNode *sflCardAddPersonaNode(u16 personaId);
void sflCardAddBlankNode(void);
void sflCardUpdate(void);
void sflCardSetLevelLocked(SflCardNode *node);
void sflCardSetCursed(SflCardNode *node);
void sflCardRevealSelectedSilent(void);
void sflCardRevealSelected(void);
u32 sflCardIsBusy(void);
void sflCardConfirmSelection(void);
u32 sflCardIsSkipping(void);
void sflCardSkipShuffle(void);
void sflCardStartIntro(void);
u32 sflCardIsIntroPlaying(void);
void sflCardInitNodePose(SflCardNode *node);
void sflCardExpandRootNode(SflCardNode *node);
void sflCardCollectChildNodes(SflCardNode *owner, SflCardNode **outNodes, s32 *outCount);
void sflCardShuffleNodes(void);
void sflCardApplyActions(void);
void sflCardDumpNodes(void);
void sflCardSetSpeed(u32 speed);

#endif /* SFL_CARD_H */
