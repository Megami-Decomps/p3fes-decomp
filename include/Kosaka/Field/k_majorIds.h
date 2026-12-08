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
    FLD_MAJOR_MONORAIL = 31,
    FLD_MAJOR_DUNGEON = 32,
    FLD_MAJOR_FOREST = 33,
    FLD_MAJOR_MOONLIGHT_BRIDGE = 37,
    FLD_MAJOR_ABYSS_OF_TIME = 39,
    FLD_MAJOR_THEBEL_BOSS = 51,
    FLD_MAJOR_ARQA_BOSS = 52,
    FLD_MAJOR_YABBASHAH_BOSS = 53,
    FLD_MAJOR_TZIAH_BOSS = 54,
    FLD_MAJOR_HARABAH_BOSS = 55,
    FLD_MAJOR_ADAMAH_BOSS = 56,
} FldMajorId;

#endif