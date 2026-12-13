#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "temporary.h"
#include "include_asm.h"
#include "Event/mt_evtNode.h"
#include "Main/g_data.h"
#include "comuSasoi.h"
#include "comuTimerSequence.h"
#include "Script/scrComuCommand.h"
#include "Event/mt_evtMenu.h"
#include "Event/mt_evtMovie.h"
#include "Scene/mt_scene.h"
#include "Event/mt_miscTwinTypes.h"
#include "Event/mt_motionInterp.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "rw/ps2/rtfs_abi.h"
#include "Event/mt_misc.h"
#include "Event/mt_evtMain.h"
#include "Event/mt_evtMisc.h"
#include "Event/mt_evtLoadSave.h"
#include "Event/mt_evtCustomEvent.h"
#include "Event/mt_evtCutin.h"
#include "Main/Battle/Data/datCalc.h"
#include "Scene/mt_sceneFunc.h"
#include "pcId.h"
#include "Event/mt_evtIds.h"



typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
typedef u8 bool;








/* Event-work callees used by the typed starters below. */
void evtSetMajorNo(EvtEventWork* work, u32 majorNo);
void evtSetMinorNo(EvtEventWork* work, u32 minorNo);

/* Region 0x390000-0x3CFFFF recovered prototypes */
void evtSaveWriteSectionTable(void* file, s32 mode, EvtEventWork* work);
void evtSaveWriteRecords(void* file, s32 mode, EvtEventWork* work);
/* RwFopen and RwFclose of the RenderWare file system (named RwFclose at 0x004c0370; the open call is the unnamed function at 0x004c0240). */
extern void* func_004c0240(const char* path, const char* mode);
extern void RwFclose(void* file);
void evtLoadCtlCamNode(EvtSceneSource* source, EvtEventWork* work);
void evtLoadKomaNodes(EvtSceneSource* source, EvtEventWork* work);
void evtLoadPackUnitModel(EvtEventWork* work, EvtNode* node);
void* evtCustomEventGetPackModel(EvtEventWork* work, s32 index, u32* size, u32* outId);
void evtLoadPackUnitNodes(EvtSceneSource* source, EvtEventWork* work);
void evtCustomEventLoadAttachModelList(EvtEventWork* work);
void evtCustomEventLoadPackModelList(EvtEventWork* work);
void evtMessageWindowSetNumberArg(EvtMessageWindow* window, s32 slot, s32 value);
u8* comuGetEventPlaceName(u8 index);
u8* comuGetLinkTitle(s32 socialLink);
u8* comuGetLinkShortName(s32 socialLink);


/* Region call-cast macros */

#undef evtSaveWriteSectionTable
/* File header and section table entry of a saved scene event file (written by evtSaveWriteSectionTable ahead of the section data). */
typedef struct EvtScenePmHeader
{
    u8 byte00;             /* 0x00 */
    u8 byte01;             /* 0x01 */
    s16 half02;            /* 0x02 */
    s32 totalSize;         /* 0x04: size of the whole file */
    u8 magic[3];           /* 0x08: "PMD" */
    u8 version;            /* 0x0b: '2' for the event file, '3' for the special-record file */
    s32 word0c;            /* 0x0c */
    s32 sectionCount;      /* 0x10 */
    s32 word14;            /* 0x14: 0xc */
    s32 word18;            /* 0x18 */
    s32 word1c;            /* 0x1c */
} EvtScenePmHeader;
typedef struct EvtScenePmSection
{
    s32 id;                /* section number 0..0x1b */
    s32 size;              /* bytes per element */
    s32 count;             /* element count */
    s32 offset;            /* file offset of the first element */
} EvtScenePmSection;
extern s32 evtWorkCountNodesOfKind(s32 kind, EvtEventWork* work);
extern s32 evtWorkCountNodes(EvtEventWork* work);
extern s32 evtWorkCountChildrenByGroup(s32 mode, EvtEventWork* work);

/* measured: opt_lifetimes on splits the node/child cursors of the thirteen numbering loops into short ranges ($a0/$v1 instead of saved registers,
 * 638 -> 191 edits) and opt_loop_invariants on keeps each loop's kind constant in a register (191 -> 79). The remaining differences were three
 * spellings: the running size starts as `totalSize = 0; totalSize += 0x20;` (an `= 0x20` folds to one instruction), the file's path-block size is
 * formed before the switch, and `sectionCount++` (not `= 3`) after the first section. The version byte is `(s8)mode + '0'`: retail narrows the mode to
 * a byte before adding (the compares use the raw register, so the parameter is not narrower than s32: that costs 443 edits). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Index child effects and paths, then write the 32-byte PMD header and 16-byte directory entries with
 * file-relative byte offsets. PM2 lists scene sections, PM3 only child records. PM1 asserts and returns. */
