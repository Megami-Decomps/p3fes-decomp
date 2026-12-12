#ifndef K_MAJORIDS_H
#define K_MAJORIDS_H

// Major field ids used by the code. Use them with the corresponding minor id enum in 'k_minorIds.h' file. TODO !!
// The names of 1, 6, 8, 9, 10, 12..15, 31, 33, 37 and 39 are the place names of the community field table (Amicitia wiki, Persona 3/Fields:
// 006 Gekkoukan High, 008 Paulownia Mall, 009 Iwatodai Strip Mall, 010 Port Island Station, 012 Naganaki Shrine, 013 Mansion, 014 Godaigo
// (the inn: its hot spring is minor 5), 015 Hospital, 031 Monorail, 033 Forest, 037 Moonlight Bridge, 039 Abyss of Time); 51..56 are its
// "Block N, Boss Room" rows (Block 1 = Thebel, the order of the Tartarus blocks, which also names 23..25); 7, 21, 22, 26, 32, 51 and 52
// were named before.
typedef enum
{
    FLD_MAJOR_CITY = 1,
    FLD_MAJOR_ANSWER_DORM = 4,            // the Answer's dorm (retail area names: Your Room .. 1st Floor Lounge, the rooms of major 7)
    FLD_MAJOR_ANSWER_PAULOWNIA_MALL = 5,  // the Answer's mall (retail area names: Paulownia Mall, Velvet Room); minors as FldMinorIdPaulowniaMall
    FLD_MAJOR_SCHOOL = 6,
    FLD_MAJOR_DORM = 7,
    FLD_MAJOR_PAULOWNIA_MALL = 8,
    FLD_MAJOR_STRIP_MALL = 9,
    FLD_MAJOR_STATION = 10,
    FLD_MAJOR_SHRINE = 12,
    FLD_MAJOR_MANSION = 13,
    FLD_MAJOR_GODAIGO = 14,
    FLD_MAJOR_HOSPITAL = 15,
    FLD_MAJOR_THEBEL = 21,
    FLD_MAJOR_ARQA = 22,
    FLD_MAJOR_YABBASHAH = 23, // the Tartarus blocks run Thebel 21, Arqa 22, Yabbashah 23, Tziah 24, Harabah 25, Adamah 26
    FLD_MAJOR_TZIAH = 24,
    FLD_MAJOR_HARABAH = 25,
    FLD_MAJOR_ADAMAH = 26,
    FLD_MAJOR_JOURNEY_BLOCK_7 = 27,       // the 7th Journey block (F027: the floors past Adamah's 255; no area name of its own)
    FLD_MAJOR_MONORAIL = 31,
    FLD_MAJOR_DUNGEON = 32,
    FLD_MAJOR_FOREST = 33,
    FLD_MAJOR_LOVE_HOTEL = 34,            // the hotel (retail area names: Hallway 1st Floor .. Room 101 .. Room 304, Hierophant's Chamber)
    FLD_MAJOR_UNDERGROUND = 35,           // the Underground floors 13m .. 38m
    FLD_MAJOR_MOONLIGHT_BRIDGE = 37,
    FLD_MAJOR_ABYSS_OF_TIME = 39,
    // The Answer's blocks 41..47 are ordinal (Malebolge .. Empyrean in id order: the code does not say which area is which major).
    FLD_MAJOR_ANSWER_BLOCK_1 = 41,
    FLD_MAJOR_ANSWER_BLOCK_2 = 42,
    FLD_MAJOR_ANSWER_BLOCK_3 = 43,
    FLD_MAJOR_ANSWER_BLOCK_4 = 44,
    FLD_MAJOR_ANSWER_BLOCK_5 = 45,
    FLD_MAJOR_ANSWER_BLOCK_6 = 46,
    FLD_MAJOR_ANSWER_BLOCK_7 = 47,
    FLD_MAJOR_THEBEL_BOSS = 51,
    FLD_MAJOR_ARQA_BOSS = 52,
    FLD_MAJOR_YABBASHAH_BOSS = 53,
    FLD_MAJOR_TZIAH_BOSS = 54,
    FLD_MAJOR_HARABAH_BOSS = 55,
    FLD_MAJOR_ADAMAH_BOSS = 56,
} FldMajorId;

/* Range ends of the generated floors (K_Scene_IsRandomDungeonFloor, K_Scene_IsBossFloor and the range tests of the field, encounter and resource
 * code). w4-kfld, reviewed medium: the first block of the Journey is Thebel (21) and the code tests up to 28 (block 7 is FLD_MAJOR_JOURNEY_BLOCK_7, block 8 has
 * no field of its own that the code names); the Answer's blocks are 41..48 (the w4 route loaded f041, f042 and f044); the Journey's boss rooms are
 * 51..58 (FLD_MAJOR_THEBEL_BOSS .. ADAMAH_BOSS are named) and the Answer's are 71..78. The Dark Hour fields 30..39 are not a range of this kind:
 * the dark-hour test of k_sceneDraw.c checks 30..38 and the encounter code 30..39 (39 is the Abyss of Time hub), so they stay numbers. */
#define FLD_MAJOR_JOURNEY_BLOCK_FIRST 21
#define FLD_MAJOR_JOURNEY_BLOCK_LAST 28
#define FLD_MAJOR_ANSWER_BLOCK_FIRST 41
#define FLD_MAJOR_ANSWER_BLOCK_LAST 48
#define FLD_MAJOR_BOSS_FIRST 51
#define FLD_MAJOR_BOSS_LAST 58
#define FLD_MAJOR_ANSWER_BOSS_FIRST 71
#define FLD_MAJOR_ANSWER_BOSS_LAST 78

/* MtScene::fldMajorId values at or above this are battle arena fields: a battle's arena is the field's major id + 200 (the F2xx packs hold only
 * CMR / ENV members). FLD_MAJOR_NONE is the value while no field is loaded (the scene reset stores it). */
#define FLD_MAJOR_BATTLE_FIELD_BASE 200
#define FLD_MAJOR_NONE (-1)

/* Script and battle effect ranges use distinct boundaries at major 40. */
#define FLD_MAJOR_JOURNEY_BLOCK_SCRIPT_MIN    20
#define FLD_MAJOR_BATTLE_EFFECT_MIN           30
#define FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN     40
#define FLD_MAJOR_BATTLE_EFFECT_END_EXCLUSIVE 40

#endif