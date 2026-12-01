/* Position-marker editor tools of the field debug menu ("create Pos" and its list editor), 0x001e58d0..0x001e6a70.
 * Split from k_vpad.c: retail has its own copies of "NO"/"YES" (0x007cc340, K_FldPosEdit_UpdateCreateNpcListTask; the NPC list editor's are
 * at 0x007cc328), of "create Npc list" (0x006843f0, K_FldPosEdit_CreateCreateNpcListTask; K_VPad_CreateCreateNpcListTask's is at 0x00684310) and of "already
 * exist resource ID" (0x00684380, K_FldPosEdit_UpdateCreatePosTask; K_VPad_UpdateCreateNpcTask's is at 0x00684270), and a compiler emits one copy of a
 * string literal per translation unit (docs/tu_split.md). The retail file name is not known. */
#include "rw/rwplcore.h"
#include "Kosaka/k_lbox.h"
#include "rw/rwcore.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_pad.h"
#include "libm.h"
#include "Utils.h"
#include "Kosaka/Field/k_fieldRuntime.h"
#include "libc.h"

extern s32 func_001a4510(void* task);
extern u32 func_001a3f20(void* task, const char* name);
extern void sdkLboxAddDescriptors(void* task, const void* descriptors, u32 count);
/* The list entry's value slot: the "RESID" entry holds a 16-bit resource id, the list editor a node pointer. */
extern void* sdkLboxGetValuePtr(void* task, u32 id);
extern f32 KDraw_MatrixYawDeg(const RwMatrix* matrix);
extern void func_001a5000(KwlnTask* positionTask);
extern FieldRuntimeTaskNode* func_001e29e0(u32 resourceId);
extern FieldRuntimeTaskNode* func_001e2a20(void);
extern void func_001e2a70(FieldRuntimeTaskNode* node, s32 releaseResource);
extern void FUN_003b7090(u16 resourceId);

void* K_FldPosEdit_UpdateCreatePosTask(KwlnTask* task);
// Placement editor state: the entry window, the chosen resource and the placement marker task
typedef struct FieldPlaceWork
{
    u32 state;                // 0x00
    void* windowTask;         // 0x04
    void* confirmTask;        // 0x08
    s32 count;                // 0x0c
    u16 resourceId;           // 0x10
    u8 reserved12[2];
    KwlnTask* positionTask;   // 0x14
} FieldPlaceWork;
static const KWindowEntryDescriptor sFldPosEditDescriptors[2] = // 00684330
{
    { "RESID", 3, 0, 0, 0, 1023, 0, 0 },
    { "CREATE!!", 0, 0, 0, 0, 0, 0, 0 },
};
// FUN_001E58D0
/* Field object placement tool: picks a resource in a list window, then moves, turns and raises/lowers a position
 * marker with the pad and registers the placed resource. */
