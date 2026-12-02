/* P4 twin port: src/cri/re4/sfx_zmv_forward_bbd8.c -> src/cri/re4/sfx_zmv_forward_bbd8.c. Bodies are P4's matched C retargeted to P3
 * addresses by tools/port_p4.py; each marker is a P3 retail address.
 * Check with: python tools/verify.py src/cri/re4/sfx_zmv_forward_bbd8.c */
#include "cri_xpt.h"
extern Uint32 SFXZ_SetZclip(Uint32 handle, float nearPlane, float farPlane);

/* Layout read off this unit's retail accesses (offsets from the object base). */
typedef struct SfxZmvForwardBbd8A0Obj {
	Uint8 pad_00[0x24];
	Uint32 field_24;  /* 0x24 */
} SfxZmvForwardBbd8A0Obj;

extern Uint32 func_005a0b00(Uint32 handle, float nearPlane, float farPlane);

extern Uint32 func_005a0b98(Uint32 handle, float *nearPlane, float *farPlane);

// FUN_0059FF48
Uint32 func_0059ff48(SfxZmvForwardBbd8A0Obj *a0, float nearPlane, float farPlane)
{
	return func_005a0b00(a0->field_24, nearPlane, farPlane);
}

// FUN_0059FF60
Uint32 func_0059ff60(SfxZmvForwardBbd8A0Obj *a0, float *nearPlane, float *farPlane)
{
	return func_005a0b98(a0->field_24, nearPlane, farPlane);
}
