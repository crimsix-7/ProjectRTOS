#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include <stdint.h>
#include <stddef.h>

/* Core system sizing. */
#define APP_NUM_REPLICAS                3U
#define APP_QUEUE_LENGTH                8U

/* Task periods. */
#define APP_INPUT_PERIOD_MS             1000U
#define APP_MONITOR_PERIOD_MS           100U
#define APP_INJECTOR_PERIOD_MS          250U
#define APP_VOTER_WINDOW_MS             700U
#define APP_HEARTBEAT_POLL_MS           100U

/* Fault timing. */
#define APP_FAULT_ARM_DELAY_MS          500U
#define APP_FAULT_TRIGGER_SEQUENCE      3U
#define APP_FAULT_DELAY_MS              1200U
#define APP_CORRUPT_DELTA               500

/* Heartbeat deadlines. */
#define APP_INPUT_HEARTBEAT_TIMEOUT_MS      2500U
#define APP_REPLICA_HEARTBEAT_TIMEOUT_MS    600U
#define APP_VOTER_HEARTBEAT_TIMEOUT_MS      800U
#define APP_INJECTOR_HEARTBEAT_TIMEOUT_MS   1000U

/* Stack sizes. Tune inside Visual Studio if needed. */
#define APP_STACK_MAIN                  (configMINIMAL_STACK_SIZE + 128U)
#define APP_STACK_INPUT                 (configMINIMAL_STACK_SIZE + 128U)
#define APP_STACK_REPLICA               (configMINIMAL_STACK_SIZE + 128U)
#define APP_STACK_MONITOR               (configMINIMAL_STACK_SIZE + 128U)
#define APP_STACK_VOTER                 (configMINIMAL_STACK_SIZE + 128U)
#define APP_STACK_INJECTOR              (configMINIMAL_STACK_SIZE + 128U)

/* Priorities. */
#define APP_PRIO_INPUT                  (tskIDLE_PRIORITY + 2U)
#define APP_PRIO_REPLICA                (tskIDLE_PRIORITY + 3U)
#define APP_PRIO_VOTER                  (tskIDLE_PRIORITY + 2U)
#define APP_PRIO_MONITOR                (tskIDLE_PRIORITY + 4U)
#define APP_PRIO_INJECTOR               (tskIDLE_PRIORITY + 1U)

/* Compile-time fault scenario selector. */
typedef enum
{
    FAULT_NONE = 0,
    FAULT_CORRUPT_OUTPUT,
    FAULT_STALL_REPLICA,
    FAULT_DELAY_REPLICA
} FaultScenario;

#define APP_ACTIVE_FAULT_SCENARIO       FAULT_DELAY_REPLICA
#define APP_FAULT_TARGET_REPLICA        1U

typedef enum
{
    APP_TASK_INPUT = 0,
    APP_TASK_REPLICA_0,
    APP_TASK_REPLICA_1,
    APP_TASK_REPLICA_2,
    APP_TASK_VOTER,
    APP_TASK_MONITOR,
    APP_TASK_INJECTOR,
    APP_TASK_COUNT
} AppTaskId;

typedef struct
{
    uint32_t sequence;
    int32_t value;
} InputMessage;

typedef struct
{
    uint8_t replica_id;
    uint32_t sequence;
    int32_t input_value;
    int32_t output_value;
    TickType_t produced_tick;
} ReplicaResult;

typedef struct
{
    TickType_t last_heartbeat;
    uint32_t heartbeat_count;
    uint32_t restart_count;
} TaskHealth;

typedef struct
{
    FaultScenario scenario;
    uint8_t target_replica;
    uint32_t trigger_sequence;
    BaseType_t armed;
    BaseType_t injected;
} FaultControl;

#endif
