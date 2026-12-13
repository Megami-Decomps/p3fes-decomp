#ifndef NMCMDLISTIDS_H
#define NMCMDLISTIDS_H

/* Flag bits, fade states and results of the command-list manager (nmCmdList.c, NmManager in nmSequence.h).
 *
 * Names and evidence: the w5-op enum proposals and their independent review (docs/notes/recovery-inventory-61.md). Confidence is high unless a row
 * says otherwise. No list of the tree is created modal: every nmCmdListCreate caller passes flags 0, so NMCMD_FLAG_MODAL is never set. */

/* NmManager::flags: the state bits, the per-frame input results the getters read, and the open / close requests the owners raise. */
#define NMCMD_FLAG_FINISHED      0x00000001 /* medium: set by nmCmdListApplyRequests for NMCMD_REQUEST_FINISH (nmCmdListRequestCloseAndFinish asks for NMCMD_REQUEST_FINISH | NMCMD_REQUEST_CLOSE), cleared by the open request; nmCmdListUpdate returns NMCMD_UPDATE_CLOSED_FINISHED instead of NMCMD_UPDATE_CLOSED for a closed list while it is set (the shop / Velvet Room tests == 3) */
#define NMCMD_FLAG_SHOWN         0x00000002 /* set when the fade-in starts (nmCmdListUpdateFade case 1), cleared when the fade-out ends (case 4); nmCmdListUpdate returns the closed result only while it is clear; nmCmdListGetStatus reports 1 / 0xc / 0x14 for shown / opening / closing ... */
#define NMCMD_FLAG_ACCEPTS_INPUT 0x00000004 /* set at the end of the fade-in (case 2), cleared by every request and at the start of the fade-out; nmCmdListUpdateInput reads the pad only while it is set (and 0x400 is clear); nmCmdListGetStatus returns it as 0x40000000 */
#define NMCMD_FLAG_IDLE          0x00000008 /* set at creation, cleared at the start of a fade, set again at its end; nmCmdListApplyRequests applies open / close requests only while it is set */
#define NMCMD_FLAG_CONFIRMED     0x00000010 /* set by nmCmdListUpdateInput when Cross is pressed (justPressed) and read by nmCmdListGetConfirmed; cleared at the start of every input pass */
#define NMCMD_FLAG_CANCELLED     0x00000020 /* set on Circle in nmCmdListUpdateInput, read by nmCmdListIsCancelled */
#define NMCMD_FLAG_DRAW_ITEMS    0x00000040 /* medium: set when the first fade-in starts and again at the end of every fade-out, never cleared ('has been opened' would be the truer word, w5rev-op); nmCmdListDraw runs the per-item draw pass (nmListRemoveCheckedNodes with the draw hook) only while it is set */
#define NMCMD_FLAG_FADING_IN     0x00000080 /* set with the shown flag at the start of the fade-in, cleared at its end; nmCmdListGetStatus returns 0xc while it is set */
#define NMCMD_FLAG_FADING_OUT    0x00000100 /* set at the start of the fade-out, cleared at its end; nmCmdListGetStatus returns 0x14; nmCmdListRequestClose refuses a second close while set */
#define NMCMD_FLAG_MODAL         0x00000200 /* set by nmCmdListCreate when its flags argument has bit 0 (the list opens itself); nmCmdListUpdate then returns the confirmed node's id or 1 for cancel */
#define NMCMD_FLAG_INPUT_LOCKED  0x00000400 /* nmCmdListLockInput sets, nmCmdListUnlockInput clears; nmCmdListUpdateInput skips the pad while set; nmCmdListGetStatus returns it as 0x80000000 */
#define NMCMD_FLAG_HORIZONTAL    0x00000800 /* added by nmCmdListAddFlags (fclCombineRootListNodeInit, fclShopMenuCreate with 0x800); nmCmdListUpdateInput reads Left / Right instead of Up / Down and nmCmdListDrawItem advances x instead of y */
#define NMCMD_FLAG_OWNER_DRAWS   0x00001000 /* set by nmCmdListCreate for every list and cleared by nobody (so in practice always set); nmCmdListUpdate calls nmCmdListDraw itself only while it is clear: the owners draw through their own draw task */
#define NMCMD_FLAG_MOVED_FORWARD    0x00002000 /* set when the cursor advanced down / right this frame (nmCmdListUpdateInput), read by nmCmdListGetMovedForward */
#define NMCMD_FLAG_MOVED_BACKWARD      0x00004000 /* set when the cursor went up / left, read by nmCmdListGetMovedBackward */
#define NMCMD_FLAG_PAGED_DOWN    0x00008000 /* R2 page move (nmCmdListPageDown) succeeded, read by nmCmdListWasPagedDown */
#define NMCMD_FLAG_PAGED_UP      0x00010000 /* L2 page move succeeded, read by nmCmdListWasPagedUp */
#define NMCMD_REQUEST_OPEN       0x00100000 /* nmCmdListRequestOpen; nmCmdListApplyRequests turns it into NMCMD_STATE_OPEN_START (the fade-in) */
#define NMCMD_REQUEST_CLOSE      0x00200000 /* nmCmdListRequestClose / nmCmdListRequestCloseAndFinish; nmCmdListApplyRequests turns it into NMCMD_STATE_CLOSE_START (the fade-out) */
#define NMCMD_REQUEST_FINISH     0x00400000 /* medium: nmCmdListRequestCloseAndFinish (with the close request); nmCmdListApplyRequests sets NMCMD_FLAG_FINISHED */