// FUN_0038DAD0
void evtSaveWriteSectionTable(void* file, s32 mode, EvtEventWork* work)
{
    EvtScenePmHeader header;
    EvtScenePmSection section;
    EvtNode* node;
    EvtChildNode* child;
    s32 sectionCount;
    s32 offset;
    s32 totalSize;
    s32 kind0Count;
    s32 kind1Count;
    s32 childCount;
    s32 recordSize;
    s32 nameCount;
    s32 nameSize;
    s32 kind2Count;
    s32 kind2Size;
    s32 slightCount;
    s32 slightSize;
    s32 sfogCount;
    s32 sfogSize;
    s32 blur2Count;
    s32 blur2Size;
    s32 mblurCount;
    s32 mblurSize;
    s32 dblurCount;
    s32 dblurSize;
    s32 filterCount;
    s32 filterSize;
    s32 mfilterCount;
    s32 mfilterSize;
    s32 rblurCount;
    s32 rblurSize;
    s32 hblurCount;
    s32 hblurSize;
    s32 nodeCount;
    s32 nodeSize;
    s32 rainCount;
    s32 rainSize;
    s32 pathCount;
    s32 pathSize;
    s32 id;

    sectionCount = 0;
    offset = 0;
    if (mode == EVT_PM_FILE_PM1)
    {
        K_Assert("mt_evtLoadSave.c", 0x1fe);
        return;
    }
    kind0Count = evtWorkCountNodesOfKind(EVT_NODE_KIND_STAGE, work);
    kind1Count = evtWorkCountNodesOfKind(EVT_NODE_KIND_UNIT, work);
    childCount = evtWorkCountChildrenByGroup(mode, work);
    recordSize = childCount * 0x3c;
    nameCount = work->shortNameCount;
    nameSize = nameCount << 5;
    kind2Count = evtWorkCountNodesOfKind(EVT_NODE_KIND_CAMERA, work);
    kind2Size = kind2Count << 4;

    slightCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_SLIGHT)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindSlight.half0a = slightCount;
                slightCount++;
            }
        }
    }
    slightSize = slightCount * 0x30;

    sfogCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_SFOG)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->duration = sfogCount;
                sfogCount++;
            }
        }
    }
    sfogSize = sfogCount << 5;

    blur2Count = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_BLUR2)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindBlur2.half02 = blur2Count;
                blur2Count++;
            }
        }
    }
    blur2Size = blur2Count * 0x28;

    mblurCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_MBLUR)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindMblur.half02 = mblurCount;
                mblurCount++;
            }
        }
    }
    mblurSize = mblurCount * 0x2c;

    dblurCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_DBLUR)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindDblur.half02 = dblurCount;
                dblurCount++;
            }
        }
    }
    dblurSize = dblurCount * 0x2c;

    filterCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_FILTER)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindFilter.half02 = filterCount;
                filterCount++;
            }
        }
    }
    filterSize = filterCount * 0x18;

    mfilterCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_MFILTER)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindMfilter.half02 = mfilterCount;
                mfilterCount++;
            }
        }
    }
    mfilterSize = mfilterCount * 0x24;

    rblurCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_RBLUR)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindRblur.half02 = rblurCount;
                rblurCount++;
            }
        }
    }
    rblurSize = rblurCount * 0x2c;

    hblurCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_HBLUR)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindHblur.half02 = hblurCount;
                hblurCount++;
            }
        }
    }
    hblurSize = hblurCount * 0x28;

    nodeCount = evtWorkCountNodes(work);
    nodeSize = nodeCount * 0x14;

    rainCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        if (node->kind == EVT_NODE_KIND_RAIN)
        {
            for (child = node->childHead; child != NULL; child = child->next)
            {
                child->payload.kindRain.half02 = rainCount;
                rainCount++;
            }
        }
    }
    rainSize = rainCount << 6;

    pathCount = 0;
    for (node = work->nodeList; node != NULL; node = node->next)
    {
        for (child = node->childHead; child != NULL; child = child->next)
        {
            if (evtChildHasPathBlock(child) != 0)
            {
                child->pathIndex = pathCount;
                pathCount++;
            }
        }
    }
    printf("path data no=%d\n", pathCount);

    pathSize = pathCount * 0x130;
    totalSize = 0;
    totalSize += 0x20;
    switch (mode)
    {
    case EVT_PM_FILE_PM1:
        break;
    case EVT_PM_FILE_PM2:
        sectionCount = 2;
        if (nameCount > 0)
        {
            sectionCount++;
        }
        if (kind2Count > 0)
        {
            sectionCount++;
        }
        if (slightCount > 0)
        {
            sectionCount++;
        }
        if (sfogCount > 0)
        {
            sectionCount++;
        }
        if (blur2Count > 0)
        {
            sectionCount++;
        }
        if (mblurCount > 0)
        {
            sectionCount++;
        }
        if (dblurCount > 0)
        {
            sectionCount++;
        }
        if (filterCount > 0)
        {
            sectionCount++;
        }
        if (mfilterCount > 0)
        {
            sectionCount++;
        }
        if (rblurCount > 0)
        {
            sectionCount++;
        }
        if (hblurCount > 0)
        {
            sectionCount++;
        }
        if (nodeCount > 0)
        {
            sectionCount++;
        }
        if (rainCount > 0)
        {
            sectionCount++;
        }
        if (pathCount > 0)
        {
            sectionCount++;
        }
        offset = totalSize + sectionCount * 0x10;
        totalSize = offset;
        totalSize += nameSize;
        totalSize += 0x24;
        totalSize += recordSize;
        totalSize += kind2Size;
        totalSize += slightSize;
        totalSize += sfogSize;
        totalSize += blur2Size;
        totalSize += mblurSize;
        totalSize += dblurSize;
        totalSize += filterSize;
        totalSize += mfilterSize;
        totalSize += rblurSize;
        totalSize += nodeSize;
        totalSize += hblurSize;
        totalSize += rainSize;
        totalSize += pathSize;
        break;
    case EVT_PM_FILE_PM3:
        sectionCount = 1;
        offset = totalSize + 0x10;
        totalSize = offset + recordSize;
        break;
    }

    header.byte00 = 0;
    header.byte01 = 0;
    header.half02 = 0;
    header.totalSize = totalSize;
    header.magic[0] = 'P';
    header.magic[1] = 'M';
    header.magic[2] = 'D';
    header.version = (s8)mode + '0';
    header.word0c = 0;
    header.sectionCount = sectionCount;
    header.word14 = 0xc;
    header.word18 = 0;
    header.word1c = 0;
    RwFwrite(&header, 0x20, 1, file);

    for (id = 0; id < 0x1c; id++)
    {
        section.id = id;
        section.size = 0;
        section.count = 0;
        section.offset = 0;
        switch (id)
        {
        case EVT_PM2_SECTION_INFO:
            if (mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x24;
                section.count = 1;
            }
            break;
        case EVT_PM1_SECTION_02:
            if (mode == EVT_PM_FILE_PM1)
            {
                section.size = 0x10;
                section.count = kind0Count;
            }
            break;
        case EVT_PM1_SECTION_CUSTOM_ENTRIES:
            if (mode == EVT_PM_FILE_PM1)
            {
                section.size = 0x20;
                section.count = kind1Count;
            }
            break;
        case EVT_PM2_SECTION_RECORDS:
            if (mode == EVT_PM_FILE_PM2 || mode == EVT_PM_FILE_PM3)
            {
                section.size = 0x3c;
                section.count = childCount;
            }
            break;
        case EVT_PM2_SECTION_NODE_NAMES:
            if (nameCount > 0 && mode != EVT_PM_FILE_PM3)
            {
                section.size = 0x20;
                section.count = nameCount;
            }
            break;
        case EVT_PM2_SECTION_CAMERA_KEYS:
            if (kind2Count > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x10;
                section.count = kind2Count;
            }
            break;
        case EVT_PM2_SECTION_SLIGHT_BLOCKS:
            if (slightCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x30;
                section.count = slightCount;
            }
            break;
        case EVT_PM2_SECTION_SFOG_BLOCKS:
            if (sfogCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x20;
                section.count = sfogCount;
            }
            break;
        case EVT_PM2_SECTION_BLUR2_BLOCKS:
            if (blur2Count > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x28;
                section.count = blur2Count;
            }
            break;
        case EVT_PM2_SECTION_MBLUR_BLOCKS:
            if (mblurCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x2c;
                section.count = mblurCount;
            }
            break;
        case EVT_PM2_SECTION_DBLUR_BLOCKS:
            if (dblurCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x2c;
                section.count = dblurCount;
            }
            break;
        case EVT_PM2_SECTION_RBLUR_BLOCKS:
            if (rblurCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x2c;
                section.count = rblurCount;
            }
            break;
        case EVT_PM2_SECTION_HBLUR_BLOCKS:
            if (hblurCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x28;
                section.count = hblurCount;
            }
            break;
        case EVT_PM2_SECTION_FILTER_BLOCKS:
            if (filterCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x18;
                section.count = filterCount;
            }
            break;
        case EVT_PM2_SECTION_MFILTER_BLOCKS:
            if (mfilterCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x24;
                section.count = mfilterCount;
            }
            break;
        case EVT_PM2_SECTION_KEYS:
            if (nodeCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x14;
                section.count = nodeCount;
            }
            break;
        case EVT_PM2_SECTION_RAIN_BLOCKS:
            if (rainCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x40;
                section.count = rainCount;
            }
            break;
        case EVT_PM2_SECTION_BEZIER_PATHS:
            if (pathCount > 0 && mode == EVT_PM_FILE_PM2)
            {
                section.size = 0x130;
                section.count = pathCount;
            }
            break;
        case EVT_PM1_SECTION_MESSAGE:
        case EVT_PM1_SECTION_FILES:
        case EVT_PM1_SECTION_08:
        case EVT_PM1_SECTION_09:
        case EVT_PM1_SECTION_10:
        case EVT_PM1_SECTION_11:
        case EVT_PM1_SECTION_12:
        case EVT_PM1_SECTION_NAME_REFS:
        case EVT_PM1_SECTION_23:
        case EVT_PM1_SECTION_CUTIN_TABLE:
            break;
        default:
            K_Assert("mt_evtLoadSave.c", 0x324);
            break;
        }
        if (section.size != 0 || section.count != 0)
        {
            section.offset = offset;
            offset += section.size * section.count;
            RwFwrite(&section, 0x10, 1, file);
        }
    }
}
#pragma pop



/* measured: evtSaveWriteRecords nd 178 -> 0 with propagation disabled (typed payload copy). */
#pragma push
#pragma opt_propagation off
/* Editor save: writes a filtered child stream of the event's nodes as 0x3c-byte scene records. Neither normal call writes every kind: mode 2 (PM2) leaves out the
 * ADX_SE and BGM kinds (5 and 19) and mode 3 (PM3) writes only those. */
// FUN_0038E660
void evtSaveWriteRecords(void* file, s32 mode, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;

    for (node = work->nodeList; node != NULL; node = node->next) {
        child = node->childHead;
        if (mode == 2) {
            if (node->kind == EVT_NODE_KIND_ADX_SE || node->kind == EVT_NODE_KIND_ADX_BGM) {
                continue;
            }
        } else if (mode == 3) {
            if (node->kind == EVT_NODE_KIND_ADX_SE || node->kind == EVT_NODE_KIND_ADX_BGM) {
                /* Include this node in the special-record stream. */
            } else {
                continue;
            }
        }
        for (; child != NULL; child = child->next) {
            EvtSceneRecord record;
            s32 i;

            record.type = node->kind;
            record.startFrame = child->start;
            record.duration = child->duration;
            record.value = child->value;
            record.key = node->resTypeId;
            record.blockIndex = child->pathIndex;
            record.area = child->area;
            printf("save obj->resid =%d  pathIdx=%d\n", node->resTypeId, record.blockIndex);
            for (i = 0; i < 10; i++) {
                const f32* source = child->payload.words + i;
                f32* dest = record.payload.words + i;
                *dest = *source;
            }
            switch (node->kind) {
            case EVT_NODE_KIND_BLUR:
                if (child->payload.timing.endFrame == 0 && child->payload.timing.alternateEndFrame == 0) {
                    record.duration = 0;
                } else if (child->next != NULL) {
                    record.duration = child->next->start - child->start;
                } else {
                    record.duration = work->limitMax - child->start;
                }
                break;
            }
            RwFwrite(&record, sizeof(record), 1, file);
        }
    }
}
#pragma pop


