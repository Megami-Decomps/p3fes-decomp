#ifndef _H_CAMP_ITEM_H
#define _H_CAMP_ITEM_H

#include "datCalendar.h"

/* Camp system menu task work, allocated at 001548a0. */
struct GsTransition;
struct MaestroBlobNode;
struct HSfdAsyncEntry;
struct RwTexture;
struct HCdvd;

enum CampSystemDiscSlot
{
    CAMP_SYSTEM_DISC_MIXRAID_HELP,
    CAMP_SYSTEM_DISC_QUEST_MESSAGES,
    CAMP_SYSTEM_DISC_DRAW,
    CAMP_SYSTEM_DISC_COUNT
};

typedef struct CampSystemMenuWork
{
    u32 state;
    s32 selectedRow;                          // 0x04
    struct KwlnTask* taskHandle;              // 0x08 task made by the Camp sprite-setup file task creator
    GsTransition* transitions;                // 0x0c
    struct GsTransition* entries;          // 0x10
    struct MaestroBlobNode* drawResources[2];  // 0x14
    struct HSfdAsyncEntry* textureRequest;     // 0x1c
    struct RwTexture* texture;                 // 0x20
    struct HCdvd* disc[CAMP_SYSTEM_DISC_COUNT]; // 0x24
    u32 entriesReady;                         // 0x30
    s32 unlockedDocuments[64];                // 0x34 Old Document indexes i whose flag 0x290 + i is set (gCampOldDocuments)
    s32 unlockedCount;                        // 0x134
    s32 unlockedScroll;
    s32 unlockedCursor;
    s32 fusionSpellScroll;                    // 0x140 Fusion Spells page: first visible spell
    s32 fusionSpellCursor;                    // 0x144
    s32 selectedQuest;                        // 0x148 Quest page: the selected Elizabeth request (0..2)
    s32 calendarMonth;
    s32 calendarDay;
    s32 configRow;                            // 0x154 Config page: the selected row (7 = confirm)
    s32 optionValues[7];                      // 0x158 Config option values (flags FLG_OPT_FIRST + i)
    s32 optionsFadeStep;                     // 0x174
    s32 fadeStep;                             // 0x178
} CampSystemMenuWork;
typedef char CampMenuWorkSizeCheck[(sizeof(CampSystemMenuWork) == 0x17c) ? 1 : -1];

#endif