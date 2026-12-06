/*
 * mt_evtCutin.c: part of the mt_misc.c translation unit, included by it (docs/tu_split.md).
 * One compile unit with one pooled-literal set: retail's pool holds one `__FILE__` string per part,
 * and this part starts at or before the first user of its own. Cut at 0x3971a0, the first function
 * of the part; moving the cut moves text between two files. The unit's preamble declares the types
 * and the prototypes of the functions this part defines, so the part carries no includes.
 */

extern void func_00396f50(s32);
extern s32 FUN_003b5cf0(void);

// FUN_003971A0
u32 FUN_003971a0(void)
{
    u32 ok;
    s32 state;
    s32 slotIdx;
    s32 arg1;
    s32 arg2;
    s32 arg3;
    s32 arg4;
    s32 arg5;
    s32 arg6;
    s32 mode;
    KwlnTask* manager;
    EvtCutinSlot* slots;

    slotIdx = scrGetIntPara(0);
    arg1 = scrGetIntPara(1);
    arg2 = scrGetIntPara(2);
    arg3 = scrGetIntPara(3);
    arg4 = scrGetIntPara(4);
    arg5 = scrGetIntPara(5);
    arg6 = scrGetIntPara(6);
    mode = scrGetCmdTimer();

    if (mode == 0)
    {
        if (FUN_00396c70(slotIdx, arg1, arg2, arg3, arg4, arg5, arg6) == 0)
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
                    slots[slotIdx].active = 1;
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
u32 FUN_003973e0(void)
{
    s32 slotIdx;

    slotIdx = scrGetIntPara(0);
    if (scrGetCmdTimer() == 0)
    {
        func_00396f50(slotIdx);
    }
    else
    {
        return 1;
    }
    return 0;
}

// FUN_00397450
void FUN_00397450(void)
{
    u16 resId;
    s32 i;

    if (FUN_003b5cf0() == 0)
    {
        return;
    }
    for (i = 0; i < 3; i++)
    {
        resId = (u16)((i + 900U & 0x3ff) | 0xc00);
        printf("haiti npc id=%x\n", resId);
        if (MT_Scene_GetRes(resId) != 0)
        {
            FUN_003b7090(resId);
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
u32 FUN_00397520(EvtEventWork* work, s32* outCount)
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

// FUN_00397580
u32 FUN_00397580(EvtEventWork* work, s32 subIndex, u16* outValue)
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
    *outValue = table->entries[index].values00[subIndex];
    return 1;
}

#pragma push
#pragma opt_propagation off
// FUN_00397630
u32 FUN_00397630(EvtEventWork* work, s32 subIndex, u32* outValue)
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
    *outValue = entries[index].byteArr16[subIndex];
    return 1;
}
#pragma pop

// FUN_003976F0
u32 FUN_003976f0(EvtEventWork* work, s32 subIndex, u32* outFirst, u32* outSecond)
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
    *outFirst = entries[index].pairs20[subIndex].first;
    *outSecond = entries[index].pairs20[subIndex].second;
    return 1;
}

// FUN_003977C0
s32 FUN_003977c0(EvtEventWork* work, u32* outA, u32* outB, u32* outC)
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
    *outA = entries[index].idA;
    *outB = entries[index].idB;
    *outC = entries[index].idC;
    return 1;
}

// FUN_00397870
u32 FUN_00397870(EvtEventWork* work, s32 subIndex, s32* outA, s32* outB, s32* outC, s32* outD)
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
    *outA = entries[index].quads34[subIndex].a;
    *outB = entries[index].quads34[subIndex].b;
    *outC = entries[index].quads34[subIndex].c;
    *outD = entries[index].quads34[subIndex].d;
    return 1;
}