#undef evtSaveScene
/* Writes every child block of the nodes of one kind: the 0x20-0x40 byte records the scene loader reads back. */
static inline void evtWriteChildBlocks(void* file, EvtEventWork* work, s32 kind, u32 size)
{
    EvtNode* node;
    EvtChildNode* child;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == kind) {
            for (child = node->childHead; child != NULL; child = child->next) {
                RwFwrite(child->ownedBlock48, size, 1, file);
            }
        }
    }
}

/* The open check of the scene event file writer (assert line 0x536): both handles must be valid. */
static inline void evtAssertFilesOpen(void* pm2File, void* pm3File)
{
    if (pm2File == NULL || pm3File == NULL) {
        K_Assert("mt_evtLoadSave.c", 0x536);
    }
}

/* Scene event file writer: opens the pm2 and pm3 files of the current event, writes the section tables (evtSaveWriteSectionTable), the
 * node-kind sections (header, short names, records, node table, rain and path blocks) and the special-record stream
 * (evtSaveWriteRecords), and closes both. */
// FUN_0038E860
u32 evtSaveScene(s32 enable, EvtEventWork* work)
{
    char pm2Path[0x40];
    char pm3Path[0x40];
    char pm1Path[0x40];
    void* pm2File;
    void* pm3File;
    EvtNode* last;
    EvtNode* owner;
    EvtNode* node;
    EvtChildNode* child;
    s32 section;
    s32 i;

    last = work->nodeList;
    while (last != NULL) {
        last = last->next;
    }
    if (enable == 0) {
        return 1;
    }
    evtPMBuildHddFilePaths(gEvtMajorNo, gEvtMinorNo, pm1Path, pm2Path, pm3Path);
    pm2File = func_004c0240(pm2Path, "wb");
    /* The second handle is stored and passed on in one expression: retail tests the call's result itself (`bnez $v0` at
     * 0x0038e90c, after the copy into $s1), where a separate assignment tests the saved copy (1 edit; so do an
     * assignment inside the condition and every `!` / `== 0` spelling). */
    evtAssertFilesOpen(pm2File, pm3File = func_004c0240(pm3Path, "wb"));
    evtSaveWriteSectionTable(pm2File, 2, work);
    for (section = 0; section < 0x1c; section++) {
        switch (section) {
        case EVT_PM2_SECTION_INFO: {
            EvtSceneInfo header;

            header = work->sceneInfo;
            header.startFrame = work->startFrame;
            header.endFrame = work->limitMax;
            header.frameCount = work->limit;
            header.word0c = work->word2a4;
            printf("save cut field majorno=%d minorno=%d\n", header.fieldMajor, header.fieldMinor);
            RwFwrite(&header, sizeof(header), 1, pm2File);
            break;
        }
        case EVT_PM2_SECTION_NODE_NAMES:
            for (i = 0; i < work->shortNameCount; i++) {
                RwFwrite(work->shortNames[i], 0x20, 1, pm2File);
            }
            break;
        case EVT_PM2_SECTION_RECORDS:
            evtSaveWriteRecords(pm2File, 2, work);
            break;
        case EVT_PM2_SECTION_CAMERA_KEYS:
            for (node = work->nodeList; node != NULL; node = node->next) {
                if (node->kind == EVT_NODE_KIND_CAMERA) {
                    s32 key[4];

                    key[0] = node->nameIndex;
                    key[1] = 0;
                    key[2] = 0;
                    key[3] = 0;
                    RwFwrite(key, 0x10, 1, pm2File);
                }
            }
            break;
        case EVT_PM2_SECTION_SLIGHT_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_SLIGHT, 0x30);
            break;
        case EVT_PM2_SECTION_SFOG_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_SFOG, 0x20);
            break;
        case EVT_PM2_SECTION_BLUR2_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_BLUR2, 0x28);
            break;
        case EVT_PM2_SECTION_MBLUR_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_MBLUR, 0x2c);
            break;
        case EVT_PM2_SECTION_DBLUR_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_DBLUR, 0x2c);
            break;
        case EVT_PM2_SECTION_FILTER_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_FILTER, 0x18);
            break;
        case EVT_PM2_SECTION_MFILTER_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_MFILTER, 0x24);
            break;
        case EVT_PM2_SECTION_RBLUR_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_RBLUR, 0x2c);
            break;
        case EVT_PM2_SECTION_HBLUR_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_HBLUR, 0x28);
            break;
        case EVT_PM2_SECTION_KEYS:
            for (node = work->nodeList; node != NULL; node = node->next) {
                EvtSceneNodeRecord record;

                memset(&record, 0, sizeof(record));
                record.kind = node->kind;
                record.param = node->slot;
                record.word08 = node->nameIndex;
                record.frameOffset = node->frameOffset;
                record.mode = node->byte22;
                record.byte07 = node->byte23;
                record.targetResourceId = node->targetResourceId;
                RwFwrite(&record, sizeof(record), 1, pm2File);
            }
            printf("save object table\n");
            break;
        case EVT_PM2_SECTION_RAIN_BLOCKS:
            evtWriteChildBlocks(pm2File, work, EVT_NODE_KIND_RAIN, 0x40);
            printf("save rain data\n");
            break;
        case EVT_PM2_SECTION_BEZIER_PATHS:
            for (owner = work->nodeList; owner != NULL; owner = owner->next) {
                for (child = owner->childHead; child != NULL; child = child->next) {
                    if (evtChildHasPathBlock(child) != 0) {
                        RwFwrite(child->ownedPath, 0x130, 1, pm2File);
                    }
                }
            }
            printf("save path data\n");
            break;
        }
    }
    if (pm2File != NULL) {
        RwFclose(pm2File);
    }
    evtSaveWriteSectionTable(pm3File, 3, work);
    for (section = 0; section < 0x1c; section++) {
        switch (section) {
        case EVT_PM2_SECTION_RECORDS:
            evtSaveWriteRecords(pm3File, 3, work);
            break;
        }
    }
    if (pm3File != NULL) {
        RwFclose(pm3File);
    }
    printf("save pm3 file\n");
    return 1;
}


/* Creates the UNIT nodes of the already loaded scene resources (hero and NPCs) and takes over the scene light
 * colours. */
// FUN_0038F0F0
void evtLoadSceneResourceNodes(EvtEventWork* work)
{
    ResrcModelChar* hero;
    s32 count;
    s32 i;
    ResrcManager* manager;
    ResrcModelNpc* npc;
    const ResrcLightNpc* light;
    const RwRGBA* color;
    EvtNode* node;
    const u16 heroResId = RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR);

    manager = MT_Scene_GetResManager();
    if (manager != NULL) {
        hero = (ResrcModelChar*)MT_Scene_GetRes(heroResId);
        if (hero != NULL) {
            node = evtNodeCreate(EVT_NODE_KIND_UNIT, work);
            evtNodeBindResource(node, heroResId, &hero->base);
            node->nameIndex = -1;
            node->word14 = 0;
            node->position = hero->base.position;
            node->rotation = hero->base.rotation;
            /* Retail promotes each position to double (fptodp at 0038f1b0/1c0/1d0)
             * but uses integer conversions in the debug format. Preserve that bug. */
            printf("x=%d y=%d z=%d\n", (double)hero->base.position.x,
                   (double)hero->base.position.y, (double)hero->base.position.z);
            color = mdlGetColor(hero->mdl);
            node->color = *color;
        } else {
            evtNodeBindResource(evtNodeCreate(EVT_NODE_KIND_UNIT, work), heroResId, NULL);
        }
        count = resrcMngGetTotalResInList(manager, RESRC_TYPE_MODELNPC);
        npc = (ResrcModelNpc*)resrcMngGetListHead(manager, RESRC_TYPE_MODELNPC);
        printf("npc unit no=%d \n", count);
        i = 0;
        while (i < count) {
            evtNpcDeactivateIfHidden(npc);
            node = evtNodeCreateBound(EVT_NODE_KIND_UNIT, work, npc->base.resTypeId, &npc->base);
            node->nameIndex = -1;
            node->word14 = 0;
            node->position = npc->base.position;
            node->rotation = npc->base.rotation;
            printf("x=%d y=%d z=%d\n", (double)npc->base.position.x,
                   (double)npc->base.position.y, (double)npc->base.position.z);
            color = mdlGetColor(npc->mdl);
            node->color = *color;
            i++;
            npc = (ResrcModelNpc*)npc->base.next;
        }
        light = (const ResrcLightNpc*)resrcMngGetListHead(manager, RESRC_TYPE_LIGHTNPC);
        if (light != NULL) {
            work->sceneAmbientColor = light->ambColor;
            work->sceneDirectionalColor = light->dirColor;
            work->sceneDirectionalMatrix = light->dirMat;
        }
    }
}


