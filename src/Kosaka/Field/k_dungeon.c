#include "Kosaka/Field/k_dungeon.h"
#include "Main/datAuxData.h"
#include "Kosaka/Field/k_fldObject.h"
#include "include_asm.h"
#include "Kosaka/k_data.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/g_data.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Graphics/Model/mdlManager.h"
#include "rw/rwplcore.h"
#include "temporary.h"
#include "h_cdvd.h"
#include "Main/admini.h"
#include "Kosaka/k_sequence.h"
#include "Kosaka/Field/k_unit.h"
#include "Script/scrTraceCode.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/k_misc.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwln.h"
#include "Yajima/y_stparts.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/Field/k_majorIds.h"
#include "g_flags.h"
#include "Kosaka/Field/k_minorIds.h"



KwlnTask* gDungeonTask; // 007ce268. NULL when not in tartarus. Task name = "automatic dungeon"
Model* gDungeonTpMdl;   // 007ce280. FOBJ000.RMD, model for the teleport pad. Maybe a cache ?

#define DUNGEON_GET_WORK() ((FldDungeon*)gDungeonTask->workData)

static HCdvd* sDngBtlEffectCdvd; // 007ce258. field/btl_effect/btl_eff.pac

/* The floors of the Journey on which K_FldDungeon_UpdateTask shows the block title (Y_StParts_CreateStratumPartsProcTask) when the floor is entered:
 * 2 (Thebel), 17, 65, 115, 165 and 215 (decimal; 0x11, 0x41, 0x73, 0xa5, 0xd7), the first floor of each Tartarus block. Medium (w4-kfld, reviewed):
 * the code shows the table and its use, the block starts are the guides' (Megami Tensei Wiki, Tartarus: https://megamitensei.fandom.com/wiki/Tartarus;
 * Thebel 2F-16F: https://www.thegamer.com/persona-3-portable-p3p-tartarus-overview-guide) and agree with the BGM floor ranges of
 * K_FldFrame_StartFieldBgm (0x11, 0x41, 0x73, 0xa5, 0xd7). */
static const u32 sDungeonStratumFloors[6] = // 006833c0
{
    2, 0x11, 0x41, 0x73, 0xa5, 0xd7,
};

HCdvd* K_FldDungeon_RequestScript(void);
void K_FldDungeon_DestroyScrMemory(void);
u32 K_FldDungeon_CreateScrMemory(HCdvd* scrCdvd);

s32 K_FldDungeon_RollFloorEffect(FldDungeonFloorData* floorData);
u32 K_FldDungeon_CreateBattleEffectTasks(void);
u32 K_FldDungeon_AreBattleEffectTasksLoaded(void);
void K_FldDungeon_DestroyBattleEffectTasks(void);
KwlnTask* K_Field_CreateRootTask(KwlnTask* parentTask, u16 majorId, u16 minorId, u16 entryId,
                         s16 fieldVariant, s16 altMinorId, u32 flags, u8 minOccupiedCells, u8 maxOccupiedCells,
                         s16 teleportChance, s32 eventId, s32 variantId, s32 subVariantId,
                         s32 useAllocatedTables);
void K_Field_SetFadeInHold(KwlnTask* fldRootTask, u32 hold);

extern void K_FldUnit_DestroyPcBadstatTasks(void);
static s32 sDungeonHeroGridX; // 007ce250. Grid column of the hero's collision controller, stored every update; the centre column of the visible-cell loop
static s32 sDungeonHeroGridZ; // 007ce254. Grid row of the hero's collision controller (same store)
extern f32 K_FldFrame_CtlGetSphereCollisRadius(KwlnTask* collisCtlTask);


typedef struct
{
    u32 state;
    u8 unkData[0x200];
    KwlnTask* collisionTask;
    u8 pad_0208[4];
} TransWallCtlWork;
// 20 bytes. Task data of the fade task of a ResrcModelFld
typedef struct DungeonModelFadeWork
{
    s32 state;                 // 0x00
    ResrcModelFld* modelFld;   // 0x04
    s32 frames;                // 0x08
    f32 goal;                  // 0x0c. Target alpha (0-255)
    u32 pad_0010;               // 0x10. Allocation is 0x14 bytes
} DungeonModelFadeWork;
typedef char DungeonModelFadeWorkSizeCheck[(sizeof(DungeonModelFadeWork) == 0x14) ? 1 : -1];
extern void K_FldDungeon_DestroyTransWallCtlTask(KwlnTask* transWallTask);
extern void K_FldUnit_SuspendThinkTasks(void);
// 28 bytes. Payload of adminiChangeSeq(ADMINI_SEQ_FIELD): the field map to enter (K_Seq_CallField); same layout as CalendarFieldSequenceData (datCalendar.c) and ComuFieldSeqReq (comuTimerSequence.h)
typedef struct
{
    u16 majorId; // 0x00. Field major id (K_Seq_CallField reads it as K_Field_CreateRootTask's majorId)
    u16 minorId; // 0x02. Field minor id
    u16 entryId; // 0x04. Entry marker the party arrives at (script parameter 2; K_Seq_CallField hands it on as K_Field_CreateRootTask's entryId)
    u16 fieldVariant;
    u16 altMinorId; // 0x08. Alternate minor id (script parameter 3; the field root derives it when 0)
    u8 unused0a[0x12];
} FieldSequenceData;
typedef struct
{
    u8 unkData[0x0c];
    u32 eventId; // 0x0c. Event id: the event reader's eventId (SeqField2.eventId in k_sequence.c)
    u32 variantId; // 0x10. Variant id: the event reader's variantId
    u32 subVariantId; // 0x14. The event reader's sub-variant id
    u32 unused0018;                       // 0x0018. unused: filled whole by file-record, never read
} SocialLinkSequenceData;
#include "Kosaka/Field/k_event.h"
#include "rw/rprandom.h"
extern const char sKDungeonSourceFile[];
extern u32 K_Scene_IsBossFloor(void);
u32 gDungeonSequenceFlag;       // 007ce26c
static u32 sDungeonGenerationAttempts; // 007ce260
static u32 sDungeonGenerationFailed;   // 007ce264
static u32 sDungeonRoomCounter;         // 007ce25c
extern void K_Fldrc_RequestFldPac(s16 majorId, s16 minorId);
extern void K_FldUnit_DestroyPcMdl(s32 unitId);
extern void MT_Scene_Load(s32 majorId, s32 minorId);
extern s32 K_FldFrame_CtlGetXGrid(KwlnTask* collisCtlTask);
extern s32 K_FldFrame_CtlGetZGrid(KwlnTask* collisCtlTask);
extern u32 K_FldDungeon_CreateBattleEffectTasks(void);
extern u32 K_FldDungeon_AreBattleEffectTasksLoaded(void);
extern void K_FldUnit_ShowPcModels(void);
extern void K_FldCamera_ApplySceneCameraResource(void);
extern void K_FldDungeon_PlaceTeleportPad(void);
extern void K_FldUnit_RebuildEventGrid(void);
void K_FldDungeon_BuildCellRoom(u16 patternId, u16 x, u16 y);

void* K_FldDungeon_UpdateAtomicFadeCtlTask(KwlnTask* task);
void K_FldDungeon_DestroyAtomicFadeCtlTask(KwlnTask* task);

