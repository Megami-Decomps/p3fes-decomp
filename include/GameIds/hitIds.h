#ifndef GAMEIDS_HITIDS_H
#define GAMEIDS_HITIDS_H

/* Result of a skill's hit test (datCalcRollHitOutcome, stored in BtlAction::hitOutcome by btlTargetCalcActionResults). The three class values are the
 * affinity class bits moved from bits 24..26 down to bits 8..10; the function tests the target's affinity word in the order repel, absorb, null
 * (AFFINITY_REPEL / AFFINITY_ABSORB / AFFINITY_NULL in elementIds.h; Tetrakarn / Makarakarn and the Counter skills also give REPEL). */
#define BTL_HIT_OUTCOME_HIT    0x001 /* the skill lands */
#define BTL_HIT_OUTCOME_MISS   0x004
#define BTL_HIT_OUTCOME_NULL   0x100 /* blocked: the target nulls the element */
#define BTL_HIT_OUTCOME_REPEL  0x200 /* reflected back at the user */
#define BTL_HIT_OUTCOME_ABSORB 0x400 /* absorbed: the target is healed */

/* Kind of a landed hit (datCalcRollHitKind, stored in BtlAction::hitKind; datCalc.c's damage terms test 2, 8 and 0x10 on it). 2 and 4
 * knock the target down (datCalcCheckKnockDown). */
#define BTL_HIT_KIND_PLAIN         0x01
#define BTL_HIT_KIND_CRITICAL      0x02
#define BTL_HIT_KIND_WEAK          0x04 /* the hit lands on the target's weakness (AFFINITY_WEAK) */
#define BTL_HIT_KIND_DOUBLE_STRIKE 0x08 /* the weapon's double strike */
#define BTL_HIT_KIND_REPEL         0x10 /* on the repel branch */

#endif
