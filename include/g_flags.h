#ifndef FLAGS_H
#define FLAGS_H

#include "Utils.h"

// !! 'gGlobalFlags' array is in 'g_data.c' file !!

#define FLG_SEES_INVITATION_TRIGGERED           21   // idx 0 (1 << 21). Set before calling the invitation event (129/1).
#define FLG_EVENT_APR_21_STARTED                36   // idx 1 (1 << 4). set when the calendar starts the April 21 event (event 0x8d) after the morning timer
#define FLG_SHINJIRO_DEAD                       168  // idx 5 (1 << 8). Shinjiro is gone: fclShopMisc fclShopPartyListFill drops the pc 9 slot from the shop party list
#define FLG_EVENT_APR_27_STARTED                266  // idx 8 (1 << 10). set when the calendar starts the April 27 event (event 0x6f) after the morning timer
#define FLG_NAVI_FUUKA                          320  // idx 10 (1 << 0). Fuuka is the battle navigator (bpMiscGetSupportKind 1)
#define FLG_NAVI_MITSURU                        321  // idx 10 (1 << 1). Mitsuru is the battle navigator (bpMiscGetSupportKind 0); exclusive with FLG_NAVI_FUUKA
#define FLG_PARTY_CHECK_YUKARI                  322  // idx 10 (1 << 2). Yukari is listed on the camp's party status screen
#define FLG_PARTY_CHECK_AIGIS                   323  // idx 10 (1 << 3). Aigis is listed on the camp's party status screen
#define FLG_PARTY_CHECK_MITSURU                 324  // idx 10 (1 << 4). Mitsuru is listed on the camp's party status screen
#define FLG_PARTY_CHECK_JUNPEI                  325  // idx 10 (1 << 5). Junpei is listed on the camp's party status screen
#define FLG_PARTY_CHECK_AKIHIKO                 326  // idx 10 (1 << 6). Akihiko is listed on the camp's party status screen
#define FLG_PARTY_CHECK_KEN                     327  // idx 10 (1 << 7). Ken is listed on the camp's party status screen
#define FLG_PARTY_CHECK_SHINJIRO_OR_METIS       328  // idx 10 (1 << 8). Shinjiro/Metis is listed on the camp's party status screen
#define FLG_PARTY_CHECK_KOROMARU                329  // idx 10 (1 << 9). Koromaru is listed on the camp's party status screen
#define FLG_PARTY_CHECK_FUUKA                   330  // idx 10 (1 << 10). Fuuka is listed on the camp's party status screen
#define FLG_MENU_MEMBER_YUKARI                  336  // idx 10 (1 << 16). Yukari appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_AIGIS                   337  // idx 10 (1 << 17). Aigis appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_MITSURU                 338  // idx 10 (1 << 18). Mitsuru appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_JUNPEI                  339  // idx 10 (1 << 19). Junpei appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_FUUKA                   340  // idx 10 (1 << 20). Fuuka appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_AKIHIKO                 341  // idx 10 (1 << 21). Akihiko appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_KEN                     342  // idx 10 (1 << 22). Ken appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_SHINJIRO_OR_METIS       343  // idx 10 (1 << 23). Shinjiro/Metis appears in the equipment shop's party list and on the SEES social link card
#define FLG_MENU_MEMBER_KOROMARU                344  // idx 10 (1 << 24). Koromaru appears in the equipment shop's party list and on the SEES social link card
#define FLG_CAMP_MENU_DISABLED                  369  // idx 11 (1 << 17). the field's triangle button does not open the camp menu while set
#define FLG_OPT_VIBRATION                       387  // idx 12 (1 << 3). option: controller vibration (first of the 7 option flags FLG_OPT_FIRST..)
#define FLG_OPT_VOICE                           388  // idx 12 (1 << 4). option: event and battle voice
#define FLG_OPT_VOICE_AUTO_ADVANCE              389  // idx 12 (1 << 5). Voice-dependent auto page advance.
#define FLG_OPT_BATTLE_COMMAND_MEMORY           390  // idx 12 (1 << 6). option: the battle command menu opens on the last used command (aux data 0x30 / 0x31 / 0x33)
#define FLG_OPT_TACTICS_MEMORY                  391  // idx 12 (1 << 7). option: the party keeps its tactics between battles
#define FLG_OPT_BATTLE_WHEEL_RIGHT_FORWARD      392  // idx 12 (1 << 8). Right steps forward on the battle command wheel instead of Left.
#define FLG_OPT_CAMERA_INVERT                   393  // idx 12 (1 << 9). option: the field camera turns the other way (right stick)
#define FLG_COMU_EVENT_SET                      2432 // idx 76 (1 << 0). DatSocialLinkBlock::event_1e4 holds a pending event record
#define FLG_COMU_EVENT_248_SET                  2435 // idx 76 (1 << 3). DatSocialLinkBlock::event_248 holds the second scene boot record
#define FLG_COMU_MORNING_CLASS_DONE             2444 // idx 76 (1 << 12). the morning class scene played today (comuTimerStepClass sets it; at the afternoon period the step stops at once when it is set)
#define FLG_CLND_SKIP_SOUCHOU_ACTION            2560 // idx 80 (1 << 0). clndSouchouSeq runs no day-start action while it is set (cleared by clndResetDailyGuards every morning; the writers are in the event scripts)
#define FLG_CLND_SKIP_EVENING_SEQ               2561 // idx 80 (1 << 1). clndYoruSeq skips the Siteibi event / social link timer process of the evening slot while it is set, and clears it at the end of the slot (clndStartDay clears it too)
#define FLG_CLND_SKIP_LATE_NIGHT_SEQ            2562 // idx 80 (1 << 2). clndSinyaSeq skips the Siteibi event / social link timer process of the late-night slot while it is set (clndStartDay clears it)
#define FLG_CLND_DARK_HOUR_SEQ_ENABLED          2563 // idx 80 (1 << 3). clnd25Seq runs the Dark Hour slot's Siteibi event / social link timer process only when it is set, and clears it first; kwlnInitGameData sets it at game start
#define FLG_PENDING_DUNGEON                     2565 // idx 80  (1 << 5). When activated and time is dark hour, tp to tartarus 1F
#define FLG_DAY_IS_MONDAY                       2568 // idx 80  (1 << 8)
#define FLG_DAY_IS_TUESDAY                      2569 // idx 80  (1 << 9)
#define FLG_DAY_IS_WEDNESDAY                    2570 // idx 80  (1 << 10)
#define FLG_DAY_IS_THURSDAY                     2571 // idx 80  (1 << 11)
#define FLG_DAY_IS_FRIDAY                       2572 // idx 80  (1 << 12)
#define FLG_DAY_IS_SATURDAY                     2573 // idx 80  (1 << 13)
#define FLG_DAY_IS_SUNDAY                       2574 // idx 80  (1 << 14). DAYOFF flag is also activated when it's sunday
#define FLG_DAY_IS_DAYOFF                       2575 // idx 80  (1 << 15). Holiday or sunday
#define FLG_COMU_REQ_REVERSE_LINK               2580 // idx 80 (1 << 20). script request: the social link event turns the active link reversed (comuEventExecStep clears 0xa14..0xa17 before a step and applies the raised ones after it)
#define FLG_COMU_REQ_REPAIR_LINK                2581 // idx 80 (1 << 21). script request: the event repairs (un-reverses) the active link
#define FLG_COMU_REQ_BREAK_LINK                 2582 // idx 80 (1 << 22). script request: the event breaks (cuts) the active link
#define FLG_COMU_REQ_MEND_LINK                  2583 // idx 80 (1 << 23). script request: the event mends a broken link
#define FLG_COMU_NEGLECTED                      2605 // idx 81 (1 << 13). the active social link has not been met for longer than gComuNeglectDays
#define FLG_MAP_STUD_HELP_SEEN                  2680 // idx 83  (1 << 24). "When you speak to this student, the Town Map will be displayed."
#define FLG_HERO_FORCE_GREAT                    2682 // idx 83 (1 << 26). forces the hero's condition to GREAT; has help message 6
#define FLG_TIME_IS_EARLY_MORN                  2688 // idx 84  (1 << 0). Early morning
#define FLG_TIME_IS_MORNING                     2689 // idx 84  (1 << 1)
#define FLG_TIME_IS_LUNCH                       2690 // idx 84  (1 << 2)
#define FLG_TIME_IS_AFTERNOON                   2691 // idx 84  (1 << 3)
#define FLG_TIME_IS_AFTER_SCHOOL                2692 // idx 84  (1 << 4)
#define FLG_TIME_IS_EVENING                     2693 // idx 84  (1 << 5)
#define FLG_TIME_IS_LATE_NIGHT                  2694 // idx 84  (1 << 6)
#define FLG_TIME_IS_DARK_HOUR                   2695 // idx 84  (1 << 7)
#define FLG_HERO_SICK_RECOVERY_30               2702 // idx 84 (1 << 14). sick hero recovers 30 faster tonight (cleared after the update)
#define FLG_HERO_SICK_RECOVERY_60               2703 // idx 84 (1 << 15). sick hero recovers 60 faster tonight
#define FLG_COND_HELP_SICK_TO_GOOD              2709 // idx 84 (1 << 21). hero condition help message 0 pending: previous SICK, now GOOD (no cure flag)
#define FLG_COND_HELP_STAY_SICK                 2710 // idx 84 (1 << 22). hero condition help message 1 pending: previous SICK, still SICK
#define FLG_COND_HELP_TIRED_TO_SICK             2711 // idx 84 (1 << 23). hero condition help message 2 pending: previous TIRED, now SICK
#define FLG_COND_HELP_SCHEDULED_SICK            2712 // idx 84 (1 << 24). hero condition help message 3 pending: the calendar table made the hero SICK (condition 5)
#define FLG_COND_HELP_SCHEDULED_TIRED           2713 // idx 84 (1 << 25). hero condition help message 4 pending: the calendar table made the hero TIRED (condition 3)
#define FLG_COND_HELP_TIRED_TO_GOOD             2714 // idx 84 (1 << 26). hero condition help message 5 pending: previous TIRED, now GOOD (no cure flag)
#define FLG_COND_HELP_GOOD_TO_GREAT             2715 // idx 84 (1 << 27). hero condition help message 7 pending: now GREAT (from GOOD, or scheduled as condition 2)
#define FLG_COND_HELP_GREAT_TO_GOOD             2716 // idx 84 (1 << 28). hero condition help message 8 pending: previous GREAT, now GOOD
#define FLG_COND_HELP_STAY_TIRED                2717 // idx 84 (1 << 29). hero condition help message 9 pending: previous TIRED, still TIRED
#define FLG_HERO_CURED                          2718 // idx 84 (1 << 30). the hero is turned GOOD tonight from SICK or TIRED
#define FLG_COND_HELP_SICK_CURED                2719 // idx 84 (1 << 31). hero condition help message 10 pending: previous SICK, now GOOD with FLG_HERO_CURED set
#define FLG_COND_HELP_TIRED_CURED               2765 // idx 86 (1 << 13). hero condition help message 11 pending: previous TIRED, now GOOD with FLG_HERO_CURED set
#define FLG_COND_HELP_SICK_RECOVERY_BONUS       2766 // idx 86 (1 << 14). hero condition help message 12 pending: previous SICK, now GOOD with a sick recovery bonus flag (0xa8e / 0xa8f)
#define FLG_ENEMY_EXP_X1_3                      3024 // idx 94 (1 << 16). enemy experience x1.3 (datCalcGetEnemyExperience)
#define FLG_SHUFFLE_MONEY_DOUBLE                3025 // idx 94 (1 << 17). shuffle time: the money card pays double
#define FLG_FATIGUE_DOUBLE                      3026 // idx 94 (1 << 18). party fatigue rolls are doubled (cleared every morning)
#define FLG_CLND_EVENING_IN_ROOM                3028 // idx 94 (1 << 20). the evening starts in the hero's room (field 7 / 1, marker 5) instead of the dorm lounge: comuTimerStepYoruEnterDorm; in the daily block 0xbd0..0xbff that clndStartDay clears every morning
#define FLG_CLND_MORNING_EVENT_321_DUE          3038 // idx 94 (1 << 30). the school-morning step plays event 0x321 first when it is set (comuTimerStepAsaCheckHidukeDue); in the daily block 0xbd0..0xbff; the comuTable flag changes set it on 25 dates (exam weeks and story days)
#define FLG_ROOM_HELP_SEEN                      3086 // idx 96  (1 << 14). "If you go back into your room, it will become midnight"
#define FLG_FIELD_REVIVE_DEAD_PC                3105 // idx 97 (1 << 1). party members that are dead come back with 1 HP when the field is entered / after a field battle
#define FLG_FORCE_FIELD_PARTY_PANEL_ELIGIBLE    3111 // idx 97 (1 << 7). Makes the field eligible even after the Forest exclusion.
#define FLG_HERO_HANDS_IN_POCKET                3125 // idx 97  (1 << 21)
#define FLG_FIELD_ENEMY_ENGAGE_ANY_LEVEL        3173 // idx 99 (1 << 5). medium: K_FldEvent_WillEnemyEngage returns true at once while it is set, skipping the level comparison; the enemy think procs of y_stparts.c test it too (the setter is outside the recovered code)
#define FLG_TARTARUS_TUTORIAL_SHADOW_1          3574 // idx 111 (1 << 22). cleared when the first Tartarus tutorial shadow's battle starts
#define FLG_TARTARUS_TUTORIAL_SHADOW_2          3575 // idx 111 (1 << 23). cleared when the second tutorial shadow's battle starts
#define FLG_TARTARUS_TUTORIAL_SHADOW_3          3576 // idx 111 (1 << 24). cleared when the third tutorial shadow's battle starts
#define FLG_TARTARUS_TUTORIAL_SHADOW_4          3577 // idx 111 (1 << 25). cleared when the fourth tutorial shadow's battle starts
#define FLG_SCENARIO_ANSWER                     4101 // idx 128 (1 << 5). set at a new game of The Answer (datGetScenarioMode() != 0)
#define FLG_SCENARIO_JOURNEY                    4102 // idx 128 (1 << 6). set at a new game of The Journey (datGetScenarioMode() == 0)
#define FLG_PERSONA_STOCK_9                     4608 // idx 144 (1 << 0). hero persona stock of 9 (datPersonaGetHeroStockCapacity)
#define FLG_PERSONA_STOCK_10                    4609 // idx 144 (1 << 1). hero persona stock of 10
#define FLG_PERSONA_STOCK_12                    4610 // idx 144 (1 << 2). hero persona stock of 12
#define FLG_FUSION_MULTI_UNLOCKED               4617 // idx 144 (1 << 9). the Velvet Room offers the multi-persona fusion kinds (spreads 2..4)
#define FLG_PERSONA_STOCK_6                     4620 // idx 144 (1 << 12). hero persona stock of 6
#define FLG_PERSONA_STOCK_8                     4621 // idx 144 (1 << 13). hero persona stock of 8
#define FLG_FUSION_HEART_ITEM_EXPLAINED         4622 // idx 144 (1 << 14). the one-time Heart Item explanation (message record 16) was shown
#define FLG_TACTIC_CONSERVE_SP                  4634 // idx 144 (1 << 26). the Conserve SP tactic is unlocked (tactics list)
#define FLG_TACTIC_KNOCK_DOWN                   4635 // idx 144 (1 << 27). the Knock Down tactic is unlocked
#define FLG_TACTIC_ATTACK_FALLEN                4636 // idx 144 (1 << 28). the Attack Fallen tactic is unlocked
#define FLG_TACTIC_FULL_ASSAULT                 4637 // idx 144 (1 << 29). the Full Assault tactic is unlocked
#define FLG_TACTIC_SAME_TARGET                  4638 // idx 144 (1 << 30). the Same Target tactic is unlocked
#define FLG_FUSION_MESSIAH_UNLOCKED             4834 // idx 151 (1 << 2). Journey: f026_050_init phase 2, if 0xc58 clear, sets 0x12e2 before raising link 29. Also imported/carried; not a rank test. See docs/data-tables.md.
#define FLG_ORACLE_USED                         4864 // idx 152 (1 << 0). set when the support's Oracle action ran (btlActionInitStateAssist); the command menu then marks Oracle as spent
#define FLG_BTL_FUSION_SPELL_MESSAGE_SEEN       4865 // idx 152 (1 << 1). the first fusion-spell message (the hero's name) was shown: bpe_main.c opens it only while this is clear, then sets it
#define FLG_BATTLE_TUTORIAL_BASIC_SEEN          4870 // idx 152 (1 << 6). the basic battle tutorial was shown
#define FLG_BATTLE_TUTORIAL_1_SEEN              4871 // idx 152 (1 << 7). battle tutorial 1 (Tartarus tutorial shadow 1) was shown
#define FLG_BATTLE_TUTORIAL_2_SEEN              4872 // idx 152 (1 << 8). battle tutorial 2 (Tartarus tutorial shadow 2) was shown
#define FLG_BATTLE_TUTORIAL_3_SEEN              4873 // idx 152 (1 << 9). battle tutorial 3 (Tartarus tutorial shadow 3) was shown
#define FLG_BATTLE_TUTORIAL_4_SEEN              4874 // idx 152 (1 << 10). battle tutorial 4 (Tartarus tutorial shadow 4) was shown
#define FLG_NEW_CYCLE_INITIALIZED               4880 // idx 152 (1 << 16). Set after restoring new-cycle data; also checked by shops and model selection.
#define FLG_DIFFICULTY_EASY                     4881 // idx 152 (1 << 17). difficulty Easy: datScriptRunFormula picks the first formula table, enemy exp x1.2
#define FLG_NAVI_DISABLED                       4887 // idx 152 (1 << 23). no battle navigator (bpMiscGetSupportKind 2)
#define FLG_SHUFFLE_DOUBLE_DRAW                 4888 // idx 152 (1 << 24). shuffle time: the card draw may double (gBrCardDoubleDrawChance)
#define FLG_DIFFICULTY_HARD                     4889 // idx 152 (1 << 25). difficulty Hard: second formula table, larger damage / ailment / evade multipliers
#define FLG_BTL_FIRST_VOICE_YUKARI              4951 // idx 154 (1 << 23). Yukari's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_BTL_FIRST_VOICE_AIGIS               4952 // idx 154 (1 << 24). Aigis's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_BTL_FIRST_VOICE_MITSURU             4953 // idx 154 (1 << 25). Mitsuru's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_BTL_FIRST_VOICE_JUNPEI              4954 // idx 154 (1 << 26). Junpei's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_BTL_FIRST_VOICE_AKIHIKO             4955 // idx 154 (1 << 27). Akihiko's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_BTL_FIRST_VOICE_KEN                 4956 // idx 154 (1 << 28). Ken's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_BTL_FIRST_VOICE_SHINJIRO_OR_METIS   4957 // idx 154 (1 << 29). Shinjiro/Metis's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_BTL_FIRST_VOICE_KOROMARU            4958 // idx 154 (1 << 30). Koromaru's first battle voice line of btlVoiceSelectPersonaSummon was played
#define FLG_CLND_MORNING_ROLL_DONE              5122 // idx 160 (1 << 2). the morning sequence's fatigue roll was done today (cleared by clndResetDailyGuards at the day change)
#define FLG_CLND_SKIP_TARGET_SET                5123 // idx 160 (1 << 3). today's skip-to-time target was recorded
#define FLG_CLND_SCHEDULED_CONDITION_DONE       5125 // idx 160 (1 << 5). the calendar's scheduled condition changes of today were applied (clndApplyScheduledConditions)
#define FLG_CLND_CONDITION_UPDATE_DONE          5126 // idx 160 (1 << 6). the daily physical condition update ran today (clndUpdatePartyConditions)
#define FLG_HIDE_DATE_HUD                       5127 // idx 160 (1 << 7)
#define FLG_CLND_ACTION_RUNNING                 5136 // idx 160 (1 << 16). a calendar time action runs (the field root update waits)
#define FLG_FIELD_SHORTEN_REAPER_LIMIT          5137 // idx 160 (1 << 17). medium: after a battle K_FldEvent_UpdateFldEventTask shortens the Reaper's limit (K_FldUnit_ShortenReaperLimit(task, 2)) and clears it; K_Field_UpdateRootTask clears it at every field load; the Shuffle Time result sets it when the card work's flag 0x1000 is set (sfl_root.c sflRootEndShuffle)
#define FLG_EVENT_GAMEOVER_CHOICE               5139 // idx 160 (1 << 19). medium: the player's answer on the Game Over screen: "CustomEvent GameOver" (evtCustomEventUpdateGameOverTask) clears it for the first choice and sets it for the second; gmRootUpdate (state 2) restarts the calendar when it is set and the opening when it is clear
#define FLG_FIELD_ENEMY_SPAWN_OFF               5141 // idx 160 (1 << 21). no random field enemies and no Reaper while set
#define FLG_BR_SHUFFLE_TUTORIAL_SEEN            5142 // idx 160 (1 << 22). the shuffle-time tutorial message of the result screen (message 7) was shown: brRootUpdateShuffleRootTask shows it once, then message 6
#define FLG_CAMP_PORTAL_ITEM_USED               5143 // idx 160 (1 << 23). a portal item (consumable effect 0xe9) was used from the camp: the camp closes and the field runs a script
#define FLG_INHIBIT_PLAY_TIME_INCREMENT         5144 // idx 160 (1 << 24). Skip the game-root play time increment.
#define FLG_EVENT_PLAYING                       5145 // idx 160 (1 << 25). an event scene is playing: set when the event viewer starts its session (evtEventViewerBeginSession, called by evtEventViewerUpdateStart), cleared by evtEventViewerDestroyTask; fclBankManagerCloseAllAndFlush ends the bust-up slots only while it is clear
#define FLG_SFD_ALLOC_MAY_FAIL                  5146 // idx 160 (1 << 26). set around the SFD movie's buffer allocations: H_ChkMem_RwAllocateRaw returns NULL instead of asserting
#define FLG_BATTLE_MC                           5147 // idx 160 (1 << 27)
#define FLG_CLND_CONDITION_UPDATED              5148 // idx 160 (1 << 28). clndUpdatePartyConditions finished the night's condition update (clndUpdateDayChgDrawTask consumes it)
#define FLG_HERO_DIED                           5149 // idx 160 (1 << 29). medium: like FLG_HIDE_DATE_HUD, it makes the date HUD slide off screen (datCalendar.c reads both); the hero-death paths set it (battle.c, k_event.c, k_command.c time limit over) and so do the Terminal Point screen (y_stparts.c, cleared when it exits), the camp fade and the scenario starts (kwln.c): a general "hide the date HUD" bit more than a death marker
#define FLG_CLND_HIDE_MOON_COUNTDOWN            5152 // idx 161 (1 << 0). clndDrawDayParts draws the days-until-full-moon digits only while it is clear; the comuTable flag changes set it once, on 3/3
#define FLG_NOW_LOADING_HIDDEN                  5153 // idx 161 (1 << 1). the NOW LOADING icon (nowLoadingDrawIcon) is drawn only while it is clear: set while a day / time change animation of the date HUD plays (clndUpdateDayPartsDrawTask) and while the Tartarus stratum transition runs (k_dungeon.c)
#define FLG_MC_ALT_SAVE_ID                      5154 // idx 161 (1 << 2). memory card paths use the BASLUS-99998 / 99999 save ids instead of BASLUS-21621
#define FLG_REAPER_SPAWNED                      5155 // idx 161 (1 << 3). the Reaper has been created on this floor (cleared when the enemy pop scheduler starts)
#define FLG_MES_RW_ALLOC                        5156 // idx 161 (1 << 4). itfMes message objects allocate with RwMalloc instead of H_Malloc

