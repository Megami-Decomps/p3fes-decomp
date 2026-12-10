#ifndef BP_ROOT_IDS_H
#define BP_ROOT_IDS_H

/* BpRootWork.flags: r2 wheel and target-selection traces. */
#define BP_ROOT_FLAG_COMMAND_INPUT 0x00000004u
#define BP_ROOT_FLAG_COMMAND_DECIDED 0x00000008u
#define BP_ROOT_FLAG_BIT_04 0x00000010u // Need a draw trace of bausDraw during the R1 view; the captured view shows no panel.
#define BP_ROOT_FLAG_SELECTION_REQUESTED 0x00000200u
#define BP_ROOT_FLAG_TARGET_SELECTION 0x00010000u
#define BP_ROOT_FLAG_BIT_17 0x00020000u // Need a BpRootWork flag trace of a banner shown while the target display is active.

/* BcmPanel.flags2: one bit selects the active union layout; not BcmWork.flags. */
#define BCM_PANEL_LIST_ITEM 0x01u
#define BCM_PANEL_LIST_SKILL 0x02u
#define BCM_PANEL_LIST_OPERATION 0x04u
#define BCM_PANEL_LIST_PERSONA 0x08u

/* BppMainWork.flags: bppMainUpdate slides out when any of these bits is set. */
#define BPP_MAIN_FLAG_HIDE_FOR_COMMAND 0x10u // Provisional name: the r2 R1 trace ties this to the order view, not to command choice.
#define BPP_MAIN_FLAG_HIDE_FOR_ANALYZE 0x20u // Provisional name: the setter/clearer indicate Analyze, but the pair did not run in the traces.
#define BPP_MAIN_FLAG_HIDE_FOR_ACTION 0x40u

#endif
