#ifndef MT_EVTNODE_H
#define MT_EVTNODE_H

#include "type.h"
#include "rw/rwplcore.h"
#include "Event/mt_evtMessage.h"
#include "Scene/resrcManager.h"
#include "Event/mt_evtCutin.h"

typedef struct HCdvd HCdvd;
typedef struct BmdHeader BmdHeader;
typedef struct EvtMovieFile EvtMovieFile;
typedef struct EvtMovieSection EvtMovieSection;

// Bezier path of an event: a flag, the segment count and the control points. Segment n uses
// points[3n .. 3n+3], so a path of `segments` segments carries 3 * segments + 1 points (up to 8
// segments, 25 points). The same 0x130-byte block is the path the event menu edits (gEvtMenuPath),
// the one a child owns (EvtChildNode::ownedPath), the entries of the event file's block table
// (EvtSceneSource::blocks) and what the debug view draws. evtBezierPathToCurve turns it into the
// scene's MtSceneCurve, which keeps the segment count in byte 0 instead.
typedef struct EvtBezierPath
{
    u8 flag;           // 0x00: evtBezierPathToCurve only converts a path whose flag is 0
    u8 segments;       // 0x01
    u8 pad_02[2];      // 0x02
    RwV3d points[25];  // 0x04
} EvtBezierPath;

void evtBezierPathToCurve(const EvtBezierPath* source, MtSceneCurve* destination, s32 selectedIndex);
f32 evtDecodeMoveSpeed(s32 param);

// 0x30-byte block owned by a child (kind 10 path data, copied from EvtSceneSource.slightBlocks).
typedef struct EvtBlock30
{
    f32 data[0xc];
} EvtBlock30;


// Custom-event data reached through EvtEventWork::customData; the sound layer mixes the
// 0x40-byte parameter table at 0x120.
typedef struct EvtCustomSoundData
{
    u8 unused0000[0x120];                 // 0x0000. unused: filled whole by file-record, never read
    u32 table[0x10];     // 0x120
} EvtCustomSoundData;

typedef struct EvtNode EvtNode;
typedef struct KwlnTask KwlnTask;

// Eight bytes copied as a unit (child area <-> menu clipboard). evtChildNodeCompFlagHolds reads them as the
// condition that gates a child: `source` 0 is always true, 1 compares `expected` with the value
// that evtGetCutFlag returns for `key`, 2 tests the flag `key` plus the `bank` offset (0, 0x400, 0x1000).
// The type keeps its old name: the copying users are in files owned by other lanes.
typedef struct EvtShortQuad
{
    s16 key;       // 0x00
    s16 expected;  // 0x02
    s8 source;     // 0x04
    u8 unused0005;                        // 0x0005. unused: filled whole by file-record, never read
    u8 bank;       // 0x06
    u8 unused0007;                        // 0x0007. unused: filled whole by file-record, never read
} EvtShortQuad;
typedef struct EvtChildNode EvtChildNode;

// Payload of an EvtChildNode (0x28 bytes at child+0x10). The layout depends on the
// parent node's kind; every view below is one debug-menu commit handler's write
// set (named by that handler's retail address, EvtPayloadXXXXXXXX / hXXXXXXXX).
typedef struct EvtMessagePayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 operation;             // 0x04
    u8 unused0005;                        // 0x0005. unused: filled whole by payload-view, never read
    s8 displayType;           // 0x06. Display type of the runtime view: 1 takes the tutorial message path (it also checks the scene option), other values the normal one; the editor row NORMAL / TUTORIAL DISP. Not the provisional editor field
    u8 unused0007[0x21];                  // 0x0007. unused: filled whole by payload-view, never read
} EvtMessagePayload;

typedef struct EvtUnitPosChangeDPayload
{
    s8 kind;                  // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    s8 operation;             // 0x04
    s8 moveType;              // 0x05: MOVETYPE row: 0 = SPEED, 1 = LENGTH (the player only moves when it is 0)
    s16 speed;                // 0x06
    RwV3d position;           // 0x08
    s8 loop;                  // 0x14
    s8 ignoreStop;            // 0x15. When set the move forces its resource unpaused for the resource holds, even in mode 0 (editor field 4, MUSI STOP); does not suppress arbitrary stops or gate node updates
    s8 skipHeading;           // 0x16
    u8 unused0017;                        // 0x0017. unused: filled whole by payload-view, never read
    RwV3d secondary;           // 0x18
    s8 footstepEnable;         // 0x24: nonzero = the move also sets the unit's footsteps (ASIOTO USE)
    s8 footstepCueSlotMinusOne;         // 0x25: footstep stream minus 1 (the player adds 1; ASIOTO CHNO)
    s8 footstepPeriod;         // 0x26: footstep interval (ASIOTO KANKAKU)
    s8 footstepDelay;          // 0x27: footstep wait (ASIOTO WAIT)
} EvtUnitPosChangeDPayload;

typedef struct EvtUnitKubiPayload
{
    s8 kind;                  // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    s8 operation;             // 0x04
    s8 mode;                  // 0x05
    u8 unused0006[2];                     // 0x0006. unused: filled whole by payload-view, never read
    RwV3d aimAngles;          // 0x08. Rotation fed to 3b79a0 (zero translation, matrix.at as the look direction, blend handled separately): the first two floats are the aim angles the editor edits, the stored Z is ignored; not a world-space point or a resource
    u8 unused0014[0x14];                  // 0x0014. unused: filled whole by payload-view, never read
} EvtUnitKubiPayload;

typedef struct EvtUnitPosChangePayload
{
    s8 kind;                  // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    s8 operation;             // 0x04
    s8 speed;                 // 0x05
    s16 targetId;             // 0x06
    u8 unused0008[0x20];                  // 0x0008. unused: filled whole by payload-view, never read
} EvtUnitPosChangePayload;

typedef struct EvtUnitModelAttachPayload
{
    s8 kind;                  // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    s8 operation;             // 0x04
    s8 slot;                  // 0x05
    s8 index;                 // 0x06
    u8 unused0007;                        // 0x0007. unused: filled whole by payload-view, never read
    u32 attachPosId;          // 0x08. Helper-point (attachment position) ID: the key of mdlGetHelperMatrix (the editor writes the same offset as attachPosId)
    u8 unused000c[0x1c];                  // 0x000c. unused: filled whole by payload-view, never read
} EvtUnitModelAttachPayload;

typedef struct EvtCtlCamPayload
{
    u8 unused0000[2];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 operation;             // 0x02
    u8 unused0003;                        // 0x0003. unused: filled whole by payload-view, never read
    u16 followResId;          // 0x04. Resource the camera follows (stored by mt_sceneFunc.c with the follow distance)
    s16 followDistance;       // 0x06. Signed follow distance (the unsigned +14 / signed +16 words go to 3bb390); no unit verified
    RwV3d position;           // 0x08
    f32 rotationX;            // 0x14
    f32 rotationY;            // 0x18
    f32 fov;                  // 0x1c. Field of view (a float; no unverified unit)
    s8 mode;                  // 0x20
    u8 unused0021[7];                     // 0x0021. unused: filled whole by payload-view, never read
} EvtCtlCamPayload;

typedef struct EvtIconCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 iconNo;      // 0x04
    s8 type;      // 0x05
} EvtIconCommitPayload;

typedef struct EvtKomaCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s16 chara;     // 0x04
    s16 face;     // 0x06
    s16 fuku;     // 0x08
    s16 syurui;     // 0x0a
    s16 x;     // 0x0c
    s16 y;     // 0x0e
    s8 refType;      // 0x10
    u8 unused0011;                        // 0x0011. unused: filled whole by payload-view, never read
    s8 refNo;      // 0x12
} EvtKomaCommitPayload;

typedef struct EvtRandomJumpCommitPayload
{
    s8 probability0;      // 0x00
    s8 probability1;      // 0x01
    s8 probability2;      // 0x02
    s8 probability3;      // 0x03
    u8 unused0004[4];                     // 0x0004. unused: filled whole by payload-view, never read
    s16 jumpFrame0;     // 0x08
    s16 jumpFrame1;     // 0x0a
    s16 jumpFrame2;     // 0x0c
    s16 jumpFrame3;     // 0x0e
} EvtRandomJumpCommitPayload;

typedef struct EvtCondJumpCommitPayload
{
    s16 jumpKaze;     // 0x00
    s16 jumpKazegimi;     // 0x02
    s16 jumpHirou;     // 0x04
    s16 jumpTuujou;     // 0x06
    s16 jumpKoutyou;     // 0x08
    s16 jumpZekkoutyou;     // 0x0a
} EvtCondJumpCommitPayload;

typedef struct EvtAttachModelCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 attachMode;      // 0x04
    s8 bankNo;      // 0x05
    s8 modelIndex;      // 0x06
    u8 unused0007;                        // 0x0007. unused: filled whole by payload-view, never read
    u32 attachPosId;     // 0x08
} EvtAttachModelCommitPayload;

typedef struct EvtComuLvRandomJumpCommitPayload
{
    s16 jumpComuLv;     // 0x00
    s16 jumpElse;     // 0x02
} EvtComuLvRandomJumpCommitPayload;

typedef struct EvtCountJumpCommitPayload
{
    s8 counterNo;      // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    s8 threshold0;      // 0x04
    s8 threshold1;      // 0x05
    s8 threshold2;      // 0x06
    u8 unused0007;                        // 0x0007. unused: filled whole by payload-view, never read
    s16 jumpFrame0;     // 0x08
    s16 jumpFrame1;     // 0x0a
    s16 jumpFrame2;     // 0x0c
    s16 jumpFrame3;     // 0x0e
} EvtCountJumpCommitPayload;

typedef struct EvtHolidayJumpCommitPayload
{
    s16 jumpCanPromise;     // 0x00
    s16 jumpCannotPromise;     // 0x02
} EvtHolidayJumpCommitPayload;

typedef struct EvtPresentReceiveCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s16 jumpNotAccepted;     // 0x04
} EvtPresentReceiveCommitPayload;

typedef struct EvtFieldObjAnimCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 motionNo;      // 0x04
    s8 loopMode;      // 0x05
    s16 hokanNo;     // 0x06
    s16 offsetNo;     // 0x08
    s16 speed;     // 0x0a
} EvtFieldObjAnimCommitPayload;

typedef struct EvtSpuSeCommitPayload
{
    s8 seType;      // 0x00
    s8 channelNo;      // 0x01
    s8 setNumber;      // 0x02
    s8 seqNumber;      // 0x03
} EvtSpuSeCommitPayload;

typedef struct EvtParamUpDownCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 direction;      // 0x04
    s8 parameter;      // 0x05
    u8 unused0006[2];                     // 0x0006. unused: filled whole by payload-view, never read
    s8 amount40;      // 0x08
    s8 amount30;      // 0x09
    s8 amount20;      // 0x0a
    s8 amount10;      // 0x0b
} EvtParamUpDownCommitPayload;

typedef struct EvtCardEffectCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 cardEffectType;      // 0x04
    u8 unused0005[3];                     // 0x0005. unused: filled whole by payload-view, never read
    s8 socialLinkId;      // 0x08
} EvtCardEffectCommitPayload;

typedef struct EvtFunctionCurveCommitPayload
{
    u8 unused0000[0x20];                  // 0x0000. unused: filled whole by payload-view, never read
    s8 curveType;      // 0x20
} EvtFunctionCurveCommitPayload;

typedef struct EvtFootstepCommitPayload
{
    s8 operation;   // 0x00
    u8 unused0001[0x17];                  // 0x0001. unused: filled whole by payload-view, never read
    s8 rotFootstepEnable;      // 0x18
    s8 rotFootstepCueSlotMinusOne;      // 0x19
    s8 rotFootstepPeriod;      // 0x1a
    s8 rotFootstepDelay;      // 0x1b
    u8 unused001c[8];                     // 0x001c. unused: filled whole by payload-view, never read
    s8 moveFootstepEnable;      // 0x24
    s8 moveFootstepCueSlotMinusOne;      // 0x25
    s8 moveFootstepPeriod;      // 0x26
    s8 moveFootstepDelay;      // 0x27
} EvtFootstepCommitPayload;

typedef struct EvtJumpPayload
{
    s16 half00;     // 0x00
} EvtJumpPayload;

