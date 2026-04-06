#include "app_tasks.h"
#include "fault_injector.h"
#include "metrics.h"
#include "monitor_task.h"
#include "recovery.h"
#include "voter_task.h"

int main(void)
{
    if (Metrics_Init() != pdPASS)
    {
        return 1;
    }

    Recovery_Init();

    if (AppTasks_Init() != pdPASS)
    {
        Metrics_Logf("Main: AppTasks_Init failed.\r\n");
        return 1;
    }

    if (FaultInjector_Init() != pdPASS)
    {
        Metrics_Logf("Main: FaultInjector_Init failed.\r\n");
        return 1;
    }

    if (AppTasks_CreateAll() != pdPASS)
    {
        Metrics_Logf("Main: AppTasks_CreateAll failed.\r\n");
        return 1;
    }

    if (VoterTask_Create() != pdPASS)
    {
        Metrics_Logf("Main: VoterTask_Create failed.\r\n");
        return 1;
    }

    if (MonitorTask_Create() != pdPASS)
    {
        Metrics_Logf("Main: MonitorTask_Create failed.\r\n");
        return 1;
    }

    if (FaultInjector_Create() != pdPASS)
    {
        Metrics_Logf("Main: FaultInjector_Create failed.\r\n");
        return 1;
    }

    Metrics_Logf("Main: starting scheduler.\r\n");
    vTaskStartScheduler();

    for (;;)
    {
        /* Scheduler should never return. */
    }
}