#define FLG_COMU_ANY_LINK_REVERSED             2439 // Provisional name: the reversal setter raises this bit; there is no reader in C to establish the global lifetime.
#define FLG_COMU_ANY_LINK_BROKEN               2440 // Provisional name: the break setter raises this bit; there is no reader in C to establish the global lifetime.
#define FLG_COMU_UNK_0989                      2441 // comuEventExecStep sets it on hangout step 1; a script reader is needed to know what it signals.
#define FLG_CLND_SCHOOL_ACTIVITY_DAY           2696 // Provisional name: K_Misc_UpdateDayTypeFlags includes three holiday ranges whose activities are not all verified.
#define FLG_CLND_DAY_OFF                       2697 // Provisional name: the complement of the morning setter's school-activity test; not the general holiday predicate.

/* Flag banks addressed as base + index (or base - pcId): the aliases below are not looked up by value. */
#define FLG_COMU_RANK_READY_BASE               1024 // Provisional name: rank flag A; set and not DONE is datHasPendingSocialLinkRankUp's predicate, but the script-side lifecycle is unknown.
#define FLG_COMU_RANK_DONE_BASE                1040 // Provisional name: rank flag B; it excludes the rank from the pending test, but not all of its writers are identified.
#define FLG_COMU_REVERSED_BASE                 2304 // Bank of 30, indexed by link; written by datSetSocialLinkReversedFlag.
#define FLG_COMU_PENDING_BASE                  2336 // Provisional name: the setter stamps the date; whether the bank solely queues a reversal needs a route or script reader.
#define FLG_COMU_BROKEN_BASE                   2368 // Bank of 30, indexed by link; written by datSetSocialLinkBrokenFlag.
#define FLG_COMU_CALLED_BASE                   2512 // Provisional name: Comu_MarkLinkCalled runs from the phone task; the precise set of call outcomes that mark it is unverified.
#define FLG_OPT_FIRST                           387  // idx 12 (1 << 3). First of the 7 option flags (FLG_OPT_VIBRATION ..): kwln.c and the options screen address them as FLG_OPT_FIRST + panel
#define FLG_OPT_COUNT                           7    // Number of option flags starting at FLG_OPT_FIRST
#define FLG_COMU_INVITED_BASE                   2400 // idx 75 (1 << 0). link 0..29: FLG_COMU_INVITED_BASE + link. The link already made its invitation at its current rank: comuEventExecStep sets it at the end of an invitation record and clears it when the link ranks up, comuSasoiCanInvite requires it clear (a bank of 30 flags)
#define FLG_SICK_RECOVERY_30_BASE               2606 // idx 81 (1 << 14). pc 2..10: FLG_SICK_RECOVERY_30_BASE - pcId, a sick member recovers 30 faster tonight (the hero uses FLG_HERO_SICK_RECOVERY_30)
#define FLG_SICK_RECOVERY_60_BASE               2624 // idx 82 (1 << 0). pc 2..10: FLG_SICK_RECOVERY_60_BASE - pcId, 60 faster (the hero uses FLG_HERO_SICK_RECOVERY_60)
#define FLG_FUSION_SPELL_FIRST                  5072 // idx 158 (1 << 16). Fusion spell n's unlock flag is FLG_FUSION_SPELL_FIRST + n: the camp's fusion spell list (h_campSystemDrawFusionSpellRecord) shows row n only when it is set

