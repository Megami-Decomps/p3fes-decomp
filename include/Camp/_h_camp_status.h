#ifndef _H_CAMP_STATUS_H
#define _H_CAMP_STATUS_H
#include "Utils.h"
#include "Camp/h_camp.h"
#include "Main/Battle/Data/datPersonaTypes.h"

typedef struct KwlnTask KwlnTask;

/* The two-float pair is declared once, in Camp/h_camp.h; this is its older name. */
typedef CampPair CampVec2;

// Work of the "H_CampPcStatusRoot" task (h_campStatusUpdatePcStatusRootTask).
typedef struct CampStatusRootWork
{
    s32 state;                 // 0x00
    s32 selectedScreen;        // 0x04
    s32 timer;                 // 0x08
    s32 command;               // 0x0c
    s32 alpha;                 // 0x10
    KwlnTask* child;           // 0x14
    s32 transitionTimer;       // 0x18
    s32 inputResult;           // 0x1c
    s32 unused20;              // 0x20
} CampStatusRootWork;          // size 0x24

struct HCdvd;
struct MaestroBlobNode;

/* Work of H_CampSoubi1Draw, shared by its creator, update, draw and destroy callbacks. */
typedef struct CampEquipDrawWork
{
    struct HCdvd* cdvd;                   /* 0x00 */
    u32 state;                            /* 0x04 */
    CampPair position;                    /* 0x08 */
    u8 pad_10[2];                          /* 0x10 */
    s16 pcId;                             /* 0x12 */
    u32 enabled;                          /* 0x14 */
    u32 ready;                            /* 0x18 */
    s16 selectedCategory;                 /* 0x1c */
    u8 pad_1e[2];                          /* 0x1e */
    s32 selectedEntry;                    /* 0x20 */
    s32 firstVisibleEntry;                /* 0x24 */
    u16 inventorySlots[300];              /* 0x28 */
    u8 inventoryScratch[0x2c];            /* 0x280: unused secondary argument to the list builder */
    s32 entryCount;                       /* 0x2ac */
    struct MaestroBlobNode* equipmentAtlas; /* 0x2b0 */
    struct MaestroBlobNode* effectAtlas;   /* 0x2b4 */
    struct CampMenuDrawItem* mainRecords;  /* 0x2b8 */
    struct CampMenuDrawItem* subRecords;   /* 0x2bc */
    struct CampMenuDrawItem* banner;       /* 0x2c0 */
} CampEquipDrawWork;
typedef char CampEquipDrawWorkSizeCheck[(sizeof(CampEquipDrawWork) == 0x2c4) ? 1 : -1];

typedef struct CampMainDrawItem CampMainDrawItem;

/* The 0x44-byte Camp list-renderer record. Transition setup writes the
 * interpolation fields; the draw callbacks consume the settled fields. */
struct CampMainDrawItem
{
    u32 owner;             /* 0x00 */
    u32 active;            /* 0x04 */
    void* resource0;       /* 0x08 */
    void* resource1;       /* 0x0c */
    void* resource2;       /* 0x10 */
    void* resource3;       /* 0x14 */
    u32 progress;          /* 0x18 */
    u32 startFrame;        /* 0x1c */
    u32 endFrame;          /* 0x20 */
    f32 spriteScale;       /* 0x24 */
    f32 startX;            /* 0x28 */
    f32 startY;            /* 0x2c */
    f32 scrollX;           /* 0x30 */
    f32 scrollY;           /* 0x34 */
    CampVec2 position;     /* 0x38: settled draw position */
    u32 alpha;             /* 0x40 */
};
typedef char CampMainDrawItemSizeCheck[(sizeof(CampMainDrawItem) == 0x44) ? 1 : -1];

// Work of the "H_CampStatusPersonaDraw" task (h_campStatusUpdatePersonaDrawTask).
typedef struct CampStatusPersonaDrawWork
{
    u32 state;                         // 0x00
    s32 selected;                      // 0x04
    s32 detailFrame;                   // 0x08
    s32 previous;                      // 0x0c
    CampVec2 position;                 // 0x10
    u16 mode;                          // 0x18
    u16 personaIds[12];                // 0x1a
    s16 heroPersonaIdx[12];            // 0x32
    s16 personaCount;                   // 0x4a
    u32 ready;                         // 0x4c
    struct HCdvd* cdvd;                // 0x50
    KwlnTask* child;                    // 0x54
    struct MaestroBlobNode* resources[3]; // 0x58
    CampMainDrawItem* listSprites;      // 0x64
    CampMainDrawItem* detailSprites;    // 0x68
} CampStatusPersonaDrawWork;
typedef char CampStatusPersonaDrawWorkSizeCheck[(sizeof(CampStatusPersonaDrawWork) == 0x6c) ? 1 : -1];

/* The facility status draws pass the block and its embedded Persona separately:
 * 003CCE90/003CCE94 pass +0x1c and +0x20 of the screen work to 00133460.
 * The Camp stat drawers read the five bonus bytes at +0x38. */
typedef struct CampStatPreview
{
    u8 pad_00[4];                // 0x00
    DatPersonaWork persona;      // 0x04
    u8 bonuses[PERSONA_STAT_MAX]; // 0x38
    u8 pad_3d;                   // 0x3d
    u16 inheritedSkills[PERSONA_MAX_SKILLS]; // 0x3e. Skills the Persona has beyond its base, 0 for none
    u8 pad_4e[2];                // 0x4e
    s32 bonusExperience;         // 0x50
} CampStatPreview;
typedef char CampStatPreviewSizeCheck[(sizeof(CampStatPreview) == 0x54) ? 1 : -1];

void* h_campStatusUpdatePcStatusRootTask(KwlnTask* task);
void h_campStatusDrawScreen(CampVec2 position, CampVec2 otherPosition,
                            f32 alpha, s16 pcId, s32 mode,
                            s32 phase, s32 fade);
void h_campStatusDrawHp(CampVec2 position, f32 depth, s32 pcId,
                        s32 barOffset, s32 fade);
void h_campStatusDrawSp(CampVec2 position, f32 depth, s32 pcId,
                        s32 barOffset, s32 fade);
void h_campStatusDrawPhysicalCondition(CampVec2 position, f32 alpha,
                                        s16 pcId, s32 fade);
void h_campStatusDrawBadStatus(CampVec2 position, f32 depth, s16 pcId,
                               s32 fade);
void h_campStatusDrawStatusTransition(CampVec2 position, f32 alpha,
                                      s16 pcId, s32 phase);
void h_campStatusDrawStatus(CampVec2 position, CampVec2 unused,
                            f32 alpha, s16 pcId, s32 fade);
void h_campStatusDrawTransition(CampVec2 position, f32 scale, DatPersonaWork* persona, s32 frame);
void h_campStatusDrawEntering(CampVec2 position, f32 scale, void* personaData, s32 frame);
void h_campStatusDrawSteady(CampVec2 position, f32 scale, void* personaData, s32 alpha);
void h_campStatusDrawStatBarsPanel(CampVec2 position, f32 scale, DatPersonaWork* persona,
                  s32 alpha);
void h_campStatusDrawPersonaStatPanel(CampVec2 position, f32 depth, const CampStatPreview* preview,
                  DatPersonaWork* persona, s32 alpha);
void h_campStatusDrawPersonaStatPanelNoValues(CampVec2 position, f32 depth, void* unused,
                  DatPersonaWork* persona, s32 alpha);
void h_campStatusDrawPersonaSkillPanel(CampVec2 position, f32 scale, const CampStatPreview* preview,
                  DatPersonaWork* persona, s32 alpha);
#endif