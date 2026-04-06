#include "app_tasks.h"

#include "fault_injector.h"
#include "metrics.h"
#include <stdio.h>
#include <string.h>

static QueueHandle_t s_inputQueues[APP_NUM_REPLICAS];
static QueueHandle_t s_resultQueue;
static SemaphoreHandle_t s_stateMutex;
static TaskHealth s_health[APP_TASK_COUNT];
static TaskHandle_t s_inputHandle;
static TaskHandle_t s_replicaHandles[APP_NUM_REPLICAS];

static void InputTask(void *pvParameters);
static void ReplicaTask(void *pvParameters);
static int32_t ComputeCriticalOutput(int32_t input_value);

static AppTaskId ReplicaIdToTaskId(uint8_t replica_id)
{
    return (AppTaskId)(APP_TASK_REPLICA_0 + replica_id);
}

BaseType_t AppTasks_Init(void)
{
    uint8_t i;

    s_stateMutex = xSemaphoreCreateMutex();
    if (s_stateMutex == NULL)
    {
        return pdFAIL;
    }

    s_resultQueue = xQueueCreate(APP_QUEUE_LENGTH, sizeof(ReplicaResult));
    if (s_resultQueue == NULL)
    {
        return pdFAIL;
    }

    for (i = 0U; i < APP_NUM_REPLICAS; ++i)
    {
        s_inputQueues[i] = xQueueCreate(APP_QUEUE_LENGTH, sizeof(InputMessage));
        if (s_inputQueues[i] == NULL)
        {
            return pdFAIL;
        }
    }

    memset(s_health, 0, sizeof(s_health));
    return pdPASS;
}

BaseType_t AppTasks_CreateAll(void)
{
    uint8_t i;
    BaseType_t status;

    status = xTaskCreate(InputTask,
                         "InputTask",
                         APP_STACK_INPUT,
                         NULL,
                         APP_PRIO_INPUT,
                         &s_inputHandle);
    if (status != pdPASS)
    {
        return status;
    }

    for (i = 0U; i < APP_NUM_REPLICAS; ++i)
    {
        status = xTaskCreate(ReplicaTask,
                             (i == 0U) ? "Replica0" : (i == 1U) ? "Replica1" : "Replica2",
                             APP_STACK_REPLICA,
                             (void *)(uintptr_t)i,
                             APP_PRIO_REPLICA,
                             &s_replicaHandles[i]);
        if (status != pdPASS)
        {
            return status;
        }
    }

    return pdPASS;
}

void AppTasks_UpdateHeartbeat(AppTaskId task_id)
{
    if (task_id >= APP_TASK_COUNT)
    {
        return;
    }

    if (xSemaphoreTake(s_stateMutex, portMAX_DELAY) == pdTRUE)
    {
        s_health[task_id].last_heartbeat = xTaskGetTickCount();
        s_health[task_id].heartbeat_count++;
        (void)xSemaphoreGive(s_stateMutex);
    }
}

void AppTasks_GetHealthSnapshot(TaskHealth *out_array, size_t max_items)
{
    if ((out_array == NULL) || (max_items < APP_TASK_COUNT))
    {
        return;
    }

    if (xSemaphoreTake(s_stateMutex, portMAX_DELAY) == pdTRUE)
    {
        memcpy(out_array, s_health, sizeof(s_health));
        (void)xSemaphoreGive(s_stateMutex);
    }
}

const char *AppTasks_GetTaskName(AppTaskId task_id)
{
    static const char *const names[APP_TASK_COUNT] =
    {
        "InputTask",
        "Replica0",
        "Replica1",
        "Replica2",
        "VoterTask",
        "MonitorTask",
        "InjectorTask"
    };

    if (task_id >= APP_TASK_COUNT)
    {
        return "UnknownTask";
    }

    return names[task_id];
}

QueueHandle_t AppTasks_GetReplicaInputQueue(uint8_t replica_id)
{
    if (replica_id >= APP_NUM_REPLICAS)
    {
        return NULL;
    }

    return s_inputQueues[replica_id];
}

QueueHandle_t AppTasks_GetResultQueue(void)
{
    return s_resultQueue;
}

TaskHandle_t AppTasks_GetReplicaHandle(uint8_t replica_id)
{
    if (replica_id >= APP_NUM_REPLICAS)
    {
        return NULL;
    }

    return s_replicaHandles[replica_id];
}