#pragma push
#pragma opt_loop_invariants on
/* measured: K_FldDungeon_PlacePattern nd 156/159 -> 156/156, 0 edit instructions with opt_loop_invariants (row pointer without the header, index-first cell address) */
// FUN_001bb090
void K_FldDungeon_PlacePattern(const DungeonPattern* pattern, u16 x, u16 y, s16 direction)
{
    s32 startX;
    s32 startY;
    s32 row;
    s32 col;

    if (x + pattern->width - 1 >= 0x10) {
        K_Assert(sKDungeonSourceFile, 0x106);
    }
    if (y + pattern->height - 1 >= 0x10) {
        K_Assert(sKDungeonSourceFile, 0x107);
    }
    K_Field_Get()->dungeonCells[y][x].placed = 1;
    startX = x;
    startY = y;
    for (row = 0; row < pattern->height; row++) {
        for (col = 0; col < pattern->width; col++) {
            if (K_Field_Get()->dungeonCells[startY + row][startX + col].occupied == 0) {
                K_Field_Get()->dungeonCells[startY + row][startX + col].occupied = 1;
                K_Field_Get()->dungeonCells[startY + row][startX + col].connections = pattern->cells[row][col].connections;
                K_Field_Get()->dungeonCells[startY + row][startX + col].width = pattern->width;
                K_Field_Get()->dungeonCells[startY + row][startX + col].height = pattern->height;
                K_Field_Get()->dungeonCells[startY + row][startX + col].patternId = pattern->patternId;
                K_Field_Get()->dungeonCells[startY + row][startX + col].direction = direction;
                K_Field_Get()->dungeonCells[startY + row][startX + col].elevation = pattern->elevation;
                K_Field_Get()->dungeonCells[startY + row][startX + col].roomId = sDungeonRoomCounter;
            } else {
                K_Assert(sKDungeonSourceFile, 0x124);
            }
        }
    }
    sDungeonRoomCounter++;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* measured: K_FldDungeon_BuildCellRoom edit instructions 569 -> 0 with opt_loop_invariants + opt_lifetimes (hoisted cell addresses; j and k are reused as the light and vertex counters, which orders the spill slots) */
// FUN_001bb300
void K_FldDungeon_BuildCellRoom(u16 patternId, u16 x, u16 y)
{
    RwV3d origin;
    RwV3d axis = { 0.0f, 1.0f, 0.0f };
    RwV3d altPos;
    RwV3d extraPos;
    RwV3d extendedPos;
    u16 lampIds[4];
    RwV3d latePos;
    s32 j;
    FldrcRes* room;
    f32 angle;
    HbnPoint* point;
    s32 k;
    HbnLight* light;
    u16 resId;
    HbnHeader* header;
    Resrc* cellRes;
    RwMatrix* matrix;
    u32 i;
    ResrcFldHit* hit;

    if (K_Field_Get()->dungeonCells[y][x].occupied != 0 && K_Field_Get()->dungeonCells[y][x].placed != 0)
    {
        if (x + K_Field_Get()->dungeonCells[y][x].width - 1 >= 0x10)
        {
            K_Assert(sKDungeonSourceFile, 0x139);
        }
        if (y + K_Field_Get()->dungeonCells[y][x].height - 1 >= 0x10)
        {
            K_Assert(sKDungeonSourceFile, 0x13a);
        }
        origin.x = (f32)x * 800.0f + (f32)(K_Field_Get()->dungeonCells[y][x].width - 1) * 400.0f;
        origin.y = 300.0f * (f32)K_Field_Get()->dungeonCells[y][x].elevation;
        origin.z = (f32)y * 800.0f + (f32)(K_Field_Get()->dungeonCells[y][x].height - 1) * 400.0f;
        room = FldRc_CloneRoom(K_Field_Get()->rcRes[K_Field_Get()->dungeonCells[y][x].patternId], &origin,
                            (K_Field_Get()->dungeonCells[y][x].direction + 2) % 4);
        resId = MT_Scene_CreateResFld(patternId, room);
        cellRes = MT_Scene_GetRes(resId);
        SceneDraw_SetResVisible(resId, 1);
        K_Scene_SetDefaultFieldLight();
        for (j = 0; j < K_Field_Get()->dungeonCells[y][x].height; j++)
        {
            for (k = 0; k < K_Field_Get()->dungeonCells[y][x].width; k++)
            {
                K_Field_Get()->dungeonCells[y + j][x + k].resourceId = resId;
            }
        }
        for (i = 0; i < room->modelCount; i++)
        {
            if (room->models[i].type == 0)
            {
                resId = MT_Scene_CreateResModelFld(K_Misc_FindNextFreeResId(RESRC_TYPE_MODELFLD), room->models[i].mdl);
                ((ResrcModelFld*)MT_Scene_GetRes(resId))->cellResource = cellRes;
            }
            else if (room->models[i].type == 1)
            {
                resId = MT_Scene_CreateResType11(K_Misc_FindNextFreeResId(RESRC_TYPE_11), room->models[i].effect);
                ((ResrcModelFld*)MT_Scene_GetRes(resId))->cellResource = cellRes;
            }
            SceneDraw_SetResVisible(resId, 1);
        }
        room->modelCount = 0;
        if (K_Field_Get()->rcRes[K_Field_Get()->dungeonCells[y][x].patternId]->hbnBuffer != NULL)
        {
            matrix = RwMatrixCreate();
            header = K_Field_Get()->rcRes[K_Field_Get()->dungeonCells[y][x].patternId]->hbnBuffer;
            if (header->version == 0x10000)
            {
                light = (HbnLight*)&header->pointExtendedCount;
            }
            else if (header->version == 0x10001)
            {
                light = (HbnLight*)&header->lightExtendedCount;
            }
            else if (header->version == 0x10002)
            {
                light = (HbnLight*)&header->pointLateCount;
            }
            else
            {
                light = (HbnLight*)(header + 1);
            }
            j = 0;
            while (j < header->lightCount)
            {
                if (K_Scene_IsRandomDungeonFloor() == 1)
                {
                    resId = MT_Scene_CreateResFldHit(light->id & 0x3ff, &light->position, light->first, light->second, light->third,
                                         light->color);
                    hit = (ResrcFldHit*)MT_Scene_GetRes(resId);
                    K_BuildRotatedXzQuad(hit->vertices, &hit->center, hit->quadParams[0], hit->quadParams[1], hit->quadParams[2]);
                    for (k = 0; k < 4; k++)
                    {
                        angle = 90.0f * (f32)((K_Field_Get()->dungeonCells[y][x].direction + 2) % 4);
                        RwMatrixSetIdentity(matrix);
                        RwMatrixRotate(matrix, &axis, angle, rwCOMBINEPOSTCONCAT);
                        RwV3dTransformPoint(&hit->vertices[k], &hit->vertices[k], matrix);
                        hit->vertices[k].x += origin.x;
                        hit->vertices[k].y += origin.y;
                        hit->vertices[k].z += origin.z;
                    }
                }
                j++;
                light++;
            }
            point = (HbnPoint*)light;
            i = 0;
            while (i < header->pointCount)
            {
                i++;
                point++;
            }
            i = 0;
            while (i < header->pointAltCount)
            {
                if (K_Scene_IsRandomDungeonFloor() == 1)
                {
                    altPos = point->position;
                    angle = 90.0f * (f32)((K_Field_Get()->dungeonCells[y][x].direction + 2) % 4);
                    RwMatrixSetIdentity(matrix);
                    RwMatrixRotate(matrix, &axis, angle, rwCOMBINEPOSTCONCAT);
                    RwV3dTransformPoint(&altPos, &altPos, matrix);
                    altPos.x += origin.x;
                    altPos.y += origin.y;
                    altPos.z += origin.z;
                    angle += point->radius;
                    while (angle > 360.0f)
                    {
                        angle -= 360.0f;
                    }
                    MT_Scene_CreateResType15(K_Misc_FindNextFreeResId(RESRC_TYPE_15), &altPos, angle);
                }
                i++;
                point++;
            }
            i = 0;
            while (i < header->pointExtraCount)
            {
                if (K_Scene_IsRandomDungeonFloor() == 1)
                {
                    extraPos = point->position;
                    angle = 90.0f * (f32)((K_Field_Get()->dungeonCells[y][x].direction + 2) % 4);
                    RwMatrixSetIdentity(matrix);
                    RwMatrixRotate(matrix, &axis, angle, rwCOMBINEPOSTCONCAT);
                    RwV3dTransformPoint(&extraPos, &extraPos, matrix);
                    extraPos.x += origin.x;
                    extraPos.y += origin.y;
                    extraPos.z += origin.z;
                    angle += point->radius;
                    while (angle > 360.0f)
                    {
                        angle -= 360.0f;
                    }
                    MT_Scene_CreateResType16(K_Misc_FindNextFreeResId(RESRC_TYPE_16), &extraPos, angle);
                }
                i++;
                point++;
            }
            if (header->version > 0x10000)
            {
                i = 0;
                while (i < header->pointExtendedCount)
                {
                    if (K_Scene_IsRandomDungeonFloor() == 1)
                    {
                        extendedPos = point->position;
                        angle = 90.0f * (f32)((K_Field_Get()->dungeonCells[y][x].direction + 2) % 4);
                        RwMatrixSetIdentity(matrix);
                        RwMatrixRotate(matrix, &axis, angle, rwCOMBINEPOSTCONCAT);
                        RwV3dTransformPoint(&extendedPos, &extendedPos, matrix);
                        extendedPos.x += origin.x;
                        extendedPos.y += origin.y;
                        extendedPos.z += origin.z;
                        angle += point->radius;
                        while (angle > 360.0f)
                        {
                            angle -= 360.0f;
                        }
                        MT_Scene_CreateResType17(K_Misc_FindNextFreeResId(RESRC_TYPE_17), &extendedPos, angle);
                    }
                    i++;
                    point++;
                }
            }
            if (header->version > 0x10001)
            {
                light = (HbnLight*)point;
                light += header->lightExtendedCount;
                point = (HbnPoint*)light;
            }
            if (header->version > 0x10002)
            {
                if (header->pointLateCount > 4)
                {
                    K_Assert(sKDungeonSourceFile, 0x212);
                }
                i = 0;
                while (i < header->pointLateCount)
                {
                    latePos = point->position;
                    angle = 90.0f * (f32)((K_Field_Get()->dungeonCells[y][x].direction + 2) % 4);
                    RwMatrixSetIdentity(matrix);
                    RwMatrixRotate(matrix, &axis, angle, rwCOMBINEPOSTCONCAT);
                    RwV3dTransformPoint(&latePos, &latePos, matrix);
                    latePos.x += origin.x;
                    latePos.y += origin.y;
                    latePos.z += origin.z;
                    angle += point->radius;
                    while (angle > 360.0f)
                    {
                        angle -= 360.0f;
                    }
                    lampIds[i] = K_Misc_FindNextFreeResId(RESRC_TYPE_18);
                    MT_Scene_CreateResType18(lampIds[i], &latePos, angle);
                    i++;
                    point++;
                }
                if (header->pointLateCount == 1)
                {
                    K_Field_Get()->dungeonCells[y][x].markerId = lampIds[0];
                }
                else if (header->pointLateCount == 3)
                {
                    switch (K_Field_Get()->dungeonCells[y][x].direction)
                    {
                        case 0:
                            K_Field_Get()->dungeonCells[y][x].markerId = -1;
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = lampIds[0];
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = lampIds[1];
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = lampIds[2];
                            break;
                        case 1:
                            K_Field_Get()->dungeonCells[y][x].markerId = lampIds[0];
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = lampIds[2];
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = -1;
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = lampIds[1];
                            break;
                        case 2:
                            K_Field_Get()->dungeonCells[y][x].markerId = lampIds[2];
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = lampIds[1];
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = lampIds[0];
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = -1;
                            break;
                        case 3:
                            K_Field_Get()->dungeonCells[y][x].markerId = lampIds[1];
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = -1;
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = lampIds[2];
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = lampIds[0];
                            break;
                    }
                }
                else if (header->pointLateCount == 4)
                {
                    switch (K_Field_Get()->dungeonCells[y][x].direction)
                    {
                        case 0:
                            K_Field_Get()->dungeonCells[y][x].markerId = lampIds[0];
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = lampIds[1];
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = lampIds[2];
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = lampIds[3];
                            break;
                        case 1:
                            K_Field_Get()->dungeonCells[y][x].markerId = lampIds[1];
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = lampIds[3];
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = lampIds[0];
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = lampIds[2];
                            break;
                        case 2:
                            K_Field_Get()->dungeonCells[y][x].markerId = lampIds[3];
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = lampIds[2];
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = lampIds[1];
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = lampIds[0];
                            break;
                        case 3:
                            K_Field_Get()->dungeonCells[y][x].markerId = lampIds[2];
                            K_Field_Get()->dungeonCells[y][x + 1].markerId = lampIds[0];
                            K_Field_Get()->dungeonCells[y + 1][x].markerId = lampIds[3];
                            K_Field_Get()->dungeonCells[y + 1][x + 1].markerId = lampIds[1];
                            break;
                    }
                }
            }
            RwMatrixDestroy(matrix);
        }
    }
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
/* measured: K_FldDungeon_FindPatternPlacement fnalign edit instructions 152 -> 0 with opt_loop_invariants (hoists the row base and the shifted row index of the check loops).
 * The search is two phases as in retail: the first free placement (an occupied cell is a multi-level continue to the ix tail, a free
 * area jumps to the check block after both loops), then the door/neighbour checks with running cursors. */
// FUN_001BC630
u32 K_FldDungeon_FindPatternPlacement(const DungeonPattern* pattern, s32* x, s32* y)
{
    s32 row;
    s32 col;
    s32 startY;
    s32 placeY;
    s32 startX;
    s32 cursorX;
    s32 tileRow;
    s32 tileCol;
    s32 iy;
    s32 ix;

    iy = 0;
    startY = *y;
    while (iy < pattern->height) {
        ix = 0;
        startX = *x;
        while (ix < pattern->width) {
            for (row = 0; row < pattern->height; row++) {
                for (col = 0; col < pattern->width; col++) {
                    if (K_Field_Get()->dungeonCells[startY + row][startX + col].occupied != 0) {
                        goto blocked; /* direct jump: retail 0x001BC6C8 -> 0x001BC700 (the ix tail, a multi-level continue); b210 does not thread (tools/jump_thread_lab.py); structured forms measured: area-free flag + break 43 edits, flag + goto found 19, inline predicate + goto found 33 */
                    }
                }
            }
            goto found; /* direct jump: retail 0x001BC6F8 -> 0x001BC73C (the check block after both search loops); b210 does not thread (tools/jump_thread_lab.py); structured forms measured: as above */
        blocked:
            ix++;
            startX--;
        }
        iy++;
        startY--;
    }
    return false;
found:
    placeY = startY;
    tileRow = 0;
    while (tileRow < pattern->height) {
        tileCol = 0;
        cursorX = startX;
        while (tileCol < pattern->width) {
            if (startY == 0xe && (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_DOWN)) {
                return false;
            }
            if (startY == 1 && (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_UP)) {
                return false;
            }
            if (cursorX == 0xe && (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_RIGHT)) {
                return false;
            }
            if (cursorX == 1 && (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_LEFT)) {
                return false;
            }
            if (K_Field_Get()->dungeonCells[startY - 1][cursorX].occupied != 0) {
                if (K_Field_Get()->dungeonCells[startY - 1][cursorX].connections & DUNGEON_CELL_DOOR_DOWN) {
                    if (!(pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_UP)) {
                        return false;
                    }
                } else if (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_UP) {
                    return false;
                }
            }
            if (K_Field_Get()->dungeonCells[startY][cursorX - 1].occupied != 0) {
                if (K_Field_Get()->dungeonCells[startY][cursorX - 1].connections & DUNGEON_CELL_DOOR_RIGHT) {
                    if (!(pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_LEFT)) {
                        return false;
                    }
                } else if (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_LEFT) {
                    return false;
                }
            }
            if (K_Field_Get()->dungeonCells[startY + 1][cursorX].occupied != 0) {
                if (K_Field_Get()->dungeonCells[startY + 1][cursorX].connections & DUNGEON_CELL_DOOR_UP) {
                    if (!(pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_DOWN)) {
                        return false;
                    }
                } else if (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_DOWN) {
                    return false;
                }
            }
            if (K_Field_Get()->dungeonCells[startY][cursorX + 1].occupied != 0) {
                if (K_Field_Get()->dungeonCells[startY][cursorX + 1].connections & DUNGEON_CELL_DOOR_LEFT) {
                    if (!(pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_RIGHT)) {
                        return false;
                    }
                } else if (pattern->cells[tileRow][tileCol].connections & DUNGEON_CELL_DOOR_RIGHT) {
                    return false;
                }
            }
            tileCol++;
            cursorX++;
        }
        tileRow++;
        startY++;
    }
    *x = startX;
    *y = placeY;
    return true;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* measured: K_FldDungeon_PlaceRoomsFrom nd 348 -> 0 with opt_loop_invariants + opt_lifetimes and the template index reused as the side counter (a second web numbered after the cell sums) */
static const DungeonPattern sDungeonPatternsJourney[9][10] = // 0067f720
{
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 0, 34, 0 }, { 33, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 0, 34, 0 }, { 33, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 0, 34, 0 }, { 33, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
};

static const DungeonPattern sDungeonPatternsAnswer[9][10] = // 00681560
{
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 0, 34, 0 }, { 33, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 0, 34, 0 }, { 33, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 0, 34, 0 }, { 33, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
    {
        { -1, 1, 1, 0, { 0 }, { 0 } },
        { 0, 1, 1, 0, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 1, 1, 1, 0, { { 2, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 2, 1, 1, 0, { { 3, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 3, 1, 1, 0, { { 4, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 4, 1, 1, 0, { { 5, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } },
        { 5, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 6, 2, 2, 0, { { 10, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
        { 7, 2, 2, 0, { { 30, 8, 0 }, { 7, 27, 0 }, { 0, 0, 0 } }, { 0 } },
        { 8, 2, 2, 0, { { 9, 8, 0 }, { 7, 6, 0 }, { 0, 0, 0 } }, { 0 } },
    },
};

/* Recursive room placement of the random floor generator: at the target cell it places the end pattern; elsewhere it
 * draws random patterns and rotations (up to 10,000 tries), requires the entry pattern with at most one door on the
 * start cell, lets K_FldDungeon_FindPatternPlacement pick the cell, places it and marks its open neighbours before
 * recursing on the exits. */
// FUN_001bcac0
void K_FldDungeon_PlaceRoomsFrom(u32 patternId, u32 x, u32 y, u32 fromX, u32 fromY)
{
    DungeonPattern pattern;
    s32 placeX;
    s32 placeY;
    s64 rotation;
    u32 i;
    s32 doors;
    u32 row;
    u32 col;

    if (K_Field_Get()->dungeonCells[y][x].occupied == 0 && sDungeonGenerationFailed != 1)
    {
        if (x == 0 || x == 0xf || y == 0 || y == 0xf)
        {
            return;
        }
        if (x == K_Field_Get()->dungeonTargetX && y == K_Field_Get()->dungeonTargetY)
        {
            if (datGetScenarioMode() == 0)
            {
                pattern = sDungeonPatternsJourney[patternId][9];
            }
            else
            {
                pattern = sDungeonPatternsAnswer[patternId][9];
            }
            K_FldDungeon_RotatePattern(&pattern, 1 << K_Field_Get()->dungeonTargetDirection);
            K_FldDungeon_PlacePattern(&pattern, x, y, K_Field_Get()->dungeonTargetDirection);
        }
        else
        {
            sDungeonGenerationAttempts = 0;
            for (;;)
            {
                sDungeonGenerationAttempts++;
                if (sDungeonGenerationAttempts > 10000)
                {
                    sDungeonGenerationFailed = 1;
                    return;
                }
                if (x == K_Field_Get()->dungeonStartX && y == K_Field_Get()->dungeonStartY)
                {
                    doors = 0;
                    if (K_Field_Get()->dungeonCells[y - 1][x].occupied != 0 &&
                        (K_Field_Get()->dungeonCells[y - 1][x].connections & DUNGEON_CELL_DOOR_DOWN))
                    {
                        doors++;
                    }
                    if (K_Field_Get()->dungeonCells[y][x - 1].occupied != 0 &&
                        (K_Field_Get()->dungeonCells[y][x - 1].connections & DUNGEON_CELL_DOOR_RIGHT))
                    {
                        doors++;
                    }
                    if (K_Field_Get()->dungeonCells[y + 1][x].occupied != 0 &&
                        (K_Field_Get()->dungeonCells[y + 1][x].connections & DUNGEON_CELL_DOOR_UP))
                    {
                        doors++;
                    }
                    if (K_Field_Get()->dungeonCells[y][x + 1].occupied != 0 &&
                        (K_Field_Get()->dungeonCells[y][x + 1].connections & DUNGEON_CELL_DOOR_LEFT))
                    {
                        doors++;
                    }
                    if (doors >= 2)
                    {
                        continue;
                    }
                    i = 5;
                    rotation = RpRandom() & 3;
                }
                else
                {
                    i = (RpRandom() & 7) + 1;
                    rotation = RpRandom() & 3;
                    if ((i == DUNGEON_PATTERN_SLOT_THREE_WAY || i == DUNGEON_PATTERN_SLOT_FOUR_WAY) &&
                        K_Field_Get()->dungeonCells[fromY][fromX].occupied != 0 &&
                        (K_Field_Get()->dungeonCells[fromY][fromX].patternId == 1 ||
                         K_Field_Get()->dungeonCells[fromY][fromX].patternId == DUNGEON_CELL_PATTERN_FOUR_WAY))
                    {
                        continue;
                    }
                }
                if (datGetScenarioMode() == 0)
                {
                    pattern = sDungeonPatternsJourney[patternId][i];
                }
                else
                {
                    pattern = sDungeonPatternsAnswer[patternId][i];
                }
                K_FldDungeon_RotatePattern(&pattern, 1 << rotation);
                placeX = x;
                placeY = y;
                if (K_FldDungeon_FindPatternPlacement(&pattern, &placeX, &placeY) != 1)
                {
                    continue;
                }
                K_FldDungeon_PlacePattern(&pattern, placeX, placeY, rotation);
                x = placeX;
                y = placeY;
                if (!(K_Field_Get()->flags38 & FIELD_FLAG_SKIP_ROOM_MARGIN))
                {
                    for (row = 0; row < pattern.height; row++)
                    {
                        for (col = 0; col < pattern.width; col++)
                        {
                            if (K_Field_Get()->dungeonCells[y + row - 1][x + col].occupied == 0 &&
                                !(K_Field_Get()->dungeonCells[y + row][x + col].connections & DUNGEON_CELL_DOOR_UP) &&
                                K_Field_Get()->dungeonCells[y + row - 1][x + col + 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row - 1][x + col - 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row - 2][x + col].occupied != 1)
                            {
                                K_Field_Get()->dungeonCells[y + row - 1][x + col].occupied = 2;
                            }
                            if (K_Field_Get()->dungeonCells[y + row][x + col - 1].occupied == 0 &&
                                !(K_Field_Get()->dungeonCells[y + row][x + col].connections & DUNGEON_CELL_DOOR_LEFT) &&
                                K_Field_Get()->dungeonCells[y + row - 1][x + col - 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row + 1][x + col - 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row][x + col - 2].occupied != 1)
                            {
                                K_Field_Get()->dungeonCells[y + row][x + col - 1].occupied = 2;
                            }
                            if (K_Field_Get()->dungeonCells[y + row + 1][x + col].occupied == 0 &&
                                !(K_Field_Get()->dungeonCells[y + row][x + col].connections & DUNGEON_CELL_DOOR_DOWN) &&
                                K_Field_Get()->dungeonCells[y + row + 1][x + col + 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row + 1][x + col - 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row + 2][x + col].occupied != 1)
                            {
                                K_Field_Get()->dungeonCells[y + row + 1][x + col].occupied = 2;
                            }
                            if (K_Field_Get()->dungeonCells[y + row][x + col + 1].occupied == 0 &&
                                !(K_Field_Get()->dungeonCells[y + row][x + col].connections & DUNGEON_CELL_DOOR_RIGHT) &&
                                K_Field_Get()->dungeonCells[y + row - 1][x + col + 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row + 1][x + col + 1].occupied != 1 &&
                                K_Field_Get()->dungeonCells[y + row][x + col + 2].occupied != 1)
                            {
                                K_Field_Get()->dungeonCells[y + row][x + col + 1].occupied = 2;
                            }
                        }
                    }
                }
                break;
            }
        }
        for (row = 0; row < pattern.height; row++)
        {
            for (col = 0; col < pattern.width; col++)
            {
                for (i = 0; i < 4; i++)
                {
                    if ((1 << (i + 4)) & K_Field_Get()->dungeonCells[y + row][x + col].connections)
                    {
                        switch (i)
                        {
                            case 0:
                                K_FldDungeon_PlaceRoomsFrom(patternId, x + col, y + row - 1, x + col, y + row);
                                break;
                            case 1:
                                K_FldDungeon_PlaceRoomsFrom(patternId, x + col - 1, y + row, x + col, y + row);
                                break;
                            case DUNGEON_DOOR_INDEX_DOWN:
                                K_FldDungeon_PlaceRoomsFrom(patternId, x + col, y + row + 1, x + col, y + row);
                                break;
                            case DUNGEON_DOOR_INDEX_RIGHT:
                                K_FldDungeon_PlaceRoomsFrom(patternId, x + col + 1, y + row, x + col, y + row);
                                break;
                        }
                    }
                }
            }
        }
    }
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* mode is ignored: retail's caller K_Fldrc_Init (001b10f0) passes a1 = 1 and this body never reads $a1. */
// FUN_001bd450
void K_FldDungeon_GenerateLayout(u32 patternId, u32 mode)
{
    u32 targetX;
    u32 column;
    u32 startY;
    u8 coord;
    u32 y;
    u32 startX;
    u8 direction;
    u32 currentY;
    s32 occupiedCells;
    u32 currentX;
    u32 targetY;
    u32 x;
    s32 deadEnds;
    u32 row;

    while (K_Field_Get()->dungeonCells[K_Field_Get()->dungeonStartY]
                                      [K_Field_Get()->dungeonStartX].occupied != 1 ||
           K_Field_Get()->dungeonCells[K_Field_Get()->dungeonStartY]
                                      [K_Field_Get()->dungeonStartX].patternId != DUNGEON_CELL_PATTERN_DEAD_END ||
           sDungeonGenerationFailed == 1) {
        sDungeonGenerationFailed = 0;
        sDungeonRoomCounter = 0;
        memset(K_Field_Get()->dungeonCells, 0, sizeof(K_Field_Get()->dungeonCells));
        for (x = 0; x < 16; x++) {
            K_Field_Get()->dungeonCells[0][x].occupied = 2;
            K_Field_Get()->dungeonCells[15][x].occupied = 2;
        }
        for (y = 0; y < 16; y++) {
            K_Field_Get()->dungeonCells[y][0].occupied = 2;
            K_Field_Get()->dungeonCells[y][15].occupied = 2;
        }

        /* the locals mirror the fields they initialise */
        startX = K_Field_Get()->dungeonStartX = 0;
        startY = K_Field_Get()->dungeonStartY = 0;
        while (K_Field_Get()->dungeonCells[startY][startX].occupied != 0) {
            coord = RpRandom() % 12 + 2;
            K_Field_Get()->dungeonStartX = coord;
            startX = coord;
            coord = RpRandom() % 12 + 2;
            K_Field_Get()->dungeonStartY = coord;
            startY = coord;
            direction = RpRandom() % 4;
            K_Field_Get()->dungeonStartDirection = direction;
        }
        targetX = K_Field_Get()->dungeonTargetX = 0;
        targetY = K_Field_Get()->dungeonTargetY = 0;
        while (K_Field_Get()->dungeonCells[targetY][targetX].occupied != 0 ||
               K_Field_Get()->dungeonCells[targetY][targetX + 1].occupied != 0 ||
               K_Field_Get()->dungeonCells[targetY + 1][targetX].occupied != 0 ||
               K_Field_Get()->dungeonCells[targetY + 1][targetX + 1].occupied != 0) {
            coord = RpRandom() % 11 + 2;
            K_Field_Get()->dungeonTargetX = coord;
            targetX = coord;
            coord = RpRandom() % 11 + 2;
            K_Field_Get()->dungeonTargetY = coord;
            targetY = coord;
            direction = RpRandom() % 4;
            K_Field_Get()->dungeonTargetDirection = direction;
        }
        currentX = K_Field_Get()->dungeonTargetX;
        currentY = K_Field_Get()->dungeonTargetY;
        K_FldDungeon_PlaceRoomsFrom(patternId, currentX, currentY, 0, 0);

        row = 0;
        occupiedCells = 0;
        deadEnds = 0;
        for (; row < 16; row++) {
            for (column = 0; column < 16; column++) {
                if (K_Field_Get()->dungeonCells[row][column].occupied == 1) {
                    occupiedCells++;
                }
                if (K_Field_Get()->dungeonCells[row][column].patternId == DUNGEON_CELL_PATTERN_DEAD_END) {
                    deadEnds++;
                }
            }
        }
        if (occupiedCells > K_Field_Get()->dungeonMaxOccupiedCells || occupiedCells < K_Field_Get()->dungeonMinOccupiedCells) {
            sDungeonGenerationFailed = 1;
        }
        if (deadEnds < 2) {
            sDungeonGenerationFailed = 1;
        }
    }
}
#pragma pop

// FUN_001bd8c0
void K_FldDungeon_InitCells(void)
{
    s32 y;
    s32 x;
    u32 rowOffset;
    u32 packed;

    for (y = 0; y < 0x10; y++)
    {
        x = 0;
        rowOffset = (u32)(y << 4);
        for (; x < 0x10; x++)
        {
            packed = (u32)x + rowOffset;
            K_FldDungeon_BuildCellRoom((u16)packed, (u16)x, (u16)y);
        }
    }
}

#pragma push
#pragma opt_loop_invariants on
/* measured: K_FldDungeon_UpdateCellVisibility nd 60 -> 0: opt_loop_invariants hoists the grid index shifts out of the visible-cell lists; retained */
// FUN_001bd950
void K_FldDungeon_UpdateCellVisibility(void)
{
    Resrc* fieldResource;
    ResrcModelChar* heroResource;
    ResrcModelFld* modelFld;
    ResrcModelFld* modelNpc;
    s32 xGrid;
    s32 zGrid;
    s32 i;
    f32 angle;
    if (K_Scene_IsRandomDungeonFloor() != true && K_Scene_IsBossFloor() != true)
    {
        return;
    }

    fieldResource = MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    heroResource = (ResrcModelChar*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
    modelFld = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    modelNpc = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_11);

    if (heroResource != NULL)
    {
        sDungeonHeroGridX = K_FldFrame_CtlGetXGrid(heroResource->collisCtlTask);
        sDungeonHeroGridZ = K_FldFrame_CtlGetZGrid(heroResource->collisCtlTask);
        for (; fieldResource != NULL; fieldResource = fieldResource->next)
        {
            fieldResource->flags &= ~RESRC_FLAG_VISIBLE;
        }
        (void)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    }
    else
    {
        for (; fieldResource != NULL; fieldResource = fieldResource->next)
        {
            fieldResource->flags |= RESRC_FLAG_VISIBLE;
        }
        (void)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    }
    xGrid = sDungeonHeroGridX;
    zGrid = sDungeonHeroGridZ;

    angle = KDraw_MatrixYawDeg(
        &((RwFrame*)kwlnGetMainCamera()->object.object.parent)->modelling);
    if (angle <= 22.5f && angle >= -22.5f)
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 3][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 3][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 3][xGrid + 1].resourceId, 1);
    }
    else if (angle > 22.5f && angle <= 67.5f)
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 3][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 3][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 2].resourceId, 1);
    }
    else if (angle > 67.5f && angle <= 112.5f)
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 3].resourceId, 1);
    }
    else if (angle > 112.5f && angle <= 157.5f)
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 3][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 3][xGrid + 1].resourceId, 1);
    }
    else if (angle < -22.5f && angle >= -67.5f)
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 3][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 3][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
    }
    else if (angle < -67.5f && angle >= -112.5f)
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 2][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 3].resourceId, 1);
    }
    else if (angle < -112.5f && angle >= -157.5f)
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 3].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 3][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 3][xGrid + 1].resourceId, 1);
    }
    else
    {
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid + 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 1][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid - 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid + 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 2][xGrid + 2].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 3][xGrid - 1].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 3][xGrid].resourceId, 1);
        SceneDraw_SetResVisible(K_Field_Get()->dungeonCells[zGrid - 3][xGrid + 1].resourceId, 1);
    }
    for (; modelFld != NULL; modelFld = (ResrcModelFld*)modelFld->base.next)
    {
        Resrc* parent;
        parent = modelFld->cellResource;
        if (parent != NULL)
        {
            if ((parent->flags & RESRC_FLAG_VISIBLE) != 0)
            {
                modelFld->base.flags |= RESRC_FLAG_VISIBLE;
            }
            else
            {
                modelFld->base.flags &= ~RESRC_FLAG_VISIBLE;
            }
        }
    }
    for (; modelNpc != NULL; modelNpc = (ResrcModelFld*)modelNpc->base.next)
    {
        Resrc* parent;
        parent = modelNpc->cellResource;
        if ((parent->flags & RESRC_FLAG_VISIBLE) != 0)
        {
            modelNpc->base.flags |= RESRC_FLAG_VISIBLE;
        }
        else
        {
            modelNpc->base.flags &= ~RESRC_FLAG_VISIBLE;
        }
    }

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        if (gFldUnitsEc[i].genusBase != NULL &&
            gFldUnitsEc[i].resrc != NULL)
        {
            if (K_FldEvent_AreUnitsWithinDist(
                    &gFldUnitsEc[i], &gFldUnitsPc[FLDUNIT_PC_HERO],
                    2000.0f) == true)
            {
                gFldUnitsEc[i].resrc->base.flags |= RESRC_FLAG_VISIBLE;
            }
            else
            {
                gFldUnitsEc[i].resrc->base.flags &= ~RESRC_FLAG_VISIBLE;
            }
        }
    }
}
#pragma pop
#pragma opt_dead_assignments reset
#pragma opt_loop_invariants reset

