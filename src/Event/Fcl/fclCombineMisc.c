





#include "rw/rprandom.h"
#include "pcId.h"
#include "GameIds/personaIds.h"
#include "Event/Fcl/fclCombineIds.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "g_flags.h"

void nmListDestroyContext(NmContext* ctx);



static const FclCombineRule sFclCombineRules[FCL_COMBINE_RULE_COUNT] = // 006a5410
{
    { 0x12e0, PERSONA_SUSANO_O, 2 },
    { 0x204, PERSONA_SURT, 2 },
    { 0x20a, PERSONA_SCATHACH, 2 },
    { 0x20b, PERSONA_ALILAT, 2 },
    { 0x207, PERSONA_ODIN, 2 },
    { 0x208, PERSONA_KOHRYU, 2 },
    { 0x209, PERSONA_CYBELE, 2 },
    { 0x20e, PERSONA_THOR, 2 },
    { 0x20d, PERSONA_MELCHIZEDEK, 2 },
    { 0x210, PERSONA_ARAHABAKI, 2 },
    { 0x211, PERSONA_NORN, 2 },
    { 0x20c, PERSONA_SIEGFRIED, 2 },
    { 0x213, PERSONA_ATTIS, 2 },
    { 0x12e1, PERSONA_THANATOS, 2 },
    { 0x215, PERSONA_YURLUNGUR, 2 },
    { 0x216, PERSONA_BEELZEBUB, 2 },
    { 0x217, PERSONA_CHI_YOU, 2 },
    { 0x218, PERSONA_HELEL, 2 },
    { 0x219, PERSONA_SANDALPHON, 2 },
    { 0x21a, PERSONA_ASURA, 2 },
    { FLG_FUSION_MESSIAH_UNLOCKED, PERSONA_MESSIAH, 2 },
    { 0x212, PERSONA_METATRON, 2 },
    { 0x221, PERSONA_PALE_RIDER, 2 },
    { 0x222, PERSONA_KING_FROST, 2 },
    { 0x223, PERSONA_NATA_TAISHI, 2 },
    { 0x224, PERSONA_NEBIROS, 2 },
    { 0x225, PERSONA_LILITH, 2 },
    { 0x226, PERSONA_MASAKADO, 2 },
    { 0x230, PERSONA_HUA_PO, 2 },
    { 0x231, PERSONA_THOTH, 2 },
    { 0x232, PERSONA_EMPUSA, 2 },
    { 0x233, PERSONA_KARTIKEYA, 2 },
    { 0x234, PERSONA_HELL_BIKER, 2 },
    { 0x236, PERSONA_ORPHEUS_TELOS, 1 },
    { 0x1005, PERSONA_SUSANO_O, 2 },
    { 0x1005, PERSONA_SURT, 2 },
    { 0x1005, PERSONA_SCATHACH, 2 },
    { 0x1005, PERSONA_ALILAT, 2 },
    { 0x1005, PERSONA_ODIN, 2 },
    { 0x1005, PERSONA_KOHRYU, 2 },
    { 0x1005, PERSONA_CYBELE, 2 },
    { 0x1005, PERSONA_THOR, 2 },
    { 0x1005, PERSONA_MELCHIZEDEK, 2 },
    { 0x1005, PERSONA_ARAHABAKI, 2 },
    { 0x1005, PERSONA_NORN, 2 },
    { 0x1005, PERSONA_SIEGFRIED, 2 },
    { 0x1005, PERSONA_ATTIS, 2 },
    { 0x1005, PERSONA_THANATOS, 2 },
    { 0x1005, PERSONA_YURLUNGUR, 2 },
    { 0x1005, PERSONA_BEELZEBUB, 2 },
    { 0x1005, PERSONA_CHI_YOU, 2 },
    { 0x1005, PERSONA_HELEL, 2 },
    { 0x1005, PERSONA_SANDALPHON, 2 },
    { 0x1005, PERSONA_ASURA, 2 },
    { FLG_SCENARIO_ANSWER, PERSONA_MESSIAH, 2 },
    { 0x1005, PERSONA_METATRON, 2 },
    { 0x1005, PERSONA_PALE_RIDER, 2 },
    { 0x1005, PERSONA_KING_FROST, 2 },
    { 0x1005, PERSONA_NATA_TAISHI, 2 },
    { 0x1005, PERSONA_NEBIROS, 2 },
    { 0x1005, PERSONA_LILITH, 2 },
    { 0x1005, PERSONA_MASAKADO, 2 },
    { 0x1005, PERSONA_HUA_PO, 2 },
    { 0x1005, PERSONA_THOTH, 2 },
    { 0x1005, PERSONA_EMPUSA, 2 },
    { 0x1005, PERSONA_KARTIKEYA, 2 },
    { 0x1005, PERSONA_HELL_BIKER, 2 },
};
static const s16 sFclCombineMoonHeartItemScale[30] = // 006a53d0
{
    200, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 200, 200, 200, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 200, 200,
};
#include "Main/Battle/Data/datCalc.h"
typedef struct FclHeartItemRule {
    s16 id;
    s16 rate;
} FclHeartItemRule;
static FclHeartItemRule sFclHeartItemRules[1] = {{0, 1000}};
extern u8 datGetLevel(s16 pcId);
extern s8 datGetSocialLinkLevel(s16 socialLink);
extern u32 datSocialLinkLevelIsNotZero(s16 socialLink);
/* FUSION_PROTOS */
extern s32 datPersonaInheritStats(DatPersonaWork* persona, DatPersonaWork* const* personas, s32 personaCount);
extern void datPersonaInit(DatPersonaWork *persona, u16 personaId);
extern s32 datPersonaCopyBonusStats(DatPersonaWork* persona, DatPersonaWork* source);
extern u32 datPersonaCountValidSkills(DatPersonaWork* persona);
extern s32 datPersonaFindSkillIdx(DatPersonaWork* persona, u16 skillId);
extern u8 datPersonaSetSkill(DatPersonaWork* persona, u16 skillId);
















extern DatPersonaWork* datPersonaAddHeroPersona(u16 personaId);
extern s32 datPersonaRemoveHeroPersonaById(u16 personaId);
extern void datPersonaEquipHeroPersonaById(u16 personaId);

u16 datPersonaGetEquippedHeroPersonaId(void);

















