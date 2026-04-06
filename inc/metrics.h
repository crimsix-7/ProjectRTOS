#ifndef METRICS_H
#define METRICS_H

#include "FreeRTOS.h"
#include "app_config.h"

BaseType_t Metrics_Init(void);
void Metrics_Logf(const char* format, ...);

void Metrics_RecordInjection(FaultScenario scenario, uint8_t target_replica, uint32_t sequence);
void Metrics_RecordDetection(const char* source);
void Metrics_RecordMasking(const char* source);
void Metrics_RecordRecovery(const char* source);
void Metrics_PrintSummary(void);

/* New formatting helpers. */
void Metrics_PrintDivider(void);
void Metrics_PrintBanner(const char* title);
void Metrics_PrintCycleHeader(uint32_t sequence, int32_t input_value);
void Metrics_PrintCycleFooter(void);

#endif