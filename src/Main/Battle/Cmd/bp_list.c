#include "Kernel/Kwln/kwlnTask.h"
#include "h_pad.h"
#include "Main/Battle/Cmd/bas_main.h"
#include "Kosaka/k_assert.h"

#include "Utils.h"
#include "h_snd.h"
#include "Main/Battle/Cmd/bp_list.h"

void bpListPlaySound(BpListWork* state, s32 mode);


 // bp_root.c

/* Cursor logic shared by the command lists (BpListWork): Down/Up with auto-repeat move `selected` and wrap from the
 * last row to the first and the reverse, R2 / L2 jump one page, `scroll` is kept so the cursor stays inside the
 * `shown` rows, the cursor sound is played (bpListPlaySound: 0 down, 1 up, 3 R2, 7 L2, 4 / 5 wrap down / up) and flag
 * 1 is set when the selection changed; flag 2 is set when the cursor lands on the first or last row and ignores the
 * d-pad until it is released, so a held direction stops at the list end instead of wrapping. */
// FUN_0024A260
#pragma tailcall off
void bpListUpdate(BpListWork* state)
{
    BpListWork* state_p = state;
    s32 count;
    s32 selection;
    s32 nextSelection;
    s32 scroll;
    s32 pageSize;

    K_ASSERT(~state->flags & 1, 0x15);

    if ((state->flags & 2) &&
        ((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DIRECTIONS) || (gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_DIRECTIONS)))
    {
        return;
    }

    state_p->flags &= ~2;
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN))
    {
        count = state->total;
        if (count <= 1)
        {
            return;
        }
            selection = state->selected;
            if (selection < count - 1)
            {
                selection++;
                state->selected = selection;
                pageSize = state->shown;
                scroll = state_p->scroll;
                if (selection >= scroll + pageSize - 1 &&
                    scroll < state->total - pageSize)
                {
                    state->scroll = scroll + 1;
                }
                bpListPlaySound(state, 0);
            }
            else
            {
                state_p->selected = 0;
                state_p->scroll = 0;
                bpListPlaySound(state_p, 4);
            }
            if (state->selected == state->total - 1)
            {
                state->flags |= 2;
            }
            state_p->flags = state_p->flags | (1);
    }
    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP))
    {
        count = state->total;
        if (!(count <= 1))
        {
            selection = state->selected;
            if (selection > 0)
            {
                nextSelection = selection - 1;
                state->selected = nextSelection;
                scroll = state->scroll;
                if (nextSelection <= scroll && scroll > 0)
                {
                    state->scroll = scroll - 1;
                }
                bpListPlaySound(state, 1);
            }
            else
            {
                state_p->selected = count - 1;
                state->scroll = state->total - state_p->shown;
                bpListPlaySound(state_p, 5);
            }
            if (state->selected == 0)
            {
                state_p->flags |= 2;
            }
            state_p->flags |= 1;
        }
    }
    else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2)
    {
        count = state->total;
        if (!(count <= 1))
        {
            selection = count - 1;
            if (state_p->selected != selection)
            {
                pageSize = state_p->shown;
                scroll = state_p->selected + pageSize;
                if (scroll < selection &&
                    state->scroll + pageSize <= count - pageSize)
                {
                    state->selected = scroll;
                    state_p->scroll += state_p->shown;
                }
                else
                {
                    state_p->selected = selection;
                    state_p->scroll = state->total - state_p->shown;
                }
                bpListPlaySound(state_p, 3);
                if (state->selected == state_p->total - 1)
                {
                    state->flags = state->flags | (2);
                }
                state_p->flags = state_p->flags | (1);
            }
        }
    }
    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) && !(state->total <= 1))
    {
        selection = state->selected;
        if (selection != 0)
        {
            pageSize = state_p->shown;
            if (selection >= pageSize && state_p->scroll >= pageSize)
            {
                state_p->selected = selection - pageSize;
                state_p->scroll = state_p->scroll - (state_p->shown);
            }
            else
            {
                state_p->selected = 0;
                state_p->scroll = 0;
            }
            bpListPlaySound(state_p, 7);
            if (state->selected == 0)
            {
                state->flags |= 2;
            }
            state_p->flags |= 1;
        }
    }
}

/* Play the cursor sound of a list.
 * Plays sounds[mode] through sdkSndStartStream (bank 0/1) when BPLIST_FLAG_SOUND is set. */
// FUN_0024A630
void bpListPlaySound(BpListWork* state, s32 mode)
{
    BpListSound* sound;

    sound = &state->sounds[mode];
    if (~state->flags & BPLIST_FLAG_SOUND)
    {
        return;
    }

    switch (sound->bank)
    {
    case 0:
        sdkSndStartStream(HSND_BANK_COMMON_SE, sound->cue, sound->variant, sound->pan);
        return;
    case 1:
        sdkSndStartStream(HSND_BANK_BATTLE_SE, sound->cue, sound->variant, sound->pan);
        break;
    }
}








#pragma tailcall reset