#define FLG_EARLY_END_DAYPART_TRANSITION       335  // idx 10 (1 << 15). The early return in clndDayPartsStartTransition clears CLND_ACTION_RUNNING after caching date/time.
#define FLG_ANSWER_DNG07_DORM_VARIANT          728  // idx 22 (1 << 24). For Answer dorm selects minor +300 rather than +200.
#define FLG_USE_AGS_ASSETS                     752  // idx 23 (1 << 16). Answer branch chooses AGS rather than AGS2 panel and result; model path also switches bc001f vs bc001f_c9.
#define FLG_DORM_SLEEP_SELECTED                2564 // idx 80 (1 << 4). comu_bed_in sets this for the sleep choice; clndStartDay clears it.
#define FLG_EXAM_SCORE_CREDIT                  2576 // idx 80 (1 << 16). After E900_010, siken_002 checks this bit, adds five to aux 116 and clears it.
#define FLG_STAFF_ROLL_A                       2958 // idx 92 (1 << 14). Selects staff roll 0x20 rather than 0x21 and the white rather than dark clear.
#define FLG_HARVEST_SPOILS_ROLL                3032 // idx 94 (1 << 24). Replaces spoils roll limit 200 with 200/3; script setter god_of_harvests.
#define FLG_HARVEST_FUSION_ACCIDENT_ROLL       3037 // idx 94 (1 << 29). Selects alternate accidentMode rolls; script setter god_of_harvests.
#define FLG_SKIP_FIELD_BATTLE_FATIGUE_ROLL     3106 // idx 97 (1 << 2). set_tartaros toggles flag; bypasses 50% datUnitUpdatePcFatigue call after field fight.
#define FLG_SANADA_EVENT_MODEL_VARIANT         3119 // idx 97 (1 << 15). call_sanada_event sets, mall init clears; selects model 0x500 plus matching idle/walk/run variants.
#define FLG_SHUFFLE_SKIP_CHANCE_C              3168 // idx 99 (1 << 0). set_member clears then conditionally sets; bypasses chanceC roll in card builder.
#define FLG_DORM_EVENT_VARIANT                 3584 // idx 112 (1 << 0). The dorm variant changes BGM and selects hero model 0x105.
#define FLG_MONORAIL_EVE147_CUE                3641 // idx 113 (1 << 25). Monorail only: EVE_719 vs 720.
#define FLG_SCHOOL_EVENT_VARIANT               3680 // idx 115 (1 << 0). The school variant changes ambience and selects hero model 0x104.
#define FLG_F033_DEEP_BREATH_BGM               3823 // idx 119 (1 << 15). f033_001_init sets and set_tartaros clears; StartFieldBgm chooses HSND_BGM_DEEP_BREATH.
#define FLG_BTL_KILLED_REAPER                  4097 // idx 128 (1 << 1). Defeating charId 0xc1 sets resultBonusFlags bit 0, latched here at battle end.
#define FLG_VELVET_REQUESTS_INTRO_SEEN         4612 // idx 144 (1 << 4). comu_velvet_room tests flag==0 then COMM 0 rows 89/90 before setting the flag.
#define FLG_VELVET_COMPENDIUM_INTRO_SEEN       4614 // idx 144 (1 << 6). comu_velvet_room tests flag==0 then COMM 0 row 92 or 91 before setting the flag.
#define FLG_COMPANY_SHOP_HIDE_DATE             4639 // idx 144 (1 << 31). npc_company brackets the flag; shop sets HIDE_DATE_HUD entering, clears on release.
#define FLG_MONORAIL_WIN_EVE149                4960 // idx 155 (1 << 0). Inside override returns 0x1bc unless eve_151 flag wins.
#define FLG_MONORAIL_WIN_EVE151                4961 // idx 155 (1 << 1). First override returns 0x1ba when set by eve_151.
#define FLG_MONORAIL_WIN_OVERRIDE              4962 // idx 155 (1 << 2). Gates the two result-index overrides.
#define FLG_TIME25_FADE_PENDING                5138 // idx 160 (1 << 18). Time25 task creation sets it; Dark Hour fade-in clears and requests 40-frame HFADE_DAY.
#define FLG_KEEP_SMAP_MARKED_CELLS             5140 // idx 160 (1 << 20). Suppresses clearing the 256 marked cells only, not all markers.
#define FLG_BOSS_1A4_CHAR115_SCENE_STARTED      5616 // idx 175 (1 << 16). Set on entry to the 1A4 character 0x115 scene, before playback.
#define FLG_EREBUS_VOICE_SCENE_SEEN            5631 // idx 175 (1 << 31). Scene 1B4 tests then latches before first-only packet sequence.

