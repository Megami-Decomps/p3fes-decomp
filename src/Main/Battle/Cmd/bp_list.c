#include "Kernel/Kwln/kwlnTask.h"
#include "h_pad.h"
#include "Main/Battle/Cmd/bas_main.h"
#include "Kosaka/k_assert.h"

#include "Utils.h"
#include "h_snd.h"
#include "Main/Battle/Cmd/bp_list.h"

void func_0024a630(BpListWork* state, s32 mode);


 // bp_root.c

/* Per-flip d-pad navigation of a scrolling list (selected / scroll / total).
 * BpListWork update: reads d-pad up/down (0x1000/0x4000 masks, with hold repeat) and moves selected/scroll within
 * total, plays the list sound (func_0024a630). */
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
        ((gPads[HPAD_PORT_1].btn[0].pressed & 0xf000) || (gPads[HPAD_PORT_1].btn[1].justPressed & 0xf000)))
    {
        return;
    }

    state_p->flags &= ~2;
    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x4000) || (gPads[HPAD_PORT_1].btn[1].justReleased & 0x4000))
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
                func_0024a630(state, 0);
            }
            else
            {
                state_p->selected = 0;
                state_p->scroll = 0;
                func_0024a630(state_p, 4);
            }
            if (state->selected == state->total - 1)
            {
                state->flags |= 2;
            }
            state_p->flags = state_p->flags | (1);
    }
    else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x1000) || (gPads[HPAD_PORT_1].btn[1].justReleased & 0x1000))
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
                func_0024a630(state, 1);
            }
            else
            {
                state_p->selected = count - 1;
                state->scroll = state->total - state_p->shown;
                func_0024a630(state_p, 5);
            }
            if (state->selected == 0)
            {
                state_p->flags |= 2;
            }
            state_p->flags |= 1;
        }
    }
    else if (gPads[HPAD_PORT_1].btn[0].justReleased & 2)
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
                func_0024a630(state_p, 3);
                if (state->selected == state_p->total - 1)
                {
                    state->flags = state->flags | (2);
                }
                state_p->flags = state_p->flags | (1);
            }
        }
    }
    else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 1) && !(state->total <= 1))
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
            func_0024a630(state_p, 7);
            if (state->selected == 0)
            {
                state->flags |= 2;
            }
            state_p->flags |= 1;
        }
    }
}

/* Play the cursor sound of a list.
 * Plays sounds[mode] through sdkSndStartStream (bank 0/1) when flags & 4. */
// FUN_0024A630
void func_0024a630(BpListWork* state, s32 mode)
{
    BpListSound* sound;

    sound = &state->sounds[mode];
    if (~state->flags & 4)
    {
        return;
    }

    switch (sound->bank)
    {
    case 0:
        sdkSndStartStream(0, sound->cue, sound->variant, sound->pan);
        return;
    case 1:
        sdkSndStartStream(1, sound->cue, sound->variant, sound->pan);
        break;
    }
}








// FUN_0024a6c0
void basInit(BasWork* work)
{
    work->flags = 0;
    gBasMainWork = work;
}
// FUN_0024a6d0
void basShutdown(void)
{
    gBasMainWork = NULL;
}
#pragma tailcall reset
