#ifndef RPMATFX_H
#define RPMATFX_H

/* The material effects RpMatFXMaterialGetEffects (func_00469030) returns: RenderWare's RpMatFXMaterialFlags, in the SDK's order (NULL, BUMPMAP, ENVMAP, BUMPENVMAP, DUAL,
 * UVTRANSFORM, DUALUVTRANSFORM). A vendor enum the tree's rw headers did not carry yet; the values are read from first-party code: mdlSetupMatFXMaterial's switch maps 1 .. 6 to
 * the pipelines 0x10021 .. 0x10024 / 0x1002a / 0x1002b (default 0x10020), mdlAtomicEnableEnvMapState tests `& 2` (environment map and bump environment map), and the UV animation
 * code (mdlUvAnimSet / mdlUvAnimUpdate / mdlUvAnimSetTime) switches on 5 and 6 to find the UV-animated materials. Names and evidence: the w6-mdl enum proposals and their review. */
typedef enum RpMatFXMaterialFlags
{
    rpMATFXEFFECTNULL = 0,           /* plain material: mdlSetupMatFXMaterial takes the default pipeline */
    rpMATFXEFFECTBUMPMAP = 1,        /* pipeline 0x10021 */
    rpMATFXEFFECTENVMAP = 2,         /* pipeline 0x10022 */
    rpMATFXEFFECTBUMPENVMAP = 3,     /* pipeline 0x10023; (effects & 2) is set */
    rpMATFXEFFECTDUAL = 4,           /* pipeline 0x10024 */
    rpMATFXEFFECTUVTRANSFORM = 5,    /* pipeline 0x1002a; the UV animation code finds these materials */
    rpMATFXEFFECTDUALUVTRANSFORM = 6 /* pipeline 0x1002b; the same UV animation switch */
} RpMatFXMaterialFlags;

#endif