#undef evtLoadChildFromRecord
/* measured: evtLoadChildFromRecord needs opt_propagation off for the four-halfword area copy (the old volatile temporary is gone), as in evtLoadFieldObjNodes. */
#pragma push
#pragma opt_propagation off
/* Fills a child node from the scene source's record `index` (area, payload, path block). */
// FUN_0038F440
void evtLoadChildFromRecord(EvtSceneSource* source, EvtChildNode* child, s32 index)
{
    EvtChildPayload* payload;
    EvtShortQuad quad;
    s32 format;
    s32 blockIndex;

    quad = source->records[index].area;
    child->area = quad;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.choices.operation = payload->choices.operation;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.init.word04 = payload->init.word04;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.init.word08 = payload->init.word08;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.init.word0c = payload->init.word0c;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.init.word10 = payload->init.word10;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.init.word14 = payload->init.word14;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.init.word18 = payload->init.word18;
    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
        payload = (EvtChildPayload*)source->packedRecords[index].payload;
    } else {
        payload = &source->records[index].payload;
    }
    child->payload.init.word1c = payload->init.word1c;
    if (child->kind == EVT_NODE_KIND_UNIT) {
        child->payload.init.word20 = 0;
    } else if (child->kind == EVT_NODE_KIND_PACK_UNIT) {
        if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
            payload = (EvtChildPayload*)source->packedRecords[index].payload;
        } else {
            payload = &source->records[index].payload;
        }
        child->payload.init.word20 = payload->init.word20;
    }
    format = source->header->format;
    if (format < 0xc) {
        if (child->kind == EVT_NODE_KIND_UNIT) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[index].payload;
            } else {
                payload = &source->records[index].payload;
            }
            child->payload.init.word24 = payload->init.word20;
        }
    } else {
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            payload = (EvtChildPayload*)source->packedRecords[index].payload;
        } else {
            payload = &source->records[index].payload;
        }
        child->payload.init.word24 = payload->init.word24;
    }
    child->value = -1;
    switch (child->payload.choices.operation) {
    case 1:
        switch (child->payload.choices.arg04) {
        case 1:
            blockIndex = source->records[index].blockIndex;
            evtChildEnsurePathBlock(child);
            if (child->ownedPath == NULL) {
                K_Assert("mt_evtLoadSave.c", 0x6e1);
            }
            memcpy(child->ownedPath, &source->blocks[blockIndex], sizeof(EvtBezierPath));
            break;
        }
        break;
    case EVT_UNIT_MODE_MOTION_CHANGE:
        if (child->payload.h00366eb0.half18 < 10 || child->payload.h00366eb0.half18 > 500) {
            child->payload.h00366eb0.half18 = 100;
        }
        if (child->payload.h00366eb0.half1a < 10 || child->payload.h00366eb0.half1a > 500) {
            child->payload.h00366eb0.half1a = 100;
        }
        break;
    }
}
#pragma pop



#undef evtLoadChildFromRecord
#undef evtLoadUnitChildren
/* Loads the UNIT children that belong to a node's resource key from the scene records. */
// FUN_0038F8C0
void evtLoadUnitChildren(EvtSceneSource* source, EvtEventWork* work, EvtNode* node, u16 resKey)
{
    s32 i;
    s32 format;
    u16 type;
    u16 id;
    EvtSceneRecord* record;
    EvtScenePackedRecord* packed;
    EvtChildNode* child;

    if (source == NULL || node == NULL) {
        return;
    }
    if (resKey == 0) {
        return;
    }
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_UNIT) {
            record = source->records;
            record += i;
            if (resKey == record->key) {
                if (format == EVT_MOVIE_FORMAT_PACKED) {
                    packed = &source->packedRecords[i];
                    id = packed->startFrame;
                } else {
                    id = record->startFrame;
                }
                child = (EvtChildNode*)evtNodeCreateChild(node, id, work);
                evtLoadChildFromRecord(source, child, i);
            }
        }
    }
}
#undef evtLoadCtlCamNode
/* Initial light rotation, retail 006a0bf8. */
static const RwV3d sInitialEventLightRotation = {45.0f, 0.0f, 0.0f};

/* measured: evtLoadCtlCamNode nd 603 -> 0; retain the staged area copy and
 * the separate file-format checks for each payload word. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Creates the event's two camera-type resources (initial and working) and the CTL CAM node with its children. */
// FUN_0038FA10
void evtLoadCtlCamNode(EvtSceneSource* source, EvtEventWork* work)
{
    RwV3d position;
    RwV3d origin = {0};
    RwV3d rotation;
    EvtShortQuad area;
    ResrcType07* primary;
    ResrcType07* secondary;
    s32 i;
    EvtChildNode* child;
    EvtNode* node;
    u16 id;

    rotation = sInitialEventLightRotation;
    if (MT_Scene_GetResManager() != NULL) {
        primary = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_PRIMARY);
        if (primary == NULL) {
            id = MT_Scene_CreateResType07(600);
            primary = (ResrcType07*)MT_Scene_GetRes(id);
        } else {
            id = primary->base.resTypeId;
        }
        MT_Scene_SetResPlacement(id, &origin, &rotation);
        primary->followDistance = 0.0f;
        work->initialResource = (ResrcType07*)MT_Scene_GetRes(id);
        MT_Scene_OffsetPointByRotation(&origin.x, 900.0f, 45.0f, 0.0f, 0.0f, &position.x);
        MT_Scene_SetResPlacement(id, &position, &rotation);
        secondary = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY);
        if (secondary == NULL) {
            id = MT_Scene_CreateResType07(601);
            MT_Scene_GetRes(id);
        } else {
            id = secondary->base.resTypeId;
        }
        MT_Scene_SetResPlacement(id, &position, &rotation);
        secondary = (ResrcType07*)MT_Scene_GetRes(id);
        secondary->followDistance = 0.0f;
        evtSetCameraMode(work, EVT_CAMERA_MODE_PRIMARY);
        if (work->initialResource != NULL) {
            node = evtNodeCreateBound(EVT_NODE_KIND_CTL_CAM, work, work->initialResource->base.resTypeId, 0);
            node->nameIndex = -1;
            node->word14 = 0;
            node->position = position;
            node->rotation = rotation;
            for (i = 0; i < source->recordCount; i++) {
                s32 format = source->header->format;
                u16 kind = format == EVT_MOVIE_FORMAT_PACKED ? source->packedRecords[i].type : source->records[i].type;
                if (kind == EVT_NODE_KIND_CTL_CAM) {
                    child = evtNodeCreateChild(node,
                        format == EVT_MOVIE_FORMAT_PACKED ? source->packedRecords[i].startFrame : source->records[i].startFrame, work);
                    area = source->records[i].area;
                    child->area = area;
                    child->duration = source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? source->packedRecords[i].duration : source->records[i].duration;
                    /* Read the payload from the selected on-disk record for each word. */
                    child->payload.init.word00 = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word00;
                    child->payload.init.word04 = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word04;
                    child->payload.init.word08 = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word08;
                    child->payload.init.word0c = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word0c;
                    child->payload.init.word10 = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word10;
                    child->payload.init.word14 = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word14;
                    child->payload.init.word18 = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word18;
                    child->payload.init.word1c = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word1c;
                    child->payload.init.word20 = (source->header->format == EVT_MOVIE_FORMAT_PACKED
                        ? (const EvtChildPayload*)source->packedRecords[i].payload
                        : &source->records[i].payload)->init.word20;
                }
            }
        }
    }
}
#pragma pop


#pragma opt_loop_invariants reset
#undef evtLoadBustUpNodes
/* measured: evtLoadBustUpNodes nd 303 -> 0; retain the staged area copy and
 * select the file record before loading the parent argument. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Creates the two B_UP (bust-up) channel nodes and their children. */
