/* P4 twin port: src/cri/re4/mwstm.c -> src/cri/re4/mwstm.c. Bodies are P4's matched C retargeted to P3
 * addresses by tools/port_p4.py; each marker is a P3 retail address.
 * Check with: python tools/verify.py src/cri/re4/mwstm.c */
#include "cri_xpt.h"
#include "adx_stm.h"

extern void func_00569810(ADXSTM stm);

extern void func_00565bc0(ADXSTM stm);

extern void func_00566180(ADXSTM stm);

extern Sint32 func_00565fe8(ADXSTM stm);

extern void func_005465a0(ADXSTM stm);

extern void func_00546270(ADXSTM stm);

extern void ADXSTM_Stop(ADXSTM stm);

extern void ADXSTM_ReleaseFile(ADXSTM stm);

extern void func_00595e50(ADXSTM stm);

extern void func_00598640(ADXSTM stm);

// FUN_005666E0
void func_005666e0(ADXSTM stm)
{
	func_00569810(stm);
	func_00565bc0(stm);
}

// FUN_00566750
void func_00566750(ADXSTM stm)
{
	func_00569810(stm);
	func_00566180(stm);
}

// FUN_005667A8
Sint32 func_005667a8(ADXSTM stm)
{
	func_00569810(stm);
	return func_00565fe8(stm);
}

// FUN_005865C0
void func_005865c0(ADXSTM stm)
{
	func_005465a0(stm);
	func_00546270(stm);
}

// FUN_005865E8
void func_005865e8(ADXSTM stm)
{
	ADXSTM_Stop(stm);
	ADXSTM_ReleaseFile(stm);
}

// FUN_00595E28
void func_00595e28(ADXSTM stm)
{
	func_00595e50(stm);
	func_00598640(stm);
}

extern void func_00546270(ADXSTM stm);

// FUN_00586530
void MWSTM_SetFileRange(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct)
{
	func_00546270(stm);
	ADXSTM_BindFileNw(stm, fname, dir, ofst, nsct);
	ADXSTM_SetEos(stm, nsct);
}

// FUN_005864A8
ADXSTM MWSTM_Create(void *sj)
{
	return ADXSTM_Create(sj, 0);
}
