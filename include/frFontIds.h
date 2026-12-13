#ifndef FRFONTIDS_H
#define FRFONTIDS_H

/* Flag bits, effects, alignment bits and message tag commands of the font engine (_frFont.c, _frFontEx.c, frTagTable.c, itfMesCmd*, the message window).
 *
 * Names and evidence: the w5-itf enum proposals and their independent review (docs/notes/recovery-inventory-61.md). The message tag names are the names of the tag
 * handlers the tree gives (itfMesCmd*, frTagTable*), or the proposed names of the handlers that are still unnamed (the review capped those rows at medium:
 * an enum name may not be stronger than the handler it mirrors); no list of tag names outside the tree was used. Confidence is high unless a comment says otherwise. */

/* gFrFontStateFlags (0x007cd4e8; frFontMaskFlags reads it): bits the tag handlers leave during one text build; frFontBuildText clears the low byte at the start. */
#define FRFONT_STATE_END                0x01       /* set by tags 0x04 / 0x31 (end of message); the scan treats 0xf104 as the end */
#define FRFONT_STATE_NO_LABEL           0x02       /* medium: set by tags 0x10 / 0x31; itfMesBuildPageText turns it into ITF_MES_NO_LABEL */
#define FRFONT_STATE_PAGE_CALLBACK      0x04       /* low: itfMesBuildPageText calls object->callback when it is set; no handler of the tree sets it */
#define FRFONT_STATE_ARGS_STORED        0x08       /* low: set by tag 0x16 which stores two arguments in globals; the only test (frFontMaskFlags(8)) discards its result */
#define FRFONT_STATE_INLINE_LABEL       0x10       /* set by tag 0x2f after it copied the label text into gItfMesInlineText; itfMesBuildPageText then calls itfMesSetInlineLabel */
#define FRFONT_STATE_HIDE_CHOICE        0x20       /* set by tag 0x40 when its condition holds; itfMesMngOpenChoice hides the choice row */
#define FRFONT_STATE_AUTO_ADVANCE_VOICE 0x40       /* medium: set by tag 0x47 (option flag 0x185 on) */
#define FRFONT_STATE_AUTO_ADVANCE_TIMED 0x80       /* medium: set by tag 0x46 */

/* gFrFontGlyphFlags (0x007cd500; copied into glyph->flags by frFontCreateGlyphNode; frFontSetFlagBits / frFontClearFlagBits edit it). The retail initial value is 0x16 (descenders shifted, newline characters honoured, tag 0x11 breaks the line). */
#define FRFONT_GLYPH_PROPORTIONAL         0x001      /* frFontComputeGlyphMetrics takes a glyph's bearings from the font's block table only when glyph->flags bit 0 is set; every text builder (frFontBuildText, frFontDrawText*, the battle menus in bcm_main.c: frFontSetFlagBits(1) + frFontClearFlagBits(2) before frFontCreateTextList, the reverse after) ... */
#define FRFONT_GLYPH_FIXED_PITCH          0x002      /* low: the complement state the builders restore afterwards (set at rest, cleared while building); no reader of the bit was found */
#define FRFONT_GLYPH_NEWLINE_CHARS        0x004      /* frFontBuildText honours a literal newline only when it is set; tag 0x0f breaks the line only when it is clear | DATA: the retail initial value of gFrFontGlyphFlags (0x007cd500) is 0x16, so it is set by default, and every message of the disc separates its lines with the newline character */
#define FRFONT_GLYPH_END_ON_TAG_11        0x008      /* low: tag 0x11 ends the message when it is set */
#define FRFONT_GLYPH_SHIFT_DESCENDERS     0x010      /* medium: frFontCreateGlyphNode lowers the ASCII glyphs Q g j p q y (codes 0x51 0x67 0x6a 0x70 0x71 0x79) by 0x10 when it is set | DATA: set in the retail initial value 0x16 of gFrFontGlyphFlags */
#define FRFONT_GLYPH_LINE_BREAK_ON_TAG_11 0x020      /* low: tag 0x11 breaks the line when it is set */
#define FRFONT_GLYPH_KEEP_RENDER_STATE    0x040      /* medium: frFontDrawListEx skips its Im2D render state setup when it is set */
#define FRFONT_GLYPH_CHOICE_ACTION        0x080      /* medium: itfMesUpdateChoice sets it while it runs tag 0x41 on the chosen row; tag 0x41 does nothing without it */
#define FRFONT_GLYPH_NO_VOICE             0x100      /* itfMesMngRequestMessage sets it while it builds the page so the voice tags 0x48 / 0x49 stay silent (the voice is started at window open) */