typedef struct EvtMessageCommitPayload
{
    s16 recordAndLocalFlag;     // 0x00
    u16 half02;     // 0x02
    u8 unused0004;                        // 0x0004. unused: filled whole by payload-view, never read
    s8 source;      // 0x05
    s8 displayType;      // 0x06
} EvtMessageCommitPayload;

// Sprite parameter payload edited by evtMenuEditSpriteChild: blend mode, screen position, colour, scale.
typedef struct EvtSpriteChildEditPayload
{
    u8 unused0000;                        // 0x0000. unused: filled whole by payload-view, never read
    s8 blendMode;   // 0x01: 0 SEMI, 1 ADD, 2 SUB
    u8 unused0002[2];                     // 0x0002. unused: filled whole by payload-view, never read
    s16 x;          // 0x04
    s16 y;          // 0x06
    u8 red;         // 0x08
    u8 green;       // 0x09
    u8 blue;        // 0x0a
    u8 alpha;       // 0x0b
    f32 scaleW;     // 0x0c
    f32 scaleH;     // 0x10
} EvtSpriteChildEditPayload;

typedef struct EvtKubiCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 byte04;      // 0x04
    s8 byte05;      // 0x05
    u8 unused0006[2];                     // 0x0006. unused: filled whole by payload-view, never read
    f32 float08;    // 0x08
    f32 float0c;    // 0x0c
    f32 float10;    // 0x10
} EvtKubiCommitPayload;

typedef struct EvtPayloadPaste
{
    u8 unused0000[0x20];                  // 0x0000. unused: filled whole by payload-view, never read
    u32 word20;     // 0x20
} EvtPayloadPaste;

// The position-change page packs its change type, speed index and target resource.
typedef union EvtPositionPageSelection /* packed: lw 0x16c(menu) and sw to the spill at 0x37ad7c/0x37ad80; lb .fields.changeType at 0x37ae18, lh .fields.resourceId at 0x37af18 (evtMenuPosChangeDrawRow) */
{
    u32 word;
    struct {
        s8 changeType;
        s8 speedIndex;
        u16 resourceId;
    } fields;
} EvtPositionPageSelection;

typedef struct EvtPosChangeCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    EvtPositionPageSelection positionSelection; // 0x04: change type, speed index and target resource the page edits (EvtEventWork.value16c)
} EvtPosChangeCommitPayload;

typedef struct EvtControlCameraCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    u32 packedCameraSelection;     // 0x04
    s16 viewLength;     // 0x08
} EvtControlCameraCommitPayload;

typedef struct EvtPresentGiveCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s16 jumpNoGift;     // 0x04
    s16 jumpSmallJoy;     // 0x06
    s16 jumpMidJoy;     // 0x08
    s16 jumpBigJoy;     // 0x0a
    u16 recipientResId;       // 0x0c: the recipient's resource id (set by the resource pick page)
    s16 recipientJoyMotionNo;     // 0x0e
    s16 nextMotionNo;     // 0x10
    u8 unused0012[2];                     // 0x0012. unused: filled whole by payload-view, never read
    s8 giftType;      // 0x14
} EvtPresentGiveCommitPayload;

typedef struct EvtCustomEventRowPayload
{
    s8 byte00;            // 0x00
} EvtCustomEventRowPayload;

// Common head of the child payloads that the tick handlers (evtUnitUpdateDisp and friends) read.
typedef struct EvtPayloadOp
{
    s8 operation;   // 0x00
    u8 unused0001;                        // 0x0001. unused: filled whole by payload-view, never read
    s16 half02;     // 0x02
    s8 arg04;       // 0x04
    s8 arg05;       // 0x05
    u8 unused0006[0x1a];                  // 0x0006. unused: filled whole by payload-view, never read
    u32 word20;     // 0x20: template value copied for kind-0x30 children (evtChildTemplatePaste)
} EvtPayloadOp;

// Scale-animation child payload (read by evtUnitUpdateScaleChange).
typedef struct EvtPayloadScale
{
    s8 operation;   // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    s16 duration;   // 0x04
    u8 unused0006[2];                     // 0x0006. unused: filled whole by payload-view, never read
    f32 scale;      // 0x08
} EvtPayloadScale;

// Opacity-animation child payload (read by evtUnitUpdateAlphaChange).
typedef struct EvtPayloadFade
{
    s8 operation;   // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    s16 duration;   // 0x04
    u8 unused0006[2];                     // 0x0006. unused: filled whole by payload-view, never read
    u8 target;      // 0x08
    s8 flag;        // 0x09
} EvtPayloadFade;

// Rotation-animation child payload (read by evtUnitUpdateRotChange).
typedef struct EvtPayloadAngle
{
    s8 operation;   // 0x00
    u8 unused0001[3];                     // 0x0001. unused: filled whole by payload-view, never read
    f32 angle;      // 0x04
    u8 unused0008[0xc];                   // 0x0008. unused: filled whole by payload-view, never read
    s16 duration;   // 0x14
    u8 unused0016[2];                     // 0x0016. unused: filled whole by payload-view, never read
    s8 footstepEnable;     // 0x18: nonzero = the rotation also sets the unit's footsteps (retail label ASIOTO USE)
    s8 footstepCueSlotMinusOne;     // 0x19: footstep stream minus 1 (the player adds 1; ASIOTO CHNO)
    s8 footstepPeriod;     // 0x1a: footstep interval (ASIOTO KANKAKU)
    s8 footstepDelay;      // 0x1b: footstep wait (ASIOTO WAIT)
} EvtPayloadAngle;

// Child payload of the kind-0x28 value nodes (evtMainUpdateRanJumpNodes): four halfword choices
// selected by the value evtPickWeightedIndex derives from the first four payload bytes.
typedef struct EvtPayloadChoices
{
    s8 operation;   // 0x00
    s8 arg01;       // 0x01
    s8 arg02;       // 0x02
    s8 arg03;       // 0x03
    s8 arg04;       // 0x04
    s8 arg05;       // 0x05
    u16 half06;     // 0x06
    s16 first;      // 0x08
    s16 second;     // 0x0a
    s16 third;      // 0x0c
    s16 fourth;     // 0x0e
} EvtPayloadChoices;
typedef char EvtPayloadChoicesSizeCheck[(sizeof(EvtPayloadChoices) == 0x10) ? 1 : -1];

// Child payload of the kind-0x25 placement nodes (evtMainUpdateP3EffNodes). The operation byte
// selects whether the 0x04 slot holds a position or the fade length (it is not a colour parameter).
typedef struct EvtPayloadPlacement
{
    s8 operation;     // 0x00
    s8 slotIndex;     // 0x01
    union /* tagged: operation */ /* packed: lh .entry at 0x365e9c; lb .mode at 0x365dc0 and .flag at 0x365dc4 (evtMainUpdateP3EffNodes) */
    {
        s16 moveFramesOrAlpha;    // 0x02: both bytes at once; the signed halfword is the move and rotation duration of the move operation, the low byte the alpha of the fade (operation 1)
        struct
        {
            s8 effectEntryIndex;  // 0x02: the CREATE byte that indexes the effect entry table (mt_misc.c)
            s8 flag;  // 0x03
        };
    };
    union /* tagged: operation */
    {
        RwV3d position; // 0x04
        s16 fadeFrames; // 0x04: length in frames of the fade (E080_001.PM2 frame 32: payload 0302ff005401 = slot 2, alpha 255, 340 frames)
    };
    RwV3d rotation;     // 0x10: the placement rotation on creation and the rotation target of a move
} EvtPayloadPlacement;

// Child payload as the child search (evtUnitFindMotionChild) reads it: a value mode byte at 0x12
// selects between the literal at 0x04 and a lookup keyed by the byte at 0x05.
typedef struct EvtPayloadSelect
{
    s8 operation;   // 0x00
    u8 unused0001;                        // 0x0001. unused: filled whole by payload-view, never read
    s16 half02;     // 0x02
    s8 arg04;       // 0x04: literal value when mode is 0
    s8 arg05;       // 0x05: lookup key when mode is 1
    u8 unused0006[0xc];                   // 0x0006. unused: filled whole by payload-view, never read
    s8 mode;        // 0x12
    u8 unused0013[0x15];                  // 0x0013. unused: filled whole by payload-view, never read
} EvtPayloadSelect;

// Three signed halfwords at +8 (read by evtMainUpdateBustUpNodes).
typedef struct EvtPayloadTrio
{
    s8 operation;   // 0x00
    u8 unused0001[7];                     // 0x0001. unused: filled whole by payload-view, never read
    s16 first;      // 0x08
    s16 second;     // 0x0a
    s16 third;      // 0x0c
} EvtPayloadTrio;

// Motion-slot playback command (evtUnitUpdateMotionChange): an animation request for the child's slot and an
// optional second one. Mode 0 holds animation ids, mode 1 holds keys that evtCutinGetSequencePair resolves.
typedef struct EvtPayloadMotion
{
    u8 unused0000[5];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 animation;          // 0x05
    s8 noLoop;             // 0x06
    s8 blendFrames;        // 0x07
    u8 unused0008[8];                     // 0x0008. unused: filled whole by payload-view, never read
    s16 startFrame;        // 0x10
    s8 mode;               // 0x12
    s8 hasSecond;          // 0x13: 1 requests a second animation
    s8 secondAnimation;    // 0x14
    s8 secondNoLoop;       // 0x15. The encoded flag of the second motion: the reader passes `< 1` as argument 5 (parallel to noLoop at 0x06); the local `secondLoop` is the decoded value
    s16 secondFrames;      // 0x16
    s16 speedPercent;      // 0x18
    s16 secondSpeedPercent; // 0x1a
} EvtPayloadMotion;

typedef struct EvtMotionChangeCommitPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    u32 word04;     // 0x04
    u8 unused0008[8];                     // 0x0008. unused: filled whole by payload-view, never read
    s16 half10;     // 0x10
    s8 byte12;      // 0x12
    s8 byte13;      // 0x13
    s8 byte14;      // 0x14
    s8 byte15;      // 0x15
    s16 half16;     // 0x16
    s16 half18;     // 0x18
    s16 half1a;     // 0x1a
} EvtMotionChangeCommitPayload;

/* Payload as the child builder (evtNodeCreateChild) leaves it. The parent kind selects which of
 * the overlapping slots the tick handlers read, so each word is a union of the views the
 * builder writes: the same 32 bits are a float for kinds 2/10/0x21 and a halfword or byte
 * for the rest. */
typedef struct EvtPayloadInit
{
    union /* tagged: EvtNode.kind */
    {
        u32 word00;               // 0x00
        s8 byte00;                // 0x00: kinds 3, 0x12, 0x14, 0x15, 0x1a: the first byte, negative for none
    };
    union /* tagged: EvtNode.kind */
    {
        f32 value04;              // 0x04
        u32 word04;               // 0x04
    };
    u32 word08;                   // 0x08
    u32 word0c;                   // 0x0c
    u32 word10;                   // 0x10
    u32 word14;                   // 0x14
    u32 word18;                   // 0x18
    u32 word1c;                   // 0x1c
    u32 word20;                   // 0x20
    u32 word24;                   // 0x24
} EvtPayloadInit;

typedef char EvtPayloadInitSizeCheck[(sizeof(EvtPayloadInit) == 0x28) ? 1 : -1];

/* The 0x20-byte staging copy the kind 0x18 branch of evtNodeCreateChild fills before it writes the
 * payload; the fields it reads back are sparse and out of order. */
typedef struct EvtPayloadCopy
{
    u32 word00;      // 0x00
    u32 word04;      // 0x04
    u8 byte08;       // 0x08
    u8 byte09;       // 0x09
    u8 byte0a;       // 0x0a
    u8 byte0b;       // 0x0b
    f32 value0c;     // 0x0c
    f32 value10;     // 0x10
    u32 word14;      // 0x14
    u32 word18;      // 0x18
    u32 word1c;      // 0x1c
} EvtPayloadCopy;

typedef char EvtPayloadCopySizeCheck[(sizeof(EvtPayloadCopy) == 0x20) ? 1 : -1];

typedef struct EvtPlaybackPayload
{
    s8 operation;       // 0x00
    u8 unused0001;                        // 0x0001. unused: filled whole by payload-view, never read
    u16 resourceId;     // 0x02
    s8 animation;       // 0x04: also the disable flag for operation 0
    s8 noLoop;          // 0x05
    s16 blendFrames;    // 0x06
    s16 startFrame;     // 0x08
    s16 speedPercent;   // 0x0a
} EvtPlaybackPayload;

