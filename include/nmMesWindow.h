#ifndef NMMESWINDOW_H
#define NMMESWINDOW_H

#include "Utils.h"

/* The message window API of nmCmdList.c (the NmMesWindow global), without the NmContext/NmList callback types of
 * nmCmdList.h so units with their own nm declarations (the Fcl unity) can share it.
 *
 * Left in nmCmdList.h on purpose, because Fcl's retail callers need another form (measured):
 *   nmMesWindowGetCurrentChoice  `s8`: the definition only matches as s8, Fcl declares `s32`;
 *   fclDestroyMessage / nmMesWindowQueueCurrentChoice  Fcl declares `void`, the definition returns u32;
 *   nmMesWindowRequestCurrentMessage                 Fcl calls it unprototyped (full-width pass-through; `(u64)` demotes five Fcl functions). */
struct BmdHeader;

/* NmMesWindow::openState (nmMesWindowUpdateCurrent switches on it). */
typedef enum NmMesWindowState
{
    NMMESWIN_CLOSED   = 0, /* nmMesWindowUpdateCurrent returns without work; nmMesWindowCloseCurrent / Release / fclDestroyMessage set it */
    NMMESWIN_PRINTING = 1, /* set by nmMesWindowRequestCurrentMessage and nmMesWindowSetCurrentRunning(1); case 1 waits for itfMesMngGetRowState < 0 (the message row finished) */
    NMMESWIN_PRINTED  = 2, /* case 2: opens the queued choice and waits until the selection ends; nmMesWindowCurrentOpenState reports 0 for it while paused */
    NMMESWIN_CLOSING  = 3 /* case 3 calls nmMesWindowCloseCurrent(release) */
} NmMesWindowState;

/* One 0x10-byte message-window record (the nm message window, and the Fcl sound and message handles that share its layout). */
typedef struct NmMesWindow
{
    s32 handle;               // 0x00. Window handle, negative when none is open
    s8 openState;             // 0x04. 0 closed, 1 printing, 2 printed / choice active, 3 closing
    s8 paused;                // 0x05
    u8 pad_06[2];             // 0x06
    s32 pendingChoiceRecord;  // 0x08. Choice record queued by nmMesWindowQueueCurrentChoice, -1 when none; opened once in nmMesWindowUpdateCurrent state 2
    s8 defaultChoice;         // 0x0c. Entry the queued choice starts on (nmMesWindowSetCurrentDefaultChoice: 0 or 1)
    s8 choice;                // 0x0d. Latched answer: the choice cursor while the selection is active (nmMesWindowLatchChoice), read by nmMesWindowGetCurrentChoice
    u8 pad_0e[2];             // 0x0e
} NmMesWindow;

/* The Fcl sound handle ([0], 0x0095be80) and the nm message window ([1], 0x0095be90): retail indexes them as one array. */
extern NmMesWindow gFclMiscHandles[2];

void nmMesWindowInitRecord(struct NmMesWindow* record);
u8 nmMesWindowOpenCurrent(struct BmdHeader* message);
void nmMesWindowSetCurrentDefaultChoice(u8 flag);
u32 nmMesWindowGetCurrentCursor(void);
u32 nmMesWindowCloseCurrent(s32 release);
/* Retail Fcl consumes the full signed result; 003C78B4 loads it with lb. */
s32 nmMesWindowCurrentOpenState(void);
/* Retail Camp tests the full signed result at 0014e4b0 and 0014ffbc. */
s32 nmMesWindowGetCurrentChoice(void);
u32 nmMesWindowLatchChoice(void);
/* The shop checks the full result (003E711C-003E7124). */
u32 nmMesWindowCurrentHasOpenFrame(void);
void nmMesWindowSetCurrentString(s32 slot, const void* text);
void nmMesWindowSetCurrentRunning(s32 running);
void nmMesWindowInstallHandle(s32 index, struct BmdHeader *message);
void nmMesWindowReleaseHandle(int index);
/* Draw the item and effect text described by a category-specific item word. */
void nmHelpMessageDraw(s32 x, s32 y, f32 scale, u32 color, u32 style, u32 effect, u32 category, u32 item);

/* Handle slots of nmMesWindowInstallHandle / ReleaseHandle: 0..7 are the eight help banks datLoadHelpAndItemTables installs (g_data.c helpPaths order); 8, 0xb and 0xc are
 * screen slots the camp files reuse. The shop releases slot 9. */
typedef enum NmMessageHandle
{
    NM_HANDLE_WEAPON_HELP = 0x0,
    NM_HANDLE_ARMOR_HELP = 0x1,
    NM_HANDLE_BOOTS_HELP = 0x2,
    NM_HANDLE_ACCESSORY_HELP = 0x3,
    NM_HANDLE_ADD_EFFECT_HELP = 0x4,
    NM_HANDLE_ITEM_HELP = 0x5,
    NM_HANDLE_EVENT_ITEM_HELP = 0x6,
    NM_HANDLE_SKILL_HELP = 0x7,
    NM_HANDLE_QUEST_MESSAGES = 0x8,
    NM_HANDLE_SHOP_9 = 0x9, // Provisional name: The shop release does not establish who installs slot 9
    NM_HANDLE_COMU_HELP = 0xb,
    NM_HANDLE_MIXRAID_HELP = 0xc
} NmMessageHandle;

#endif