// FUN_0038FFB0
void evtLoadBustUpNodes(EvtSceneSource* source, EvtEventWork* work)
{
    EvtNode* nodes[2];
    EvtChildNode* child;
    EvtChildPayload* payload;
    EvtShortQuad quad;
    EvtSceneRecord* record;
    u16 type;
    s32 format;
    s32 i;
    s32 slot;

    for (i = 0; i < 2; i++) {
        nodes[i] = evtNodeCreate(EVT_NODE_KIND_B_UP, work);
        nodes[i]->nameIndex = -1;
        nodes[i]->word14 = 0;
        nodes[i]->boundResource = NULL;
        nodes[i]->slot = i;
    }
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_B_UP) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            slot = payload->choices.arg01;
            child = evtNodeCreateChild(nodes[slot],
                format == EVT_MOVIE_FORMAT_PACKED ? source->packedRecords[i].startFrame : source->records[i].startFrame, work);
            record = &source->records[i];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word08 = payload->init.word08;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word0c = payload->init.word0c;
            if (child->payload.choices.operation >= EVT_BUP_RECORD_MODE_LIMIT) {
                child->payload.init.word00 = 0;
                child->payload.init.word04 = 0;
                child->payload.init.word08 = 0;
                child->payload.init.word0c = 0;
            }
        }
    }
}
#pragma pop

/* measured: evtLoadKomaNodes nd 333 -> 0; retain sequential area stores and the
 * record-index scheduling at the child-allocation call. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Creates the three KOMA (cut-in panel) slot nodes and their children. */
// FUN_003902C0
void evtLoadKomaNodes(EvtSceneSource* source, EvtEventWork* work)
{
    EvtNode* nodes[3];
    s32 index;

    for (index = 0; index < 3; index++) {
        nodes[index] = evtNodeCreate(EVT_NODE_KIND_KOMA, work);
        nodes[index]->nameIndex = -1;
        nodes[index]->word14 = 0;
        nodes[index]->boundResource = NULL;
        nodes[index]->slot = index;
    }

    for (index = 0; index < source->recordCount; index++) {
        s32 format = source->header->format;
        u16 type;

        if (format == EVT_MOVIE_FORMAT_PACKED) {
            EvtScenePackedRecord* record = &source->packedRecords[index];
            type = record->type;
        } else {
            EvtSceneRecord* record = &source->records[index];
            type = record->type;
        }
        if (type == EVT_NODE_KIND_KOMA) {
            EvtChildPayload* payload;
            EvtChildNode* child;
            EvtShortQuad quad;
            s32 slot;
            EvtSceneRecord* record;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[index].payload;
            } else {
                payload = &source->records[index].payload;
            }
            slot = payload->h00368020.probability1;
            /* Select the start frame from the appropriate file representation. */
            child = evtNodeCreateChild(nodes[slot],
                format == EVT_MOVIE_FORMAT_PACKED ? source->packedRecords[index].startFrame : source->records[index].startFrame, work);
            record = &source->records[index];
            quad = record->area;
            child->area = quad;

            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[index].payload;
            } else {
                payload = &source->records[index].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[index].payload;
            } else {
                payload = &source->records[index].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[index].payload;
            } else {
                payload = &source->records[index].payload;
            }
            child->payload.init.word08 = payload->init.word08;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[index].payload;
            } else {
                payload = &source->records[index].payload;
            }
            child->payload.init.word0c = payload->init.word0c;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[index].payload;
            } else {
                payload = &source->records[index].payload;
            }
            child->payload.init.word10 = payload->init.word10;
        }
    }
}
#pragma pop

