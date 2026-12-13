#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/h_malloc.h"
#include "Kosaka/k_assert.h"
#include "Main/g_data.h"
#include "h_pad.h"
#include "temporary.h"
#include "rwEngineCalls.h"

#define KWLNTASK_MAXINLIST 10000

// Scheduler gates owned by the task-control helpers at 00195750-00195790.
static u32 sTaskPriorityGateB; // 007ce090
static u32 sTaskPriorityGateA; // 007ce08c

static KwlnTask* sTaskUpdating; // 007ce088. Current task updating

// for 'KWLNTASK_STATE_RUNNING' state
static s32 sNumTaskRunning;          // 007ce084
static KwlnTask* sRunningTaskTail;   // 007ce080
static KwlnTask* sRunningTaskHead;   // 007ce07c

// for 'KWLNTASK_STATE_DESTROY' state
static s32 sNumTaskDestroy;          // 007ce078
static KwlnTask* sDestroyTaskTail;   // 007ce074
static KwlnTask* sDestroyTaskHead;   // 007ce070

// for 'KWLNTASK_STATE_STAGED' state
static s32 sNumTaskStaged;           // 007ce06c
static KwlnTask* sStagedTaskTail;    // 007ce068
static KwlnTask* sStagedTaskHead;    // 007ce064

static char sPrintIndent[64]; // 00847e50

void kwlnTaskDestroy(KwlnTask* task);
void kwlnTaskDetachAllChildren(KwlnTask* parentTask);
void kwlnTaskDestroySiblingChainAndDescendants(KwlnTask* task);

/* The task must be linked in the list for its state. Unlink it, repair endpoints and the successor's prevCopy,
 * decrement the count and clear next and prev. Leave state and hierarchy unchanged. An invalid state calls K_AbortStub
 * and returns without unlinking. */
// FUN_001939d0
void kwlnTaskRemoveFromList(KwlnTask* task)
{
    KwlnTask* next;
    KwlnTask* prev;
    u32 taskState;
    
    taskState = KWLNTASK_GET_STATE(task);
    if (taskState == KWLNTASK_STATE_NULL ||
       (taskState != KWLNTASK_STATE_DESTROY) &&
       (taskState != KWLNTASK_STATE_RUNNING) &&
       (taskState != KWLNTASK_STATE_STAGED))
    {
        K_ABORT_STUB("Process stat Invalid!!", 70);
        return;
    }

    if (task->prev != NULL)
    {
        task->prev->next = task->next;
    }
    else 
    {
        switch (taskState)
        {
            case KWLNTASK_STATE_STAGED:  sStagedTaskHead  = task->next; break;
            case KWLNTASK_STATE_RUNNING: sRunningTaskHead = task->next; break;
            case KWLNTASK_STATE_DESTROY: sDestroyTaskHead = task->next; break;
        }
    }

    if (task->next != NULL)
    {
        prev = task->prev;
        task->next->prevCopy = prev;
        
        next = task->next;
        next->prev = prev;
    }
    else
    {
        taskState = KWLNTASK_GET_STATE(task);
        switch (taskState)
        {
            case KWLNTASK_STATE_STAGED:  sStagedTaskTail  = task->prev; break;
            case KWLNTASK_STATE_RUNNING: sRunningTaskTail = task->prev; break;
            case KWLNTASK_STATE_DESTROY: sDestroyTaskTail = task->prev; break;
        }
    }

    task->next = NULL;
    task->prev = NULL;
    
    taskState = KWLNTASK_GET_STATE(task);
    switch (taskState)
    {
        case KWLNTASK_STATE_STAGED:  sNumTaskStaged--;  break;
        case KWLNTASK_STATE_RUNNING: sNumTaskRunning--; break;
        case KWLNTASK_STATE_DESTROY: sNumTaskDestroy--; break;
    }
}

// FUN_00193ba0. Add a task to the priority-sorted list for its current state
void kwlnTaskAddToList(KwlnTask* task)
{
    KwlnTask* list;
    u32 taskState = KWLNTASK_GET_STATE(task);

    switch (taskState)
    {
        case KWLNTASK_STATE_STAGED:  list = sStagedTaskHead;  break;
        case KWLNTASK_STATE_RUNNING: list = sRunningTaskHead; break;
        case KWLNTASK_STATE_DESTROY: list = sDestroyTaskHead; break;

        case KWLNTASK_STATE_NULL: // fallthrough
        default: K_ABORT_STUB("Process stat Invalid!!", 143); return;
    }

    if (list == NULL)
    {
        switch (taskState)
        {
            case KWLNTASK_STATE_STAGED:
                sStagedTaskHead = task;
                sStagedTaskTail = task;
                break;

            case KWLNTASK_STATE_RUNNING:
                sRunningTaskHead = task;
                sRunningTaskTail = task;
                break;

            case KWLNTASK_STATE_DESTROY:
                sDestroyTaskHead = task;
                sDestroyTaskTail = task;
                break;
        }

        task->prevCopy = NULL;
        task->prev = NULL;
        task->next = NULL;
    }
    else
    {
        while (list != NULL)
        {
            if (list->priority > task->priority)
            {
                if (list->prev != NULL)
                {
                    list->prev->next = task;
                    task->prev = task->prevCopy = list->prev;
                    task->next = list;
                    list->prevCopy = task;
                    list->prev = task;
                }
                else
                {
                    switch (taskState)
                    {
                        case KWLNTASK_STATE_STAGED:  sStagedTaskHead = task;  break;
                        case KWLNTASK_STATE_RUNNING: sRunningTaskHead = task; break;
                        case KWLNTASK_STATE_DESTROY: sDestroyTaskHead = task; break;
                    }

                    task->prev = NULL;
                    task->next = list;
                    list->prevCopy = task;
                    list->prev = task;
                }

                break;
            }

            list = list->next;
        }

        if (list == NULL)
        {
            taskState = KWLNTASK_GET_STATE(task); // again
            switch (taskState)
            {
                case KWLNTASK_STATE_STAGED: 
                    sStagedTaskTail->next = task;
                    task->prev = task->prevCopy = sStagedTaskTail;
                    sStagedTaskTail = task;
                    break;

                case KWLNTASK_STATE_RUNNING: 
                    sRunningTaskTail->next = task;
                    task->prev = task->prevCopy = sRunningTaskTail;
                    sRunningTaskTail = task;
                    break;

                case KWLNTASK_STATE_DESTROY: 
                    sDestroyTaskTail->next = task;
                    task->prev = task->prevCopy = sDestroyTaskTail;
                    sDestroyTaskTail = task;
                    break;
            }

            task->next = NULL;
        }
    }

    taskState = KWLNTASK_GET_STATE(task); // again
    switch (taskState)
    {
        case KWLNTASK_STATE_STAGED:
            sNumTaskStaged++;
            K_ASSERT(sNumTaskStaged <= KWLNTASK_MAXINLIST, 226);
            break;

        case KWLNTASK_STATE_RUNNING:
            sNumTaskRunning++;
            K_ASSERT(sNumTaskRunning <= KWLNTASK_MAXINLIST, 230);
            break;

        case KWLNTASK_STATE_DESTROY:
            sNumTaskDestroy++;
            K_ASSERT(sNumTaskDestroy <= KWLNTASK_MAXINLIST, 234);
            break;
    }
}

