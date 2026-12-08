#ifndef DATSCRIPT_H
#define DATSCRIPT_H

#include "Utils.h"

typedef struct ScrData ScrData;
typedef struct DatUnit DatUnit;

u8 datScriptIsCurrent(ScrData* scr); 
u32 datScript00311250(void);
/* Runs calculation script `handler` for a command of `source` on `target` and returns its published result. */
s32 datScriptRunFormula(u32 handler, DatUnit* source, DatUnit* target, u16 skillId, u32 parameter);

u32 datScriptIsSourcePc(void);

#endif