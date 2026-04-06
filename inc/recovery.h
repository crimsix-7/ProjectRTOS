#ifndef RECOVERY_H
#define RECOVERY_H

#include "app_config.h"

void Recovery_Init(void);
void Recovery_RequestReplicaRestart(uint8_t replica_id, const char *reason);
void Recovery_ProcessPending(void);

#endif
