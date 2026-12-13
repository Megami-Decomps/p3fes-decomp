#ifndef _H_CAMP_PERSONA_H
#define _H_CAMP_PERSONA_H
#include "Utils.h"
#include "Camp/_h_camp_status.h"
#include "Main/Battle/Data/datPersonaTypes.h"

struct HSfdAsyncEntry;
typedef struct KwlnTask KwlnTask;

typedef struct CampPersonaDrawParams
{
    f32 alpha;
    f32 x;
    f32 y;
    void* persona;
    s32 mode;
    s32 frame;
    s32 fade;
} CampPersonaDrawParams;

void h_campStatusDrawPersona(CampVec2 position, CampVec2 otherPosition, f32 depth,
                  DatPersonaWork* persona, s32 mode, s32 frame, s32 fade);
void h_campStatusDrawPersonaLevel(CampVec2 position, f32 depth, DatPersonaWork* personaData, s32 fade);
void h_campStatusDrawPersonaNameAndRing(CampVec2 position, f32 depth, DatPersonaWork* persona, s32 fade);
void h_campStatusDrawPersonaTransition(CampVec2 position, f32 depth, DatPersonaWork* persona,
                  s32 animationFrame);
void* h_campStatusUpdatePcStatusPartsTask(KwlnTask* task);
KwlnTask* h_campPersonaCreateDispCtlFreeTask(struct HSfdAsyncEntry* textureRequest, HCdvd* cdvd);

#endif