#pragma push
/* Removing this loses FUN_00193ec0 (MATCH nd0 -> MISMATCH nd248) - measured W161. */
#pragma opt_loop_invariants on
/* Runs one task: skips it while the hold flags (kwln flags 0xC0000000) or an active priority gate cover its priority
 * range or while it is suspended, presents the real or a neutral pad state to it, calls its update function and
 * destroys it when it returns KWLNTASK_STOP; counts its timer. */
// FUN_00193ec0
u8 kwlnTaskUpdate(KwlnTask* task)
{
    s32 i;
    KwlnTaskUpdateFunc updateFunc;
    void* updateResult;

    if ((kwlnGetFlags() & (KWLN_FLAG_HOLD_DRAW_TASKS | KWLN_FLAG_ERR)) != 0 &&
        task->priority >= KWLN_PRIO_DRAW_FIRST &&
        task->priority < KWLN_PRIO_DRAW_END)
    {
        return true;
    }

    if (sTaskPriorityGateA != 0 &&
        task->priority >= KWLN_PRIO_GATE_A_BEGIN &&
        task->priority < KWLN_PRIO_GATE_A_END)
    {
        return true;
    }

    if (sTaskPriorityGateB != 0 &&
        task->priority >= KWLN_PRIO_GATE_B_BEGIN &&
        task->priority < KWLN_PRIO_GATE_B_END)
    {
        return true;
    }

    if ((task->stateAndFlags & KWLNTASK_FLAG_SUSPENDED) != 0)
    {
        return true;
    }

        sTaskUpdating = task;

        if (task->stateAndFlags & KWLNTASK_FLAG_DISABLE_PAD)
        {
            memset(gPads, 0, HPAD_PORT_MAX * sizeof(HPad));

            for (i = 0; i < HPAD_PORT_MAX; i++)
            {
                gPads[i].virtualPreviousPressed = gPads[i].virtualBtn.justPressed = gPads[i].virtualBtn.pressed = 0x80;
                *((u8*)&gPads[i].rstickY) = *((u8*)&gPads[i].rstickX) =
                    *((u8*)&gPads[i].lstickY) = *((u8*)&gPads[i].lstickX) = 0x80;
            }
        }
        else
        {
            memcpy(gPads, gWorkPads, HPAD_PORT_MAX * sizeof(HPad));
        }

        updateFunc = task->update;
        if (updateFunc != NULL && updateFunc != (KwlnTaskUpdateFunc)0xFFFFFFFF)
        {
            updateResult = updateFunc(task);
            if (updateResult != KWLNTASK_CONTINUE)
            {
                task->update = updateResult;
            }

            if (updateResult == KWLNTASK_STOP &&
                KWLNTASK_GET_STATE(task) == KWLNTASK_STATE_RUNNING)
            {
                kwlnTaskDestroy(task);
                kwlnTaskDestroySiblingChainAndDescendants(task->child);
                sTaskUpdating = NULL;

                return false;
            }

            if (task->stateAndFlags == KWLNTASK_STATE_DESTROY)
            {
                sTaskUpdating = NULL;

                return false;
            }
        }

        task->timer++;
        sTaskUpdating = NULL;

    return true;
}
#pragma pop

void kwlnTaskUpdateAll();
#pragma push
/* measured: kwlnTaskUpdateAll loop invariants on hoists the destroy-state constant 3 out of the walk (edit instructions 20 -> 13 with the plain loop test);
 * retail materialises the walk's pointer test (`sltu; xori; bnez`), which `!!prev` reproduces (edit instructions 13 -> 0). */
#pragma opt_loop_invariants on
/* Runs every task of the running list in order; after a task destroyed itself the walk resumes from its recorded
 * predecessor. */