// View read by the motion-change page (evtMenuAnimParamsDrawRow): the resource whose model is counted.
typedef struct EvtAnimParamsRowPayload
{
    u8 unused0000[2];                     // 0x0000. unused: filled whole by payload-view, never read
    u16 resourceId;    // 0x02
} EvtAnimParamsRowPayload;

// Custom-event command dispatched by evtCustomEventStart (node kind 0x29).
typedef struct EvtCustomPayload
{
    union { /* tagged: kind */
        s8 kind;
        // Read by evtEditShiftAuxiliaryFrames, which dispatches on lb at 0038c29c, then adjusts the packed
        // halfword for the kind-6 item reward (lh at 0038c2b8).
        s16 itemRewardCommand;
    };
    u8 pad[2];
    union { /* tagged: kind */
        u16 resourceId;
        // Kind 7: evtCustomEventUpdateAgeruPresentTask selects the destination frame by gift outcome.
        s16 giftTargetFrames[4];
    };
} EvtCustomPayload;

// Payload of kind 0 (STAGE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindStage
{
    u8 unused0000[0x2];                   // 0x0000. unused: filled whole by payload-view, never read
    s16 half02;                 // 0x02
} EvtPayloadKindStage;

// Payload of kind 1 (UNIT) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindUnit
{
    s8 mode;  // 0x00
    u8 pad_0001[0x1];
    s16 half02;  // 0x02
    union /* tagged: mode */
    {
        f32 float04Unit;  // 0x04
        s32 word04Unit;  // 0x04
        s16 half04Unit;  // 0x04
        s8 byte04Unit;  // 0x04
        struct { u8 pad_05b[0x1]; s8 byte05Unit; };  // 0x05
        struct { u8 pad_06h[0x2]; s16 half06Unit; };  // 0x06
        struct { u8 pad_06b[0x2]; s8 byte06Unit; };  // 0x06
        struct { u8 pad_07b[0x3]; s8 byte07Unit; };  // 0x07
        u8 raw_0004[0x4];
    };
    union /* tagged: mode */
    {
        f32 float08Unit;  // 0x08
        s32 word08Unit;  // 0x08
        s8 byte08Unit;  // 0x08
        u8 ubyte08Unit;  // 0x08
        struct { u8 pad_09b[0x1]; s8 byte09Unit; };  // 0x09
        u8 raw_0008[0x4];
    };
    union /* tagged: mode */
    {
        f32 float0cUnit;  // 0x0c
        s32 word0cUnit;  // 0x0c
        u8 raw_000c[0x4];
    };
    union /* tagged: mode */
    {
        f32 float10Unit;  // 0x10
        s32 word10Unit;  // 0x10
        s16 half10Unit;  // 0x10
        struct { u8 pad_12b[0x2]; s8 byte12Unit; };  // 0x12
        struct { u8 pad_13b[0x3]; s8 byte13Unit; };  // 0x13
        u8 raw_0010[0x4];
    };
    union /* tagged: mode */
    {
        s32 word14Unit;  // 0x14
        s16 half14Unit;  // 0x14
        s8 byte14Unit;  // 0x14
        struct { u8 pad_15b[0x1]; s8 byte15Unit; };  // 0x15
        struct { u8 pad_16h[0x2]; s16 half16Unit; };  // 0x16
        struct { u8 pad_16b[0x2]; s8 byte16Unit; };  // 0x16
        u8 raw_0014[0x4];
    };
    union /* tagged: mode */
    {
        f32 float18Unit;  // 0x18
        s32 word18Unit;  // 0x18
        s16 half18Unit;  // 0x18
        s8 byte18Unit;  // 0x18
        struct { u8 pad_19b[0x1]; s8 byte19Unit; };  // 0x19
        struct { u8 pad_1ah[0x2]; s16 half1aUnit; };  // 0x1a
        struct { u8 pad_1ab[0x2]; s8 byte1aUnit; };  // 0x1a
        struct { u8 pad_1bb[0x3]; s8 byte1bUnit; };  // 0x1b
        u8 raw_0018[0x4];
    };
    union /* tagged: mode */
    {
        f32 float1cUnit;  // 0x1c
        s32 word1cUnit;  // 0x1c
        u8 raw_001c[0x4];
    };
    u8 pad_0020[0x4];
    s8 byte24;  // 0x24
    s8 byte25;  // 0x25
    s8 byte26;  // 0x26
    s8 byte27;  // 0x27
} EvtPayloadKindUnit;

// Payload of kind 2 (CAMERA) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindCamera
{
    union /* tagged: fieldKind|gEvtFieldKinds|gEvtMenuLabelRows */
    {
        f32 float00Camera;       // 0x00
        struct { u8 pad_02h[0x2]; s16 half02Camera; };       // 0x02
        u8 raw_0000[0x4];
    };
    u8 unused0004[0x2];                   // 0x0004. unused: filled whole by payload-view, never read
    s16 half06;                 // 0x06
} EvtPayloadKindCamera;

// Payload of kind 3 (D3P) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindD3p
{
    s8 byte00;  // 0x00
    u8 unused0001[0x1];                   // 0x0001. unused: filled whole by payload-view, never read
    s16 half02;  // 0x02
    union /* tagged: kind */
    {
        s8 slotD3p[2];  // 0x04
        s8 byte04D3p;  // 0x04
        struct { u8 pad_05b[0x1]; s8 byte05D3p; };  // 0x05
        u8 raw_0004[0x2];
    };
    s16 half06;  // 0x06
    union /* tagged: kind */
    {
        s16 half08D3p;  // 0x08
        s8 byte08D3p;  // 0x08
        u8 raw_0008[0x2];
    };
} EvtPayloadKindD3p;

// Payload of kind 4 (MESSAGE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindMessage
{
    s16 half00;  // 0x00
    s16 half02;  // 0x02
    s8 byte04;  // 0x04
    s8 byte05;  // 0x05
    s8 byte06;  // 0x06
} EvtPayloadKindMessage;

// Payload of kind 5 (ADX_SE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindAdxSe
{
    s16 half00;  // 0x00
    s8 byte02;  // 0x02
    u8 unused0003[0x1];                   // 0x0003. unused: filled whole by payload-view, never read
    s16 half04;  // 0x04
} EvtPayloadKindAdxSe;

// Payload of kind 6 (FADE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindFade
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindFade;

// Payload of kind 7 (QUAKE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindQuake
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindQuake;

// Payload of kind 8 (BLUR) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindBlur
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
    s16 half04;                 // 0x04
} EvtPayloadKindBlur;

// Payload of kind 9 (LIGHT) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindLight
{
    s16 half00;  // 0x00
    s16 half02;  // 0x02
} EvtPayloadKindLight;

// Payload of kind 10 (SLIGHT) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindSlight
{
    f32 float00;  // 0x00
    f32 float04;  // 0x04
    s16 half08;  // 0x08
    s16 half0a;  // 0x0a
    s16 half0c;  // 0x0c
} EvtPayloadKindSlight;

// Payload of kind 11 (SFOG) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindSfog
{
    s16 half00;       // 0x00
    u8 unused0002[0x2];                   // 0x0002. unused: filled whole by payload-view, never read
} EvtPayloadKindSfog;

// Payload of kind 12 (FF) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindFf
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
    s32 word04;                 // 0x04
} EvtPayloadKindFf;

// Payload of kind 13 (BLUR2) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindBlur2
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindBlur2;

// Payload of kind 14 (MBLUR) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindMblur
{
    s16 half00;  // 0x00
    s16 half02;  // 0x02
    u8 unused0004[0x4];                   // 0x0004. unused: filled whole by payload-view, never read
    s16 half08;  // 0x08
} EvtPayloadKindMblur;

// Payload of kind 15 (DBLUR) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindDblur
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindDblur;

// Payload of kind 16 (FILTER) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindFilter
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02: slot number evtSaveWriteSectionTable numbers the kind's children with when it saves the event
} EvtPayloadKindFilter;

// Payload of kind 17 (MFILTER) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindMfilter
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindMfilter;

// Payload of kind 18 (BED) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindBed
{
    union /* tagged: kind */
    {
        s16 half00Bed;  // 0x00
        s8 byte00Bed;  // 0x00
        u8 raw_0000[0x2];
    };
    s16 half02;  // 0x02
    s8 byte04;  // 0x04
} EvtPayloadKindBed;

// Payload of kind 19 (ADX_BGM) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindAdxBgm
{
    s16 half00;  // 0x00
    s16 half02;  // 0x02
    s16 half04;  // 0x04
} EvtPayloadKindAdxBgm;

// Payload of kind 20 (MG1) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindMg1
{
    union /* tagged: fieldKind|gEvtFieldKinds|gEvtMenuLabelRows */
    {
        struct { u8 pad_01b[0x1]; s8 byte01Mg1; };       // 0x01
        struct { u8 pad_02h[0x2]; s16 half02Mg1; };       // 0x02
        u8 raw_0000[0x4];
    };
    u8 unused0004[0x4];                   // 0x0004. unused: filled whole by payload-view, never read
    s8 byte08;                 // 0x08
} EvtPayloadKindMg1;

// Payload of kind 21 (MG2) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindMg2
{
    s8 byte00;  // 0x00
    s8 byte01;  // 0x01
    s16 half02;  // 0x02
    s8 byte04;  // 0x04
    s8 byte05;  // 0x05
    s8 byte06;  // 0x06
    s8 byte07;  // 0x07
    s16 half08;  // 0x08
} EvtPayloadKindMg2;

// Payload of kind 22 (FBOKASI) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindFbokasi
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindFbokasi;

// Payload of kind 23 (RBLUR) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindRblur
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindRblur;

// Payload of kind 24 (TMX) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindTmx
{
    union /* tagged: kind */
    {
        s8 byte00Tmx;  // 0x00
        struct { u8 pad_01b[0x1]; s8 byte01Tmx; };  // 0x01
        u8 raw_0000[0x2];
    };
    u8 unused0002[0x2];                   // 0x0002. unused: filled whole by payload-view, never read
    s16 half04;  // 0x04
    s16 half06;  // 0x06
    s8 byte08;  // 0x08
    s8 byte09;  // 0x09
    s8 byte0a;  // 0x0a
    s8 byte0b;  // 0x0b
    f32 float0c;  // 0x0c
    f32 float10;  // 0x10
    s8 byte14;  // 0x14
} EvtPayloadKindTmx;

// Payload of kind 25 (RAIN) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindRain
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
    s16 half04;                 // 0x04
} EvtPayloadKindRain;

// Payload of kind 26 (EPL) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindEpl
{
    s8 byte00;  // 0x00
    u8 unused0001[0x1];                   // 0x0001. unused: filled whole by payload-view, never read
    s16 half02;  // 0x02
    s8 byte04;  // 0x04
    s8 byte05;  // 0x05
    s16 half06;  // 0x06
    s16 half08;  // 0x08
} EvtPayloadKindEpl;

// Payload of kind 27 (HBLUR) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindHblur
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02: slot number evtSaveWriteSectionTable numbers the kind's children with when it saves the event
} EvtPayloadKindHblur;

// Payload of kind 28 (PADACT) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindPadact
{
    s8 mode;  // 0x00
    u8 pad_0001[0x3];
    union /* tagged: mode */
    {
        s32 word04Padact;  // 0x04
        s16 half04Padact;  // 0x04
        struct { u8 pad_06h[0x2]; s16 half06Padact; };  // 0x06
        u8 raw_0004[0x4];
    };
    union /* tagged: mode */
    {
        s32 word08Padact;  // 0x08
        s16 half08Padact;  // 0x08
        struct { u8 pad_0ah[0x2]; s16 half0aPadact; };  // 0x0a
        u8 raw_0008[0x4];
    };
} EvtPayloadKindPadact;

// Payload of kind 29 (MOVIE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindMovie
{
    s16 half00;                 // 0x00
    u8 pad_0002[0x2];
    s8 byte04;                 // 0x04
} EvtPayloadKindMovie;

// Payload of kind 30 (TIMEI) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindTimei
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindTimei;

// Payload of kind 31 (RENDERTEX) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindRendertex
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindRendertex;

// Payload of kind 32 (BISTA) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindBista
{
    s16 half00;       // 0x00
    u8 unused0002[0x2];                   // 0x0002. unused: filled whole by payload-view, never read
} EvtPayloadKindBista;

