/* The geometry builders of the field effect units (k_vpad.c, eff_after.c), as those units see them: retail's RpGeometry creators
 * with the narrow index arguments of the call sites (func_00493710 creates a geometry, func_00493210 sets the vertex indices of one
 * triangle, func_00493230 its material). One header so that the two units, once one file, still count as one site. */
extern RpGeometry* func_00493230(RpGeometry* geometry, RpTriangle* triangle, RpMaterial* material);
extern void* func_00493710(s32 vertexCount, s32 triangleCount, u32 format);
extern void func_00493210(void* geometry, void* triangle, u16 vertex1, u16 vertex2, u16 vertex3);
