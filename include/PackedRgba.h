#ifndef PACKEDRGBA_H
#define PACKEDRGBA_H

#include "Utils.h"
#include "rw/rwplcore.h"

/* A colour held as one 32-bit word whose channel bytes are also read: RenderWare's packed-word idiom
 * (RwRGBA is a packed RwUInt32). The effect and battle code pass colours around as u32 (a caller hands
 * in -1, the colour-modulate callbacks take the word) and read the channels from a spilled copy. */
typedef union PackedRgba /* packed: sw .word at 0x3490bc; lbu .rgba.a (+3) of the same stack word at 0x3490c0 (effBlurFilterTickSlotsA) */ {
    u32 word;
    RwRGBA rgba;
} PackedRgba;

#endif