#undef evtLoadP3EffNodes
/* measured: evtLoadP3EffNodes needs opt_propagation off; without it the four-halfword area copy skips its stack slot (same as evtLoadFieldObjNodes). */
#pragma push
#pragma opt_propagation off
/* Creates the P3EFF (effect) node and its children when the event has effect files. */
// FUN_003905F0
void evtLoadP3EffNodes(EvtSceneSource* source, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    EvtChildPayload* payload;
    EvtShortQuad quad;
    EvtScenePackedRecord* packed;
    EvtSceneRecord* record;
    u16 id;
    u16 type;
    s32 format;
    s32 i;

    if (work->effectTable->count <= 0) {
        return;
    }
    node = (EvtNode*)evtNodeCreate(EVT_NODE_KIND_P3EFF, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_P3EFF) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                packed = &source->packedRecords[i];
                id = packed->startFrame;
            } else {
                record = &source->records[i];
                id = record->startFrame;
            }
            child = (EvtChildNode*)evtNodeCreateChild(node, id, work);
            record = &source->records[i];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.placement.position.x = payload->placement.position.x;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.placement.position.y = payload->placement.position.y;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.placement.position.z = payload->placement.position.z;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.placement.rotation.x = payload->placement.rotation.x;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.placement.rotation.y = payload->placement.rotation.y;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.placement.rotation.z = payload->placement.rotation.z;
        }
    }
}
#pragma pop
#undef evtLoadCEventNodes
/* measured: evtLoadCEventNodes needs opt_propagation off for the four-halfword area copy, as in evtLoadFieldObjNodes; the old opt_common_subs off is no longer needed. */
#pragma push
#pragma opt_propagation off
/* Creates the C-EVENT (custom event) node and its children. */
// FUN_00390920
void evtLoadCEventNodes(EvtSceneSource* source, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    EvtChildPayload* payload;
    EvtShortQuad quad;
    EvtScenePackedRecord* packed;
    EvtSceneRecord* record;
    u16 id;
    u16 type;
    s32 format;
    s32 i;
    s32 blockIndex;

    node = (EvtNode*)evtNodeCreate(EVT_NODE_KIND_C_EVENT, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_C_EVENT) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                packed = &source->packedRecords[i];
                id = packed->startFrame;
            } else {
                record = &source->records[i];
                id = record->startFrame;
            }
            child = (EvtChildNode*)evtNodeCreateChild(node, id, work);
            record = &source->records[i];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word08 = payload->init.word08;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word0c = payload->init.word0c;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word10 = payload->init.word10;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word14 = payload->init.word14;
            switch (child->payload.choices.operation) {
            case 0:
            case EVT_CEVENT_UWAKI_HAKKAKU:
                record = &source->records[i];
                blockIndex = record->blockIndex;
                if (child->ownedPath == NULL) {
                    evtChildEnsurePathBlock(child);
                }
                memcpy(child->ownedPath, &source->blocks[blockIndex], sizeof(EvtBezierPath));
                break;
            }
        }
    }
}
#pragma pop
#undef evtLoadFieldObjNodes
/* measured: evtLoadFieldObjNodes nd 264 -> 26 with opt_propagation off (the four-halfword area copy goes through its stack slot, as in retail). */
#pragma push
#pragma opt_propagation off
/* Creates the FIELDOBJ node and its children. */
// FUN_00390C90
void evtLoadFieldObjNodes(EvtSceneSource* source, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    EvtChildPayload* payload;
    EvtShortQuad quad;
    EvtScenePackedRecord* packed;
    EvtSceneRecord* record;
    u16 id;
    u16 type;
    s32 format;
    s32 i;

    node = (EvtNode*)evtNodeCreate(EVT_NODE_KIND_FIELDOBJ, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_FIELDOBJ) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                packed = &source->packedRecords[i];
                id = packed->startFrame;
            } else {
                record = &source->records[i];
                id = record->startFrame;
            }
            child = (EvtChildNode*)evtNodeCreateChild(node, id, work);
            record = &source->records[i];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word08 = payload->init.word08;
            if (child->payload.h003685c0.counterNo == 1) {
                if (child->payload.h003685c0.jumpFrame1 < 10 || child->payload.h003685c0.jumpFrame1 > 500) {
                    child->payload.h003685c0.jumpFrame1 = 100;
                }
            }
        }
    }
}
#pragma pop
#undef evtLoadPackUnitModel
/* Creates the model of a PACK-UNIT node from the event's PACK MODEL data. */
// FUN_00390EF0
void evtLoadPackUnitModel(EvtEventWork* work, EvtNode* node)
{
  u32 modelId;
  u32 modelSize;
  RwV3d position;
  void* modelData;
  Model* model;
  u16 resId;
  Resrc* modelRes;

  if (node->byte22 < 0) {
    return;
  }
  modelData = evtCustomEventGetPackModel(work, node->byte22, &modelSize, &modelId);
  if (modelData != NULL) {
    model = mdlCreateFromRmdMemory(MODEL_TYPE_NPC, modelId, modelData, modelSize, 1);
    resId = evtCustomEventResId(node->slot);
    resId = MT_Scene_CreateResModelNpc(resId, 3, model);
    MT_Scene_SetResVisibleById(resId, 1);
    position.x = (f32)(node->slot * 0x1e);
    position.y = 0.0f;
    position.z = (f32)(-(node->slot * 0x1e));
    MT_Scene_SetResPlacement(resId, &position, NULL);
    modelRes = MT_Scene_GetRes(resId);
    if (modelRes == NULL) {
      K_Assert("mt_evtLoadSave.c", 0x9b7);
    }
    evtNodeBindResource(node, resId, modelRes);
    node->color = *mdlGetColor(model);
  }
  else {
    evtNodeBindResource(node, 0, 0);
  }
}
#undef evtLoadPackUnitNodes
#undef evtLoadPackUnitModel
#undef evtLoadChildFromRecord
/* measured: default nd 22 -> nd 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
/* Creates the eight PACK-UNIT nodes, their children, key records and models. */
// FUN_00391080
void evtLoadPackUnitNodes(EvtSceneSource* source, EvtEventWork* work)
{
  EvtNode* node;
  EvtChildPayload* payload;
  EvtChildNode* child;
  u16 id;
  u16 type;
  s32 i;
  s32 slot;
  s32 format;
  EvtSceneKey* key;
  s32 k;

  slot = 0;
  while (slot < 8) {
    node = (EvtNode*)evtNodeCreate(EVT_NODE_KIND_PACK_UNIT, work);
    node->slot = slot;
    for (i = 0; i < source->recordCount; i++) {
      format = source->header->format;
      if (format == EVT_MOVIE_FORMAT_PACKED) {
        type = source->packedRecords[i].type;
      } else {
        type = source->records[i].type;
      }
      if (type == EVT_NODE_KIND_PACK_UNIT) {
        if (format == EVT_MOVIE_FORMAT_PACKED) {
          payload = (EvtChildPayload*)source->packedRecords[i].payload;
        } else {
          payload = &source->records[i].payload;
        }
        if (node->slot == payload->kindPackUnit.byte20) {
          if (format == EVT_MOVIE_FORMAT_PACKED) {
            id = source->packedRecords[i].startFrame;
          } else {
            id = source->records[i].startFrame;
          }
          child = (EvtChildNode*)evtNodeCreateChild(node, id, work);
          evtLoadChildFromRecord(source, child, i);
        }
      }
    }
    if (source->keys != NULL) {
      for (k = 0; k < source->keyCount; k++) {
        key = source->keys;
        key += k;
        if (key->sentinel != -1) {
          K_Assert("mt_evtLoadSave.c", 0x7e7);
        }
        else {
          if (node->kind != key->kind || node->slot != key->slot) {
            continue;
          }
          node->key = *key;
          break;
        }
      }
    }
    evtLoadPackUnitModel(work, node);
    slot++;
  }
}
#pragma pop
#pragma opt_loop_invariants reset
#undef evtLoadSceneNodes
#undef evtSaveWriteSectionTable
#undef evtSaveWriteRecords
#undef evtSaveScene
#undef evtLoadSceneResourceNodes
#undef evtLoadChildFromRecord
#undef evtLoadUnitChildren
#undef evtLoadCtlCamNode
#undef evtLoadBustUpNodes
#undef evtLoadKomaNodes
#undef evtLoadP3EffNodes
#undef evtLoadCEventNodes
#undef evtLoadFieldObjNodes
#undef evtLoadPackUnitModel
#undef evtLoadPackUnitNodes
/* measured: evtLoadSceneNodes nd 7848 -> 0: opt_loop_invariants on (120 -> 0 without), opt_propagation off (352 -> 0: the
 * four-halfword area copies go through their stack slots, as in evtLoadFieldObjNodes) and opt_lifetimes on (170 -> 0: each loop
 * keeps its own index and node registers). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
#pragma opt_lifetimes on
/* Builds all event nodes and children from the loaded scene source (one loader per node kind). */
// FUN_003912F0
s32 evtLoadSceneNodes(EvtSceneSource* source, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    EvtChildPayload* payload;
    EvtSceneRecord* record;
    EvtSceneKey* key;
    ComuSasoiCandidate* comuState;
    ComuSasoiRequest* request;
    u8* name;
    ComuSasoiCandidate* timerState;
    u8* comuId;
    u16 id;
    u16 type;
    u16 duration;
    s16 value;
    s32 socialLink;
    s8 arcana;
    s16 last;
    s32 eventIndex;
    s16 comuIdOut;
    s32 format;
    s32 count;
    s32 slot;
    s32 i;
    s32 k;
    s32 j;
    EvtNode* parent;
    EvtShortQuad quadKind0a;
    EvtShortQuad quadKind04;
    EvtShortQuad quadKind13;
    EvtShortQuad quadKind06;
    EvtShortQuad quadKind07;
    EvtShortQuad quadKind1c;
    EvtShortQuad quadKind1d;

    printf("start SetGameData\n");
    work->physicalCondition = datGetPhysicalCondition(PC_HERO);
    evtLoadSceneResourceNodes(work);
    evtCustomEventLoadAttachModelList(work);
    evtCustomEventLoadPackModelList(work);
    for (i = 0; i < source->nameCount; i++) {
        node = evtNodeCreate(EVT_NODE_KIND_TMX, work);
        node->nameIndex = evtFindOrAddShortName(source->names[source->nameRefs[i].index], work);
    }
    work->word74 = 0;
    printf("end pm1 load\n");
    if (source->times != NULL) {
        work->limit = source->times->frameCount;
        work->startFrame = source->times->startFrame;
        work->limitMax = source->times->endFrame;
        work->word2a4 = source->times->word0c;
        work->sceneInfo = *source->times;
        work->frame = work->startFrame;
        work->prevFrame = -1;
        if (work->frame < 0) {
            work->frame = 0;
        }
        count = work->limit - 1;
        if (count < work->frame) {
            work->frame = count;
        }
    }
    for (node = work->nodeList; node != NULL; node = node->next) {
        evtLoadUnitChildren(source, work, node, node->resTypeId);
    }
    evtLoadFieldObjNodes(source, work);
    parent = evtNodeCreate(EVT_NODE_KIND_FIELDEFF, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_FIELDEFF) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[i].startFrame;
            } else {
                id = source->records[i].startFrame;
            }
            child = evtNodeCreateChild(parent, id, work);
            record = &source->records[i];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word04 = payload->init.word04;
        }
    }
    evtLoadCtlCamNode(source, work);
    node = evtNodeCreate(EVT_NODE_KIND_WAIT, work);
    node->nameIndex = -1;
    node->word14 = 0;
    node->boundResource = NULL;
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_WAIT) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
        }
    }
    evtLoadBustUpNodes(source, work);
    evtLoadKomaNodes(source, work);
    evtLoadP3EffNodes(source, work);
    node = evtNodeCreate(EVT_NODE_KIND_JUMP, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_JUMP) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.value04 = payload->init.value04;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_KEYFREE, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_KEYFREE) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word04 = payload->init.word04;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_RAN_JUMP, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_RAN_JUMP) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word08 = payload->init.word08;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word0c = payload->init.word0c;
        }
    }
    evtLoadCEventNodes(source, work);
    node = evtNodeCreate(EVT_NODE_KIND_COND_JUMP, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_COND_JUMP) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word08 = payload->init.word08;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_COND_ON, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_COND_ON) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_COMULVJUMP, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_COMULVJUMP) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_CNT_JUMP, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_CNT_JUMP) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word08 = payload->init.word08;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word0c = payload->init.word0c;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_HOLY_JUMP, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_HOLY_JUMP) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
        }
    }
    evtLoadPackUnitNodes(source, work);
    node = evtNodeCreate(EVT_NODE_KIND_SPU_SE, work);
    for (j = 0; j < source->recordCount; j++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[j].type;
        } else {
            type = source->records[j].type;
        }
        if (type == EVT_NODE_KIND_SPU_SE) {
            EvtShortQuad quad;

            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[j].startFrame;
            } else {
                id = source->records[j].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[j];
            quad = record->area;
            child->area = quad;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[j].payload;
            } else {
                payload = &source->records[j].payload;
            }
            child->payload.init.word00 = payload->init.word00;
        }
    }
    for (slot = 0; slot < 3; slot++) {
        node = evtNodeCreate(EVT_NODE_KIND_SLIGHT, work);
        node->slot = slot;
        for (i = 0; i < source->recordCount; i++) {
            format = source->header->format;
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                type = source->packedRecords[i].type;
            } else {
                type = source->records[i].type;
            }
            if (type == EVT_NODE_KIND_SLIGHT) {
                if (format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                if (slot == payload->kindSlight.half08) {
                    if (format == EVT_MOVIE_FORMAT_PACKED) {
                        id = source->packedRecords[i].startFrame;
                    } else {
                        id = source->records[i].startFrame;
                    }
                    child = evtNodeCreateChild(node, id, work);
                    record = &source->records[i];
                    quadKind0a = record->area;
                    child->area = quadKind0a;
                    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                        payload = (EvtChildPayload*)source->packedRecords[i].payload;
                    } else {
                        payload = &source->records[i].payload;
                    }
                    child->payload.kindSlight.float00 = payload->kindSlight.float00;
                    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                        payload = (EvtChildPayload*)source->packedRecords[i].payload;
                    } else {
                        payload = &source->records[i].payload;
                    }
                    child->payload.kindSlight.float04 = payload->kindSlight.float04;
                    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                        payload = (EvtChildPayload*)source->packedRecords[i].payload;
                    } else {
                        payload = &source->records[i].payload;
                    }
                    child->payload.kindSlight.half08 = payload->kindSlight.half08;
                    format = source->header->format;
                    if (format < 7) {
                        if (format == EVT_MOVIE_FORMAT_PACKED) {
                            payload = (EvtChildPayload*)source->packedRecords[i].payload;
                        } else {
                            payload = &source->records[i].payload;
                        }
                        child->duration = payload->kindSlight.half0a;
                    } else {
                        if (format == EVT_MOVIE_FORMAT_PACKED) {
                            duration = source->packedRecords[i].duration;
                        } else {
                            duration = source->records[i].duration;
                        }
                        child->duration = duration;
                    }
                    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                        value = source->packedRecords[i].value;
                    } else {
                        value = source->records[i].value;
                    }
                    child->value = value;
                    format = source->header->format;
                    if (format < 7) {
                        if (format == EVT_MOVIE_FORMAT_PACKED) {
                            duration = source->packedRecords[i].duration;
                        } else {
                            duration = source->records[i].duration;
                        }
                        memcpy(child->ownedBlock48, &source->slightBlocks[duration], sizeof(EvtBlock30));
                    } else {
                        if (format == EVT_MOVIE_FORMAT_PACKED) {
                            payload = (EvtChildPayload*)source->packedRecords[i].payload;
                        } else {
                            payload = &source->records[i].payload;
                        }
                        memcpy(child->ownedBlock48, &source->slightBlocks[payload->kindSlight.half0a],
                               sizeof(EvtBlock30));
                    }
                    if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                        payload = (EvtChildPayload*)source->packedRecords[i].payload;
                    } else {
                        payload = &source->records[i].payload;
                    }
                    child->payload.kindSlight.half0c = payload->kindSlight.half0c;
                }
            }
        }
        if (source->keys != NULL) {
            for (k = 0; k < source->keyCount; k++) {
                key = source->keys;
                key += k;
                if (key->sentinel != -1) {
                    K_Assert("mt_evtLoadSave.c", 0x7e7);
                } else {
                    if (node->kind != key->kind || node->slot != key->slot) {
                        continue;
                    }
                    node->key = *key;
                    break;
                }
            }
        }
    }
    if (evtMessageWindowIsOpen(&work->messageWindow) == 1 &&
        evtMessageWindowRecordCount(&work->messageWindow) > 0) {
        if (datHasPendingComuEvent() == 1) {
            comuState = datGetPendingComuEvent();
            eventIndex = (u8)comuState->prompts[0].placeId;
            name = comuGetLinkShortName(comuState->comuId);
            if (name != NULL) {
                evtMessageWindowSetTextArg(&work->messageWindow, 5, name);
            }
            name = comuGetEventPlaceName(eventIndex);
            if (name != NULL) {
                evtMessageWindowSetTextArg(&work->messageWindow, 6, name);
            }
        }
        if (evtGetMajorNo(work) == COMU_EVENT_NO_HOLIDAY_WAKEUP && evtGetMinorNo(work) == 1) {
            comuId = datGetSecondComuEvent(&comuIdOut);
            if (comuId != NULL) {
                evtMessageWindowSetTextArg(&work->messageWindow, 0, comuGetLinkShortName(*comuId));
            }
        } else if (evtGetMajorNo(work) == COMU_EVENT_NO_INVITATION && evtGetMinorNo(work) == 1) {
            request = comuSasoiGetPreparedInvitation();
            if (request != NULL) {
                socialLink = datGetActiveSocialLink();
                if (datIsSocialLinkIdValid(socialLink) == 0) {
                    K_Assert("mt_evtLoadSave.c", 0xcd3);
                }
                evtMessageWindowSetTextArg(&work->messageWindow, 0, comuGetLinkTitle(socialLink));
                arcana = datGetSocialLinkArcana(socialLink);
                evtMessageWindowSetTextArg(&work->messageWindow, 1, datCalcGetArcanaName(arcana));
                evtMessageWindowSetNumberArg(&work->messageWindow, 2, datGetSocialLinkLevel(socialLink));
                evtMessageWindowSetTextArg(&work->messageWindow, 3, comuGetEventPlaceName(request->entry.prompts[0].placeId));
            }
        } else if (evtGetMajorNo(work) == COMU_EVENT_NO_WALK_HOME_INVITATION && evtGetMinorNo(work) == 1) {
            timerState = comuTimerGetPendingEvent();
            if (timerState != NULL) {
                socialLink = datGetActiveSocialLink();
                if (datIsSocialLinkIdValid(socialLink) == 0) {
                    K_Assert("mt_evtLoadSave.c", 0xcf5);
                }
                evtMessageWindowSetTextArg(&work->messageWindow, 0, comuGetLinkTitle(socialLink));
                arcana = datGetSocialLinkArcana(socialLink);
                evtMessageWindowSetTextArg(&work->messageWindow, 1, datCalcGetArcanaName(arcana));
                evtMessageWindowSetNumberArg(&work->messageWindow, 2, datGetSocialLinkLevel(socialLink));
                evtMessageWindowSetTextArg(&work->messageWindow, 3, comuGetEventPlaceName(timerState->prompts[0].placeId));
            }
        } else if (evtGetMajorNo(work) == COMU_EVENT_NO_MOVIE_INVITATION && evtGetMinorNo(work) == 1) {
            socialLink = datGetActiveSocialLink();
            if (datIsSocialLinkIdValid(socialLink) == 0) {
                K_Assert("mt_evtLoadSave.c", 0xd14);
            }
            evtMessageWindowSetTextArg(&work->messageWindow, 0, comuGetLinkTitle(socialLink));
            arcana = datGetSocialLinkArcana(socialLink);
            evtMessageWindowSetTextArg(&work->messageWindow, 1, datCalcGetArcanaName(arcana));
            evtMessageWindowSetNumberArg(&work->messageWindow, 2, datGetSocialLinkLevel(socialLink));
        }
        node = evtNodeCreate(EVT_NODE_KIND_MESSAGE, work);
        for (i = 0; i < source->recordCount; i++) {
            format = source->header->format;
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                type = source->packedRecords[i].type;
            } else {
                type = source->records[i].type;
            }
            if (type == EVT_NODE_KIND_MESSAGE) {
                if (format == EVT_MOVIE_FORMAT_PACKED) {
                    id = source->packedRecords[i].startFrame;
                } else {
                    id = source->records[i].startFrame;
                }
                child = evtNodeCreateChild(node, id, work);
                record = &source->records[i];
                quadKind04 = record->area;
                child->area = quadKind04;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    duration = source->packedRecords[i].duration;
                } else {
                    duration = source->records[i].duration;
                }
                child->duration = duration;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindMessage.half00 = payload->kindMessage.half00;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindMessage.half02 = payload->kindMessage.half02;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindMessage.byte04 = payload->kindMessage.byte04;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindMessage.byte05 = payload->kindMessage.byte05;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindMessage.byte06 = payload->kindMessage.byte06;
            }
        }
    }
    /* Format 6 is a cutoff for the ADX record count and layout below, not a
     * named format. PM2/PM3 pairs on both sides of the cutoff or a format
     * specification would establish which file revision introduced it. */
    parent = evtNodeCreate(EVT_NODE_KIND_ADX_SE, work);
    if (source->header->format < 6) {
        count = source->recordCount;
    } else {
        count = source->altRecordCount;
    }
    for (i = 0; i < count; i++) {
        if (source->altRecords[i].type == EVT_NODE_KIND_ADX_SE) {
            child = evtNodeCreateChild(parent, source->altRecords[i].startFrame, work);
            child->area = source->altRecords[i].area;
            child->payload.kindAdxSe.half00 = source->altRecords[i].payload.kindAdxSe.half00;
            child->payload.kindAdxSe.byte02 = source->altRecords[i].payload.kindAdxSe.byte02;
        }
    }
    parent = evtNodeCreate(EVT_NODE_KIND_ADX_BGM, work);
    if (source->header->format < 6) {
        count = source->recordCount;
    } else {
        count = source->altRecordCount;
    }
    for (i = 0; i < count; i++) {
        format = source->header->format;
        if (format < 6) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                type = source->packedRecords[i].type;
            } else {
                type = source->records[i].type;
            }
            if (type == EVT_NODE_KIND_ADX_BGM) {
                K_Assert("mt_evtLoadSave.c", 0xd8f);
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    id = source->packedRecords[i].startFrame;
                } else {
                    id = source->records[i].startFrame;
                }
                child = evtNodeCreateChild(parent, id, work);
                record = &source->records[i];
                quadKind13 = record->area;
                child->area = quadKind13;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindAdxBgm.half00 = payload->kindAdxBgm.half00;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindAdxBgm.half02 = payload->kindAdxBgm.half02;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindAdxBgm.half04 = payload->kindAdxBgm.half04;
            }
        } else {
            if (source->altRecords[i].type == EVT_NODE_KIND_ADX_BGM) {
                child = evtNodeCreateChild(parent, source->altRecords[i].startFrame, work);
                child->area = source->altRecords[i].area;
                child->payload.kindAdxBgm.half00 = source->altRecords[i].payload.kindAdxBgm.half00;
                child->payload.kindAdxBgm.half02 = source->altRecords[i].payload.kindAdxBgm.half02;
                child->payload.kindAdxBgm.half04 = source->altRecords[i].payload.kindAdxBgm.half04;
            }
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_FADE, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_FADE) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[i].startFrame;
            } else {
                id = source->records[i].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[i];
            quadKind06 = record->area;
            child->area = quadKind06;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                duration = source->packedRecords[i].duration;
            } else {
                duration = source->records[i].duration;
            }
            child->duration = duration;
            format = source->header->format;
            if (format < 0xb) {
                if (format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                value = payload->kindFade.half00;
                last = value - 1;
                if (value > 0) {
                    child->payload.kindFade.half00 = 1;
                    child->payload.kindFade.half02 = last;
                } else {
                    child->payload.kindFade.half00 = 0;
                    child->payload.kindFade.half02 = -1;
                }
            } else {
                if (format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindFade.half00 = payload->kindFade.half00;
                if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                    payload = (EvtChildPayload*)source->packedRecords[i].payload;
                } else {
                    payload = &source->records[i].payload;
                }
                child->payload.kindFade.half02 = payload->kindFade.half02;
            }
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_QUAKE, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_QUAKE) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[i].startFrame;
            } else {
                id = source->records[i].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[i];
            quadKind07 = record->area;
            child->area = quadKind07;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                duration = source->packedRecords[i].duration;
            } else {
                duration = source->records[i].duration;
            }
            child->duration = duration;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.kindQuake.half00 = payload->kindQuake.half00;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_PADACT, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_PADACT) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[i].startFrame;
            } else {
                id = source->records[i].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[i];
            quadKind1c = record->area;
            child->area = quadKind1c;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                duration = source->packedRecords[i].duration;
            } else {
                duration = source->records[i].duration;
            }
            child->duration = duration;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word00 = payload->init.word00;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word04 = payload->init.word04;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.init.word08 = payload->init.word08;
        }
    }
    node = evtNodeCreate(EVT_NODE_KIND_MOVIE, work);
    for (i = 0; i < source->recordCount; i++) {
        format = source->header->format;
        if (format == EVT_MOVIE_FORMAT_PACKED) {
            type = source->packedRecords[i].type;
        } else {
            type = source->records[i].type;
        }
        if (type == EVT_NODE_KIND_MOVIE) {
            if (format == EVT_MOVIE_FORMAT_PACKED) {
                id = source->packedRecords[i].startFrame;
            } else {
                id = source->records[i].startFrame;
            }
            child = evtNodeCreateChild(node, id, work);
            record = &source->records[i];
            quadKind1d = record->area;
            child->area = quadKind1d;
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                payload = (EvtChildPayload*)source->packedRecords[i].payload;
            } else {
                payload = &source->records[i].payload;
            }
            child->payload.kindMovie.half00 = payload->kindMovie.half00;
        }
    }
    for (i = 0; i < 10; i++) {
        evtSetCutFlag(i, -1);
    }
    evtMainRefreshResourcesPaused(work);
    return 1;
}
#pragma pop
#pragma opt_loop_invariants reset


typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

typedef struct {

  u32 a;

  u32 b;

  u8 *p;

  u32 c;

  u32 d;

  u32 e;

  u32 f;

  u32 g;

} PolyMovieData;
typedef struct {

  u32 words[21];

} PolyMovieBlock;



#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void evtRequestLoad(EvtEventWork* work, u32 eventNo, u32 partNo, u32 sequenceIndex, u32 arg, void* (*nextState)(KwlnTask* task));
void evtStartNpcLoad(EvtEventWork* work, u32 pending);



/* Region call-cast macros */

#undef evtRequestLoad
/* Requests an event load: sets the load flag and the event / part numbers, sequence index and the state to continue
 * with. */
// FUN_00393E30
void evtRequestLoad(EvtEventWork* work, u32 eventNo, u32 partNo, u32 sequenceIndex, u32 arg, void* (*nextState)(KwlnTask* task))
{
    KwlnTask* pending;

    work->flags |= EVT_FLAG_LOAD_REQUEST;
    memset(&work->slots.load, 0, sizeof(work->slots.load));
    if ((work->flags & EVT_FLAG_PLAY_MODE) != 0) {
        work->slots.load.state = 1;
    } else {
        work->slots.load.state = 0;
        pending = work->slots.readerTask;
        if (pending != 0) {
            kwlnTaskDestroyWithHierarchy(pending);
            work->slots.readerTask = NULL;
        }
    }
    work->slots.load.useAllocatedTables = arg;
    evtSetMajorNo(work, eventNo);
    evtSetMinorNo(work, partNo);
    evtCutinSetSequenceIndex(work, sequenceIndex);
    work->slots.load.nextState = nextState;
}
#undef evtStartNpcLoad
#pragma push
/* Removing this loses evtStartNpcLoad (MATCH nd0 -> MISMATCH nd25) - measured W161. */
#pragma opt_loop_invariants on
 
