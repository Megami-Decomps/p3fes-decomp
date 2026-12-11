#ifndef MAIN_DAT_AUX_DATA_H
#define MAIN_DAT_AUX_DATA_H

#include "type.h"

/* The script integer slots (datGetAuxData / datSetAuxData index) that the code reads and writes by number. Slots 0x30..0x34 remember the last command / skill /
 * item / operation / support picked in the battle command menu (FLG_OPT_BATTLE_COMMAND_MEMORY: bcm_main.c reads and writes each); 0x35 is the floor
 * clndScrCmdStartSaveWindow stores before a save and clndEnterSavedLocation / clndUpdateAigesCalendarTask restore. */
typedef enum DatAuxSlot {
    DATAUX_BATTLE_COMMAND_MEMORY_COMMAND = 0x30,
    DATAUX_BATTLE_COMMAND_MEMORY_SKILL = 0x31,
    DATAUX_BATTLE_COMMAND_MEMORY_ITEM = 0x32,
    DATAUX_BATTLE_COMMAND_MEMORY_OPERATION = 0x33,
    DATAUX_BATTLE_COMMAND_MEMORY_SUPPORT = 0x34,
    DATAUX_SAVED_DUNGEON_FLOOR = 0x35
} DatAuxSlot;

/* Script integer slots; calendar consumers also test the stored words for negatives. */
s32 datGetAuxData(s32 idx);
void datSetAuxData(s32 idx, s32 value);

#endif