// FUN_00194100
void kwlnTaskUpdateAll()
{
    KwlnTask* task;
    KwlnTask* prev;

    task = sRunningTaskHead;
    if (task != NULL) {
        while (task != NULL) {
            prev = task->prev;
            if (kwlnTaskUpdate(task)) {
                task = task->next;
            } else if (prev != NULL) {
                while (!!prev && KWLNTASK_GET_STATE(prev) == KWLNTASK_STATE_DESTROY) {
                    if (prev->prev != NULL) {
                        prev = prev->prev;
                    } else {
                        prev = prev->prevCopy;
                        break;
                    }
                }
                if (prev != NULL) {
                    task = prev->next;
                } else {
                    task = sRunningTaskHead;
                }
            } else {
                task = sRunningTaskHead;
            }
        }
    }
}
#pragma pop

/* Child walk shared by kwlnTaskDestroySiblingChainAndDescendants and kwlnTaskDestroyWithHierarchy. */
static inline void kwlnTaskDestroyChildren(KwlnTask* parent)
{
    KwlnTask* task = parent->child;

    if (task != NULL)
    {
        while (task != NULL)
        {
            kwlnTaskDestroySiblingChainAndDescendants(task->child);
            kwlnTaskDestroy(task);

            task = task->sibling;
        }
    }
}

// FUN_001941f0. Destroy a sibling chain and the descendants of each node: starts at a child and follows the +0x54 sibling link after each destroy
// (not guaranteed to destroy every node at once: a zero-delay detach can clear the link before it is reloaded)
void kwlnTaskDestroySiblingChainAndDescendants(KwlnTask* task)
{
    KwlnTask* currTask;
    
    if (task != NULL)
    {
        currTask = task;
        while (currTask != NULL)
        {
            kwlnTaskDestroyChildren(currTask);

            kwlnTaskDestroy(currTask);
            currTask = currTask->sibling;
        }
    }
}

// Move the task into the destroy list, or free it immediately if destroyDelay is zero.
// FUN_00194280
inline void kwlnTaskDestroy(KwlnTask* task)
{
    u32 state;

    state = KWLNTASK_GET_STATE(task);

    switch (state)
    {
        case KWLNTASK_STATE_STAGED: // fallthrough
        case KWLNTASK_STATE_RUNNING:
            break;

        case KWLNTASK_STATE_DESTROY:
            return;

        case KWLNTASK_STATE_NULL:
        default:
            printf("Process stat Invalid!!\n");
            K_ASSERT(false, 574);
            return;
    }

    kwlnTaskRemoveFromList(task);
    KWLNTASK_SET_STATE(task, KWLNTASK_STATE_DESTROY);
    kwlnTaskAddToList(task);

    if (task->destroyDelay == 0)
    {
        kwlnTaskRemoveFromList(task);
        if (task->destroy != NULL)
        {
            task->destroy(task);
        }

        KWLNTASK_RESET_STATE(task);

        kwlnTaskDetachParent(task);
        kwlnTaskDetachAllChildren(task);
        H_Free(task);
    }
}
/* Removing this loses kwlnTaskSetFlagsRecursive (MATCH nd0 -> MISMATCH nd110) - measured W161. */
#pragma optimization_level 1
/* Set the requested bits when enabled, or clear them otherwise, on the task and all descendants. Only bits 4
 * through 27 are affected; the task state is preserved. */
// FUN_001943B0
void kwlnTaskSetFlagsRecursive(u32 enabled, KwlnTask* task, u32 flags)
{
    KwlnTask* child;
    KwlnTask* grandchild;
    u32 maskedFlags;
    u32 clearFlags;

    if (enabled != 0)
    {
        task->stateAndFlags |= flags & KWLNTASK_SETTABLE_FLAGS_MASK;
    }
    else
    {
        task->stateAndFlags &= ~(flags & KWLNTASK_SETTABLE_FLAGS_MASK);
    }

    child = task->child;
    maskedFlags = flags & KWLNTASK_SETTABLE_FLAGS_MASK;
    clearFlags = ~maskedFlags;
    while (child != NULL)
    {
        if (enabled != 0)
        {
            child->stateAndFlags |= maskedFlags;
        }
        else
        {
            child->stateAndFlags &= clearFlags;
        }

        grandchild = child->child;
        while (grandchild != NULL)
        {
            kwlnTaskSetFlagsRecursive(enabled, grandchild, flags);
            grandchild = grandchild->sibling;
        }

        child = child->sibling;
    }
}
#pragma optimization_level 2