// Payload of kind 33 (CTL CAM) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindCtlCam
{
    s16 half00;  // 0x00
    s8 byte02;  // 0x02
    u8 pad_0003[0x1];
    union /* tagged: kind */
    {
        s32 word04CtlCam;  // 0x04
        s16 half04CtlCam;  // 0x04
        u16 uhalf04CtlCam;  // 0x04
        struct { u8 pad_06h[0x2]; s16 half06CtlCam; };  // 0x06
        u8 raw_0004[0x4];
    };
    union /* tagged: kind */
    {
        f32 float08CtlCam;  // 0x08
        s32 word08CtlCam;  // 0x08
        u8 raw_0008[0x4];
    };
    f32 float0c;  // 0x0c
    f32 float10;  // 0x10
    f32 float14;  // 0x14
    union /* tagged: kind */
    {
        f32 float18CtlCam;  // 0x18
        s32 word18CtlCam;  // 0x18
        u8 raw_0018[0x4];
    };
    union /* tagged: kind */
    {
        f32 float1cCtlCam;  // 0x1c
        s32 word1cCtlCam;  // 0x1c
        u8 raw_001c[0x4];
    };
    union /* tagged: kind */
    {
        s32 word20CtlCam;  // 0x20
        s8 byte20CtlCam;  // 0x20
        u8 raw_0020[0x4];
    };
} EvtPayloadKindCtlCam;

// Payload of kind 34 (WAIT) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindWait
{
    s8 byte00;                 // 0x00
    u8 pad_0001[0x1];
    s16 half02;                 // 0x02
} EvtPayloadKindWait;

// Payload of kind 35 (B_UP) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindBUp
{
    s8 mode;  // 0x00
    s8 byte01;  // 0x01
    s16 half02;  // 0x02
    union /* tagged: mode */
    {
        s32 word04BUp;  // 0x04
        s16 half04BUp;  // 0x04
        s8 byte04BUp;  // 0x04
        struct { u8 pad_06h[0x2]; s16 half06BUp; };  // 0x06
        u8 raw_0004[0x4];
    };
    union /* tagged: mode */
    {
        s32 word08BUp;  // 0x08
        s16 half08BUp;  // 0x08
        struct { u8 pad_0ah[0x2]; s16 half0aBUp; };  // 0x0a
        u8 raw_0008[0x4];
    };
    s16 half0c;  // 0x0c
} EvtPayloadKindBUp;

// Payload of kind 36 (KOMA) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindKoma
{
    s8 byte00;  // 0x00
    s8 byte01;  // 0x01
    u8 pad_0002[0x2];
    s16 half04;  // 0x04
    s16 half06;  // 0x06
    s16 half08;  // 0x08
    s16 half0a;  // 0x0a
    s16 half0c;  // 0x0c
    s16 half0e;  // 0x0e
    s8 byte10;  // 0x10
    s8 byte11;  // 0x11
    s8 byte12;  // 0x12
} EvtPayloadKindKoma;

// Payload of kind 37 (P3EFF) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindP3eff
{
    union /* tagged: mode */
    {
        s8 mode;  // 0x00
        struct { u8 pad_01b[0x1]; s8 byte01P3eff; };  // 0x01
        u8 raw_0000[0x2];
    };
    union /* tagged: mode */
    {
        s16 half02P3eff;  // 0x02
        s8 byte02P3eff;  // 0x02
        u8 ubyte02P3eff;  // 0x02
        struct { u8 pad_03b[0x1]; s8 byte03P3eff; };  // 0x03
        u8 raw_0002[0x2];
    };
    union /* tagged: mode */
    {
        f32 float04P3eff;  // 0x04
        s32 word04P3eff;  // 0x04
        s16 half04P3eff;  // 0x04
        u8 raw_0004[0x4];
    };
    union /* tagged: mode */
    {
        f32 float08P3eff;  // 0x08
        s32 word08P3eff;  // 0x08
        u8 raw_0008[0x4];
    };
    union /* tagged: mode */
    {
        f32 float0cP3eff;  // 0x0c
        s32 word0cP3eff;  // 0x0c
        u8 raw_000c[0x4];
    };
    union /* tagged: mode */
    {
        f32 float10P3eff;  // 0x10
        s32 word10P3eff;  // 0x10
        u8 raw_0010[0x4];
    };
    union /* tagged: mode */
    {
        f32 float14P3eff;  // 0x14
        s32 word14P3eff;  // 0x14
        u8 raw_0014[0x4];
    };
    union /* tagged: mode */
    {
        f32 float18P3eff;  // 0x18
        s32 word18P3eff;  // 0x18
        u8 raw_0018[0x4];
    };
} EvtPayloadKindP3eff;

// Payload of kind 38 (JUMP) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindJump
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindJump;

// Payload of kind 39 (KEYFREE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindKeyfree
{
    s8 byte00;  // 0x00
    u8 unused0001[0x3];                   // 0x0001. unused: filled whole by payload-view, never read
    s16 half04;  // 0x04
} EvtPayloadKindKeyfree;

// Payload of kind 40 (RAN-JUMP) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindRanJump
{
    s8 byte00;                 // 0x00
    s8 byte01;                 // 0x01
    union /* tagged: fieldKind|gEvtFieldKinds|gEvtMenuLabelRows */
    {
        s8 byte02RanJump;       // 0x02
        struct { u8 pad_03b[0x1]; s8 byte03RanJump; };       // 0x03
        u8 raw_0002[0x2];
    };
    u8 pad_0004[0x4];
    s16 half08;                 // 0x08
    s16 half0a;                 // 0x0a
    s16 half0c;                 // 0x0c
    s16 half0e;                 // 0x0e
} EvtPayloadKindRanJump;

// Payload of kind 41 (C-EVENT) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindCEvent
{
    s8 mode;  // 0x00
    u8 pad_0001[0x3];
    union /* tagged: mode */
    {
        s32 word04CEvent;  // 0x04
        s16 half04CEvent;  // 0x04
        s8 byte04CEvent;  // 0x04
        struct { u8 pad_05b[0x1]; s8 byte05CEvent; };  // 0x05
        struct { u8 pad_06h[0x2]; s16 half06CEvent; };  // 0x06
        u8 raw_0004[0x4];
    };
    union /* tagged: mode */
    {
        s32 word08CEvent;  // 0x08
        s16 half08CEvent;  // 0x08
        s8 byte08CEvent;  // 0x08
        struct { u8 pad_09b[0x1]; s8 byte09CEvent; };  // 0x09
        struct { u8 pad_0ah[0x2]; s16 half0aCEvent; };  // 0x0a
        struct { u8 pad_0ab[0x2]; s8 byte0aCEvent; };  // 0x0a
        struct { u8 pad_0bb[0x3]; s8 byte0bCEvent; };  // 0x0b
        u8 raw_0008[0x4];
    };
    union /* tagged: mode */
    {
        s32 word0cCEvent;  // 0x0c
        s16 half0cCEvent;  // 0x0c
        struct { u8 pad_0eh[0x2]; s16 half0eCEvent; };  // 0x0e
        u8 raw_000c[0x4];
    };
    union /* tagged: mode */
    {
        s32 word10CEvent;  // 0x10
        s16 half10CEvent;  // 0x10
        u8 raw_0010[0x4];
    };
    union /* tagged: mode */
    {
        s32 word14CEvent;  // 0x14
        s8 byte14CEvent;  // 0x14
        u8 raw_0014[0x4];
    };
} EvtPayloadKindCEvent;

// Payload of kind 42 (COND-JUMP) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindCondJump
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
    s16 half04;                 // 0x04
    s16 half06;                 // 0x06
    s16 half08;                 // 0x08
    s16 half0a;                 // 0x0a
} EvtPayloadKindCondJump;

// Payload of kind 43 (COND-ON) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindCondOn
{
    s8 byte00;                 // 0x00
} EvtPayloadKindCondOn;

// Payload of kind 44 (COMULVJUMP) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindComulvjump
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindComulvjump;

// Payload of kind 45 (CNT-JUMP) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindCntJump
{
    s8 byte00;                 // 0x00
    u8 pad_0001[0x3];
    u8 ubyte04;                 // 0x04
    u8 ubyte05;                 // 0x05
    u8 ubyte06;                 // 0x06
    u8 pad_0007[0x1];
    s16 half08;                 // 0x08
    s16 half0a;                 // 0x0a
    s16 half0c;                 // 0x0c
    s16 half0e;                 // 0x0e
} EvtPayloadKindCntJump;

// Payload of kind 46 (HOLY-JUMP) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindHolyJump
{
    s16 half00;                 // 0x00
    s16 half02;                 // 0x02
} EvtPayloadKindHolyJump;

// Payload of kind 47 (FIELDOBJ) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindFieldobj
{
    s8 mode;  // 0x00
    u8 pad_0001[0x1];
    s16 half02;  // 0x02
    union /* tagged: mode */
    {
        s32 word04Fieldobj;  // 0x04
        s8 byte04Fieldobj;  // 0x04
        struct { u8 pad_05b[0x1]; s8 byte05Fieldobj; };  // 0x05
        struct { u8 pad_06h[0x2]; s16 half06Fieldobj; };  // 0x06
        u8 raw_0004[0x4];
    };
    union /* tagged: mode */
    {
        s32 word08Fieldobj;  // 0x08
        s16 half08Fieldobj;  // 0x08
        struct { u8 pad_0ah[0x2]; s16 half0aFieldobj; };  // 0x0a
        u8 raw_0008[0x4];
    };
} EvtPayloadKindFieldobj;

// Payload of kind 48 (PACK-UNIT) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindPackUnit
{
    s8 mode;  // 0x00
    u8 pad_0001[0x1];
    s16 half02;  // 0x02
    u8 raw_0004[0x4];
    u8 raw_0008[0x4];
    u8 unused000c[0x4];                   // 0x000c. unused: filled whole by payload-view, never read
    s16 half10;  // 0x10
    s8 byte12;  // 0x12
    s8 byte13;  // 0x13
    u8 raw_0014[0x2];
    u8 raw_0016[0x2];
    s16 half18;  // 0x18
    s16 half1a;  // 0x1a
    u8 unused001c[0x4];                   // 0x001c. unused: filled whole by payload-view, never read
    s8 byte20;  // 0x20
    s8 byte21;  // 0x21
} EvtPayloadKindPackUnit;

// Payload of kind 49 (FIELDEFF) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindFieldeff
{
    s8 mode;       // 0x00
    u8 pad_0001[0x1];
    s16 half02;                 // 0x02
    s8 byte04;                 // 0x04
} EvtPayloadKindFieldeff;

// Payload of kind 50 (SPU_SE) as the edit-page opener evtMenuChildListCommit reads it.
typedef struct EvtPayloadKindSpuSe
{
    s8 byte00;                 // 0x00
    s8 byte01;                 // 0x01
    s8 byte02;                 // 0x02
    s8 byte03;                 // 0x03
} EvtPayloadKindSpuSe;


// Payload of the gift event command (evtCustomEventUpdateAgeruPresentTask): the scene frame to jump to for each gift
// outcome and the resource and frames used for the character's reaction.
typedef struct EvtAgeruPresentPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s16 giftTargetFrames[4];  // 0x04: by outcome (0 = none, 1..3 = by the gift points)
    s16 resourceId;           // 0x0c
    s16 speakFrame;           // 0x0e
    s16 reactFrame;           // 0x10
    u8 unused0012[2];                     // 0x0012. unused: filled whole by payload-view, never read
    s8 lowLines;              // 0x14: nonzero selects the second set of reaction lines
} EvtAgeruPresentPayload;

// Payload of the two-timing event command (evtCustomEventUpdateUwakiHakkakuTask): the scene resource it starts on.
typedef struct EvtHiruSasoiPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s16 resourceId;   // 0x04: the hero's scene resource
} EvtHiruSasoiPayload;
typedef struct EvtUwakiHakkakuPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s16 resourceId;   // 0x04
} EvtUwakiHakkakuPayload;

