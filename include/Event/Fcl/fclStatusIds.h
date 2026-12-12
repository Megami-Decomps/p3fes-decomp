#ifndef EVENT_FCL_FCLSTATUSIDS_H
#define EVENT_FCL_FCLSTATUSIDS_H

typedef enum FclAssistFlags
{
    FCL_ASSIST_DISPATCH_PENDING = 0x1,
    FCL_ASSIST_DRAIN            = 0x2
} FclAssistFlags;

typedef enum FclAssistRequestFlags
{
    FCL_ASSIST_REQUEST_WAIT_SLOTS = 0x1,
    FCL_ASSIST_REQUEST_ACTIVE     = 0x2,
    FCL_ASSIST_REQUEST_CLOSING    = 0x4
} FclAssistRequestFlags;

typedef enum FclAssistSlotFlags
{
    FCL_ASSIST_SLOT_LOADED          = 0x2,
    FCL_ASSIST_SLOT_RELEASE_PENDING = 0x4
} FclAssistSlotFlags;

typedef enum PsModelFlags
{
    PS_MODEL_FLAG_READY                = 0x1,
    PS_MODEL_FLAG_ENABLE_FADE_AND_DRAW = 0x10000
} PsModelFlags;

typedef enum PsModelState
{
    PS_MODEL_STATE_REPLACE = 2,
    PS_MODEL_STATE_STREAM  = 3,
    PS_MODEL_STATE_UPDATE  = 4
} PsModelState;

typedef enum PsStatusFacility
{
    PS_STATUS_FACILITY_COMBINE = 2,
    PS_STATUS_FACILITY_ANTIQUE = 3,
    PS_STATUS_FACILITY_BOOK    = 4
} PsStatusFacility;

/* Flags accepted by psStatusSetStateON and tested on FclMiscScreenWork. */
typedef enum PsStatusFlags
{
    PS_STATUS_VISIBLE       = 0x1,
    PS_STATUS_HIDE_VALUES   = 0x2,
    PS_STATUS_RESET_PERSONA = 0x4,
    PS_STATUS_FADE_IN       = 0x8,
    PS_STATUS_FADE_OUT      = 0x10,
    PS_STATUS_LOADED        = 0x20,
    PS_STATUS_SLIDING       = 0x40
} PsStatusFlags;

typedef enum PsStatusState
{
    PS_STATUS_STATE_LOAD      = 2,
    PS_STATUS_STATE_WAIT_LOAD = 3,
    PS_STATUS_STATE_UPDATE    = 4
} PsStatusState;

#endif
