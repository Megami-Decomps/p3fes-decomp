#ifndef K_MINORIDS_H
#define K_MINORIDS_H

// Enum to use with 'FLD_MAJOR_SCHOOL' (major id 6). The names are the place names of the community field table (Amicitia wiki, Persona 3/Fields: "Gekkoukan High, ...")
typedef enum
{
    FLD_MINOR_SCHOOL_MAIN_LOBBY = 1,
    FLD_MINOR_SCHOOL_ENTRANCEWAY = 2,
    FLD_MINOR_SCHOOL_CLASSROOM_2F = 3,
    FLD_MINOR_SCHOOL_HALLWAY_2F = 4,
    FLD_MINOR_SCHOOL_ROOFTOP = 5,
    FLD_MINOR_SCHOOL_ENTRANCEWAY_06 = 6,
    FLD_MINOR_SCHOOL_HALLWAY_1F = 7,
    FLD_MINOR_SCHOOL_FACULTY_OFFICE = 8,
    FLD_MINOR_SCHOOL_SCHOOL_09 = 9,
    FLD_MINOR_SCHOOL_LIBRARY = 10,
    FLD_MINOR_SCHOOL_HALLWAY_1F_11 = 11,
    FLD_MINOR_SCHOOL_FASHION_CLUB = 12,
    FLD_MINOR_SCHOOL_PHOTOGRAPHY_CLUB = 13,
    FLD_MINOR_SCHOOL_MUSIC_CLUB = 14,
    FLD_MINOR_SCHOOL_ART_CLUB = 15,
    FLD_MINOR_SCHOOL_CORRIDOR_1F = 16,
    FLD_MINOR_SCHOOL_TRACK_TEAM = 17,
    FLD_MINOR_SCHOOL_SWIM_TEAM = 18,
    FLD_MINOR_SCHOOL_KENDO_TEAM = 19,
    FLD_MINOR_SCHOOL_HALLWAY_1F_20 = 20,
    FLD_MINOR_SCHOOL_SPEECH_ROOM = 21,
    FLD_MINOR_SCHOOL_CLASSROOM_UNUSED = 22,
    FLD_MINOR_SCHOOL_SCHOOL_23 = 23,
} FldMinorIdSchool;

// Enum to use with 'FLD_MAJOR_DORM' (major id 7). The names are the place names of the community field table (Amicitia wiki, Persona 3/Fields: "Dorm, ...")
typedef enum
{
    FLD_MINOR_DORM_YOUR_ROOM = 1,
    FLD_MINOR_DORM_LOUNGE = 2,
    FLD_MINOR_DORM_HALLWAY_2F = 3,
    FLD_MINOR_DORM_HALLWAY_3F = 4,
    FLD_MINOR_DORM_HALLWAY_4F = 5,
    FLD_MINOR_DORM_MEETING_ROOM = 6,
    FLD_MINOR_DORM_HALLWAY_5F = 7,
    FLD_MINOR_DORM_TERRACE = 8,
    FLD_MINOR_DORM_ENTRANCE = 9,
    FLD_MINOR_DORM_AEGIS_ROOM = 10,
    FLD_MINOR_DORM_MITSURU_ROOM = 11,
    FLD_MINOR_DORM_YUKARI_ROOM = 12,
    FLD_MINOR_DORM_FUUKA_ROOM = 13,
    FLD_MINOR_DORM_VACANT_ROOM_14 = 14,
    FLD_MINOR_DORM_VACANT_ROOM_15 = 15,
    FLD_MINOR_DORM_JUNPEI_ROOM = 16,
    FLD_MINOR_DORM_AKIHIKO_ROOM = 17,
    FLD_MINOR_DORM_KEN_ROOM = 18,
} FldMinorIdDorm;

// Enum to use with 'FLD_MAJOR_PAULOWNIA_MALL' (major id 8). The names are the place names of the community field table (Amicitia wiki, Persona 3/Fields: "Paulownia Mall, ...")
typedef enum
{
    FLD_MINOR_PAULOWNIA_MALL_MALL = 1,
    FLD_MINOR_PAULOWNIA_MALL_CLUB_ESCAPADE = 2,
    FLD_MINOR_PAULOWNIA_MALL_VELVET_ROOM = 3,
    FLD_MINOR_PAULOWNIA_MALL_AOHIGE_PHARMACY = 4,
    FLD_MINOR_PAULOWNIA_MALL_POLICE_STATION = 5,
    FLD_MINOR_PAULOWNIA_MALL_BE_BLUE_V = 6,
    FLD_MINOR_PAULOWNIA_MALL_SHINSHOUDO_ANTIQUES = 7,
    FLD_MINOR_PAULOWNIA_MALL_CHAGALL_CAFE = 8,
    FLD_MINOR_PAULOWNIA_MALL_BACK_ALLEY = 9,
} FldMinorIdPaulowniaMall;

