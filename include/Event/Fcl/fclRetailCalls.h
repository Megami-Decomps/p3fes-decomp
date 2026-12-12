#ifndef EVENT_FCL_FCLRETAILCALLS_H
#define EVENT_FCL_FCLRETAILCALLS_H

#include "Utils.h"
#include "nmMesWindow.h"

void sdkSndStartStream(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
/* At 003F17CC the shop passes a word item ID; at 00403FD4 it passes a
 * signed halfword ID and a byte count. The callee narrows the ID itself
 * at 00170C28-00170C2C (and again on the alternate path at 00170C50). */
u32 datAddItemCount();
u16 datPersonaGetHeroStockCapacity(void);
/* Some retail Fcl callers forward a word return value without a width conversion. */
u32 nmMesWindowRequestCurrentMessage();

#endif
