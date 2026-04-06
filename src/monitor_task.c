#include "monitor_task.h"

#include "app_tasks.h"
#include "metrics.h"
#include "recovery.h"

static void MonitorTask(void *pvParameters);
static TickType_t GetTimeoutTicks(AppTaskId task_id);

BaseType_t MonitorTask_Create(void)
{
    return xTaskCreate(MonitorTask,
                       "MonitorTask",
                       APP_STACK_MONITOR,
                       NULL,
                       APP_PRIO_MONITOR,
                       NULL);
}

static void MonitorTask(void *pvParameters)
{
    TickType_t last_wake_time;
    TaskHealth health[APP_TASK_COUNT];
    TickType_t now;
    AppTaskId task_id;
    TickType_t timeout_ticks;

    (void)pvParameters;
    last_wake_time = xTaskGetTickCount();

    for (;;)
    {
        AppTasks_UpdateHeartbeat(APP_TASK_MONITOR);
        AppTasks_GetHealthSnapshot(health, APP_TASK_COUNT);
        now = xTaskGetTickCount();

        for (task_id = APP_TASK_INPUT; task_id < APP_TASK_COUNT; ++task_id)
        {
            if (task_id == APP_TASK_MONITOR)
            {
                continue;
            }

            timeout_ticks = GetTimeoutTicks(task_id);

            if ((health[task_id].last_heartbeat > 0U) &&
                ((now - health[task_id].last_heartbeat) > timeout_ticks))
            {
                Metrics_Logf("Monitor: timeout for %s.\r\n", AppTasks_GetTaskName(task_id));
                Metrics_RecordDetection("Monitor timeout");

                if ((task_id >= APP_TASK_REPLICA_0) && (task_id <= APP_TASK_REPLICA_2))
                {
                    Recovery_RequestReplicaRestart((uint8_t)(task_id - APP_TASK_REPLICA_0),
                                                   "Heartbeat timeout");
                }
            }
        }

        Recovery_ProcessPending();
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(APP_MONITOR_PERIOD_MS));
    }
}


static TickType_t GetTimeoutTicks(AppTaskId task_id)
{
    switch (task_id)
    {
    case APP_TASK_INPUT:
        return pdMS_TO_TICKS(APP_INPUT_HEARTBEAT_TIMEOUT_MS);

    case APP_TASK_REPLICA_0:
    case APP_TASK_REPLICA_1:
    case APP_TASK_REPLICA_2:
    {
        /* Let delayed replicas survive longer so delay looks different from stall. */
        if (APP_ACTIVE_FAULT_SCENARIO == FAULT_DELAY_REPLICA)
        {
            return pdMS_TO_TICKS(APP_FAULT_DELAY_MS + 800U);
        }

        return pdMS_TO_TICKS(APP_REPLICA_HEARTBEAT_TIMEOUT_MS);
    }

    case APP_TASK_VOTER:
        return pdMS_TO_TICKS(APP_VOTER_HEARTBEAT_TIMEOUT_MS);

    case APP_TASK_INJECTOR:
        return pdMS_TO_TICKS(APP_INJECTOR_HEARTBEAT_TIMEOUT_MS);

    default:
        return pdMS_TO_TICKS(APP_MONITOR_PERIOD_MS * 2U);
    }
}