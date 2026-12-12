#ifndef MAIN_BATTLE_RESULT_BR_IDS_H
#define MAIN_BATTLE_RESULT_BR_IDS_H

/* br_level.bin +0x100 (8 rows): the hero level-up and persona-change windows of br_root.c. */
typedef enum BrLevelMessage
{
    BR_MSG_PERSONA_LVUP0 = 0x1, // Provisional name: The active BR_LEVEL bank has not been seen at runtime
    BR_MSG_PLAYER_LVUP = 0x2,
    BR_MSG_PLAYER_BUFFADD0 = 0x3,
    BR_MSG_PLAYER_BUFFADD1 = 0x4
} BrLevelMessage;

/* br_level.bin +0x640 (9 rows): the Fuuka support skill gain; GETSKILL0..4 = 0..4 are computed by brfGetPersonaLearnedSkillOrder, rows 7 / 8 (the Aegis variants) are not named. */
typedef enum BrFukaMessage
{
    BR_FUKA_MSG_GETSKILL2 = 2,
    BR_FUKA_MSG_GETSKILL4 = 4,
    BR_FUKA_MSG_GETSKILL_NOVOICE = 0x5,
    BR_FUKA_MSG_GETSKILL_SYSTEM = 0x6
} BrFukaMessage;

#endif