/* glyph->effect / FrFontDrawParams::effect, set by message tag 0x09 (the glyph-effect tag). */
typedef enum FrFontEffect
{
    FRFONT_EFFECT_NONE     = 0, /* no effect */
    FRFONT_EFFECT_SHAKE    = 1, /* medium: frFontStepNodeIntensity shifts the glyph vertically by -(((frame * 2) % 5) - 2) * 16 while it appears */
    FRFONT_EFFECT_FADE_OUT = 2 /* medium: frFontFadeNodes lowers the alpha by 8 per frame and moves the glyph down */
} FrFontEffect;

/* The `flags` argument of frFontDrawText / frFontDrawTextSpaced / frFontDrawTextWidthScaled (_frFontEx.c); the callers pass 0, 2, 0x10 and 0x18 (CENTER_X | MIDDLE). */
#define FRFONT_ALIGN_RIGHT    0x02       /* _frFontEx.c: x -= width */
#define FRFONT_ALIGN_BOTTOM   0x04       /* _frFontEx.c: y -= frFontGetHeight(fontId) */
#define FRFONT_ALIGN_CENTER_X 0x08       /* _frFontEx.c: x -= width / 2 (takes precedence over right) */
#define FRFONT_ALIGN_UP_30_PERCENT_HEIGHT   0x10       /* medium: _frFontEx.c: y -= 0.3 * height (only when bit 4 is clear); callers pass 0x10 and 0x18 */

/* A message tag as the text stream and the line commands carry it: the high byte is 0xf0 | the number of two-byte argument units (the tag byte itself counts as one), the low
 * byte is the tag command (frFontBuildText: token = (token << 8) | next byte; command = (u8)token). */
#define FRFONT_TAG_TOKEN(units, tag) (0xf000 | ((units) << 8) | (tag))

/* The tokens the line commands carry (FrFontLineLayout::commandOwner / commandPending) that frFontDrawListEx, frFontStepNodeIntensity and frFontCommandStep switch on: the token of
 * tag 0x14 / 0x15 / 0x46 / 0x47 with two units (FRFONT_TAG_TOKEN(2, tag)) and of tag 0x17 with one. */
typedef enum FrFontWaitTag
{
    FRFONT_WAIT_FRAMES            = 0xf214, /* line wait tag 0x14: frFontDrawListEx counts commandValue down */
    FRFONT_WAIT_VOICE_DELAY       = 0xf215, /* medium: tag 0x15 (this token only): the line carries a delay >= 0 or -1. Between runs a nonnegative delay counts down frame by frame INSTEAD of polling the voice, while -1 polls the voice channel; the line terminal path polls the voice first and then counts the delay down; the completion check polls the voice and tests the delay without decrementing */
    FRFONT_WAIT_AUTO_FRAMES       = 0xf246, /* medium: tag 0x46 */
    FRFONT_WAIT_AUTO_VOICE        = 0xf247, /* medium: tag 0x47 */
    FRFONT_PENDING_MARK           = 0xf117 /* low: tag 0x17 (commandPending) */
} FrFontWaitTag;

/* The command byte of a message tag (asserted 2 <= command <= 0x4c in frFontBuildText; gFrFontTagHandlers[command], 0x6a2370 + 4 * command, holds the handler: the comment of each
 * enumerator names it, from the handler table of the retail executable read by w5rev-itf address by address). The `Noop` handlers return 0 (the engine ignores the tag). */