u8* comuGetLinkTitle(s32 socialLink);
static char sFclSkillRankMapJourney[624] = // 006a4ba0
{
    0, 1, 3, 5, 2, 4, 6, 0, 0, 9, 1, 3, 5, 2, 4, 6,
    0, 0, 9, 1, 3, 5, 2, 4, 6, 0, 0, 9, 1, 3, 5, 2,
    4, 6, 0, 0, 9, 6, 7, 8, 0, 0, 0, 9, 9, 2, 3, 4,
    5, 0, 9, 2, 3, 4, 5, 0, 9, 2, 3, 1, 2, 2, 4, 3,
    4, 8, 2, 3, 1, 3, 5, 0, 0, 2, 3, 3, 4, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 2, 3, 3, 2, 5, 5, 7, 8, 1, 4, 3, 3, 4, 2, 5,
    6, 7, 9, 9, 2, 3, 8, 4, 6, 1, 3, 2, 4, 6, 7, 8,
    0, 0, 4, 5, 5, 6, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    2, 3, 5, 3, 5, 7, 9, 1, 3, 2, 2, 6, 4, 5, 2, 4,
    2, 4, 2, 4, 3, 0, 2, 5, 2, 5, 2, 5, 4, 5, 0, 5,
    7, 7, 2, 3, 0, 4, 4, 4, 4, 0, 8, 0, 7, 2, 2, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 4, 5, 6, 7,
    4, 5, 6, 7, 4, 5, 6, 7, 4, 5, 6, 7, 4, 5, 6, 4,
    5, 6, 5, 5, 5, 5, 5, 5, 5, 5, 9, 0, 3, 5, 3, 5,
    3, 5, 3, 4, 3, 4, 3, 4, 3, 4, 0, 0, 0, 0, 0, 0,
    2, 4, 2, 4, 2, 4, 2, 4, 4, 0, 0, 0, 0, 0, 0, 1,
    3, 4, 5, 4, 5, 6, 4, 5, 6, 2, 3, 4, 0, 3, 3, 3,
    5, 3, 5, 0, 0, 9, 9, 0, 0, 0, 7, 6, 9, 6, 0, 0,
    0, 0, 0, 0, 0, 0, 6, 6, 6, 6, 6, 4, 4, 6, 6, 6,
    3, 3, 3, 3, 3, 3, 7, 4, 4, 5, 5, 0, 0, 4, 9, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static char sFclSkillRankMapAnswer[624] = // 006a4e10
{
    0, 1, 3, 5, 2, 4, 6, 0, 0, 9, 1, 3, 5, 2, 4, 6,
    0, 0, 9, 1, 3, 5, 2, 4, 6, 0, 0, 9, 1, 3, 5, 2,
    4, 6, 0, 0, 9, 6, 7, 8, 0, 0, 0, 9, 9, 2, 3, 4,
    5, 0, 9, 2, 3, 4, 5, 0, 9, 2, 3, 1, 2, 2, 4, 3,
    4, 8, 2, 3, 1, 3, 5, 0, 0, 2, 3, 3, 4, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 2, 3, 3, 2, 5, 5, 7, 8, 1, 4, 0, 0, 4, 2, 5,
    6, 7, 9, 9, 2, 3, 8, 4, 6, 1, 3, 2, 4, 6, 7, 8,
    8, 6, 4, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    2, 3, 5, 3, 5, 7, 9, 1, 3, 2, 2, 6, 4, 5, 2, 4,
    2, 4, 2, 4, 3, 0, 2, 5, 2, 5, 2, 5, 4, 5, 0, 5,
    7, 7, 2, 3, 0, 4, 4, 4, 4, 0, 8, 0, 7, 2, 2, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 4, 5, 6, 7,
    4, 5, 6, 7, 4, 5, 6, 7, 4, 5, 6, 7, 4, 5, 6, 4,
    5, 6, 5, 5, 5, 5, 5, 5, 5, 5, 9, 0, 3, 5, 3, 5,
    3, 5, 3, 4, 3, 4, 3, 4, 3, 4, 0, 0, 0, 0, 0, 0,
    2, 4, 2, 4, 2, 4, 2, 4, 4, 0, 0, 0, 0, 0, 0, 1,
    3, 4, 5, 4, 5, 6, 4, 5, 6, 2, 3, 4, 0, 3, 3, 3,
    5, 3, 5, 0, 0, 9, 9, 0, 0, 0, 7, 6, 9, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 6, 6, 6,
    3, 3, 3, 3, 3, 3, 7, 4, 4, 5, 5, 0, 0, 4, 9, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
/* Message record ids of the arrival lines in msg_combine.bmd (record 21 + n); the values are message ids, not persona ids. */
static const s32 sFclCombineArrivalMessageIds[38] = // 006a5630
{
    21, 22, 23, 24, 25, 26, 27, 28,
    29, 30, 31, 32, 33, 34, 35, 36,
    37, 38, 39, 40, 41, 42, 43, 44,
    45, 46, 47, 48, 49, 50, 51, 52,
    53, 54, 55, 56, 57, 58,
};
static FclCombineRecipe sFclRecipes2Way[2] = // 006a58c0
{
    {
        PERSONA_SHIVA,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_RANGDA, 0, 0, 0 }, { PERSONA_BARONG, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_MESSIAH,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_ORPHEUS, 0, 0, 0 }, { PERSONA_THANATOS, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
};
static FclCombineRecipe sFclRecipes3Way[1] = // 006a5ce0
{
    {
        PERSONA_NORN,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_CLOTHO, 0, 0, 0 }, { PERSONA_LACHESIS, 0, 0, 0 }, { PERSONA_ATROPOS, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
};
static FclCombineRecipe sFclRecipesCross[8] = // 006a5d00
{
    {
        PERSONA_KOHRYU,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_GENBU, 0, 0, 0 }, { PERSONA_SEIRYU, 0, 0, 0 }, { PERSONA_SUZAKU, 0, 0, 0 }, { PERSONA_BYAKKO, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_MASAKADO,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_BISHAMONTEN, 0, 0, 0 }, { PERSONA_JIKOKUTEN, 0, 0, 0 }, { PERSONA_KOUMOKUTEN, 0, 0, 0 }, { PERSONA_ZOUCHOUTEN, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_METATRON,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_MICHAEL, 0, 0, 0 }, { PERSONA_URIEL, 0, 0, 0 }, { PERSONA_RAPHAEL, 0, 0, 0 }, { PERSONA_GABRIEL, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_ALICE,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_LILIM, 0, 0, 0 }, { PERSONA_PIXIE, 0, 0, 0 }, { PERSONA_NATA_TAISHI, 0, 0, 0 }, { PERSONA_NARCISSUS, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_GIRIMEHKALA,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_GURR, 0, 0, 0 }, { PERSONA_RANGDA, 0, 0, 0 }, { PERSONA_VETALA, 0, 0, 0 }, { PERSONA_TARAKA, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_LILITH,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_LILIM, 0, 0, 0 }, { PERSONA_VETALA, 0, 0, 0 }, { PERSONA_INCUBUS, 0, 0, 0 }, { PERSONA_SUCCUBUS, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_BLACK_FROST,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_KING_FROST, 0, 0, 0 }, { PERSONA_JACK_FROST, 0, 0, 0 }, { PERSONA_PYRO_JACK, 0, 0, 0 }, { PERSONA_QUEEN_MAB, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_ARAHABAKI,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_OMOIKANE, 0, 0, 0 }, { PERSONA_TAKE_MINAKATA, 0, 0, 0 }, { PERSONA_OKUNINUSHI, 0, 0, 0 }, { PERSONA_KIKURI_HIME, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
};
static FclCombineRecipe sFclRecipesPentagon[5] = // 006a5e00
{
    {
        PERSONA_DAISOUJOU,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_MITHRA, 0, 0, 0 }, { PERSONA_ARA_MITAMA, 0, 0, 0 }, { PERSONA_KUSI_MITAMA, 0, 0, 0 }, { PERSONA_SAKI_MITAMA, 0, 0, 0 }, { PERSONA_NIGI_MITAMA, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_ATTIS,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_INUGAMI, 0, 0, 0 }, { PERSONA_TAKE_MINAKATA, 0, 0, 0 }, { PERSONA_ORTHRUS, 0, 0, 0 }, { PERSONA_VASUKI, 0, 0, 0 }, { PERSONA_UBELLURIS, 0, 0, 0 }, { 0, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_SANDALPHON,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_GARUDA, 0, 0, 0 }, { PERSONA_SUZAKU, 0, 0, 0 }, { PERSONA_YATAGARASU, 0, 0, 0 }, { PERSONA_GURR, 0, 0, 0 }, { PERSONA_HORUS, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_LUCIFER,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_HELEL, 0, 0, 0 }, { PERSONA_SATAN, 0, 0, 0 }, { PERSONA_BEELZEBUB, 0, 0, 0 }, { PERSONA_ABADDON, 0, 0, 0 }, { PERSONA_SAMAEL, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_MARA,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_INCUBUS, 0, 0, 0 }, { PERSONA_MOT, 0, 0, 0 }, { PERSONA_PAZUZU, 0, 0, 0 }, { PERSONA_KUMBHANDA, 0, 0, 0 }, { PERSONA_ATTIS, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
};
static FclCombineRecipe sFclRecipesHexagon[5] = // 006a5ea0
{
    {
        PERSONA_SUSANO_O,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_ORPHEUS, 0, 0, 0 }, { PERSONA_LEGION, 0, 0, 0 }, { PERSONA_OSE, 0, 0, 0 }, { PERSONA_BLACK_FROST, 0, 0, 0 }, { PERSONA_DECARABIA, 0, 0, 0 }, { PERSONA_LOKI, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_ASURA,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_YATAGARASU, 0, 0, 0 }, { PERSONA_QUETZALCOATL, 0, 0, 0 }, { PERSONA_JATAYU, 0, 0, 0 }, { PERSONA_HORUS, 0, 0, 0 }, { PERSONA_SUPARNA, 0, 0, 0 },
                { PERSONA_VISHNU, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_BEELZEBUB,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_BAAL_ZEBUL, 0, 0, 0 }, { PERSONA_INCUBUS, 0, 0, 0 }, { PERSONA_SUCCUBUS, 0, 0, 0 }, { PERSONA_PAZUZU, 0, 0, 0 }, { PERSONA_LILITH, 0, 0, 0 },
                { PERSONA_ABADDON, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_THANATOS,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_GHOUL, 0, 0, 0 }, { PERSONA_PALE_RIDER, 0, 0, 0 }, { PERSONA_LOA, 0, 0, 0 }, { PERSONA_SAMAEL, 0, 0, 0 }, { PERSONA_MOT, 0, 0, 0 }, { PERSONA_ALICE, 0, 0, 0 },
                { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
    {
        PERSONA_ORPHEUS_TELOS,
        { 0, 0 },
        {
            { 0, 0, 0, 0 },
            {
                { PERSONA_THANATOS, 0, 0, 0 }, { PERSONA_ASURA, 0, 0, 0 }, { PERSONA_CHI_YOU, 0, 0, 0 }, { PERSONA_METATRON, 0, 0, 0 }, { PERSONA_HELEL, 0, 0, 0 },
                { PERSONA_MESSIAH, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            },
        },
        { 0, 0, 0, 0 },
    },
};
static FclRecipeSet sFclRecipeSets[5] = // 006a5f40
{
    { sFclRecipes2Way, 2 },
    { sFclRecipes3Way, 1 },
    { sFclRecipesCross, 8 },
    { sFclRecipesPentagon, 5 },
    { sFclRecipesHexagon, 5 },
};

/* Bit of a combine slot in a used/match mask. The unsigned parameter converts the signed slot counter at the call (F.15). */
static inline u32 fclCombineSlotBit(u32 slot)
{
    return 1u << slot;
}

/* measured: 003D5510 hoists the persona table out of the slot loop (opt_loop_invariants on); fclCombineMatchRecipe 2 -> 0 edits with opt_propagation off
 * and the slot number kept in its own u32 local (below): without the pragma the copy is propagated into the accessor call and the narrowing
 * lands after the persona id load (2); a signed slot number is 17. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Matches one special-fusion recipe against the 12 stock slots; fills the match and sets flag 1 when the recipe is
 * incomplete. */
// FUN_003D5510
u32 fclCombineMatchRecipe(FclCombineMatch *match, FclCombineRecipe *recipe, s32 required, FclCombineSlot *slots)
{
    s16 count;
    s32 value;
    s32 bit;
    u32 slotNumber;
    u16 candidate;
    s16 i;
    FclRecipeRequirements *requirements;
    FclCombineEntry *persona;
    FclRecipeIngredient *entry;
    s16 j;
    s16 found;
    s32 used;

    if (match == NULL || recipe == NULL || slots == NULL) {
        K_Assert("fclCombineMisc.c", 0x28);
    }
    if (recipe->resultId == 0) {
        return 0;
    }
    count = 0;
    used = 0;
    requirements = &recipe->requirements;
    i = 0;
    for (; i < 8; i++) {
        entry = &requirements->entries[i];
        value = entry->id;
        if (value != 0) {
            found = 0;
            for (j = 0; j < 12; j++) {
                persona = slots[j].persona;
                if (persona != NULL) {
                    slotNumber = j;
                    candidate = persona->id;
                    bit = fclCombineSlotBit(slotNumber);
                    if ((used & bit) == 0) {
                        if (entry->category != 0) {
                            candidate = gPersonaTable[candidate].arcana;
                        }
                        if (candidate == value) {
                            match->personas[i] = persona;
                            used |= bit;
                            count++;
                            found = 1;
                            break;
                        }
                    }
                }
            }
            if (entry->required != 0 && found == 0) {
                match->flags |= FCL_MATCH_INCOMPLETE;
            }
        }
    }
    if (count >= required) {
        return 1;
    }
    match->flags |= FCL_MATCH_INCOMPLETE;
    return 1;
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_003D5730


s32 fclCombineMatchRecipeByIndex(FclCombineMatch* match, s32 spread, s32 index, FclCombineSlot* slots)
{
    FclCombineRecipe* recipe;
    s16 result;

    if (match == 0) {
        K_Assert("fclCombineMisc.c", 0x58);
    }
    if (sFclRecipeSets[spread].count <= index) {
        return 0;
    }
    recipe = &sFclRecipeSets[spread].recipes[index];
    if (fclCombineIsResultAllowed(recipe->resultId) == 0) {
        return 0;
    }
    if (recipe->resultId == 0) {
        return 0;
    }
    memset(match, 0, 0x28);
    match->recipe = recipe;
    result = fclCombineMatchRecipe(match, recipe, spread + 2, slots);
    return result;
}

/* Preview name of a spread kind: the table is { NULL, NULL, Cross, Pentagon, Hexagon } indexed unchecked, so OrNull covers the valid indices 0 and 1 only; fclBankManager.c routes only
 * kinds 2..4 into the spread preview message. The recipe lookup is separate (see the recipe functions below). */
// FUN_003d5850
const char* fclCombineGetSpreadPreviewNameOrNull(s32 spread)
{
    const char* names[5] = { NULL, NULL, "Cross Spread", "Pentagon Spread", "Hexagon Spread" };

    return names[spread];
}

// FUN_003d58a0
u8* fclCombineGetSocialLinkName(s32 socialLink)
{
    return comuGetLinkTitle(socialLink);
}

/* Preview and award setup both call this for a nonzero link rank. For stable rank r and level L, truncate
 * (((L + (r/2.5 + 1))^3 - L^3) * 1.4 * (3.1 - 0.019*L) + 15). This is explanatory math only: the calculation
 * reads the rank three times and the grouping and float operations matter. */
// FUN_003D58C0
int fclCombineCalcSocialLinkBonusExp(int socialLink, int level)
{
  return (int)((((float)level + ((float)datGetSocialLinkLevel(socialLink) / 2.5f + 1.0f)) *
                ((float)level + ((float)datGetSocialLinkLevel(socialLink) / 2.5f + 1.0f)) *
                ((float)level + ((float)datGetSocialLinkLevel(socialLink) / 2.5f + 1.0f)) -
                (float)(level * level * level)) *
               1.4f *
               ((3.1f + 0.0f) - 0.019f * (float)level) +
               15.0f);
}
/* measured: retail hoists loop-invariant code in this function. */
#pragma push
#pragma opt_loop_invariants on

/* Matches a recipe against a list of ingredient persona ids; returns the mask of ingredients used (0 if a required one
 * is missing) and the matched count. */
// FUN_003D5A40
u32 fclCombineMatchMaterials(FclCombineRecipe *recipe, s16 requiredMaterials, u16 *materialIds, s32 materialCount, s16 *matchedCount)
{
  s32 result;
  s16 count;
  s16 i;
  s32 value;
  s16 j;
  s16 found;
  s32 bit;
  s32 one;
  u16 candidate;
  FclRecipeRequirements *requirements;
  const DatPersonaTableEntry *table;
  FclRecipeIngredient *entry;

  if (recipe->resultId == 0) {
    return 0;
  }
  count = 0;
  result = 0;
  requirements = &recipe->requirements;
  i = 0;
  table = gPersonaTable;
  one = 1;
  for (; i < 8; i++) {
    entry = &requirements->entries[i];
    value = entry->id;
    if (value != 0) {
      found = 0;
      for (j = 0; j < materialCount; j++) {
        bit = (s32)((u32)one << j);
        if ((result & bit) == 0) {
          if (entry->category != 0) {
            candidate = table[materialIds[j]].arcana;
          } else {
            candidate = materialIds[j];
          }
          if (candidate == value) {
            result |= bit;
            count++;
            found = 1;
            break;
          }
        }
      }
      if (entry->required != 0 && found == 0) {
        return 0;
      }
    }
  }
  if (matchedCount != 0) {
    *matchedCount = count;
  }
  return result;
}
#pragma pop


/* Both scans use the same 67 rules in order. A matching require row with a clear flag rejects
 * immediately. An unlock row changes the default to reject but succeeds immediately if set. */
// FUN_003D5BB0
u32 fclCombineIsResultAllowed(u32 personaId)
{
    u32 i;
    u32 result;
    u32 id;
    const FclCombineRule* rule;
    s16 bits;

    result = 1;
    i = 0;
    id = personaId & 0xffff;
    while (i < FCL_COMBINE_RULE_COUNT) {
        rule = &sFclCombineRules[i];
        if (id == rule->personaId) {
            bits = rule->bits;
            if ((bits & FCL_RULE_REQUIRE_FLAG) != 0) {
                if (datGetFlag(rule->flagId) == 0) {
                    return 0;
                }
            } else if ((bits & FCL_RULE_UNLOCK_IF_SET) != 0) {
                result = 0;
                if (datGetFlag(rule->flagId) == 1) {
                    return 1;
                }
            }
        }
        i = i + 1;
    }
    return result;
}

/* The persona id parameters of this and fclCombineIsExcludedId are int: fclCombinePickAtOrAboveWithTopFallback/fclCombinePickAtOrBelowWithTopFallback pass their u16 counter, and
 * retail shares the loop test's widening with these arguments while the table row index widens separately (F.15:
 * the conversion type is part of the CSE key; with u32 parameters the row index and the arguments shared one, 7 edits each). */
static inline u32 fclCombineResultAllowed(s32 personaId)
{
    u32 i;
    u32 result;
    const FclCombineRule* rule;
    s16 bits;

    result = 1;
    i = 0;
    while (i < FCL_COMBINE_RULE_COUNT) {
        rule = &sFclCombineRules[i];
        if (personaId == rule->personaId) {
            bits = rule->bits;
            if ((bits & FCL_RULE_REQUIRE_FLAG) != 0) {
                if (datGetFlag(rule->flagId) == 0) {
                    return 0;
                }
            } else if ((bits & FCL_RULE_UNLOCK_IF_SET) != 0) {
                result = 0;
                if (datGetFlag(rule->flagId) == 1) {
                    return 1;
                }
            }
        }
        i = i + 1;
    }
    return result;
}

// FUN_003d5c90
char* fclCombineGetSkillRankMap(void)
{
    if (datGetScenarioMode() != 0) {
        return sFclSkillRankMapAnswer;
    }
    return sFclSkillRankMapJourney;
}

// FUN_003D5CD0
s32 fclCombineFillStockSlots(FclCombineSlot* slots)
{
    s16 i;
    s16 count;

    count = 0;
    memset(slots, 0, sizeof(*slots) * 12);
    for (i = 0; i < (u16)datPersonaGetHeroStockCapacity(); i++) {
        DatPersonaWork* persona = datPersonaGetHeroPersona(i);
        if (persona != NULL) {
            FclCombineSlot* slot = &slots[count];
            slot->flags = 0;
            slot->persona = persona;
            slot->table = &gPersonaTable[persona->id];
            count++;
        }
    }
    return count;
}
// HARVESTED 3D-42FF

/* Message id of the confirm prompt for a result persona: 68-77 for Social Link level 1-10, 78 when the arcana's Social
 * Link is not established. */
// FUN_003D5DC0
s32 fclCombineGetSocialLinkPromptMessage(u32 personaId)
{
    static const s16 sFclCombineSocialLinkPromptMessages[] = {
        FCL_COMBINE_MSG_LINK_PROMPT_NONE, FCL_COMBINE_MSG_LINK_PROMPT_LV1, FCL_COMBINE_MSG_LINK_PROMPT_LV2,
        FCL_COMBINE_MSG_LINK_PROMPT_LV3, FCL_COMBINE_MSG_LINK_PROMPT_LV4, FCL_COMBINE_MSG_LINK_PROMPT_LV5,
        FCL_COMBINE_MSG_LINK_PROMPT_LV6, FCL_COMBINE_MSG_LINK_PROMPT_LV7, FCL_COMBINE_MSG_LINK_PROMPT_LV8,
        FCL_COMBINE_MSG_LINK_PROMPT_LV9, FCL_COMBINE_MSG_LINK_PROMPT_LV10, 0
    };
    s32 level = 0;
    s32 index = (u16)personaId;

    if (datSocialLinkLevelIsNotZero(datFindSocialLinkByArcana(gPersonaTable[index].arcana)) != 0) {
        level = datGetSocialLinkLevel(datFindSocialLinkByArcana(gPersonaTable[index].arcana));
    }
    return sFclCombineSocialLinkPromptMessages[level];
}

typedef struct FclCombineArcanaPairs {
    u8 result[22][22];
} FclCombineArcanaPairs;
extern const FclCombineArcanaPairs sFclCombineArcanaNormal; /* Normal fusion arcana outcomes. */

/* Retail reads symbol + 22 * min + max. Arcana 22 exceeds a C dimension;
 * these biased views do not establish storage boundaries. See docs/data-tables.md#fusion. */
static inline u8 fclCombinePairArcana(const FclCombineArcanaPairs *table, s32 first, s32 second)
{
    if (first == 0 || second == 0) {
        K_Assert("fclCombineMisc.c", 0x80);
    }
    if (first < second) {
        return table->result[first][second];
    }
    return table->result[second][first];
}

extern const FclCombineArcanaPairs sFclCombineArcanaThreeWayFirst; /* Three-way fusion, first stage. */
extern const FclCombineArcanaPairs sFclCombineArcanaThreeWaySecond; /* Three-way fusion, second stage. */

/* measured: 003D5E60 nd 27 -> 0; the persona table pointer is hoisted out of the sort loop. */
#pragma push
#pragma opt_loop_invariants on
/* Result arcana of a 3-persona (Triangle Spread) fusion from the sorted ingredients and the two arcana pair tables. */
// FUN_003D5E60
u8 fclCombineGetTriangleArcana(DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third)
{
    DatPersonaWork *sorted[4] = {first, second, third};
    s8 pairs[3][2] = {{0, 2}, {0, 1}, {1, 2}};
    s16 i;
    u8 topArcana;
    u8 midArcana;
    u8 lowArcana;
    s32 stage;

    if (first == NULL || second == NULL || third == NULL) {
        K_Assert("fclCombineMisc.c", 0x131);
    }
    for (i = 0; i < 3; i++) {
        if (sorted[pairs[i][0]]->level < sorted[pairs[i][1]]->level ||
            (sorted[pairs[i][0]]->level == sorted[pairs[i][1]]->level &&
             gPersonaTable[sorted[pairs[i][0]]->id].arcana > gPersonaTable[sorted[pairs[i][1]]->id].arcana)) {
            sorted[3] = sorted[pairs[i][0]];
            sorted[pairs[i][0]] = sorted[pairs[i][1]];
            sorted[pairs[i][1]] = sorted[3];
        }
    }
    topArcana = gPersonaTable[sorted[0]->id].arcana;
    midArcana = gPersonaTable[sorted[1]->id].arcana;
    lowArcana = gPersonaTable[sorted[2]->id].arcana;
    if (topArcana == 0 || midArcana == 0 || lowArcana == 0) {
        K_Assert("fclCombineMisc.c", 0x142);
    }
    stage = fclCombinePairArcana(&sFclCombineArcanaThreeWayFirst, midArcana, lowArcana);
    if (stage == 0) {
        return 0;
    }
    return fclCombinePairArcana(&sFclCombineArcanaThreeWaySecond, topArcana, stage);
}
#pragma opt_loop_invariants reset
#pragma pop

/* Tries the special-fusion recipes of a spread on the given ingredient ids; on a match builds the result persona and
 * returns its arcana, else 0. */
// FUN_003D6200
u8 fclCombineFuseSpecial(DatPersonaWork *persona, s32 spread, u16 *materials, s32 materialCount)
{
    s32 recipeIndex;
    FclCombineRecipe *recipe;
    s32 recipeCount;
    s32 required;
    s16 matched;

    if (persona == NULL || materials == NULL || spread >= FCL_SPREAD_COUNT) {
        K_Assert("fclCombineMisc.c", 0x14f);
    }
    recipe = sFclRecipeSets[spread].recipes;
    recipeCount = sFclRecipeSets[spread].count;
    recipeIndex = 0;
    required = (s16)(spread + 2);
    for (; recipeIndex < recipeCount; recipeIndex++) {
        u32 mask;
        matched = 0;
        mask = fclCombineMatchMaterials(recipe, (s16)(spread + 2), materials, materialCount, &matched);
        mask = matched >= required ? mask : 0;
        if (mask != 0 && fclCombineResultAllowed(recipe->resultId) != 0) {
            datPersonaInit(persona, recipe->resultId);
            {
                s32 skillIndex;
                for (skillIndex = 0; skillIndex < 4; skillIndex++) {
                    u16 *skillEntry = &recipe->skills[skillIndex];
                    if (*skillEntry != 0 && datPersonaFindSkillIdx(persona, *skillEntry) == -1) {
                        if (!datPersonaSetSkill(persona, *skillEntry)) {
                            break;
                        }
                    }
                }
            }
            return gPersonaTable[persona->id].arcana;
        }
        recipe++;
    }
    return 0;
}

/* Normal Spread fusion of two personas: returns 2 special / 1 ordinary / 0 impossible. For ordinary Normal
 * fusion, the threshold is the mean base level (rounded down) + 1. Use Below if both input arcana match
 * the result, otherwise Above. */
// FUN_003D64A0
u32 fclCombineFuseNormal(DatPersonaWork *result, u16 firstId, u16 secondId)
{
    u16 recipeIds[2];
    u16 ingredientIds[12];
    s32 firstArcana;
    u8 secondArcana;
    u8 resultArcana;
    u8 level;
    u16 resultId;

    recipeIds[0] = firstId;
    recipeIds[1] = secondId;
    if (result == NULL || firstId == 0 || secondId == 0) {
        K_Assert("fclCombineMisc.c", 0x175);
    }
    if (fclCombineFuseSpecial(result, FCL_SPREAD_NORMAL, recipeIds, 2) != 0) {
        return FCL_FUSE_SPECIAL;
    }
    secondArcana = gPersonaTable[secondId].arcana;
    firstArcana = gPersonaTable[firstId].arcana;
    resultArcana = fclCombinePairArcana(&sFclCombineArcanaNormal, firstArcana, secondArcana);
    if (resultArcana == 0) {
        memset(result, 0, sizeof(*result));
        return FCL_FUSE_NONE;
    }
    memset(ingredientIds, 0, sizeof(ingredientIds));
    ingredientIds[0] = firstId;
    ingredientIds[1] = secondId;
    level = (gPersonaTable[firstId].baseLevel + gPersonaTable[secondId].baseLevel) / 2 + 1;
    if (resultArcana == gPersonaTable[firstId].arcana &&
        resultArcana == gPersonaTable[secondId].arcana) {
        resultId = fclCombinePickAtOrBelowWithTopFallback(resultArcana, level, ingredientIds);
        if (resultId == 0) {
            return FCL_FUSE_NONE;
        }
    } else {
        resultId = fclCombinePickAtOrAboveWithTopFallback(resultArcana, level, ingredientIds);
        if (resultId == 0) {
            return FCL_FUSE_NONE;
        }
    }
    datPersonaInit(result, resultId);
    return FCL_FUSE_ORDINARY;
}

/* Triangle Spread fusion of three personas; returns 2 special / 1 ordinary / 0 impossible. */
// FUN_003D6740
u32 fclCombineFuseTriangle(DatPersonaWork *persona, DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third)
{
    u16 ids[3];
    u16 inputs[12];
    u8 arcana;
    u8 level;
    u16 result;
    u16 firstId;
    u16 secondId;
    u16 thirdId;

    ids[0] = first->id;
    ids[1] = second->id;
    ids[2] = third->id;
    if (persona == NULL || first == NULL || second == NULL || third == NULL) {
        K_Assert("fclCombineMisc.c", 0x1a0);
    }
    if ((u8)fclCombineFuseSpecial(persona, FCL_SPREAD_TRIANGLE, ids, 3) != 0) {
        return FCL_FUSE_SPECIAL;
    }
    arcana = fclCombineGetTriangleArcana(first, second, third);
    if (arcana == 0) {
        memset(persona, 0, sizeof(*persona));
        return FCL_FUSE_NONE;
    }
    memset(inputs, 0, sizeof(inputs));
    firstId = first->id;
    inputs[0] = firstId;
    secondId = second->id;
    inputs[1] = secondId;
    thirdId = third->id;
    inputs[2] = thirdId;
    level = (gPersonaTable[thirdId].baseLevel +
             (gPersonaTable[firstId].baseLevel + gPersonaTable[secondId].baseLevel)) / 3 + 5;
    result = fclCombinePickAtOrAboveWithTopFallback(arcana, level, inputs);
    if (result == 0) {
        return FCL_FUSE_NONE;
    }
    datPersonaInit(persona, result);
    return FCL_FUSE_ORDINARY;
}

/* Clear the output Persona and resolve spread kind 0-4 from kind + 2 ingredients. Apply inherited stats only on
 * success; return 0 for no result, 1 for ordinary or 2 for special fusion. */
// FUN_003D6910
u8 fclCombineFuse(DatPersonaWork* persona, s32 kind, FclCombineEntry** inputs)
{
    u16 ids[8];
    s32 counts[5] = { 2, 3, 4, 5, 6 };
    s32 count;
    s32 i;
    s32 result;

    if (!(inputs != 0 && kind < FCL_SPREAD_COUNT)) {
        K_Assert("fclCombineMisc.c", 0x1c2);
    }
    memset(persona, 0, sizeof(DatPersonaWork));
    count = counts[kind];
    switch (kind) {
    case FCL_SPREAD_NORMAL:
        result = fclCombineFuseNormal(persona, inputs[0]->id, inputs[1]->id) & 0xFF;
        if (result == FCL_FUSE_NONE) {
            return FCL_FUSE_NONE;
        }
        break;
    case FCL_SPREAD_TRIANGLE:
        result = fclCombineFuseTriangle(persona, inputs[0], inputs[1], inputs[2]) & 0xFF;
        if (result == FCL_FUSE_NONE) {
            return FCL_FUSE_NONE;
        }
        break;
    default:
        for (i = 0; i < count; i++) {
            if (inputs[i] != 0) {
                ids[i] = inputs[i]->id;
            }
        }
        result = fclCombineFuseSpecial(persona, kind, ids, count);
        if (result == FCL_FUSE_NONE) {
            return FCL_FUSE_NONE;
        }
        result = FCL_FUSE_SPECIAL;
        break;
    }
    datPersonaInheritStats(persona, inputs, count);
    return result;
}
/* Builds the full fusion result (persona, stat gain, inherited skills, 'special' and 'above your level' flags). */
// FUN_003D6AE0
u8 fclCombineBuildResult(FclCombineResult* result, s32 kind, FclCombineEntry** inputs)
{
    s32 counts[5] = { 2, 3, 4, 5, 6 };
    DatPersonaWork before;
    u8 kindResult;
    s32 level;
    s32 i;

    memset(result, 0, sizeof(FclCombineResult));
    memset(&before, 0, sizeof(DatPersonaWork));
    kindResult = fclCombineFuse(&result->persona, kind, inputs);
    if (kindResult == FCL_FUSE_SPECIAL) {
        result->flags |= FCL_RESULT_SPECIAL;
    }
    /* On success Fuse already applied the stats3 carry. Even NONE continues through skill inheritance;
     * statGain compares naturalStats against this snapshot, not the earlier carry. */
    memcpy(&before, &result->persona, sizeof(DatPersonaWork));
    /* The fusion entry is the common persona header. */
    fclCombineApplySkillInheritance(&result->persona, inputs, counts[kind]);
    level = result->persona.level;
    if (datGetLevel(PC_HERO) < level) {
        result->flags |= FCL_RESULT_ABOVE_LEVEL;
    }
    for (i = 0; i < PERSONA_STAT_MAX; i++) {
        u8* stat = &result->persona.naturalStats[i];
        result->statGain[i] = *stat - before.naturalStats[i];
    }
    for (i = 0; i < PERSONA_MAX_SKILLS; i++) {
        u16* skill = &result->persona.skills[i];
        if (*skill != before.skills[i]) {
            result->inherited[i] = result->persona.skills[i];
        } else {
            result->inherited[i] = 0;
        }
    }
    return kindResult;
}

/* measured: 003D6C90 nd 124 -> 0; retain both signed zero-width checks. */
#pragma push
#pragma opt_foldconstants off
#pragma opt_propagation off
static inline s32 fclCombineRollBounded(u32 range)
{
    u32 roll = RpRandom();
    u32 precision = 65535u;
    return (s32)((roll % precision) * range / precision);
}

/* Rolls whether a fusion turns into an accident (1/64 Normal, 1/32 Triangle, never for special spreads; raised rates
 * under flag 0xbdd). */
// FUN_003D6C90
u32 fclCombineRollAccident(s32 accidentMode)
{
    if (datGetFlag(FLG_HARVEST_FUSION_ACCIDENT_ROLL) != 0) {
        switch (accidentMode) {
        case 0: {
            s32 outcome = fclCombineRollBounded(36);
            if (outcome < 6) {
                return 1;
            }
            break;
        }
        case 1: {
            s32 outcome = fclCombineRollBounded(9);
            if (outcome < 3) {
                return 1;
            }
            break;
        }
        case 2: {
            /* The disabled mode still advances the RNG. */
            s32 outcome = fclCombineRollBounded(0);
            if (outcome < 0) {
                return 1;
            }
            break;
        }
        }
    } else {
        switch (accidentMode) {
        case 0: {
            s32 outcome = fclCombineRollBounded(4096);
            if (outcome < 64) {
                return 1;
            }
            break;
        }
        case 1: {
            s32 outcome = fclCombineRollBounded(1024);
            if (outcome < 32) {
                return 1;
            }
            break;
        }
        case 2: {
            s32 outcome = fclCombineRollBounded(0);
            if (outcome < 0) {
                return 1;
            }
            break;
        }
        }
    }
    return 0;
}
#pragma opt_foldconstants reset
#pragma opt_propagation reset
#pragma pop

/* Carry nonzero inherited entries absent from the accident/Wild Card replacement. A full destination can
 * return early, before rebuilding the inherited slots. Callers ignore the return and still copy bonusStats
 * and stats3, not naturalStats. */
// FUN_003D6E60
s32 fclCombineCarryInheritedSkills(FclCombineResult* result, FclCombineResult* source)
{
    DatPersonaWork before;
    u32 skill;
    s32 i;
    s32 j;

    memcpy(&before, &result->persona, sizeof(DatPersonaWork));
    for (i = 0; i < PERSONA_MAX_SKILLS; i++) {
        /* Retail forms the inherited-skill slot address base first (E.5). */
        u16* inherited = &source->inherited[i];
        skill = *inherited;
        if (skill != 0) {
            if ((s32)datPersonaCountValidSkills(&result->persona) >= 8) {
                return 0;
            }
            if (datPersonaFindSkillIdx(&result->persona, skill) == -1) {
                datPersonaSetSkill(&result->persona, skill);
            }
        }
    }
    for (j = 0; j < PERSONA_MAX_SKILLS; j++) {
        u16* current = &result->persona.skills[j];
        if (*current != before.skills[j]) {
            result->inherited[j] = result->persona.skills[j];
        } else {
            result->inherited[j] = 0;
        }
    }
    return 0;
}

#pragma push
#pragma auto_inline on
static inline s32 fclCombineLevelWithinWindow(s32 personaLevel, s32 playerLevel)
{
    if (playerLevel - 10 <= personaLevel && playerLevel + 1 >= personaLevel) {
        return 1;
    }
    return 0;
}
#pragma pop
/* Draw arcana 2..20 and a threshold from hero level -10..+1, clamped to 1..99. Retry owned or base IDs;
 * reject zero and results outside the level window. The separate Wild Card path uses Below(1, level + 3)
 * without this retry. */
// FUN_003D6F80
u32 fclCombineMakeAccidentPersona(FclCombineResult *output, FclCombineResult *base, void *party)
{
    // Retail narrows the pick id (`andi $v1,$s0,0xffff`) again where the duplicate-id test and the zero test read it, though the call's result was
    // narrowed on assignment already: the two reads are conversions to an unsigned word (F.15, a value-converting cast retail visibly performs), the
    // field first in the compare as retail orders the beq.
    // The level window is an inline returning 1 inside the window (`level - 10 <= p && level + 1 >= p`) on the lbu level (18 -> 4).
    s32 arcana;
    s32 target;
    u16 personaId;
    s32 personaLevel;
    u8 level;

    if (base == 0 || output == 0) {
        K_Assert("fclCombineMisc.c", 0x2b8);
    }
    memset(output, 0, sizeof(FclCombineResult));
    do {
        do {
            arcana = fclCombineRollBounded(0x13) + 2;
            target = (u8)datGetLevel(PC_HERO) + fclCombineRollBounded(0xc) - 10;
            if (target <= 0) {
                target = 1;
            } else if (target > 99) {
                target = 99;
            }
            personaId = fclCombinePickAtOrAboveWithTopFallback(arcana, target, party);
        } while (datPersonaGetHeroPersonaById(personaId) != 0);
    } while (base->persona.id == (u32)personaId);
    if ((u32)personaId == 0) {
        return 0;
    }
    datPersonaInit(&output->persona, personaId);
    personaLevel = output->persona.level;
    level = datGetLevel(PC_HERO);
    if (fclCombineLevelWithinWindow(personaLevel, level) == 0) {
        return 0;
    }
    fclCombineCarryInheritedSkills(output, base);
    datPersonaCopyBonusStats(&output->persona, &base->persona);
    return 1;
}

// FUN_003d7180
u32 fclCombineRollWildCard(s32 accidentMode)
{
    return (s32)(((RpRandom() % 0xffff) * 1000) / 0xffff) < 500;
}

/* Builds the Wild Card result of an accident: a Fool-arcana persona around the hero's level + 3. */
// FUN_003D71D0
u32 fclCombineMakeWildCard(FclCombineResult* result, FclCombineResult* base, u16* partyIds)
{
    u8 level;
    u16 personaId;

    if (base == 0 || result == 0) {
        K_Assert("fclCombineMisc.c", 0x2e5);
    }
    memset(result, 0, sizeof(FclCombineResult));
    level = datGetLevel(PC_HERO);
    personaId = fclCombinePickAtOrBelowWithTopFallback(1, level + 3, partyIds);
    if (personaId == 0) {
        return 0;
    }
    if (datPersonaGetHeroPersonaById(personaId) != 0 || base->persona.id == personaId) {
        return 0;
    }
    datPersonaInit(&result->persona, personaId);
    fclCombineCarryInheritedSkills(result, base);
    datPersonaCopyBonusStats(&result->persona, &base->persona);
    return 1;
}

/* measured: 003D72F0 nd 22 -> 0; keep the accident rule table address before its lookup loop. */
static inline s32 fclCombineFindHeartItemRate(const DatPersonaWork *persona)
{
    u32 i;
    for (i = 0; i < sizeof(sFclHeartItemRules) / sizeof(sFclHeartItemRules[0]); i++) {
        if (persona->id == sFclHeartItemRules[i].id) {
            return sFclHeartItemRules[i].rate;
        }
    }
    return -1;
}

#pragma push
#pragma opt_loop_invariants on
/* From hero level 10, the first scaled draw below chance sets HEART_ITEM. A fresh scaled draw at or above the
 * rule rate (zero when absent) also sets mask 8. datPersonaGetHeartItemState checks that bit only with
 * HEART_ITEM. Return zero either way. */
// FUN_003D72F0
u32 fclCombineRollHeartItem(DatPersonaWork *persona)
{
    u32 chance;
    s32 baseRate;
    u8 level;
    s16 multiplier;
    s32 rate;

    datGetSocialLinkLevel(datFindSocialLinkByArcana(gPersonaTable[persona->id].arcana));
    level = datGetLevel(PC_HERO);
    if (level < 10) {
        return 0;
    }
    multiplier = sFclCombineMoonHeartItemScale[clndGetCurrentMoonPhase()];
    baseRate = gPersonaTable[persona->id].heartItemChance;
    chance = baseRate * multiplier / 100;
    if ((RpRandom() % 65535U * 100) / 65535U < chance) {
        rate = fclCombineFindHeartItemRate(persona);
        if (rate == -1) {
            rate = 0;
        }
        persona->flags |= PERSONA_FLAG_HEART_ITEM;
        if ((RpRandom() % 65535U * 1000) / 65535U >= rate) {
            persona->flags |= PERSONA_FLAG_HEART_ITEM_GIFT;
        }
    }
    return 0;
}
#pragma opt_loop_invariants reset
#pragma pop

/* Message id of the line the newly fused Persona speaks (one of 38 arrival lines chosen by the persona's table byte). */
// FUN_003d74b0
s32 fclCombineGetArrivalMessage(u32 personaId)
{
    DatPersonaTableEntry* table;

    table = gPersonaTable;
    return sFclCombineArrivalMessageIds[table[personaId & 0xffff].arrivalLine];
}
/* W389 sweep: opt_lifetimes on measured nd796/obj1344 -> nd788/obj1344 (window 1344). */

typedef struct FclCombineInheritStep {
    s8 minSkills;
    s8 count;
} FclCombineInheritStep;
static const FclCombineInheritStep sFclCombineInheritSteps[9] = // 006a48d0
{
    { 0, 1 },
    { 2, 1 },
    { 4, 1 },
    { 6, 2 },
    { 9, 3 },
    { 12, 4 },
    { 24, 5 },
    { 32, 6 },
    { 42, 8 },
};
static const s16 sFclCombineSkillWeights[18][19] = // 006a48f0
{
    { 15, 15, 15, 119, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    { 3, 3, 3, 119, 0, 0, 0, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    { 3, 3, 3, 0, 119, 0, 0, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    { 3, 3, 3, 0, 0, 119, 0, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    { 3, 3, 3, 0, 0, 0, 119, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    { 0, 0, 0, 3, 3, 3, 3, 3, 119, 0, 0, 0, 0, 0, 0, 0, 15, 15, 15 },
    { 3, 3, 3, 3, 3, 3, 3, 3, 0, 119, 15, 15, 15, 15, 15, 15, 0, 0, 3 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 15, 15, 15, 15, 15, 3, 0, 3, 3, 3, 3, 3, 3, 119, 57, 15 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 15, 119, 15, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 15 },
    { 119, 15, 15, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 15 },
    { 15, 15, 119, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 15 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 3, 3, 3, 3, 3, 0, 15, 57, 57, 57, 57, 57, 57, 0, 15, 15 },
    { 0, 0, 0, 3, 3, 3, 3, 3, 57, 57, 3, 3, 3, 3, 3, 3, 3, 3, 15 },
    { 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
};

/* Rows come from PERSONA +0xa (0..17); columns from signed SKILL #0 attr (-1 maps to 18, also used
 * directly). Divisors are signed byte loads from the scenario rank map; zero excludes the skill from this
 * inheritance candidate list. In US data both maps contain only 0..9. */
static inline s32 fclCombineSkillWeight(DatPersonaWork *persona, s32 skillId)
{
    s32 column;
    s32 base;
    s32 divisor;

    if (persona == NULL) {
        K_Assert("fclCombineMisc.c", 0x387);
    }
    column = gDatSkillAttrTable[skillId].attr;
    if (column == -1) {
        column = FCL_INHERIT_FALLBACK_COLUMN;
    }
    base = sFclCombineSkillWeights[gPersonaTable[persona->id].skillInheritanceWeightRow][column];
    if (datGetScenarioMode() != 0) {
        divisor = sFclSkillRankMapAnswer[skillId];
    } else {
        divisor = sFclSkillRankMapJourney[skillId];
    }
    if (divisor == 0) {
        return 0;
    }
    return base * FCL_INHERIT_WEIGHT_SCALE / divisor;
}

static inline s32 fclCombineInheritCount(s32 total)
{
    s32 i;

    for (i = 8; i >= 0; i--) {
        if (sFclCombineInheritSteps[i].minSkills <= total) {
            return sFclCombineInheritSteps[i].count;
        }
    }
    return 0;
}

/* measured: 003D74F0 edits 43 -> 8 with opt_lifetimes on beside opt_loop_invariants (the loops share i and j), then 8 -> 0 with the candidate insertion
 * written through `node` (`node = nmListAppendNewNode(...); node->key = skill;`): the pick loops' cursor is then a later web of `node`, numbered after the web of `i`, which is retail's $s2/$s3 order (F.19). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Skill inheritance of a fusion: collects the ingredients' skills the result lacks, picks some by weighted random
 * (weights from the persona's inheritance row and the skill's rank), and fills the open skill slots. */
// FUN_003D74F0
void fclCombineInheritSkills(DatPersonaWork *persona, DatPersonaWork **inputs, s32 count)
{
    s32 i;
    s32 total;
    s32 sum;
    NmContext *candidates;
    NmNode *node;
    s32 picks;
    s32 openSlots;
    s32 *weights;
    s32 j;
    s32 acc;
    s32 roll;
    u16 skill;

    if (persona == NULL || inputs == NULL || count <= 0) {
        K_Assert("fclCombineMisc.c", 0x3a6);
    }
    total = 0;
    candidates = nmListAllocContext(0, NULL, NULL, NULL);
    for (i = 0; i < count; i++) {
        for (j = 0; j < 8; j++) {
            skill = inputs[i]->skills[j];
            if (skill != 0) {
                total++;
                if (datPersonaFindSkillIdx(persona, skill) == -1 &&
                    nmListFindNodeByKey(candidates, &candidates->list, skill) == NULL) {
                    if (fclCombineSkillWeight(persona, skill) != 0) {
                        node = nmListAppendNewNode(candidates, 0, 0);
                        node->key = skill;
                    }
                }
            }
        }
    }
    if (total == 0 || candidates->list.count == 0) {
        nmListDestroyContext(candidates);
        return;
    }
    picks = fclCombineInheritCount(total);
    openSlots = 8 - datPersonaCountValidSkills(persona);
    if (openSlots == 0) {
        nmListDestroyContext(candidates);
        return;
    }
    if (openSlots < picks) {
        picks = openSlots;
    }
    weights = RwMalloc(total * 4, 0x40000);
    while (picks != 0) {
        i = 0;
        sum = 0;
        node = candidates->list.head;
        if (node != NULL) {
            for (; node != NULL; node = node->next) {
                skill = node->key;
                weights[i] = fclCombineSkillWeight(persona, skill);
                if (weights[i] == 0) {
                    K_Assert("fclCombineMisc.c", 0x3e2);
                }
                sum += weights[i];
                i++;
            }
            j = 0;
            acc = 0;
            roll = sum * (RpRandom() % 65535U) / 65535U;
            for (node = candidates->list.head; node != NULL; node = node->next) {
                acc += weights[j];
                skill = node->key;
                if (roll < acc) {
                    datPersonaSetSkill(persona, skill);
                    picks--;
                    nmListRemoveAndFreeNode(candidates, &candidates->list, node);
                    break;
                }
                j++;
            }
        } else {
            break;
        }
    }
    nmListDestroyContext(candidates);
    RwFree(weights);
}
#pragma pop
/* Entry of the skill inheritance for a fusion result (wraps fclCombineInheritSkills). */
// FUN_003d7a30
s32 fclCombineApplySkillInheritance(FclCombineEntry* persona, FclCombineEntry** record, s32 mode)
{
    DatPersonaTableEntry* table;

    table = gPersonaTable;
    datGetSocialLinkLevel(datFindSocialLinkByArcana(table[persona->id].arcana));
    fclCombineInheritSkills(persona, record, mode);
    return 0;
}

/* Definition flags 0x1 and 0x2 independently exclude ordinary search candidates. Neither is an instance
 * validity bit. The searches cover definition IDs 0..0xbf, not every ID in PERSONA. */
static inline s32 fclCombineIsFusable(DatPersonaTableEntry *entry)
{
    if ((entry->flags & 1) != 0) {
        return 0;
    }
    if ((entry->flags & 2) != 0) {
        return 0;
    }
    return 1;
}

/* Twelve zero-padded IDs to exclude, not the entire stock. */
static inline s32 fclCombineIsExcludedId(u16 *ingredientIds, s32 personaId)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        if (personaId == ingredientIds[i]) {
            return 1;
        }
    }
    return 0;
}

/* measured: opt_loop_invariants on, fclCombinePickAtOrAboveWithTopFallback 64 -> 0 edit instructions. */
#pragma push
#pragma opt_loop_invariants on
/* Pick the lowest eligible base level >= the threshold, excluding ingredients. Keep the first nonzero ID
 * on ties. Track top before excluding ingredients: if there is no pick and top is strictly below the threshold,
 * the fallback can return an ingredient. */
// FUN_003D7AC0
u16 fclCombinePickAtOrAboveWithTopFallback(u8 arcana, u8 level, u16 *ingredientIds)
{
    u16 i;
    u16 pick = 0;
    u16 top = 0;

    for (i = 0; i < 0xc0; i++) {
        if (arcana == gPersonaTable[i].arcana) {
            if (fclCombineIsFusable(&gPersonaTable[i]) != 0) {
                if (fclCombineResultAllowed(i) != 0) {
                    if (top == 0 || gPersonaTable[top].baseLevel < gPersonaTable[i].baseLevel) {
                        top = i;
                    }
                    if (gPersonaTable[i].baseLevel >= level) {
                        if (fclCombineIsExcludedId(ingredientIds, i) == 0) {
                            if (pick == 0 || gPersonaTable[i].baseLevel < gPersonaTable[pick].baseLevel) {
                                pick = i;
                            }
                        }
                    }
                }
            }
        }
    }
    if (!top) {
        K_Assert("fclCombineMisc.c", 0x45b);
    }
    if (pick == 0) {
        if (gPersonaTable[top].baseLevel < level) {
            pick = top;
        }
    }
    return pick;
}

#pragma opt_loop_invariants reset
#pragma pop

/* measured: opt_loop_invariants on, fclCombinePickAtOrBelowWithTopFallback 64 -> 0 edit instructions. */
#pragma push
#pragma opt_loop_invariants on
/* Pick the highest eligible base level <= the threshold, excluding ingredients. Keep the first nonzero ID
 * on ties. As in Above, top is tracked before excluding ingredients: if there is no pick and top is strictly
 * below the threshold, the fallback can return an ingredient. Wild Card also uses this search. */
// FUN_003D7DA0
u16 fclCombinePickAtOrBelowWithTopFallback(u8 arcana, u8 level, u16 *ingredientIds)
{
    u16 i;
    u16 pick = 0;
    u16 top = 0;

    for (i = 0; i < 0xc0; i++) {
        if (arcana == gPersonaTable[i].arcana) {
            if (fclCombineIsFusable(&gPersonaTable[i]) != 0) {
                if (fclCombineResultAllowed(i) != 0) {
                    if (top == 0 || gPersonaTable[top].baseLevel < gPersonaTable[i].baseLevel) {
                        top = i;
                    }
                    if (gPersonaTable[i].baseLevel <= level) {
                        if (fclCombineIsExcludedId(ingredientIds, i) == 0) {
                            if (pick == 0 || gPersonaTable[pick].baseLevel < gPersonaTable[i].baseLevel) {
                                pick = i;
                            }
                        }
                    }
                }
            }
        }
    }
    if (!top) {
        K_Assert("fclCombineMisc.c", 0x47c);
    }
    if (pick == 0) {
        if (gPersonaTable[top].baseLevel < level) {
            pick = top;
        }
    }
    return pick;
}
#pragma opt_loop_invariants reset
#pragma pop

/* Replace the ingredients in hero stock with the fusion result, merging slot and result flags. Equip it only if
 * the equipped Persona was consumed. Return 1 on success or 0 if adding fails, without undoing earlier removals. The caller must supply 1..8 inputs; there is no upper-bound check. */
// FUN_003D8080
u32 fclCombineCommitResult(FclCombineResult* result, DatPersonaWork** inputs, s32 count)
{
    u32 ids[8];
    u32 target;
    s32 containsTarget;
    s32 i;
    s32 j;
    DatPersonaWork* owned;
    u32 flags;

    target = datPersonaGetEquippedHeroPersonaId();
    containsTarget = 0;
    if (result == 0 || inputs == 0 || count == 0) {
        K_Assert("fclCombineMisc.c", 0x48d);
    }
    for (i = 0; i < count; i++) {
        ids[i] = inputs[i]->id;
    }
    for (j = 0; j < count; j++) {
        if (target != ids[j]) {
            if (datPersonaRemoveHeroPersonaById(ids[j]) == 0) {
                K_Assert("fclCombineMisc.c", 0x494);
            }
        } else {
            containsTarget = 1;
        }
    }
    if ((owned = datPersonaAddHeroPersona(result->persona.id)) == 0) {
        return 0;
    }
    flags = owned->flags | result->persona.flags;
    memcpy(owned, &result->persona, sizeof(DatPersonaWork));
    owned->flags = flags;
    if (containsTarget) {
        datPersonaEquipHeroPersonaById(result->persona.id);
        datPersonaRemoveHeroPersonaById(target);
    } else {
        datPersonaEquipHeroPersonaById(target);
    }
    return 1;
}

/* 003DDE4C/003DDE50 pass the choice array and result index; the predicate only reads the result. */
// FUN_003D8230
u32 fclCombineIsResultOwned(FclCombineResult *result, DatPersonaWork **choices, s32 resultIndex)
{
    return datPersonaGetHeroPersonaById(result->persona.id) != NULL;
}

/* Mask of the stock slots that give a valid Normal fusion with a slot. */
// FUN_003D8260
u32 fclCombineGetNormalPartnerMask(FclCombineSlot* slots, s32 index)
{
    FclCombineSlot* target;
    FclCombineSlot* slot;
    FclCombineEntry* persona;
    s32 i;
    u32 mask;
    s32 ok;
    DatPersonaWork scratch;
    u16 id;

    mask = 0;
    if (slots == 0 || index < 0 || index >= 0xc) {
        K_Assert("fclCombineMisc.c", 0x4ca);
    }
    i = 0;
    target = &slots[index];
    for (; i < 0xc; i++) {
        slot = &slots[i];
        persona = slot->persona;
        if (persona != 0 && (id = persona->id) != 0 && i != index
            && ((ok = fclCombineFuseNormal(&scratch, id, target->persona->id)) != 0)) {
            mask |= fclCombineSlotBit(i);
        }
    }
    return mask;
}

/* Mask of the stock slots that give a valid Triangle fusion with two chosen slots. */
// FUN_003D8370
u32 fclCombineGetTrianglePartnerMask(FclCombineSlot* slots, s32 indexB, s32 indexC)
{
    FclCombineSlot* slotC;
    FclCombineSlot* slotB;
    FclCombineSlot* slot;
    FclCombineEntry* persona;
    s32 i;
    u32 mask;
    s32 ok;
    DatPersonaWork scratch;

    mask = 0;
    if (slots == 0 || indexB < 0 || indexB >= 0xc || indexC < 0 || indexC >= 0xc) {
        K_Assert("fclCombineMisc.c", 0x4dc);
    }
    i = 0;
    slotC = &slots[indexC];
    slotB = &slots[indexB];
    for (; i < 0xc; i++) {
        slot = &slots[i];
        persona = slot->persona;
        if (persona != 0 && persona->id != 0 && i != indexB && i != indexC
            && ((ok = fclCombineFuseTriangle(&scratch, persona, slotB->persona, slotC->persona)) != 0)) {
            mask |= fclCombineSlotBit(i);
        }
    }
    return mask;
}
/* measured: 003D84C0 nd 18 -> 0; keep the recipe index and rule index in their distinct saved registers. */
#pragma push
#pragma opt_lifetimes on
/* True when at least one recipe of a spread's set has an unlocked result. */
// FUN_003D84C0
u32 fclCombineHasUnlockedRecipe(FclCombineSlot *slots, s32 spread)
{
    s32 i;
    s32 count;
    FclCombineRecipe *recipe;
    u16 ids[12];

    /* As in 003D8630, collect the available ingredients. This variant
       only checks result flags; retail leaves the collection loop at
       003D84E0-003D8504 but deletes its unused loads and stores. */
    for (i = 0; i < 12; i++) {
        DatPersonaWork *persona = slots[i].persona;
        if (persona != NULL) {
            ids[i] = persona->id;
        }
    }
    recipe = sFclRecipeSets[spread].recipes;
    count = sFclRecipeSets[spread].count;
    for (i = 0; i < count; i++) {
        if (fclCombineResultAllowed(recipe->resultId) != 0) {
            return 1;
        }
        recipe++;
    }
    return 0;
}
#pragma opt_lifetimes reset
#pragma pop


/* measured: 003D8630 nd 21 -> 0; preserve the threshold and recipe index lifetimes. */
#pragma push
#pragma opt_lifetimes on
/* True when the stock can already complete a special recipe of the spread. */
// FUN_003D8630
u32 fclCombineHasCompleteRecipe(FclCombineSlot *slots, s32 spread)
{
    s16 matchingMaterials;
    u16 materialIds[12];
    s32 i;
    s32 count;
    s32 needed;
    FclCombineRecipe *recipe;

    /* Retail skips the store when a slot is empty (003D867C). */
    for (i = 0; i < 12; i++) {
        FclCombineSlot *slot = &slots[i];
        DatPersonaWork *persona = slot->persona;
        if (persona != NULL) {
            materialIds[i] = persona->id;
        }
    }
    recipe = sFclRecipeSets[spread].recipes;
    count = sFclRecipeSets[spread].count;
    i = 0;
    needed = (s16)(spread + 2);
    while (i < count) {
        u32 matched;
        matchingMaterials = 0;
        matched = fclCombineMatchMaterials(recipe, (s16)(spread + 2), materialIds, 12, &matchingMaterials);
        matched = matchingMaterials >= needed ? matched : 0;
        if (matched != 0 && fclCombineResultAllowed(recipe->resultId) != 0) {
            return 1;
        }
        recipe++;
        i++;
    }
    return 0;
}
#pragma opt_lifetimes reset
#pragma pop

// FUN_003D8830
s32 fclCombineGetRecipeCount(s32 spread)
{
    return sFclRecipeSets[spread].count;
}

/* Plays the enter (mode 0) or exit (mode 1) motion of one group (0-28) of the picker screen's panels; groups 22-28
 * depend on how many ingredients are picked. */
// FUN_003D8850
void fclCombineListPlayPanelGroup(FclList *work,u32 group,u32 phase)
{
  int index;
  FclTaskLink *link;
  FclPanelNode *result;

  index = 0;
  link = (FclTaskLink *)work->list->list.head;
  switch (group) {
  case 0:
    if (phase == FCL_PANEL_ENTER) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,0,FCL_PANEL_ENTER,
          index - (index >> 2));
        link = link->next;
        index += 1;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,0,FCL_PANEL_EXIT,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case 1:
    if (phase == FCL_PANEL_ENTER) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,1,FCL_PANEL_ENTER,
          index - (index >> 2));
        link = link->next;
        index += 1;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,1,FCL_PANEL_EXIT,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case FCL_PICKER_GROUP_ROW_GLOW:
    if (phase == FCL_PANEL_ENTER) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_GLOW,FCL_PANEL_ENTER,index * 3);
        link = link->next;
        index += 1;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_GLOW,FCL_PANEL_EXIT,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case FCL_PICKER_GROUP_RESULT:
    if (phase == FCL_PANEL_ENTER) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_RESULT,FCL_PANEL_ENTER,0);
        link = link->next;
        index += 1;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_RESULT,FCL_PANEL_EXIT,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case FCL_PICKER_PANEL_INGREDIENT_FRAME:
    if (phase == FCL_PANEL_ENTER) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_INGREDIENT_FRAME,FCL_PANEL_ENTER,0);
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_INGREDIENT_FRAME,FCL_PANEL_EXIT,0);
    }
    break;
  case FCL_PICKER_PANEL_ROW_COUNT:
    if (phase == FCL_PANEL_ENTER) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ROW_COUNT,FCL_PANEL_ENTER,0);
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ROW_COUNT,FCL_PANEL_EXIT,0);
    }
    break;
  case FCL_PICKER_PANEL_RESULT_FRAME:
    if (phase == FCL_PANEL_ENTER) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RESULT_FRAME,FCL_PANEL_ENTER,0);
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RESULT_FRAME,FCL_PANEL_EXIT,0);
    }
    break;
  case FCL_PICKER_GROUP_RECIPE_RESULT:
    if (phase == FCL_PANEL_ENTER) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_RECIPE_RESULT,FCL_PANEL_ENTER,
          index - (index >> 2));
        link = link->next;
        index += 1;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_RECIPE_RESULT,FCL_PANEL_EXIT,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case FCL_PICKER_GROUP_RECIPE_INGREDIENTS:
    if (phase == FCL_PANEL_ENTER) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_RECIPE_INGREDIENTS,FCL_PANEL_ENTER,0);
        link = link->next;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_ROW_RECIPE_INGREDIENTS,FCL_PANEL_EXIT,0);
        link = link->next;
      }
    }
    break;
  case FCL_PICKER_PANEL_RECIPE_RESULT_FRAME:
    if (phase == FCL_PANEL_ENTER) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_RESULT_FRAME,FCL_PANEL_ENTER,0);
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_RESULT_FRAME,FCL_PANEL_EXIT,0);
    }
    break;
  case FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME:
    if (phase == FCL_PANEL_ENTER) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME,FCL_PANEL_ENTER,0);
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME,FCL_PANEL_EXIT,0);
    }
    break;
  case FCL_PICKER_GROUP_ROW_FRAME:
    if (phase == FCL_PANEL_ENTER) {
      while (link != 0) {
        fclCombineListStartPanel(link->payload->data.node_data->panels,FCL_PICKER_PANEL_ROW_FRAME,FCL_PANEL_ENTER,0);
        link = link->next;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(((FclTaskLink *)work->list->list.cursor)->payload->data.node_data->panels,FCL_PICKER_PANEL_ROW_FRAME,FCL_PANEL_EXIT,0);
    }
    break;
  case FCL_PICKER_PANEL_HERO_LEVEL:
    if (phase == FCL_PANEL_ENTER) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_HERO_LEVEL,FCL_PANEL_ENTER,0);
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_HERO_LEVEL,FCL_PANEL_EXIT,0);
    }
    break;
  case FCL_PICKER_PANEL_CAPACITY:
    if (work->ingredientCount == 3) {
      if (phase == FCL_PANEL_ENTER) {
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_CAPACITY,FCL_PANEL_ENTER,0);
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_CAPACITY_ZOOM,FCL_PANEL_EXIT,0);
      } else if (phase == FCL_PANEL_EXIT) {
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_CAPACITY,FCL_PANEL_EXIT,0);
      }
    }
    break;
  case 14:
    break;
  case FCL_PICKER_PANEL_SPREAD:
    if (phase == FCL_PANEL_ENTER) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SPREAD,FCL_PANEL_ENTER,0);
    } else if (phase == FCL_PANEL_EXIT) {
      fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SPREAD,FCL_PANEL_EXIT,0);
    }
    break;
  case 16:
  case 17:
  case 18:
  case 19:
  case 20:
  case 21:
    break;
  case FCL_PICKER_GROUP_CURRENT_PICK:
    if (phase == FCL_PANEL_ENTER) {
      if (work->spread >= FCL_SPREAD_CROSS) {
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_PICK,FCL_PANEL_ENTER,0);
      } else {
        switch (work->pickedCount) {
        case 0:
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_PRE_PICK,FCL_PANEL_ENTER,0);
          break;
        case 1:
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ONE_PICKED,FCL_PANEL_ENTER,0);
          break;
        case 2:
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_TWO_PICKED,FCL_PANEL_ENTER,0);
          break;
        default:
          break;
        }
      }
    } else if (phase == FCL_PANEL_EXIT) {
      if (work->spread >= FCL_SPREAD_CROSS) {
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_PICK,FCL_PANEL_EXIT,0);
      } else {
        switch (work->pickedCount) {
        case 0:
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_PRE_PICK,FCL_PANEL_EXIT,0);
          break;
        case 1:
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ONE_PICKED,FCL_PANEL_EXIT,0);
          break;
        case 2:
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_TWO_PICKED,FCL_PANEL_EXIT,0);
          break;
        default:
          break;
        }
      }
    }
    break;
  case FCL_PICKER_GROUP_PREVIOUS_PICK:
    if (phase == FCL_PANEL_ENTER) {
      switch (work->pickedCount) {
      case 0:
        break;
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_PRE_PICK,FCL_PANEL_ENTER,0);
        break;
      case 2:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ONE_PICKED,FCL_PANEL_ENTER,0);
        break;
      case 3:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_TWO_PICKED,FCL_PANEL_ENTER,0);
        break;
      default:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_PICK,FCL_PANEL_ENTER,0);
        break;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      switch (work->pickedCount) {
      case 0:
        break;
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_PRE_PICK,FCL_PANEL_EXIT,0);
        break;
      case 2:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ONE_PICKED,FCL_PANEL_EXIT,0);
        break;
      case 3:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_TWO_PICKED,FCL_PANEL_EXIT,0);
        break;
      default:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_PICK,FCL_PANEL_EXIT,0);
        break;
      }
    }
    break;
  case FCL_PICKER_GROUP_NEXT_PICK:
    if (phase == FCL_PANEL_ENTER) {
      switch (work->pickedCount) {
      case 0:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ONE_PICKED,FCL_PANEL_ENTER,0);
        break;
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_TWO_PICKED,FCL_PANEL_ENTER,0);
        break;
      case 2:
        break;
      default:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_PICK,FCL_PANEL_ENTER,0);
        break;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      switch (work->pickedCount) {
      case 0:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_ONE_PICKED,FCL_PANEL_EXIT,0);
        break;
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_TWO_PICKED,FCL_PANEL_EXIT,0);
        break;
      case 2:
        break;
      default:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_RECIPE_PICK,FCL_PANEL_EXIT,0);
        break;
      }
    }
    break;
  case FCL_PICKER_GROUP_ADD_PICKED_CARD:
    if (phase == FCL_PANEL_ENTER) {
      switch (work->pickedCount) {
      case 1:
        result = fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_ENTER,0);
        if (work->picked[0] != 0) {
          memcpy(result->value_storage,work->picked[0],0x34);
        }
        break;
      case 2:
        result = fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_ENTER,0);
        if (work->picked[1] != 0) {
          memcpy(result->value_storage,work->picked[1],0x34);
        }
        break;
      default:
        break;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      switch (work->pickedCount) {
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_EXIT,0);
        break;
      case 2:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_EXIT,0);
        break;
      default:
        break;
      }
    }
    break;
  case FCL_PICKER_GROUP_NEXT_CARD:
    if (phase == FCL_PANEL_ENTER) {
      switch (work->pickedCount) {
      case 0:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_ENTER,0);
        break;
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_ENTER,0);
        break;
      default:
        break;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      switch (work->pickedCount) {
      case 0:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_EXIT,0);
        break;
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_EXIT,0);
        break;
      default:
        break;
      }
    }
    break;
  case FCL_PICKER_GROUP_CARD_COUNT_MINUS_ONE:
    if (phase == FCL_PANEL_ENTER) {
      switch (work->pickedCount) {
      case 2:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_ENTER,0);
        break;
      case 3:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_ENTER,0);
        break;
      default:
        break;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      switch (work->pickedCount) {
      case 2:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_EXIT,0);
        break;
      case 3:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_EXIT,0);
        break;
      default:
        break;
      }
    }
    break;
  case FCL_PICKER_GROUP_ALL_PICKED_CARDS:
    if (phase == FCL_PANEL_ENTER) {
      switch (work->pickedCount) {
      case 1:
        result = fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_ENTER,0);
        if (work->picked[0] != 0) {
          memcpy(result->value_storage,work->picked[0],0x34);
        }
        break;
      case 2:
      case 3:
        if (work->picked[0] != 0) {
          result = fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_ENTER,0);
          memcpy(result->value_storage,work->picked[0],0x34);
        }
        if (work->picked[1] != 0) {
          result = fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_ENTER,5);
          memcpy(result->value_storage,work->picked[1],0x34);
        }
        break;
      default:
        break;
      }
    } else if (phase == FCL_PANEL_EXIT) {
      switch (work->pickedCount) {
      case 1:
        fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_EXIT,0);
        break;
      case 2:
      case 3:
        if (work->picked[0] != 0) {
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_FIRST_CARD,FCL_PANEL_EXIT,0);
        }
        if (work->picked[1] != 0) {
          fclCombineListStartPanel(work->panels,FCL_PICKER_PANEL_SECOND_CARD,FCL_PANEL_EXIT,0);
        }
        break;
      default:
        break;
      }
    }
    break;
  default:
    break;
  }
}

