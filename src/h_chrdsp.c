#include "h_dbprt.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "h_cdvd.h"
#include "Kernel/Kwln/kwln.h"
#include "temporary.h"
#include "Camp/_h_camp_persona.h"
#include "g_flags.h"
#include "h_chrdsp.h"
#include "Main/g_data.h"
#include "datCalendar.h"
#define HCHRDP_WORK_COUNT 3
#define HCHRDP_LAYER_COUNT 3
#define HCHRDP_QUAD_COUNT  5
#define rwTEXTUREADDRESSBORDER 4
typedef struct HChrdspTexture
{
    RwRaster* raster;
    u8 pad_0004[0x4c];
    u32 renderFlags;
} HChrdspTexture;
extern HChrdspWork gHChrdspWorkTable[HCHRDP_WORK_COUNT];
static const char* const sBustupTextureNames[576] = {
    "i_bust_01_11a.tmx", "i_bust_01_11b.tmx", "i_bust_01_21a.tmx",
    "i_bust_01_21b.tmx", "i_bust_01_31.tmx", "i_bust_01_61.tmx",
    "i_bust_01_81.tmx", "i_bust_01_91.tmx", "i_bust_01_a1.tmx",
    "i_bust_01_c1.tmx", "i_bust_02_11a.tmx", "i_bust_02_11b.tmx",
    "i_bust_02_12a.tmx", "i_bust_02_12b.tmx", "i_bust_02_13a.tmx",
    "i_bust_02_13b.tmx", "i_bust_02_14a.tmx", "i_bust_02_14b.tmx",
    "i_bust_02_15a.tmx", "i_bust_02_15b.tmx", "i_bust_02_17a.tmx",
    "i_bust_02_17b.tmx", "i_bust_02_18a.tmx", "i_bust_02_18b.tmx",
    "i_bust_02_21a.tmx", "i_bust_02_21b.tmx", "i_bust_02_22a.tmx",
    "i_bust_02_22b.tmx", "i_bust_02_23a.tmx", "i_bust_02_23b.tmx",
    "i_bust_02_24a.tmx", "i_bust_02_24b.tmx", "i_bust_02_25a.tmx",
    "i_bust_02_25b.tmx", "i_bust_02_26a.tmx", "i_bust_02_26b.tmx",
    "i_bust_02_27a.tmx", "i_bust_02_27b.tmx", "i_bust_02_31.tmx",
    "i_bust_02_32.tmx", "i_bust_02_33.tmx", "i_bust_02_34.tmx",
    "i_bust_02_37.tmx", "i_bust_02_41.tmx", "i_bust_02_42.tmx",
    "i_bust_02_43.tmx", "i_bust_02_44.tmx", "i_bust_02_47.tmx",
    "i_bust_02_51.tmx", "i_bust_02_52.tmx", "i_bust_02_53.tmx",
    "i_bust_02_54.tmx", "i_bust_02_57.tmx", "i_bust_02_61.tmx",
    "i_bust_02_62.tmx", "i_bust_02_63.tmx", "i_bust_02_64.tmx",
    "i_bust_02_67.tmx", "i_bust_02_91.tmx", "i_bust_02_92.tmx",
    "i_bust_02_93.tmx", "i_bust_02_94.tmx", "i_bust_02_97.tmx",
    "i_bust_02_c1.tmx", "i_bust_02_c2.tmx", "i_bust_02_c3.tmx",
    "i_bust_02_c4.tmx", "i_bust_02_c5.tmx", "i_bust_02_c7.tmx",
    "i_bust_02_c8.tmx", "i_bust_03_11a.tmx", "i_bust_03_11b.tmx",
    "i_bust_03_12a.tmx", "i_bust_03_12b.tmx", "i_bust_03_13a.tmx",
    "i_bust_03_13b.tmx", "i_bust_03_14a.tmx", "i_bust_03_14b.tmx",
    "i_bust_03_31.tmx", "i_bust_03_32.tmx", "i_bust_03_33.tmx",
    "i_bust_03_34.tmx", "i_bust_03_41.tmx", "i_bust_03_42.tmx",
    "i_bust_03_43.tmx", "i_bust_03_44.tmx", "i_bust_03_51.tmx",
    "i_bust_03_52.tmx", "i_bust_03_53.tmx", "i_bust_03_54.tmx",
    "i_bust_03_61.tmx", "i_bust_03_62.tmx", "i_bust_03_63.tmx",
    "i_bust_03_64.tmx", "i_bust_03_a1.tmx", "i_bust_03_a2.tmx",
    "i_bust_03_a3.tmx", "i_bust_03_a4.tmx", "i_bust_03_a8.tmx",
    "i_bust_03_b1.tmx", "i_bust_03_b2.tmx", "i_bust_03_b3.tmx",
    "i_bust_03_b4.tmx", "i_bust_03_c1.tmx", "i_bust_03_c2.tmx",
    "i_bust_03_c3.tmx", "i_bust_03_c4.tmx", "i_bust_03_c8.tmx",
    "i_bust_04_11a.tmx", "i_bust_04_11b.tmx", "i_bust_04_12a.tmx",
    "i_bust_04_12b.tmx", "i_bust_04_13a.tmx", "i_bust_04_13b.tmx",
    "i_bust_04_14a.tmx", "i_bust_04_14b.tmx", "i_bust_04_17a.tmx",
    "i_bust_04_17b.tmx", "i_bust_04_21a.tmx", "i_bust_04_21b.tmx",
    "i_bust_04_22a.tmx", "i_bust_04_22b.tmx", "i_bust_04_23a.tmx",
    "i_bust_04_23b.tmx", "i_bust_04_24a.tmx", "i_bust_04_24b.tmx",
    "i_bust_04_27a.tmx", "i_bust_04_27b.tmx", "i_bust_04_31.tmx",
    "i_bust_04_32.tmx", "i_bust_04_33.tmx", "i_bust_04_34.tmx",
    "i_bust_04_37.tmx", "i_bust_04_41.tmx", "i_bust_04_42.tmx",
    "i_bust_04_43.tmx", "i_bust_04_44.tmx", "i_bust_04_47.tmx",
    "i_bust_04_51.tmx", "i_bust_04_52.tmx", "i_bust_04_53.tmx",
    "i_bust_04_54.tmx", "i_bust_04_57.tmx", "i_bust_04_61.tmx",
    "i_bust_04_62.tmx", "i_bust_04_63.tmx", "i_bust_04_64.tmx",
    "i_bust_04_67.tmx", "i_bust_04_91.tmx", "i_bust_04_92.tmx",
    "i_bust_04_93.tmx", "i_bust_04_94.tmx", "i_bust_04_97.tmx",
    "i_bust_04_c1.tmx", "i_bust_04_c2.tmx", "i_bust_04_c3.tmx",
    "i_bust_04_c4.tmx", "i_bust_04_c7.tmx", "i_bust_05_10a.tmx",
    "i_bust_05_10b.tmx", "i_bust_05_11a.tmx", "i_bust_05_11b.tmx",
    "i_bust_05_12a.tmx", "i_bust_05_12b.tmx", "i_bust_05_13a.tmx",
    "i_bust_05_13b.tmx", "i_bust_05_14a.tmx", "i_bust_05_14b.tmx",
    "i_bust_05_15a.tmx", "i_bust_05_15b.tmx", "i_bust_05_16a.tmx",
    "i_bust_05_16b.tmx", "i_bust_05_17a.tmx", "i_bust_05_17b.tmx",
    "i_bust_05_18a.tmx", "i_bust_05_18b.tmx", "i_bust_05_19a.tmx",
    "i_bust_05_19b.tmx", "i_bust_05_21a.tmx", "i_bust_05_21b.tmx",
    "i_bust_05_22a.tmx", "i_bust_05_22b.tmx", "i_bust_05_23a.tmx",
    "i_bust_05_23b.tmx", "i_bust_05_24a.tmx", "i_bust_05_24b.tmx",
    "i_bust_05_25a.tmx", "i_bust_05_25b.tmx", "i_bust_05_26a.tmx",
    "i_bust_05_26b.tmx", "i_bust_05_27a.tmx", "i_bust_05_27b.tmx",
    "i_bust_05_31.tmx", "i_bust_05_32.tmx", "i_bust_05_33.tmx",
    "i_bust_05_34.tmx", "i_bust_05_35.tmx", "i_bust_05_37.tmx",
    "i_bust_05_61.tmx", "i_bust_05_62.tmx", "i_bust_05_63.tmx",
    "i_bust_05_64.tmx", "i_bust_05_65.tmx", "i_bust_05_67.tmx",
    "i_bust_05_c0.tmx", "i_bust_05_c1.tmx", "i_bust_05_c2.tmx",
    "i_bust_05_c3.tmx", "i_bust_05_c4.tmx", "i_bust_05_c5.tmx",
    "i_bust_05_c6.tmx", "i_bust_05_c7.tmx", "i_bust_05_c8.tmx",
    "i_bust_05_c9.tmx", "i_bust_06_11a.tmx", "i_bust_06_11b.tmx",
    "i_bust_06_12a.tmx", "i_bust_06_12b.tmx", "i_bust_06_13a.tmx",
    "i_bust_06_13b.tmx", "i_bust_06_14a.tmx", "i_bust_06_14b.tmx",
    "i_bust_06_15a.tmx", "i_bust_06_15b.tmx", "i_bust_06_17a.tmx",
    "i_bust_06_17b.tmx", "i_bust_06_18a.tmx", "i_bust_06_18b.tmx",
    "i_bust_06_21a.tmx", "i_bust_06_21b.tmx", "i_bust_06_22a.tmx",
    "i_bust_06_22b.tmx", "i_bust_06_24a.tmx", "i_bust_06_24b.tmx",
    "i_bust_06_25a.tmx", "i_bust_06_25b.tmx", "i_bust_06_27a.tmx",
    "i_bust_06_27b.tmx", "i_bust_06_28a.tmx", "i_bust_06_28b.tmx",
    "i_bust_06_31.tmx", "i_bust_06_32.tmx", "i_bust_06_34.tmx",
    "i_bust_06_35.tmx", "i_bust_06_37.tmx", "i_bust_06_41.tmx",
    "i_bust_06_42.tmx", "i_bust_06_44.tmx", "i_bust_06_45.tmx",
    "i_bust_06_47.tmx", "i_bust_06_51.tmx", "i_bust_06_52.tmx",
    "i_bust_06_54.tmx", "i_bust_06_55.tmx", "i_bust_06_57.tmx",
    "i_bust_06_61.tmx", "i_bust_06_62.tmx", "i_bust_06_64.tmx",
    "i_bust_06_65.tmx", "i_bust_06_67.tmx", "i_bust_06_91.tmx",
    "i_bust_06_92.tmx", "i_bust_06_94.tmx", "i_bust_06_95.tmx",
    "i_bust_06_97.tmx", "i_bust_06_c1.tmx", "i_bust_06_c2.tmx",
    "i_bust_06_c3.tmx", "i_bust_06_c4.tmx", "i_bust_06_c5.tmx",
    "i_bust_06_c7.tmx", "i_bust_06_c8.tmx", "i_bust_06_d1.tmx",
    "i_bust_06_d2.tmx", "i_bust_06_d3.tmx", "i_bust_06_d4.tmx",
    "i_bust_06_d5.tmx", "i_bust_07_10a.tmx", "i_bust_07_10b.tmx",
    "i_bust_07_11a.tmx", "i_bust_07_11b.tmx", "i_bust_07_12a.tmx",
    "i_bust_07_12b.tmx", "i_bust_07_13a.tmx", "i_bust_07_13b.tmx",
    "i_bust_07_14a.tmx", "i_bust_07_14b.tmx", "i_bust_07_15a.tmx",
    "i_bust_07_15b.tmx", "i_bust_07_18a.tmx", "i_bust_07_18b.tmx",
    "i_bust_07_21a.tmx", "i_bust_07_21b.tmx", "i_bust_07_22a.tmx",
    "i_bust_07_22b.tmx", "i_bust_07_23a.tmx", "i_bust_07_23b.tmx",
    "i_bust_07_24a.tmx", "i_bust_07_24b.tmx", "i_bust_07_28a.tmx",
    "i_bust_07_28b.tmx", "i_bust_07_31.tmx", "i_bust_07_32.tmx",
    "i_bust_07_33.tmx", "i_bust_07_34.tmx", "i_bust_07_61.tmx",
    "i_bust_07_62.tmx", "i_bust_07_63.tmx", "i_bust_07_64.tmx",
    "i_bust_07_69.tmx", "i_bust_07_71.tmx", "i_bust_07_72.tmx",
    "i_bust_07_73.tmx", "i_bust_07_74.tmx", "i_bust_07_75.tmx",
    "i_bust_07_c0.tmx", "i_bust_07_c1.tmx", "i_bust_07_c2.tmx",
    "i_bust_07_c3.tmx", "i_bust_07_c4.tmx", "i_bust_07_c5.tmx",
    "i_bust_07_c8.tmx", "i_bust_08_11a.tmx", "i_bust_08_11b.tmx",
    "i_bust_08_12a.tmx", "i_bust_08_12b.tmx", "i_bust_08_13a.tmx",
    "i_bust_08_13b.tmx", "i_bust_08_14a.tmx", "i_bust_08_14b.tmx",
    "i_bust_08_21a.tmx", "i_bust_08_21b.tmx", "i_bust_08_22a.tmx",
    "i_bust_08_22b.tmx", "i_bust_08_23a.tmx", "i_bust_08_23b.tmx",
    "i_bust_08_24a.tmx", "i_bust_08_24b.tmx", "i_bust_08_c1.tmx",
    "i_bust_08_c2.tmx", "i_bust_08_c3.tmx", "i_bust_08_c4.tmx",
    "i_bust_09_11a.tmx", "i_bust_09_a1.tmx", "i_bust_09_a3.tmx",
    "i_bust_09_a6.tmx", "i_bust_09_c1.tmx", "i_bust_09_c3.tmx",
    "i_bust_09_c6.tmx", "i_bust_10_a1.tmx", "i_bust_10_a2.tmx",
    "i_bust_10_a3.tmx", "i_bust_10_a4.tmx", "i_bust_10_c1.tmx",
    "i_bust_10_c2.tmx", "i_bust_10_c3.tmx", "i_bust_10_c4.tmx",
    "i_bust_11_a1.tmx", "i_bust_11_a2.tmx", "i_bust_11_a3.tmx",
    "i_bust_11_a4.tmx", "i_bust_11_a7.tmx", "i_bust_11_a8.tmx",
    "i_bust_12_a1.tmx", "i_bust_12_a2.tmx", "i_bust_12_a4.tmx",
    "i_bust_13_31.tmx", "i_bust_13_32.tmx", "i_bust_13_33.tmx",
    "i_bust_13_34.tmx", "i_bust_13_41.tmx", "i_bust_13_42.tmx",
    "i_bust_13_43.tmx", "i_bust_13_44.tmx", "i_bust_13_a1.tmx",
    "i_bust_13_a2.tmx", "i_bust_13_a4.tmx", "i_bust_13_a7.tmx",
    "i_bust_14_a1.tmx", "i_bust_15_a1.tmx", "i_bust_16_a1.tmx",
    "i_bust_17_a1.tmx", "i_bust_17_a2.tmx", "i_bust_17_a3.tmx",
    "i_bust_17_a5.tmx", "i_bust_18_a1.tmx", "i_bust_18_a3.tmx",
    "i_bust_18_a4.tmx", "i_bust_19_a1.tmx", "i_bust_19_a2.tmx",
    "i_bust_19_a3.tmx", "i_bust_19_a4.tmx", "i_bust_19_a5.tmx",
    "i_bust_19_b1.tmx", "i_bust_19_b2.tmx", "i_bust_19_b3.tmx",
    "i_bust_19_b4.tmx", "i_bust_20_a1.tmx", "i_bust_20_a3.tmx",
    "i_bust_20_a4.tmx", "i_bust_20_a5.tmx", "i_bust_20_b1.tmx",
    "i_bust_20_b3.tmx", "i_bust_20_b4.tmx", "i_bust_21_a1.tmx",
    "i_bust_21_a2.tmx", "i_bust_22_11a.tmx", "i_bust_22_11b.tmx",
    "i_bust_22_12a.tmx", "i_bust_22_12b.tmx", "i_bust_22_13a.tmx",
    "i_bust_22_13b.tmx", "i_bust_22_14a.tmx", "i_bust_22_14b.tmx",
    "i_bust_22_a1.tmx", "i_bust_22_a2.tmx", "i_bust_22_a3.tmx",
    "i_bust_22_a4.tmx", "i_bust_23_11a.tmx", "i_bust_23_11b.tmx",
    "i_bust_23_12a.tmx", "i_bust_23_12b.tmx", "i_bust_23_13a.tmx",
    "i_bust_23_13b.tmx", "i_bust_23_14a.tmx", "i_bust_23_14b.tmx",
    "i_bust_23_a1.tmx", "i_bust_23_a2.tmx", "i_bust_23_a3.tmx",
    "i_bust_23_a4.tmx", "i_bust_24_11a.tmx", "i_bust_24_11b.tmx",
    "i_bust_24_12a.tmx", "i_bust_24_12b.tmx", "i_bust_24_13a.tmx",
    "i_bust_24_13b.tmx", "i_bust_24_14a.tmx", "i_bust_24_14b.tmx",
    "i_bust_25_11a.tmx", "i_bust_25_11b.tmx", "i_bust_25_12a.tmx",
    "i_bust_25_12b.tmx", "i_bust_25_13a.tmx", "i_bust_25_13b.tmx",
    "i_bust_25_14a.tmx", "i_bust_25_14b.tmx", "i_bust_25_17a.tmx",
    "i_bust_25_17b.tmx", "i_bust_25_a1.tmx", "i_bust_25_a2.tmx",
    "i_bust_25_a3.tmx", "i_bust_25_a4.tmx", "i_bust_25_a7.tmx",
    "i_bust_26_a1.tmx", "i_bust_26_a2.tmx", "i_bust_26_a3.tmx",
    "i_bust_27_a1.tmx", "i_bust_27_a2.tmx", "i_bust_27_a4.tmx",
    "i_bust_28_a1.tmx", "i_bust_28_a2.tmx", "i_bust_28_a4.tmx",
    "i_bust_30_71.tmx", "i_bust_30_72.tmx", "i_bust_30_73.tmx",
    "i_bust_30_74.tmx", "i_bust_30_81.tmx", "i_bust_30_82.tmx",
    "i_bust_30_83.tmx", "i_bust_30_84.tmx", "i_bust_30_91.tmx",
    "i_bust_30_92.tmx", "i_bust_30_93.tmx", "i_bust_30_94.tmx",
    "i_bust_30_a1.tmx", "i_bust_30_a2.tmx", "i_bust_30_a3.tmx",
    "i_bust_30_a4.tmx", "i_bust_31_11a.tmx", "i_bust_31_11b.tmx",
    "i_bust_31_12a.tmx", "i_bust_31_12b.tmx", "i_bust_31_13a.tmx",
    "i_bust_31_13b.tmx", "i_bust_31_14a.tmx", "i_bust_31_14b.tmx",
    "i_bust_31_17a.tmx", "i_bust_31_17b.tmx", "i_bust_31_71.tmx",
    "i_bust_31_72.tmx", "i_bust_31_73.tmx", "i_bust_31_74.tmx",
    "i_bust_31_77.tmx", "i_bust_31_a1.tmx", "i_bust_31_a2.tmx",
    "i_bust_31_a3.tmx", "i_bust_31_a4.tmx", "i_bust_31_a7.tmx",
    "i_bust_32_a1.tmx", "i_bust_32_a2.tmx", "i_bust_32_a3.tmx",
    "i_bust_32_a4.tmx", "i_bust_33_a1.tmx", "i_bust_34_11a.tmx",
    "i_bust_34_11b.tmx", "i_bust_34_12a.tmx", "i_bust_34_12b.tmx",
    "i_bust_34_13a.tmx", "i_bust_34_13b.tmx", "i_bust_34_14a.tmx",
    "i_bust_34_14b.tmx", "i_bust_34_a1.tmx", "i_bust_34_a2.tmx",
    "i_bust_34_a3.tmx", "i_bust_34_a4.tmx", "i_bust_37_a1.tmx",
    "i_bust_37_a2.tmx", "i_bust_38_11a.tmx", "i_bust_38_11b.tmx",
    "i_bust_38_12a.tmx", "i_bust_38_12b.tmx", "i_bust_38_13a.tmx",
    "i_bust_38_13b.tmx", "i_bust_38_14a.tmx", "i_bust_38_14b.tmx",
    "i_bust_39_a1.tmx", "i_bust_39_a2.tmx", "i_bust_39_a4.tmx",
    "i_bust_42_a1.tmx", "i_bust_42_a2.tmx", "i_bust_42_a3.tmx",
    "i_bust_43_a1.tmx", "i_bust_44_a1.tmx", "i_bust_44_a3.tmx",
    "i_bust_46_a1.tmx", "i_bust_48_a1.tmx", "i_bust_49_a1.tmx",
    "i_bust_50_a1.tmx", "i_bust_02_a1.tmx", "i_bust_02_a2.tmx",
    "i_bust_03_81.tmx", "i_bust_03_82.tmx", "i_bust_03_83.tmx",
    "i_bust_03_84.tmx", "i_bust_03_85.tmx", "i_bust_03_91.tmx",
    "i_bust_03_92.tmx", "i_bust_03_93.tmx", "i_bust_03_94.tmx",
    "i_bust_03_95.tmx", "i_bust_04_a1.tmx", "i_bust_04_a2.tmx",
    "i_bust_04_a3.tmx", "i_bust_04_a4.tmx", "i_bust_04_b1.tmx",
    "i_bust_04_b2.tmx", "i_bust_04_b3.tmx", "i_bust_04_b4.tmx",
    "i_bust_06_23a.tmx", "i_bust_06_23b.tmx", "i_bust_07_a1.tmx",
    "i_bust_07_a2.tmx", "i_bust_07_a3.tmx", "i_bust_07_a4.tmx",
    "i_bust_16_a2.tmx", "i_bust_16_a3.tmx", "i_bust_29_a1.tmx",
    "i_bust_29_a2.tmx", "i_bust_29_a3.tmx", "i_bust_29_a4.tmx",
    "i_bust_29_a5.tmx", "i_bust_29_a6.tmx", "i_bust_29_a7.tmx",
    "i_bust_29_a8.tmx", "i_bust_44_a4.tmx", ""
};
extern const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex);
extern s32 sprintf(char* buffer, const char* format, ...);
extern s32 printf(const char* format, ...);
extern char* strcpy(char* destination, const char* source);
extern s32 strcmp(const char* lhs, const char* rhs);
#include "h_pad.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/h_malloc.h"
#include "Kosaka/k_assert.h"
#include "sceCalls.h"