/* measured: hoist grid indexing across the resource search (opt_loop_invariants on, nd 191 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_001bf220
RwV3d K_FldDungeon_GetCellMarkerPos(u16 x, u16 y)
{
    ResrcVecParam* resource;
    u32 id;
    u32 resourceTypeId;
    RwV3d result;
    resource = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_18);
    memset(&result, 0, sizeof(result));
    if (K_Scene_IsRandomDungeonFloor() == true || K_Scene_IsBossFloor() == true)
    {
        while (resource != NULL)
        {
            resourceTypeId = resource->base.resTypeId & 0x3ff;
            id = K_Field_Get()->dungeonCells[y][x].markerId;
            if (resourceTypeId == (id & 0x3ff))
            {
                result = resource->vec100;
                break;
            }
            resource = (ResrcVecParam*)resource->base.next;
        }
    }
    return result;
}
#pragma pop
#pragma opt_loop_invariants reset

/* Rolls the random floor effect of the floor being entered: returns 0 when the floor is at or above the aux-data
 * floor limit, on a fixed floor (minorId != 0) or while the countdown (aux 0x3b) runs; when it expires and the chance
 * roll (aux 0x3c) passes it picks 1 / 2 / 3 by the three weights (aux 0x3d / 0x3e / 0x37) and 4 (party split) only
 * when a party member is present, then rearms the countdown. (1 = more Shadows, 2 = no Shadows, 3 = gold Shadows
 * only, 4 = party split). */
