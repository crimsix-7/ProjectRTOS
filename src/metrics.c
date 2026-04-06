#include "metrics.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "fault_injector.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
    BaseType_t injection_seen;
    BaseType_t detection_seen;
    BaseType_t masking_seen;
    BaseType_t recovery_seen;
    TickType_t injection_tick;
    TickType_t detection_tick;
    TickType_t recovery_tick;
    FaultScenario scenario;
    uint8_t target_replica;
    uint32_t trigger_sequence;
    char detection_source[32];
    char recovery_source[32];
    char masking_source[32];
} MetricsState;

static SemaphoreHandle_t s_logMutex;
static MetricsState s_metrics;

static uint32_t TicksToMs(TickType_t ticks)
{
    return (uint32_t)((ticks * 1000U) / configTICK_RATE_HZ);
}

BaseType_t Metrics_Init(void)
{
    s_logMutex = xSemaphoreCreateMutex();
    memset(&s_metrics, 0, sizeof(s_metrics));
    return (s_logMutex != NULL) ? pdPASS : pdFAIL;
}

void Metrics_Logf(const char* format, ...)
{
    va_list args;

    if (s_logMutex != NULL)
    {
        (void)xSemaphoreTake(s_logMutex, portMAX_DELAY);
    }

    va_start(args, format);
    (void)vprintf(format, args);
    va_end(args);

    if (s_logMutex != NULL)
    {
        (void)xSemaphoreGive(s_logMutex);
    }
}

void Metrics_PrintDivider(void)
{
    Metrics_Logf("============================================================\r\n");
}

void Metrics_PrintBanner(const char* title)
{
    Metrics_Logf("\r\n");
    Metrics_PrintDivider();
    Metrics_Logf("%s\r\n", title);
    Metrics_PrintDivider();
}

void Metrics_PrintCycleHeader(uint32_t sequence, int32_t input_value)
{
    Metrics_Logf("\r\n");
    Metrics_Logf("------------------------------------------------------------\r\n");
    Metrics_Logf("[ CYCLE %lu ]  input=%ld\r\n",
        (unsigned long)sequence,
        (long)input_value);
    Metrics_Logf("------------------------------------------------------------\r\n");
}

void Metrics_PrintCycleFooter(void)
{
    Metrics_Logf("------------------------------------------------------------\r\n");
}

void Metrics_RecordInjection(FaultScenario scenario, uint8_t target_replica, uint32_t sequence)
{
    if (s_metrics.injection_seen == pdTRUE)
    {
        return;
    }

    s_metrics.injection_seen = pdTRUE;
    s_metrics.injection_tick = xTaskGetTickCount();
    s_metrics.scenario = scenario;
    s_metrics.target_replica = target_replica;
    s_metrics.trigger_sequence = sequence;

    Metrics_PrintBanner("FAULT INJECTION EVENT");
    Metrics_Logf("Scenario        : %s\r\n", FaultInjector_GetScenarioName(scenario));
    Metrics_Logf("Target Replica  : Replica%u\r\n", (unsigned)target_replica);
    Metrics_Logf("Trigger Seq     : %lu\r\n", (unsigned long)sequence);
    Metrics_Logf("Injection Time  : %lu ms\r\n",
        (unsigned long)TicksToMs(s_metrics.injection_tick));
    Metrics_PrintDivider();
}

void Metrics_RecordDetection(const char* source)
{
    TickType_t delta;

    if ((s_metrics.injection_seen == pdFALSE) || (s_metrics.detection_seen == pdTRUE))
    {
        return;
    }

    s_metrics.detection_seen = pdTRUE;
    s_metrics.detection_tick = xTaskGetTickCount();
    (void)snprintf(s_metrics.detection_source, sizeof(s_metrics.detection_source), "%s", source);

    delta = s_metrics.detection_tick - s_metrics.injection_tick;

    Metrics_PrintBanner("FAULT DETECTION");
    Metrics_Logf("Detection Source: %s\r\n", s_metrics.detection_source);
    Metrics_Logf("Latency         : %lu ms\r\n", (unsigned long)TicksToMs(delta));
    Metrics_PrintDivider();
}

void Metrics_RecordMasking(const char* source)
{
    if (s_metrics.masking_seen == pdTRUE)
    {
        return;
    }

    s_metrics.masking_seen = pdTRUE;
    (void)snprintf(s_metrics.masking_source, sizeof(s_metrics.masking_source), "%s", source);

    Metrics_PrintBanner("FAULT MASKING");
    Metrics_Logf("Masking Method  : %s\r\n", s_metrics.masking_source);
    Metrics_PrintDivider();

    Metrics_PrintSummary();
}

void Metrics_RecordRecovery(const char* source)
{
    TickType_t delta;

    if ((s_metrics.detection_seen == pdFALSE) || (s_metrics.recovery_seen == pdTRUE))
    {
        return;
    }

    s_metrics.recovery_seen = pdTRUE;
    s_metrics.recovery_tick = xTaskGetTickCount();
    (void)snprintf(s_metrics.recovery_source, sizeof(s_metrics.recovery_source), "%s", source);

    delta = s_metrics.recovery_tick - s_metrics.detection_tick;

    Metrics_PrintBanner("FAULT RECOVERY");
    Metrics_Logf("Recovery Source : %s\r\n", s_metrics.recovery_source);
    Metrics_Logf("Recovery Time   : %lu ms\r\n", (unsigned long)TicksToMs(delta));
    Metrics_PrintDivider();

    Metrics_PrintSummary();
}

void Metrics_PrintSummary(void)
{
    Metrics_PrintBanner("RUN SUMMARY");

    Metrics_Logf("Scenario        : %s\r\n", FaultInjector_GetScenarioName(s_metrics.scenario));
    Metrics_Logf("Target Replica  : Replica%u\r\n", (unsigned)s_metrics.target_replica);
    Metrics_Logf("Trigger Seq     : %lu\r\n", (unsigned long)s_metrics.trigger_sequence);

    if (s_metrics.injection_seen == pdTRUE)
    {
        Metrics_Logf("Injection Time  : %lu ms\r\n",
            (unsigned long)TicksToMs(s_metrics.injection_tick));
    }

    if (s_metrics.detection_seen == pdTRUE)
    {
        Metrics_Logf("Detection Src   : %s\r\n", s_metrics.detection_source);
        Metrics_Logf("Detection Delay : %lu ms\r\n",
            (unsigned long)TicksToMs(s_metrics.detection_tick - s_metrics.injection_tick));
    }

    if (s_metrics.masking_seen == pdTRUE)
    {
        Metrics_Logf("Masking         : %s\r\n", s_metrics.masking_source);
    }

    if (s_metrics.recovery_seen == pdTRUE)
    {
        Metrics_Logf("Recovery Src    : %s\r\n", s_metrics.recovery_source);
        Metrics_Logf("Recovery Time   : %lu ms\r\n",
            (unsigned long)TicksToMs(s_metrics.recovery_tick - s_metrics.detection_tick));
    }

    Metrics_PrintDivider();
}