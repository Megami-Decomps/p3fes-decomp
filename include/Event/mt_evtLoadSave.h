#ifndef EVENT_MT_EVTLOADSAVE_H
#define EVENT_MT_EVTLOADSAVE_H

#include "Utils.h"
#include "Event/mt_evtNode.h"
u32 evtSaveScene(s32 enable, EvtEventWork* work);
void evtLoadUnitChildren(EvtSceneSource* source, EvtEventWork* work, EvtNode* node, u16 resKey);
void evtLoadBustUpNodes(EvtSceneSource* source, EvtEventWork* work);
s32 evtLoadSceneNodes(EvtSceneSource* source, EvtEventWork* work);

#endif