// FUN_001bf340
s32 K_FldDungeon_RollFloorEffect(FldDungeonFloorData* floorData)
{
    s32 chance;
    u32 currentFloor;
    s32 random;
    s32 lower;
    s32 upper;
    s32 total;
    s32 choice;
    s32 i;

    chance = (s32)datGetAuxData(DATAUX_FLOOR_EFFECT_COUNTDOWN);
    currentFloor = K_FldDungeon_GetCurrentFloor();
    if (currentFloor >= datGetAuxData(DATAUX_DUNGEON_COMMENT_LEVEL))
    {
        return FLDDUNGEON_FLOOR_EFFECT_NONE;
    }
    if (chance - 1 < 0)
    {
        datSetAuxData(DATAUX_FLOOR_EFFECT_COUNTDOWN, datGetAuxData(DATAUX_FLOOR_EFFECT_COUNTDOWN_RELOAD));
    }
    else if (floorData->minorId == 0)
    {
        if (chance - 1 == 0)
        {
            random = (s32)(RpRandom() % 100);
            lower = (s32)datGetAuxData(DATAUX_FLOOR_EFFECT_CHANCE);
            if (random < lower)
            {
                lower = (s32)datGetAuxData(DATAUX_FLOOR_EFFECT_WEIGHT_MORE_SHADOWS);
                upper = (s32)datGetAuxData(DATAUX_FLOOR_EFFECT_WEIGHT_NO_SHADOWS);
                total = (s32)datGetAuxData(DATAUX_FLOOR_EFFECT_WEIGHT_GOLD_SHADOWS);
                i = (s32)datGetAuxData(DATAUX_FLOOR_EFFECT_WEIGHT_PARTY_SPLIT);
                total += lower + upper;
                choice = (s32)(RpRandom() % (i + total));
                datSetAuxData(DATAUX_FLOOR_EFFECT_COUNTDOWN, datGetAuxData(DATAUX_FLOOR_EFFECT_COUNTDOWN_RELOAD));
                if (choice < lower)
                {
                    return FLDDUNGEON_FLOOR_EFFECT_MORE_SHADOWS;
                }
                if (choice >= lower && choice < lower + upper)
                {
                    return FLDDUNGEON_FLOOR_EFFECT_NO_SHADOWS;
                }
                if (choice >= lower + upper && choice < total)
                {
                    return FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS;
                }
                for (i = 0; i < 3; i++)
                {
                    if (datGetPartyId(i) >= 1)
                    {
                        break;
                    }
                }
                if (i < 3)
                {
                    return FLDDUNGEON_FLOOR_EFFECT_PARTY_SPLIT;
                }
                return FLDDUNGEON_FLOOR_EFFECT_NONE;
            }
        }
        else
        {
            datSetAuxData(DATAUX_FLOOR_EFFECT_COUNTDOWN, chance - 1);
        }
    }
    return FLDDUNGEON_FLOOR_EFFECT_NONE;
}

/* Update of the 'automatic dungeon' task, one case per FldDungeonState: INITIALIZE waits for the teleport model, the
 * floor script and the battle-effect tasks and starts the floor's DNG%02d.EPL effect, WAIT_EFFECT starts its slot,
 * CREATE_FIELD rolls the floor effect, creates the 'field root' task for the current floor (K_Field_CreateRootTask)
 * and, on the six block-start floors of the Journey, the block title task (WAIT_TRANSITION until it ends), IDLE waits
 * for shouldShutdown, RELOAD_FIELD repeats CREATE_FIELD after a floor change, STOP ends the task. */