// Enum to use with 'FLD_MAJOR_STRIP_MALL' (major id 9). The names are the place names of the community field table (Amicitia wiki, Persona 3/Fields: "Iwatodai Strip Mall, ...")
typedef enum
{
    FLD_MINOR_STRIP_MALL_MALL = 1,
    FLD_MINOR_STRIP_MALL_STATION = 2,
    FLD_MINOR_STRIP_MALL_FAST_FOOD = 3,
    FLD_MINOR_STRIP_MALL_MALL_04 = 4,
    FLD_MINOR_STRIP_MALL_RAMEN = 5,
    FLD_MINOR_STRIP_MALL_MALL_06 = 6,
    FLD_MINOR_STRIP_MALL_MALL_07 = 7,
} FldMinorIdStripMall;

// Enum to use with 'FLD_MAJOR_GODAIGO' (major id 14). The names are the place names of the community field table (Amicitia wiki, Persona 3/Fields: "Godaigo, ...")
typedef enum
{
    FLD_MINOR_GODAIGO_FISHING_AREA = 1,
    FLD_MINOR_GODAIGO_FLOOR_1 = 2,
    FLD_MINOR_GODAIGO_FLOOR_2 = 3,
    FLD_MINOR_GODAIGO_FLOOR_3 = 4,
    FLD_MINOR_GODAIGO_BIG_HOT_SPRING = 5,
    FLD_MINOR_GODAIGO_MENS_ROOM_06 = 6,
    FLD_MINOR_GODAIGO_MENS_ROOM_07 = 7,
    FLD_MINOR_GODAIGO_MENS_ROOM_08 = 8,
    FLD_MINOR_GODAIGO_MENS_ROOM_09 = 9,
    FLD_MINOR_GODAIGO_MENS_ROOM_10 = 10,
} FldMinorIdGodaigo;

// Enum to use with the Tartarus block majors FLD_MAJOR_THEBEL .. FLD_MAJOR_ADAMAH (21..26), FLD_MAJOR_JOURNEY_BLOCK_7 (27) and
// FLD_MAJOR_ANSWER_DUNGEON_41 .. 47 (the Answer's field IDs, 41..47). Minor 0 is the generated floor of the block (the random dungeon layouts); 50..53 are fixed floors that the
// code names by minor only (the disc has F021_050 / F022_050 and _051 packs: the old FLD_MINOR_THEBEL_FINAL / ARQA_FINAL labels were contradicted by it).
// The names are id names: they claim nothing about the role of a fixed floor.
typedef enum
{
    FLD_MINOR_BLOCK_GENERATED = 0,
    FLD_MINOR_BLOCK_FIXED_50 = 50,
    FLD_MINOR_BLOCK_FIXED_51 = 51,
    FLD_MINOR_BLOCK_FIXED_52 = 52,
    FLD_MINOR_BLOCK_FIXED_53 = 53,
} FldMinorIdBlock;

// Enum to use with 'FLD_MAJOR_ABYSS_OF_TIME' (major id 39): the three rooms of the hub, as id names
typedef enum
{
    FLD_MINOR_ABYSS_OF_TIME_01 = 1,
    FLD_MINOR_ABYSS_OF_TIME_02 = 2,
    FLD_MINOR_ABYSS_OF_TIME_03 = 3,
} FldMinorIdAbyss;

// Enum to use with 'FLD_MAJOR_DUNGEON' (major id 32)
typedef enum
{
    FLD_MINOR_DUNGEON_ENTRANCE = 1,        // Entrance of tartarus
    FLD_MINOR_DUNGEON_FIRST_FLOOR,         // First floor of tartarus
    FLD_MINOR_DUNGEON_FIRST_FLOOR_DBG1,    // Debug version of first floor (no collision, no velvet room door etc)
    FLD_MINOR_DUNGEON_LAST_FLOOR_BETA = 5, // Seems like a beta version of the last floor. Not sure
    FLD_MINOR_DUNGEON_ROOFTOP,             // Rooftop of tartarus (where player finds Nyx)
    FLD_MINOR_DUNGEON_CRUCIFIXION,         // Where SEES gets betrayed by Ikutsuki and crucified
    FLD_MINOR_DUNGEON_ENTRANCE_CS,         // Cutscene version of tartarus entrance. Used when SEES gets betrayed by Ikutsuki
    FLD_MINOR_DUNGEON_FIRST_FLOOR_DBG2,    // Same as the first debug version, but with a Velvet room door and Mitsuru's bike
} FldMinorIdDungeon;

// Enum to use with 'FLD_MAJOR_THEBEL_BOSS' (major id 51)
typedef enum
{
    // TODO
    FLD_MINOR_THEBEL_BOSS_1,
} FldMinorIdThebelBoss;

// Enum to use with 'FLD_MAJOR_ARQA_BOSS' (major id 52)
typedef enum
{
    // TODO
    FLD_MINOR_ARQA_BOSS_1
} FldMinorIdArqaBoss;

/* F004_010: the hit table connects the entrance, TV, doors and stairs. */
enum FldMinorIdAnswerDorm {
    FLD_MINOR_ANSWER_DORM_LOUNGE = 10,
};

/* F010_002: the mahjong room and shot bar. More than one minor uses the Outskirts label. */
enum FldMinorIdStation {
    FLD_MINOR_STATION_OUTSKIRTS_02 = 2,
};

#endif