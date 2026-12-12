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
    BTLSCR_CMD_GET_UNIT_ID_BY_SIDE = 254, // Provisional name: The script conventions for the side argument are not fully mapped. Wrapper: btlAICommandScriptGetUnitIdBySide.
    BTLSCR_CMD_FIND_WEAK_UNIT_ID = 256, // btlAICommandScriptFindWeakUnitId
    BTLSCR_CMD_FIND_LOWEST_HP_WEAK_UNIT_ID = 259, // btlAICommandScriptFindLowestHpWeakUnitId
    BTLSCR_CMD_FIND_LOWEST_HP_WEAK_ST_UNIT_ID = 260, // btlAICommandScriptFindLowestHpWeakStUnitId
    BTLSCR_CMD_FIND_LOWEST_HP_WEAK_DW_UNIT_ID = 261, // btlAICommandScriptFindLowestHpWeakDwUnitId
    BTLSCR_CMD_FIND_LOWEST_HP_NOMAL_UNIT_ID = 262, // btlAICommandScriptFindLowestHpNomalUnitId
    BTLSCR_CMD_FIND_LOWEST_HP_NOMAL_ST_UNIT_ID = 263, // btlAICommandScriptFindLowestHpNomalStUnitId
    BTLSCR_CMD_FIND_LOWEST_HP_NOMAL_DW_UNIT_ID = 264, // btlAICommandScriptFindLowestHpNomalDwUnitId
    BTLSCR_CMD_FIND_SELECTED_OR_RANDOM_EC_UNIT_ID = 268, // Provisional name: The scope of the selected-enemy fallback is not fully mapped. Wrapper: btlAICommandScriptFindSelectedOrRandomEcUnitId.
    BTLSCR_CMD_FIND_ELEMENT_TARGET_IS_WEAK_TO = 269, // btlAICommandScriptFindElementTargetIsWeakTo
    BTLSCR_CMD_FIND_HEAD_SELECTED_OR_RANDOM_EC_UNIT_ID = 270, // btlAICommandScriptFindHeadSelectedOrRandomEcUnitId
    BTLSCR_CMD_FIND_LOWEST_HP_EC_WITH_ATTACK_UNIT_ID = 271, // btlAICommandScriptFindLowestHpEcWithAttackUnitId
    BTLSCR_CMD_SWITCH_AFFINITY = 286, // btlAICommandScriptSwitchAffinity
    BTLSCR_CMD_SET_UNIT_FLAG10 = 302, // Provisional name: No gameplay role is confirmed for unit bit 0x10. Wrapper: btlAICommandScriptSetUnitFlag10.
    BTLSCR_CMD_SET_UNIT_FLAG20 = 303, // Provisional name: No gameplay role is confirmed for unit bit 0x20. Wrapper: btlAICommandScriptSetUnitFlag20.
    BTLSCR_CMD_GET_AFFINITY_ID = 318, // Provisional name: The returned field is also read as a voice character id. Wrapper: btlAICommandScriptGetAffinityId.
    BTLSCR_CMD_SET_SUMMON_SKILL_ACTION = 323, // btlAICommandScriptSetSummonSkillAction
    BTLSCR_CMD_QUEUE_BOSS_1A4_CHAR115_SCENE = 329, // Provisional name: The exact encounter phase that requests this scene is not decoded. Wrapper: btlAICommandScriptQueueBoss1A4Char115Scene.
    BTLSCR_CMD_QUEUE_BOSS_1A4_SCENE_B = 330, // btlAICommandScriptQueueBoss1A4SceneB
    BTLSCR_CMD_FIND_LOWEST_HP_PC_IN_RANGE_UNIT_ID = 343, // Provisional name: The script semantics of the range arguments are not confirmed. Wrapper: btlAICommandScriptFindLowestHpPcInRangeUnitId.
    BTLSCR_CMD_OPP_SIDE_ID_QUERY_MY_HOJO = 348, // btlAICommandOppSideIdQueryMyHojo
    BTLSCR_CMD_SET_BOSS_SPECIAL_ACTION = 373, // Provisional name: The relationship of the selector argument to the readiness query is not confirmed. Wrapper: btlAICommandScriptSetBossSpecialAction.
    BTLSCR_CMD_QUERY_BOSS_ACTION_READY = 374, // btlAICommandScriptQueryBossActionReady
    BTLSCR_CMD_QUERY_BOSS_FLAG = 378, // btlAICommandScriptQueryBossFlag
    BTLSCR_CMD_SET_BOSS_SKILL_ACTION = 380, // btlAICommandScriptSetBossSkillAction
    BTLSCR_CMD_017F = 383, // btlScrCmdQueueMoonlessGownApplyScene. Trace encounter 0x1ac to identify the trigger for scene A.
    BTLSCR_CMD_0180 = 384, // btlScrCmdQueueMoonlessGownClearScene. Trace encounter 0x1ac to identify the trigger for scene B.
    BTLSCR_CMD_SET_ATTACK_SKILL = 385, // btlAICommandScriptSetAttackSkill
    BTLSCR_CMD_FIRST_ENEMY_HAS_BUFF = 386, // btlScrCmdFirstEnemyHasBuff
    BTLSCR_CMD_GET_SCRIPT_VAR = 402, // btlScrCmdGetScriptVar
    BTLSCR_CMD_SET_SCRIPT_VAR = 403, // btlScrCmdSetScriptVar
    BTLSCR_CMD_FIND_ALLY_WITHOUT_HOJO_UNIT_ID = 410, // btlAICommandScriptFindAllyWithoutHojoUnitId
    BTLSCR_CMD_FIND_OPP_WITHOUT_HOJO_UNIT_ID = 411, // btlAICommandScriptFindOppWithoutHojoUnitId
    BTLSCR_CMD_FIND_HIGHEST_LEVEL_OPP_UNIT_ID = 412, // btlAICommandScriptFindHighestLevelOppUnitId
    BTLSCR_CMD_GET_ENCOUNTER_FLAG20 = 413, // btlScrCmdGetEncounterFlag20
    BTLSCR_CMD_SET_CAMERA_STATE_COMMAND = 432, // btlScrCmdSetCameraStateCommand
    BTLSCR_CMD_SET_CAMERA_STATE_ALL = 433, // btlScrCmdSetCameraStateAll
    BTLSCR_CMD_MOVE_CAMERA_TO_POINTS = 434, // btlScrCmdMoveCameraToPoints
    BTLSCR_CMD_SET_CAMERA_POINTS_FIRST = 435, // btlScrCmdSetCameraPointsFirst
    BTLSCR_CMD_SET_CAMERA_POINTS_SECOND = 436, // btlScrCmdSetCameraPointsSecond
    BTLSCR_CMD_MOVE_CAMERA_TO_STORED_POINTS = 437, // btlScrCmdMoveCameraToStoredPoints
    BTLSCR_CMD_ENABLE_RUSH_TOGGLE = 439, // Provisional name: The script situations that enable toggling are not fully mapped. Wrapper: btlScrCmdEnableRushToggle.
    BTLSCR_CMD_DISABLE_RUSH_TOGGLE = 440, // Provisional name: The script situations that disable toggling are not fully mapped. Wrapper: btlScrCmdDisableRushToggle.
    BTLSCR_CMD_01B9 = 441, // btlScrCmdShowPartyPanels. Trace tutorial playback to identify the panel shown.
    BTLSCR_CMD_01BA = 442, // btlScrCmdHidePartyPanels. Trace tutorial playback to identify the panel hidden.
    BTLSCR_CMD_IS_PLAYING_ACTION_UNIT = 445, // Provisional name: The script conventions for the two unit-query arguments are not fully mapped. Wrapper: btlScrCmdIsPlayingActionUnit.
    BTLSCR_CMD_01C4 = 452, // btlScrCmdQueueNyxScene. Decode the Nyx AI call to distinguish scene queuing from action execution.
    BTLSCR_CMD_01C5 = 453, // btlScrCmdGetTurnsSinceMoonlessGownMark. Trace encounter 0x1ac to identify the marker used for the turn count.
    BTLSCR_CMD_GET_SKILL_ELEMENT = 459, // Provisional name: The script interpretation of the returned element has not been traced. Wrapper: btlAICommandScriptGetSkillElement.
    BTLSCR_CMD_FIND_HIGHEST_LEVEL_NOMAL_UNIT_ID = 460, // btlAICommandScriptFindHighestLevelNomalUnitId
    BTLSCR_CMD_FIND_RANDOM_HEALTHY_NOMAL_UNIT_ID = 461, // btlAICommandScriptFindRandomHealthyNomalUnitId
    BTLSCR_CMD_FIND_HIGHEST_LEVEL_IMMUNE_UNIT_ID = 462, // btlAICommandScriptFindHighestLevelImmuneUnitId
    BTLSCR_CMD_SET_WAIT_MESSAGE = 466, // btlAICommandScriptSetWaitMessage
    BTLSCR_CMD_QUERY_IS_IN_TURN_ORDER = 478, // btlAICommandScriptQueryIsInTurnOrder
    BTLSCR_CMD_SET_BOSS_PERSONA_CHANGE_ACTION = 479, // Provisional name: The requested boss phase change has not been traced to a script caller. Wrapper: btlAICommandScriptSetBossPersonaChangeAction.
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