#ifndef COMUEVENTTYPES_H
#define COMUEVENTTYPES_H

#include "Utils.h"
#include "comuSasoiData.h"

/* One step of a community event record (comuEventExecStep): advances the record's state machine and, when the next step asks the player to choose,
 * stores the 1-based choice index in *answerCount (the choice is record->prompts[*answerCount - 1]). Returns 0 once the record is done. */
u32 comuEventExecStep(ComuSasoiCandidate* record, s32* answerCount, s32 allowAnswers);

/* Choice result slots used by the social event dispatcher. Other scenes can reuse these slots. */
typedef enum ComuCutSlot
{
    COMU_CUT_INVITATION_COMMIT_GATE = 7,
    COMU_CUT_RANKUP_BRANCH          = 9
} ComuCutSlot;

#endif