/* Plays the enter/exit motion of one panel (0-7) of a row menu (Igor's TALK topics, Elizabeth's request menus). */
// FUN_003D9820
void fclRowMenuPlayPanel(FclRowMenu *menu,u32 panel,u32 phase)
{
  int index;
  FclPanelNode *result;
  NmContext *context;
  NmNode *node;
  NmNode *node1;
  NmNode *node2;
  NmNode *node3;

  index = 0;
  context = menu->task;
  node = context->list.head;
  switch (panel) {
  case 0:
    if (phase == 0) {
      node1 = nmContextManager(context)->topNode;
      while (node1 != 0) {
        result = fclRowMenuStartPanel(((FclShopGatedNode *)((FclShopListMeta *)node1->obj)->data)->result,0,0,
          index - (index >> 2));
        result->startY =
          (s16)(index * -nmContextManager(menu->task)->itemSpacing);
        node1 = node1->next;
        index += 1;
      }
    } else if (phase == 1) {
      node2 = nmContextManager(context)->topNode;
      while (node2 != 0) {
        result = fclRowMenuStartPanel(((FclShopGatedNode *)((FclShopListMeta *)node2->obj)->data)->result,0,1,0);
        result->endY =
          (s16)(index * -nmContextManager(menu->task)->itemSpacing);
        node2 = node2->next;
        index += 1;
      }
    } else if (phase == 3) {
      node3 = nmContextManager(context)->topNode;
      while (node3 != 0) {
        result = fclRowMenuStartPanel(((FclShopGatedNode *)((FclShopListMeta *)node3->obj)->data)->result,0,1,0);
        result->endY = (s16)(index * -nmContextManager(menu->task)->itemSpacing);
        if (node3 == menu->task->list.cursor) {
          result->endAlpha = 0xff;
        }
        node3 = node3->next;
        index += 1;
      }
    }
    break;
  default:
    break;
  case 1:
    if (phase == 0) {
      while (node != 0) {
        fclRowMenuStartPanel(((FclShopGatedNode *)((FclShopListMeta *)node->obj)->data)->result,1,0,0);
        node = node->next;
        index += 1;
      }
    } else if (phase == 1) {
      fclRowMenuStartPanel(((FclShopGatedNode *)((FclShopListMeta *)context->list.cursor->obj)->data)->result,1,1,0);
    } else if (phase == 3) {
      fclRowMenuStartPanel(((FclShopGatedNode *)((FclShopListMeta *)context->list.cursor->obj)->data)->result,1,1,0);
    }
    break;
  case FCL_ROW_PANEL_TOPIC_FRAME:
    if (phase == 0) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_TOPIC_FRAME,0,0);
    } else if (phase == 1) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_TOPIC_FRAME,1,0);
    }
    break;
  case FCL_ROW_PANEL_TOPIC_TITLE:
    if (phase == 0) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_TOPIC_TITLE,0,0);
    } else if (phase == 1) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_TOPIC_TITLE,1,0);
    }
    break;
  case FCL_ROW_PANEL_MENU_BACKDROP:
    if (phase == 0) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_MENU_BACKDROP,0,0);
    } else if (phase == 1) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_MENU_BACKDROP,1,0);
    }
    break;
  case FCL_ROW_PANEL_VELVET_ROOM_TITLE:
    if (phase == 0) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_VELVET_ROOM_TITLE,0,0);
    } else if (phase == 1) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_VELVET_ROOM_TITLE,1,0);
    }
    break;
  case FCL_ROW_PANEL_CALENDAR:
    if (phase == 0) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_CALENDAR,0,0);
    } else if (phase == 1) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_CALENDAR,1,0);
    }
    break;
  case FCL_ROW_PANEL_SCROLLBAR:
    if (phase == 0) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_SCROLLBAR,0,0);
    } else if (phase == 1) {
      fclRowMenuStartPanel(menu->result,FCL_ROW_PANEL_SCROLLBAR,1,0);
    }
    break;
  }
}