/* Starts loading the cut-in sequence's extra NPC models (three ids) and sets the state to continue with. */
// FUN_00393F30
void evtStartNpcLoad(EvtEventWork* work, u32 nextState)
{
    u32 values[3];
    EvtPollState* poll;
    int result;
    u32 kind = 5;
    int j;
    int i;

    poll = &work->poll;
    work->frame = work->startFrame;
    work->prevFrame = -1;
    poll->state = 0;
    poll->index = 0;
    poll->count = 0;
    for (i = 0; i < 3; i = i + 1) {
        values[i] = 0;
    }
    result = evtCutinGetSequenceIds(work, values, values + 1, values + 2);
    if (result == 1) {
        poll->count = 3;
        for (j = 0; j < 3; j = j + 1) {
            poll->entry[j].modelType = kind;
            poll->entry[j].modelId = values[j];
        }
    }
    work->flags |= EVT_FLAG_LOAD_NPCS;
    poll->nextState = nextState;
}
#pragma opt_loop_invariants off
#pragma pop
#undef evtLerpFloatIfEnabled
// FUN_00394040
f32 evtLerpFloatIfEnabled(s32 enabled, f32 blend, f32 current, f32 target)
{
    if (enabled != 0) {
        current = current * (1.0f - blend) + target * blend;
    }
    return current;
}
#pragma push
/* Removing this worsens mtMiscLerpMotionMatrix (nd25 -> nd245) - measured W161. */
#pragma opt_loop_invariants on
#undef mtMiscLerpMotionMatrix
#undef evtSceneSourceCreate
#undef evtSceneSourceBind
// Dispatch handlers are reconstructed; the final animation-state path still needs byte-level tuning.
#undef evtSceneSourceRelease
#undef evtPMCreateDefaultPm1
#undef evtPMCreateDefaultPm2
#undef evtPMCreateDefaultPm3
#undef evtPMBuildHddFilePaths
#undef evtPMBuildFilePaths

#pragma pop
