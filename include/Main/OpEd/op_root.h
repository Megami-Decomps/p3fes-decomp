#ifndef MAIN_OPED_OP_ROOT_H
#define MAIN_OPED_OP_ROOT_H

#include "Kernel/Kwln/kwlnTask.h"

/* Creates the opening/ending root task under parent and returns it. */
KwlnTask* opRootCreateTask(KwlnTask* parent);

/* OpRootWork::selectedItem while the root is in OPROOT_MODE_MAIN_MENU: the row of the 4-item list (named from the action each one runs; the row sprites were not read). */
typedef enum OpRootMenuItem
{
    OPROOT_ITEM_LOAD_GAME       = 0, /* Cross -> BGM stop + fade, opRootStartLoadGame (the memory card window in load mode); named from the action (the row sprites were not read) */
    OPROOT_ITEM_NEW_GAME        = 1, /* Cross -> gmRootSetResult(0) + fade-out + mode 7; gm_root: result 0 = clndCreateNewGameTask / Aiges calendar with datSetScenarioIndex(0) */
    OPROOT_ITEM_CONFIG          = 2, /* Cross -> mode 15 opRootStartConfigMenu (h_campSystemCreateConfigMenuDrawTask) */
    OPROOT_ITEM_RETURN_TO_GAME_SELECT = 3 /* Cross -> resets the selection and returns to the 2-item game list (opMenuShowGameList + select 0, mode 0x11 GAME_SELECT); named by its destination, not by sprite text (the w5 README's u-title route calls it RETURN TO TITLE) */
} OpRootMenuItem;

typedef enum OpRootFlags
{
    OPROOT_FLAG_RUNNING        = 0x1,
    OPROOT_FLAG_MEMCARD_TASK   = 0x2,
    OPROOT_FLAG_CONFIG_TASK    = 0x4,
    OPROOT_FLAG_MENU_KEY_LATCH = 0x8
} OpRootFlags;

void opLogoStartRaster(void);
void opMenuSelectItem(s32 index);
void opMenuSelectSecondItem(s32 index);

#endif
