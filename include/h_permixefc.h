#ifndef H_PERMIXEFC_H
#define H_PERMIXEFC_H

#include "Utils.h"
#include "h_cursor.h"
/* The `mode` of h_permixefcSetPartyPanelMode: the look of one party member's entry of the field status panel (h_permixefcSetPartyPnlSubMode maps it to a PartyPnlDrawMode). Names and
 * evidence: the w6-eff enum proposals and their review (docs/notes/recovery-inventory-64.md). */
typedef enum PartyPanelMode
{
    PARTY_PANEL_NORMAL = 0,      /* the survivors when the field fight ends (K_Encount) and after Y_StParts_FollowerReviveMember */
    PARTY_PANEL_FIGHT_START = 1, /* K_Encount_UpdateBattleTask for the first party member when the field fight is set up: an 18 frame burst, then the static fighting look */
    PARTY_PANEL_KNOCKED_OUT = 2, /* K_Encount_UpdateBattleTask for each member whose genus is defeated (together with the down animation) */
    PARTY_PANEL_LEVEL_UP = 3     /* Provisional name: one caller condition (aiLevel < persona level) and the sparkle effect: "level up" is inferred. K_Encount_UpdateBattleTask when `unit->aiLevel < datPersonaGetLevelByPcId(charId)` (the follower's level rose), together with the level-up script task: sparkles for 30 frames, then back to the previous look */
} PartyPanelMode;

void h_permixefcSetPartyPanelMode(KwlnTask* task, s32 pcId, s32 mode);
void h_permixefcSetPartyPanelVisible(KwlnTask* partyPanelTask, s32 visible);
void h_permixefcSetAreaPanelVisible(KwlnTask* task, u32 visible);

#define PARTY_PNL_TRANSITION_AFTER_SLIDE_IN 3
#define PARTY_PNL_TRANSITION_RESET 0x2 // Provisional name: No natural transition into this case is known.

#endif