#pragma push
/* Removing this loses FUN_001944c0 (MATCH nd0 -> MISMATCH nd286) - measured W161. */
#pragma opt_loop_invariants on
// FUN_001944C0. Set task flags for one task, its hierarchy, or the task lists.
void kwlnTaskSetFlags(u32 enabled, KwlnTask* task, u32 flags, u32 scope)
{
    s32 listIndex;
    KwlnTask* currentTask;
    u32 maskedFlags;
    u32 clearFlags;
    currentTask = NULL;
    switch (scope)
    {
        case KWLNTASK_SCOPE_SELF:
            if (task == NULL)
            {
                K_ASSERT(false, 669);
            }

            if (enabled != 0)
            {
                task->stateAndFlags |= flags & KWLNTASK_SETTABLE_FLAGS_MASK;
                return;
            }

            task->stateAndFlags &= ~(flags & KWLNTASK_SETTABLE_FLAGS_MASK);
            return;

        case KWLNTASK_SCOPE_ALL_OTHERS:
            if (task == NULL)
            {
                K_ASSERT(false, 677);
            }
            /* fallthrough */

        case KWLNTASK_SCOPE_ALL:
            listIndex = 0;
            maskedFlags = flags & KWLNTASK_SETTABLE_FLAGS_MASK;
            clearFlags = ~maskedFlags;
            for (; listIndex < 3; listIndex++)
            {
                switch (listIndex)
                {
                    case 0:
                        currentTask = sStagedTaskHead;
                        break;

                    case 1:
                        currentTask = sRunningTaskHead;
                        break;

                    case 2:
                        currentTask = sDestroyTaskHead;
                        break;
                }

                while (currentTask != NULL)
                {
                    if ((currentTask != task && scope == KWLNTASK_SCOPE_ALL_OTHERS) || scope == KWLNTASK_SCOPE_ALL)
                    {
                        if (enabled != 0)
                        {
                            currentTask->stateAndFlags |= maskedFlags;
                        }
                        else
                        {
                            currentTask->stateAndFlags &= clearFlags;
                        }
                    }
                    currentTask = currentTask->next;
                }
            }
            return;

        case KWLNTASK_SCOPE_HIERARCHY:
            if (task == NULL)
            {
                K_ASSERT(false, 703);
            }

            if (enabled != 0)
            {
                task->stateAndFlags |= flags & KWLNTASK_SETTABLE_FLAGS_MASK;
            }
            else
            {
                task->stateAndFlags &= ~(flags & KWLNTASK_SETTABLE_FLAGS_MASK);
            }

            currentTask = task->child;
            while (currentTask != NULL)
            {
                kwlnTaskSetFlagsRecursive(enabled, currentTask, flags);
                currentTask = currentTask->sibling;
            }
            return;

        default:
            K_ASSERT(false, 708);
            return;
    }
}
#pragma pop

/* Prints one task line of the process tree ('+-name [priority]' with <S> for suspended and <!P> for pad disabled)
 * with the current indent, then its children and siblings. */
// FUN_00194750
void kwlnTaskPrintRecursive(const KwlnTask* task, s32 indentDepth)
{
    printf("%s+-%s [%d]", sPrintIndent, task->name, task->priority);

    if (task->stateAndFlags & KWLNTASK_FLAG_SUSPENDED)
    {
        printf(" <S>");
    }

    if (task->stateAndFlags & KWLNTASK_FLAG_DISABLE_PAD)
    {
        printf(" <!P>");
    }

    printf("\n");

    if (task->child != NULL)
    {
        if (task->parent == NULL)
        {
            sPrintIndent[0] = ' ';
        }
        else if (task->sibling == NULL)
        {
            sPrintIndent[indentDepth * 4] = ' ';
        }
        else
        {
            sPrintIndent[indentDepth * 4] = '|';
        }

        sPrintIndent[(indentDepth * 4) + 4] = '\0';

        kwlnTaskPrintRecursive(task->child, indentDepth + 1);

        sPrintIndent[indentDepth * 4] = '\0';
    }

    if (task->sibling != NULL)
    {
        kwlnTaskPrintRecursive(task->sibling, indentDepth);
    }
}

/* Removing this loses kwlnTaskPrintTrees (MATCH nd0 -> MISMATCH nd166) - measured W161. */
#pragma optimization_level 1
/* Print an indented task tree for each parentless task, scanning staged, running and destruction lists in order.
 * Each line includes priority and any suspension or disabled-pad markers. */
// FUN_001948b0
void kwlnTaskPrintTrees()
{
    s32 i;
    u32 space;
    KwlnTask* currTask;
    KwlnTask* currTask_c;
    char* indent;

    printf("<<< process tree >>>\n");
    i = 0;
    space = ' ';
    indent = sPrintIndent;
    for (; i < 64; i++)
    {
        indent[i] = (char)space;
    }
    currTask = sStagedTaskHead;
    while (currTask != NULL)
    {
        if (currTask->parent == NULL)
        {
            sPrintIndent[0] = '\0';

            kwlnTaskPrintRecursive(currTask, 0);
        }

        currTask = currTask->next;
    }

    currTask = sRunningTaskHead;
    while (NULL != currTask)
    {
        if (currTask->parent == NULL)
        {
            sPrintIndent[0] = '\0';

            kwlnTaskPrintRecursive(currTask, 0);
        }

        currTask = currTask->next;
    }

    currTask = sDestroyTaskHead;
    while (currTask != NULL)
    {
        if (currTask->parent == NULL)
        {
            sPrintIndent[0] = '\0';

            kwlnTaskPrintRecursive(currTask, 0);
        }

        currTask = (currTask_c = currTask)->next;
    }

    printf("\n\n");
}
#pragma optimization_level 2

/* Count down staged tasks and promote those at zero, then update the running list. Count down destruction delays,
 * including tasks just queued by updates. At zero, unlink the task, run its optional destructor, detach parent and
 * children and free it. Return true. */
// FUN_001949e0
u32 kwlnTaskMain(void)
{
    KwlnTask* nextTask;
    KwlnTask* currTask;

    nextTask = sStagedTaskHead;
    while (nextTask != NULL)
    {
        if (nextTask->runningDelay > 0)
        {
            nextTask->runningDelay--;
        }

        currTask = nextTask;
        nextTask = nextTask->next;
        if (currTask->runningDelay == 0)
        {
            kwlnTaskRemoveFromList(currTask);
            KWLNTASK_SET_STATE(currTask, KWLNTASK_STATE_RUNNING);
            kwlnTaskAddToList(currTask);

            currTask->unused0024 = 0;
            currTask->timer = 0;
        }
    }

    kwlnTaskUpdateAll();

    nextTask = sDestroyTaskHead;
    while (nextTask != NULL)
    {
        if (nextTask->destroyDelay > 0)
        {
            nextTask->destroyDelay--;
        }

        currTask = nextTask;
        nextTask = nextTask->next;
        if (currTask->destroyDelay == 0)
        {
            kwlnTaskRemoveFromList(currTask);
            
            if (currTask->destroy != NULL)
            {
                currTask->destroy(currTask);
            }

            KWLNTASK_RESET_STATE(currTask);
            kwlnTaskDetachParent(currTask);
            kwlnTaskDetachAllChildren(currTask);

            H_Free(currTask);
        }
    }

    return true;
}

