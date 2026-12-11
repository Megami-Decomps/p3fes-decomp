#ifndef _H_CAMP_IMPORTS_H
#define _H_CAMP_IMPORTS_H

// Engine routines called from the camp screens (h_camp.c). One prototype per
// routine: every camp translation-unit section shares these declarations.
#include "Utils.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"

// Frees a maestro/archive resource obtained from the sprite loaders.

// Releases a maestro sprite-set resource.

// Resource table of the target/equipment list screens (two sprite sets).
extern void* gCampScreenSprites[12];

// (declared in Camp/h_camp.h)

void* h_campUpdatePersonaKaniControlTask(KwlnTask* task);

typedef struct KwlnTask KwlnTask;
typedef struct CampMainDrawItem CampMainDrawItem;
struct MaestroBlobNode;

// Persona display-control screen (camp main menu / status persona selector).
void* h_campPersonaUpdateDispCtlDrawTask(KwlnTask* task);
KwlnTask* h_campPersonaCreateDispCtlDrawTask(KwlnTask* parent, u32 priority, f32 depth, u32 personaId, u32 tint);
void h_campPersonaDispCtlDraw(KwlnTask* task);
u32 h_campStatusUpdatePersonaListRecords(CampMainDrawItem* items, struct MaestroBlobNode* const* resources,
                 const s16* personaIds, s16 selected);
void h_campStatusDrawPersonaDetailRecord(CampMainDrawItem* item, struct MaestroBlobNode* const* resources, s32 recordIndex,
                  const s16* personaIds, s16 selected, s16 personaIndex);
u32 h_campStatusUpdatePersonaDetailRecords(CampMainDrawItem* items, struct MaestroBlobNode* const* resources,
                 const s16* personaIds, s16 selected, s16 personaIndex);

// Draws a number or string field at a fixed width (same declaration as Event/Fcl/fclShopDraw.h).
s32 fclDrawNumber(s32 x, s32 y, f32 depth, u8 color, s32 font, const void* text, s32 flags);

// Returns the sprite set of a font/UI resource slot.
void* H_Maestro_GetCampFontSpritePack(s32 font);

// Persona skill-slot lookup.
s32 datPersonaGetAffinity(DatPersonaWork* persona, s32 elementIdx);

u32 datGetItemEquipMask(s16 id);

// Bridge screen task controls (work: CampBridgeScreenWork).
void h_campFrStatusBeginPersonaClose(KwlnTask* task);
void h_campFrStatusBeginPersonaSlideOut(KwlnTask* task);
u32 h_campFrStatusGetPersonaCommand(KwlnTask* task);

#endif
