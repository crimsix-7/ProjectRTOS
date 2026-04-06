#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "app_config.h"
#include "semphr.h"

BaseType_t AppTasks_Init(void);
BaseType_t AppTasks_CreateAll(void);

void AppTasks_UpdateHeartbeat(AppTaskId task_id);
void AppTasks_GetHealthSnapshot(TaskHealth *out_array, size_t max_items);

const char *AppTasks_GetTaskName(AppTaskId task_id);
QueueHandle_t AppTasks_GetReplicaInputQueue(uint8_t replica_id);
QueueHandle_t AppTasks_GetResultQueue(void);

TaskHandle_t AppTasks_GetReplicaHandle(uint8_t replica_id);
BaseType_t AppTasks_RestartReplica(uint8_t replica_id);

#endif
