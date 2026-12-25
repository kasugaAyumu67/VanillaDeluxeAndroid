#include "Net/Net.hpp"

namespace Net {

BOOL Task::expired() const
{
    return start != 0 && OS_TicksToSeconds(OS_GetTick() - start) > (OSTick)timeout;
}

BOOL TaskManager::validateAllTasks()
{
    BOOL allDone = true;
    for (s32 i = 0; i < NET_TASK_COUNT; i++) {
        if (!validateTask(i))
            allDone = false;
    }
    return allDone;
}

BOOL TaskManager::validateTask(u32 taskID)
{
    if (tasks[taskID].isFree())
        return true;
    if (tasks[taskID].state == Task::CONSUMED) {
        clearTask(taskID);
        return true;
    }
    if (tasks[taskID].expired())
        signalTimeout();
    return false;
}

void TaskManager::clearTask(u32 taskID)
{
    tasks[taskID].callback = NULL;
    tasks[taskID].state = Task::INVALID;
}

void TaskManager::execute()
{
    Task& task = tasks[consumedTaskID];
    TaskFunction function = task.state == Task::SCHEDULED ? task.callback : NULL;
    if (function == NULL)
        return;
    task.start = OS_GetTick();
    function(tasks[consumedTaskID].callbackArg);
    tasks[consumedTaskID].state = Task::CONSUMED;
    consumedTaskID++;
    if (consumedTaskID >= NET_TASK_COUNT)
        consumedTaskID = 0;
}

s32 TaskManager::scheduleTask(TaskFunction function, void* arg, u32 timeout)
{
    Task& task = tasks[scheduledTaskID];
    if (!task.isFree())
        return NET_TASK_INVALID;
    task.callback = function;
    task.callbackArg = arg;
    task.timeout = timeout;
    task.start = 0;
    task.state = Task::SCHEDULED;
    s32 taskID = scheduledTaskID;
    scheduledTaskID++;
    if (scheduledTaskID >= NET_TASK_COUNT)
        scheduledTaskID = 0;
    return taskID;
}

TaskManager::TaskManager()
{
    scheduledTaskID = 0;
    consumedTaskID = 0;
}

}