// FUN_001bf570
void* K_FldDungeon_UpdateTask(KwlnTask* dungeonTask)
{
    FldDungeon* dungeon;
    char eplPath[48];
    RwV3d effectData;
    RwV3d reloadEffectData;
    u32 i;
    u8* effectDataPtr;
    s32 j;

    dungeon = (FldDungeon*)dungeonTask->workData;

    switch (dungeon->state)
    {
        case FLDDUNGEON_STATE_INITIALIZE:
            if (gDungeonTpMdl != NULL && !mdlStreamRead(gDungeonTpMdl))
            {
                break;
            }

            if (!K_FldDungeon_CreateScrMemory(dungeon->scrCdvd))
            {
                break;
            }

            dungeon->scrCdvd = NULL;
            if (!K_FldDungeon_CreateBattleEffectTasks())
            {
                break;
            }

            if (!K_FldDungeon_AreBattleEffectTasksLoaded())
            {
                break;
            }

            dungeon->floorsData = gFldDngFloorsData;
            /* Retail tests the NEXT row's EPL id here but formats the path from the CURRENT row's (K_FldDungeon_BeginNextFloor compares both rows
             * and creates the task from the next row's id); the asymmetry is kept as it is. */
            if (dungeon->floorsData[dungeon->currFloor + 1].dungeonEplId < 0xff)
            {
                sprintf(eplPath, "field/effect/DNG%02d.EPL",
                        dungeon->floorsData[dungeon->currFloor].dungeonEplId);
                dungeon->effectEplTask = K_FldFrame_CreateEplTask(dungeonTask, eplPath, -1, NULL);
            }
            else
            {
                dungeon->effectEplTask = NULL;
            }

            dungeon->state++;

        case FLDDUNGEON_STATE_WAIT_EFFECT:
            effectDataPtr = (u8*)&effectData;
            j = 12;
            if (effectDataPtr != NULL)
            {
                do
                {
                    *effectDataPtr++ = 0;
                    j--;
                } while (j != 0);
            }
            if (dungeon->effectEplTask != NULL)
            {
                if (!K_FldFrame_IsEplLoaded(dungeon->effectEplTask))
                {
                    break;
                }

                dungeon->effectEplSlot = K_FldFrame_StartEplSlot(dungeon->effectEplTask, &effectData);
            }

            dungeon->state++;

        case FLDDUNGEON_STATE_CREATE_FIELD:
            dungeon->floorEffect = K_FldDungeon_RollFloorEffect(&dungeon->floorsData[dungeon->currFloor]);
            gFldDungeonTeleport.state = 0;
            dungeon->fieldFlags = dungeon->floorsData[dungeon->currFloor].fieldFlags | 0x80000000;
            dungeon->fldRootTask = K_Field_CreateRootTask(dungeonTask,
                                                  dungeon->floorsData[dungeon->currFloor].majorId,
                                                  dungeon->floorsData[dungeon->currFloor].minorId,
                                                  (u16)dungeon->entryId,
                                                  0,
                                                  0,
                                                  dungeon->fieldFlags,
                                                  dungeon->floorsData[dungeon->currFloor].minOccupiedCells,
                                                  dungeon->floorsData[dungeon->currFloor].maxOccupiedCells,
                                                  dungeon->floorsData[dungeon->currFloor].teleportChance,
                                                  -1,
                                                  -1,
                                                  -1,
                                                  -1);
            dungeon->fieldFlags = 0;
            /* Journey title cues, not stair or gate triggers. See docs/modder-joins.md#block-boundary. */
            i = 0;
            while (i < 6)
            {
                if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY &&
                    dungeon->currFloor == sDungeonStratumFloors[i])
                {
                    break;
                }
                i++;
            }

            if (i < 6)
            {
                K_Field_SetFadeInHold(dungeon->fldRootTask, true);
                datSetFlag(FLG_NOW_LOADING_HIDDEN, true);
                dungeon->transitionTask = Y_StParts_CreateStratumPartsProcTask(dungeonTask, 0, 0);
                dungeon->state = FLDDUNGEON_STATE_WAIT_TRANSITION;
            }
            else
            {
                dungeon->state++;
            }
            break;

        case FLDDUNGEON_STATE_IDLE:
            if (dungeon->shouldShutdown == true)
            {
                dungeon->state = FLDDUNGEON_STATE_STOP;
            }
            break;

        case FLDDUNGEON_STATE_UNK_04:
        case FLDDUNGEON_STATE_UNK_05:
        case FLDDUNGEON_STATE_UNK_06:
            dungeon->state++;
            break;

        case FLDDUNGEON_STATE_RELOAD_FIELD:
            effectDataPtr = (u8*)&reloadEffectData;
            j = 12;
            if (effectDataPtr != NULL)
            {
                do
                {
                    *effectDataPtr++ = 0;
                    j--;
                } while (j != 0);
            }

            if ((gDungeonTpMdl != NULL && !mdlStreamRead(gDungeonTpMdl)) ||
                !K_FldDungeon_CreateScrMemory(dungeon->scrCdvd))
            {
                break;
            }

            dungeon->scrCdvd = NULL;
            if (!K_FldDungeon_CreateBattleEffectTasks() || !K_FldDungeon_AreBattleEffectTasksLoaded())
            {
                break;
            }

            if (dungeon->effectEplTask != NULL)
            {
                if (!K_FldFrame_IsEplLoaded(dungeon->effectEplTask))
                {
                    break;
                }

                dungeon->effectEplSlot = K_FldFrame_StartEplSlot(dungeon->effectEplTask, &reloadEffectData);
            }

            dungeon->floorEffect = K_FldDungeon_RollFloorEffect(&dungeon->floorsData[dungeon->currFloor]);
            gFldDungeonTeleport.state = 0;
            dungeon->fieldFlags |= dungeon->floorsData[dungeon->currFloor].fieldFlags;
            dungeon->fldRootTask = K_Field_CreateRootTask(dungeonTask,
                                                  dungeon->floorsData[dungeon->currFloor].majorId,
                                                  dungeon->floorsData[dungeon->currFloor].minorId,
                                                  (u16)dungeon->entryId,
                                                  0,
                                                  0,
                                                  dungeon->fieldFlags,
                                                  dungeon->floorsData[dungeon->currFloor].minOccupiedCells,
                                                  dungeon->floorsData[dungeon->currFloor].maxOccupiedCells,
                                                  dungeon->floorsData[dungeon->currFloor].teleportChance,
                                                  -1,
                                                  -1,
                                                  -1,
                                                  -1);
            dungeon->fieldFlags = 0;

            i = 0;
            while (i < 6)
            {
                if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY &&
                    dungeon->currFloor == sDungeonStratumFloors[i])
                {
                    break;
                }
                i++;
            }

            if (i < 6)
            {
                K_Field_SetFadeInHold(dungeon->fldRootTask, true);
                datSetFlag(FLG_NOW_LOADING_HIDDEN, true);
                dungeon->transitionTask = Y_StParts_CreateStratumPartsProcTask(dungeonTask, 0, 0);
                dungeon->state = FLDDUNGEON_STATE_WAIT_TRANSITION;
            }
            else
            {
                dungeon->state = FLDDUNGEON_STATE_IDLE;
            }
            break;

        case FLDDUNGEON_STATE_WAIT_TRANSITION:
            if (kwlnTaskExists(dungeon->transitionTask) != true)
            {
                datSetFlag(FLG_NOW_LOADING_HIDDEN, false);
                K_Field_SetFadeInHold(dungeon->fldRootTask, false);
                dungeon->state = FLDDUNGEON_STATE_IDLE;
            }
            break;

        case FLDDUNGEON_STATE_STOP:
            return KWLNTASK_STOP;
    }

    return KWLNTASK_CONTINUE;
}

/* Destroy of the dungeon task: destroys the battle-effect tasks and the floor script memory, clears gDungeonTask and
 * gMtScene->fldMajorId, frees the saved field resource slots (gFldDungeonRcRes) and the teleport pad model, then the
 * work. */
// FUN_001bfaf0
void K_FldDungeon_DestroyTask(KwlnTask* dungeonTask)
{
    s32 i;

    K_FldDungeon_DestroyBattleEffectTasks();
    K_FldDungeon_DestroyScrMemory();
    gDungeonTask = NULL;
    gMtScene->fldMajorId = 0;

    for (i = 0; i < 9; i++)
    {
        if (gFldDungeonRcRes[i] != NULL)
        {
            FldRc_Destroy(gFldDungeonRcRes[i]);
            gFldDungeonRcRes[i] = NULL;
        }
    }

    if (gDungeonTpMdl != NULL)
    {
        mdlDestroy(gDungeonTpMdl);
        gDungeonTpMdl = NULL;
        gFldDungeonTeleport.shadowMdl = NULL;
    }

    RwFree(dungeonTask->workData);
}

/* Creates the 'automatic dungeon' task for a floor (the work holds currFloor and entryId); from floor 2 on it also
 * starts loading the teleport pad model (FOBJ000.RMD), the floor script and the battle-effect archive. */
// FUN_001bfbc0
KwlnTask* K_FldDungeon_CreateTask(KwlnTask* parentTask, u32 floor, u32 entryId)
{
    KwlnTask* dungeonTask;
    FldDungeon* dungeon;

    dungeon = (FldDungeon*)RwCalloc(1, sizeof(FldDungeon), rwMEMHINTDUR_GLOBAL);
    if (dungeon == NULL)
    {
        return NULL;
    }

    gDungeonTask = dungeonTask = kwlnTaskCreateWithAutoPriority(parentTask,
                                                                KWLN_PRIO_GAME_ROOT_BASE,
                                                                "automatic dungeon ",
                                                                K_FldDungeon_UpdateTask,
                                                                K_FldDungeon_DestroyTask,
                                                                dungeon);

    dungeon->currFloor = floor;
    dungeon->entryId = entryId;

    if (floor > 1)
    {
        gDungeonTpMdl = mdlCreateFromPath(MODEL_TYPE_FLD,
                                          0xffff,
                                          "field/grmd/fobj000.RMD",
                                          MDL_READASYNC);

        dungeon->scrCdvd = K_FldDungeon_RequestScript();

        K_FldDungeon_RequestBattleEffectArchive();
    }

    return dungeonTask;
}

/* Starts the move to the next floor: stops the dungeon battle effects and the party's bad-status effects, replaces
 * the floor effect when the next floor's dungeonEplId differs, requests the next floor's script, flags a field reload
 * when the next floor uses another map, advances currFloor, asks the field root task to shut down and sets the
 * dungeon state to UNK_04. */
// FUN_001bfcc0
void K_FldDungeon_BeginNextFloor(void)
{
    FldDungeon* dungeon;
    char eplPath[48];
    s32 i;
    if (gDungeonTask == NULL)
    {
        return;
    }

    dungeon = DUNGEON_GET_WORK();
    dungeon->entryId = 0;
    K_FldFrame_StopAllEplSlots(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI]);
    K_FldUnit_DestroyPcBadstatTasks();

    if (dungeon->floorsData[dungeon->currFloor].dungeonEplId !=
        dungeon->floorsData[dungeon->currFloor + 1].dungeonEplId)
    {
        if (dungeon->effectEplTask != NULL)
        {
            kwlnTaskDestroyWithHierarchy(dungeon->effectEplTask);
        }
        if (dungeon->floorsData[dungeon->currFloor + 1].dungeonEplId < 0xff)
        {
            sprintf(eplPath, "field/effect/DNG%02d.EPL",
                    dungeon->floorsData[dungeon->currFloor + 1].dungeonEplId);
            dungeon->effectEplTask = K_FldFrame_CreateEplTask(
                gDungeonTask, eplPath, -1, NULL);
        }
        else
        {
            dungeon->effectEplTask = NULL;
        }
    }
    else if (dungeon->effectEplTask != NULL)
    {
        K_FldFrame_StopEplSlot(dungeon->effectEplTask, dungeon->effectEplSlot);
    }

    if (dungeon->currFloor + 1 > 1)
    {
        if (gDungeonTpMdl == NULL)
        {
            gDungeonTpMdl = mdlCreateFromPath(MODEL_TYPE_FLD, 0xffff,
                                               "field/grmd/fobj000.RMD",
                                               MDL_READASYNC);
        }
        dungeon->scrCdvd = K_FldDungeon_RequestScript();
        K_FldDungeon_RequestBattleEffectArchive();
    }

    if (dungeon->floorsData[dungeon->currFloor].majorId !=
            dungeon->floorsData[dungeon->currFloor + 1].majorId ||
        dungeon->floorsData[dungeon->currFloor].minorId !=
            dungeon->floorsData[dungeon->currFloor + 1].minorId)
    {
        dungeon->fieldFlags |= 0x80000000;
        if (K_Scene_IsRandomDungeonFloor() == true || K_Scene_IsBossFloor() == true)
        {
            for (i = 0; i < 9; i++)
            {
                if (gFldDungeonRcRes[i] != NULL)
                {
                    FldRc_Destroy(gFldDungeonRcRes[i]);
                    gFldDungeonRcRes[i] = NULL;
                }
            }
        }
    }

    dungeon->currFloor++;
    K_Field_SetShouldShutdown(dungeon->fldRootTask, true);
    dungeon->state = FLDDUNGEON_STATE_UNK_04;
}

// FUN_001bff00
void K_FldDungeon_RequestShutdown(void)
{
    if (gDungeonTask != NULL)
    {
        DUNGEON_GET_WORK()->shouldShutdown = true;
    }
}

// FUN_001bff20
u32 K_FldDungeon_GetCurrentFloor()
{
    if (gDungeonTask == NULL)
    {
        return 0;
    }

    return DUNGEON_GET_WORK()->currFloor;
}

/* Range check for one caller, the camp portal item (effect e9 in _h_camp_comu.c, tested before the item is consumed and before FLG_CAMP_PORTAL_ITEM_USED is set):
 * true when the current floor index (0 while there is no dungeon task) is at least 2 and below 400 (retail tests it unsigned). It is not a general item-use
 * or map-validity predicate: even DUNGEONAT.BIN row 5 (major 51, minor 4) passes. */
