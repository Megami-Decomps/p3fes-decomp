#ifndef GAMEIDS_AITACTIC_H
#define GAMEIDS_AITACTIC_H

/* AI tactic of a battle unit (DatUnit::aiTactic): the tactics of the battle menu. Moved out of g_data.h so a unit can name them without that header. */
typedef enum
{
    AI_TACTIC_ACT_FREELY = 1,
    AI_TACTIC_KNOCK_DOWN,
    AI_TACTIC_ATTACK_FALLEN,
    AI_TACTIC_FULL_ASSAULT,
    AI_TACTIC_HEAL_SUPPORT,
    AI_TACTIC_CONSERVE_SP,
    AI_TACTIC_ASSIGN_TARGET,
    AI_TACTIC_SAME_TARGET,
    AI_TACTIC_STAND_BY,
    AI_TACTIC_ORGIA_MODE,
    AI_TACTIC_MAX
} AiTactic;

#endif
