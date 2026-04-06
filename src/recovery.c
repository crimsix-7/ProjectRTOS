#include "recovery.h"

#include "app_tasks.h"
#include "metrics.h"
#include <stdio.h>
#include <string.h>

static BaseType_t s_restartPending[APP_NUM_REPLICAS];
static char s_reason[APP_NUM_REPLICAS][32];

void Recovery_Init(void)
{
    memset(s_restartPending, 0, sizeof(s_restartPending));
    memset(s_reason, 0, sizeof(s_reason));
}

void Recovery_RequestReplicaRestart(uint8_t replica_id, const char *reason)
{
    if (replica_id >= APP_NUM_REPLICAS)
    {
        return;
    }

    if (s_restartPending[replica_id] == pdTRUE)
    {
        return;
    }

    s_restartPending[replica_id] = pdTRUE;

    if (reason != NULL)
    {
        (void)snprintf(s_reason[replica_id], sizeof(s_reason[replica_id]), "%s", reason);
    }
    else
    {
        (void)snprintf(s_reason[replica_id], sizeof(s_reason[replica_id]), "%s", "Restart requested");
    }
}

void Recovery_ProcessPending(void)
{
    uint8_t replica_id;

    for (replica_id = 0U; replica_id < APP_NUM_REPLICAS; ++replica_id)
    {
        if (s_restartPending[replica_id] == pdFALSE)
        {
            continue;
        }

        if (AppTasks_RestartReplica(replica_id) == pdPASS)
        {
            Metrics_Logf("Recovery: restarted Replica%u (%s).\r\n",
                         (unsigned)replica_id,
                         s_reason[replica_id]);
            Metrics_RecordRecovery("Replica restart");
        }
        else
        {
            Metrics_Logf("Recovery: failed to restart Replica%u.\r\n", (unsigned)replica_id);
        }

        s_restartPending[replica_id] = pdFALSE;
        s_reason[replica_id][0] = '\0';
    }
}