/* NmManager::state: the open / close fade (nmCmdListUpdateFade). */
typedef enum NmCmdListFadeState
{
    NMCMD_STATE_HIDDEN      = 0, /* nmCmdListUpdateFade case 0 (also the state after the fade-out ends) */
    NMCMD_STATE_OPEN_START  = 1, /* set by nmCmdListApplyRequests for the open request; case 1 starts the fade and falls into 2 */
    NMCMD_STATE_FADING_IN   = 2, /* alpha = ++frame * 255 / fadeInFrames until fadeInFrames */
    NMCMD_STATE_CLOSE_START = 3, /* set for the close request */
    NMCMD_STATE_FADING_OUT  = 4, /* alpha = 255 - ++frame * 255 / fadeOutFrames */
    NMCMD_STATE_SHOWN       = 5 /* set at the end of the fade-in; case 5 does nothing */
} NmCmdListFadeState;

/* The result of nmCmdListUpdate (all lists of the tree are non-modal: a non-modal list returns 0 while it is shown, and the closed results 2 and 3 once it is gone). */
typedef enum NmCmdListUpdateResult
{
    NMCMD_UPDATE_SHOWN           = 0, /* nmCmdListUpdate returns 0 while the list is shown */
    NMCMD_UPDATE_CANCELLED       = 1, /* modal lists (flag 0x200): Circle pressed (`value = nmCmdListIsCancelled; return 1`) */
    NMCMD_UPDATE_CLOSED          = 2, /* hidden, finish flag clear: fclShopMenuUpdate / fclRowMenuUpdate treat it as cancel */
    NMCMD_UPDATE_CLOSED_FINISHED = 3 /* medium: hidden after nmCmdListRequestCloseAndFinish asked for NMCMD_REQUEST_FINISH: the shop screens test `== 3` as 'the list is gone' */
} NmCmdListUpdateResult;

/* Low part of nmCmdListGetStatus, also returned by nmCmdListGetDisplayState.
 * These encodings are distinct from the internal flags and fade states above. */
typedef enum NmCmdListDisplayState
{
    NMCMD_DISPLAY_SHOWN      = 1,
    NMCMD_DISPLAY_HIDDEN     = 2,
    NMCMD_DISPLAY_FADING_IN  = 0x0c,
    NMCMD_DISPLAY_FADING_OUT = 0x14
} NmCmdListDisplayState;
#define NMCMD_STATUS_DISPLAY_MASK  0x0fffffff
#define NMCMD_STATUS_ACCEPTS_INPUT 0x40000000
#define NMCMD_STATUS_INPUT_LOCKED  0x80000000

/* nmHelpMessageDraw category */
typedef enum NmHelpCategory
{
    NM_HELP_ITEM = 0x0,
    NM_HELP_ITEM_WITH_EFFECT = 0x1,
    NM_HELP_EQUIPPED_SLOT = 0x2,
    NM_HELP_SKILL = 0x3,
    NM_HELP_CATEGORY_PERSONA_MYTH = 0x4,
    NM_HELP_REQUEST = 0x6,
    NM_HELP_COMU_HELP = 0x7,
    NM_HELP_MIXRAID_HELP = 0x8
} NmHelpCategory;

/* Overlap test for shown or fading, not a fourth display state. */
typedef enum NmCmdDisplayTest
{
    NMCMD_STATUS_SHOWN_OR_FADING_MASK = 0x5
} NmCmdDisplayTest;

#endif