// evtCustomEventUpdateParamUdTask stops on a zero amount. Stat writes require EVT_FLAG_PLAY_MODE
// (work->config[1] bit 3), independently of mode. Mode 0 requests message 0; other modes request 1.
typedef struct EvtParamUdPayload
{
    u8 unused0000[4];                     // 0x0000. unused: filled whole by payload-view, never read
    s8 mode;          // 0x04: 0 requires a positive amount and sets FLG_PARAM_UD_STAT_GAIN_REQUESTED; 1 rejects Persona stats, not social stats
    s8 stat;          // 0x05: 0 academics, 1 charm, 2 courage, 3..7 the hero Persona's stats
    u8 unused0006[2];                     // 0x0006. unused: filled whole by payload-view, never read
    s8 amounts[4];    // 0x08: by roll bucket (40%, 30%, 20%, 10%)
    s16 resourceId;   // 0x0c
} EvtParamUdPayload;

// One 32-bit payload word of an easing descriptor (kind 0x21 and the easing kinds 2 and 10), selected by the kind of the node the
// child belongs to: a float for the easing kinds, a word holding halfword and byte fields for the others (EvtPayloadInit).
// The paste in evtPasteControlCameraClipboard uses kind 0x21, so it moves the words as floats.
typedef union EvtEaseWord /* tagged: EvtNode.kind */
{
    f32 value;
    u32 word;
} EvtEaseWord;

typedef union EvtChildPayload /* tagged: EvtNode.kind|type */
{
    EvtEaseWord ctlCamPayloadWords[10];      // 0x00: easing descriptor words (kind 0x21)
    // Auxiliary frame fields read by the event timing editor for kinds 3,
    // 0x12, 0x14, 0x15, 0x1a, and 0x26. Zero marks an unset duration end.
    struct {
        s16 endFrame;
        s16 alternateEndFrame;
    } timing;
    EvtMotionChangeCommitPayload h00366eb0;
    EvtPayloadMotion slotPlay;
    EvtPayloadInit init;       // written by the child builder evtNodeCreateChild
    EvtPayloadOp op;
    EvtCustomPayload custom;
    EvtParamUdPayload h00399c40;
    EvtHiruSasoiPayload h00398530;
    EvtUwakiHakkakuPayload h0039b950;
    EvtAgeruPresentPayload h0039c440;
    EvtPayloadSelect select;
    EvtPayloadChoices choices;
    EvtPayloadPlacement placement;
    EvtPayloadTrio trio;
    EvtPayloadAngle angle;
    EvtPlaybackPayload playback;
    EvtPayloadFade fade;
    EvtPayloadScale scale;
    EvtKubiCommitPayload h00367ec0;
    EvtSpriteChildEditPayload h00372c40;
    EvtMessageCommitPayload h00368cb0;
    EvtCustomEventRowPayload h0037ff80;
    EvtPayloadPaste paste;
    EvtJumpPayload h00366330;
    EvtPosChangeCommitPayload h003670f0;
    EvtControlCameraCommitPayload h00367190;
    EvtPresentGiveCommitPayload h003688d0;
    EvtParamUpDownCommitPayload h003684d0;
    EvtCardEffectCommitPayload h00368a30;
    EvtFunctionCurveCommitPayload h00368710;
    EvtFootstepCommitPayload h00368b00;
    EvtMessagePayload h00365f80;
    EvtUnitPosChangeDPayload h00364b10;
    EvtUnitKubiPayload h00364e40;
    EvtUnitPosChangePayload h003646d0;
    EvtUnitModelAttachPayload h003650c0;
    EvtCtlCamPayload h003655f0;
    EvtIconCommitPayload h00367d70;
    EvtKomaCommitPayload h00367e00;
    EvtRandomJumpCommitPayload h00368020;
    EvtCondJumpCommitPayload h003682f0;
    EvtAttachModelCommitPayload h003683a0;
    EvtComuLvRandomJumpCommitPayload h00368440;
    EvtCountJumpCommitPayload h003685c0;
    EvtHolidayJumpCommitPayload h00368680;
    EvtPresentReceiveCommitPayload h003687b0;
    EvtFieldObjAnimCommitPayload h00368830;
    EvtSpuSeCommitPayload h00368c10;
    EvtAnimParamsRowPayload h00382f30;
    struct {
        f32 primary;
        f32 secondary;
    } motion;                    // kind 10 motion key scalars
    f32 words[10];             // file payload copied as ten 32-bit words
    EvtPayloadKindStage kindStage;
    EvtPayloadKindUnit kindUnit;
    EvtPayloadKindCamera kindCamera;
    EvtPayloadKindD3p kindD3p;
    EvtPayloadKindMessage kindMessage;
    EvtPayloadKindAdxSe kindAdxSe;
    EvtPayloadKindFade kindFade;
    EvtPayloadKindQuake kindQuake;
    EvtPayloadKindBlur kindBlur;
    EvtPayloadKindLight kindLight;
    EvtPayloadKindSlight kindSlight;
    EvtPayloadKindSfog kindSfog;
    EvtPayloadKindFf kindFf;
    EvtPayloadKindBlur2 kindBlur2;
    EvtPayloadKindMblur kindMblur;
    EvtPayloadKindDblur kindDblur;
    EvtPayloadKindFilter kindFilter;
    EvtPayloadKindMfilter kindMfilter;
    EvtPayloadKindBed kindBed;
    EvtPayloadKindAdxBgm kindAdxBgm;
    EvtPayloadKindMg1 kindMg1;
    EvtPayloadKindMg2 kindMg2;
    EvtPayloadKindFbokasi kindFbokasi;
    EvtPayloadKindRblur kindRblur;
    EvtPayloadKindTmx kindTmx;
    EvtPayloadKindRain kindRain;
    EvtPayloadKindEpl kindEpl;
    EvtPayloadKindHblur kindHblur;
    EvtPayloadKindPadact kindPadact;
    EvtPayloadKindMovie kindMovie;
    EvtPayloadKindTimei kindTimei;
    EvtPayloadKindRendertex kindRendertex;
    EvtPayloadKindBista kindBista;
    EvtPayloadKindCtlCam kindCtlCam;
    EvtPayloadKindWait kindWait;
    EvtPayloadKindBUp kindBUp;
    EvtPayloadKindKoma kindKoma;
    EvtPayloadKindP3eff kindP3eff;
    EvtPayloadKindJump kindJump;
    EvtPayloadKindKeyfree kindKeyfree;
    EvtPayloadKindRanJump kindRanJump;
    EvtPayloadKindCEvent kindCEvent;
    EvtPayloadKindCondJump kindCondJump;
    EvtPayloadKindCondOn kindCondOn;
    EvtPayloadKindComulvjump kindComulvjump;
    EvtPayloadKindCntJump kindCntJump;
    EvtPayloadKindHolyJump kindHolyJump;
    EvtPayloadKindFieldobj kindFieldobj;
    EvtPayloadKindPackUnit kindPackUnit;
    EvtPayloadKindFieldeff kindFieldeff;
    EvtPayloadKindSpuSe kindSpuSe;
    u8 raw[0x28];
} EvtChildPayload;

// Parameter block owned by a child of the light-burst page (written by evtMenuEditWindowCommit, consumed by evtLightBurstRelease).
typedef struct EvtChildBlock48
{
    f32 f00;                   // 0x00
    f32 f04;                   // 0x04
    f32 f08;                   // 0x08
    u8 pad_000c[4];              // 0x0c
    f32 f10;                   // 0x10
    f32 f14;                   // 0x14
    u8 pad_0018[8];              // 0x18
    f32 f20;                   // 0x20
    f32 f24;                   // 0x24
    f32 f28;                   // 0x28
} EvtChildBlock48;

// Child node of an EvtNode (0x54 bytes), linked through next/prev.
struct EvtChildNode
{
    u16 start;                 // 0x00: start frame, the list sort key
    u16 duration;                // 0x02
    s32 value;                 // 0x04: kind-dependent value, -1 on create; saved as EvtSceneRecord.value by evtSaveWriteRecords and restored by evtLoadSceneNodes (the editor also copies menu->choiceCursor into it); duration (0x02) is a different slot
    EvtShortQuad area;         // 0x08
    EvtChildPayload payload;   // 0x10
    s32 kind;                  // 0x38: parent node kind
    s32 pathIndex;             // 0x3c: path slot exported with this child
    EvtBezierPath* ownedPath;  // 0x40
    u8 pad_0044[4];              // 0x44
    void* ownedBlock48;        // 0x48. Typed as EvtChildBlock48 on the light-burst page (evtMenuEditWindowCommit), EvtBlock30 on the path pages
    EvtChildNode* next;        // 0x4c
    EvtChildNode* prev;        // 0x50
};

// Whether a child is active (evtChildNodeCompFlagHolds).
s32 evtChildNodeCompFlagHolds(EvtChildNode* child);

// 20-byte key record of a scene event file (EvtSceneSource.keys). Its content is copied into
// the kind 0x30 node that the key's slot created (EvtNode.key).
typedef struct EvtSceneKey
{
    u8 kind;                   // 0x00: node kind it applies to
    u8 slot;                   // 0x01: matched with the node's param04
    s16 sentinel;                // 0x02: always -1
    u8 pad_0004[2];              // 0x04
    s8 byte06;                 // 0x06
    s8 byte07;                 // 0x07: the node byte the scene writer reads with lb (EvtNode.byte23)
    u32 unused0008[3];                    // 0x0008. unused: filled whole by file-record, never read
} EvtSceneKey;
typedef char EvtSceneKeySizeCheck[(sizeof(EvtSceneKey) == 0x14) ? 1 : -1];

// Event script node (0x9c bytes), kept in EvtEventWork's list ordered by the
// per-kind priority table DAT_0069d590.
struct EvtNode
{
    s32 kind;                  // 0x00
    s32 slot;                  // 0x04
    s32 nameIndex;             // 0x08: index of the node's short name in EvtEventWork.shortNames (evtFindOrAddShortName); -1 on create
    u16 resTypeId;             // 0x0c: the scene resource id the node is bound to (type and id); the resource's own flags are copied to resFlags
    u8 pad_000e[6];              // 0x0e
    u32 word14;                // 0x14: cleared when a kind-0x23 node is reset
    u8 pad_0018[4];              // 0x18
    union
    {
        EvtSceneKey key;       // 0x1c: scene key record copied in by evtLoadPackUnitNodes
        struct
        {
            u8 raw_001c[4];      // 0x1c
            s16 frameOffset;   // 0x20: frame offset (retail label OFFSET) added to the start of this node's children
            s8 byte22;         // 0x22
            s8 byte23;         // 0x23
            u16 targetResourceId; // 0x24: model target when byte22 selects a resource
            u8 pad_0026[0xa];    // 0x26
        };
    };
    u8 pad_0030[4];              // 0x30
    s32 editFlag;              // 0x34: cleared when the sprite page closes
    Resrc* boundResource;      // 0x38
    RwV3d position;            // 0x3c
    RwV3d rotation;            // 0x48
    union
    {
        RwRGBA color;          // 0x54: copy of the bound model's color
        struct
        {
            u8 raw_0054[3];      // 0x54
            u8 colorParam;     // 0x57
        };
    };
    u32 resFlags;              // 0x58: the resource's flags when the node was bound
    u8 pad_005c[8];              // 0x5c
    s32 word64;                // 0x64
    s32 childCount;            // 0x68
    EvtChildNode* childHead;   // 0x6c
    EvtChildNode* childTail;   // 0x70
    EvtChildNode* motionChild[4]; // 0x74: child that last played in each model animation slot
    u8 pad_0084[0x10];           // 0x84
    EvtNode* next;             // 0x94
    EvtNode* prev;             // 0x98
};

typedef char EvtNodeSizeCheck[(sizeof(EvtNode) == 0x9c) ? 1 : -1];

// 16-byte record of the packed table used by format 4. Only the first eight payload bytes are
// stored; the loaders still read the same payload fields as for EvtSceneRecord.
typedef struct EvtScenePackedRecord
{
    u16 type;                  // 0x00
    u16 startFrame;            // 0x02: the child's start frame before the node offset (sorted-insertion key), not a unique ID
    u16 duration;              // 0x04: copied to the child interval by 0038fd34
    s16 value;                 // 0x06: child parameter
    u8 payload[8];             // 0x08
} EvtScenePackedRecord;
typedef char EvtScenePackedRecordSizeCheck[(sizeof(EvtScenePackedRecord) == 0x10) ? 1 : -1];

