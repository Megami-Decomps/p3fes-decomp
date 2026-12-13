#ifndef MDLEFFECTLIGHTSTATE_H
#define MDLEFFECTLIGHTSTATE_H

#include "rw/rwplcore.h"

/* Shared state of the battle-effect light and camera passes (0x00957270): the published EPL model
 * matrix, the two fading light colours, their update flag and the device-frame matrix. */
typedef struct MdlEffectLightState {
    RwMatrix matrix;          /* +0x00 */
    RwRGBAReal colors[2];     /* +0x40: the ambient and directional light colours */
    s32 updated;              /* +0x60 */
    u8 pad64[0xC];
    RwMatrix customCameraMatrix;     /* +0x70 */
} MdlEffectLightState;
extern MdlEffectLightState gEffectLightState;

#endif
