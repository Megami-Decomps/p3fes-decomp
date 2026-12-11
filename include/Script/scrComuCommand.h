#ifndef SCRCOMUCOMMAND_H
#define SCRCOMUCOMMAND_H

#include "Utils.h"
#include "Main/datSocialLink.h"
#include "comuTable.h"

// 24 bytes. Payload of adminiChangeSeq(ADMINI_SEQ_FIELD2) when the field sequence starts a social link event.
// adminiChangeSeq is asked to copy 0x1c bytes; the last word is never filled in by the comu code.
typedef struct ScrComuEventReq
{
    u8 unused0000[0x0c];                  // 0x0000. unused: filled whole by file-record, never read
    u32 eventId;     // 0x0c
    u32 variantId;   // 0x10. Variant id: the event reader's variantId (the prompt entry's arg / the output of comuTimerFindSchoolSceneEvent)
    u32 subVariantId; // 0x14. The event reader's sub-variant id
} ScrComuEventReq;


#endif
