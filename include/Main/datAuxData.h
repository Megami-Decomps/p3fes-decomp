#ifndef MAIN_DAT_AUX_DATA_H
#define MAIN_DAT_AUX_DATA_H

#include "type.h"

/* The script integer slots (datGetAuxData / datSetAuxData index) that the code reads and writes by number. Slots 0x30..0x34 remember the last command / skill /
 * item / operation / support picked in the battle command menu (FLG_OPT_BATTLE_COMMAND_MEMORY: bcm_main.c reads and writes each); 0x35 is the floor
 * clndScrCmdStartSaveWindow stores before a save and clndEnterSavedLocation / clndUpdateAigesCalendarTask restore. */
typedef enum DatAuxSlot {
    DATAUX_DUNGEON_COMMENT_LEVEL = 0xc,
    DATAUX_PLAY_TIME_FRAMES = 0x2f, // 30 ticks per second; preserved across cycles.
    DATAUX_BATTLE_COMMAND_MEMORY_COMMAND = 0x30,
    DATAUX_BATTLE_COMMAND_MEMORY_SKILL = 0x31,
    DATAUX_BATTLE_COMMAND_MEMORY_ITEM = 0x32,
    DATAUX_BATTLE_COMMAND_MEMORY_OPERATION = 0x33,
    DATAUX_BATTLE_COMMAND_MEMORY_SUPPORT = 0x34,
    DATAUX_SAVED_DUNGEON_FLOOR = 0x35,
    DATAUX_FLOOR_EFFECT_WEIGHT_PARTY_SPLIT = 0x36,
    DATAUX_FLOOR_EFFECT_WEIGHT_GOLD_SHADOWS = 0x37,
    DATAUX_SHUFFLE_COUNTER_LIMIT = 0x38,
    DATAUX_SHUFFLE_COUNTER = 0x39,
    DATAUX_FLOOR_EFFECT_COUNTDOWN_RELOAD = 0x3a,
    DATAUX_FLOOR_EFFECT_COUNTDOWN = 0x3b,
    DATAUX_FLOOR_EFFECT_CHANCE = 0x3c,
    DATAUX_FLOOR_EFFECT_WEIGHT_MORE_SHADOWS = 0x3d,
    DATAUX_FLOOR_EFFECT_WEIGHT_NO_SHADOWS = 0x3e,
} DatAuxSlot;

/* Script integer slots; calendar consumers also test the stored words for negatives. */
s32 datGetAuxData(s32 idx);
void datSetAuxData(s32 idx, s32 value);

#endif