// 60-byte scene record: the child node of the parent kind `type` it describes.
typedef struct EvtSceneRecord
{
    u16 type;                  // 0x00: matches the parent node kind
    u16 startFrame;            // 0x02: the child's start frame before the node offset (not a unique child id)
    u16 duration;              // 0x04: number of frames in this record
    s16 value;                 // 0x06: child parameter
    u16 key;                   // 0x08: selects the records a loader asks for
    s16 blockIndex;            // 0x0a: index into EvtSceneSource.blocks
    EvtShortQuad area;         // 0x0c
    EvtChildPayload payload;   // 0x14
} EvtSceneRecord;
typedef char EvtSceneRecordSizeCheck[(sizeof(EvtSceneRecord) == 0x3c) ? 1 : -1];

// 20-byte node table entry of a saved scene event file (one per node, written by evtSaveScene).
typedef struct EvtSceneNodeRecord
{
    s8 kind;                   // 0x00: node kind
    s8 param;                  // 0x01: node param04
    s16 word08;                // 0x02
    s16 frameOffset;           // 0x04: frame offset
    s8 mode;                   // 0x06: byte22
    s8 byte07;                 // 0x07: node byte23
    u16 targetResourceId;      // 0x08
    u8 unused000a[0xa];                   // 0x000a. unused: filled whole by file-record, never read
} EvtSceneNodeRecord;
typedef char EvtSceneNodeRecordSizeCheck[(sizeof(EvtSceneNodeRecord) == 0x14) ? 1 : -1];

// Frame range and menu settings stored in a scene file (EvtSceneSource.times). The loader copies
// all 0x24 bytes into EvtEventWork.sceneInfo; the first four words also seed the work's frame
// limits, which the debug menu later edits.
typedef struct EvtSceneInfo
{
    u32 startFrame;            // 0x00: first frame (copied to EvtEventWork.startFrame)
    u32 endFrame;              // 0x04: last frame (copied to EvtEventWork.limitMax)
    u32 frameCount;            // 0x08: number of frames (copied to EvtEventWork.limit)
    u32 word0c;                // 0x0c: copied to EvtEventWork.word2a4
    u32 fieldMajor;            // 0x10: FIELD EDIT GO destination (printed as "(%d,%d,%d,%d)")
    u32 fieldMinor;            // 0x14
    s8 pcControl;              // 0x18. PC CONTROL (menu item 9): 0 FALSE, 1 TRUE; 0 in every retail PM2
    s8 useCounterNo;           // 0x19. COUNT IDX (menu item 10): 0 = DONTUSE, 1..8 = event counter slot; 4 in three retail files
    u8 fieldArg2;              // 0x1a
    u8 unused001b;                        // 0x001b. unused: filled whole by file-record, never read
    s16 fieldArg3;             // 0x1c
    u16 half4a;                // 0x1e: nonzero selects the flagged form of menu item 0xd
    s8 options;                // 0x20: bit 0 VOICE FILE LOAD, 2 MESSAGE TYPE, 4 BATTLE BLUR USE, 8 message window
    u8 pad_0021[3];              // 0x21
} EvtSceneInfo;
typedef char EvtSceneInfoSizeCheck[(sizeof(EvtSceneInfo) == 0x24) ? 1 : -1];

// 16-byte entry of the node-name table (EvtSceneSource.nameRefs).
typedef struct EvtSceneNameRef
{
    u32 index;                 // 0x00: row of EvtSceneSource.names
    u8 unused0004[0xc];                   // 0x0004. unused: filled whole by file-record, never read
} EvtSceneNameRef;

// Loaded scene event file as the node loaders see it.
// One file of the scene package (16 bytes): evtEventViewerProcessSceneRead hands the data of each kind-4 file to the effect table.
typedef struct EvtSceneFile
{
    u32 nameIndex;                       // 0x00
    u32 offset;                       // 0x04: from the start of EvtSceneSource.primary
    s32 kind;                         // 0x08
    u32 pad_000c;                       // 0x0c
} EvtSceneFile;

// 0x20-byte entry referenced by the event data entry table.
typedef struct MtEvtCustomEntry
{
    u8 unused0000[0x10];                  // 0x0000. unused: filled whole by file-record, never read
    s32 imageOffset;       // 0x10
    union /* tagged: type */
    {
        u32 dataSize;   // 0x14: whole word
        struct
        {
            s8 kind;  // 0x14
            u8 pad_0015;
            u16 value;// 0x16
        };
    };
    s32 type;         // 0x18
    u8 pad_001c[0x04];  // 0x1c
} MtEvtCustomEntry;

// Resource list filled from the type-1 custom entries (10 slots, ids start at 30000).
typedef struct
{
    s32 count;          // 0x00
    void* resources[10]; // 0x04. Address of the .RMD data inside the event file
    u16 ids[10];        // 0x2c
    u32 values[10];     // 0x40. Size of that data
} MtEvtCustomList10;

// Resource list filled from the type-2 custom entries (5 slots, ids start at 31000).
typedef struct
{
    s32 count;          // 0x00
    void* resources[5]; // 0x04. Address of the pack data inside the event file
    s16 ids[5];         // 0x18
    u8 pad_0022[2];       // 0x22
    s32 values[5];      // 0x24
} MtEvtCustomList5;

typedef struct EvtSceneSource
{
    u8 pad_0000[8];                     // 0x00
    EvtMovieFile* ownedTableA;        // 0x08: the default table the event reader allocated when its file was missing (evtEventViewerProcessSceneRead)
    u8 pad_000c[4];                     // 0x0c
    EvtMovieFile* primary;            // 0x10: the package file; the sections lie behind its image
    EvtMovieSection* primaryRecords;  // 0x14
    char (*names)[0x20];              // 0x18: node names, 0x20 bytes each
    s32 count1C;                      // 0x1c
    u8* pm1Section02;                        // 0x20
    s32 pm1Section02Count;                      // 0x24
    u8* pm1Section10;                        // 0x28
    u8* pm1Section11;                        // 0x2c
    u8* pm1Section12;                        // 0x30
    MtEvtCustomEntry* entries;        // 0x34: the custom-event entry table (0x20 bytes each)
    s32 entryCount;                   // 0x38
    u8* pm1Section09;                        // 0x3c
    EvtSceneFile* files;              // 0x40
    s32 fileCount;                    // 0x44
    u8* pm1Section08;                        // 0x48
    BmdHeader* message;               // 0x4c: the message file of the movie
    s32 count50;                      // 0x50
    EvtSceneNameRef* nameRefs;        // 0x54
    s32 nameCount;                    // 0x58
    u8* pm1Section23;                        // 0x5c
    EvtCutinSequenceTable* cutinTable; // 0x60: the cut-in sequences (mt_evtCutin.c)
    EvtBezierPath* blocks;            // 0x64: array of paths
    s32 count68;                      // 0x68
    u8 pad_006c[4];                     // 0x6c
    EvtMovieFile* ownedTableB;        // 0x70: loaded from the event entry
    u8 pad_0074[8];                     // 0x74
    EvtMovieFile* ownedTableC;        // 0x7c: loaded from the event entry
    u8 pad_0080[4];                     // 0x80
    EvtMovieFile* header;             // 0x84: the scene file; its format 4 selects the packed record table
    EvtMovieSection* headerRecords;   // 0x88
    u8* pm2Section01;                        // 0x8c
    s32 pm2Section01Count;                      // 0x90
    EvtSceneInfo* times;              // 0x94
    EvtScenePackedRecord* packedRecords; // 0x98
    EvtSceneRecord* records;          // 0x9c
    EvtMovieFile* overlay;            // 0xa0
    EvtMovieSection* overlayRecords;  // 0xa4
    EvtSceneRecord* altRecords;       // 0xa8: kind 5 / 0x13 records of files with header format 6 or more
    s32 altRecordCount;               // 0xac
    s32 recordCount;                  // 0xb0
    u8* pm2Section05;                        // 0xb4
    s32 pm2Section05Count;                      // 0xb8
    EvtBlock30* slightBlocks;         // 0xbc: PM2 section 13 (SLIGHT) blocks: all 77 tables on the disc have stride 48; section 26 holds the 304-byte blocks. Not the Bezier path storage
    s32 countC0;                      // 0xc0
    u8* pm2Section14;                        // 0xc4
    s32 pm2Section14Count;                      // 0xc8
    u8* pm2Section15;                        // 0xcc
    s32 pm2Section15Count;                      // 0xd0
    u8* pm2Section16;                        // 0xd4
    s32 pm2Section16Count;                      // 0xd8
    u8* pm2Section17;                        // 0xdc
    s32 pm2Section17Count;                      // 0xe0
    u8* pm2Section18;                        // 0xe4
    s32 pm2Section18Count;                      // 0xe8
    u8* pm2Section19;                        // 0xec
    s32 pm2Section19Count;                      // 0xf0
    u8* pm2Section20;                        // 0xf4
    s32 pm2Section20Count;                      // 0xf8
    u8* pm2Section24;                        // 0xfc
    s32 pm2Section24Count;                     // 0x100
    EvtSceneKey* keys;                // 0x104
    s32 keyCount;                     // 0x108
    u8* pm2Section25;                       // 0x10c
    s32 pm2Section25Count;                     // 0x110
    HCdvd* pm1OrPakRequest;                      // 0x114: the event reader's archive requests (evtEventViewerProcessSceneRead)
    HCdvd* pm2Request;                      // 0x118
    HCdvd* pm3Request;                      // 0x11c
    u32 majorNo;                      // 0x120
    u32 minorNo;                      // 0x124
    s32 unused0128;                       // 0x0128. unused: written 0 by evtSceneSourceBind, never read
    s32* slots;                       // 0x12c: 0x7f words, cleared; evtSceneSourceRelease releases the block with the source
} EvtSceneSource;

typedef char EvtSceneSourceSizeCheck[(sizeof(EvtSceneSource) == 0x130) ? 1 : -1];

// State of the cut-in sequence's extra NPC model load (0x44 bytes: the state machine of evtEventViewerUpdateNpcLoad). entry[j] holds
// the model type and id of one NPC to stream (evtCutinGetSequenceIds); the array starts 8 bytes into the block.
typedef struct EvtPollEntry
{
    u32 modelType;             // 0x00: first argument of mdlCreateAndResolvePath
    u32 modelId;               // 0x04: second argument of mdlCreateAndResolvePath; 0 = no NPC
    u32 pad_0008;                // 0x08
} EvtPollEntry;

typedef struct EvtPollState
{
    u32 state;                 // 0x00: step 0..5 of evtEventViewerUpdateNpcLoad
    s32 count;                 // 0x04
    EvtPollEntry entry[3];     // 0x08
    EvtNode* node[3];          // 0x2c: node created for each entry
    s32 index;                 // 0x38: entry being resolved
    Model* handle;             // 0x3c: model stream of that entry
    u32 nextState;             // 0x40: the state returned at step 5 (stored when the NPC load starts)
} EvtPollState;
typedef char EvtPollStateSizeCheck[(sizeof(EvtPollState) == 0x44) ? 1 : -1];

// Counted label parts for a node-edit menu row. `cached` is the memo evtNodeKindHasConditionColumn keeps
// per row (1 = the part list holds id 0x12, 2 = it does not).
typedef struct EvtMenuLabelRow {
    s16 count;    // 0x00
    s8 parts[8];  // 0x02
    s8 cached;    // 0x0a
    u8 pad_000b;    // 0x0b
} EvtMenuLabelRow;

typedef char EvtMenuLabelRowSizeCheck[sizeof(EvtMenuLabelRow) == 0xc ? 1 : -1];

extern EvtMenuLabelRow gEvtMenuLabelRows[];
extern EvtMenuLabelRow gEvtNodeOffsetParts[]; /* the part selectors of each node kind (mt_evtMenu, mt_evtMain): 51 rows of stride 12, nonempty only for kinds 3, 9, 10, 18, 26, 48 (2, 0, 1, 2, 2, 3 parts); mt_evtMenu.c maps OFFSET and SLIGHT_TYPE to the page ids 7 and 17, so these are selectors, not page ids */

// Value slots of the debug menu's current edit page.
// Control-camera selection at 0x19c: mode byte and the resource ID shown in hex.
typedef union EvtCameraMenuSelection /* packed: lw 0x19c(menu) and sw to the spill at 0x37b39c/0x37b3a0; lb .fields.moveType at 0x37b438, lh .fields.id at 0x37b4a4 (evtMenuControlCameraDrawRow) */
{
    u32 word;
    struct {
        s8 moveType;
        u8 pad;
        s16 id;
    } fields;
} EvtCameraMenuSelection;

