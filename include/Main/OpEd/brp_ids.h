#ifndef MAIN_OPED_BRP_IDS_H
#define MAIN_OPED_BRP_IDS_H

/* bank brp_base.bin (17 rows BRP_*; brp_seq.c) */
typedef enum BrpMessage
{
    BRP_MSG_START = 0x0,
    BRP_MSG_PARAMUP = 0x1,
    BRP_MSG_GETSKILL = 0x2,
    BRP_MSG_RMSKILL = 0x3,
    BRP_MSG_RMSKILL_Q = 0x4,
    BRP_MSG_RMSKILL_Q_YN = 0x5,
    BRP_MSG_RMSKILL0 = 0x6,
    BRP_MSG_RMSKILL1 = 0x7,
    BRP_MSG_SHIFT = 0x8,
    BRP_MSG_SHIFT_YN = 0x9,
    BRP_MSG_SHIFT0 = 0xa,
    BRP_MSG_SHIFT1 = 0xb,
    BRP_MSG_SHIFT2 = 0xc,
    BRP_MSG_SKILLSHIFT = 0xd,
    BRP_MSG_SKILLSHIFTCANSEL = 0xe,
    BRP_MSG_SKILLSHIFTUP = 0xf,
    BRP_MSG_SKILLSHIFTCHANGE = 0x10
} BrpMessage;

typedef enum BrpBirthStep
{
    BRP_BIRTH_WAIT_REWARD_MESSAGE = 2,
    BRP_BIRTH_WAIT_LOAD_AND_FADE  = 3,
    BRP_BIRTH_WAIT_SCENE_ENTRY    = 4,
    BRP_BIRTH_WAIT_SCENE_EXIT     = 5,
    BRP_BIRTH_WAIT_FADE           = 6
} BrpBirthStep;

typedef enum BrpSkillCursorColumn
{
    BRP_SKILL_COLUMN_NINTH_SKILL = 2
} BrpSkillCursorColumn;

typedef enum BrpPersonaFlags
{
    BRP_PERSONA_OPEN                  = 0x1,
    BRP_PERSONA_HIDE_VALUES_REQUESTED = 0x2,
    BRP_PERSONA_FADE_OUT_REQUESTED    = 0x4,
    BRP_PERSONA_LOADING               = 0x8
} BrpPersonaFlags;

typedef enum BrpSkillStep
{
    BRP_SKILL_OPEN_FORGET_CURSOR  = 2,
    BRP_SKILL_SELECT_SKILL        = 3,
    BRP_SKILL_CONFIRM_FORGET      = 4,
    BRP_SKILL_WAIT_FORGET_MESSAGE = 5
} BrpSkillStep;

#endif
