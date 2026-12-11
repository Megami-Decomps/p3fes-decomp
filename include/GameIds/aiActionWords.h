#ifndef GAMEIDS_AIACTIONWORDS_H
#define GAMEIDS_AIACTIONWORDS_H

/* AI action word: the u16 an AI script (btlAICommandScriptSetActionParam, SetDefaultAction, SetAction8001 / 8002 ...) or a row of the
 * unit's AI action table hands to btlAICommandSetCommandFromWord, which turns it into BtlTarget::commandId / specificId:
 *   - 0x8000..0x8008 are the special actions below (0x8000 is what an AI script's parameter 0 means, a negative parameter is
 *     0x8002, btlAICommandScriptSetDefaultAction stores 0x8000);
 *   - 0x1000 | summon id: a summon (commandId BTL_COMMAND_SUMMON, specificId 0x155, summonIds[0] = the id);
 *   - 0x2000 | message id: a wait with a message (action->messageId = the id, commandId BTL_COMMAND_WAIT);
 *   - anything else is a skill id (commandId BTL_COMMAND_SKILL, specificId = the word).
 * The names say what btlAICommandSetCommandFromWord does with each: it stores the BtlCommandId named in the suffix. */
typedef enum BtlAiActionWord
{
    BTLAI_ACTION_SUMMON = 0x1000,       /* | summon id; commandId BTL_COMMAND_SUMMON */
    BTLAI_ACTION_WAIT_MESSAGE = 0x2000, /* | message id; commandId BTL_COMMAND_WAIT */
    BTLAI_ACTION_ATTACK = 0x8000,       /* commandId BTL_COMMAND_ATTACK with the unit's attack skill (datCalcGetAttackSkillId) */
    BTLAI_ACTION_ESCAPE = 0x8001,       /* commandId BTL_COMMAND_ESCAPE */
    BTLAI_ACTION_WAIT = 0x8002,         /* commandId BTL_COMMAND_WAIT */
    BTLAI_ACTION_SPECIAL_ITEM = 0x8004, /* commandId BTL_COMMAND_SKILL with a random special-item skill of the unit (datCalcPickRandomDiaOrMediaSkill) */
    BTLAI_ACTION_KEEP = 0x8005,         /* leaves the command as it is */
    BTLAI_ACTION_WAIT_0B = 0x8006,      /* commandId BTL_COMMAND_WAIT_0B */
    BTLAI_ACTION_WAIT_08 = 0x8007,      /* commandId BTL_COMMAND_WAIT_08 */
    BTLAI_ACTION_ESCAPE_0C = 0x8008     /* commandId BTL_COMMAND_ESCAPE_0C */
} BtlAiActionWord;

/* btlAICommandSetCommandFromWord sorts a word by its top nibble: 0x8 is one of the special actions (the whole word selects it), 0x1 / 0x2 carry an id
 * in the low 12 bits. */
#define BTLAI_ACTION_CATEGORY_MASK 0xf000
#define BTLAI_ACTION_CATEGORY_SPECIAL 0x8000

#endif
