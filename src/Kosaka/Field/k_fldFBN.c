/* The NPC and position-marker record file of a field (.FBN): request, model creation, placement
 * (0x001e2da0..0x001e3940). The file name is P4's (src/Kosaka/Field/k_fldFBN.c holds the twins FldFbnOpenData,
 * FldFbnReadTable and FldFbnApplyTable); the functions were in k_vpad.c here. They are a unit of their own: retail has
 * a copy of "field/editor.RMD" for K_FldFBN_StartNpcModels (0x00684040) and another for the NPC editor K_VPad_UpdateCreateNpcTask
 * (0x00684290), and a compiler emits one copy of a string literal per translation unit (docs/tu_split.md). */
#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "h_cdvd.h"
#include "Utils.h"
#include "Kosaka/Field/k_fieldRuntime.h"
#include "Kosaka/k_data.h"
#include "libc.h"
#include "g_flags.h"

extern f32 KDraw_MatrixYawDeg(const RwMatrix* matrix);
extern void K_FldShadow_SetRingRadius(KwlnTask* renderTexTask, f32 radius);
extern KwlnTask* K_Support_CreateFieldIconDrawTask(KwlnTask* parent, u32 kind, u32 priority);
extern void K_Support_SetFieldIconModel(KwlnTask* task, Model* model);
extern void K_Support_SetFieldIconVisible(KwlnTask* task, u32 visible);
extern u32 datGetFlag(s32 bit);
/* Header of a field NPC placement file (.FBN): `recordSize`-byte records, shaped like FieldRuntimeResourceNode, follow
 * it. Files up to version 0x10000 have no shadow byte in the record. K_VPad_SerializeAndDiscardFieldEditorNodes (k_vpad.c, RuntimeSerializedHeader)
 * writes the same 24-byte header: magic 0x12345678, version 0x10001, firstCount / firstSize, secondCount / secondSize. */
typedef struct FieldNpcFileHeader
{
    u32 magic;
    u32 version;     // 0x04
    u32 recordCount; // 0x08
    u32 recordSize;  // 0x0c
    u32 markerCount; // 0x10. Position-marker records (FieldRuntimeTaskNode) after the NPC records
    u32 markerRecordSize;
    u8 records[1];   // 0x18
} FieldNpcFileHeader;
/* 1: the virtual NPC records get the editor's placeholder model; 0 (the game): the talk tables supply their models.
 * Nothing in the game writes it (0x007ce200, read by K_FldFBN_StartNpcModels only). */
static u32 sFbnEditorMode;

/* With a PAC, return sentinel 1, not a handle: K_FldFBN_StartNpcModels looks up field/pack/fMMM_NNN_VVV.FBN in
 * the path cache. Only without a PAC do we probe field/data and issue a request to poll. A NULL request or a
 * missing PAC member can finish without spawning NPCs. */
// FUN_001E2DA0
HCdvd* K_FldFBN_RequestFbn(u16 majorId, u16 minorId, s16 variant)
{
    char path[128];
    HCdvd* result;

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, "field/data/f%03d_%03d_%03d.FBN", majorId, minorId, (s32)variant);
        if (H_Cdvd_FileExists(path) == 0)
        {
            result = NULL;
        }
        else
        {
            result = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        }
    }
    else
    {
        result = HCDVD_REQUEST_ARCHIVE;
    }
    return result;
}

#pragma push
#pragma opt_loop_invariants on /* measured: K_FldFBN_StartNpcModels 0 edits with opt_loop_invariants on, 105 without (record count, 4 and 0xffff are hoisted out of the match loops) */
#pragma opt_lifetimes on /* measured: K_FldFBN_StartNpcModels 0 edits with opt_lifetimes on, 210 without (the helper's counters are coloured per loop) */
#pragma opt_dead_assignments off /* measured: K_FldFBN_StartNpcModels 0 edits with opt_dead_assignments off, 24 with it on (retail keeps the talk-record counter nothing reads: $s6 at 0x001e3080 / 0x001e31bc) */
/* FBN layout in retail (version 0x10001): 0x18-byte header, recordCount NPC nodes of 0x70 bytes, then
 * markerCount markers of 0x60 bytes. This pass uses sizeof strides; K_FldFBN_PlaceNpcModels indexes by
 * header->recordSize. Node +4/+6 hold model major/minor, +8 the packed scene resource ID (type << 10 | id).
 * Saved editor pointers are ignored.
 * Fill models and modelMeta, then place the markers. Virtual records (4, 0xffff) take the editor placeholder in
 * editor mode; in the game the talk tables supply the models. Retail has the body twice in
 * K_FldFBN_StartNpcModels, with its own locals each time (the rotation is at sp+0xE0 and sp+0xD0). */
