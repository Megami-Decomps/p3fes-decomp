#include "Kernel/Kwln/kwlnTask.h"
#include "h_pad.h"
#include "Main/Battle/Cmd/bas_main.h"
#include "Kosaka/k_assert.h"

#include "Utils.h"
#include "h_snd.h"
#include "Main/Battle/Cmd/bp_list.h"

void bpListPlaySound(BpListWork* state, s32 mode);


 // bp_root.c

#pragma tailcall off
/* Enter with flag 1 clear. Up/Down step or wrap; L2/R2 page without wrapping. Moves update selection and scroll,
 * set flag 1 and request the configured sound. Reaching an end without wrapping sets flag 2, blocking all
 * navigation until directional input is released. */
// FUN_0024A260
void bpListUpdate(BpListWork* state)
{
    BpListWork* state_p = state;
    s32 count;
    s32 selection;
    s32 nextSelection;
    s32 scroll;
    s32 pageSize;

    K_ASSERT(~state->flags & 1, 0x15);

    if ((state->flags & BPLIST_FLAG_WAIT_DIRECTION_RELEASE) &&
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
                bpListPlaySound(state_p, BPLIST_SOUND_WRAP_TO_FIRST);
            }
            if (state->selected == state->total - 1)
            {
                state->flags |= BPLIST_FLAG_WAIT_DIRECTION_RELEASE;
            }
            state_p->flags = state_p->flags | (BPLIST_FLAG_SELECTION_CHANGED);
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
                bpListPlaySound(state_p, BPLIST_SOUND_WRAP_TO_LAST);
            }
            if (state->selected == 0)
            {
                state_p->flags |= BPLIST_FLAG_WAIT_DIRECTION_RELEASE;
            }
            state_p->flags |= BPLIST_FLAG_SELECTION_CHANGED;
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
                bpListPlaySound(state_p, BPLIST_SOUND_PAGE_DOWN);
                if (state->selected == state_p->total - 1)
                {
                    state->flags = state->flags | (BPLIST_FLAG_WAIT_DIRECTION_RELEASE);
                }
                state_p->flags = state_p->flags | (BPLIST_FLAG_SELECTION_CHANGED);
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
            bpListPlaySound(state_p, BPLIST_SOUND_PAGE_UP);
            if (state->selected == 0)
            {
                state->flags |= BPLIST_FLAG_WAIT_DIRECTION_RELEASE;
            }
            state_p->flags |= BPLIST_FLAG_SELECTION_CHANGED;
        }
    }
}

/* Play the cursor sound of a list.
 * Plays sounds[mode] through H_Snd_PlaySeCue (bank 0/1) when BPLIST_FLAG_SOUND is set. */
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
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, sound->cueSlot, sound->setNumber, sound->sequenceNumber);
        return;
    case 1:
        H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, sound->cueSlot, sound->setNumber, sound->sequenceNumber);
        break;
    }
}








#pragma tailcall reset
