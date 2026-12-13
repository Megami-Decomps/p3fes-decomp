#ifndef SCRCOMMONCOMMAND_H
#define SCRCOMMONCOMMAND_H

#include "Utils.h"

// Battle BF command indices in the retail gScrCmdTable (0x007b92b0); this is a partial list.
typedef enum
{
    BTLSCR_CMD_SET_SUMMON_ACTION = 116, // btlAICommandScriptSetSummonAction
    BTLSCR_CMD_SET_SUMMON_ACTION2 = 165, // btlAICommandScriptSetSummonAction2
    BTLSCR_CMD_SIDE_ID_QUERY_MY_HOJO = 171, // btlAICommandSideIdQueryMyHojo
    BTLSCR_CMD_PICK_APPOINT_FROM_HEAD = 180, // btlAICommandScriptPickAppointFromHead
    BTLSCR_CMD_ACTOR_QUERY_MY_HOJO = 249, // btlAICommandActorQueryMyHojo
    BTLSCR_CMD_WEAPON_WOULD_KILL = 250, // btlAICommandScriptWeaponWouldKill
    BTLSCR_CMD_HAS_SKILL_OF_ELEMENT = 251, // btlAICommandScriptHasSkillOfElement
    BTLSCR_CMD_GET_UNIT_ID_BY_SIDE = 254,
    BTLSCR_CMD_FIND_WEAK_UNIT_ID = 256, // btlAICommandScriptFindActionIdViaWeakSelection
    BTLSCR_CMD_FIND_LOWEST_HP_WEAK_UNIT_ID = 259, // btlAICommandScriptFindLowestHpWeakActionId
    BTLSCR_CMD_FIND_LOWEST_HP_WEAK_ST_UNIT_ID = 260, // btlAICommandScriptFindLowestHpWeakStActionId
    BTLSCR_CMD_FIND_LOWEST_HP_WEAK_DW_UNIT_ID = 261, // btlAICommandScriptFindLowestHpWeakDwActionId
    BTLSCR_CMD_FIND_LOWEST_HP_NOMAL_UNIT_ID = 262, // btlAICommandScriptFindLowestHpNomalActionId
    BTLSCR_CMD_FIND_LOWEST_HP_NOMAL_ST_UNIT_ID = 263, // btlAICommandScriptFindLowestHpNomalStActionId
    BTLSCR_CMD_FIND_LOWEST_HP_NOMAL_DW_UNIT_ID = 264, // btlAICommandScriptFindLowestHpNomalDwActionId
    BTLSCR_CMD_FIND_SELECTED_OR_RANDOM_EC_UNIT_ID = 268,
    BTLSCR_CMD_FIND_ELEMENT_TARGET_IS_WEAK_TO = 269, // btlAICommandScriptFindElementTargetIsWeakTo
    BTLSCR_CMD_FIND_HEAD_SELECTED_OR_RANDOM_EC_UNIT_ID = 270, // btlAICommandScriptFindHeadSelectedOrRandomEcActionId
    BTLSCR_CMD_FIND_LOWEST_HP_EC_WITH_ATTACK_UNIT_ID = 271, // btlAICommandScriptFindLowestHpEcActionIdPreferAttackable
    BTLSCR_CMD_SWITCH_AFFINITY = 286, // btlAICommandScriptSwitchAffinity
    BTLSCR_CMD_SET_KNOCKDOWN_ENABLED = 302,
    BTLSCR_CMD_SET_STUMBLE_ENABLED = 303,
    BTLSCR_CMD_GET_AFFINITY_ID = 318,
    BTLSCR_CMD_SET_SUMMON_SKILL_ACTION = 323, // btlAICommandScriptSetSummonSkillAction
    BTLSCR_CMD_QUEUE_CHARIOT_JUSTICE_SEPARATION = 329,
    BTLSCR_CMD_QUEUE_BOSS_1A4_SCENE_B = 330, // btlAICommandScriptQueueBoss1A4SceneB
    BTLSCR_CMD_FIND_LOWEST_HP_PC_IN_RANGE_UNIT_ID = 343,
    BTLSCR_CMD_OPP_SIDE_ID_QUERY_MY_HOJO = 348, // btlAICommandOppSideIdQueryMyHojo
    BTLSCR_CMD_SET_BOSS_SPECIAL_ACTION = 373,
    BTLSCR_CMD_QUERY_BOSS_ACTION_READY = 374, // btlAICommandScriptQueryBossActionReady
    BTLSCR_CMD_QUERY_BOSS_FLAG = 378, // btlAICommandScriptQueryBossFlag
    BTLSCR_CMD_SET_BOSS_SKILL_ACTION = 380, // btlAICommandScriptSetBossSkillAction
    BTLSCR_CMD_017F = 383, // btlScrCmdQueueMoonlessGownApplyScene. Trace encounter 0x1ac to identify the trigger for scene A.
    BTLSCR_CMD_0180 = 384, // btlScrCmdQueueMoonlessGownClearScene. Trace encounter 0x1ac to identify the trigger for scene B.
    BTLSCR_CMD_SET_ATTACK_SKILL = 385, // btlAIScriptSetAttackSkill
    BTLSCR_CMD_FIRST_ENEMY_HAS_BUFF = 386, // btlScrCmdFirstEnemyHasMoonlessGown
    BTLSCR_CMD_GET_SCRIPT_VAR = 402, // btlScrCmdGetScriptVar
    BTLSCR_CMD_SET_SCRIPT_VAR = 403, // btlScrCmdSetScriptVar
    BTLSCR_CMD_FIND_ALLY_WITHOUT_HOJO_UNIT_ID = 410, // btlAICommandScriptFindAllyWithoutHojoActionId
    BTLSCR_CMD_FIND_OPP_WITHOUT_HOJO_UNIT_ID = 411, // btlAICommandScriptFindOppWithoutHojoActionId
    BTLSCR_CMD_FIND_HIGHEST_LEVEL_OPP_UNIT_ID = 412, // btlAICommandScriptFindHighestLevelOppActionId
    BTLSCR_CMD_GET_ENCOUNTER_FLAG20 = 413, // btlScrCmdGetEncounterFlag20
    BTLSCR_CMD_SET_CAMERA_STATE_COMMAND = 432, // btlScrCmdSetCameraStateCommand
    BTLSCR_CMD_SET_CAMERA_STATE_ALL = 433, // btlScrCmdSetCameraStateAll
    BTLSCR_CMD_MOVE_CAMERA_TO_POINTS = 434, // btlScrCmdMoveCameraToPoints
    BTLSCR_CMD_SET_CAMERA_POINTS_FIRST = 435, // btlScrCmdSetCameraPointsFirst
    BTLSCR_CMD_SET_CAMERA_POINTS_SECOND = 436, // btlScrCmdSetCameraPointsSecond
    BTLSCR_CMD_MOVE_CAMERA_TO_STORED_POINTS = 437, // btlScrCmdMoveCameraToStoredPoints
    BTLSCR_CMD_ENABLE_RUSH_TOGGLE = 439,
    BTLSCR_CMD_DISABLE_RUSH_TOGGLE = 440,
    BTLSCR_CMD_01B9 = 441, // btlScrCmdShowPartyPanels. Trace tutorial playback to identify the panel shown.
    BTLSCR_CMD_01BA = 442, // btlScrCmdHidePartyPanels. Trace tutorial playback to identify the panel hidden.
    BTLSCR_CMD_IS_PLAYING_ACTION_UNIT = 445,
    BTLSCR_CMD_01C4 = 452, // btlScrCmdQueueNyxScene. Decode the Nyx AI call to distinguish scene queuing from action execution.
    BTLSCR_CMD_01C5 = 453, // btlScrCmdGetTurnsSinceMoonlessGownMark. Trace encounter 0x1ac to identify the marker used for the turn count.
    BTLSCR_CMD_GET_SKILL_ELEMENT = 459,
    BTLSCR_CMD_FIND_HIGHEST_LEVEL_NOMAL_UNIT_ID = 460, // btlAICommandScriptFindNomalActionIdByLevelAndHp
    BTLSCR_CMD_FIND_RANDOM_HEALTHY_NOMAL_UNIT_ID = 461, // btlAICommandScriptFindRandomAilmentFreeNomalActionId
    BTLSCR_CMD_FIND_HIGHEST_LEVEL_IMMUNE_UNIT_ID = 462, // btlAICommandScriptFindHighestLevelNonNomalIgnoringKarnActionId
    BTLSCR_CMD_SET_WAIT_MESSAGE = 466, // btlAICommandScriptSetWaitMessage
    BTLSCR_CMD_QUERY_IS_IN_TURN_ORDER = 478, // btlAICommandScriptQueryInUpcomingOrderBeforeHead
    BTLSCR_CMD_SET_BOSS_PERSONA_CHANGE_ACTION = 479,
    BTLSCR_CMD_COUNT_HEALTHY_NOMAL_UNITS = 485, // btlAICommandScriptCountHealthyNomalUnits
    BTLSCR_CMD_GET_BOSS_PERSONA_ID = 492, // btlAICommandScriptGetBossPersonaId: form Persona in 0x1b0, otherwise 7.
} BtlScrCmdId;

/* COMM calls the handler without C arguments. It reads the current script's stack with scrGet*Para (index
 * 0 = top) and may publish a result with scrSet*ReturnVal. A C return of zero yields (retry next frame,
 * nothing popped); nonzero pops paramCount words. */
typedef u32 (*ScrCmdFunc)();

// 8 bytes
typedef struct
{
    ScrCmdFunc func; // 0x00
    u32 paramCount;  // 0x04
} ScrCommand;

// 4020 bytes
typedef struct
{
    /* Retail index: docs/data/script-commands.tsv. Pop is a VM word count, not native arity. */
    ScrCommand cmds[502]; // 0x00
    s32 count;            // 0xfb0
} ScrCommandTable;

extern ScrCommandTable gScrCmdTable;

#endif