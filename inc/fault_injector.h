#ifndef FAULT_INJECTOR_H
#define FAULT_INJECTOR_H

#include "app_config.h"

BaseType_t FaultInjector_Init(void);
BaseType_t FaultInjector_Create(void);

BaseType_t FaultInjector_ShouldStall(uint8_t replica_id, uint32_t sequence);
BaseType_t FaultInjector_ShouldDelay(uint8_t replica_id, uint32_t sequence);
BaseType_t FaultInjector_ShouldCorrupt(uint8_t replica_id, uint32_t sequence);

FaultControl FaultInjector_GetControl(void);
const char *FaultInjector_GetScenarioName(FaultScenario scenario);

#endif
