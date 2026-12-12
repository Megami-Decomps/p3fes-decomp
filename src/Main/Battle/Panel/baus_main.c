#include "Utils.h"
#include "Battle/btlTargetGeometry.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "Main/Battle/Panel/bp_misc.h"
#include "Main/Battle/Data/datCalc.h"
#include "Battle/battle.h"
#include "Battle/btlOrder.h"
#include "Battle/btlUnit.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/sfl_rewardTables.h"
#include "Main/g_data.h"
#include "rw/rwcore.h"
#include "Main/Battle/Panel/baus_main.h"
#include "libc.h"
#include "Main/Battle/Panel/bp_rootIds.h"




typedef struct PanelVec3 {
    f32 x;
    f32 y;
    f32 z;
} PanelVec3;

typedef struct PanelQuaternion {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} PanelQuaternion;


typedef struct PanelMatrix {
    PanelVec3 right;
    u32 flags;
    PanelVec3 up;
    u32 pad1;
    PanelVec3 at;
    u32 pad2;
    PanelVec3 pos;
    u32 pad3;
} PanelMatrix;

typedef struct PanelTransform {
    u8 pad_00[0x10];
    PanelQuaternion rotation;
    PanelVec3 translation;
    PanelVec3 scale;
    void* model;
} PanelTransform;



extern int sprintf(char*, const char*, ...);
extern u32 strlen(const char*);