// FUN_003D9C90
s32 fclCombineListItemExit(s32 context, NmNode* node)
{
    FclCombineItemWork* work;

    work = ((NmItem*)node->obj)->work;
    fclPanelStreamDestroy(work->panels);
}

/* Populate the ingredient picker from 12 stock slots, retaining empty rows within the hero's capacity. Compute
 * Normal partner masks, allocate each row's panels and open the list in selection state 3. */
// FUN_003D9CC0
void fclCombineListBuildIngredientRows(FclList* work)
{
  FclCombineSlot* slots;
  NmContext* context;
  FclCombineSlot* slot;
  NmNode* node;
  FclCombineItemWork* item;
  s32 i;

  slots = work->slots;
  context = work->list;
  for (i = 0; i < 0xc; i++) {
    slot = &slots[i];
    node = 0;
    if (slot->persona != 0 && slot->persona->id != 0) {
      node = nmCmdListAddItem(context, context->list.count + 1, 0x8c, 0);
      item = (FclCombineItemWork *)((NmItem *)node->obj)->work;
      if (work->spread == FCL_SPREAD_NORMAL) {
        item->partnerMask = fclCombineGetNormalPartnerMask(slots, i);
      }
      item->persona = slot->persona;
    } else if (i < (s32)(datPersonaGetHeroStockCapacity() & 0xffff)) {
      node = nmCmdListAddItem(context, context->list.count + 1, 0x8c, 0);
      item = (FclCombineItemWork *)((NmItem *)node->obj)->work;
      item->partnerMask = 0;
      item->persona = 0;
    }
    if (node != 0) {
      item->panels = fclPanelStreamCreate(work);
    }
  }
  nmCmdListSetUpdateCallback(context, fclCombineListUpdateCallback);
  nmCmdListSetDrawCallback(context, fclCombineListDrawCallback);
  nmCmdListSetItemCallback(context, fclCombineListItemCallback);
  nmCmdListSetItemExitCallback(context, fclCombineListItemExit);
  nmCmdListSetPosition(context, 0, 0);
  nmCmdListRequestOpen(context);
  work->state = 3;
}