void* K_FldPosEdit_UpdateCreatePosTask(KwlnTask* task)
{
    FieldPlaceWork* work;
    FieldRuntimeTaskNode* taskNode;
    u16 id;
    u16 key;

    work = (FieldPlaceWork*)task->workData;
    switch (work->state)
    {
    case 0:
        work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
        sdkLboxAddDescriptors(work->windowTask, sFldPosEditDescriptors, 2);
        func_001a3bf0(work->windowTask, 1);
        work->state++;
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x40)
        {
            /* A switch with one case: retail branches to the case and has a separate jump past it
             * (`beq $v0,$v1; b` at 0x001e5998), where an if is one inverted branch. */
            switch (func_001a4510(work->windowTask))
            {
            case 1:
                id = *(u16*)sdkLboxGetValuePtr(work->windowTask, 0);
                key = (id & 0x3ff) | 0x2000;
                if (func_001e29e0(key) != NULL)
                {
                    func_001a1540((s32)task, 0, 0xb4, "already exist resource ID");
                }
                else
                {
                    work->resourceId = FUN_003b5e90(id);
                    MT_Scene_GetRes(work->resourceId);
                    work->positionTask = K_Draw_CreatePositionTask(NULL);
                    kwlnTaskDestroyWithHierarchy(work->windowTask);
                    work->state++;
                }
                break;
            }
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x20)
        {
            work->state = 3;
        }
        break;
    case 2:
    {
        RwV3d direction;
        RwV3d stick = {0};
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        f32 yaw;

        yaw = KDraw_MatrixYawDeg(RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent));
        stick.z = (f32)(u32)gPads[HPAD_PORT_1].lstickY - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP)
        {
            stick.z = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN)
        {
            stick.z = 128.0f;
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].lstickX - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT)
        {
            stick.x = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT)
        {
            stick.x = 128.0f;
        }
        if (stick.z < -48.0f || !(stick.z <= 48.0f) || stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            RwMatrix local;

            local.at.z = 1.0f;
            local.up.y = 1.0f;
            local.right.x = 1.0f;
            local.up.x = 0.0f;
            local.right.z = 0.0f;
            local.right.y = 0.0f;
            local.at.y = 0.0f;
            local.at.x = 0.0f;
            local.up.z = 0.0f;
            local.pos.z = 0.0f;
            local.pos.y = 0.0f;
            local.pos.x = 0.0f;
            local.flags |= 0x20003;
            RwMatrixRotate(&local, &axis, yaw, rwCOMBINEPRECONCAT);
            RwV3dNormalize(&direction, &stick);
            direction.x = -direction.x;
            direction.y = -direction.y;
            direction.z = -direction.z;
            RwV3dTransformPoint(&direction, &direction, &local);
            if (stick.x < 1.0f)
            {
                stick.x *= -1.0f;
            }
            if (stick.z < 1.0f)
            {
                stick.z *= -1.0f;
            }
            K_Draw_MovePositionInDir(0.12f * (stick.x + stick.z) / 2.0f, work->positionTask, &direction);
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].rstickX - 128.0f;
        if (stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            K_Draw_RotatePosition(work->positionTask, &axis, -0.025f * stick.x);
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_R2 | HPAD_BTN_L1))
        {
            /* The centre is returned by value: retail calls with a stack temporary (sp+0x90) and copies it member by
             * member into the initialised local (0x001e5e04). */
            RwV3d lowered = K_Draw_CopyPositionCenter(work->positionTask);

            lowered.y -= 10.0f;
            K_Draw_SetPositionPos(work->positionTask, &lowered);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_L2 | HPAD_BTN_R1))
        {
            RwV3d raised = K_Draw_CopyPositionCenter(work->positionTask);

            raised.y += 10.0f;
            K_Draw_SetPositionPos(work->positionTask, &raised);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & 0x80)
        {
            func_001a5000(work->positionTask);
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x20)
        {
            FUN_003b7090(work->resourceId);
            kwlnTaskDestroyWithHierarchy(work->positionTask);
            work->state = 0;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x40)
        {
            RwV3d rotation;

            taskNode = func_001e2a20();
            taskNode->resourceId = work->resourceId;
            taskNode->task = work->positionTask;
            taskNode->matrix = *K_Draw_GetPositionMatrix(work->positionTask);
            rotation.x = KDraw_MatrixPitchDeg(&taskNode->matrix);
            rotation.y = KDraw_MatrixYawDeg(&taskNode->matrix);
            rotation.z = KDraw_MatrixRollDeg(&taskNode->matrix);
            MT_Scene_SetResPlacement(taskNode->resourceId, &taskNode->matrix.pos, &rotation);
            work->state = 0;
        }
        break;
    }
    case 3:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001E6000
