#ifndef RPGEOMETRY_H
#define RPGEOMETRY_H

#include "rw/rwplcore.h"

/* The SDK's geometry lock pair (rw/world/bageomet.h), kept out of rw/rpworld.h on purpose: the vendor units (src/rw) declare them
 * over their own raw views and would stop compiling if rpworld.h carried these. rw/rpworldTypes.h includes this header; every
 * first-party caller (mdlEffect, k_vpad, k_draw, k_sceneDraw, k_shadow, ...) holds the geometry as an RpGeometry* and uses this
 * one prototype. */
typedef struct RpGeometry RpGeometry;

/* RpGeometryFlag (rw/world/bageomet.h). Used by material animation, tint and wall fades. */
#define rpGEOMETRYMODULATEMATERIALCOLOR 0x40

/* Retail ORs the (RwUInt16) lock mode into the lock flags; returns the geometry. */
RpGeometry* RpGeometryLock(RpGeometry* geometry, RwInt32 lockMode);
/* Rebuilds the instance data from the locked geometry; returns the geometry, null on failure. */
RpGeometry* RpGeometryUnlock(RpGeometry* geometry);

#endif