/* measured: retail keeps the scratch base separate from its persona field offset (nd 2 -> 0, same 540 bytes). */
#pragma push
#pragma opt_loop_invariants on
/* Fills the recipe picker (CROSS/PENTAGON/HEXAGON) with one row per unlocked special recipe, each row holding the
 * recipe's match against the stock; when a match is incomplete the row also gets the fusion computed from the matched
 * personas (empty in practice, the draw shows '?' tiles). */
// FUN_003D9EA0
void fclCombineListBuildRecipeRows(FclList* work)
{
  NmContext* context;
  s32 count;
  NmNode* node;
  FclCombineEntry* personaIds[8];
  s32 i;
  s32 slotIndex;
  u32 spread;
  FclCombineSlot* slots;
  FclCombineMatch scratch;
  s32 j;
  FclCombineItemWork* item;

  slots = work->slots;
  context = work->list;
  spread = work->spread;
  /* Retail retains this 12-iteration empty loop before the recipe scan. */
  for (slotIndex = 0; slotIndex < 0xc; slotIndex++) {
  }
  for (j = 0; j <= fclCombineGetRecipeCount(spread); j++) {
    if (fclCombineMatchRecipeByIndex(&scratch, spread, j, slots) != 0) {
      node = nmCmdListAddItem(context, context->list.count + 1, 0x8c, 0);
      item = (FclCombineItemWork *)((NmItem *)node->obj)->work;
      item->partnerMask = 0;
      memcpy(&item->match, &scratch, 0x28);
      count = 0;
      if ((scratch.flags & FCL_MATCH_INCOMPLETE) != 0) {
        memset(personaIds, 0, sizeof(personaIds[0]));
        for (i = 0; i < 8; i++) {
          if (scratch.personas[i] != 0) {
            personaIds[count] = scratch.personas[i];
            count++;
          }
        }
        fclCombineFuse(&item->recipeResultPersona, spread, personaIds);
        item->persona = &item->recipeResultPersona;
      }
      item->panels = fclPanelStreamCreate(work);
    }
  }
  nmCmdListSetUpdateCallback(context, fclCombineListUpdateCallback);
  nmCmdListSetDrawCallback(context, fclCombineListRecipeDrawCallback);
  nmCmdListSetItemCallback(context, fclCombineListRecipeItemCallback);
  nmCmdListSetItemExitCallback(context, fclCombineListItemExit);
  nmCmdListSetPosition(context, 0, 0);
  nmCmdListRequestOpen(context);
  work->state = 3;
}
#pragma pop