#pragma opt_loop_invariants on
// FUN_00105800
void H_Chrdsp_Init(void)
{
    s16 workIndex;
    s16 resourceIndex;

    for (workIndex = 0; workIndex < HCHRDP_WORK_COUNT; workIndex++)
    {
        gHChrdspWorkTable[workIndex].state = HCHRDP_STATE_IDLE;
        gHChrdspWorkTable[workIndex].drawMiddleLayer = 0;
        gHChrdspWorkTable[workIndex].drawTopLayer = 0;

        for (resourceIndex = 0; resourceIndex < HCHRDP_LAYER_COUNT; resourceIndex++)
        {
            gHChrdspWorkTable[workIndex].resources[resourceIndex] = NULL;
        }
    }
}
#pragma opt_loop_invariants reset

// FUN_001058A0
void H_Chrdsp_Main(void)
{
    s16 workIndex;
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, rwTEXTUREADDRESSBORDER);

    for (workIndex = 0; workIndex < HCHRDP_WORK_COUNT; workIndex++)
    {
        H_Chrdsp_UpdateWork(&gHChrdspWorkTable[workIndex]);
    }
}

#pragma opt_loop_invariants on
/* W377 six-knob/pair probe: opt_dead_assignments off improved H_Chrdsp_UpdateWork from nd2476/object3180 to nd2469/object3160; window=3456. */
#pragma opt_dead_assignments off
/* measured: H_Chrdsp_UpdateWork 138 -> 60 edit instructions (0 with the shiftY term) with opt_lifetimes on (the quad, vertex and overlay loop counters each get their own register, as retail) and opt_pulloutconstants off (the 512.0f, 2.0f and 64.0f constants are formed where retail forms them); both are scoped to this function. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_pulloutconstants off
// Retail draws the middle quad only while alphaPhase is nonzero, duplicates the six-step timer update for both phases, and then draws the top quad.
// FUN_001059B0
void H_Chrdsp_UpdateWork(HChrdspWork* work)
{
    RwIm2DVertex overlayVertices[4];
    char archivePath[256];
    const char* archiveEntry;
    HChrdspTexture* texture;
    RwCamera* camera;
    RwV2d position;
    f32 recipZ;
    f32 overlayYOffset;
    f32 shiftY;
    f32 halfWidth;
    f32 halfHeight;
    s32 colorComponent;
    f32 colorValue;
    s16 vertexIndex;
    s16 quadIndex;
    u32 isReady;
    switch (work->state)
    {

    case HCHRDP_STATE_IDLE:
        break;
    case HCHRDP_STATE_LOAD_ARCHIVE:
        if (H_Cdvd_IsFileLoaded(work->archive) == 0)
        {
            break;
        }
        if (work->usesCustomPath == 0)
        {
            if (datGetScenarioMode() == 0)
            {
                sprintf(archivePath, "test/char/i_bust%02d_%1d",
                        work->characterId, work->resourceIndex);
            }
            else if (work->characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
            {
                sprintf(archivePath, "test/char/i_bust29_%1d",
                        work->resourceIndex);
            }
            else
            {
                sprintf(archivePath, "test/char/i_bust%02d_%1d",
                        work->characterId, work->resourceIndex);
            }
        }
        archiveEntry = H_Cdvd_ArchiveEntryName(work->archive, work->resourceIndex);
        if (archiveEntry != NULL)
        {
            archiveEntry = H_Cdvd_ArchiveEntryName(work->archive, work->resourceIndex);
            sprintf(work->texturePath, "bustup/%s", archiveEntry);
            work->asyncRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, work->texturePath, NULL, 0, NULL,
                                               NULL, 0, NULL, NULL, NULL,
                                               "h_chrdsp.c", 0x9F);
            work->state = HCHRDP_STATE_PARSE_LAYER;
        }
        else
        {
            H_Cdvd_Destroy(work->archive);
            work->archive = NULL;
            work->state = HCHRDP_STATE_LOADED;
        }
        break;

    case HCHRDP_STATE_PARSE_LAYER:
        work->resources[work->resourceIndex] =
            (HChrdspTexture*)hsfdAsyncTakeResult(work->asyncRequest, &isReady, NULL);
        if (isReady == false)
        {
            break;
        }
        ((HChrdspTexture*)work->resources[work->resourceIndex])->renderFlags =
            (((HChrdspTexture*)work->resources[work->resourceIndex])->renderFlags &
             0xFFFF00FF) | 0x00003300;
        work->asyncRequest = NULL;
        work->resourceIndex++;
        work->state = HCHRDP_STATE_LOAD_ARCHIVE;
        break;

    case HCHRDP_STATE_LOADED:
        break;
    case HCHRDP_STATE_DRAW:
    {
        camera = kwlnGetMainCamera();
        recipZ = 1.0f / camera->nearPlane;
        position = work->position;
        if (work->characterId == HCHRDP_BUST_MUTATSU)
        {
            position.y += 48.0f;
        }

        /* Retail keeps a compile-time zero added to the y of the main quads (0x00105e20, `mtc1 $zero` hoisted at 0x00105c5c) and to the middle layer (0x00106264); a literal `+ 0.0f` folds away, a plainly assigned variable does not. */
        shiftY = 0.0f;
        for (quadIndex = 0; quadIndex < HCHRDP_QUAD_COUNT; quadIndex++)
        {
            for (vertexIndex = 0; vertexIndex < 4; vertexIndex++)
            {
                work->vertices[quadIndex][vertexIndex].u.els.color.r =
                    (f32)work->color.r;
                work->vertices[quadIndex][vertexIndex].u.els.color.g =
                    (f32)work->color.g;
                work->vertices[quadIndex][vertexIndex].u.els.color.b =
                    (f32)work->color.b;
                work->vertices[quadIndex][vertexIndex].u.els.color.a =
                    (f32)work->color.a;
                work->vertices[quadIndex][vertexIndex].u.els.scrVertex.z =
                    RwIm2DGetNearScreenZ() - work->zOffset;
                work->vertices[quadIndex][vertexIndex].u.els.recipZ = recipZ;
            }

            halfWidth = work->layerWidth * 512.0f / 2.0f;
            halfHeight = work->layerHeight * 512.0f / 2.0f;
            work->vertices[quadIndex][0].u.els.scrVertex.x =
                position.x + 256.0f - halfWidth;
            work->vertices[quadIndex][0].u.els.scrVertex.y =
                position.y + 256.0f - halfHeight + shiftY;
            work->vertices[quadIndex][1].u.els.scrVertex.x =
                position.x + 256.0f + halfWidth - 1.0f;
            work->vertices[quadIndex][1].u.els.scrVertex.y =
                position.y + 256.0f - halfHeight + shiftY;
            work->vertices[quadIndex][2].u.els.scrVertex.x =
                position.x + 256.0f - halfWidth;
            work->vertices[quadIndex][2].u.els.scrVertex.y =
                position.y + 256.0f + halfHeight - 1.0f + shiftY;
            work->vertices[quadIndex][3].u.els.scrVertex.x =
                position.x + 256.0f + halfWidth - 1.0f;
            work->vertices[quadIndex][3].u.els.scrVertex.y =
                position.y + 256.0f + halfHeight - 1.0f + shiftY;
            work->vertices[quadIndex][0].u.els.u = 0.0f;
            work->vertices[quadIndex][0].u.els.v = 0.0f;
            work->vertices[quadIndex][1].u.els.u = 1.0f;
            work->vertices[quadIndex][1].u.els.v = 0.0f;
            work->vertices[quadIndex][2].u.els.u = 0.0f;
            work->vertices[quadIndex][2].u.els.v = 1.0f;
            work->vertices[quadIndex][3].u.els.u = 1.0f;
            work->vertices[quadIndex][3].u.els.v = 1.0f;
        }
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, ((HChrdspTexture*)work->resources[0])->raster);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work->vertices[0], 4);

        if ((work->resourceIndex >= 2) && (work->color.a == 255) && (work->drawMiddleLayer != 0))
        {



        if (work->alphaPhase != 0)
        {
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++)
        {
            overlayVertices[vertexIndex].u.els.color.r = (f32)work->color.r;
            overlayVertices[vertexIndex].u.els.color.g = (f32)work->color.g;
            overlayVertices[vertexIndex].u.els.color.b = (f32)work->color.b;
            overlayVertices[vertexIndex].u.els.color.a = (f32)work->color.a;
            overlayVertices[vertexIndex].u.els.scrVertex.z =
                RwIm2DGetNearScreenZ() - work->zOffset;
            overlayVertices[vertexIndex].u.els.recipZ = recipZ;
        }
        if (work->characterId == HCHRDP_BUST_IGOR)
        {
            overlayYOffset = 189.0f;
        }
        else if (work->characterId == HCHRDP_BUST_KOROMARU)
        {
            overlayYOffset = 149.0f;
        }
        else if (work->characterId == HCHRDP_BUST_MUTATSU)
        {
            overlayYOffset = 81.0f;
        }
        else if (work->characterId == HCHRDP_BUST_KAZUSHI)
        {
            overlayYOffset = 100.0f;
        }
        else if (work->characterId == HCHRDP_BUST_AKINARI)
        {
            overlayYOffset = 76.0f;
        }
        else if (work->characterId == HCHRDP_BUST_DRUGSTORE_SHOPKEEPER)
        {
            overlayYOffset = 97.0f;
        }
        else if (work->characterId == HCHRDP_BUST_PHAROS)
        {
            overlayYOffset = 134.0f;
        }
        else if (work->characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
        {
            overlayYOffset = 122.0f;
        }
        else if (work->characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
        {
            overlayYOffset = 122.0f;
        }
        else if (work->characterId == HCHRDP_BUST_JUNPEI)
        {
            overlayYOffset = 111.0f;
            if ((work->variant == 4) || (work->variant == 5) ||
                (work->variant == 6))
            {
                overlayYOffset = 101.0f;
            }
        }
        else if (work->characterId == HCHRDP_BUST_KEN)
        {
            overlayYOffset = 130.0f;
        }
        else if (work->characterId == HCHRDP_BUST_FUUKA)
        {
            overlayYOffset = 116.0f;
        }
        else if (work->characterId == HCHRDP_BUST_RYOJI)
        {
            overlayYOffset = 119.0f;
        }
        else if (work->characterId == HCHRDP_BUST_BUNKICHI)
        {
            overlayYOffset = 136.0f;
        }
        else
        {
            overlayYOffset = 111.0f;
        }
        halfWidth = work->layerWidth * 512.0f / 2.0f;
        halfHeight = work->layerHeight * 64.0f / 2.0f;
        overlayVertices[0].u.els.scrVertex.x =
            position.x + 256.0f - halfWidth;
        overlayVertices[0].u.els.scrVertex.y =
            position.y + 32.0f - halfHeight +
            overlayYOffset + shiftY;
        overlayVertices[1].u.els.scrVertex.x =
            position.x + 256.0f + halfWidth - 1.0f;
        overlayVertices[1].u.els.scrVertex.y =
            position.y + 32.0f - halfHeight +
            overlayYOffset + shiftY;
        overlayVertices[2].u.els.scrVertex.x =
            position.x + 256.0f - halfWidth;
        overlayVertices[2].u.els.scrVertex.y =
            position.y + 32.0f + halfHeight + overlayYOffset -
            1.0f + shiftY;
        overlayVertices[3].u.els.scrVertex.x =
            position.x + 256.0f + halfWidth - 1.0f;
        overlayVertices[3].u.els.scrVertex.y =
            position.y + 32.0f + halfHeight + overlayYOffset -
            1.0f + shiftY;
        overlayVertices[0].u.els.u = 0.0f;
        overlayVertices[0].u.els.v = 0.0f;
        overlayVertices[1].u.els.u = 1.0f;
        overlayVertices[1].u.els.v = 0.0f;
        overlayVertices[2].u.els.u = 0.0f;
        overlayVertices[2].u.els.v = 1.0f;
        overlayVertices[3].u.els.u = 1.0f;
        overlayVertices[3].u.els.v = 1.0f;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, ((HChrdspTexture*)work->resources[1])->raster);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, overlayVertices, 4);
        work->alphaTimer--;
        if (work->alphaTimer <= 0)
        {
            work->alphaPhase = 0;
            work->alphaIndex++;
            if (work->alphaIndex > 5)
            {
                work->alphaIndex = 0;
            }
            switch (work->alphaIndex)
            {
            case 0:
                work->alphaTimer = 3;
                break;
            case 1:
                work->alphaTimer = 100;
                break;
            case 2:
                work->alphaTimer = 2;
                break;
            case 3:
                work->alphaTimer = 2;
                break;
            case 4:
                work->alphaTimer = 2;
                break;
            case 5:
                work->alphaTimer = 80;
                break;
            }
        }
        }
        else
        {
        work->alphaTimer--;
        if (work->alphaTimer <= 0)
        {
            work->alphaPhase = 1;
            work->alphaIndex++;
            if (work->alphaIndex > 5)
            {
                work->alphaIndex = 0;
            }
            switch (work->alphaIndex)
            {
            case 0:
                work->alphaTimer = 3;
                break;
            case 1:
                work->alphaTimer = 100;
                break;
            case 2:
                work->alphaTimer = 2;
                break;
            case 3:
                work->alphaTimer = 2;
                break;
            case 4:
                work->alphaTimer = 2;
                break;
            case 5:
                work->alphaTimer = 80;
                break;
            }
        }
        }
        }

        if ((work->resourceIndex < HCHRDP_LAYER_COUNT) ||
            (work->color.a != 255) || (work->drawTopLayer == 0))
        {
            break;
        }

        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++)
        {
            overlayVertices[vertexIndex].u.els.color.r = (f32)work->color.r;
            overlayVertices[vertexIndex].u.els.color.g = (f32)work->color.g;
            overlayVertices[vertexIndex].u.els.color.b = (f32)work->color.b;
            overlayVertices[vertexIndex].u.els.color.a = (f32)work->color.a;
            overlayVertices[vertexIndex].u.els.scrVertex.z =
                RwIm2DGetNearScreenZ() - work->zOffset;
            overlayVertices[vertexIndex].u.els.recipZ = recipZ;
        }
        halfWidth = work->layerWidth * 512.0f / 2.0f;
        halfHeight = work->layerHeight * 64.0f / 2.0f;
        overlayVertices[0].u.els.scrVertex.x =
            position.x + 255.0f - halfWidth;
        overlayVertices[0].u.els.scrVertex.y =
            position.y + 32.0f - halfHeight +
            155.0f + 64.0f;
        overlayVertices[1].u.els.scrVertex.x =
            position.x + 255.0f + halfWidth - 1.0f;
        overlayVertices[1].u.els.scrVertex.y =
            position.y + 32.0f - halfHeight +
            155.0f + 64.0f;
        overlayVertices[2].u.els.scrVertex.x =
            position.x + 255.0f - halfWidth;
        overlayVertices[2].u.els.scrVertex.y =
            position.y + 32.0f + halfHeight + 155.0f + 64.0f -
            1.0f;
        overlayVertices[3].u.els.scrVertex.x =
            position.x + 255.0f + halfWidth - 1.0f;
        overlayVertices[3].u.els.scrVertex.y =
            position.y + 32.0f + halfHeight + 155.0f + 64.0f -
            1.0f;
        overlayVertices[0].u.els.u = 0.0f;
        overlayVertices[0].u.els.v = 0.0f;
        overlayVertices[1].u.els.u = 1.0f;
        overlayVertices[1].u.els.v = 0.0f;
        overlayVertices[2].u.els.u = 0.0f;
        overlayVertices[2].u.els.v = 1.0f;
        overlayVertices[3].u.els.u = 1.0f;
        overlayVertices[3].u.els.v = 1.0f;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, ((HChrdspTexture*)work->resources[2])->raster);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, overlayVertices, 4);
        break;

    }
    default:
        break;
    }
}
#pragma pop
#pragma opt_dead_assignments reset
#pragma opt_loop_invariants reset