#define FLG_CAMP_COMU_INCLUDE_BUSTUP_7               26 /* idx 0 (1 << 26) */ // Provisional name: Not proof of a specific party join event.
#define FLG_SHOP_MEMBER_152_AVAILABLE                82 /* idx 2 (1 << 18) */ // Provisional name: Only this party-list special case was found.
#define FLG_SHOP_MENU_4_ALT_PRESET                  368 /* idx 11 (1 << 16) */ // Provisional name: Underlying progress event is unknown.
#define FLG_SKIP_BATTLE_CONDITION_CHECK             370 /* idx 11 (1 << 18) */ // Provisional name: Single battle consumer; wider purpose not established.
#define FLG_PARAM_UD_STAT_UPDATE                   2443 /* idx 76 (1 << 11) */ // Provisional name: The stat update sets this flag, but its lifetime is unknown.
#define FLG_UWAKI_LINK_PENDING                     2584 /* idx 80 (1 << 24) */ // Provisional name: No setter to establish relationship status or duration.
#define FLG_MORNING_SKIP_DAYPART_GATE              3039 /* idx 94 (1 << 31) */ // Provisional name: Exact visual change not established.
#define FLG_BTL_KILLED_0C2                         4098 /* idx 128 (1 << 2) */ // Provisional name: No specific named enemy, only a placeholder char id; script reader unknown.
#define FLG_BTL_KILLED_0C3                         4099 /* idx 128 (1 << 3) */ // Provisional name: No specific named enemy, only a placeholder char id; script reader unknown.
#define FLG_BTL_KILLED_0C4                         4100 /* idx 128 (1 << 4) */ // Provisional name: No specific named enemy, only a placeholder char id; script reader unknown.
#define FLG_BRF_EQUIPMENT_CHANGED_YUKARI           4625 /* idx 144 (1 << 17) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BRF_EQUIPMENT_CHANGED_AIGIS            4626 /* idx 144 (1 << 18) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BRF_EQUIPMENT_CHANGED_MITSURU          4627 /* idx 144 (1 << 19) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BRF_EQUIPMENT_CHANGED_JUNPEI           4628 /* idx 144 (1 << 20) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BRF_EQUIPMENT_CHANGED_AKIHIKO          4630 /* idx 144 (1 << 22) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BRF_EQUIPMENT_CHANGED_KEN              4631 /* idx 144 (1 << 23) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BRF_EQUIPMENT_CHANGED_SHINJIRO_OR_METIS 4632 /* idx 144 (1 << 24) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BRF_EQUIPMENT_CHANGED_KOROMARU         4633 /* idx 144 (1 << 25) */ // Provisional name: No reader proving how long equipment-changed holds; preset changes only.
#define FLG_BLOCK_AF_PACK_CREATE                   5120 /* idx 160 (1 << 0) */ // Provisional name: Only the AF pack path tests it; no setter is known.
#define FLG_BTL_LIST_MENU_OPEN_1409                5129 /* idx 160 (1 << 9) */ // Provisional name: Both toggled together; no separate meaning established.
#define FLG_BTL_LIST_MENU_OPEN_140C                5132 /* idx 160 (1 << 12) */ // Provisional name: Both toggled together; no separate meaning established.
/* 0x141e: datApplySaveChunk can restore it; datClearFlagAll clears it. No specific retail setter or
 * clear found. Clearing alone does not replay an active ID (see docs/engine-audio.md). */
