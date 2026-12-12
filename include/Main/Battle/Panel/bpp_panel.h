#ifndef BPP_PANEL_H
#define BPP_PANEL_H

#include "Utils.h"
#include "rw/rwplcore.h"

/* BppPanelWork.badStatusLayout: the parameter layout variant of the ailment shown (bppPanelSetBadStatus maps the ailment to it) */
typedef enum
{
    BPP_BADSTATUS_LAYOUT_CHARM = 0,
    BPP_BADSTATUS_LAYOUT_DISTRESS = 1,
    BPP_BADSTATUS_LAYOUT_DIZZY = 2,
    BPP_BADSTATUS_LAYOUT_FEAR = 3,
    BPP_BADSTATUS_LAYOUT_RAGE = 4,
    BPP_BADSTATUS_LAYOUT_FREEZE = 5,
    BPP_BADSTATUS_LAYOUT_SHOCK = 6,
    BPP_BADSTATUS_LAYOUT_POISON = 7,
    BPP_BADSTATUS_LAYOUT_DEAD = 8,
    BPP_BADSTATUS_LAYOUT_OVERHEAT = 10 /* shares the layout 4 variant */
} BppBadStatusLayout;

/* One glyph sprite of a number display: four Im2D vertices (0x100 bytes). */
typedef struct BppDigit {
    RwIm2DVertex vertex[4];
} BppDigit;

typedef struct BppFrame
{
    u8 pad_00[0x0c];
    s32 width;       /* 0x0c */
    s32 height;      /* 0x10 */
    u8 pad_14[8];
    u8 color[4][4];  /* 0x1c: per-corner RGBA */
} BppFrame;

/* A 2D point or offset in panel space. */
typedef struct BppVec2
{
    f32 x;
    f32 y;
} BppVec2;

/* Two points (a spark path's corners or its Bezier handle offsets). */
typedef struct BppVec2Pair
{
    BppVec2 a;
    BppVec2 b;
} BppVec2Pair;

/* Three keys (0..1) of a blink ramp: rise start, rise end, fall start. */
typedef struct BppRampKeys
{
    f32 riseStart;
    f32 riseEnd;
    f32 fallStart;
} BppRampKeys;

/* An RGBA colour handed to the quad colour setter. */
typedef struct BppColor
{
    u8 rgba[4];
} BppColor;

/* A panel quad: four Im2D vertices, drawn as two triangles. */
typedef struct BppGaugeQuad
{
    RwIm2DVertex vertex[4];
} BppGaugeQuad;

/* State of the parameter overlay (BppPanelWork.parameter). One variant per BppPanelWork.layout; every variant starts with its quads. */
typedef struct BppParamLayout0
{
    BppGaugeQuad quads[3];
    s32 offset[3];               /* 0x300 */
    s32 timer;                   /* 0x30c */
} BppParamLayout0;

typedef struct BppParamLayout1
{
    BppGaugeQuad quads[6];
    s32 offset[3];               /* 0x600 */
    s32 timer;                   /* 0x60c */
} BppParamLayout1;

typedef struct BppParamLayout2
{
    BppGaugeQuad quads[3];
    s32 offset[3];               /* 0x300 */
    s8 kind[3];                  /* 0x30c */
    s8 slot[3];                  /* 0x30f */
    u8 pad_0312[2];
    s32 timer;                   /* 0x314 */
} BppParamLayout2;

typedef struct BppParamLayout3
{
    BppGaugeQuad quads[2];
    s32 offset[2];               /* 0x200 */
    s8 variant[2];               /* 0x208 */
    s8 pad_020a[2];
    s32 timer;                   /* 0x20c */
} BppParamLayout3;

/* Layouts 4 and 10. */
typedef struct BppParamLayout4
{
    BppGaugeQuad quads[2];
    s32 offset[2];               /* 0x200 */
    s8 kind[2];                  /* 0x208 */
    s8 slot[2];                  /* 0x20a */
    s32 timer;                   /* 0x20c */
} BppParamLayout4;

typedef struct BppParamLayout5
{
    BppGaugeQuad quads[5];
    s32 offset[3];               /* 0x500 */
    s8 slot[3];                  /* 0x50c */
    u8 pad_050f;
    s32 timer;                   /* 0x510 */
} BppParamLayout5;

typedef struct BppParamLayout6
{
    BppGaugeQuad quads[3];
    s32 shockFrame;              /* 0x300 */
} BppParamLayout6;

typedef struct BppParamLayout7
{
    BppGaugeQuad quads[4];
    s32 offset[4];               /* 0x400 */
    s8 kind[4];                  /* 0x410 */
    s8 spin[4];                  /* 0x414 */
    s8 flip[4];                  /* 0x418 */
    s32 timer;                   /* 0x41c */
} BppParamLayout7;

typedef struct BppParamLayout8
{
    BppGaugeQuad quads[1];
} BppParamLayout8;

typedef struct BppParamLayout9
{
    BppGaugeQuad quads[1];
} BppParamLayout9;