typedef union EvtMenuFields /* tagged: state */
{
    s32 i[12];
    f32 f[12];
    struct {
        s32 raw_0000;
        EvtCameraMenuSelection selection;
        s32 viewLength;
    } camera;
} EvtMenuFields;

// 3x4 event motion matrix: light rows and polygon-movie coordinates/angles.
typedef struct EvtMotionMatrix
{
    f32 rows[3][4];   // 0x00, 0x10, 0x20
} EvtMotionMatrix;

// Menu row that mirrors a scene resource's menu payload (0x70 bytes). The low 10 bits of the 16-bit
// `idKind` are the resource id and bits 10..15 the payload kind in this view (resrcManager.h's wider mask is unchanged). The 0x40-byte block is
// mirrored with a struct copy, which is why retail copies it eight words at a time.
typedef struct EvtMenuBlock
{
    u32 words[16];         // 0x00 (0x40 bytes, copied as eight word pairs)
} EvtMenuBlock;

typedef struct EvtMenuRow
{
    u16 idKind;            // 0x00: resource id | kind << 10
    u8 pad_0002[2];          // 0x02
    f32 values[8];         // 0x04
    u8 pad_0024[0xc];        // 0x24
    EvtMenuBlock block;    // 0x30
} EvtMenuRow;
typedef char EvtMenuRowSizeCheck[(sizeof(EvtMenuRow) == 0x70) ? 1 : -1];

// Payload areas of the scene resource an EvtMenuRow mirrors. Kinds 3 and 1 use the
// ambient block at 0x12c, kind 0xc (RESRC_TYPE_FLD) the field-light block at 0x100 (ResrcFld: ambient, directional and matrix at +0x100 / +0x110 /
// +0x120 in resrcManager.h; mt_evtMisc.c applies those three), not a general effect and not the other resource-handle union.
typedef struct ResrcMenuPayload
{
    Resrc base;            // 0x000: resTypeId = resource id | kind << 10
    union /* tagged: base.resTypeId|idKind */
    {
        struct
        {
            RwRGBAReal colour; // 0x100
            RwRGBAReal extra;  // 0x110
            EvtMenuBlock block;// 0x120
        } fieldLight;
        struct
        {
            u8 raw_0100[0x2c]; // 0x100
            RwRGBAReal colour; // 0x12c
            RwRGBAReal extra;  // 0x13c
            u8 pad_014c[4];    // 0x14c
            EvtMenuBlock block;// 0x150
        } ambient;
    } payload;
} ResrcMenuPayload;
typedef char ResrcMenuPayloadOffsetCheck[((int)&((ResrcMenuPayload*)0)->payload.fieldLight.colour == 0x100) ? 1 : -1];
typedef char ResrcMenuPayloadAmbientCheck[((int)&((ResrcMenuPayload*)0)->payload.ambient.colour == 0x12c) ? 1 : -1];

// Labels of the three-way value page, filled 8 bytes at a time from the string table
// entries (each entry is read as one RwV2d-sized chunk, which is what retail loads).
typedef union EvtMenuLabelTable
{
    struct
    {
        RwV2d falseChunk;   // 0x00: label[0..1]
        RwV2d directChunk;  // 0x08: label[2..3]
        RwV2d repeatChunk;  // 0x10: label[4..5]
        const char* extra[2]; // 0x18
    } chunk;
    const char* label[8];
} EvtMenuLabelTable;

// Edited integer of the current page, also read byte-wise as four sub-values.
typedef union EvtMenuEditedValue /* packed: sw .value at 0x370334; lb .bytes[0] at 0x370384 and .bytes[1] at 0x37051c (evtMenuMotionChangeDrawRow) */
{
    s32 value;
    s8 bytes[4];
} EvtMenuEditedValue;

// One saved menu on the debug event menu's navigation stack (8 bytes).
typedef struct EvtMenuStackEntry
{
    s16 menuId;                // 0x00
    s16 column;                // 0x02: x origin in characters (the page multiplies it by 12; added to pageColumnShift)
    s16 row;                   // 0x04: y origin in characters (added to pageRowBase)
    u16 pad06;                 // 0x06
} EvtMenuStackEntry;

// State of the scene load (evtRequestLoad starts it, the task evtEventViewerProcessSceneRead steps it).
typedef struct EvtLoadControl
{
    u32 state;                 // 0x00: step of the load task
    u32 useAllocatedTables;    // 0x04: fourth argument of the PM reader creator evtPMFileReaderCreateTaskForViewer (stored by evtRequestLoad): 1 = the reader allocates default PM2 / PM3 tables instead of requesting the files
    u32 majorNo;               // 0x08: event major number
    u32 minorNo;               // 0x0c: event minor number
    s32 sequenceIndex;         // 0x10: cut-in sequence (evtCutinGetSequenceIndex/10)
    s32 modelFileCount;        // 0x14: extra model files the load still has to stream
    void* (*nextState)(KwlnTask* task); // 0x18: update callback the load state returns once the load is done (last argument of evtRequestLoad)
} EvtLoadControl;

// The 0x5c bytes of the event work that survive evtWorkReset (copied as one unit).
// They hold the debug menu's window handles and the event numbers.
typedef struct EvtWorkSlots
{
    s32 allocBaseline;         // 0x00 (work+0x928): gRwAllocatedBytes when the counter was last reset; evtFormatMemoryTotal prints the difference
    KwlnTask* viewerTask;      // 0x04 (work+0x92c): the EventViewer task (kwlnTaskCreate result), parent of the editor windows and of the movie, stream and custom tasks
    KwlnTask* fieldEditorTask; // 0x08 (work+0x930): the field-editor task launched from the viewer (its exit is checked before the reload); separate from editWindow and readerTask
    KwlnTask* readerTask;      // 0x0c (work+0x934): the "evtPMFileReader" task (kwlnTaskInitEx) that reads the event's PM files; evtPMFileReaderIsReady / GetWork take it
    KwlnTask* customEventTask; // 0x10 (work+0x938): the custom event task evtCustomEventStart creates (flags & 0x20000 while it runs); the event waits on it
    KwlnTask* streamTask;      // 0x14 (work+0x93c): voice stream task of the scene load
    s8 slotCount;              // 0x18 (work+0x940): next free entry of panelHandles
    u8 pad_0019[3];              // 0x19
    u32 panelHandles[7];       // 0x1c (work+0x944): seven hidden panels (the cursor tasks are created with the viewer as parent), shown and positioned by draw index and hidden together; not scene resource ids
    EvtLoadControl load;       // 0x38 (work+0x960): cleared as one block by evtRequestLoad
    s32 arrayCount;            // 0x54: entries in the array below
    void** arrayData;            // 0x58: pointer array freed by evtResourceBackupFree
} EvtWorkSlots;