BaseType_t AppTasks_RestartReplica(uint8_t replica_id)
{
    AppTaskId task_id;
    BaseType_t status;

    if (replica_id >= APP_NUM_REPLICAS)
    {
        return pdFAIL;
    }

    task_id = ReplicaIdToTaskId(replica_id);

    if (s_replicaHandles[replica_id] != NULL)
    {
        vTaskDelete(s_replicaHandles[replica_id]);
        s_replicaHandles[replica_id] = NULL;
    }

    if (xQueueReset(s_inputQueues[replica_id]) != pdPASS)
    {
        return pdFAIL;
    }

    status = xTaskCreate(ReplicaTask,
                         (replica_id == 0U) ? "Replica0" : (replica_id == 1U) ? "Replica1" : "Replica2",
                         APP_STACK_REPLICA,
                         (void *)(uintptr_t)replica_id,
                         APP_PRIO_REPLICA,
                         &s_replicaHandles[replica_id]);

    if (status == pdPASS)
    {
        if (xSemaphoreTake(s_stateMutex, portMAX_DELAY) == pdTRUE)
        {
            s_health[task_id].restart_count++;
            s_health[task_id].last_heartbeat = xTaskGetTickCount();
            (void)xSemaphoreGive(s_stateMutex);
        }
    }

    return status;
}

static void InputTask(void *pvParameters)
{
    TickType_t last_wake_time;
    InputMessage message;
    uint8_t i;

    (void)pvParameters;
    last_wake_time = xTaskGetTickCount();
    message.sequence = 0U;
    message.value = 10;

    for (;;)
    {
        message.sequence++;
        message.value += 3;

        for (i = 0U; i < APP_NUM_REPLICAS; ++i)
        {
            if (xQueueSend(s_inputQueues[i], &message, 0U) != pdPASS)
            {
                Metrics_Logf("Input: queue full for Replica%u on seq=%lu.\r\n",
                             (unsigned)i,
                             (unsigned long)message.sequence);
            }
        }

        Metrics_Logf("Input: dispatched seq=%lu value=%ld.\r\n",
                     (unsigned long)message.sequence,
                     (long)message.value);

        AppTasks_UpdateHeartbeat(APP_TASK_INPUT);
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(APP_INPUT_PERIOD_MS));
    }
}

static void ReplicaTask(void *pvParameters)
{
    uint8_t replica_id;
    QueueHandle_t input_queue;
    InputMessage input;
    ReplicaResult result;

    replica_id = (uint8_t)(uintptr_t)pvParameters;
    input_queue = AppTasks_GetReplicaInputQueue(replica_id);

    result.replica_id = replica_id;
    result.sequence = 0U;
    result.input_value = 0;
    result.output_value = 0;
    result.produced_tick = 0U;

    for (;;)
    {
        AppTasks_UpdateHeartbeat(ReplicaIdToTaskId(replica_id));

        if (xQueueReceive(input_queue, &input, pdMS_TO_TICKS(APP_HEARTBEAT_POLL_MS)) != pdPASS)
        {
            continue;
        }

        if (FaultInjector_ShouldStall(replica_id, input.sequence) == pdTRUE)
        {
            Metrics_Logf("Replica%u: stalled on seq=%lu.\r\n",
                         (unsigned)replica_id,
                         (unsigned long)input.sequence);
            vTaskSuspend(NULL);
        }

        if (FaultInjector_ShouldDelay(replica_id, input.sequence) == pdTRUE)
        {
            Metrics_Logf("Replica%u: delaying on seq=%lu.\r\n",
                         (unsigned)replica_id,
                         (unsigned long)input.sequence);
            vTaskDelay(pdMS_TO_TICKS(APP_FAULT_DELAY_MS));
        }

        result.sequence = input.sequence;
        result.input_value = input.value;
        result.output_value = ComputeCriticalOutput(input.value);
        result.produced_tick = xTaskGetTickCount();

        if (FaultInjector_ShouldCorrupt(replica_id, input.sequence) == pdTRUE)
        {
            result.output_value += APP_CORRUPT_DELTA;
            Metrics_Logf("Replica%u: corrupted output on seq=%lu.\r\n",
                         (unsigned)replica_id,
                         (unsigned long)input.sequence);
        }

        if (xQueueSend(s_resultQueue, &result, pdMS_TO_TICKS(50U)) == pdPASS)
        {
            Metrics_Logf("Replica%u: seq=%lu output=%ld.\r\n",
                         (unsigned)replica_id,
                         (unsigned long)result.sequence,
                         (long)result.output_value);
        }
        else
        {
            Metrics_Logf("Replica%u: result queue full on seq=%lu.\r\n",
                         (unsigned)replica_id,
                         (unsigned long)result.sequence);
        }

        AppTasks_UpdateHeartbeat(ReplicaIdToTaskId(replica_id));
    }
}

static int32_t ComputeCriticalOutput(int32_t input_value)
{
    /* Small deterministic workload. */
    return (input_value * 2) + 7;
}