#define FLG_SKIP_BGM_CHANNEL_START                 5150 /* idx 160 (1 << 30) */ // Provisional name: No specific producer found to establish the intended lifetime.

#define FLG_MAX 5632

#define FLG_ARR_SIZE (FLG_MAX / 32)

/* The flag API over gGlobalWork.flags (g_data.c); units that only test or set flags include this, not g_data.h. */
u32 datGetFlag(s32 bit);
void datSetFlag(s32 bit, u32 enabled);
void datSetFlagOn(s32 bit);
void datClearFlag(s32 bit);
s32 datIsFlagSet(s32 bit);

/* The word and the bit of a flag inside gGlobalWork.flags (datGetFlag tests flags[bit >> 5] & (1 << (bit & 31))). The FLG_MASK_* constants name the bit of the
 * flags that code tests as a whole word (`gGlobalWork.flags[word] & mask`), for example the option word 12, the hero persona stock word 144 (0x90) and the difficulty word 152. */
#define FLG_WORD(flag) ((flag) >> 5)
#define FLG_MASK(flag) (1 << ((flag) & 31))
#define FLG_MASK_PERSONA_STOCK_9 (1 << 0)
#define FLG_MASK_PERSONA_STOCK_10 (1 << 1)
#define FLG_MASK_PERSONA_STOCK_12 (1 << 2)
#define FLG_MASK_OPT_VIBRATION (1 << 3)
#define FLG_MASK_OPT_VOICE (1 << 4)
#define FLG_MASK_OPT_BATTLE_COMMAND_MEMORY (1 << 6)
#define FLG_MASK_PERSONA_STOCK_6 (1 << 12)
#define FLG_MASK_PERSONA_STOCK_8 (1 << 13)
#define FLG_MASK_DIFFICULTY_EASY (1 << 17)
#define FLG_MASK_DIFFICULTY_HARD (1 << 25)