static inline void FbnCreateModels(FieldNpcFileHeader* file)
{
    const FieldNpcFileHeader* header = file;
    const FieldRuntimeResourceNode* match;
    u32 i;
    u32 count;
    u32 entry;
    u32 j;
    u16 resourceId;
    const FieldRuntimeResourceNode* record;
    FldPackRecord* pack;
    RwV3d rotation;
    FieldRuntimeTaskNode* marker;
    ResrcNpcTalkA* talkA;
    ResrcNpcTalkB* talkB;

    K_Field_Get()->modelCount = header->recordCount;
    K_Field_Get()->models = RwCalloc(1, header->recordCount * sizeof(Model*), 0x40000);
    K_Field_Get()->modelMeta = RwCalloc(1, header->recordCount * sizeof(FldModelDescriptor), 0x40000);
    record = (const FieldRuntimeResourceNode*)header->records;
    i = 0;
    count = 0;
    for (; i < header->recordCount; i++, record++)
    {
        if (record->modelMajorId == MODEL_TYPE_FLD && record->modelMinorId == FLDFBN_EDITOR_MODEL_ID)
        {
            if (sFbnEditorMode == 1)
            {
                K_Field_Get()->models[count] = mdlCreateFromPath(4, 0xffff, "field/editor.RMD", 0);
                K_Field_Get()->modelMeta[count].recordIndex = i;
                count++;
            }
        }
        else
        {
            K_Field_Get()->models[count] = mdlCreateAndResolvePath(record->modelMajorId, record->modelMinorId, 0);
            K_Field_Get()->modelMeta[count].recordIndex = i;
            count++;
        }
    }
    if (sFbnEditorMode == 0)
    {
        /* Both tables match the full packed MODELNPC ID of a (4, 0xffff) anchor, not just the low ten bits.
         * Unless both are zero, areaId/roomId supply the model type/ID. Metadata sourceType 1 is A, 2 is B.
         * Neither loop checks the remaining capacity of models or modelMeta. */
        pack = K_Data_FindCurrentPackRecord();
        if (pack != NULL)
        {
            /* The entry counter is never read; retail keeps it ($s6, 0x001e3080 and 0x001e31bc). */
            talkA = K_Data_GetNpcTalkGroup(pack->talkIndex);
            entry = 0;
            while (talkA->id != 0xffff)
            {
                if (talkA->flag == -1 || datGetFlag(talkA->flag) != 1)
                {
                    match = (const FieldRuntimeResourceNode*)header->records;
                    for (j = 0; j < header->recordCount; j++, match++)
                    {
                        if (match->modelMajorId == MODEL_TYPE_FLD && match->modelMinorId == FLDFBN_EDITOR_MODEL_ID &&
                            match->resourceId == (u16)RESRC_MAKE_TYPEID(talkA->id, RESRC_TYPE_MODELNPC))
                        {
                            if (talkA->areaId != 0 || talkA->roomId != 0)
                            {
                                gFldTalkModelSupplied = 1;
                                K_Field_Get()->models[count] = mdlCreateAndResolvePath(talkA->areaId, talkA->roomId, 0);
                                K_Field_Get()->modelMeta[count].sourceType = 1;
                                K_Field_Get()->modelMeta[count].source.talkA = talkA;
                                K_Field_Get()->modelMeta[count].recordIndex = j;
                                count++;
                            }
                            break;
                        }
                    }
                }
                entry++;
                talkA++;
            }
        }
        /* B group i starts after i delimiters. Search backwards by map, date and lastTime: no excludeFlags may
         * be set and at least one requireAny flag must be set. */
        for (i = 0; i < sComuTableEmptyRecords; i++)
        {
            talkB = K_Data_FindActiveComuRecord(K_Data_GetEmptyComuRecord(i));
            if (talkB != NULL)
            {
                match = (const FieldRuntimeResourceNode*)header->records;
                for (j = 0; j < header->recordCount; j++, match++)
                {
                    if (match->modelMajorId == MODEL_TYPE_FLD && match->modelMinorId == FLDFBN_EDITOR_MODEL_ID &&
                        match->resourceId == (u16)RESRC_MAKE_TYPEID(talkB->id, RESRC_TYPE_MODELNPC))
                    {
                        if (talkB->areaId != 0 || talkB->roomId != 0)
                        {
                            gFldTalkModelSupplied = 1;
                            K_Field_Get()->models[count] = mdlCreateAndResolvePath(talkB->areaId, talkB->roomId, 0);
                            K_Field_Get()->modelMeta[count].sourceType = 2;
                            K_Field_Get()->modelMeta[count].source.talkB = talkB;
                            K_Field_Get()->modelMeta[count].recordIndex = j;
                            K_Field_Get()->modelMeta[count].sourceIndex = i;
                            count++;
                        }
                        break;
                    }
                }
            }
        }
        K_Field_Get()->modelCount = count;
    }
    marker = (FieldRuntimeTaskNode*)record;
    for (i = 0; i < header->markerCount; i++, marker++)
    {
        resourceId = MT_Scene_CreateResType08(marker->resourceId & 0x3ff);
        rotation.x = KDraw_MatrixPitchDeg(&marker->matrix);
        rotation.y = KDraw_MatrixYawDeg(&marker->matrix);
        rotation.z = KDraw_MatrixRollDeg(&marker->matrix);
        MT_Scene_SetResPlacement(resourceId, &marker->matrix.pos, &rotation);
    }
}

