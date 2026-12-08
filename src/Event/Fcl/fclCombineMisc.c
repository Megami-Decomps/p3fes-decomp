





u32 datGetScenarioMode(void);
#include "rw/rprandom.h"
#include "pcId.h"
#include "GameIds/personaIds.h"

void FUN_003c45f0(NmContext* ctx);



static const FclCombineRule sFclCombineRules[67] = // 006a5410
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
    { 0x12e2, PERSONA_MESSIAH, 2 },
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
    { 0x1005, PERSONA_MESSIAH, 2 },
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
static const s16 sFclCombineMoonAccidentScale[30] = // 006a53d0
{
    200, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 200, 200, 200, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 200, 200,
};
#include "Main/Battle/Data/datCalc.h"
typedef struct FclAccidentRule {
    s16 id;
    s16 rate;
} FclAccidentRule;
static FclAccidentRule sFclAccidentRules[1] = {{0, 1000}};
extern void (*PTR_LAB_007bb7a0[])();
extern void (*PTR_LAB_007bb820[])();
extern u8 datGetLevel(s16 pcId);
extern s8 datGetSocialLinkLevel(s16 socialLink);
extern u32 datSocialLinkLevelIsNotZero(s16 socialLink);
/* FUSION_PROTOS */
extern s32 FUN_00176ac0(DatPersonaWork* persona, DatPersonaWork* const* personas, s32 personaCount);
extern void datPersonaInit(DatPersonaWork *persona, u16 personaId);
extern s32 FUN_00176c80(DatPersonaWork* persona, DatPersonaWork* source);
extern u32 datPersonaCountValidSkills(DatPersonaWork* persona);
extern s32 datPersonaFindSkillIdx(DatPersonaWork* persona, u16 skillId);
extern u8 datPersonaSetSkill(DatPersonaWork* persona, u16 skillId);
















extern DatPersonaWork* datPersonaAddHeroPersona(u16 personaId);
extern s32 datPersonaRemoveHeroPersonaById(u16 personaId);
extern void datPersonaEquipHeroPersonaById(u16 personaId);

u16 datPersonaGetEquippedHeroPersonaId(void);

















