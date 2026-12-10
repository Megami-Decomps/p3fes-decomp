#ifndef BR_CARD_IDS_H
#define BR_CARD_IDS_H

/* Shuffle task states identified by the r2 shuffle traces and brRootUpdateShuffleRootTask. */
typedef enum BrCardState
{
    BR_CARD_STATE_NONE = 0,
    BR_CARD_STATE_CREATED = 1,
    BR_CARD_STATE_LOADED = 2,
    BR_CARD_STATE_NO_TUTORIAL = 3,
    BR_CARD_STATE_TUTORIAL = 4, // Provisional name: the tutorial archive is requested here, but the tutorial branch was not traced.
    BR_CARD_STATE_CARD_PICKED = 0x11,
    BR_CARD_STATE_REWARD = 0x16,
    BR_CARD_STATE_REWARD_DONE = 0x17, // Provisional name: the trace reaches this between the reward and the reset; the exact boundary is not established.
} BrCardState;

/* BrCardWork.flags: the r2 shuffle traces record loading, fading and the card-pick window. */
#define BR_CARD_FLAG_ACTIVE 0x0001u
#define BR_CARD_FLAG_SHUFFLING 0x0020u // Provisional name: the meaning is inferred from the start and pick timings.
#define BR_CARD_FLAG_PICKED_MESSAGE 0x0040u
#define BR_CARD_FLAG_LOADING 0x0080u
#define BR_CARD_FLAG_FADING_OUT 0x0100u
#define BR_CARD_FLAG_SHORTEN_REAPER 0x1000u // Provisional name: sflRootEndShuffle sets FLG_FIELD_SHORTEN_REAPER_LIMIT, but the card that triggered it was not identified.

/* Battle-result task states observed in the r2 visit trace (not the shuffle task). */
typedef enum BrRootState
{
    BR_ROOT_STATE_WAIT_FADE_OUT = 0,
    BR_ROOT_STATE_PANEL_SLIDE = 1,
    BR_ROOT_STATE_ARCHIVES = 3, // Provisional name: the case waits for brResIsBaseArchiveLoading; the full scope of this state was not traced.
    BR_ROOT_STATE_REWARD_SHOWN = 6, // Provisional name: the trace enters this with brPanelSetRewards and brPanelStartSlideIn; the display boundary is uncertain.
    BR_ROOT_STATE_REWARD_PHASE = 7, // Provisional name: the dispatcher advances several reward states; the scope of this one is uncertain.
    BR_ROOT_STATE_FINISHED = 0xd,
} BrRootState;

#endif