// FUN_00194b20. Create a new task. 'parentTask' can be NULL
KwlnTask* kwlnTaskCreate(KwlnTask* parentTask,
                          const char* name,
                          u32 priority,
                          KwlnTaskUpdateFunc update,
                          KwlnTaskDestroyFunc destroy,
                          void* workData)
{
    KwlnTask* task = kwlnTaskInit(name, priority, update, destroy, workData);
    kwlnTaskAddChild(parentTask, task);

    return task;
}

/* Highest priority among the parent chain within 0x400 of the requested one, plus one. Retail inlines this into
 * kwlnTaskCreateWithAutoPriority: each early return is a branch to the shared exit (the result is already in the
 * priority register). */
static inline u32 kwlnTaskGetAutoPriority(KwlnTask* parent, u32 priority)
{
    u32 highest;
    KwlnTask* ancestor = parent;

    if (parent == NULL)
    {
        return priority;
    }

    highest = 0;
    while (ancestor != NULL)
    {
        if (ancestor->priority >= priority && ancestor->priority < priority + 0x400 && highest < ancestor->priority)
        {
            highest = ancestor->priority;
        }

        ancestor = ancestor->parent;
    }

    if (highest == 0)
    {
        return priority;
    }

    return highest + 1;
}

/* measured: kwlnTaskCreateWithAutoPriority nd 131 -> 0 with opt_loop_invariants on (hoists priority + 0x400 out of the ancestor walk). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00194b80. Create a new task and adjust priority by the parent hierarchy. 'parentTask' can be NULL
KwlnTask* kwlnTaskCreateWithAutoPriority(KwlnTask* parentTask,
                                         u32 priority,
                                         const char* name,
                                         KwlnTaskUpdateFunc update,
                                         KwlnTaskDestroyFunc destroy,
                                         void* workData)
{
    KwlnTask* task;

    priority = kwlnTaskGetAutoPriority(parentTask, priority);
    task = kwlnTaskInit(name, priority, update, destroy, workData);
    kwlnTaskAddChild(parentTask, task);

    return task;
}
#pragma pop

/* Supply a nonempty name of at most 23 bytes. Return a parentless task in running priority order with the supplied
 * callbacks and work pointer, no start delay and a two-tick destroy delay. Return NULL if H_Malloc returns NULL. */
// FUN_00194c50
KwlnTask* kwlnTaskInit(const char* name,
                       u32 priority,
                       KwlnTaskUpdateFunc update,
                       KwlnTaskDestroyFunc destroy,
                       void* workData)
{
    KwlnTask* task;
    char currChar;
    s32 i;

    K_ASSERT(name[0] != '\0', 1022);

    task = (KwlnTask*)H_Malloc(sizeof(KwlnTask));
    K_ASSERT(task != NULL, 1032);

    if (task == NULL)
    {
        return NULL;
    }
    
    task->nameHash = 0;
    i = 0;
    while ((task->name[i] = name[i]) != '\0' && i < 24)
    {
        task->nameHash += name[i];
        i++;
    }

    task->name[23] = '\0';
    task->stateAndFlags = KWLNTASK_STATE_NULL;
    task->stateAndFlags |= KWLNTASK_STATE_STAGED;
    task->priority = priority;
    task->unused0024 = 0;
    task->timer = 0;
    task->runningDelay = 0;
    task->destroyDelay = 2;
    task->update = update;
    task->destroy = destroy;
    task->workData = workData;
    task->next = NULL;
    task->prev = NULL;
    task->prevCopy = NULL;
    task->parent = NULL;
    task->child = NULL;
    task->sibling = NULL;
    task->unused0058 = 0;
    task->unused005c = 0;
    task->unused0060 = 0;
    task->unused0064 = 0;
    
    kwlnTaskAddToList(task);

    if (task->runningDelay == 0)
    {
        kwlnTaskRemoveFromList(task);
        KWLNTASK_SET_STATE(task, KWLNTASK_STATE_RUNNING);
        kwlnTaskAddToList(task);

        task->unused0024 = 0;
        task->timer = 0;
    }

    return task;
}

/* Use a nonempty name of at most 23 bytes and nonnegative delays in scheduler ticks. Return a parentless task
 * holding the supplied work pointer, or NULL if H_Malloc returns NULL. Zero runningDelay joins the running list
 * immediately; otherwise the task starts staged. */