u8* FUN_003c3f80(s32 socialLink);
s32 FUN_0017d800(void);
u32 RpRandom();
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
static const s32 sFclCombinePersonaIds[38] = // 006a5630
{
    PERSONA_CYBELE, PERSONA_SKADI, PERSONA_HARITI, PERSONA_KALI, PERSONA_GANGA, PERSONA_TARAKA, PERSONA_LAMIA, PERSONA_ODIN,
    PERSONA_KING_FROST, PERSONA_OKUNINUSHI, PERSONA_KINGU, PERSONA_RAJA_NAGA, PERSONA_FORNEUS, PERSONA_KOHRYU, PERSONA_MITHRA, PERSONA_DAISOUJOU,
    PERSONA_ANANTA, PERSONA_OMOIKANE, PERSONA_PRINCIPALITY, PERSONA_RAPHAEL, PERSONA_TITANIA, PERSONA_OBERON, PERSONA_NARCISSUS, PERSONA_QUEEN_MAB,
    PERSONA_LEANAN_SIDHE, PERSONA_PIXIE, PERSONA_URIEL, PERSONA_SURT, PERSONA_THRONE, PERSONA_ARES, PERSONA_TITAN, PERSONA_CHIMERA,
    PERSONA_ARA_MITAMA, PERSONA_VALKYRIE, PERSONA_MELCHIZEDEK, PERSONA_DOMINION, PERSONA_SIEGFRIED, PERSONA_VIRTUE,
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

/* measured: 003D5510 hoists the persona table out of the slot loop (opt_loop_invariants on); FUN_003d5510 2 -> 0 edits with opt_propagation off
 * and the slot number kept in its own u32 local (below): without the pragma the copy is propagated into the accessor call and the narrowing
 * lands after the persona id load (2); a signed slot number is 17. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
// FUN_003D5510
u32 FUN_003d5510(FclCombineMatch *match, FclCombineRecipe *recipe, s32 required, FclCombineSlot *slots)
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
                match->flags |= 1;
            }
        }
    }
    if (count >= required) {
        return 1;
    }
    match->flags |= 1;
    return 1;
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_003D5730


s32 FUN_003d5730(FclCombineMatch* match, s32 spread, s32 index, FclCombineSlot* slots)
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
    if (FUN_003d5bb0(recipe->resultId) == 0) {
        return 0;
    }
    if (recipe->resultId == 0) {
        return 0;
    }
    memset(match, 0, 0x28);
    match->recipe = recipe;
    result = FUN_003d5510(match, recipe, spread + 2, slots);
    return result;
}

// FUN_003d5850
const char* fclCombineMisc003d5850(s32 spreadCount)
{
    const char* names[5] = { NULL, NULL, "Cross Spread", "Pentagon Spread", "Hexagon Spread" };

    return names[spreadCount];
}

// FUN_003d58a0
u8* fclCombineMisc003d58a0(s32 socialLink)
{
    return FUN_003c3f80(socialLink);
}

// FUN_003D58C0
int FUN_003d58c0(int socialLink, int level)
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

// FUN_003D5A40
u32 FUN_003d5a40(FclCombineRecipe *recipe, s16 requiredMaterials, u16 *materials, s32 materialCount, s16 *matchedCount)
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
            candidate = table[materials[j]].arcana;
          } else {
            candidate = materials[j];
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


// FUN_003D5BB0
u32 FUN_003d5bb0(u32 personaId)
{
    u32 i;
    u32 result;
    u32 id;
    const FclCombineRule* rule;
    s16 bits;

    result = 1;
    i = 0;
    id = personaId & 0xffff;
    while (i < 0x43) {
        rule = &sFclCombineRules[i];
        if (id == rule->id) {
            bits = rule->bits;
            if ((bits & 1) != 0) {
                if (datGetFlag(rule->flagId) == 0) {
                    return 0;
                }
            } else if ((bits & 2) != 0) {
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

/* The persona id parameters of this and fclCombineInParty are int: FUN_003d7ac0/FUN_003d7da0 pass their u16 counter, and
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
    while (i < 0x43) {
        rule = &sFclCombineRules[i];
        if (personaId == rule->id) {
            bits = rule->bits;
            if ((bits & 1) != 0) {
                if (datGetFlag(rule->flagId) == 0) {
                    return 0;
                }
            } else if ((bits & 2) != 0) {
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
char* fclCombineMisc003d5c90(void)
{
    if (FUN_0017d800() != 0) {
        return sFclSkillRankMapAnswer;
    }
    return sFclSkillRankMapJourney;
}

// FUN_003D5CD0
s32 FUN_003d5cd0(FclCombineSlot* slots)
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

// FUN_003D5DC0
s32 FUN_003d5dc0(u32 personaId)
{
    static const s16 rankGlyphs[] = { 'N', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 0 };
    s32 level = 0;
    s32 index = (u16)personaId;

    if (datSocialLinkLevelIsNotZero(datFindSocialLinkByArcana(gPersonaTable[index].arcana)) != 0) {
        level = datGetSocialLinkLevel(datFindSocialLinkByArcana(gPersonaTable[index].arcana));
    }
    return rankGlyphs[level];
}

typedef struct FclCombineArcanaPairs {
    u8 result[22][22];
} FclCombineArcanaPairs;
extern const FclCombineArcanaPairs DAT_006a56b9; /* Normal fusion arcana outcomes. */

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

extern const FclCombineArcanaPairs DAT_006a58e9; /* Three-way fusion, first stage. */
extern const FclCombineArcanaPairs DAT_006a5ad9; /* Three-way fusion, second stage. */

/* measured: 003D5E60 nd 27 -> 0; the persona table pointer is hoisted out of the sort loop. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003D5E60
u8 FUN_003d5e60(DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third)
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
    stage = fclCombinePairArcana(&DAT_006a58e9, midArcana, lowArcana);
    if (stage == 0) {
        return 0;
    }
    return fclCombinePairArcana(&DAT_006a5ad9, topArcana, stage);
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_003D6200
u8 FUN_003d6200(DatPersonaWork *persona, s32 spread, u16 *materials, s32 materialCount)
{
    s32 recipeIndex;
    FclCombineRecipe *recipe;
    s32 recipeCount;
    s32 required;
    s16 matched;

    if (persona == NULL || materials == NULL || spread >= 5) {
        K_Assert("fclCombineMisc.c", 0x14f);
    }
    recipe = sFclRecipeSets[spread].recipes;
    recipeCount = sFclRecipeSets[spread].count;
    recipeIndex = 0;
    required = (s16)(spread + 2);
    for (; recipeIndex < recipeCount; recipeIndex++) {
        u32 mask;
        matched = 0;
        mask = FUN_003d5a40(recipe, (s16)(spread + 2), materials, materialCount, &matched);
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

// FUN_003D64A0
u32 FUN_003d64a0(DatPersonaWork *result, u16 firstId, u16 secondId)
{
    u16 recipeIds[2];
    u16 partyIds[12];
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
    if (FUN_003d6200(result, 0, recipeIds, 2) != 0) {
        return 2;
    }
    secondArcana = gPersonaTable[secondId].arcana;
    firstArcana = gPersonaTable[firstId].arcana;
    resultArcana = fclCombinePairArcana(&DAT_006a56b9, firstArcana, secondArcana);
    if (resultArcana == 0) {
        memset(result, 0, sizeof(*result));
        return 0;
    }
    memset(partyIds, 0, sizeof(partyIds));
    partyIds[0] = firstId;
    partyIds[1] = secondId;
    level = (gPersonaTable[firstId].baseLevel + gPersonaTable[secondId].baseLevel) / 2 + 1;
    if (resultArcana == gPersonaTable[firstId].arcana &&
        resultArcana == gPersonaTable[secondId].arcana) {
        resultId = FUN_003d7da0(resultArcana, level, partyIds);
        if (resultId == 0) {
            return 0;
        }
    } else {
        resultId = FUN_003d7ac0(resultArcana, level, partyIds);
        if (resultId == 0) {
            return 0;
        }
    }
    datPersonaInit(result, resultId);
    return 1;
}

// FUN_003D6740
u32 FUN_003d6740(DatPersonaWork *persona, DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third)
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
    if ((u8)FUN_003d6200(persona, 1, ids, 3) != 0) {
        return 2;
    }
    arcana = FUN_003d5e60(first, second, third);
    if (arcana == 0) {
        memset(persona, 0, sizeof(*persona));
        return 0;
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
    result = FUN_003d7ac0(arcana, level, inputs);
    if (result == 0) {
        return 0;
    }
    datPersonaInit(persona, result);
    return 1;
}

// FUN_003D6910


u8 FUN_003d6910(DatPersonaWork* persona, s32 kind, FclCombineEntry** inputs)
{
    u16 ids[8];
    s32 counts[5] = { 2, 3, 4, 5, 6 };
    s32 count;
    s32 i;
    s32 result;

    if (!(inputs != 0 && kind < 5)) {
        K_Assert("fclCombineMisc.c", 0x1c2);
    }
    memset(persona, 0, sizeof(DatPersonaWork));
    count = counts[kind];
    switch (kind) {
    case 0:
        result = FUN_003d64a0(persona, inputs[0]->id, inputs[1]->id) & 0xFF;
        if (result == 0) {
            return 0;
        }
        break;
    case 1:
        result = FUN_003d6740(persona, inputs[0], inputs[1], inputs[2]) & 0xFF;
        if (result == 0) {
            return 0;
        }
        break;
    default:
        for (i = 0; i < count; i++) {
            if (inputs[i] != 0) {
                ids[i] = inputs[i]->id;
            }
        }
        result = FUN_003d6200(persona, kind, ids, count);
        if (result == 0) {
            return 0;
        }
        result = 2;
        break;
    }
    FUN_00176ac0(persona, inputs, count);
    return result;
}
// FUN_003D6AE0
u8 FUN_003d6ae0(FclCombineResult* result, s32 kind, FclCombineEntry** inputs)
{
    s32 counts[5] = { 2, 3, 4, 5, 6 };
    DatPersonaWork before;
    u8 kindResult;
    s32 level;
    s32 i;

    memset(result, 0, sizeof(FclCombineResult));
    memset(&before, 0, sizeof(DatPersonaWork));
    kindResult = FUN_003d6910(&result->persona, kind, inputs);
    if (kindResult == 2) {
        result->flags |= 4;
    }
    memcpy(&before, &result->persona, sizeof(DatPersonaWork));
    /* The fusion entry is the common persona header. */
    fclCombineMisc003d7a30(&result->persona, inputs, counts[kind]);
    level = result->persona.level;
    if (datGetLevel(PC_HERO) < level) {
        result->flags |= 2;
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

// FUN_003D6C90
u32 FUN_003d6c90(s32 spread)
{
    if (datGetFlag(0xbdd) != 0) {
        switch (spread) {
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
            /* The disabled spread still advances the RNG. */
            s32 outcome = fclCombineRollBounded(0);
            if (outcome < 0) {
                return 1;
            }
            break;
        }
        }
    } else {
        switch (spread) {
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

// FUN_003D6E60
s32 FUN_003d6e60(FclCombineResult* result, FclCombineResult* source)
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
// FUN_003D6F80
u32 FUN_003d6f80(FclCombineResult *output, FclCombineResult *base, void *party)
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
            personaId = FUN_003d7ac0(arcana, target, party);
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
    FUN_003d6e60(output, base);
    FUN_00176c80(&output->persona, &base->persona);
    return 1;
}

// FUN_003d7180
u32 fclCombineMisc003d7180(s32 accidentMode)
{
    return (s32)(((RpRandom() % 0xffff) * 1000) / 0xffff) < 500;
}

// FUN_003D71D0
u32 FUN_003d71d0(FclCombineResult* result, FclCombineResult* base, u16* partyIds)
{
    u8 level;
    u16 personaId;

    if (base == 0 || result == 0) {
        K_Assert("fclCombineMisc.c", 0x2e5);
    }
    memset(result, 0, sizeof(FclCombineResult));
    level = datGetLevel(PC_HERO);
    personaId = FUN_003d7da0(1, level + 3, partyIds);
    if (personaId == 0) {
        return 0;
    }
    if (datPersonaGetHeroPersonaById(personaId) != 0 || base->persona.id == personaId) {
        return 0;
    }
    datPersonaInit(&result->persona, personaId);
    FUN_003d6e60(result, base);
    FUN_00176c80(&result->persona, &base->persona);
    return 1;
}

/* measured: 003D72F0 nd 22 -> 0; keep the accident rule table address before its lookup loop. */
static inline s32 fclCombineFindAccidentRate(const DatPersonaWork *persona)
{
    u32 i;
    for (i = 0; i < sizeof(sFclAccidentRules) / sizeof(sFclAccidentRules[0]); i++) {
        if (persona->id == sFclAccidentRules[i].id) {
            return sFclAccidentRules[i].rate;
        }
    }
    return -1;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_003D72F0
u32 FUN_003d72f0(DatPersonaWork *persona)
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
    multiplier = sFclCombineMoonAccidentScale[clndGetCurrentMoonPhase()];
    baseRate = gPersonaTable[persona->id].accidentRate;
    chance = baseRate * multiplier / 100;
    if ((RpRandom() % 65535U * 100) / 65535U < chance) {
        rate = fclCombineFindAccidentRate(persona);
        if (rate == -1) {
            rate = 0;
        }
        persona->flags |= 4;
        if ((RpRandom() % 65535U * 1000) / 65535U >= rate) {
            persona->flags |= 8;
        }
    }
    return 0;
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_003d74b0
s32 fclCombineMisc003d74b0(u32 personaId)
{
    DatPersonaTableEntry* table;

    table = gPersonaTable;
    return sFclCombinePersonaIds[table[personaId & 0xffff].unk_0d];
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
        column = 0x12;
    }
    base = sFclCombineSkillWeights[gPersonaTable[persona->id].unk_0a][column];
    if (datGetScenarioMode() != 0) {
        divisor = sFclSkillRankMapAnswer[skillId];
    } else {
        divisor = sFclSkillRankMapJourney[skillId];
    }
    if (divisor == 0) {
        return 0;
    }
    return base * 10 / divisor;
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
 * written through `node` (`node = FUN_003c4910(...); node->key = skill;`): the pick loops' cursor is then a later web of `node`, numbered after the web of `i`, which is retail's $s2/$s3 order (F.19). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_003D74F0
void FUN_003d74f0(DatPersonaWork *persona, DatPersonaWork **inputs, s32 count)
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
    candidates = FUN_003c44d0(0, NULL, NULL, NULL);
    for (i = 0; i < count; i++) {
        for (j = 0; j < 8; j++) {
            skill = inputs[i]->skills[j];
            if (skill != 0) {
                total++;
                if (datPersonaFindSkillIdx(persona, skill) == -1 &&
                    FUN_003c4bf0(candidates, &candidates->list, skill) == NULL) {
                    if (fclCombineSkillWeight(persona, skill) != 0) {
                        node = FUN_003c4910(candidates, 0, 0);
                        node->key = skill;
                    }
                }
            }
        }
    }
    if (total == 0 || candidates->list.count == 0) {
        FUN_003c45f0(candidates);
        return;
    }
    picks = fclCombineInheritCount(total);
    openSlots = 8 - datPersonaCountValidSkills(persona);
    if (openSlots == 0) {
        FUN_003c45f0(candidates);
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
                    comuDataRemoveAndReleaseNode(candidates, &candidates->list, node);
                    break;
                }
                j++;
            }
        } else {
            break;
        }
    }
    FUN_003c45f0(candidates);
    RwFree(weights);
}
#pragma pop
// FUN_003d7a30
s32 fclCombineMisc003d7a30(FclCombineEntry* persona, FclCombineEntry** record, s32 mode)
{
    DatPersonaTableEntry* table;

    table = gPersonaTable;
    FUN_0016dba0(datFindSocialLinkByArcana(table[persona->id].arcana));
    FUN_003d74f0(persona, record, mode);
    return 0;
}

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

