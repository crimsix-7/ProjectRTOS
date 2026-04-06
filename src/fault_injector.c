#include "fault_injector.h"

#include "app_tasks.h"
#include "metrics.h"
#include "semphr.h"

static SemaphoreHandle_t s_faultMutex;
static FaultControl s_faultControl;

static void FaultInjectorTask(void *pvParameters);
static BaseType_t TryInject(FaultScenario scenario, uint8_t replica_id, uint32_t sequence);

BaseType_t FaultInjector_Init(void)
{
    s_faultMutex = xSemaphoreCreateMutex();
    if (s_faultMutex == NULL)
    {
        return pdFAIL;
    }

    s_faultControl.scenario = APP_ACTIVE_FAULT_SCENARIO;
    s_faultControl.target_replica = APP_FAULT_TARGET_REPLICA;
    s_faultControl.trigger_sequence = APP_FAULT_TRIGGER_SEQUENCE;
    s_faultControl.armed = pdFALSE;
    s_faultControl.injected = pdFALSE;
    return pdPASS;
}

BaseType_t FaultInjector_Create(void)
{
    return xTaskCreate(FaultInjectorTask,
                       "InjectorTask",
                       APP_STACK_INJECTOR,
                       NULL,
                       APP_PRIO_INJECTOR,
                       NULL);
}

BaseType_t FaultInjector_ShouldStall(uint8_t replica_id, uint32_t sequence)
{
    return TryInject(FAULT_STALL_REPLICA, replica_id, sequence);
}

BaseType_t FaultInjector_ShouldDelay(uint8_t replica_id, uint32_t sequence)
{
    return TryInject(FAULT_DELAY_REPLICA, replica_id, sequence);
}

BaseType_t FaultInjector_ShouldCorrupt(uint8_t replica_id, uint32_t sequence)
{
    return TryInject(FAULT_CORRUPT_OUTPUT, replica_id, sequence);
}

FaultControl FaultInjector_GetControl(void)
{
    FaultControl copy = { 0 };

    if (xSemaphoreTake(s_faultMutex, portMAX_DELAY) == pdTRUE)
    {
        copy = s_faultControl;
        (void)xSemaphoreGive(s_faultMutex);
    }

    return copy;
}

const char *FaultInjector_GetScenarioName(FaultScenario scenario)
{
    switch (scenario)
    {
        case FAULT_CORRUPT_OUTPUT:
            return "Corrupt output";
        case FAULT_STALL_REPLICA:
            return "Stall replica";
        case FAULT_DELAY_REPLICA:
            return "Delay replica";
        default:
            return "No fault";
    }
}

static void FaultInjectorTask(void *pvParameters)
{
    TickType_t last_wake_time;

    (void)pvParameters;
    last_wake_time = xTaskGetTickCount();

    Metrics_Logf("Injector: configured scenario=%s target=Replica%u trigger_seq=%lu.\r\n",
                 FaultInjector_GetScenarioName(s_faultControl.scenario),
                 (unsigned)s_faultControl.target_replica,
                 (unsigned long)s_faultControl.trigger_sequence);

    vTaskDelay(pdMS_TO_TICKS(APP_FAULT_ARM_DELAY_MS));

    if (xSemaphoreTake(s_faultMutex, portMAX_DELAY) == pdTRUE)
    {
        s_faultControl.armed = pdTRUE;
        (void)xSemaphoreGive(s_faultMutex);
    }

    Metrics_Logf("Injector: scenario armed.\r\n");

    for (;;)
    {
        AppTasks_UpdateHeartbeat(APP_TASK_INJECTOR);
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(APP_INJECTOR_PERIOD_MS));
    }
}

static BaseType_t TryInject(FaultScenario scenario, uint8_t replica_id, uint32_t sequence)
{
    BaseType_t should_inject = pdFALSE;

    if (xSemaphoreTake(s_faultMutex, portMAX_DELAY) == pdTRUE)
    {
        if ((s_faultControl.armed == pdTRUE) &&
            (s_faultControl.injected == pdFALSE) &&
            (s_faultControl.scenario == scenario) &&
            (s_faultControl.target_replica == replica_id) &&
            (s_faultControl.trigger_sequence == sequence))
        {
            s_faultControl.injected = pdTRUE;
            should_inject = pdTRUE;
        }

        (void)xSemaphoreGive(s_faultMutex);
    }

    if (should_inject == pdTRUE)
    {
        Metrics_RecordInjection(scenario, replica_id, sequence);
    }

    return should_inject;
}