/* Releases a bust-up slot: frees its pending async request / archive, destroys the layer textures and sets the slot
 * idle. */
// FUN_00106730
void H_Chrdsp_Release(s16 index)
{
    s16 originalIndex;
    s32 resourceIndex;
    HChrdspWork* work;

    originalIndex = index;
    printf("!!! RELEASE CHAR %d\n", originalIndex);
    if (gHChrdspWorkTable[originalIndex].asyncRequest != NULL)
    {
        h_campPersonaCreateDispCtlFreeTask(gHChrdspWorkTable[originalIndex].asyncRequest,
                      gHChrdspWorkTable[originalIndex].archive);
        gHChrdspWorkTable[originalIndex].asyncRequest = NULL;
        gHChrdspWorkTable[originalIndex].archive = NULL;
    }
    else if (gHChrdspWorkTable[originalIndex].archive != NULL)
    {
        H_Cdvd_Destroy(gHChrdspWorkTable[originalIndex].archive);
        gHChrdspWorkTable[originalIndex].archive = NULL;
    }

    resourceIndex = 0;
    work = &gHChrdspWorkTable[originalIndex];
    while (resourceIndex < HCHRDP_LAYER_COUNT)
    {
        void** resource;

        resource = &work->resources[resourceIndex];
        if (*resource != NULL)
        {
            RwTextureDestroy(*resource);
            *resource = NULL;
        }
        resourceIndex++;
    }
    work->state = HCHRDP_STATE_IDLE;
}