static inline s32 fclCombineInParty(u16 *party, s32 personaId)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        if (personaId == party[i]) {
            return 1;
        }
    }
    return 0;
}

/* measured: opt_loop_invariants on, FUN_003d7ac0 64 -> 0 edit instructions. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003D7AC0
u16 FUN_003d7ac0(u8 arcana, u8 level, u16 *party)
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
                        if (fclCombineInParty(party, i) == 0) {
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

/* measured: opt_loop_invariants on, FUN_003d7da0 64 -> 0 edit instructions. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003D7DA0
u16 FUN_003d7da0(u8 arcana, u8 level, u16 *party)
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
                        if (fclCombineInParty(party, i) == 0) {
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

// FUN_003D8080


u32 FUN_003d8080(FclCombineResult* result, DatPersonaWork** inputs, s32 count)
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
u32 fclCombineMisc003d8230(FclCombineResult *result, DatPersonaWork **choices, s32 resultIndex)
{
    return datPersonaGetHeroPersonaById(result->persona.id) != NULL;
}

// FUN_003D8260
u32 FUN_003d8260(FclCombineSlot* slots, s32 index)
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
            && ((ok = FUN_003d64a0(&scratch, id, target->persona->id)) != 0)) {
            mask |= fclCombineSlotBit(i);
        }
    }
    return mask;
}

// FUN_003D8370
u32 FUN_003d8370(FclCombineSlot* slots, s32 indexB, s32 indexC)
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
            && ((ok = FUN_003d6740(&scratch, persona, slotB->persona, slotC->persona)) != 0)) {
            mask |= fclCombineSlotBit(i);
        }
    }
    return mask;
}
/* measured: 003D84C0 nd 18 -> 0; keep the recipe index and rule index in their distinct saved registers. */
#pragma push
#pragma opt_lifetimes on
// FUN_003D84C0
u32 FUN_003d84c0(FclCombineSlot *slots, s32 spread)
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
// FUN_003D8630
u32 FUN_003d8630(FclCombineSlot *slots, s32 spread)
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
        matched = FUN_003d5a40(recipe, (s16)(spread + 2), materialIds, 12, &matchingMaterials);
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
s32 fclCombineMisc003d8830(s32 spread)
{
    return sFclRecipeSets[spread].count;
}

