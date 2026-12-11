#ifndef BTLMESSAGEIDS_H
#define BTLMESSAGEIDS_H

/* Row indices of the battle message table (BATTLE/MSG.TBL block 5, "MSG1": 285 `jyokyohelp_*` messages, one row per label in label order). They are the
 * messageId of btlPacketCreateCastMessage and the recordIndex of bpRootShowActionNameBannerFromArchive. Only the rows the battle code writes as
 * numbers are named. Each name is the retail label (in the comment) and its English text. */
typedef enum
{
    BTLMSG_MOONLESS_GOWN_ACTIVATED_ENEMY = 0x45, /* YAMIYO_TAKE_E: "Moonless Gown activated!" */
    BTLMSG_MOONLESS_GOWN_LIFTED_2 = 0x47,        /* YAMIYO2_DISAR: "Moonless Gown lifted!" */
    BTLMSG_NO_SKILLS = 0xcf,                     /* SKILL_NONE: "No skills for use in battle!" */
    BTLMSG_NO_ITEMS = 0xd2,                      /* GOODS_NONE: "No items for use in battle!" */
    BTLMSG_NO_PERSONAS = 0xd5,                   /* PERSONA_NONE: "You don't have any other Personas!" */
    BTLMSG_ESCAPE_FAILURE = 0xd8                 /* ESCAPE_FAILUR: "You failed to escape!" */
} BtlMessageId;

#endif