// FUN_00194e10
KwlnTask* kwlnTaskInitEx(const char* name,
                         u32 priority,
                         s32 runningDelay,
                         s32 destroyDelay,
                         KwlnTaskUpdateFunc update,
                         KwlnTaskDestroyFunc destroy,
                         void* workData)
{
    KwlnTask* task;
    char currChar;
    s32 i;

    K_ASSERT(name[0] != '\0', 1101);

    task = (KwlnTask*)H_Malloc(sizeof(KwlnTask));
    K_ASSERT(task != NULL, 1109);

    if (task == NULL)
    {
        return NULL;
    }

    task->nameHash = 0;
    i = 0;
    while ((task->name[i] = name[i]) != '\0' && i < 24)
    {
        task->nameHash += name[i];
        i++;
    }

    task->name[23] = '\0';
    task->stateAndFlags = KWLNTASK_STATE_NULL;
    task->stateAndFlags |= KWLNTASK_STATE_STAGED;
    task->priority = priority;
    task->unused0024 = 0;
    task->timer = 0;
    task->runningDelay = runningDelay;
    task->destroyDelay = destroyDelay;
    task->update = update;
    task->destroy = destroy;
    task->workData = workData;
    task->next = NULL;
    task->prev = NULL;
    task->prevCopy = NULL;
    task->parent = NULL;
    task->child = NULL;
    task->sibling = NULL;
    task->unused0058 = 0;
    task->unused005c = 0;
    task->unused0060 = 0;
    task->unused0064 = 0;
    
    kwlnTaskAddToList(task);

    if (task->runningDelay == 0)
    {
        kwlnTaskRemoveFromList(task);
        KWLNTASK_SET_STATE(task, KWLNTASK_STATE_RUNNING);
        kwlnTaskAddToList(task);

        task->unused0024 = 0;
        task->timer = 0;
    }

    return task;
}

// FUN_00194fe0
u8 kwlnTaskDestroyWithHierarchyByName(const char* name)
{
    KwlnTask* task;

    task = kwlnTaskGetTaskByName(name);
    if (task == NULL)
    {
        return false;
    }

    return kwlnTaskDestroyWithHierarchy(task);
}

// FUN_00195020
// Destroy a task and its hierarchy
u8 kwlnTaskDestroyWithHierarchy(KwlnTask* task)
{
    u32 state;

    if (task == NULL || task == (KwlnTask*)0xFFFFFFFF)
    {
        K_ABORT_STUB("ProcessID invalid!!\n", 1181);
        return false;
    }

    state = KWLNTASK_GET_STATE(task);
    switch (state)
    {
        case KWLNTASK_STATE_STAGED:  // fallthrough
        case KWLNTASK_STATE_RUNNING: 
            task->destroyDelay = 2;

            kwlnTaskDestroy(task);

            kwlnTaskDestroyChildren(task);
            break;

        case KWLNTASK_STATE_DESTROY:
            task->destroyDelay = 2;
            if (task->destroyDelay == 0)
            {
                kwlnTaskRemoveFromList(task);
                if (task->destroy != NULL)
                {
                    task->destroy(task);
                }

                KWLNTASK_RESET_STATE(task);

                kwlnTaskDetachParent(task);
                kwlnTaskDetachAllChildren(task);
                H_Free(task);
            }
            break;

        case KWLNTASK_STATE_NULL: // fallthrough
        default:
            K_ABORT_STUB("ProcessID invalid!!\n", 1204);
            return false;
    }

    return true;
}

// FUN_00195290
u32 kwlnTaskGetState(KwlnTask* task)
{
    u32 state;

    if (!kwlnTaskExists(task))
    {
        return KWLNTASK_STATE_NULL;
    }

    state = KWLNTASK_GET_STATE(task);
    switch (state)
    {
        case KWLNTASK_STATE_STAGED:  // fallthrough
        case KWLNTASK_STATE_RUNNING: // fallthrough
        case KWLNTASK_STATE_DESTROY: // fallthrough
        case KWLNTASK_STATE_NULL:    return state;
    }

    printf("Process stat Invalid!!\n");
    K_ASSERT(false, 1286);
    return KWLNTASK_STATE_NULL;
}

#pragma push
/* Removing this worsens FUN_00195340 (nd68 -> nd106) - measured W161. */
#pragma opt_loop_invariants on
/* Finds a task by name: sums the name's characters, then searches the staged, running and destroy lists for a task
 * with the same sum and the same name; returns NULL when none. */
// FUN_00195340
KwlnTask* kwlnTaskGetTaskByName(const char* name)
{
    KwlnTask* list;
    s32 j;
    s32 k;
    s32 i;
    s32 nameHash;
    KwlnTask* stagedList;
    KwlnTask* runningList;
    KwlnTask* destroyList;
    
    list = NULL;
    nameHash = 0;
    for (i = 0; name[i] != '\0'; i++)
    {
        nameHash += name[i];
    }
    j = 0;
    stagedList = sStagedTaskHead;
    runningList = sRunningTaskHead;
    destroyList = sDestroyTaskHead;

    for (; j < 3; j++)
    {
        switch (j)
        {
            case 0: list = stagedList;  break;
            case 1: list = runningList; break;
            case 2: list = destroyList; break;
        }

        while (list != NULL)
        {
            if (list->nameHash == nameHash)
            {
                k = i;

                while (name[k] == list->name[k])
                {
                    if (k == 0)
                    {
                        return list;
                    }
                    k--;
                }

            }

            list = list->next;
        }
    }

    return NULL;
}
#pragma pop

// FUN_00195450. Get the current task updating
KwlnTask* kwlnTaskGetUpdating()
{
    return sTaskUpdating;
}

#pragma push
/* Removing this loses FUN_00195460 (MATCH nd0 -> MISMATCH nd41) - measured W161. */
#pragma opt_loop_invariants on
/* Return true for tasks on the staged, running or destruction list, including those awaiting teardown. Null or
 * unlinked pointers return false. */
// FUN_00195460
u32 kwlnTaskExists(KwlnTask* task)
{
    s32 i;
    KwlnTask* currTask;
    KwlnTask* stagedList;
    KwlnTask* runningList;
    KwlnTask* destroyList;

    currTask = NULL;
    if (task == NULL)
    {
        return false;
    }
    i = 0;

    stagedList = sStagedTaskHead;
    runningList = sRunningTaskHead;
    destroyList = sDestroyTaskHead;
    for (; i < 3; i++)
    {
        switch (i)
        {
            case 0: currTask = stagedList;  break;
            case 1: currTask = runningList; break;
            case 2: currTask = destroyList; break;
        }

        while (currTask != NULL)
        {
            if (currTask == task)
            {
                return true;
            }

            currTask = currTask->next;
        }
    }

    return false;
}
#pragma pop