// FUN_003D8850
void FUN_003d8850(FclList *work,u32 command,u32 mode)
{
  int index;
  FclTaskLink *link;
  FclAnimationNode *result;

  index = 0;
  link = (FclTaskLink *)work->list->list.head;
  switch (command) {
  case 0:
    if (mode == 0) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,0,0,
          index - (index >> 2));
        link = link->next;
        index += 1;
      }
    } else if (mode == 1) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,0,1,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case 1:
    if (mode == 0) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,1,0,
          index - (index >> 2));
        link = link->next;
        index += 1;
      }
    } else if (mode == 1) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,1,1,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case 2:
    if (mode == 0) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,2,0,index * 3);
        link = link->next;
        index += 1;
      }
    } else if (mode == 1) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,2,1,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case 3:
    if (mode == 0) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,3,0,0);
        link = link->next;
        index += 1;
      }
    } else if (mode == 1) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,3,1,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case 4:
    if (mode == 0) {
      FUN_003e0260(work->result,4,0,0);
    } else if (mode == 1) {
      FUN_003e0260(work->result,4,1,0);
    }
    break;
  case 5:
    if (mode == 0) {
      FUN_003e0260(work->result,5,0,0);
    } else if (mode == 1) {
      FUN_003e0260(work->result,5,1,0);
    }
    break;
  case 6:
    if (mode == 0) {
      FUN_003e0260(work->result,6,0,0);
    } else if (mode == 1) {
      FUN_003e0260(work->result,6,1,0);
    }
    break;
  case 7:
    if (mode == 0) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,7,0,
          index - (index >> 2));
        link = link->next;
        index += 1;
      }
    } else if (mode == 1) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,7,1,0);
        link = link->next;
        index += 1;
      }
    }
    break;
  case 8:
    if (mode == 0) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,8,0,0);
        link = link->next;
      }
    } else if (mode == 1) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,8,1,0);
        link = link->next;
      }
    }
    break;
  case 9:
    if (mode == 0) {
      FUN_003e0260(work->result,9,0,0);
    } else if (mode == 1) {
      FUN_003e0260(work->result,9,1,0);
    }
    break;
  case 10:
    if (mode == 0) {
      FUN_003e0260(work->result,10,0,0);
    } else if (mode == 1) {
      FUN_003e0260(work->result,10,1,0);
    }
    break;
  case 11:
    if (mode == 0) {
      while (link != 0) {
        FUN_003e0260(link->payload->data.node_data->callback_target,11,0,0);
        link = link->next;
      }
    } else if (mode == 1) {
      FUN_003e0260(((FclTaskLink *)work->list->list.cursor)->payload->data.node_data->callback_target,11,1,0);
    }
    break;
  case 12:
    if (mode == 0) {
      FUN_003e0260(work->result,12,0,0);
    } else if (mode == 1) {
      FUN_003e0260(work->result,12,1,0);
    }
    break;
  case 13:
    if (work->capacity == 3) {
      if (mode == 0) {
        FUN_003e0260(work->result,13,0,0);
        FUN_003e0260(work->result,14,1,0);
      } else if (mode == 1) {
        FUN_003e0260(work->result,13,1,0);
      }
    }
    break;
  case 14:
    break;
  case 15:
    if (mode == 0) {
      FUN_003e0260(work->result,15,0,0);
    } else if (mode == 1) {
      FUN_003e0260(work->result,15,1,0);
    }
    break;
  case 16:
  case 17:
  case 18:
  case 19:
  case 20:
  case 21:
    break;
  case 22:
    if (mode == 0) {
      if (work->mode >= 2) {
        FUN_003e0260(work->result,19,0,0);
      } else {
        switch (work->used) {
        case 0:
          FUN_003e0260(work->result,16,0,0);
          break;
        case 1:
          FUN_003e0260(work->result,17,0,0);
          break;
        case 2:
          FUN_003e0260(work->result,18,0,0);
          break;
        default:
          break;
        }
      }
    } else if (mode == 1) {
      if (work->mode >= 2) {
        FUN_003e0260(work->result,19,1,0);
      } else {
        switch (work->used) {
        case 0:
          FUN_003e0260(work->result,16,1,0);
          break;
        case 1:
          FUN_003e0260(work->result,17,1,0);
          break;
        case 2:
          FUN_003e0260(work->result,18,1,0);
          break;
        default:
          break;
        }
      }
    }
    break;
  case 23:
    if (mode == 0) {
      switch (work->used) {
      case 0:
        break;
      case 1:
        FUN_003e0260(work->result,16,0,0);
        break;
      case 2:
        FUN_003e0260(work->result,17,0,0);
        break;
      case 3:
        FUN_003e0260(work->result,18,0,0);
        break;
      default:
        FUN_003e0260(work->result,19,0,0);
        break;
      }
    } else if (mode == 1) {
      switch (work->used) {
      case 0:
        break;
      case 1:
        FUN_003e0260(work->result,16,1,0);
        break;
      case 2:
        FUN_003e0260(work->result,17,1,0);
        break;
      case 3:
        FUN_003e0260(work->result,18,1,0);
        break;
      default:
        FUN_003e0260(work->result,19,1,0);
        break;
      }
    }
    break;
  case 24:
    if (mode == 0) {
      switch (work->used) {
      case 0:
        FUN_003e0260(work->result,17,0,0);
        break;
      case 1:
        FUN_003e0260(work->result,18,0,0);
        break;
      case 2:
        break;
      default:
        FUN_003e0260(work->result,19,0,0);
        break;
      }
    } else if (mode == 1) {
      switch (work->used) {
      case 0:
        FUN_003e0260(work->result,17,1,0);
        break;
      case 1:
        FUN_003e0260(work->result,18,1,0);
        break;
      case 2:
        break;
      default:
        FUN_003e0260(work->result,19,1,0);
        break;
      }
    }
    break;
  case 25:
    if (mode == 0) {
      switch (work->used) {
      case 1:
        result = FUN_003e0260(work->result,20,0,0);
        if (work->values[0] != 0) {
          memcpy(result->value_storage,work->values[0],0x34);
        }
        break;
      case 2:
        result = FUN_003e0260(work->result,21,0,0);
        if (work->values[1] != 0) {
          memcpy(result->value_storage,work->values[1],0x34);
        }
        break;
      default:
        break;
      }
    } else if (mode == 1) {
      switch (work->used) {
      case 1:
        FUN_003e0260(work->result,20,1,0);
        break;
      case 2:
        FUN_003e0260(work->result,21,1,0);
        break;
      default:
        break;
      }
    }
    break;
  case 27:
    if (mode == 0) {
      switch (work->used) {
      case 0:
        FUN_003e0260(work->result,20,0,0);
        break;
      case 1:
        FUN_003e0260(work->result,21,0,0);
        break;
      default:
        break;
      }
    } else if (mode == 1) {
      switch (work->used) {
      case 0:
        FUN_003e0260(work->result,20,1,0);
        break;
      case 1:
        FUN_003e0260(work->result,21,1,0);
        break;
      default:
        break;
      }
    }
    break;
  case 26:
    if (mode == 0) {
      switch (work->used) {
      case 2:
        FUN_003e0260(work->result,20,0,0);
        break;
      case 3:
        FUN_003e0260(work->result,21,0,0);
        break;
      default:
        break;
      }
    } else if (mode == 1) {
      switch (work->used) {
      case 2:
        FUN_003e0260(work->result,20,1,0);
        break;
      case 3:
        FUN_003e0260(work->result,21,1,0);
        break;
      default:
        break;
      }
    }
    break;
  case 28:
    if (mode == 0) {
      switch (work->used) {
      case 1:
        result = FUN_003e0260(work->result,20,0,0);
        if (work->values[0] != 0) {
          memcpy(result->value_storage,work->values[0],0x34);
        }
        break;
      case 2:
      case 3:
        if (work->values[0] != 0) {
          result = FUN_003e0260(work->result,20,0,0);
          memcpy(result->value_storage,work->values[0],0x34);
        }
        if (work->values[1] != 0) {
          result = FUN_003e0260(work->result,21,0,5);
          memcpy(result->value_storage,work->values[1],0x34);
        }
        break;
      default:
        break;
      }
    } else if (mode == 1) {
      switch (work->used) {
      case 1:
        FUN_003e0260(work->result,20,1,0);
        break;
      case 2:
      case 3:
        if (work->values[0] != 0) {
          FUN_003e0260(work->result,20,1,0);
        }
        if (work->values[1] != 0) {
          FUN_003e0260(work->result,21,1,0);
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

// FUN_003D9820
void FUN_003d9820(FclShopResultTask *arg0,u32 arg1,u32 arg2)
{
  int index;
  FclAnimationNode *result;
  Fcm982Ctx *context;
  Fcm982Node *node;
  Fcm982Node *node1;
  Fcm982Node *node2;
  Fcm982Node *node3;

  index = 0;
  context = (Fcm982Ctx *)arg0->task;
  node = context->unk4;
  switch (arg1) {
  case 0:
    if (arg2 == 0) {
      node1 = context->unk24->unk2c;
      while (node1 != 0) {
        result = FUN_003e0330(node1->unk14->unk1c->unk8,0,0,
          index - (index >> 2));
        result->target_y =
          (s16)(index * -((Fcm982Ctx *)arg0->task)->unk24->unkc);
        node1 = node1->unk10;
        index += 1;
      }
    } else if (arg2 == 1) {
      node2 = context->unk24->unk2c;
      while (node2 != 0) {
        result = FUN_003e0330(node2->unk14->unk1c->unk8,0,1,0);
        result->interpolated_y =
          (s16)(index * -((Fcm982Ctx *)arg0->task)->unk24->unkc);
        node2 = node2->unk10;
        index += 1;
      }
    } else if (arg2 == 3) {
      node3 = context->unk24->unk2c;
      while (node3 != 0) {
        result = FUN_003e0330(node3->unk14->unk1c->unk8,0,1,0);
        result->interpolated_y = (s16)(index * -((Fcm982Ctx *)arg0->task)->unk24->unkc);
        if (node3 == ((Fcm982Ctx *)arg0->task)->unkc) {
          result->endpoint_w = 0xff;
        }
        node3 = node3->unk10;
        index += 1;
      }
    }
    break;
  default:
    break;
  case 1:
    if (arg2 == 0) {
      while (node != 0) {
        FUN_003e0330(node->unk14->unk1c->unk8,1,0,0);
        node = node->unk10;
        index += 1;
      }
    } else if (arg2 == 1) {
      FUN_003e0330(context->unkc->unk14->unk1c->unk8,1,1,0);
    } else if (arg2 == 3) {
      FUN_003e0330(context->unkc->unk14->unk1c->unk8,1,1,0);
    }
    break;
  case 2:
    if (arg2 == 0) {
      FUN_003e0330(arg0->result,2,0,0);
    } else if (arg2 == 1) {
      FUN_003e0330(arg0->result,2,1,0);
    }
    break;
  case 3:
    if (arg2 == 0) {
      FUN_003e0330(arg0->result,3,0,0);
    } else if (arg2 == 1) {
      FUN_003e0330(arg0->result,3,1,0);
    }
    break;
  case 4:
    if (arg2 == 0) {
      FUN_003e0330(arg0->result,4,0,0);
    } else if (arg2 == 1) {
      FUN_003e0330(arg0->result,4,1,0);
    }
    break;
  case 5:
    if (arg2 == 0) {
      FUN_003e0330(arg0->result,5,0,0);
    } else if (arg2 == 1) {
      FUN_003e0330(arg0->result,5,1,0);
    }
    break;
  case 6:
    if (arg2 == 0) {
      FUN_003e0330(arg0->result,6,0,0);
    } else if (arg2 == 1) {
      FUN_003e0330(arg0->result,6,1,0);
    }
    break;
  case 7:
    if (arg2 == 0) {
      FUN_003e0330(arg0->result,7,0,0);
    } else if (arg2 == 1) {
      FUN_003e0330(arg0->result,7,1,0);
    }
    break;
  }
}

// FUN_003D9C90
s32 fclCombineMisc003d9c90(s32 unused, NmNode* node)
{
    FclCombineItemWork* work;

    work = ((NmItem*)node->obj)->work;
    FUN_003dff00(work->list);
}

// FUN_003D9CC0


void FUN_003d9cc0(FclList* work)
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
      node = FUN_003c5a40(context, context->list.count + 1, 0x8c, 0);
      item = (FclCombineItemWork *)((NmItem *)node->obj)->work;
      if (work->mode == 0) {
        item->state = FUN_003d8260(slots, i);
      }
      item->record = slot->persona;
    } else if (i < (s32)(datPersonaGetHeroStockCapacity() & 0xffff)) {
      node = FUN_003c5a40(context, context->list.count + 1, 0x8c, 0);
      item = (FclCombineItemWork *)((NmItem *)node->obj)->work;
      item->state = 0;
      item->record = 0;
    }
    if (node != 0) {
      item->list = FUN_003dfeb0(work);
    }
  }
  FUN_003c5e80(context, fclCombineList003db5e0);
  FUN_003c5e20(context, fclCombineList003dc210);
  FUN_003c5ee0(context, fclCombineList003dd800);
  FUN_003c5f40(context, fclCombineMisc003d9c90);
  FUN_003c6d40(context, 0, 0);
  FUN_003c6ee0(context);
  work->state = 3;
}