static const SflRewardEquipmentRow sSflRewardEquipmentRowsJourney[33] = // 006850c0
{
    { 0 },
    {
        {
            { 1, -1, 0xffff, 33 }, { 32, -1, 0xffff, 33 }, { 172, -1, 0xffff, 34 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 44, -1, 0xffff, 23 }, { 46, -1, 0xffff, 23 }, { 160, -1, 0xffff, 23 }, { 7, -1, 0xffff, 23 },
            { 6, -1, 0xffff, 8 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 13, -1, 0xffff, 23 }, { 38, -1, 0xffff, 23 }, { 73, -1, 0xffff, 23 }, { 166, -1, 0xffff, 23 },
            { 37, -1, 0xffff, 8 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 28, -1, 0xffff, 21 }, { 33, -1, 0xffff, 21 }, { 65, -1, 0xffff, 21 }, { 173, -1, 0xffff, 21 },
            { 163, -1, 0xffff, 8 }, { 79, -1, 0xffff, 8 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 8, -1, 0xffff, 21 }, { 40, -1, 0xffff, 21 }, { 77, -1, 0xffff, 21 }, { 161, -1, 0xffff, 21 },
            { 5, -1, 0xffff, 8 }, { 169, -1, 0xffff, 8 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 16, -1, 0xffff, 16 }, { 39, -1, 0xffff, 16 }, { 71, -1, 0xffff, 16 }, { 105, -1, 0xffff, 16 },
            { 140, -1, 0xffff, 16 }, { 167, -1, 0xffff, 16 }, { 48, -1, 0xffff, 4 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 27, -1, 0xffff, 14 }, { 34, -1, 0xffff, 14 }, { 66, -1, 0xffff, 15 }, { 109, -1, 0xffff, 15 },
            { 136, -1, 0xffff, 15 }, { 174, -1, 0xffff, 15 }, { 3, -1, 0xffff, 4 }, { 132, -1, 0xffff, 4 },
            { 100, -1, 0xffff, 4 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 9, -1, 0xffff, 15 }, { 47, -1, 0xffff, 15 }, { 78, -1, 0xffff, 15 }, { 98, -1, 0xffff, 16 },
            { 130, -1, 0xffff, 15 }, { 162, -1, 0xffff, 16 }, { 2, -1, 0xffff, 4 }, { 74, -1, 0xffff, 4 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 18, -1, 0xffff, 14 }, { 43, -1, 0xffff, 14 }, { 72, -1, 0xffff, 14 }, { 112, -1, 0xffff, 14 },
            { 142, -1, 0xffff, 14 }, { 175, -1, 0xffff, 14 }, { 143, -1, 0xffff, 2 }, { 111, -1, 0xffff, 2 },
            { 41, -1, 0xffff, 4 }, { 106, -1, 0xffff, 4 }, { 68, -1, 0xffff, 4 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 29, -1, 0xffff, 14 }, { 35, -1, 0xffff, 14 }, { 67, -1, 0xffff, 15 }, { 110, -1, 0xffff, 15 },
            { 137, -1, 0xffff, 15 }, { 170, -1, 0xffff, 15 }, { 11, -1, 0xffff, 4 }, { 81, -1, 0xffff, 4 },
            { 138, -1, 0xffff, 4 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
static const SflRewardEquipmentRow sSflRewardEquipmentRowsAnswer[33] = // 006871c0
{
    { 0 },
    {
        {
            { 1, -1, 0xffff, 33 }, { 32, -1, 0xffff, 33 }, { 172, -1, 0xffff, 34 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 3075, -1, 0xffff, 5 }, { 3077, -1, 0xffff, 5 }, { 3071, -1, 0xffff, 5 }, { 3073, -1, 0xffff, 5 },
            { 203, 2, 68, 10 }, { 203, 2, 49, 10 }, { 203, 2, 13, 10 }, { 2052, 2, 13, 5 }, { 2052, 2, 109, 5 },
            { 163, 2, 50, 5 }, { 163, 2, 13, 5 }, { 79, 2, 19, 5 }, { 79, 2, 27, 5 }, { 1013, 2, 76, 5 },
            { 1013, 2, 9, 5 }, { 2015, 2, 107, 5 }, { 2015, 2, 100, 5 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 3099, -1, 0xffff, 5 }, { 3102, -1, 0xffff, 5 }, { 3109, -1, 0xffff, 5 }, { 3110, -1, 0xffff, 5 },
            { 3111, -1, 0xffff, 5 }, { 199, 2, 59, 15 }, { 220, 2, 65, 10 }, { 220, 2, 68, 15 }, { 220, 2, 50, 10 },
            { 2043, 2, 101, 10 }, { 1127, 2, 29, 5 }, { 229, 2, 59, 5 }, { 5, 2, 3, 5 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 48, 2, 33, 5 }, { 201, 2, 50, 10 }, { 201, 2, 19, 10 }, { 201, 2, 68, 10 }, { 1042, 2, 10, 10 },
            { 1043, 2, 77, 10 }, { 2075, 2, 116, 10 }, { 2075, 2, 119, 10 }, { 3065, -1, 0xffff, 5 },
            { 3067, -1, 0xffff, 5 }, { 3069, -1, 0xffff, 5 }, { 3144, -1, 0xffff, 10 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 3072, -1, 0xffff, 5 }, { 3074, -1, 0xffff, 5 }, { 3076, -1, 0xffff, 5 }, { 3078, -1, 0xffff, 5 },
            { 3100, -1, 0xffff, 5 }, { 3103, -1, 0xffff, 5 }, { 3, 2, 50, 10 }, { 215, 2, 33, 10 },
            { 215, 2, 50, 10 }, { 215, 2, 4, 10 }, { 100, 2, 29, 10 }, { 1032, 2, 10, 10 }, { 1066, 2, 77, 10 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 3123, -1, 0xffff, 5 }, { 3060, -1, 0xffff, 10 }, { 3061, -1, 0xffff, 10 }, { 3062, -1, 0xffff, 10 },
            { 3066, -1, 0xffff, 5 }, { 3068, -1, 0xffff, 5 }, { 3070, -1, 0xffff, 5 }, { 216, 2, 65, 10 },
            { 216, 2, 4, 10 }, { 216, 2, 14, 10 }, { 231, 2, 68, 10 }, { 2054, 2, 101, 10 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 27, 2, 137, 15 }, { 27, 2, 5, 15 }, { 27, 2, 69, 5 }, { 41, 2, 137, 10 }, { 106, 2, 5, 10 },
            { 1057, 2, 83, 10 }, { 3056, -1, 0xffff, 10 }, { 3057, -1, 0xffff, 5 }, { 3058, -1, 0xffff, 10 },
            { 3059, -1, 0xffff, 10 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 218, 2, 137, 10 }, { 218, 2, 51, 10 }, { 218, 2, 35, 10 }, { 111, 2, 15, 10 }, { 143, 2, 69, 10 },
            { 1045, 2, 20, 10 }, { 1058, 2, 83, 5 }, { 2056, 2, 128, 5 }, { 3055, -1, 0xffff, 10 },
            { 3114, -1, 0xffff, 10 }, { 3098, -1, 0xffff, 10 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 1031, 2, 84, 20 }, { 2032, 2, 129, 20 }, { 209, 2, 140, 5 }, { 81, 2, 69, 15 }, { 209, 2, 142, 10 },
            { 11, 2, 69, 15 }, { 209, 2, 60, 10 }, { 3149, -1, 0xffff, 5 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
        },
    },
    {
        {
            { 209, -1, 0xffff, 30 }, { 101, -1, 0xffff, 10 }, { 144, -1, 0xffff, 10 }, { 1033, 2, 87, 2 },
            { 1033, 2, 90, 2 }, { 1033, 2, 93, 2 }, { 1033, 2, 96, 2 }, { 1050, 2, 90, 3 }, { 1050, 2, 93, 3 },
            { 1060, 2, 87, 3 }, { 1060, 2, 96, 3 }, { 3049, -1, 0xffff, 3 }, { 3052, -1, 0xffff, 3 },
            { 208, -1, 0xffff, 3 }, { 4, -1, 0xffff, 3 }, { 49, -1, 0xffff, 3 }, { 80, -1, 0xffff, 3 },
            { 113, -1, 0xffff, 3 }, { 176, -1, 0xffff, 3 }, { 241, -1, 0xffff, 3 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 },
            { -1, -1, 0xffff, 0 }, { -1, -1, 0xffff, 0 }, { 0, 0, 0, 0 },
        },
    },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
extern const SflRewardPaymentRow gSflRewardPaymentRowsJourney[];
extern const SflRewardPaymentRow gSflRewardPaymentRowsAnswer[];
static const SflRewardStatRow sSflRewardStatRowsJourney[33] = // 0068c440
{
    { 0 },
    { { { 2, 1 }, { 1, 2 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 120 } } },
    { { { 2, 1 }, { 1, 2 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 140 } } },
    { { { 2, 2 }, { 1, 3 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 160 } } },
    { { { 2, 2 }, { 1, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 180 } } },
    { { { 2, 3 }, { 1, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 200 } } },
    { { { 2, 3 }, { 1, 6 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 220 } } },
    { { { 2, 4 }, { 1, 6 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 240 } } },
    { { { 2, 4 }, { 1, 8 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 260 } } },
    { { { 2, 5 }, { 1, 7 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 280 } } },
    { { { 2, 5 }, { 1, 10 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 340 } } },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
static const SflRewardStatRow sSflRewardStatRowsAnswer[33] = // 0068c760
{
    { 0 },
    { { { 2, 1 }, { 1, 2 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 120 } } },
    { { { 2, 1 }, { 1, 2 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 140 } } },
    { { { 2, 2 }, { 1, 3 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 160 } } },
    { { { 2, 2 }, { 1, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 180 } } },
    { { { 2, 3 }, { 1, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 200 } } },
    { { { 2, 3 }, { 1, 6 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 220 } } },
    { { { 2, 4 }, { 1, 6 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 240 } } },
    { { { 2, 4 }, { 1, 8 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 260 } } },
    { { { 2, 5 }, { 1, 7 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 280 } } },
    { { { 2, 5 }, { 1, 10 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 97, 340 } } },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
static const SflRewardConditionRow sSflRewardConditionRowsJourney[33] = // 0068ca80
{
    { 0 },
    {
        {
            { 70, 20 }, { 20, 10 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 60, 30 }, { 20, 20 }, { 0, -1 }, { 0, -1 }, { 20, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 30, 40 }, { 30, 25 }, { 0, -1 }, { 0, -1 }, { 20, -1 }, { 20, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 50, 45 }, { 30, 30 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 50 }, { 40, 35 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 55 }, { 40, 40 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 60 }, { 40, 45 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 70 }, { 40, 50 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 80 }, { 40, 60 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 0, 0 }, { 100, 100 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
static const SflRewardConditionRow sSflRewardConditionRowsAnswer[33] = // 0068cde0
{
    { 0 },
    {
        {
            { 70, 20 }, { 20, 10 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 60, 30 }, { 20, 20 }, { 0, -1 }, { 0, -1 }, { 20, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 30, 40 }, { 30, 25 }, { 0, -1 }, { 0, -1 }, { 20, -1 }, { 20, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 50, 45 }, { 30, 30 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 50 }, { 40, 35 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 55 }, { 40, 40 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 60 }, { 40, 45 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 70 }, { 40, 50 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 40, 80 }, { 40, 60 }, { 0, -1 }, { 0, -1 }, { 10, -1 }, { 10, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    {
        {
            { 0, 0 }, { 100, 100 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
            { 0, -1 }, { 0, -1 }, { 0, -1 }, { 0, -1 },
        },
    },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
extern void bausSetDigitSprite(void* destination, s32 digit);



typedef struct BattlePanelWork BattlePanelWork;
BattlePanelWork* gBattlePanelWork;

/* 0x420 bytes. One battle-panel row: a header, two cells and two quads. */
typedef struct BausPanelRow
{
    u32 flags;             // 0x000
    u32 unitId;           // 0x004
    s32 hp;               // 0x008
    s32 maxHp;            // 0x00c
    BcmPanelSlot cells[2]; // 0x010
    s32 values[2];         // 0x210
    s32 count;             // 0x218
    u8  pad_021c[4];        // 0x21c
    BcmPanelSlot quadA;    // 0x220
    BcmPanelSlot quadB;    // 0x320
} BausPanelRow;            // 0x420

struct BattlePanelWork
{
    u32 flags;             // 0x0000
    u8  pad_0004[0x0c];    // 0x0004
    BausPanelRow rows[10]; // 0x0010
    s32 rowCount;          // 0x2950
};
extern void bausLayoutRows(void);
extern void bausLayoutNumber(BcmPanelSlot* destination, s32 capacity, s32 value, const f32* origin, f32 scale);

extern void bausSetNumber(BcmPanelSlot* destination, s32 capacity, s32 value);
extern RwRaster* bausGetDigitRaster(void);

// FUN_00208ad0
void bausInit(void* work)
{
    K_ASSERT(gBattlePanelWork == NULL, 0x4e);
    *(u32*)work = 0;
    gBattlePanelWork = work;
}

// FUN_00208b20
void bausShutdown(void)
{
    gBattlePanelWork = NULL;
}

#pragma push
#pragma opt_loop_invariants on
/* Build the rows of the baus panel (one per unit of the battle order).
 * Lists the units of the battle order (btlOrderGetUnitByIdx) and, per living unit, creates a row with the HP bar
 * (datCalcGetHp/datCalcGetMaxHp) and turn digits, then bausLayoutRows. */
// FUN_00208B30
void bausBuildRows(void)
{
    BattlePanelWork* work;
    Battle* battle;
    void* hpAtlas;
    u32 turnIds[20];
    s32 turnCount;
    void* turnAtlas;
    BtlUnit* allied;
    s32 rowCount;
    s32 i;
    s32 j;
    s32 rowIndex;
    s32 turnIndex;
    BtlUnit* unit;
    BtlUnit* enemy;

    K_ASSERT(gBattlePanelWork != NULL, 0x47);
    work = gBattlePanelWork;
    battle = gBtl;
    turnAtlas = bpResGetTexture(1);
    hpAtlas = bpResGetTexture(5);
    turnCount = 0;
    for (;;) {
        unit = btlOrderGetUnitByIdx(turnCount);
        if (unit == NULL) {
            break;
        }
        K_ASSERT(turnCount < 20, 0x6f);
        K_ASSERT(datCalcIsDead(unit->datUnit, 0) == 0, 0x70);
        turnIds[turnCount] = unit->id;
        turnCount++;
    }
    rowCount = 0;
    for (allied = battle->unitLists[UNIT_GENUS_PC].head; allied != NULL; allied = allied->next) {
        if ((~allied->flags3 & BTLUNIT_FLAG3_IN_BATTLE) == 0 && datCalcIsDead(allied->datUnit, 0) == 0) {
            work->rows[rowCount].unitId = allied->id;
            rowCount++;
        }
    }
    for (enemy = battle->unitLists[UNIT_GENUS_EC].head; enemy != NULL; enemy = enemy->next) {
        if ((~enemy->flags3 & BTLUNIT_FLAG3_IN_BATTLE) == 0 && datCalcIsDead(enemy->datUnit, 0) == 0) {
            work->rows[rowCount].unitId = enemy->id;
            rowCount++;
        }
    }
    work->rowCount = rowCount;
    for (rowIndex = 0; rowIndex < work->rowCount; rowIndex++) {
        BausPanelRow* row = &work->rows[rowIndex];
        row->flags = 0;
        row->count = 0;
        for (turnIndex = 0; turnIndex < turnCount; turnIndex++) {
            if (row->unitId == turnIds[turnIndex]) {
                if (turnIndex != 9) {
                    row->values[row->count] = turnIndex;
                    row->count++;
                } else {
                    row->values[0] = -1;
                    row->values[1] = -1;
                    row->count = 2;
                }
            }
        }
        K_ASSERT(row->count != 0, 0xaa);
        unit = bpMiscFindUnitById(row->unitId);
        row->hp = datCalcGetHp(unit->datUnit);
        row->maxHp = datCalcGetMaxHp(unit->datUnit);
    }
    for (i = 0; i < work->rowCount; i++) {
        BausPanelRow* row = &work->rows[i];
        for (j = 0; j < row->count; j++) {
            s32 turn = row->values[j];
            if (turn == -1) {
                bausSetNumber(&row->cells[j], 1, 1 - j);
            } else if (turn == 0) {
                bpTexSetQuadFrame(&row->cells[j], bpTexGetFrame(turnAtlas, 0x46));
            } else {
                bausSetNumber(&row->cells[j], 1, turn + 1);
            }
        }
        bpTexSetQuadFrame(&row->quadB, bpTexGetFrame(turnAtlas, 1));
        bpTexSetQuadFrame(&row->quadA, bpTexGetFrame(hpAtlas, 4));
    }
    bausLayoutRows();
    work->flags |= 1;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
// FUN_00208F60
void bausLayoutRows(void)
{
    BattlePanelWork* work;
    void* turnAtlas;
    void* hpAtlas;
    BausPanelRow* row;
    BpTexFrameData* frame;
    u8 color[4];
    RwV2d screen;
    f32 origin[2];
    RwV3d position;
    BpTexGeometry rect;
    f32 uv[4];
    f32 x;
    f32 y;
    f32 ratio;
    f32 scale;
    f32 opaque = 255.0f; /* the quads' alpha: retail converts the float at run time (an unsigned f32 -> u8 sequence), so it is not a folded 0xff */
    f32 span;
    s32 i;
    s32 j;

    K_ASSERT(gBattlePanelWork != NULL, 0x47);
    work = gBattlePanelWork;
    turnAtlas = bpResGetTexture(1);
    hpAtlas = bpResGetTexture(5);
    for (i = 0; i < work->rowCount; i++) {
        row = &work->rows[i];
        row->flags &= ~1u;
        btlUnitGetModelCenterWorld(bpMiscFindUnitById(row->unitId), &position);
        if (btlTargetFindInRange(&position, &screen) == 0) {
            row->flags |= BAUS_ROW_FLAG_PROJECTION_FAILED;
        }
        if ((row->flags & BAUS_ROW_FLAG_PROJECTION_FAILED) == 0) {
            x = screen.x - 55.0f;
            y = 20.0f + (screen.y - 55.0f);
            for (j = 0; j < row->count; j++) {
                /* The second compare is dead, but retail emits both. */
                if (row->values[j] == 0 && row->values[j] != -1) {
                    frame = bpTexGetFrame(turnAtlas, 0x46);
                    rect[0] = 39.0f + x;
                    rect[1] = (47.0f + y) - 3.0f;
                    rect[2] = (f32)frame->width;
                    rect[3] = (f32)frame->height;
                    bpTexSetQuadRect(&row->cells[j], rect);
                    color[0] = 0xff;
                    color[1] = 0xff;
                    color[2] = 0xff;
                    color[3] = 0xff;
                    bpTexSetQuadColor(&row->cells[j], color);
                } else {
                    /* A row holds at most two cells, so scale and origin are always set by one of the cases. */
                    switch (j) {
                    case 0:
                        origin[0] = 39.0f + x;
                        origin[1] = 40.0f + y;
                        scale = 1.0f;
                        color[0] = 0xff;
                        color[1] = 0xff;
                        color[2] = 0xff;
                        color[3] = 0xff;
                        break;
                    case 1:
                        origin[0] = 30.0f + (39.0f + x);
                        origin[1] = 40.0f + y;
                        scale = 0.7f;
                        color[0] = 0xff;
                        color[1] = 0xff;
                        color[2] = 0xff;
                        color[3] = 0xff;
                        break;
                    }
                    if (row->values[j] == -1) {
                        bausLayoutNumber(&row->cells[j], 1, 1 - j, origin, 1.0f);
                    } else {
                        bausLayoutNumber(&row->cells[j], 1, row->values[j] + 1, origin, scale);
                    }
                    bpTexSetQuadColor(&row->cells[j], color);
                }
            }
            frame = bpTexGetFrame(turnAtlas, 1);
            rect[0] = 55.0f + x;
            rect[1] = 55.0f + y;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(&row->quadB, rect);
            color[0] = 0xff;
            color[1] = 0xff;
            color[2] = 0xff;
            color[3] = (u8)opaque;
            bpTexSetQuadColor(&row->quadB, color);
            frame = bpTexGetFrame(hpAtlas, 4);
            bpTexGetFrameUv(frame, uv);
            ratio = (f32)row->hp / (f32)row->maxHp;
            span = uv[2] - uv[0];
            span *= ratio;
            rect[0] = uv[0];
            rect[1] = uv[1];
            rect[2] = span;
            rect[3] = uv[3] - uv[1];
            bpTexSetQuadUvRect(&row->quadA, rect);
            rect[0] = 55.0f + (8.0f + x);
            rect[1] = 55.0f + (4.0f + y);
            rect[2] = (f32)frame->width * ratio;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(&row->quadA, rect);
            color[0] = 0xff;
            color[1] = 0xff;
            color[2] = 0xff;
            color[3] = (u8)opaque;
            bpTexSetQuadColor(&row->quadA, color);
        }
    }
}
#pragma pop

// FUN_002094f0
void bausHide(void)
{
    K_ASSERT(gBattlePanelWork != NULL, 0x47);
    *(u32*)gBattlePanelWork &= ~1u;
}

// FUN_00209540
void bausUpdate(void)
{
    BattlePanelWork* work;

    K_ASSERT(gBattlePanelWork != NULL, 0x47);
    work = gBattlePanelWork;
    if ((~work->flags & 1) != 0) {
        return;
    } else {
        bausLayoutRows();
    }
}

/* Draw the baus panel rows.
 * Sets the render states and draws each row (frame 1 background, digits, bars) when flags & 1. */
// FUN_002095a0
void bausDraw(void)
{
    BattlePanelWork* work;
    BausPanelRow* row;
    void* texture1;
    void* texture5;
    s32 i;

    K_ASSERT(gBattlePanelWork != NULL, 0x47);
    work = gBattlePanelWork;
    texture1 = bpResGetTexture(1);
    texture5 = bpResGetTexture(5);
    if ((~work->flags & 1) == 0) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        for (i = 0; i < work->rowCount; i++) {
            s32 j;

            row = work->rows + i;
            if ((row->flags & BAUS_ROW_FLAG_PROJECTION_FAILED) != 0) {
                continue;
            }
            {
                void* frame;

                frame = bpTexGetFrame(texture1, 1);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(row->quadB.vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(row->quadB.vertices, 4, 0, 2, 3);
                RwRenderStateSet(
                    rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture5, 4)));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(row->quadA.vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(row->quadA.vertices, 4, 0, 2, 3);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            }
            for (j = 0; j < row->count; j++) {
                s32* valueSlot = &row->values[j];
                s32 value = *valueSlot;
                BcmPanelSlot* quad;

                if ((value == 0) && (value != -1)) {
                    RwRenderStateSet(
                        rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture1, 0x46)));
                } else {
                    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bausGetDigitRaster());
                }
                quad = &row->cells[j];
                RwIm2DRenderTriangle(quad->vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(quad->vertices, 4, 0, 2, 3);
            }
        }
    }
}

/* Set the digit sprites of a number.
 * sprintf("%d"), asserts capacity >= length and sets one digit sprite per character through bausSetDigitSprite. */
// FUN_00209940
void bausSetNumber(BcmPanelSlot* destination, s32 capacity, s32 value)
{
    char digits[256];
    s32 length;
    s32 i;

    sprintf(digits, "%d", value);
    length = strlen(digits);
    K_ASSERT(capacity >= length, 0x1c8);
    for (i = 0; i < length; i++) {
        bausSetDigitSprite(&destination[i], digits[length - 1 - i] - 0x30);
    }
}

















// Reconstructed state interpolation, UV projection, and corner rotation from retail control flow.
// Remaining excess is retained pending MWCCPS2 register-allocation and scheduling convergence.















/* Removing this worsens pscModelInitTileMesh (nd12 -> nd259) and 1 more - measured W161. */





/* Lay out the digit sprites of a number.
 * sprintf("%d"), per digit layout rect origin.x + (length - 1 - i) * 15 with the digit frame (value + 0x2e) scaled,
 * zero-size rects for the unused slots. */
// FUN_00209a00
void bausLayoutNumber(BcmPanelSlot* destination, s32 capacity, s32 value, const f32* origin, f32 scale)
{
    f32 layout[4];
    char digits[256];
    void* texture;
    BpTexFrameData* frame;
    s32 i;
    s32 length;

    texture = bpResGetTexture(1);
    sprintf(digits, "%d", value);
    length = strlen(digits);
    K_ASSERT(capacity >= length, 0x1de);
    for (i = 0; i < length; i++) {
        frame = (BpTexFrameData*)bpTexGetFrame(texture, value + 0x2e);
        layout[0] = origin[0] + (f32)((length - 1 - i) * 15);
        layout[1] = origin[1];
        layout[2] = (f32)frame->width * scale;
        layout[3] = (f32)frame->height * scale;
        bpTexSetQuadRect(&destination[i], layout);
    }
    for (; length < capacity; length++) {
        layout[0] = origin[0];
        layout[1] = origin[1];
        layout[2] = 0.0f;
        layout[3] = 0.0f;
        bpTexSetQuadRect(&destination[length], layout);
    }
}

// FUN_00209ba0
void bausSetDigitSprite(void* destination, s32 digit)
{
    void* texture;
    void* frame;

    texture = bpResGetTexture(1);
    frame = bpTexGetFrame(texture, digit + 0x2e);
    bpTexSetQuadFrame(destination, frame);
}

/*
 * The panel keeps a compact list of living battle units followed by one
 * 0x240-byte status slot per unit.  Keep the list construction in one place;
 * rendering and animation updates consume only these slots.
 */
// FUN_00209c00
RwRaster* bausGetDigitRaster(void)
{
    return bpTexGetFrameRaster(bpTexGetFrame(bpResGetTexture(1), 0x2e));
}

// Provisional name: only a scenario-selected table accessor (Answer/Journey); the reward table's meaning (equipment) comes from the tree's table names
// FUN_00209c40
const SflRewardEquipmentRow* sflRewardGetEquipmentRows(void)
{
    return datGetScenarioMode() ? sSflRewardEquipmentRowsAnswer : sSflRewardEquipmentRowsJourney;
}
// Provisional name: the tables (gSflRewardPaymentRowsJourney / gSflRewardPaymentRowsAnswer): 'Payment' comes from the data proposal, not from a reader of the columns
// FUN_00209c80
const SflRewardPaymentRow* sflRewardGetPaymentRows(void)
{
    return datGetScenarioMode() ? gSflRewardPaymentRowsAnswer : gSflRewardPaymentRowsJourney;
}

// Provisional name: accessor of the Answer/Journey stat reward rows; meaning from the tree's table names
// FUN_00209cc0
const SflRewardStatRow* sflRewardGetStatRows(void)
{
    return datGetScenarioMode() ? sSflRewardStatRowsAnswer : sSflRewardStatRowsJourney;
}

// Provisional name: accessor of the Answer/Journey condition reward rows; meaning from the tree's table names
// FUN_00209d00
const SflRewardConditionRow* sflRewardGetConditionRows(void)
{
    return datGetScenarioMode() ? sSflRewardConditionRowsAnswer : sSflRewardConditionRowsJourney;
}