/* Each mask is the bit of its flag (a compile-time check: FLG_MASK_* and the FLG_* index agree). */
typedef char FlgMaskCheck[(FLG_MASK_PERSONA_STOCK_9 == FLG_MASK(FLG_PERSONA_STOCK_9) && FLG_MASK_PERSONA_STOCK_10 == FLG_MASK(FLG_PERSONA_STOCK_10) &&
                           FLG_MASK_PERSONA_STOCK_12 == FLG_MASK(FLG_PERSONA_STOCK_12) && FLG_MASK_OPT_VIBRATION == FLG_MASK(FLG_OPT_VIBRATION) &&
                           FLG_MASK_OPT_VOICE == FLG_MASK(FLG_OPT_VOICE) && FLG_MASK_OPT_BATTLE_COMMAND_MEMORY == FLG_MASK(FLG_OPT_BATTLE_COMMAND_MEMORY) &&
                           FLG_MASK_PERSONA_STOCK_6 == FLG_MASK(FLG_PERSONA_STOCK_6) && FLG_MASK_PERSONA_STOCK_8 == FLG_MASK(FLG_PERSONA_STOCK_8) &&
                           FLG_MASK_DIFFICULTY_EASY == FLG_MASK(FLG_DIFFICULTY_EASY) && FLG_MASK_DIFFICULTY_HARD == FLG_MASK(FLG_DIFFICULTY_HARD)) ? 1 : -1];

/* Bit of gGlobalWork.flags[0x4c]; no separate flag index is defined. */
#define FLG_MASK_COMU_HERO_CONDITION_FORCED (1 << 10) // Provisional name: The caller discards the test result; the full role of this condition flag is unknown.

#endif