/* measured: retail keeps the scratch base separate from its persona field offset (nd 2 -> 0, same 540 bytes). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003D9EA0
void FUN_003d9ea0(FclList* work)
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
  spread = work->mode;
  /* Retail retains this 12-iteration empty loop before the recipe scan. */
  for (slotIndex = 0; slotIndex < 0xc; slotIndex++) {
  }
  for (j = 0; j <= fclCombineMisc003d8830(spread); j++) {
    if (FUN_003d5730(&scratch, spread, j, slots) != 0) {
      node = FUN_003c5a40(context, context->list.count + 1, 0x8c, 0);
      item = (FclCombineItemWork *)((NmItem *)node->obj)->work;
      item->state = 0;
      memcpy(&item->match, &scratch, 0x28);
      count = 0;
      if ((scratch.flags & 1) != 0) {
        memset(personaIds, 0, sizeof(personaIds[0]));
        for (i = 0; i < 8; i++) {
          if (scratch.personas[i] != 0) {
            personaIds[count] = scratch.personas[i];
            count++;
          }
        }
        FUN_003d6910(&item->recordData, spread, personaIds);
        item->record = &item->recordData;
      }
      item->list = FUN_003dfeb0(work);
    }
  }
  FUN_003c5e80(context, fclCombineList003db5e0);
  FUN_003c5e20(context, fclCombineList003deb80);
  FUN_003c5ee0(context, fclCombineList003dec00);
  FUN_003c5f40(context, fclCombineMisc003d9c90);
  FUN_003c6d40(context, 0, 0);
  FUN_003c6ee0(context);
  work->state = 3;
}
#pragma pop