// FUN_001bff50
s32 K_FldDungeon_IsInPortalItemFloorRange(void)
{
    u32 currFloor;

    if (gDungeonTask == NULL)
    {
        currFloor = 0;
    }
    else 
    {
        currFloor = DUNGEON_GET_WORK()->currFloor;
    }

    if (currFloor >= 2 && currFloor < 400)
    {
        return true;
    }

    return false;
}

// FUN_001bffa0
FldDungeonFloorData* K_FldDungeon_GetCurrentFloorData(void)
{
    if (gDungeonTask == NULL)
    {
        return 0;
    }

    return &DUNGEON_GET_WORK()->floorsData[DUNGEON_GET_WORK()->currFloor];
}

// FUN_001bffe0
void* K_FldDungeon_GetScrMemory(void)
{
    if (gDungeonTask == NULL)
    {
        return NULL;
    }

    return DUNGEON_GET_WORK()->scrMemory;
}

// FUN_001c0010
u32 K_FldDungeon_GetScrSize(void)
{
    if (gDungeonTask == NULL)
    {
        return 0;
    }

    return DUNGEON_GET_WORK()->scrSize;
}

// FUN_001c0040
u32 K_FldDungeon_GetFloorEffect(void)
{
    if (gDungeonTask == NULL)
    {
        return 0;
    }
    return DUNGEON_GET_WORK()->floorEffect;
}

/* Experience multiplier of the current floor effect: 2.0 when FldDungeon.floorEffect is 1 (more Shadows) or 3 (gold
 * Shadows), else 1.0. */
// FUN_001c0070
f32 K_FldDungeon_GetExpMultiplier(void)
{
    f32 result;
    s32 floorEffect;

    result = 1.0f;
    if (gDungeonTask == NULL)
    {
        floorEffect = 0;
    }
    else
    {
        floorEffect = DUNGEON_GET_WORK()->floorEffect;
    }
    switch (floorEffect)
    {
        case FLDDUNGEON_FLOOR_EFFECT_MORE_SHADOWS:
        case FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS:
            result = 2.0f;
            break;
        default:
            break;
    }
    return result;
}

// FUN_001c00d0
void K_FldDungeon_StopEffectEpl(void)
{
    if (gDungeonTask != NULL && DUNGEON_GET_WORK()->effectEplTask != NULL)
    {
        K_FldFrame_StopEplSlot(DUNGEON_GET_WORK()->effectEplTask,
                      DUNGEON_GET_WORK()->effectEplSlot);
    }
}

/* Starts one instance of the floor's effect at the origin (a zeroed position): does nothing without a dungeon task or
 * effect task, otherwise stores the slot K_FldFrame_StartEplSlot returns in effectEplSlot. */
// FUN_001c0110
void K_FldDungeon_StartEffectEpl(void)
{
    FldDungeon* dungeon;
    RwV3d data;
    u8* dataPtr;
    s32 i;

    if (gDungeonTask == NULL)
    {
        return;
    }
    dungeon = DUNGEON_GET_WORK();
    if (dungeon->effectEplTask == NULL)
    {
        return;
    }
    dataPtr = (u8*)&data;
    i = sizeof(data);
    if (dataPtr != NULL)
    {
        do
        {
            *dataPtr = 0;
            dataPtr++;
            i--;
        } while (i != 0);
    }
    dungeon->effectEplSlot = K_FldFrame_StartEplSlot(dungeon->effectEplTask, &data);
}
// FUN_001c0190. Request a cdvd stream to load main tartarus script
HCdvd* K_FldDungeon_RequestScript(void)
{
    HCdvd* cdvd;

    cdvd = NULL;
    if (gDungeonTask == NULL)
    {
        return NULL;
    }

    if (DUNGEON_GET_WORK()->scrMemory == NULL)
    {
        if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
        {
            cdvd = H_Cdvd_Request("field/script/dungeonat.bf", HCDVD_FILENORMAL);
        }
        else
        {
            cdvd = H_Cdvd_Request("field/script/dungeonat_aegis.bf", HCDVD_FILENORMAL);
        }
    }

    return cdvd;
}

/* Copies the loaded dungeon script file (request scrCdvd) into an RwCalloc'd buffer (scrMemory / scrSize) and
 * releases the request; returns 1 when there is no dungeon task or no request or the copy is done, 0 while the file
 * is still loading. */
// FUN_001c0210. Allocate a new memory block to store tartarus main script by copying H_Cdvd's 'fileMemory'
u32 K_FldDungeon_CreateScrMemory(HCdvd* scrCdvd)
{
    FldDungeon* dungeon;
    s32 fileSize;

    if (gDungeonTask == NULL)
    {
        return true;
    }

    dungeon = DUNGEON_GET_WORK();
    if (scrCdvd == NULL)
    {
        return true;
    }

    if (H_Cdvd_IsFileLoaded(scrCdvd))
    {
        fileSize = scrCdvd->request.fileSize;
        dungeon->scrMemory = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
        dungeon->scrSize = scrCdvd->request.fileSize;
        memcpy(dungeon->scrMemory, scrCdvd->request.fileMemory, (s32)scrCdvd->request.fileSize);

        H_Cdvd_Destroy(scrCdvd);

        return true;
    }

    return false;
}


// FUN_001c02e0
void K_FldDungeon_DestroyScrMemory(void)
{
    FldDungeon* dungeon;

    if (gDungeonTask != NULL)
    {
        dungeon = DUNGEON_GET_WORK();
        if (dungeon->scrMemory != NULL)
        {
            RwFree(dungeon->scrMemory);
            dungeon->scrMemory = NULL;
        }
    }
}

// FUN_001c0330. Request a cdvd stream of the numbered dungeon script dungeonat%02d.bf (dungeonat%02d_aegis.bf in the Answer); scriptId is
// FldDungeonFloorData::dungeonScriptId, a script number and not a Tartarus block ordinal. Distinct from the unnumbered dungeonat.bf stream of K_FldDungeon_GetScrMemory.
HCdvd* K_FldDungeon_RequestNumberedScript(u32 scriptId)
{
    char buffer[128];

    if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
    {
        sprintf(buffer, "field/script/dungeonat%02d.bf", scriptId);
    }
    else
    {
        sprintf(buffer, "field/script/dungeonat%02d_aegis.bf", scriptId);
    }

    return H_Cdvd_Request(buffer, HCDVD_FILENORMAL);
}

// 0x20c bytes. The transition controller keeps its collision-controller task
// at offset 0x204; the remaining tail is reserved by the retail work layout.




// Retail uses a 100-unit normalized camera ray and reloads the frame origin
// for each model probe and before field-node traversal.
// The previous reconstruction reused a mutated origin and omitted this scale.
// Restoring those real probe semantics increases normalized_diff in this pass,
// but avoids silently testing the wrong collision locations.
// Field-node probes must reload the camera-frame origin at each node helper call.
// Passing the frame itself preserves that live-origin behavior when camera state
// changes during traversal; caching cameraPosition would probe stale locations.
// This intentional semantic correction currently has a larger normalized diff.
// FUN_001c03b0
u32 K_FldDungeon_IsRequestLoaded(HCdvd* cdvd)
{
    if (cdvd == NULL)
    {
        return true;
    }
    return H_Cdvd_IsFileLoaded(cdvd) != false;
}




// 28-byte payload used when switching to the field sequence.

// 28-byte payload used when switching to the social-link event sequence.


// FUN_001c03f0
void K_FldDungeon_RequestBattleEffectArchive(void)
{
    Field* field;

    field = K_Field_Get();
    if (field->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N] == NULL && sDngBtlEffectCdvd == NULL)
    {
        sDngBtlEffectCdvd = H_Cdvd_Request("field/btl_effect/btl_eff.pac", HCDVD_FILEARCHIVE);
    }
}


/* Poll: once the btl_eff.pac archive request has loaded it creates the ten epl tasks of Field.battleEffectTasks[0..9]
 * (ENCONT_N, F_MOUDOK, F_SAISEI, F_DAMEJI, F_SIBOU, F_HAKEN, F_KAIFKU, AEGIS_MAZ, AEGIS_R, IMPACT_F) from it; returns
 * 1 when no request is pending, 0 while it loads. */
// FUN_001c0440
u32 K_FldDungeon_CreateBattleEffectTasks(void)
{
    if (sDngBtlEffectCdvd == NULL)
    {
        return true;
    }
    if (!H_Cdvd_IsFileLoaded(sDngBtlEffectCdvd))
    {
        return false;
    }

    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/ENCONT_N.EPL", 30,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_MOUDOK] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_MOUDOK] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/F_MOUDOK.EPL", -1,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_SAISEI] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_SAISEI] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/F_SAISEI.EPL", 60,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/F_DAMEJI.EPL", -1,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_SIBOU] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_SIBOU] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/F_SIBOU.EPL", 40,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_HAKEN] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_HAKEN] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/F_HAKEN.EPL", 30,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_KAIFKU] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_KAIFKU] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/F_KAIFKU.EPL", 40,
                          sDngBtlEffectCdvd);
    }
    if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
    {
        return true;
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_MAZ] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_MAZ] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/AEGIS_MAZ.EPL", 8,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_R] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_R] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/AEGIS_R.EPL", 20,
                          sDngBtlEffectCdvd);
    }
    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_IMPACT_F] == NULL)
    {
        K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_IMPACT_F] =
            K_FldFrame_CreateEplTask(NULL, "field/btl_effect/IMPACT_F.EPL", 50,
                          sDngBtlEffectCdvd);
    }
    return true;
}

// FUN_001c0740
u32 K_FldDungeon_AreBattleEffectTasksLoaded(void)
{
    s32 i;

    for (i = 0; i < 10; i++)
    {
        if (K_Field_Get()->battleEffectTasks[i] != NULL &&
            !K_FldFrame_IsEplLoaded(K_Field_Get()->battleEffectTasks[i]))
        {
            return false;
        }
    }
    if (sDngBtlEffectCdvd != NULL)
    {
        H_Cdvd_Destroy(sDngBtlEffectCdvd);
        sDngBtlEffectCdvd = NULL;
    }
    return true;
}

// FUN_001c07f0
void K_FldDungeon_DestroyBattleEffectTasks(void)
{
    s32 i;

    for (i = 0; i < 10; i++)
    {
        if (K_Field_Get()->battleEffectTasks[i] != NULL)
        {
            kwlnTaskDestroyWithHierarchy(K_Field_Get()->battleEffectTasks[i]);
            K_Field_Get()->battleEffectTasks[i] = NULL;
        }
    }
}

/* Update of the 'atomic fade CTL' task of a room node: state 0 moves the node's alpha toward the goal by (alpha -
 * goal) / frames each update (frames counts down), then sets it to the goal and goes to state 1; state 1 stops the
 * task. */