typedef enum FrFontTag
{
    FRFONT_TAG_SET_PALETTE                     = 0x02, /* handler itfMesCmdSetPalette */
    FRFONT_TAG_INSERT_VARIABLE                 = 0x03, /* handler itfMesCmdInsertVariable */
    FRFONT_TAG_END_MESSAGE                     = 0x04, /* handler itfMesCmdEndMessage */
    FRFONT_TAG_IGNORED_05                      = 0x05, /* handler itfMesCmdNoop05 */
    FRFONT_TAG_SET_FONT_SLOT                   = 0x06, /* handler itfMesCmdSetFontSlot */
    FRFONT_TAG_SET_REVEAL_SPEED                = 0x07, /* handler itfMesCmdSetRevealSpeed */
    FRFONT_TAG_IGNORED_08                      = 0x08, /* handler itfMesCmdNoop08 */
    FRFONT_TAG_SET_GLYPH_EFFECT                = 0x09, /* handler itfMesCmdSetGlyphEffect */
    FRFONT_TAG_INSERT_HERO_FAMILY_NAME         = 0x0a, /* handler itfMesCmdInsertHeroFamilyName */
    FRFONT_TAG_INSERT_HERO_GIVEN_NAME          = 0x0b, /* handler itfMesCmdInsertHeroGivenName */
    FRFONT_TAG_INSERT_HERO_FULL_NAME           = 0x0c, /* handler itfMesCmdInsertHeroFullName */
    FRFONT_TAG_IGNORED_0D                      = 0x0d, /* handler itfMesCmdNoop0d */
    FRFONT_TAG_IGNORED_0E                      = 0x0e, /* handler itfMesCmdNoop0e */
    FRFONT_TAG_NEW_LINE                        = 0x0f, /* medium: handler itfMesCmdNewLine */
    FRFONT_TAG_HIDE_LABEL                      = 0x10, /* handler itfMesCmdHideLabel */
    FRFONT_TAG_END_OR_NEW_LINE                 = 0x11, /* low: handler itfMesCmdEndOrNewLine */
    FRFONT_TAG_SET_REVEAL_SPEED_AND_STEP       = 0x12, /* medium: handler itfMesCmdSetRevealSpeedAndThreshold */
    FRFONT_TAG_PLAY_EVENT_VOICE                = 0x13, /* handler itfMesCmdPlayEventVoice */
    FRFONT_TAG_WAIT_FRAMES                     = 0x14, /* handler itfMesCmdWaitFrames */
    FRFONT_TAG_WAIT_VOICE_END                  = 0x15, /* medium: handler itfMesCmdWaitVoiceThenFrames */
    FRFONT_TAG_STORE_TWO_ARGUMENTS             = 0x16, /* low: handler itfMesCmdStoreTwoArguments */
    FRFONT_TAG_MARK_PENDING                    = 0x17, /* low: handler itfMesCmdMarkPendingCommand */
    FRFONT_TAG_ARM_COMPLETION_DELAY_IF_ZERO    = 0x18, /* medium: handler itfMesCmdPause20Frames: with a zero argument arms gFrFontCompletionDelayDraws = 20, which counts qualifying non-null list draws globally and delays the reported completion, not the drawing */
    FRFONT_TAG_INSERT_VARIABLE_WITH_ICON       = 0x19, /* medium: handler itfMesCmdInsertVariableWithItemIcon */
    FRFONT_TAG_INSERT_ITEM_FROM_VARIABLES      = 0x1a, /* medium: handler itfMesCmdInsertItemFromVariables */
    FRFONT_TAG_INSERT_VARIABLE_HIGHLIGHTED     = 0x1b, /* medium: handler itfMesCmdInsertVariablePalette3 */
    FRFONT_TAG_INSERT_VARIABLE_HIGHLIGHTED_ALT = 0x1c, /* medium: handler itfMesCmdInsertVariablePalette3Alt */
    FRFONT_TAG_INSERT_ITEM_NAME                = 0x1d, /* medium: handler itfMesCmdInsertItemName */
    FRFONT_TAG_INSERT_ITEM_BY_CATEGORY         = 0x1e, /* medium: handler itfMesCmdInsertItemWithCategoryIcon */
    FRFONT_TAG_REQUEST_BUST                    = 0x1f, /* medium: handler itfMesCmdRequestBust */
    FRFONT_TAG_CLOSE_BUSTS                     = 0x20, /* medium: handler itfMesCmdCloseBusts */
    FRFONT_TAG_IGNORED_21                      = 0x21, /* handler itfMesCmdNoop21 */
    FRFONT_TAG_REQUEST_BUST_PLAIN              = 0x22, /* medium: handler itfMesCmdRequestBustPlain */
    FRFONT_TAG_IGNORED_23                      = 0x23, /* handler itfMesCmdNoop23 */
    FRFONT_TAG_SET_NPC_MODEL_ICON              = 0x24, /* handler itfMesCmdSetNpcModelIcon */
    FRFONT_TAG_IGNORED_25                      = 0x25, /* handler itfMesCmdNoop25 */
    FRFONT_TAG_IGNORED_26                      = 0x26, /* handler itfMesCmdNoop26 */
    FRFONT_TAG_IGNORED_27                      = 0x27, /* handler itfMesCmdNoop27 */
    FRFONT_TAG_ADD_SOCIAL_LINK_EXP             = 0x28, /* medium: handler itfMesCmdAddSocialLinkExp */
    FRFONT_TAG_ADD_SOCIAL_LINK_EXP_WITH_SOUND  = 0x29, /* handler itfMesCmdAddSocialLinkExpWithSound */
    FRFONT_TAG_IGNORED_2A                      = 0x2a, /* handler itfMesCmdNoop2a */
    FRFONT_TAG_IGNORED_2B                      = 0x2b, /* handler itfMesCmdNoop2b */
    FRFONT_TAG_INSERT_FAREWELL                 = 0x2c, /* medium: handler itfMesCmdInsertFarewell */
    FRFONT_TAG_SET_FAREWELL_VARIANT            = 0x2d, /* medium: handler itfMesCmdSetFarewellVariant */
    FRFONT_TAG_INSERT_CLUB_NAME                = 0x2e, /* handler itfMesCmdInsertClubName */
    FRFONT_TAG_SET_LABEL_TEXT                  = 0x2f, /* handler itfMesCmdSetLabelText */
    FRFONT_TAG_ADD_ITEM                        = 0x30, /* medium: handler itfMesCmdAddItemCount */
    FRFONT_TAG_END_MESSAGE_HIDE_LABEL          = 0x31, /* handler itfMesCmdEndMessageHideLabel */
    FRFONT_TAG_SET_FLAG                        = 0x32, /* handler itfMesCmdSetFlag */
    FRFONT_TAG_CLEAR_FLAG                      = 0x33, /* handler itfMesCmdClearFlag */
    FRFONT_TAG_IGNORED_34                      = 0x34, /* handler itfMesCmdNoop34 */
    FRFONT_TAG_IGNORED_35                      = 0x35, /* handler itfMesCmdNoop35 */
    FRFONT_TAG_IGNORED_36                      = 0x36, /* handler itfMesCmdNoop36 */
    FRFONT_TAG_INSERT_CURRENT_MONTH            = 0x37, /* handler itfMesCmdInsertCurrentMonth */
    FRFONT_TAG_INSERT_CURRENT_DAY              = 0x38, /* handler itfMesCmdInsertCurrentDay */
    FRFONT_TAG_SET_LINK_REVERSED               = 0x39, /* medium: handler itfMesCmdSetActiveLinkReversed */
    FRFONT_TAG_CLEAR_LINK_REVERSED             = 0x3a, /* medium: handler itfMesCmdClearActiveLinkReversed */
    FRFONT_TAG_INSERT_WEEKDAY                  = 0x3b, /* handler itfMesCmdInsertWeekday */
    FRFONT_TAG_SET_RESOURCE_MOTION             = 0x3c, /* handler itfMesCmdSetResourceMotion */
    FRFONT_TAG_INSERT_SKILL_ELEMENT_ICON       = 0x3d, /* medium: handler itfMesCmdInsertSkillAttributeGlyph */
    FRFONT_TAG_INSERT_LINK_TITLE               = 0x3e, /* handler itfMesCmdInsertLinkTitle */
    FRFONT_TAG_SET_REVEAL_PRESET               = 0x3f, /* handler itfMesCmdSetRevealPreset: sets reveal speed 0x14 and threshold step 0x20 on the current text context, not a global default (a line otherwise starts at speed 255) */
    FRFONT_TAG_HIDE_CHOICE_IF                  = 0x40, /* handler itfMesCmdHideChoiceIf */
    FRFONT_TAG_CHOICE_ACTION                   = 0x41, /* handler itfMesCmdChoiceAction */
    FRFONT_TAG_SET_LAYOUT_ARGS_01              = 0x42, /* handler frTagTableReadArguments01 */
    FRFONT_TAG_SET_LAYOUT_ARGS_23              = 0x43, /* handler frTagTableReadArguments23 */
    FRFONT_TAG_SET_LINK_BROKEN                 = 0x44, /* medium: handler itfMesCmdSetActiveLinkBroken */
    FRFONT_TAG_CLEAR_LINK_BROKEN               = 0x45, /* medium: handler itfMesCmdClearActiveLinkBroken */
    FRFONT_TAG_AUTO_ADVANCE_FRAMES             = 0x46, /* medium: handler itfMesCmdAutoAdvanceFrames */
    FRFONT_TAG_AUTO_ADVANCE_AFTER_VOICE        = 0x47, /* medium: handler itfMesCmdAutoAdvanceAfterVoice */
    FRFONT_TAG_PLAY_VOICE                      = 0x48, /* handler itfMesCmdPlayVoice */
    FRFONT_TAG_PLAY_VOICE_BANK                 = 0x49, /* handler itfMesCmdPlayVoiceBank */
    FRFONT_TAG_PLAY_VOICE_IGNORE_GLYPH_MUTE    = 0x4a, /* medium: handler itfMesCmdPlayVoiceIgnoreGlyphMute: like FRFONT_TAG_PLAY_VOICE but omits only the glyph no-voice test; FLG_OPT_VOICE still applies. No claim of shipped use */
    FRFONT_TAG_PLAY_VOICE_BANK_IGNORE_GLYPH_MUTE = 0x4b /* medium: handler itfMesCmdPlayVoiceBankIgnoreGlyphMute: the bank variant, same mute rule */
} FrFontTag;

