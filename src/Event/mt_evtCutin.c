/*
 * mt_evtCutin.c: part of the mt_misc.c translation unit, included by it (docs/tu_split.md).
 * One compile unit with one pooled-literal set: retail's pool holds one `__FILE__` string per part,
 * and this part starts at or before the first user of its own. Cut at 0x3971a0, the first function
 * of the part; moving the cut moves text between two files. The unit's preamble declares the types
 * and the prototypes of the functions this part defines, so the part carries no includes.
 */

extern void mtMiscEndKoma(s32 slot);

/* Script command 182: plays a koma cut-in in a slot and waits until it is finished. */
// FUN_003971A0
u32 evtCutinPlayKomaCommand(void)
{
    u32 ok;
    s32 state;
    s32 slotIdx;
    s32 x;
    s32 y;
    s32 packA;
    s32 packB;
    s32 packC;
    s32 packD;
    s32 mode;
    KwlnTask* manager;
    EvtCutinSlot* slots;

    slotIdx = scrGetIntPara(0);
    x = scrGetIntPara(1);
    y = scrGetIntPara(2);
    packA = scrGetIntPara(3);
    packB = scrGetIntPara(4);
    packC = scrGetIntPara(5);
    packD = scrGetIntPara(6);
    mode = scrGetCmdTimer();

    if (mode == 0)
    {
        if (mtMiscStartKoma(slotIdx, x, y, packA, packB, packC, packD) == 0)
        {
            K_Assert("mt_evtCutin.c", 0x11a);
        }
    }
    else
    {
        mode = scrGetCmdTimer();
        if (mode == 1)
        {
            manager = kwlnTaskGetTaskByName("koma_Manager");
            if (manager == NULL)
            {
                ok = 0;
            }
            else if (slotIdx >= 3)
            {
                ok = 0;
            }
            else
            {
                slots = (EvtCutinSlot*)kwlnTaskGetWorkData(manager);
                if (slots[slotIdx].resource == 0)
                {
                    ok = 0;
                }
                else
                {
                    ok = 1;
                    slots[slotIdx].startRequested = 1;
                }
            }
            if (!ok)
            {
                K_Assert("mt_evtCutin.c", 0x120);
            }
        }
        else
        {
            manager = kwlnTaskGetTaskByName("koma_Manager");
            if (manager == NULL)
            {
                state = 0;
            }
            else if (slotIdx >= 3)
            {
                state = 0;
            }
            else
            {
                slots = (EvtCutinSlot*)kwlnTaskGetWorkData(manager);
                state = slots[slotIdx].state;
            }
            if (state == 3)
            {
                return 1;
            }
        }
    }
    return 0;
}

// FUN_003973E0
u32 evtCutinEndKomaCommand(void)
{
    s32 slotIdx;

    slotIdx = scrGetIntPara(0);
    if (scrGetCmdTimer() == 0)
    {
        mtMiscEndKoma(slotIdx);
    }
    else
    {
        return 1;
    }
    return 0;
}

/* Deletes the scene's placed-NPC resources before the event viewer loads new ones: for each of the three resource ids
 * ((i + 900) & 0x3ff) | 0xc00 it prints "haiti npc id=%x" and, when the scene holds a resource with that id, destroys it and prints
 * "haiti npc delete" (called by the event viewer's NPC-load state and by the editor). "haiti" is the retail strings' spelling of a
 * placement (haichi), and the name keeps it. */
// FUN_00397450
void evtCutinDeleteHaitiNpcs(void)
{
    u16 resId;
    s32 i;

    if (MT_Scene_GetScene() == 0)
    {
        return;
    }
    for (i = 0; i < 3; i++)
    {
        resId = (u16)((i + 900U & 0x3ff) | 0xc00);
        printf("haiti npc id=%x\n", resId);
        if (MT_Scene_GetRes(resId) != 0)
        {
            MT_Scene_DestroyRes(resId);
            printf("haiti npc delete\n");
        }
    }
}

// FUN_00397500
u32 evtCutinGetSequenceIndex(EvtEventWork* work)
{
    return work->slots.load.sequenceIndex;
}

// FUN_00397510
void evtCutinSetSequenceIndex(EvtEventWork* work, s32 index)
{
    work->slots.load.sequenceIndex = index;
}

// FUN_00397520
u32 evtCutinGetSequenceCount(EvtEventWork* work, s32* outCount)
{
    EvtSceneSource* data;
    EvtCutinSequenceTable* table;

    data = work->customData;
    if (work == NULL)
    {
        return 0;
    }
    if (data == NULL)
    {
        return 0;
    }
    table = data->cutinTable;
    if (table == NULL)
    {
        return 0;
    }
    *outCount = table->count;
    return 1;
}

/* Reads halfword `subIndex` (0..4) of the current cut-in sequence entry. */
// FUN_00397580
u32 evtCutinGetSequenceValue(EvtEventWork* work, s32 subIndex, u16* outValue)
{
    EvtSceneSource* data;
    EvtCutinSequenceTable* table;
    s32 index;
    s32 length;
    u32 valid;

    data = work->customData;
    if (data == NULL)
    {
        valid = 0;
    }
    else
    {
        table = data->cutinTable;
        if (table == NULL)
        {
            valid = 0;
        }
        else
        {
            index = work->slots.load.sequenceIndex;
            length = table->count;
            if (length <= index)
            {
                valid = 0;
            }
            else
            {
                valid = 1;
            }
        }
    }
    if (!valid)
    {
        return 0;
    }
    index = work->slots.load.sequenceIndex;
    table = data->cutinTable;
    *outValue = table->entries[index].messageOffset[subIndex];
    return 1;
}