// FUN_001E2E50
/* Starts the NPC models of a field from its record file (.FBN): the request's own buffer when there is no field
 * pack, else the pack's cached "field/pack/fAAA_BBB_CCC.FBN" (handed back through outFile for K_FldFBN_PlaceNpcModels).
 * Returns 0 while the request is still loading. */
u32 K_FldFBN_StartNpcModels(HCdvd* request, void** outFile, u16 majorId, u16 minorId, s16 variant)
{
    char path[0x40];
    u32 fileSize;
    FieldNpcFileHeader* header;

    gFldTalkModelSupplied = 0;
    if (request == NULL)
    {
        return 1;
    }
    *outFile = NULL;
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        if (H_Cdvd_IsFileLoaded(request) != 0)
        {
            FbnCreateModels(request->request.fileMemory);
            return 1;
        }
    }
    else
    {
        sprintf(path, "field/pack/f%03d_%03d_%03d.FBN", majorId, minorId, variant);
        header = H_Cdvd_CacheFindFile(path, &fileSize);
        if (header != NULL)
        {
            *outFile = header;
            FbnCreateModels(header);
        }
        return 1;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on /* measured: K_FldFBN_PlaceNpcModels 0 edits with opt_loop_invariants on, 3 without (the metadata element address is formed base first) */
// FUN_001E3940
/* Places the NPCs of a field from its record file once every model has streamed in: creates the NPC resource of
 * each record, puts the model and a clone of the base model at the recorded matrix, copies type / value / source
 * type and the talk entry (start animation, optional scale, the icon over the NPC), then frees the model lists.
 * Returns 0 while a model is still loading. `file` is the buffer the pack loader handed over; without a field pack
 * the request's own buffer is used. The middle arm of that choice is a copy the compiler removes, which leaves
 * retail's `beqz; b` pair (0x001e3a1c). */
s32 K_FldFBN_PlaceNpcModels(HCdvd* request, struct FieldNpcFileHeader* file)
{
    FieldNpcFileHeader* header;
    u8* records;
    u32 i;
    u32 j;

    if (request == NULL)
    {
        return 1;
    }
    for (i = 0; i < K_Field_Get()->modelCount; i++)
    {
        if (mdlStreamRead(K_Field_Get()->models[i]) == 0)
        {
            return 0;
        }
    }
    if (K_Data_ChkFldBaseMdlStream() == 0)
    {
        return 0;
    }
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        header = request->request.fileMemory;
    }
    else if (file != NULL)
    {
        header = file;
    }
    else
    {
        return 1;
    }
    records = header->records;
    for (j = 0; j < K_Field_Get()->modelCount; j++)
    {
        RwV3d rotation;
        u8 shadow = 3;
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        FieldRuntimeResourceNode* record;
        ResrcModelNpc* resource;
        u16 resourceId;
        RwV3d scale;

        record = (FieldRuntimeResourceNode*)(records + header->recordSize * K_Field_Get()->modelMeta[j].recordIndex);
        if (header->version > 0x10000)
        {
            shadow = record->shadowType;
        }
        /* Retail masks resId to ten bits (0x001e3ac4) and shadow to a byte (0x001e3ac8) for the u16
         * shadowParam. The byte defaults to 3 through version 0x10000. The returned ID goes straight to the
         * visibility and placement calls without a zero check. */
        resourceId = MT_Scene_CreateResModelNpc(record->resourceId & 0x3ff, shadow, K_Field_Get()->models[j]);
        SceneDraw_SetResVisibleChecked(resourceId, 1);
        resource = (ResrcModelNpc*)MT_Scene_GetRes(resourceId);
        *mdlGetMatrix(K_Field_Get()->models[j]) = record->matrix;
        rotation.x = KDraw_MatrixPitchDeg(&record->matrix);
        rotation.y = KDraw_MatrixYawDeg(&record->matrix);
        rotation.z = KDraw_MatrixRollDeg(&record->matrix);
        MT_Scene_SetResPlacement(resourceId, &record->matrix.pos, &rotation);
        RwMatrixUpdate(mdlGetMatrix(K_Field_Get()->models[j]));
        K_FldFrame_CtlSetSphereCollisRadius(resource->collisCtlTask, record->collisionRadius);
        K_FldShadow_SetRingRadius(resource->renderTexShadowTask, record->shadowRadius);
        scale.x = record->collisionRadius;
        scale.y = record->collisionRadius;
        scale.z = record->collisionRadius;
        resource->baseMdl = mdlClone(gFldBaseMdl);
        mdlRotate(resource->baseMdl, &axis, rotation.y, rwCOMBINEPOSTCONCAT);
        mdlScale(resource->baseMdl, &scale, rwCOMBINEPOSTCONCAT);
        mdlTranslate(resource->baseMdl, &record->matrix.pos, rwCOMBINEPOSTCONCAT);
        mdlUpdate(resource->baseMdl);
        if (record->flags & FLDFBN_NPC_FLAG_CUSTOM_LIGHT)
        {
            resource->base.flags |= RESRC_FLAG_CUSTOM_LIGHT;
        }
        else
        {
            resource->base.flags &= ~RESRC_FLAG_CUSTOM_LIGHT;
        }
        resource->fieldType = record->type;
        resource->fieldValue = record->value;
        /* sourceType comes from the record, talkKind from model metadata. Kind 2 creates the field icon task if
         * talkB->iconFlag is not 0xff. */
        resource->sourceType = record->sourceType;
        resource->talkKind = K_Field_Get()->modelMeta[j].sourceType;
        if (resource->talkKind == 1)
        {
            resource->talkA = K_Field_Get()->modelMeta[j].source.talkA;
            if (resource->talkA->scale != 0.0f)
            {
                RwV3d talkScale;

                talkScale.x = talkScale.y = talkScale.z = resource->talkA->scale;
                mdlScale(resource->mdl, &talkScale, rwCOMBINEPRECONCAT);
            }
            mdlAnimSet(resource->mdl, 0, resource->talkA->animId, 8, 1);
        }
        else if (resource->talkKind == 2)
        {
            resource->talkB = K_Field_Get()->modelMeta[j].source.talkB;
            mdlAnimSet(resource->mdl, 0, resource->talkB->animId, 8, 1);
            if (resource->talkB->iconFlag != 0xff)
            {
                s32 icon = 3;

                if (datGetFlag(resource->talkB->iconFlag + FLG_COMU_REVERSED_BASE) != 0)
                {
                    icon = 2;
                }
                else if (datGetFlag(resource->talkB->iconFlag + FLG_COMU_BROKEN_BASE) != 0)
                {
                    icon = 1;
                }
                resource->unkTask = K_Support_CreateFieldIconDrawTask(resource->collisCtlTask, icon, 0x1058);
                K_Support_SetFieldIconModel(resource->unkTask, resource->mdl);
                K_Support_SetFieldIconVisible(resource->unkTask, 1);
            }
            K_Data_ReleaseModelDescriptor(&K_Field_Get()->modelMeta[j]);
        }
    }
    RwFree(K_Field_Get()->models);
    RwFree(K_Field_Get()->modelMeta);
    if (header->version <= 0x10000)
    {
        K_SceneDraw_DebugTextReturnNull(0, 0, 0x184, "CAUTION!! READ OLD VER FBN DATA");
    }
    K_Field_Get()->modelCount = 0;
    K_Field_Get()->models = NULL;
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        H_Cdvd_Destroy(request);
    }
    return 1;
}
#pragma pop