void K_FldPosEdit_DestroyCreatePosTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001E6030. Create the field transition task.
void* K_FldPosEdit_CreateCreatePosTask(void* parent)
{
    void* work;

    work = RwCalloc(1, 0x18, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    return kwlnTaskCreateWithAutoPriority(
        parent, 10, "create Pos",
        K_FldPosEdit_UpdateCreatePosTask, K_FldPosEdit_DestroyCreatePosTask, work);
}

/* Marker colours of the placement editor: every placed resource, and the one picked in the list (0x007cc338 and
 * 0x007cc33c, bytes read from the image). */
static RwRGBA sPlacedColor = {0xa8, 0x00, 0x00, 0xa8};
static RwRGBA sPickedColor = {0x00, 0xa8, 0xa8, 0xa8};
void* K_FldPosEdit_UpdateCreateNpcListTask(KwlnTask* task);
// FUN_001E60B0
/* Placement editor for the resources already placed: lists them ("ResID=%04d"), colours the picked one's marker, then
 * moves it with the pad like K_FldPosEdit_UpdateCreatePosTask ("MOVE POS") or deletes it after a NO/YES window ("DELETE POS"). The list
 * entry's value slot holds the node pointer here (K_FldPosEdit_UpdateCreatePosTask reads a 16-bit id from the same slot), hence the cast
 * on sdkLboxGetValuePtr's result. */
void* K_FldPosEdit_UpdateCreateNpcListTask(KwlnTask* task)
{
    FieldPlaceWork* work;
    FieldRuntimeTaskNode* node;
    s32 i;
    char name[0x80];

    work = (FieldPlaceWork*)task->workData;
    switch (work->state)
    {
    case 0:
        node = func_001e1840()->tasks;
        work->count = 0;
        work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
        while (node != NULL)
        {
            sprintf(name, "ResID=%04d", node->resourceId & 0x3ff);
            *(FieldRuntimeTaskNode**)sdkLboxGetValuePtr(work->windowTask, func_001a3f20(work->windowTask, name)) = node;
            work->count++;
            node = node->next;
        }
        if (work->count == 0)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->state = 6;
        }
        else
        {
            func_001a3bf0(work->windowTask, 1);
            work->state++;
        }
        break;
    case 1:
    {
        FieldRuntimeTaskNode* entry;

        for (i = 0; i < work->count; i++)
        {
            entry = *(FieldRuntimeTaskNode**)sdkLboxGetValuePtr(work->windowTask, i);
            MT_Scene_GetRes(entry->resourceId);
            K_Draw_SetPositionColor(entry->task, &sPlacedColor);
        }
        node = *(FieldRuntimeTaskNode**)sdkLboxGetValuePtr(work->windowTask, func_001a4510(work->windowTask));
        MT_Scene_GetRes(node->resourceId);
        K_Draw_SetPositionColor(node->task, &sPickedColor);
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->positionTask = node->task;
            work->resourceId = node->resourceId;
            MT_Scene_GetRes(work->resourceId);
            work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
            func_001a3f20(work->windowTask, "MOVE POS");
            func_001a3f20(work->windowTask, "DELETE POS");
            func_001a3bf0(work->windowTask, 1);
            work->state++;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->state = 6;
        }
        break;
    }
    case 2:
        work->state++;
        break;
    case 3:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            switch (func_001a4510(work->windowTask))
            {
            case 0:
                func_001a3bf0(work->windowTask, 0);
                work->state++;
                break;
            case 1:
                work->confirmTask = K_SceneDraw_CreateKskListBoxTask(task, 300, 220, 2);
                func_001a3f20(work->confirmTask, "NO");
                func_001a3f20(work->confirmTask, "YES");
                func_001a3bf0(work->confirmTask, 1);
                func_001a3bf0(work->windowTask, 0);
                work->state = 5;
                break;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->state = 0;
        }
        break;
    case 4:
    {
        RwV3d direction;
        RwV3d stick = {0};
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        f32 yaw;

        yaw = KDraw_MatrixYawDeg(RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent));
        stick.z = (f32)(u32)gPads[HPAD_PORT_1].lstickY - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP)
        {
            stick.z = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN)
        {
            stick.z = 128.0f;
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].lstickX - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT)
        {
            stick.x = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT)
        {
            stick.x = 128.0f;
        }
        if (stick.z < -48.0f || !(stick.z <= 48.0f) || stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            RwMatrix local;

            local.at.z = 1.0f;
            local.up.y = 1.0f;
            local.right.x = 1.0f;
            local.up.x = 0.0f;
            local.right.z = 0.0f;
            local.right.y = 0.0f;
            local.at.y = 0.0f;
            local.at.x = 0.0f;
            local.up.z = 0.0f;
            local.pos.z = 0.0f;
            local.pos.y = 0.0f;
            local.pos.x = 0.0f;
            local.flags |= 0x20003;
            RwMatrixRotate(&local, &axis, yaw, rwCOMBINEPRECONCAT);
            RwV3dNormalize(&direction, &stick);
            direction.x = -direction.x;
            direction.y = -direction.y;
            direction.z = -direction.z;
            RwV3dTransformPoint(&direction, &direction, &local);
            if (stick.x < 1.0f)
            {
                stick.x *= -1.0f;
            }
            if (stick.z < 1.0f)
            {
                stick.z *= -1.0f;
            }
            K_Draw_MovePositionInDir(0.12f * (stick.x + stick.z) / 2.0f, work->positionTask, &direction);
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].rstickX - 128.0f;
        if (stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            K_Draw_RotatePosition(work->positionTask, &axis, -0.025f * stick.x);
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_R2 | HPAD_BTN_L1))
        {
            RwV3d lowered = K_Draw_CopyPositionCenter(work->positionTask);

            lowered.y -= 10.0f;
            K_Draw_SetPositionPos(work->positionTask, &lowered);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_L2 | HPAD_BTN_R1))
        {
            RwV3d raised = K_Draw_CopyPositionCenter(work->positionTask);

            raised.y += 10.0f;
            K_Draw_SetPositionPos(work->positionTask, &raised);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_SQUARE)
        {
            func_001a5000(work->positionTask);
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & (HPAD_BTN_CROSS | HPAD_BTN_CIRCLE))
        {
            RwV3d rotation;

            node = func_001e29e0(work->resourceId);
            node->matrix = *K_Draw_GetPositionMatrix(work->positionTask);
            rotation.x = KDraw_MatrixPitchDeg(&node->matrix);
            rotation.y = KDraw_MatrixYawDeg(&node->matrix);
            rotation.z = KDraw_MatrixRollDeg(&node->matrix);
            MT_Scene_SetResPlacement(node->resourceId, &node->matrix.pos, &rotation);
            func_001a3bf0(work->windowTask, 1);
            work->state = 3;
        }
        break;
    }
    case 5:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            switch (func_001a4510(work->confirmTask))
            {
            case 0:
                work->state = 3;
                func_001a3bf0(work->windowTask, 1);
                break;
            case 1:
                work->state = 0;
                func_001e2a70(func_001e29e0(work->resourceId), 1);
                kwlnTaskDestroyWithHierarchy(work->windowTask);
                break;
            }
            kwlnTaskDestroyWithHierarchy(work->confirmTask);
        }
        break;
    case 6:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001E6A40
void K_FldPosEdit_DestroyCreateNpcListTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001E6A70. Create the auxiliary field controller task.
void* K_FldPosEdit_CreateCreateNpcListTask(void* parent)
{
    void* work;

    work = RwCalloc(1, 0x18, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    return kwlnTaskCreateWithAutoPriority(
        parent, 0x106f, "create Npc list",
        K_FldPosEdit_UpdateCreateNpcListTask, K_FldPosEdit_DestroyCreateNpcListTask, work);
}