/* Requests a bust-up: builds the texture name from character, layer and variant (the 'a' set between June 1 and Sept
 * 30, else 'b'), looks it up in the bust-up name table and requests the matching 'bustup/i_b_...bin' archive
 * ('bustup/bust_dummy.bin' when it is not listed); resets the slot to opaque white at scale 1 in state LOAD_ARCHIVE. */
// FUN_00106860
void H_Chrdsp_RequestBust(s16 index, s16 characterId, s16 layer, s16 variant)
{
    char path[256];
    s16 originalIndex;
    s32 signedIndex;
    s32 entryIndex;
    HChrdspWork* work;
    char* texturePath;

    originalIndex = index;
    signedIndex = originalIndex;
    printf("!!! READ DISP2  %d\n", signedIndex);

    gHChrdspWorkTable[signedIndex].resourceIndex = 0;
    gHChrdspWorkTable[signedIndex].characterId = characterId;
    gHChrdspWorkTable[signedIndex].layer = layer;
    gHChrdspWorkTable[signedIndex].variant = variant;
    H_Chrdsp_Release(originalIndex);

    if (layer < HCHRDP_LAYER_COUNT)
    {
        if (clndIsDateInRange(CALENDAR_MONTH_JUNE, 1, CALENDAR_MONTH_SEPTEMBER, 30) != 0)
        {
            if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
            {
                sprintf(path, "i_bust_%02d_%x%1da.tmx", characterId, layer, variant);
            }
            else if (characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
            {
                sprintf(path, "i_bust_29_%x%1da.tmx", layer, variant);
            }
            else
            {
                sprintf(path, "i_bust_%02d_%x%1da.tmx", characterId, layer, variant);
            }
        }
        else if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
        {
            sprintf(path, "i_bust_%02d_%x%1db.tmx", characterId, layer, variant);
        }
        else if (characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
        {
            sprintf(path, "i_bust_29_%x%1db.tmx", layer, variant);
        }
        else
        {
            sprintf(path, "i_bust_%02d_%x%1db.tmx", characterId, layer, variant);
        }
    }
    else if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
    {
        sprintf(path, "i_bust_%02d_%x%1d.tmx", characterId, layer, variant);
    }
    else if (characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
    {
        sprintf(path, "i_bust_29_%x%1d.tmx", layer, variant);
    }
    else
    {
        sprintf(path, "i_bust_%02d_%x%1d.tmx", characterId, layer, variant);
    }

    for (entryIndex = 0; entryIndex < 0x1388; entryIndex++)
    {
        if (sBustupTextureNames[entryIndex][0] == '\0')
        {
            sprintf(path, "bustup/bust_dummy.bin");
            break;
        }

        if (strcmp(sBustupTextureNames[entryIndex], path) == 0)
        {
            if (layer < HCHRDP_LAYER_COUNT)
            {
                if (clndIsDateInRange(CALENDAR_MONTH_JUNE, 1, CALENDAR_MONTH_SEPTEMBER, 30) != 0)
                {
                    if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
                    {
                        sprintf(path, "bustup/i_b_%02d%x%1da.bin", characterId, layer, variant);
                    }
                    else if (characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
                    {
                        sprintf(path, "bustup/i_b_29%x%1da.bin", layer, variant);
                    }
                    else
                    {
                        sprintf(path, "bustup/i_b_%02d%x%1da.bin", characterId, layer, variant);
                    }
                }
                else if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
                {
                    sprintf(path, "bustup/i_b_%02d%x%1db.bin", characterId, layer, variant);
                }
                else if (characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
                {
                    sprintf(path, "bustup/i_b_29%x%1db.bin", layer, variant);
                }
                else
                {
                    sprintf(path, "bustup/i_b_%02d%x%1db.bin", characterId, layer, variant);
                }
            }
            else if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
            {
                sprintf(path, "bustup/i_b_%02d%x%1d.bin", characterId, layer, variant);
            }
            else if (characterId == HCHRDP_BUST_REMAP_TO_29_IN_ANSWER)
            {
                sprintf(path, "bustup/i_b_29%x%1d.bin", layer, variant);
            }
            else
            {
                sprintf(path, "bustup/i_b_%02d%x%1d.bin", characterId, layer, variant);
            }
            break;
        }
    }

    work = &gHChrdspWorkTable[originalIndex];
    texturePath = work->texturePath;
    strcpy(texturePath, path);
    work->state = HCHRDP_STATE_LOAD_ARCHIVE;
    gHChrdspWorkTable[originalIndex].archive = H_Cdvd_Request(texturePath, HCDVD_FILEARCHIVE);
    gHChrdspWorkTable[originalIndex].color.r = 255;
    gHChrdspWorkTable[originalIndex].color.b = 255;
    gHChrdspWorkTable[originalIndex].color.g = 255;
    gHChrdspWorkTable[originalIndex].color.a = 255;
    gHChrdspWorkTable[originalIndex].layerWidth = 1.0f;
    gHChrdspWorkTable[originalIndex].layerHeight = 1.0f;
    gHChrdspWorkTable[originalIndex].usesCustomPath = true;
}










/* Removing this loses FUN_00103000 (MATCH nd0 -> MISMATCH nd48) - measured W161. */











// FUN_00106e90
void H_Chrdsp_SetAlpha(s16 index, u8 alpha)
{
    gHChrdspWorkTable[index].color.a = alpha;
}

// FUN_00106ec0
void H_Chrdsp_SetDrawMiddleLayer(s16 slot, u32 enable)
{
    gHChrdspWorkTable[slot].drawMiddleLayer = enable;
    if (enable != 0)
    {
        gHChrdspWorkTable[slot].alphaPhase = 1;
        gHChrdspWorkTable[slot].alphaIndex = 0;
        gHChrdspWorkTable[slot].alphaTimer = 2;
    }
}
// FUN_00106f30
void H_Chrdsp_SetDrawTopLayer(s16 slot, u32 enable)
{
    gHChrdspWorkTable[slot].drawTopLayer = enable;
}

// Provisional name: role read from the body and callers (Switches a bust-up slot whose layers are all loaded into the drawing ...)
// FUN_00106f60
void H_Chrdsp_StartDraw(s16 index, s16 value)
{
    if (gHChrdspWorkTable[index].state == HCHRDP_STATE_LOADED)
    {
        gHChrdspWorkTable[index].state = HCHRDP_STATE_DRAW;
    }
    gHChrdspWorkTable[index].unused0002 = value;
}

// Previous body omitted retail's debug-name checks (two kwlnTaskGetUpdating
// + strcmp guards bracketing the allocation) and the interrupt-disable
// pair around H_ChkMem_RwAllocateRaw. That callee was also missing its real
// second parameter (hint) - added as an unused param (its body never
// reads it) since the caller passes it in $a1 per retail. obj 88B->312B/
// 320B; residual is a small OR-condition register-choice floor.
// FUN_00106fb0
void H_Chrdsp_SetPosition(s16 index, RwV2d position)
{
    gHChrdspWorkTable[index].position = position;
}

// Provisional name: role read from the body and callers (True when a bust-up slot has loaded all its layers and waits to be ...)
// FUN_00106ff0
u32 H_Chrdsp_IsLoaded(s16 index)
{
    return gHChrdspWorkTable[index].state == HCHRDP_STATE_LOADED;
}