// FUN_001C0880
void* K_FldDungeon_UpdateAtomicFadeCtlTask(KwlnTask* task)
{
    DungeonNodeFadeWork* work;
    s32 state;
    s32 frames;
    f32 alpha;

    work = (DungeonNodeFadeWork*)task->workData;
    state = work->state;
    switch (state)
    {
    case 0:
        frames = work->frames;
        if (frames > 0)
        {
            alpha = work->node->alpha -
                    (work->node->alpha - work->goal) / (f32)frames;
            work->frames = frames - 1;
        }
        else
        {
            alpha = work->goal;
            work->state = state + 1;
        }
        work->node->alpha = alpha;
        break;
    case 1:
        return KWLNTASK_STOP;
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001c0920
void K_FldDungeon_DestroyAtomicFadeCtlTask(KwlnTask* task)
{
    DungeonNodeFadeWork* work;

    work = (DungeonNodeFadeWork*)task->workData;
    work->node->fadeTask = NULL;
    RwFree(task->workData);
}

// FUN_001c0960
void* K_FldDungeon_UpdateRmdFadeCtlTask(KwlnTask* task)
{
    DungeonModelFadeWork* work;
    DungeonMdlData* modelData;
    DungeonNode* node;
    RwRGBA* sourceColor;
    RwRGBA color;
    f32 alpha;
    f32 normalizedAlpha;

    work = (DungeonModelFadeWork*)task->workData;
    sourceColor = mdlGetColor(work->modelFld->mdl);
    color = *sourceColor;
    switch (work->state)
    {
    case 0:
        if (work->frames > 0)
        {
            alpha = (f32)sourceColor->a;
            alpha -= work->goal;
            alpha /= (f32)work->frames;
            alpha = (f32)sourceColor->a - alpha;
            color.a = (u8)alpha;
            work->frames -= 1;
        }
        else
        {
            alpha = work->goal;
            color.a = (u8)alpha;
            work->state += 1;
        }

        normalizedAlpha = (f32)color.a / 255.0f;
        modelData = (DungeonMdlData*)work->modelFld->mdl->clumpState;

        node = modelData->list08;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        node = modelData->list14;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        node = modelData->list18;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        node = modelData->list20;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        node = modelData->list0c;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        node = modelData->list10;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        node = modelData->list1c;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        node = modelData->list24;
        while (node != NULL)
        {
            node->alpha = normalizedAlpha;
            node = node->next;
        }
        /* the block heads the last list itself: its 0x28 link continues as DungeonNode::next */
        modelData = (DungeonMdlData*)modelData->list28;
        while (modelData != NULL)
        {
            ((DungeonNode*)modelData)->alpha = normalizedAlpha;
            modelData = (DungeonMdlData*)((DungeonNode*)modelData)->next;
        }
        mdlSetColor(work->modelFld->mdl, &color);
        break;
    case 1:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_001c0d30
void K_FldDungeon_DestroyRmdFadeCtlTask(KwlnTask* task)
{
    DungeonModelFadeWork* work;

    work = (DungeonModelFadeWork*)task->workData;
    work->modelFld->fadeTask = NULL;
    RwFree(task->workData);
}

void* K_FldDungeon_UpdateTransWallCtlTask(KwlnTask* task);
/* The twelve swapN temporaries and the three nodeWork pointers are separate locals on purpose: retail keeps one stack slot per swap and colours the three node-list expansions independently (declaration order = descending stack address). */
// FUN_001c0d70
void* K_FldDungeon_UpdateTransWallCtlTask(KwlnTask* task)
{
    RwV3d direction;
    RwV3d swap0;
    RwV3d right;
    RwV3d collisionPos;
    RwV3d swap11;
    RwV3d swap10;
    RwV3d swap9;
    RwV3d swap8;
    RwV3d swap7;
    RwV3d swap6;
    RwV3d swap5;
    RwV3d swap4;
    RwV3d swap3;
    RwV3d swap2;
    RwV3d swap1;
    RwLine line;
    FldFrameAtomicOutput query;
    RwSphere sphere;
    RwLine special;
    TransWallCtlWork* work;
    ResrcModelFld* modelFld;
    ResrcFld* fld;
    RwCamera* camera;
    RwMatrix* sideFrame;
    RwMatrix* cameraFrame;
    DungeonNode* node;
    DungeonNodeFadeWork* nodeWorkA;
    DungeonNodeFadeWork* nodeWorkB;
    DungeonNodeFadeWork* nodeWorkC;
    KwlnTask* child;
    DungeonMdlData* entry;
    DungeonModelFadeWork* modelWork;
    u32 i;

    work = (TransWallCtlWork*)task->workData;
    modelFld = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    fld = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    switch (work->state)
    {
        case 0:
            collisionPos = K_FldFrame_CtlGetPos(work->collisionTask);
            line.end = collisionPos;
            line.end.y = line.end.y + (60.0f + K_FldFrame_CtlGetSphereCollisRadius(work->collisionTask));
            sphere.center = line.end;
            sphere.radius = K_FldFrame_CtlGetSphereCollisRadius(work->collisionTask);
            camera = kwlnGetMainCamera();
            cameraFrame = RwFrameGetLTM(camera->object.object.parent);
            line.start = cameraFrame->pos;
            direction = cameraFrame->right;
            RwV3dNormalize(&direction, &direction);
            direction.x *= 100.0f;
            direction.y *= 100.0f;
            direction.z *= 100.0f;
            if (!(gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50))
            {
                if (!(line.start.x == line.end.x && line.start.y == line.end.y && line.start.z == line.end.z))
                {
                    while (modelFld != NULL)
                    {
                        if ((modelFld->base.flags & RESRC_FLAG_VISIBLE) == 0)
                        {
                            modelFld = (ResrcModelFld*)modelFld->base.next;
                            continue;
                        }
                        memset(&query, 0, sizeof(query));
                        line.start = cameraFrame->pos;
                        line.start.x += direction.x;
                        line.start.y += direction.y;
                        line.start.z += direction.z;
                        K_FldFrame_FindTransWallsInClump(mdlGetClump(modelFld->mdl), &sphere, &line, &query);
                        line.start = cameraFrame->pos;
                        line.start.x -= direction.x;
                        line.start.y -= direction.y;
                        line.start.z -= direction.z;
                        K_FldFrame_FindTransWallsInClump(mdlGetClump(modelFld->mdl), &sphere, &line, &query);
                        if (query.itemCount > 0)
                        {
                            if (modelFld->fadeTask == NULL && mdlGetColor(modelFld->mdl)->a == 0xff)
                            {
                                modelWork = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                if (modelWork == NULL)
                                {
                                    child = NULL;
                                }
                                else
                                {
                                    child = kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "RMD fade CTL", K_FldDungeon_UpdateRmdFadeCtlTask,
                                                                           K_FldDungeon_DestroyRmdFadeCtlTask, modelWork);
                                    modelWork->modelFld = modelFld;
                                    modelWork->frames = 5;
                                    modelWork->goal = 0.0f;
                                }
                                modelFld->fadeTask = child;
                            }
                            modelFld->fadeTimer = 0;
                        }
                        else if (modelFld->fadeTask == NULL && mdlGetColor(modelFld->mdl)->a == 0)
                        {
                            if (modelFld->fadeTimer > 10)
                            {
                                modelWork = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                if (modelWork != NULL)
                                {
                                    kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "RMD fade CTL", K_FldDungeon_UpdateRmdFadeCtlTask, K_FldDungeon_DestroyRmdFadeCtlTask,
                                                                   modelWork);
                                    modelWork->modelFld = modelFld;
                                    modelWork->frames = 10;
                                    modelWork->goal = 255.0f;
                                }
                                modelFld->fadeTimer = 0;
                            }
                            else
                            {
                                modelFld->fadeTimer = modelFld->fadeTimer + 1;
                            }
                        }
                        modelFld = (ResrcModelFld*)modelFld->base.next;
                    }
                    while (fld != NULL)
                    {
                        if ((fld->base.flags & RESRC_FLAG_VISIBLE) == 0)
                        {
                            fld = (ResrcFld*)fld->base.next;
                            continue;
                        }
                        i = 0;
                        while (i < ((FldrcRes*)fld->fieldData)->entryCount)
                        {
                            entry = ((FldrcRes*)fld->fieldData)->entryRender[i];
                            if (entry != NULL)
                            {
                                node = entry->list14;
                                while (node != NULL)
                                {
                                    if (node->active != 0)
                                    {
                                        memset(&query, 0, sizeof(query));
                                        line.start = cameraFrame->pos;
                                        line.start.x += direction.x;
                                        line.start.y += direction.y;
                                        line.start.z += direction.z;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap0 = line.start;
                                        line.start = line.end;
                                        line.end = swap0;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap1 = line.start;
                                        line.start = line.end;
                                        line.end = swap1;
                                        line.start = cameraFrame->pos;
                                        line.start.x -= direction.x;
                                        line.start.y -= direction.y;
                                        line.start.z -= direction.z;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap2 = line.start;
                                        line.start = line.end;
                                        line.end = swap2;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap3 = line.start;
                                        line.start = line.end;
                                        line.end = swap3;
                                        if (K_Scene_IsDarkHourField() == 0)
                                        {
                                            line.start = cameraFrame->pos;
                                            K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        }
                                        if (gMtScene->fldMajorId == FLD_MAJOR_UNDERGROUND)
                                        {
                                            camera = kwlnGetMainCamera();
                                            sideFrame = RwFrameGetLTM(camera->object.object.parent);
                                            right = sideFrame->right;
                                            RwV3dNormalize(&right, &right);
                                            special.start.x = 100.0f * right.x;
                                            special.start.y = 100.0f * right.y;
                                            special.start.z = 100.0f * right.z;
                                            special.end.x = 100.0f * -right.x;
                                            special.end.y = 100.0f * -right.y;
                                            special.end.z = 100.0f * -right.z;
                                            special.start.x = special.start.x + sideFrame->pos.x;
                                            special.start.y = special.start.y + sideFrame->pos.y;
                                            special.start.z = special.start.z + sideFrame->pos.z;
                                            special.end.x = special.end.x + sideFrame->pos.x;
                                            special.end.y = special.end.y + sideFrame->pos.y;
                                            special.end.z = special.end.z + sideFrame->pos.z;
                                            K_FldFrame_FindTransWallsInAtomic(node, &special, &query);
                                        }
                                        if (query.count > 0)
                                        {
                                            if (node->fadeTask == NULL && node->alpha == 1.0f)
                                            {
                                                nodeWorkA = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                                if (nodeWorkA == NULL)
                                                {
                                                    child = NULL;
                                                }
                                                else
                                                {
                                                    child = kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "atomic fade CTL", K_FldDungeon_UpdateAtomicFadeCtlTask, K_FldDungeon_DestroyAtomicFadeCtlTask, nodeWorkA);
                                                    nodeWorkA->node = node;
                                                    nodeWorkA->frames = 5;
                                                    nodeWorkA->goal = 0.0f;
                                                }
                                                node->fadeTask = child;
                                            }
                                            node->fadeTimer = 0;
                                        }
                                        else if (node->fadeTask == NULL && node->alpha == 0.0f)
                                        {
                                            if (node->fadeTimer > 10)
                                            {
                                                nodeWorkA = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                                if (nodeWorkA != NULL)
                                                {
                                                    kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "atomic fade CTL", K_FldDungeon_UpdateAtomicFadeCtlTask, K_FldDungeon_DestroyAtomicFadeCtlTask, nodeWorkA);
                                                    nodeWorkA->node = node;
                                                    nodeWorkA->frames = 10;
                                                    nodeWorkA->goal = 1.0f;
                                                }
                                                node->fadeTask = NULL;
                                                node->fadeTimer = 0;
                                            }
                                            else
                                            {
                                                node->fadeTimer = node->fadeTimer + 1;
                                            }
                                        }
                                    }
                                    node = node->next;
                                }
                                node = entry->list28;
                                while (node != NULL)
                                {
                                    if (node->active != 0)
                                    {
                                        memset(&query, 0, sizeof(query));
                                        line.start = cameraFrame->pos;
                                        line.start.x += direction.x;
                                        line.start.y += direction.y;
                                        line.start.z += direction.z;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap4 = line.start;
                                        line.start = line.end;
                                        line.end = swap4;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap5 = line.start;
                                        line.start = line.end;
                                        line.end = swap5;
                                        line.start = cameraFrame->pos;
                                        line.start.x -= direction.x;
                                        line.start.y -= direction.y;
                                        line.start.z -= direction.z;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap6 = line.start;
                                        line.start = line.end;
                                        line.end = swap6;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap7 = line.start;
                                        line.start = line.end;
                                        line.end = swap7;
                                        if (query.count > 0)
                                        {
                                            if (node->fadeTask == NULL && node->alpha == 1.0f)
                                            {
                                                nodeWorkB = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                                if (nodeWorkB == NULL)
                                                {
                                                    child = NULL;
                                                }
                                                else
                                                {
                                                    child = kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "atomic fade CTL", K_FldDungeon_UpdateAtomicFadeCtlTask, K_FldDungeon_DestroyAtomicFadeCtlTask, nodeWorkB);
                                                    nodeWorkB->node = node;
                                                    nodeWorkB->frames = 5;
                                                    nodeWorkB->goal = 0.0f;
                                                }
                                                node->fadeTask = child;
                                            }
                                            node->fadeTimer = 0;
                                        }
                                        else if (node->fadeTask == NULL && node->alpha == 0.0f)
                                        {
                                            if (node->fadeTimer > 10)
                                            {
                                                nodeWorkB = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                                if (nodeWorkB != NULL)
                                                {
                                                    kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "atomic fade CTL", K_FldDungeon_UpdateAtomicFadeCtlTask, K_FldDungeon_DestroyAtomicFadeCtlTask, nodeWorkB);
                                                    nodeWorkB->node = node;
                                                    nodeWorkB->frames = 10;
                                                    nodeWorkB->goal = 1.0f;
                                                }
                                                node->fadeTask = NULL;
                                                node->fadeTimer = 0;
                                            }
                                            else
                                            {
                                                node->fadeTimer = node->fadeTimer + 1;
                                            }
                                        }
                                    }
                                    node = node->next;
                                }
                                node = entry->list24;
                                while (node != NULL)
                                {
                                    if (node->active != 0)
                                    {
                                        memset(&query, 0, sizeof(query));
                                        line.start = cameraFrame->pos;
                                        line.start.x += direction.x;
                                        line.start.y += direction.y;
                                        line.start.z += direction.z;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap8 = line.start;
                                        line.start = line.end;
                                        line.end = swap8;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap9 = line.start;
                                        line.start = line.end;
                                        line.end = swap9;
                                        line.start = cameraFrame->pos;
                                        line.start.x -= direction.x;
                                        line.start.y -= direction.y;
                                        line.start.z -= direction.z;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap10 = line.start;
                                        line.start = line.end;
                                        line.end = swap10;
                                        K_FldFrame_FindTransWallsInAtomic(node, &line, &query);
                                        swap11 = line.start;
                                        line.start = line.end;
                                        line.end = swap11;
                                        if (query.count > 0)
                                        {
                                            if (node->fadeTask == NULL && node->alpha == 1.0f)
                                            {
                                                nodeWorkC = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                                if (nodeWorkC == NULL)
                                                {
                                                    child = NULL;
                                                }
                                                else
                                                {
                                                    child = kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "atomic fade CTL", K_FldDungeon_UpdateAtomicFadeCtlTask, K_FldDungeon_DestroyAtomicFadeCtlTask, nodeWorkC);
                                                    nodeWorkC->node = node;
                                                    nodeWorkC->frames = 5;
                                                    nodeWorkC->goal = 0.0f;
                                                }
                                                node->fadeTask = child;
                                            }
                                            node->fadeTimer = 0;
                                        }
                                        else if (node->fadeTask == NULL && node->alpha == 0.0f)
                                        {
                                            if (node->fadeTimer > 10)
                                            {
                                                nodeWorkC = RwCalloc(1, 0x14, rwMEMHINTDUR_GLOBAL);
                                                if (nodeWorkC != NULL)
                                                {
                                                    kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_GAME_ROOT_BASE, "atomic fade CTL", K_FldDungeon_UpdateAtomicFadeCtlTask, K_FldDungeon_DestroyAtomicFadeCtlTask, nodeWorkC);
                                                    nodeWorkC->node = node;
                                                    nodeWorkC->frames = 10;
                                                    nodeWorkC->goal = 1.0f;
                                                }
                                                node->fadeTask = NULL;
                                                node->fadeTimer = 0;
                                            }
                                            else
                                            {
                                                node->fadeTimer = node->fadeTimer + 1;
                                            }
                                        }
                                    }
                                    node = node->next;
                                }
                            }
                            i++;
                        }
                        fld = (ResrcFld*)fld->base.next;
                    }
                }
            }
            break;
        case 1:
            return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}












