#ifndef COMUTIMERSEQUENCE_H
#define COMUTIMERSEQUENCE_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/datSocialLink.h"
#include "Event/mt_evtMessage.h"
#include "h_cdvd.h"
#include "GameIds/socialLinkIds.h"

// 88 bytes. Work area of the comu timer sequence task; each step function returns the next step
typedef struct ComuTimerWork
{
    s32 state;    // 0x00. Phase inside the current step
    s32 timer;    // 0x04. Frames waited so far
    s32 timerMax; // 0x08. Frames to wait before the phase ends
    s32 unk_0c;   // 0x0c
    s32 unk_10;   // 0x10
    s32 unk_14;   // 0x14
    KwlnTask* task;                  // 0x18
    u8 unk_1c[4];                    // 0x1c
    ComuSasoiCandidate snapshot;     // 0x20. Copy of the social link block's pending event record (+0x1e4)
} ComuTimerWork;

// The pending social event record at 0095b750 (the timer sequence copies it into the social link block)
ComuSasoiCandidate* FUN_003c1430(void);

// 184 bytes. Work area of the RevMailSeq task
typedef struct RevMailSeqWork
{
    s32 state;          // 0x00
    s32 timer;          // 0x04
    s32 timerMax;       // 0x08
    u16 sceneResourceId;      // 0x0c
    u8 unk_0e[2];             // 0x0e
    s32 mailCount;            // 0x10
    s32 mailIdx;              // 0x14
    s32 socialLinks[SOCIAL_LINK_COUNT]; // 0x18
    KwlnTask* taskHandle;     // 0x90
    EvtMessageWindow msgWindow; // 0x94
    HCdvd* fileHandle;        // 0xb4
} RevMailSeqWork;
typedef char RevMailSeqWorkSizeCheck[(sizeof(RevMailSeqWork) == 0xb8) ? 1 : -1];

// 28 bytes. Payload of adminiChangeSeq(ADMINI_SEQ_FIELD2): starts a social link event (K_Seq_CallField2 reads 0x0c/0x10/0x14 as the event reader's arguments)
typedef struct ComuTimerSeqReq
{
    u8 unk_00[0x0c]; // 0x00
    u32 eventId;     // 0x0c
    u32 variantId;   // 0x10. Variant id: the event reader's variantId (writers store 1, 2, 4 or a prompt argument)
    u32 subVariantId; // 0x14. The event reader's sub-variant (ComuLookupRow.subVariant): a social link id or a scene argument
    u32 unk_18;      // 0x18
} ComuTimerSeqReq;

// 28 bytes. Payload of adminiChangeSeq(ADMINI_SEQ_FIELD): changes the field map (K_Seq_CallField reads the five u16 as K_Field_CreateRootTask's majorId, minorId, slot 0x04, slot 0x06, altMinorId)
typedef struct ComuFieldSeqReq
{
    u16 majorId;     // 0x00
    u16 minorId;     // 0x02
    u16 unk_04;      // 0x04
    u16 unk_06;      // 0x06
    u16 altMinorId;  // 0x08. Alternate minor id, always 0 here (the field root then derives it with K_Fldrc_GetAltMinorId)
    u8 unk_0a[0x12]; // 0x0a
} ComuFieldSeqReq;

u32 FUN_003bffa0(u32* eventId, u32* argument1, u32* argument2);

KwlnTask* comuTimerCreateRevMailSeqTask(KwlnTask* parent, u16 sceneResourceId);

#endif
