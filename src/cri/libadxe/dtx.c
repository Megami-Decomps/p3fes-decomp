/* P4 twin port: src/cri/libadxe/dtx.c -> src/cri/libadxe/dtx.c. Bodies are P4's matched C retargeted to P3
 * addresses by tools/port_p4.py; each marker is a P3 retail address.
 * Check with: python tools/verify.py src/cri/libadxe/dtx.c */
#include "../../../cri/mwlib/ee/lib/libadxe/dtx.h"
#include <stdio.h>
#include <eetypes.h>
#include <eekernel.h>
#include <sifrpc.h>
/* 16 clients of 0x44 bytes from 0x007A1160: the retail loops of DTX_Finish, func_0053d730 and func_00559d18 count down from 15 (addiu $17, $0, 0xF), and the
 * client lookup at 0x005596d4 tests an index below 0x10 (sltiu 0x10) */
extern DTX_OBJ dtx_clnt[16];
extern sceSifClientData dtx_cd;
static Uint32 dtx_sbuf[64] __attribute__((aligned(64))); 
static Uint32 dtx_rbuf[64] __attribute__((aligned(64)));

// FUN_00559588
DTX dtx_create_rmt(Sint32 id, Sint8 *eewk, Sint8 *iopwk, Sint32 wklen)
{
    dtx_sbuf[0] = id;
    dtx_sbuf[1] = (Sint32)eewk;
    dtx_sbuf[2] = (Sint32)iopwk;
    dtx_sbuf[3] = wklen;
    
    sceSifCallRpc(&dtx_cd, 2, 0, dtx_sbuf, 4 * sizeof(Uint32), dtx_rbuf, sizeof(Uint32), NULL, NULL);
    
    return (DTX)dtx_rbuf[0];
}

// FUN_005595F8
void dtx_destroy_rmt(DTX dtx)
{
    dtx_sbuf[0] = (Sint32)dtx;
    
    sceSifCallRpc(&dtx_cd, 3, 0, dtx_sbuf, sizeof(Uint32), dtx_rbuf, 0, NULL, NULL);
}

extern void DTX_Destroy(DTX dtx);

extern void DTX_ExecHndl(DTX dtx);

extern Sint32 dtx_init_cnt;

// FUN_00559B98
void DTX_Finish(void)
{
    Sint32 i;
    DTX dtx;

    dtx = NULL;

    if (--dtx_init_cnt == 0) 
    {
        dtx++; // FAKE: this operation is invalid, it's only allowed for match purposes
        
        for (i = 0; i < 16; i++) 
        {
            dtx = &dtx_clnt[i];
    
            if (dtx->used == TRUE)
            {
                DTX_Destroy(dtx);
            }
        }
    }
}

extern void ADXCRS_Lock(void);

extern void func_0053d640(DTX dtx);

extern void ADXCRS_Unlock(void);

extern void func_005617c0(void);

extern void func_00559938(DTX dtx);

extern void func_005617d8(void);

// FUN_0053D730
void func_0053d730(void)
{
    Sint32 i;
    DTX dtx;

    ADXCRS_Lock();

    for (i = 0; i < 16; i++) 
    {
        dtx = &dtx_clnt[i];

        if (dtx->used == TRUE) 
        {
            func_0053d640(dtx);
        }
    }

    ADXCRS_Unlock();
}

// FUN_00559D18
void func_00559d18(void)
{
    Sint32 i;
    DTX dtx;

    func_005617c0();

    for (i = 0; i < 16; i++) 
    {
        dtx = &dtx_clnt[i];

        if (dtx->used == TRUE) 
        {
            func_00559938(dtx);
        }
    }

    func_005617d8();
}