// Retail reconstruction note: states 3, 5, and 11 each perform field-load
// scheduling directly rather than calling the compact source helper.
// The task/archive predicates and camera-frame offsets follow retail.
// State 11 also queues the special zero-minor resource request path.
// This restores the missing state-machine work; residual differences are
// primarily compiler layout and register-allocation choices.





/* Removing this pragma leaves K_Field_RequestShutdown at normalized_diff 132 (object 372B); with it, normalized_diff 0 (object 376B) — measured W310. */
















/* Destroy of the transparent-wall controller: for every visible FLD model that is fully transparent (alpha 0) it
 * starts a 1-frame 'RMD fade CTL' task to alpha 255 so no model stays hidden, then frees the work. */
// FUN_001c1e20
void K_FldDungeon_DestroyTransWallCtlTask(KwlnTask* transWallTask)
{
    ResrcModelFld* modelFld;
    DungeonModelFadeWork* fadeWork;

    modelFld = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    while (modelFld != NULL)
    {
        if ((modelFld->base.flags & RESRC_FLAG_VISIBLE) == 0)
        {
            modelFld = (ResrcModelFld*)modelFld->base.next;
            continue;
        }

        if (mdlGetColor(modelFld->mdl)->a == 0)
        {
            fadeWork = RwCalloc(1, sizeof(*fadeWork), rwMEMHINTDUR_GLOBAL);
            if (fadeWork != NULL)
            {
                kwlnTaskCreateWithAutoPriority(transWallTask,
                                               KWLN_PRIO_GAME_ROOT_BASE,
                                               "RMD fade CTL",
                                               K_FldDungeon_UpdateRmdFadeCtlTask,
                                               K_FldDungeon_DestroyRmdFadeCtlTask,
                                               fadeWork);
                fadeWork->modelFld = modelFld;
                fadeWork->frames = 1;
                fadeWork->goal = 255.0f;
            }
        }

        modelFld = (ResrcModelFld*)modelFld->base.next;
    }

    RwFree(transWallTask->workData);
}

/* Creates the 'trans wall CTL' task (priority 0x83d) with a 0x20c-byte TransWallCtlWork that keeps the hero's
 * collision controller task; the update fades the room walls between the camera and the hero. */
// FUN_001C1F30
KwlnTask* K_FldDungeon_CreateTransWallCtlTask(KwlnTask* parentTask, KwlnTask* collisionTask)
{
    KwlnTask* task;
    TransWallCtlWork* work;
    RwCamera* camera;

    work = (TransWallCtlWork*)RwCalloc(1, sizeof(TransWallCtlWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parentTask,
                                          KWLN_PRIO_3D_DRAW_BEGIN_PLUS_11,
                                          "trans wall CTL",
                                          K_FldDungeon_UpdateTransWallCtlTask,
                                          K_FldDungeon_DestroyTransWallCtlTask,
                                          work);
    work->collisionTask = collisionTask;

    camera = (RwCamera*)kwlnGetMainCamera();
    RwFrameGetLTM(camera->object.object.parent);
    K_FldFrame_CtlGetPos(collisionTask);

    return task;
}

// Residual MWCC register allocation and loop scheduling differ from retail; accepted floor.
// Candidate bounds now follow the pattern dimensions; remaining mismatch is compiler codegen.
/* W377: stacking opt_loop_invariants on and opt_propagation off improves K_FldDungeon_FindPatternPlacement (nd756 -> nd667; object 996/1168). */
// FUN_001C2000
void K_FldDungeon_SetTransWallCollisionTask(KwlnTask* transWallTask, KwlnTask* collisionTask)
{
    TransWallCtlWork* work;

    work = (TransWallCtlWork*)transWallTask->workData;
    work->collisionTask = collisionTask;
}

// FUN_001C2010
u32 K_Cmd_CHANGE_FIELD(void)
{
    FieldSequenceData data;

    clndStopActionTask();
    memset(&data, 0, sizeof(data));
    data.majorId = (u16)scrGetIntPara(0);
    data.minorId = (u16)scrGetIntPara(1);
    data.entryId = (u16)scrGetIntPara(2);
    data.altMinorId = (u16)scrGetIntPara(3);
    adminiChangeSeq(ADMINI_SEQ_FIELD, &data, 0x1c, false);
    K_FldUnit_SuspendThinkTasks();

    return true;
}

/* W377: opt_loop_invariants on improves K_FldDungeon_GenerateLayout (nd439 -> nd431; object 1132/1136). */
// FUN_001C20B0
u32 K_Cmd_CHANGE_FIELD_CLEAR_VARIANT(void)
{
    FieldSequenceData data;

    gMtScene->fieldVariant = -1;
    clndStopActionTask();
    memset(&data, 0, sizeof(data));
    data.majorId = (u16)scrGetIntPara(0);
    data.minorId = (u16)scrGetIntPara(1);
    data.entryId = (u16)scrGetIntPara(2);
    data.altMinorId = (u16)scrGetIntPara(3);
    adminiChangeSeq(ADMINI_SEQ_FIELD, &data, 0x1c, false);
    K_FldUnit_SuspendThinkTasks();

    return true;
}

/* Script command 118: sets no active social link (0xff), then reads the event id, variant and sub-variant from the
 * script and, on the first call (command timer 0), starts the ADMINI_SEQ_FIELD2 sequence with them; after more than
 * 10 timer ticks it returns true once no admini sequence is running or queued, false until then. */
// FUN_001C2160
u32 K_Cmd_CALL_EVENT(void)
{
    SocialLinkSequenceData data;
    s32 cmdTimer;

    datSetActiveSocialLink(0xff);
    data.eventId = (u32)scrGetIntPara(0);
    data.variantId = (u32)scrGetIntPara(1);
    data.subVariantId = (u32)scrGetIntPara(2);

    cmdTimer = scrGetCmdTimer();
    if (cmdTimer == 0)
    {
        adminiChangeSeq(ADMINI_SEQ_FIELD2, &data, 0x1c, false);
    }
    else if ((s32)scrGetCmdTimer() > 10)
    {
        if (adminiGetNowSeqId() == ADMINI_SEQ_NULL && adminiGetNextSeqId() == ADMINI_SEQ_INVALID)
        {
            return true;
        }
        return false;
    }
    return false;
}

/* W377: stacking opt_loop_invariants on and opt_dead_assignments off improves K_FldDungeon_UpdateCellVisibility (nd3513 -> nd2143; object 6328/6352). */
// FUN_001C2240
u32 K_Cmd_CALL_LINK_EVENT(void)
{
    SocialLinkSequenceData data;
    s32 socialLink;
    s32 cmdTimer;

    socialLink = scrGetIntPara(3);
    datSetActiveSocialLink((s16)socialLink);
    data.eventId = (u32)scrGetIntPara(0);
    data.variantId = (u32)scrGetIntPara(1);
    data.subVariantId = (u32)scrGetIntPara(2);

    cmdTimer = scrGetCmdTimer();
    if (cmdTimer == 0)
    {
        adminiChangeSeq(ADMINI_SEQ_FIELD2, &data, 0x1c, false);
    }
    else if ((s32)scrGetCmdTimer() > 10)
    {
        if (adminiGetNowSeqId() == ADMINI_SEQ_NULL && adminiGetNextSeqId() == ADMINI_SEQ_INVALID)
        {
            datResetSocialLinkDaysToReverse(socialLink);
            return true;
        }
        return false;
    }
    return false;
}

// FUN_001C2340
u32 K_Cmd_CHANGE_DUNGEON_FLOOR(void)
{
    SeqDungeon data;

    clndStopActionTask();
    data.floor = (u32)scrGetIntPara(0);
    data.entryId = 0;
    if (data.floor == 1)
    {
        gDungeonSequenceFlag = 1;
    }
    adminiChangeSeq(ADMINI_SEQ_DUNGEON, &data, sizeof(data), false);
    K_FldUnit_SuspendThinkTasks();

    return true;
}

/* Script command 296: starts the ADMINI_SEQ_DUNGEON sequence for floor = parameter 0 with parameter 1 as the entry
 * marker (gDungeonSequenceFlag = 1 for floor 1), then sets the suspended flag on every party unit's think task;
 * returns true. */
// FUN_001C23B0
u32 K_Cmd_CHANGE_DUNGEON_FLOOR_AT_ENTRY(void)
{
    SeqDungeon data;
    s32 i;
    KwlnTask* task;

    clndStopActionTask();
    data.floor = (u32)scrGetIntPara(0);
    data.entryId = (u32)scrGetIntPara(1);
    if (data.floor == 1)
    {
        gDungeonSequenceFlag = 1;
    }
    adminiChangeSeq(ADMINI_SEQ_DUNGEON, &data, sizeof(data), false);

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        FldUnit* unit = &gFldUnitsPc[i];

        task = unit->thinkTask;
        if (task != NULL)
        {
            kwlnTaskEnableFlags(task, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_SELF);
        }
    }

    return true;
}
