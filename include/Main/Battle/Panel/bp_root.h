#ifndef BP_ROOT_H
#define BP_ROOT_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Cmd/bsa_main.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Main/Battle/Cmd/bp_tut.h"
#include "Main/Battle/Cmd/bp_tuta.h"
#include "Main/Battle/Cmd/bpe_main.h"
#include "Main/Battle/Cmd/bp_rush.h"
#include "Main/Battle/Cmd/bas_main.h"
#include "Main/Battle/Cmd/bai_main.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "Main/Battle/Cmd/bse_main.h"
#include "Main/Battle/Cmd/bpo_main.h"
#include "Main/Battle/Cmd/bpd_main.h"

typedef struct KwlnTask KwlnTask;

// 0x35030 bytes
typedef struct BpRootWork
{
    u32 flags;                  // 0x00000
    u32 unk_04;                 // 0x00004
    KwlnTask* drawTask;         // 0x00008
    u32 mode;                   // 0x0000c
    u32 analyzeUnitId;          // 0x00010
    u8 unk_14[0xc];             // 0x00014
    u8 command[0x77c0];        // 0x00020
    u8 autoSupport[0x4760];    // 0x077e0
    BppMainWork personaMenu;    // 0x0bf40
    BsaWork analyze;            // 0x119b0
    BseSelectionWork selection; // 0x1c080
    BpResWork selectionEffect;  // 0x1c08c
    u8 pad_1c114[0xc];          // 0x1c114
    u8 information[0xf500];    // 0x1c120
    BpcWork battleCommand;      // 0x2b620
    u8 messagePanel[0x610];     // 0x32910
    BpeWork extraPanel;         // 0x32f20
    BasWork basWork;            // 0x32f30. basInit(&basWork) stores it in gBasMainWork
    u8 unk_32f38[8];            // 0x32f38
    BaiEffectWork resultResources; // 0x32f40
    s32 mode33310;              // 0x33310
    BpTutWork tutWork;          // 0x33314
    BpTutaWork tutaWork;        // 0x33328
    BpoVoiceWork tutorialAdvance; // 0x33340
    BpdPanelWork operation;     // 0x33650
    u8 counter[0x530];          // 0x341b0
    BpRushWork dialog;          // 0x346e0
    u8 persona[0x10];           // 0x34f00
    u8 endScreen[0x120];        // 0x34f10
} BpRootWork;

typedef char BpRootWork_size_must_be_0x35030[sizeof(BpRootWork) == 0x35030 ? 1 : -1];

// 20 bytes
typedef struct BpRootCommandResult
{
    u32 flags;      // 0x00
    s32 state;      // 0x04
    u16 value0;     // 0x08
    u16 value1;     // 0x0a
    u16 value2;     // 0x0c
    u16 value3;     // 0x0e
    u32 unitId;     // 0x10
} BpRootCommandResult;

typedef char BpRootCommandResult_size_must_be_0x14[sizeof(BpRootCommandResult) == 0x14 ? 1 : -1];

// 28 bytes
typedef struct BpRootEffectDesc
{
    u32 value0;     // 0x00
    u32 value1;     // 0x04
    u32 flags;      // 0x08
    u32 unk_0c;     // 0x0c
    u32 unitId;     // 0x10
    s32 level;      // 0x14
    u32 countArg;   // 0x18
} BpRootEffectDesc;

typedef char BpRootEffectDesc_size_must_be_0x1c[sizeof(BpRootEffectDesc) == 0x1c ? 1 : -1];

KwlnTask* bpRootCreateTasks(KwlnTask* parent);
void bpRootDestroy(KwlnTask* btlPanelTask);
void bpRoot001fdd40(void);
void FUN_001FE650(void* descriptor);
s32 bpRoot001feb50(u32 unitId);
u32 bpRoot001feb70(void);
u32 bpRoot001febb0(void);
void bpRoot001febf0(s32 mode);
void bpRoot001fe270(u32 unitId);
void bpRoot001fe2e0(u32 unitId);
void bpRoot001fe350(void);
void bpRoot001fe7f0(u32 unitId);
void bpRoot001fe8d0(void);
void bpRoot001fe920(void);
void bpRoot001fe970(u32 unitId);
void bpRoot001fea10(s32 handle, s32 recordIndex);
u32 bpRoot001fe990(void);
void bpcAddSelectedUnit(u32 unitId);
void bpRoot001ff350(void);
u32 FUN_001FEEC0(void);
u32 bpRoot001fef10(u32 unitId, RwV2d* screenPosition);
void bpRoot001fef30(s32 mode); // forwards its mode to FUN_00251f40

void FUN_001FEF90(u32 charId);
u32 bpRoot001ff100(void);
u32 bpRoot001ff120(void);
void bpRoot001ff140(void);
u32 bpRoot001ff2b0(void);
u32 bpRoot001ff2d0(void);
void FUN_001FF160(u32 id);
void bpRoot001fe3b0(u32 arg);
u32 bpRoot001fe630(void);
u32 bpRoot001fea90(void);
u32 bpRoot001feb30(void);

u32 bpRoot001fecc0(void);

void bpRoot001ff2f0(void);

void bpRoot001fee20(void);

void bpRoot001fee60(void);

void bpRoot001feea0(s16 pcId);

#endif
void bpRoot001ff310();
void bpRoot001ff330();
void bpRoot001fdec0(void);
void bpRoot001fe430(void);
void bpRoot001fe5f0(void);
void bpRoot001fece0(void);
void bpRoot001fed60(void);
void bpRoot001feda0(void);
void bpRoot001fede0(void);
void bpRoot001fdd60(void);
void bpRoot001fed00(void);
void bpRoot001fed20(void);
void bpRoot001fed40(void);
void bpRoot001fed80(void);
void bpRoot001fedc0(void);
void bpRoot001fee00(void);
void bpRoot001fee40(void);
void bpRoot001fee80(void);
void bpRootGetCommandResult(void* out);
void FUN_001FF370(void);
u32 bpRoot001fec30(void);
void FUN_001FF390(void);
void FUN_001FF3B0(void);
u32 FUN_001FE220(void);
void bpRoot001fe510(u32 mode);
void bpRootRequestAnalyze(u32 unitId);
void FUN_001FE810(s32 id);
void FUN_001FF3D0(void);
void FUN_001FF3F0(void);
void FUN_001FDDA0(void);
u32 FUN_001FDDF0(void);
void FUN_001FEAB0(void);