/* First argument of FRFONT_TAG_HIDE_CHOICE_IF (itfMesCmdHideChoiceIf).
 * Persona stat order is from datPersonaGetStatWithEquipmentByPcId;
 * flag bank suffixes index the five-entry base table in the handler. */
typedef enum ItfMesChoiceCondition
{
    ITF_MES_COND_ACADEMICS_BELOW = 0,
    ITF_MES_COND_CHARM_BELOW = 1,
    ITF_MES_COND_COURAGE_BELOW = 2,
    ITF_MES_COND_PERSONA_STRENGTH_BELOW = 3,
    ITF_MES_COND_PERSONA_MAGIC_BELOW = 4,
    ITF_MES_COND_PERSONA_ENDURANCE_BELOW = 5,
    ITF_MES_COND_PERSONA_AGILITY_BELOW = 6,
    ITF_MES_COND_PERSONA_LUCK_BELOW = 7,
    ITF_MES_COND_PHYSICAL_CONDITION_IS = 8,
    ITF_MES_COND_PHYSICAL_CONDITION_IS_NOT = 9,
    ITF_MES_COND_SECOND_COMU_EVENT_ABSENT = 10, /* datGetSecondComuEvent returns NULL. */
    ITF_MES_COND_SECOND_COMU_EVENT_PRESENT = 11,
    ITF_MES_COND_FLAG_SET_0 = 12,
    ITF_MES_COND_FLAG_SET_1 = 13,
    ITF_MES_COND_FLAG_SET_2 = 14,
    ITF_MES_COND_FLAG_SET_3 = 15,
    ITF_MES_COND_FLAG_SET_4 = 16,
    ITF_MES_COND_FLAG_CLEAR_0 = 17,
    ITF_MES_COND_FLAG_CLEAR_1 = 18,
    ITF_MES_COND_FLAG_CLEAR_2 = 19,
    ITF_MES_COND_FLAG_CLEAR_3 = 20,
    ITF_MES_COND_FLAG_CLEAR_4 = 21,
    ITF_MES_COND_NOOP_22 = 22,
    ITF_MES_COND_NOOP_23 = 23,
    ITF_MES_COND_NOOP_24 = 24,
    ITF_MES_COND_NOOP_25 = 25
} ItfMesChoiceCondition;

typedef enum FrFontEncoding
{
    FRFONT_TAG_PREFIX_MASK = 0xf0
} FrFontEncoding;

typedef enum FrFontRasterFlags
{
    FRFONT_RASTER_KEEP_WHILE_REFERENCED = 0x1
} FrFontRasterFlags;

#define FRFONT_SLOT_SYSTEM 8

/* Palette 5 with the dimming factor applied. */
#define FRFONT_PALETTE_5_DIM 10

#endif