/* The variant is selected by BppPanelWork.badStatusLayout, the field bppPanelDrawParameterLayout and bppPanelBuildParameterLayout switch on (0..10; 10 shares the layout 4 variant). */
typedef union BppParameterLayout /* tagged: BppPanelWork.badStatusLayout */
{
    BppParamLayout0 layout0;
    BppParamLayout1 layout1;
    BppParamLayout2 layout2;
    BppParamLayout3 layout3;
    BppParamLayout4 layout4;
    BppParamLayout5 layout5;
    BppParamLayout6 layout6;
    BppParamLayout7 layout7;
    BppParamLayout8 layout8;
    BppParamLayout9 layout9;
} BppParameterLayout;

typedef struct BppPanelWork {
    u32 flags;                     /* 0x000 */
    u16 partyId;                   /* 0x004. Texture set of the party member */
    u8 pad_0006[0x0a];
    BppGaugeQuad frameQuad[5];     /* 0x010 */
    f32 originX;                   /* 0x510 */
    f32 originY;                   /* 0x514 */
    f32 slideX;                    /* 0x518. Detail slide offset */
    f32 slideY;                    /* 0x51c */
    f32 growX;                     /* 0x520. Appear offset */
    f32 growY;                     /* 0x524 */
    s32 condition;                 /* 0x528. Physical condition 1..5 shown by the condition icon, 0 none (bppPanelSetCondition) */
    u8 pad_052c[4];
    BppGaugeQuad conditionQuad;      /* 0x530. The condition icon */
    BppGaugeQuad meterQuad;        /* 0x630 */
    BppGaugeQuad meterShadeQuad;   /* 0x730 */
    s32 badStatusLayout;                    /* 0x830. Parameter layout variant, see `parameter` */ // Provisional name: 'bad status layout' is the reading of the setter and one reader
    s32 hp;                        /* 0x834. HP shown (bppPanelSetHp) */
    s32 maxHp;                     /* 0x838. Maximum HP, the gauge scale */
    s32 sp;                        /* 0x83c. SP shown (bppPanelSetSp) */
    s32 maxSp;                     /* 0x840. Maximum SP, the gauge scale */
    s32 damageFlashTimer;          /* 0x844. Frames since bppPanelStartDamageFlash, 0..16: indexes gBppPanelPopOffsetTail (and gBppPanelPopOffsetHead below 11); the red tint holds below 11 and fades back to white up to 16 */
    s32 detailTimer;               /* 0x848 */
    s32 refreshTimer;              /* 0x84c */
    float primaryAnimation;        /* 0x850 */
    float secondaryAnimation;      /* 0x854 */
    u8 pad_0858[8];
    BppDigit hpDigits[3];          /* 0x860. HP number digits */
    BppDigit spDigits[3];          /* 0xb60. SP number digits */
    BppGaugeQuad hpGauge;          /* 0xe60. HP gauge */
    BppGaugeQuad spGauge;          /* 0xf60. SP gauge */
    BppParameterLayout parameter;  /* 0x1060. The variant is selected by `layout` */
} BppPanelWork;

enum {
    BPP_PANEL_FLAG_INITIALIZED = 0x1,
    BPP_PANEL_FLAG_SHOW_CONDITION = 0x2,
    BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT = 0x4,
    BPP_PANEL_FLAG_STATUS_REFRESH = 0x8,
    BPP_PANEL_FLAG_VISIBLE = 0x10,
    BPP_PANEL_FLAG_DAMAGE_FLASH = 0x20, /* set by bppPanelStartDamageFlash: the 16-frame red tint and shake of a party member's panel after hp / sp loss; bppPanelUpdateLayout clears it when damageFlashTimer reaches 16 */
    BPP_PANEL_FLAG_DETAIL_ACTIVE = 0x40,
    BPP_PANEL_FLAG_DETAIL_CLOSING = 0x80,
    BPP_PANEL_FLAG_STATUS_REFRESH_PENDING = 0x100,
    BPP_PANEL_FLAG_ACTION_OVERLAY = 0x200,
};

void bppPanelDestroy(BppPanelWork* object);
void bppPanelUpdateLayout(BppPanelWork* work);
void bppPanelRenderQuads(BppPanelWork* work);
void bppPanelSetHp(BppPanelWork* work, s32 value);
void bppPanelSetSp(BppPanelWork* work, s32 value);
void bppPanelSetBadStatus(BppPanelWork* work, u32 event);
void bppPanelSetCondition(BppPanelWork* panel, u32 command);
void bppPanelDrawParameterLayout(BppPanelWork* work);
void bppPanelRequestStatusRefresh(BppPanelWork* work);
void bppPanelCancelStatusRefresh(BppPanelWork* work);
void bppPanelActivateDetail(BppPanelWork* work);
void bppPanelDeactivateDetail(BppPanelWork* work);
void bppPanelShow(BppPanelWork* work);
void bppPanelStartDamageFlash(BppPanelWork* work);
void bppPanelEnableActionOverlay(BppPanelWork* work);
void bppPanelDisableActionOverlay(BppPanelWork* work);
void bppPanelSetPrimaryAnimation(float value, BppPanelWork* work);
void bppPanelSetSecondaryAnimation(float value, BppPanelWork* work);
void bppPanelInit(BppPanelWork* object, u32 pcId);

#endif