// FUN_00195520
u32 kwlnTaskGetTimer(KwlnTask* task)
{
    return task->timer;
}

// FUN_00195530
void kwlnTaskSetWorkData(KwlnTask* task, void* workData)
{
    task->workData = workData;
}

// FUN_00195540
void* kwlnTaskGetWorkData(KwlnTask* task)
{
    return task->workData;
}

/* Appends a task as the last child of a parent (detaching it from its previous parent first). */
// FUN_00195550
void kwlnTaskAddChild(KwlnTask* parentTask, KwlnTask* childTask)
{
    KwlnTask* lastChild;

    if (parentTask != NULL)
    {
        if (childTask->parent != NULL)
        {
            kwlnTaskDetachParent(childTask);
        }

        lastChild = parentTask->child;
        if (parentTask->child != NULL)
        {
            while (lastChild->sibling != NULL)
            {
                lastChild = lastChild->sibling;
            }

            lastChild->sibling = childTask;
            
        }
        else
        {
            parentTask->child = childTask;
        }

        childTask->parent = parentTask;
    }
}

/* Removes a task from its parent's child chain and clears its parent and sibling links. */
// FUN_001955f0
void kwlnTaskDetachParent(KwlnTask* childTask)
{
    KwlnTask* parentTask;
    KwlnTask* currSibling;
    KwlnTask** childPtr;

    parentTask = childTask->parent;
    if (parentTask == NULL)
    {
        K_ASSERT(childTask->sibling == NULL, 1519);
        return;
    }

    childPtr = &parentTask->child;
    if (*childPtr == childTask)
    {
        *childPtr = childTask->sibling;
    }
    else
    {
        currSibling = *childPtr;
        while (currSibling->sibling != childTask)
        {
            currSibling = currSibling->sibling;
        }

        currSibling->sibling = childTask->sibling;
    }

    childTask->parent = NULL;
    childTask->sibling = NULL;
}

// FUN_00195690
void kwlnTaskDetachAllChildren(KwlnTask* parentTask)
{
    KwlnTask* next;
    KwlnTask* currTask;

    next = parentTask->child;
    while (next != NULL)
    {
        if (next->parent == parentTask)
        {
            currTask = next;
        }

        next = next->sibling;
        currTask->parent = NULL;
        currTask->sibling = NULL;
    }
}
// FUN_001956D0
void kwlnTaskEnableFlags(KwlnTask* task, u32 flags, u32 scope)
{
    kwlnTaskSetFlags(1, task, flags, scope);
}

// FUN_00195710
void kwlnTaskDisableFlags(KwlnTask* task, u32 flags, u32 scope)
{
    kwlnTaskSetFlags(0, task, flags, scope);
}

// FUN_00195750
u32 kwlnTaskIsPriorityGateAOpen(void)
{
    return sTaskPriorityGateA != 1;
}

// FUN_00195770
void kwlnTaskSetPriorityGateB(u32 enabled)
{
    sTaskPriorityGateB = enabled != 1;
}

// FUN_00195790
u32 kwlnTaskIsPriorityGateBOpen(void)
{
    return sTaskPriorityGateB != 1;
}

/* Copy sourceTask's priority to task and splice task just after sourceTask. Use distinct running tasks and avoid
 * moves that change the head or tail: only next and prev are rewired, not the list endpoints or prevCopy. */
// FUN_001957B0
void kwlnTaskMoveAfter(KwlnTask* sourceTask, KwlnTask* task)
{
    KwlnTask* current;
    KwlnTask* current2;

    task->priority = sourceTask->priority;

    current = sRunningTaskHead;
    while (current != NULL)
    {
        if (current == task)
        {
            if (current->prev != NULL)
            {
                if (current->next != NULL)
                {
                    current->prev->next = current->next;
                    current->next->prev = current->prev;
                }
                else
                {
                    current->prev->next = NULL;
                }
            }
            else if (current->next != NULL)
            {
                current->next->prev = NULL;
            }
            break;
        }

        current = current->next;
    }

    current2 = sRunningTaskHead;
    while (current2 != NULL)
    {
        if (current2 == sourceTask)
        {
            if (current2->next != NULL)
            {
                task->prev = current2;
                task->next = current2->next;
                current2->next->prev = task;
                current2->next = task;
            }
            else
            {
                task->prev = current2;
                task->next = NULL;
                current2->next = task;
            }
            break;
        }

        current2 = current2->next;
    }
}
/* Copy sourceTask's priority to task and splice task just before sourceTask. Use distinct running tasks and avoid
 * moves that change the head or tail: only next and prev are rewired, not the list endpoints or prevCopy. */
// FUN_001958A0
void kwlnTaskMoveBefore(KwlnTask* sourceTask, KwlnTask* task)
{
    KwlnTask* current;
    KwlnTask* current2;

    task->priority = sourceTask->priority;

    current = sRunningTaskHead;
    while (current != NULL)
    {
        if (current == task)
        {
            if (current->prev != NULL)
            {
                if (current->next != NULL)
                {
                    current->prev->next = current->next;
                    current->next->prev = current->prev;
                }
                else
                {
                    current->prev->next = NULL;
                }
            }
            else if (current->next != NULL)
            {
                current->next->prev = NULL;
            }
            break;
        }

        current = current->next;
    }

    current2 = sRunningTaskHead;
    while (current2 != NULL)
    {
        if (current2 == sourceTask)
        {
            if (current2->prev != NULL)
            {
                task->prev = current2->prev;
                task->next = current2;
                current2->prev->next = task;
                current2->prev = task;
            }
            else
            {
                task->prev = NULL;
                task->next = current2;
                current2->prev = task;
            }
            break;
        }

        current2 = current2->next;
    }
}