#pragma push
#pragma opt_propagation off
/* Reads byte `subIndex` (0..9) of the current cut-in sequence entry. */
// FUN_00397630
u32 evtCutinGetSequenceByte(EvtEventWork* work, s32 subIndex, u32* outValue)
{
    EvtSceneSource* data;
    EvtCutinSequenceTable* table;
    s32 index;
    s32 length;
    EvtCutinSequenceEntry* entries;
    u32 valid;

    data = work->customData;
    if (data == NULL)
    {
        valid = 0;
    }
    else
    {
        table = data->cutinTable;
        if (table == NULL)
        {
            valid = 0;
        }
        else
        {
            index = work->slots.load.sequenceIndex;
            length = table->count;
            if (length <= index)
            {
                valid = 0;
            }
            else
            {
                valid = 1;
            }
        }
    }
    if (!valid)
    {
        return 0;
    }
    if (subIndex >= 10)
    {
        return 0;
    }
    index = work->slots.load.sequenceIndex;
    table = data->cutinTable;
    entries = table->entries;
    *outValue = entries[index].iconId[subIndex];
    return 1;
}
#pragma pop

/* Reads the byte pair `subIndex` (0..9) of the current cut-in sequence entry. */
// FUN_003976F0
u32 evtCutinGetSequencePair(EvtEventWork* work, s32 subIndex, u32* outFirst, u32* outSecond)
{
    EvtSceneSource* data;
    EvtCutinSequenceTable* table;
    EvtCutinSequenceEntry* entries;
    s32 index;
    s32 length;
    u32 valid;

    data = work->customData;
    if (data == NULL)
    {
        valid = 0;
    }
    else
    {
        table = data->cutinTable;
        if (table == NULL)
        {
            valid = 0;
        }
        else
        {
            index = work->slots.load.sequenceIndex;
            length = table->count;
            if (length <= index)
            {
                valid = 0;
            }
            else
            {
                valid = 1;
            }
        }
    }
    if (!valid)
    {
        return 0;
    }
    if (subIndex >= 10)
    {
        return 0;
    }
    index = work->slots.load.sequenceIndex;
    table = data->cutinTable;
    entries = table->entries;
    *outFirst = entries[index].pairs20[subIndex].animSlot;
    *outSecond = entries[index].pairs20[subIndex].animationId;
    return 1;
}

/* Reads the three ids of the current cut-in sequence entry. */
// FUN_003977C0
s32 evtCutinGetSequenceIds(EvtEventWork* work, u32* outIdA, u32* outIdB, u32* outIdC)
{
    EvtSceneSource* data;
    EvtCutinSequenceTable* table;
    EvtCutinSequenceEntry* entries;
    s32 index;
    s32 length;
    u32 valid;

    data = work->customData;
    if (data == NULL)
    {
        valid = 0;
    }
    else
    {
        table = data->cutinTable;
        if (table == NULL)
        {
            valid = 0;
        }
        else
        {
            index = work->slots.load.sequenceIndex;
            length = table->count;
            if (length <= index)
            {
                valid = 0;
            }
            else
            {
                valid = 1;
            }
        }
    }
    if (!valid)
    {
        return 0;
    }
    index = work->slots.load.sequenceIndex;
    table = data->cutinTable;
    entries = table->entries;
    *outIdA = entries[index].npcModelIdA;
    *outIdB = entries[index].idB;
    *outIdC = entries[index].idC;
    return 1;
}

/* Reads the four halfwords `subIndex` (0..9) of the current cut-in sequence entry. */
// FUN_00397870
u32 evtCutinGetSequenceQuad(EvtEventWork* work, s32 subIndex, s32* outA, s32* outB, s32* outC, s32* outD)
{
    EvtSceneSource* data;
    EvtCutinSequenceTable* table;
    EvtCutinSequenceEntry* entries;
    s32 index;
    s32 length;
    u32 valid;

    data = work->customData;
    if (data == NULL)
    {
        valid = 0;
    }
    else
    {
        table = data->cutinTable;
        if (table == NULL)
        {
            valid = 0;
        }
        else
        {
            index = work->slots.load.sequenceIndex;
            length = table->count;
            if (length <= index)
            {
                valid = 0;
            }
            else
            {
                valid = 1;
            }
        }
    }
    if (!valid)
    {
        return 0;
    }
    if (subIndex >= 10)
    {
        return 0;
    }
    index = work->slots.load.sequenceIndex;
    table = data->cutinTable;
    entries = table->entries;
    *outA = entries[index].komaPackSelectors[subIndex].a;
    *outB = entries[index].komaPackSelectors[subIndex].b;
    *outC = entries[index].komaPackSelectors[subIndex].c;
    *outD = entries[index].komaPackSelectors[subIndex].d;
    return 1;
}
