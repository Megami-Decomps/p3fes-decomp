#ifndef BTL_EFFECT_TARGET_H
#define BTL_EFFECT_TARGET_H

/* Retail passes the ID as a full word at 001FFD18 and 00204B94, then the
 * callee uses its low halfword. Keep the unprototyped call ABI. */
void btlTargetSelectionSetTargetByUnitId();

#endif