// Event main task work (0x990 bytes, reset by evtWorkReset). The debug event menu
// (mt_evtMenu.c) keeps all of its state inside this same block.
typedef struct EvtEventWork
{
    u32 allocationAddress;          // 0x0: the work block's own address once the main task creates it (the pooled 0x990 work pointer: evtFreePooled is passed the stored value; a self-address, not a discriminator, preserved across the reset)
    u32 flags;                      // 0x4: EVT_FLAG_* bits (mt_evtIds.h): 0x1 set when a scene load starts, 0x2 / 0x4 cleared at the start of every evtMainEvaluateFrame, 0x8 set by evtEventViewerUpdateStart, 0x80 by evtRequestLoad, 0x10000 by the NPC load, 0x20000 by evtCustomEventStart
    EvtSceneSource* customData;     // 0x8: the scene package (custom-event data, see mt_evtCustomEvent.h)
    u32 limit;                      // 0xc: 0x21c after a reset
    s32 startFrame;                 // 0x10: first frame of the event (frame is reset to it)
    s32 limitMax;                   // 0x14: the playback end threshold (mt_evtMain.c); the end frame is saved separately from frameCount (944 of 1056 PM2 time records have end != count - 1, e.g. E080_002: 370 vs 851), `limit - 1` is only the reset default
    s32 frame;                      // 0x18: current event frame
    s32 prevFrame;                  // 0x1c: frame handled by the last tick; -1 when the pending event is cleared
    s16 pageColumnShift;             // 0x20: column shift the edit pages add (evtMenuGetPageColumnShift)
    s16 pageRowBase;                // 0x22: base row of the edit pages; node name at base + 2
    u32 jumpPending;                // 0x24: 1 while a jump is pending (set with jumpFrame by the jump nodes and evtWorkSetJumpFrame, cleared by evtEventViewerUpdatePlay)
    s32 jumpFrame;                  // 0x28: the target frame of the pending jump
    EvtSceneInfo sceneInfo;         // 0x2c: copy of the scene file's info block
    s32 shortNameCount;             // 0x50: one slot, capacity checked by evtFindOrAddShortName
    char shortNames[1][0x20];       // 0x54: event-local node name
    u32 word74;                     // 0x74
    u8 pad_0078[8];                   // 0x78
    s32 nodeCount;                  // 0x80
    EvtNode* nodeList;              // 0x84: head of the priority-ordered node list
    EvtNode* nodeTail;              // 0x88
    u32 memoryStatsEnabled;         // 0x8c: memory-statistics switch: a nonzero value lets evtMainFormatMemoryTotalIfEnabled format the TOTAL (the 386d50 gate) and the main task mirrors the exact value 1 into gEvtMemoryStatsEnabled; no proof of visible output; the playback pause is EVT_FLAG_STOPPED at +0x77c
    EvtMenuStackEntry stack[8];     // 0x90: debug menu: pushed by evtMenuPushPage, popped by evtMenuPopPage
    s32 stackDepth;                 // 0xd0
    s32 state;                      // 0xd4: current menu id
    s32 menuId;                     // 0xd8
    s32 editMode;                   // 0xdc
    u32 layer;                      // 0xe0: draw layer of the menu page, the index in the menu stack that evtMenuRunPage is called with; evtMenuLayerDepth(layer) = 100 - layer * 10 is the text depth
    s32 wordE4;                     // 0xe4
    KwlnTask* editWindow;           // 0xe8: window opened by the last edit page
    u32 blur2ParamHighByteSet;                     // 0xec: cleared by the per-frame node update
    u32 mblurParamHighByteSet;                     // 0xf0
    u32 dblurParamHighByteSet;                     // 0xf4
    u32 filterParamHighByteSet;                     // 0xf8
    u32 mfilterParamHighByteSet;                     // 0xfc
    u32 rblurParamHighByteSet;                    // 0x100
    s32 projectCursor;              // 0x104: row of the project page (17 rows)
    s32 listTop;                    // 0x108: index of the first visible row of the list page (selection = listTop + cursorRow, evtMenuSlightTargetCommit); evtMenuMoveListCursor scrolls it only at the page edges (its listTop parameter)
    u8 pad_010c[0x4];                // 0x10c
    s32 cursorRow;                  // 0x110: cursor row inside the visible page, 0 to pageSize - 1 (evtMenuMoveListCursor moves it first and calls it cursor)
    s32 d3pSlotIndex;                    // 0x114
    s32 choiceCursor;               // 0x118: cursor of the generic choice page (the openers preset it from the child, evtMenuChoiceCommit writes it back)
    s32 itemCount;                  // 0x11c
    const char* title;              // 0x120
    const char* const* itemNames;   // 0x124: page item labels
    union { /* tagged: state */
        u32 word128;                // 0x128
        s32 keyboardColumn;         // column in the name-entry keyboard
    };
    union { /* tagged: state */
        u32 word12c;                // 0x12c
        s32 keyboardRow;            // row in the name-entry keyboard
    };
    char labelA[0x0c];              // 0x130: first short text of the edit page header
    char labelB[0x08];              // 0x13c: second short text (evtMenuNameKeyboardDrawTitle)
    union {
        char eventName[0x18];       // 0x144: event name formatted "E%3d_%03d" (space-padded major, zero-padded minor, underscore); not a dotted label (the title uses labelA / labelB) and not necessarily a disk path
        struct {
            u8 raw_0144[0xc];
            s32 nodeCursorRow;        // 0x150: cursor row within the node-list page (the list top is nodeListTop at 0x154, the column at 0x158)
            s32 nodeListTop;        // 0x154: first node shown by the list page
            s32 childCursor158;      // 0x158: value cursor of the child-list page
        };
    };
    s32 childCursorRow;             // 0x15c: cursor row of the child list, relative to childListTop (36f680 takes top first, cursor second)
    s32 childListTop;                     // 0x160: top row of the child list page (36f680 and the draw take top first, cursor second)
    EvtNode* node;                  // 0x164: node being edited
    u32 fieldKind;                  // 0x168: kind of the selected child field (index into the page table at 0x69e1a2)
    union { /* tagged: state */
        s32 value16c;               // 0x16c: edited integer value (clamped to the bounds below)
        EvtPositionPageSelection positionSelection;
    };
    s32 lowerBound;                 // 0x170
    s32 upperBound;                 // 0x174
    u8 pad_0178[0xc];                // 0x178
    f32 value;                      // 0x184: edited float value (clamped to minimum/maximum)
    f32 minimum;                    // 0x188
    f32 maximum;                    // 0x18c
    s32 selectedField;              // 0x190
    s32 pad_0194;                    // 0x194
    EvtMenuFields fields;           // 0x198: edit-page values (integer or float per page)
    u8 pad_01c8[0x48];               // 0x1c8
    struct EvtLightBurst* lightBurst; // 0x210: lighting snapshot the SLIGHT edit page previews (evtLightBurstCreate builds it when the LIGHT editor opens from SLIGHT, evtLightBurstRelease frees it); not the camera page
    s32 messagePageField;           // 0x214: row on the message edit page
    s32 conditionPageField;        // 0x218: cursor on the condition edit page
    s32 motionCursorRow;                 // 0x21c: highlighted row 0..11 of the motion page (wraps 0..11, reset on entry); not a page number
    s32 positionPageField;         // 0x220: row on the position-change page
    u8 pad_0224[0x4];
    s32 cameraPageField;           // 0x228: row on the control-camera page
    RwV3d savedRotation;       // 0x22c. Rotation restored when the angle editor is cancelled
    Resrc* editedResource;          // 0x238: scene resource whose parameters are being edited
    ResrcModelChar* motionResource; // 0x23c: model resource whose motion is edited (GetRes result stored by the node enter handler; ResrcModelNpc shares the mdl offset)
    u8 pad_0240[0x26];               // 0x240
    s16 messageChoice;                // 0x266
    s32 subIndex;                   // 0x268
    u8 pad_026c[8];                  // 0x26c
    s32 spritePageField;            // 0x274: row on the sprite parameter page
    u32 hblurParamHighByteSet;                    // 0x278: cleared by the per-frame node update
    u8* textCursor;                 // 0x27c: string argument of the current text line
    s32 textAdvance;                // 0x280: extra columns the last line advances
    s32 word284;                    // 0x284
    s32 word288;                    // 0x288
    s32 word28c;                    // 0x28c
    u8 pad_0290[0x14];               // 0x290
    u32 word2a4;                    // 0x2a4
    u8 pad_02a8[4];                  // 0x2a8
    s32 queuedSoundCount;           // 0x2ac: entries drained by evtResetQueuedSoundCount
    u32 queuedSounds[0x1d];         // 0x2b0
    ResrcType07* initialResource;    // 0x324: selected initial resource, 0038faec / 0038fb9c
    union {
        ResrcType07 sceneSnapshot;     // 0x328: initial copy of resource 0x1e59 (evtCameraEnterEditor)
        ResrcType07 sceneSnapshots[3]; // initial, temporary and preview snapshots
    };
    s32 resourceSel;                // 0x658: requested resource mode (evtCameraApplySelection applies it)
    u32 cameraMode;                    // 0x65c: resource mode (0 -> 0x1e58, 1 -> 0x1e59)
    s32 listResType;                // 0x660: resource type of the list the page shows, set when a page opens (3 RESRC_TYPE_MODELNPC, 8, 0xa RESRC_TYPE_MODELFLD, 0xb RESRC_TYPE_11); MT_Scene_GetTotalResInList(listResType) counts the rows
    u8 pad_0664[0xc];                // 0x664
    u32 quadRequest;                // 0x670: one-shot request, set to 1 by mtMiscRequestDebugQuad; mtMiscDrawDebugQuad draws the 0x200 square outline at (quadX, quadY) and clears it
    u32 quadX;                      // 0x674: x of the square's top-left corner (the argument after the menu of mtMiscRequestDebugQuad; the other corners add 0x200)
    u32 quadY;                      // 0x678: y of the square's top-left corner (the second argument after the menu of mtMiscRequestDebugQuad)
    u32 resAxisRequest;             // 0x67c: one-shot request, set to 1 by mtMiscRequestType08ResourceAxes; mtMiscUpdateEventDraw3DTask then calls evtDrawType08ResourceAxes (axes at every resource of list 8, mt_evtMisc.c) and clears it
    u32 markerSphereRequested;      // 0x680: a one-shot blue wire sphere for the selected resource is requested (mtMiscRequestSphereMarker); not an effect spawn
    RwV3d markerSphereCenter;       // 0x684: center of the marker sphere (stored with Y raised by 1.2 * radius)
    f32 markerSphereRadius;                // 0x690: radius of the marker sphere (mtMiscRequestSphereMarker)
    u32 axisRequest;                // 0x694: one-shot request, set to 1 by mtMiscRequestDebugAxes; mtMiscDrawDebugAxes draws the axes of matrix6a0 and a marker sphere, then clears it
    u8 pad_0698[0x8];                // 0x698
    RwMatrix matrix6a0;             // 0x6a0
    f32 axisLength;                 // 0x6e0: axis length (the length argument of primAxisLine3D; the marker sphere radius is a sixth of it)
    u32 curveRequest;               // 0x6e4: one-shot request, set to 1 by mtMiscRequestCurvePreview; mtMiscDrawCurvePreview draws the curve preview of activeFunctionCurve and clears it
    const RwV4d* activeFunctionCurve; // 0x6e8: control point pairs used by the curve drawer
    u32 pathRequest;                // 0x6ec: one-shot request, set to 1 by mtMiscRequestDebugPath; mtMiscDrawDebugPath draws debugPath and clears it
    const EvtBezierPath* debugPath;  // 0x6f0: path mtMiscDrawDebugPath draws, set by mtMiscRequestDebugPath
    u8 pad_06f4[0x8];                // 0x6f4
    u32 pathSelected;               // 0x6fc: index of the selected path point (mtMiscRequestDebugPath selected argument); mtMiscDrawDebugPath draws it with a larger sphere
    u8 pad_0700[0x10];               // 0x700
    struct EvtEffectTable* effectTable;              // 0x710: effect slot table (evtMainUpdateP3EffNodes)
    u8 pad_0714[0x68];               // 0x714
    s32 waitActive;                 // 0x77c: 1 while any blocking wait flag is set (evtMainUpdateWaitFlags); the frame only advances while 0
    EvtNode* previousNode;          // 0x780: selected node saved by the list page
    EvtShortQuad clipboardArea;     // 0x784: debug menu clipboard
    MtEvtCustomList10 list1;        // 0x78c: type-1 custom entries (attached models, ids from 30000)
    MtEvtCustomList5 list2;         // 0x7f4: type-2 custom entries (ids from 31000)
    EvtMessageWindow messageWindow; // 0x82c
    RwV4d functionCurvePreview;     // 0x84c: editable control point pairs
    RwRGBA packedColor;              // 0x85c: colour of the selected resource (the type-10 model's, or the type-11 effect object's packed colour)
    Model* colorHandle;              // 0x860: model whose colour is applied (the type-10 resource's model)
    void* packedHandle;              // 0x864: effect object whose colour is applied (the type-11 resource's handle)
    u8 pad_0868[8];                 // 0x868
    RwRGBAReal sceneAmbientColor;  // 0x870
    RwRGBAReal sceneDirectionalColor;  // 0x880
    RwMatrix sceneDirectionalMatrix;   // 0x890
    f32 savedFov;                   // 0x8d0: the main camera's FOV when the load started (K_View_GetFov), copied into camera resource 0x1e58 on the start frame
    u32 physicalCondition;          // 0x8d4
    KwlnTask* waitTask;             // 0x8d8: task evtEventViewerProcessSceneRead waits on before the voice stream starts
    s32 fadeActive;                 // 0x8dc: 1 after the FADE node starts H_Fade, cleared with H_Fade_Clear
    EvtPollState poll;              // 0x8e0: values polled by evtCutinGetSequenceIds (mt_evtLoadSave.c)
    KwlnTask* movieTask;            // 0x924: the SFD movie task of the MOVIE node (destroyed by evtMainReleaseEvent; flags & 0x4000 while it exists)
    EvtWorkSlots slots;             // 0x928: survives evtWorkReset
    u8 pad_0984[0xc];
} EvtEventWork;
// Starts the polygon-movie effect at a resource position (mt_misc.c).
void mtMiscRequestSphereMarker(f32 scale, EvtEventWork* work, RwV3d* position);
void mtMiscRequestCurvePreview(EvtEventWork* work, const RwV4d* curve);

// Select one choice using its signed weight.
void evtBuildLightDirMatrix(RwMatrix* matrix, const RwV3d* angles);

// Scene-file loaders (mt_evtLoadSave.c): evtLoadChildFromRecord fills one child from record `index`,
// the others build the nodes of one record kind from every matching record.
void evtNpcDeactivateIfHidden(ResrcModelNpc* npc);
void evtLoadSceneResourceNodes(EvtEventWork* work);
void evtLoadChildFromRecord(EvtSceneSource* source, EvtChildNode* child, s32 index);
void evtLoadP3EffNodes(EvtSceneSource* source, EvtEventWork* work);
void evtLoadCEventNodes(EvtSceneSource* source, EvtEventWork* work);
void evtLoadFieldObjNodes(EvtSceneSource* source, EvtEventWork* work);
void mtMiscRequestDebugAxes(f32 axisLength, EvtEventWork* work, const RwMatrix* matrix);
void mtMiscRequestDebugPath(EvtEventWork* work, const EvtBezierPath* path, s32 selectedPoint);
s32 evtClampAdd(s32 value, s32 delta, s32 minimum, s32 maximum);

typedef char EvtEventWorkSizeCheck[(sizeof(EvtEventWork) == 0x990) ? 1 : -1];
typedef char EvtWorkSlotsSizeCheck[(sizeof(EvtWorkSlots) == 0x5c) ? 1 : -1];
typedef char EvtEventWorkPollOffsetCheck[((int)&((EvtEventWork*)0)->poll == 0x8e0) ? 1 : -1];
typedef char EvtEventWorkMovieTaskOffsetCheck[((int)&((EvtEventWork*)0)->movieTask == 0x924) ? 1 : -1];
typedef char EvtEventWorkSlotsOffsetCheck[((int)&((EvtEventWork*)0)->slots == 0x928) ? 1 : -1];                // size 0x990

/* EvtLoadControl.state. */
enum EvtSceneReadState {
    EVT_SCENE_READ_WAIT_PM_READER = 2,
    EVT_SCENE_READ_CREATE_SCENE_SOURCE = 3,
    EVT_SCENE_READ_LOAD_EVENT_FIELD = 4,
    EVT_SCENE_READ_WAIT_SCENE = 5,
    EVT_SCENE_READ_START_PC_MODEL = 6,
    EVT_SCENE_READ_READ_PC_MODEL = 7,
    EVT_SCENE_READ_ATTACH_EQUIPMENT = 8,
    EVT_SCENE_READ_BUILD_EFFECT_TABLE = 9,
    EVT_SCENE_READ_WAIT_EFFECTS = 10,
    EVT_SCENE_READ_LOAD_NODES = 11,
    EVT_SCENE_READ_ADVANCE_TO_VOICE = 12,
    EVT_SCENE_READ_WAIT_TASK = 13,
    EVT_SCENE_READ_START_VOICE = 14,
    EVT_SCENE_READ_WAIT_STREAM = 15,
    EVT_SCENE_READ_FINISH = 16,
};

/* EvtPollState.state. */
enum EvtNpcLoadState {
    EVT_NPC_LOAD_REQUEST_NEXT_MODEL = 2,
    EVT_NPC_LOAD_READ_MODEL = 3,
    EVT_NPC_LOAD_ADVANCE = 4,
    EVT_NPC_LOAD_FINISH = 5,
};

#endif
