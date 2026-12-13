#ifndef BTLMESSAGEIDS_H
#define BTLMESSAGEIDS_H

/* Row indices of the battle message table (BATTLE/MSG.TBL fifth block, #4, "MSG1": 285 `jyokyohelp_*` messages, one row per label in label order). They are the
 * messageId of btlPacketCreateCastMessage and the recordIndex of bpRootShowActionNameBannerFromArchive. Only the rows the battle code writes as
 * numbers are named. PANIC follows the message labels; the override here tests UNIT_BADSTATUS_PANIC on an enemy. */
typedef enum
{
    BTLMSG_LOW_HP_PC = 0x3a,
    BTLMSG_LOW_HP_EC = 0x3b,
    BTLMSG_LOW_SP_PC = 0x3c,
    BTLMSG_LOW_SP_EC = 0x3d,
    BTLMSG_PANIC_ERROR_PC = 0x3e,
    BTLMSG_PANIC_ERROR_EC = 0x3f,
    /* Result selectors follow the last skill label at each return in btlSkillGetResultMessageId.
     * Multiple skills can share a row and distinct rows can have identical text. */
    BTLMSG_RESULT_MOONLESS_GOWN_067 = 0x44,
    BTLMSG_RESULT_MATARUKAJA = 0x48,
    BTLMSG_RESULT_MASUKUKAJA = 0x4a,
    BTLMSG_RESULT_MARAKUKAJA = 0x4c,
    BTLMSG_RESULT_REBELLION = 0x4e,
    BTLMSG_RESULT_REVOLUTION = 0x50,
    BTLMSG_RESULT_STAGNANT_AIR = 0x52,
    BTLMSG_RESULT_INFINITY = 0x54,
    BTLMSG_RESULT_VALHALLA = 0x56,
    BTLMSG_RESULT_CADENZA = 0x58,
    BTLMSG_RESULT_SUMMER_DREAM = 0x64,
    BTLMSG_RESULT_SUMMER_DREAM_101 = 0x66,
    BTLMSG_RESULT_SUMMER_DREAM_102 = 0x68,
    BTLMSG_RESULT_SUMMER_DREAM_103 = 0x6a,
    BTLMSG_RESULT_SUMMER_DREAM_104 = 0x6c,
    BTLMSG_RESULT_SUMMER_DREAM_105 = 0x6e,
    BTLMSG_RESULT_SUMMER_DREAM_106 = 0x70,
    BTLMSG_RESULT_SUMMER_DREAM_107 = 0x72,
    BTLMSG_RESULT_SUMMER_DREAM_108 = 0x74,
    BTLMSG_RESULT_SUMMER_DREAM_109 = 0x76,
    BTLMSG_RESULT_SUMMER_DREAM_10A = 0x7a,
    BTLMSG_RESULT_SUMMER_DREAM_10B = 0x7c,
    BTLMSG_RESULT_SUMMER_DREAM_10C = 0x7e,
    BTLMSG_RESULT_SUMMER_DREAM_10D = 0x80,
    BTLMSG_RESULT_SUMMER_DREAM_10E = 0x82,
    BTLMSG_RESULT_TRICKSTER_122 = 0x84,
    BTLMSG_RESULT_ARMED_AND_READY = 0x86,
    BTLMSG_RESULT_MATARUNDA = 0x8a,
    BTLMSG_RESULT_MASUKUNDA = 0x8c,
    BTLMSG_RESULT_MARAKUNDA = 0x8e,
    BTLMSG_RESULT_ORACLE_147 = 0x90,
    BTLMSG_RESULT_ORACLE_148 = 0x92,
    BTLMSG_RESULT_ORACLE_149 = 0x94,
    BTLMSG_RESULT_ORACLE_14A = 0x96,
    BTLMSG_RESULT_ORACLE_14B = 0x98,
    BTLMSG_RESULT_DEKAJA = 0x9a,
    BTLMSG_RESULT_DEKUNDA = 0x9c,
    BTLMSG_RESULT_POWER_CHARGE = 0x9e,
    BTLMSG_RESULT_MIND_CHARGE = 0xa0,
    BTLMSG_RESULT_PARADIGM_SHIFT = 0xa4,
    BTLMSG_RESULT_FIRE_BREAK = 0xa6,
    BTLMSG_RESULT_ICE_BREAK = 0xa8,
    BTLMSG_RESULT_ELEC_BREAK = 0xaa,
    BTLMSG_RESULT_WIND_BREAK = 0xac,
    BTLMSG_RESULT_RAKTAPAKSHA = 0xae,

    BTLMSG_MOONLESS_GOWN_ACTIVATED_ENEMY = 0x45, /* YAMIYO_TAKE_E: "Moonless Gown activated!" */
    BTLMSG_MOONLESS_GOWN_LIFTED_2 = 0x47,        /* YAMIYO2_DISAR: "Moonless Gown lifted!" */
    /* btlSkillGetUnusableMessageId: reasons 2..7, not consecutive message IDs. */
    BTLMSG_NO_TARGET = 0xc8,
    BTLMSG_ALREADY_ACTIVE = 0xc9,
    BTLMSG_LIMIT_REACHED = 0xca,
    BTLMSG_UNNECESSARY = 0xcb,
    BTLMSG_NOT_NOW = 0xcc,
    BTLMSG_NO_EFFECT = 0xd9,

    BTLMSG_NO_SKILLS = 0xcf,                     /* SKILL_NONE: "No skills for use in battle!" */
    BTLMSG_NO_ITEMS = 0xd2,                      /* GOODS_NONE: "No items for use in battle!" */
    BTLMSG_NO_PERSONAS = 0xd5,                   /* PERSONA_NONE: "You don't have any other Personas!" */
    BTLMSG_ESCAPE_FAILURE = 0xd8                 /* ESCAPE_FAILUR: "You failed to escape!" */
} BtlMessageId;

/* Banner values at or above this base encode skill names, not message rows. */
#define BTLMSG_SKILL_NAME_BASE 0x1000

#endif
