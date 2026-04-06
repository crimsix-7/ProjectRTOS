#include "voter_task.h"

#include "app_tasks.h"
#include "metrics.h"
#include <string.h>

typedef struct
{
    BaseType_t active;
    uint32_t sequence;
    TickType_t first_result_tick;
    BaseType_t seen[APP_NUM_REPLICAS];
    ReplicaResult results[APP_NUM_REPLICAS];
} VoteBucket;

static void VoterTask(void* pvParameters);
static void ResetBucket(VoteBucket* bucket);
static BaseType_t AllResultsPresent(const VoteBucket* bucket);
static void FinalizeVote(VoteBucket* bucket);

BaseType_t VoterTask_Create(void)
{
    return xTaskCreate(VoterTask,
        "VoterTask",
        APP_STACK_VOTER,
        NULL,
        APP_PRIO_VOTER,
        NULL);
}

static void VoterTask(void* pvParameters)
{
    VoteBucket bucket;
    ReplicaResult result;
    uint32_t last_expired_sequence = 0U;

    (void)pvParameters;
    ResetBucket(&bucket);

    for (;;)
    {
        AppTasks_UpdateHeartbeat(APP_TASK_VOTER);

        if ((bucket.active == pdTRUE) &&
            ((xTaskGetTickCount() - bucket.first_result_tick) > pdMS_TO_TICKS(APP_VOTER_WINDOW_MS)))
        {
            last_expired_sequence = bucket.sequence;

            Metrics_Logf("\r\n");
            Metrics_Logf("============================================================\r\n");
            Metrics_Logf("VOTER DEADLINE MISS\r\n");
            Metrics_Logf("============================================================\r\n");
            Metrics_Logf("Sequence        : %lu\r\n", (unsigned long)bucket.sequence);
            Metrics_Logf("Status          : vote window expired before all replicas arrived\r\n");
            Metrics_Logf("============================================================\r\n");

            if (APP_ACTIVE_FAULT_SCENARIO == FAULT_DELAY_REPLICA)
            {
                Metrics_RecordDetection("Voter deadline miss");
            }

            ResetBucket(&bucket);
        }

        if (xQueueReceive(AppTasks_GetResultQueue(), &result, pdMS_TO_TICKS(APP_HEARTBEAT_POLL_MS)) != pdPASS)
        {
            continue;
        }

        if ((last_expired_sequence != 0U) && (result.sequence == last_expired_sequence))
        {
            Metrics_Logf("Voter: late result ignored for seq=%lu from Replica%u.\r\n",
                (unsigned long)result.sequence,
                (unsigned)result.replica_id);
            continue;
        }

        if ((bucket.active == pdFALSE) || (bucket.sequence != result.sequence))
        {
            ResetBucket(&bucket);
            bucket.active = pdTRUE;
            bucket.sequence = result.sequence;
            bucket.first_result_tick = xTaskGetTickCount();
        }

        if (result.replica_id < APP_NUM_REPLICAS)
        {
            bucket.results[result.replica_id] = result;
            bucket.seen[result.replica_id] = pdTRUE;
        }

        if (AllResultsPresent(&bucket) == pdTRUE)
        {
            FinalizeVote(&bucket);
            ResetBucket(&bucket);
        }
    }
}

static void ResetBucket(VoteBucket* bucket)
{
    memset(bucket, 0, sizeof(*bucket));
}

static BaseType_t AllResultsPresent(const VoteBucket* bucket)
{
    uint8_t i;

    for (i = 0U; i < APP_NUM_REPLICAS; ++i)
    {
        if (bucket->seen[i] == pdFALSE)
        {
            return pdFALSE;
        }
    }

    return pdTRUE;
}

static void FinalizeVote(VoteBucket* bucket)
{
    const int32_t a = bucket->results[0].output_value;
    const int32_t b = bucket->results[1].output_value;
    const int32_t c = bucket->results[2].output_value;
    int32_t majority = a;
    BaseType_t mismatch = pdFALSE;

    if ((a == b) || (a == c))
    {
        majority = a;
    }
    else if (b == c)
    {
        majority = b;
    }
    else
    {
        Metrics_Logf("Voter: no majority for seq=%lu.\r\n",
            (unsigned long)bucket->sequence);
        Metrics_RecordDetection("Voter no-majority");
        return;
    }

    mismatch = (a != b) || (a != c);

    if (mismatch == pdTRUE)
    {
        Metrics_Logf("Voter: seq=%lu majority=%ld with mismatch.\r\n",
            (unsigned long)bucket->sequence,
            (long)majority);
        Metrics_RecordDetection("Voter mismatch");
        Metrics_RecordMasking("Majority voting");
    }
    else
    {
        Metrics_Logf("Voter: seq=%lu unanimous output=%ld.\r\n",
            (unsigned long)bucket->sequence,
            (long)majority);
    }
}