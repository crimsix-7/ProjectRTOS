#include "FreeRTOS.h"
#include "task.h"

#include <stdio.h>
#include <stdint.h>

#define APP_IDLE_TASK_STACK_SIZE    256
#define APP_TIMER_TASK_STACK_SIZE   256

static StaticTask_t xIdleTaskTCB;
static StackType_t xIdleStack[APP_IDLE_TASK_STACK_SIZE];

static StaticTask_t xTimerTaskTCB;
static StackType_t xTimerStack[APP_TIMER_TASK_STACK_SIZE];

void vAssertCalled(unsigned long ulLine, const char* const pcFileName)
{
    taskDISABLE_INTERRUPTS();
    printf("\nASSERT: %s:%lu\n", pcFileName, ulLine);
    fflush(stdout);

    for (;;)
    {
    }
}

void vApplicationMallocFailedHook(void)
{
    printf("\nMalloc failed.\n");
    fflush(stdout);
    vAssertCalled(__LINE__, __FILE__);
}

void vApplicationDaemonTaskStartupHook(void)
{
}

void vApplicationIdleHook(void)
{
}

void vApplicationTickHook(void)
{
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char* pcTaskName)
{
    (void)xTask;

    printf("\nStack overflow in task: %s\n",
        (pcTaskName != NULL) ? pcTaskName : "unknown");
    fflush(stdout);

    vAssertCalled(__LINE__, __FILE__);
}

void vApplicationGetIdleTaskMemory(StaticTask_t** ppxIdleTaskTCBBuffer,
    StackType_t** ppxIdleTaskStackBuffer,
    uint32_t* pulIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = xIdleStack;
    *pulIdleTaskStackSize = APP_IDLE_TASK_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t** ppxTimerTaskTCBBuffer,
    StackType_t** ppxTimerTaskStackBuffer,
    uint32_t* pulTimerTaskStackSize)
{
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = xTimerStack;
    *pulTimerTaskStackSize = APP_TIMER_TASK_STACK_SIZE;
}
