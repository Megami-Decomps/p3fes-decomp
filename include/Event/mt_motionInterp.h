#ifndef MT_MOTION_INTERP_H
#define MT_MOTION_INTERP_H

#include "Event/mt_evtNode.h"

/* Retail tests the full EE argument register for each enable flag. */
f32 evtLerpFloatIfEnabled(s32 enabled, f32 blend, f32 current, f32 target);
void mtMiscLerpMotionMatrix(s32 enabled, f32 blend, EvtMotionMatrix* from, EvtMotionMatrix* to,
                  EvtMotionMatrix* out);

void evtSlightSampleAtFrame(EvtEventWork* work, EvtNode* node, s32 frame, EvtMotionMatrix* out,
                  f32* outPrimary, f32* outSecondary);

#endif