extern KwlnCameraView sTaskCameraFallbackView; // 00847ea0

extern KwlnCameraView sTaskCameraCachedView;

extern RwCamera* func_004ca090(void);
extern RwCamera* func_004ca030(RwCamera* camera);
extern RwFrame* func_004caf10(void);

// Replace a camera's rasters and update its view window.
// FUN_00195980
void kwlnCameraResizeView(RwCamera* camera,
                          KwlnCameraView* requestedView,
                          f32 scale, f32 aspectRatio)
{
    RwVideoMode displayInfo;
    KwlnCameraView* view;
    RwRaster* newFrameBuffer;
    RwRaster* newZBuffer;
    RwV2d viewWindow;

    if (camera == NULL)
    {
        return;
    }

    if (sTaskCameraCachedView.width == 0 || sTaskCameraCachedView.height == 0)
    {
        sTaskCameraCachedView.offset.y = 0;
        sTaskCameraCachedView.offset.x = 0;
        sTaskCameraCachedView.width = camera->frameBuffer->width;
        sTaskCameraCachedView.height = camera->frameBuffer->height;
    }

    func_004ca560(&displayInfo, func_004ca5b0());

    if (requestedView == NULL)
    {
        view = &sTaskCameraFallbackView;
        sTaskCameraFallbackView.width = camera->frameBuffer->width;
        sTaskCameraFallbackView.height = camera->frameBuffer->height;
        sTaskCameraFallbackView.offset.y = 0;
        sTaskCameraFallbackView.offset.x = 0;
    }
    else
    {
        view = requestedView;
    }

    if ((displayInfo.flags & rwVIDEOMODEEXCLUSIVE) != 0)
    {
        view->offset.y = 0;
        view->offset.x = 0;
        view->width = displayInfo.width;
        view->height = displayInfo.height;
    }

    if (view->width > 0 && view->height > 0)
    {
        if (camera->frameBuffer != NULL)
        {
            func_004cde90(camera->frameBuffer);
        }
        if (camera->zBuffer != NULL)
        {
            func_004cde90(camera->zBuffer);
        }

        newFrameBuffer = RwRasterCreate(view->width, view->height, 0, rwRASTERTYPECAMERA);
        newZBuffer = RwRasterCreate(view->width, view->height, 0, rwRASTERTYPEZBUFFER);
        if (newFrameBuffer != NULL && newZBuffer != NULL)
        {
            camera->frameBuffer = newFrameBuffer;
            camera->zBuffer = newZBuffer;
        }
        else
        {
            if (newFrameBuffer != NULL)
            {
                func_004cde90(newFrameBuffer);
            }
            if (newZBuffer != NULL)
            {
                func_004cde90(newZBuffer);
            }
            view->width = sTaskCameraCachedView.width;
            view->height = sTaskCameraCachedView.height;
            newFrameBuffer = RwRasterCreate(view->width, view->height, 0, rwRASTERTYPECAMERA);
            newZBuffer = RwRasterCreate(view->width, view->height, 0, rwRASTERTYPEZBUFFER);
            camera->frameBuffer = newFrameBuffer;
            camera->zBuffer = newZBuffer;
            return;
        }

        if ((displayInfo.flags & rwVIDEOMODEEXCLUSIVE) != 0)
        {
            viewWindow.x = scale * aspectRatio;
            viewWindow.y = scale;
        }
        else
        {
            view->width = camera->frameBuffer->width;
            view->height = camera->frameBuffer->height;
            if (view->height < view->width)
            {
                viewWindow.x = scale;
                viewWindow.y = ((f32)view->height * scale) / (f32)view->width;
            }
            else
            {
                viewWindow.x = ((f32)view->width * scale) / (f32)view->height;
                viewWindow.y = scale;
            }
        }
        RwCameraSetViewWindow(camera, &viewWindow);
    }
}
/* Return a camera with a frame and a width-by-height pixel raster, plus a matching depth raster if requested.
 * Release partial allocations and return NULL on failure. */
// FUN_00195C80
RwCamera* kwlnCameraCreate(u32 width, u32 height, u32 createZBuffer)
{
    RwCamera* camera;
    RwFrame* frame;

    camera = func_004ca090();
    if (camera != NULL)
    {
        func_004d1840(camera, func_004caf10());

        camera->frameBuffer = RwRasterCreate(width, height, 0, rwRASTERTYPECAMERA);
        if (createZBuffer != 0)
        {
            camera->zBuffer = RwRasterCreate(width, height, 0, rwRASTERTYPEZBUFFER);
        }

        if (camera->object.object.parent != NULL &&
            camera->frameBuffer != NULL &&
            (createZBuffer == 0 || camera->zBuffer != NULL))
        {
            return camera;
        }
    }

    if (camera != NULL)
    {
        frame = (RwFrame*)camera->object.object.parent;
        if (frame != NULL)
        {
            func_004d1840(camera, NULL);
            FUN_004caf80(frame);
        }

        if (camera->frameBuffer != NULL)
        {
            func_004cde90(camera->frameBuffer);
            camera->frameBuffer = NULL;
        }
        if (camera->zBuffer != NULL)
        {
            func_004cde90(camera->zBuffer);
            camera->zBuffer = NULL;
        }
        func_004ca030(camera);
    }

    return NULL;
}
