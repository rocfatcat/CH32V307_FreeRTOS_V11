/*
 * FreeRTOS Kernel V11.3.0
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * Modified for CH32V307 (QingKe V4F) with PFIC support.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "portmacro.h"

/* Standard includes. */
#include "string.h"

/* 實作任務意外退出時的錯誤處理函數 */
void prvTaskExitError( void )
{
    /* 如果程式執行到這裡，代表某個任務沒有呼叫 vTaskDelete() 就結束了。
       在除錯模式下，這裡應該觸發一個斷點。 */
    portDISABLE_INTERRUPTS();
    for( ;; );
}

/* Check if the user wants to override the initial return address. */
#ifdef configTASK_RETURN_ADDRESS
    #define portTASK_RETURN_ADDRESS    configTASK_RETURN_ADDRESS
#else
    #define portTASK_RETURN_ADDRESS    prvTaskExitError
#endif

/* The stack used by interrupt service routines. */
#ifdef configISR_STACK_SIZE_WORDS
    static __attribute__( ( aligned( 16 ) ) ) StackType_t xISRStack[ configISR_STACK_SIZE_WORDS ] = { 0 };
    const StackType_t xISRStackTop = ( StackType_t ) &( xISRStack[ configISR_STACK_SIZE_WORDS & ~portBYTE_ALIGNMENT_MASK ] );
    #define portISR_STACK_FILL_BYTE    0xee
#else
    extern const uint32_t __freertos_irq_stack_top[];
    const StackType_t xISRStackTop = ( StackType_t ) __freertos_irq_stack_top;
#endif

/* Critical nesting count. */
size_t uxCriticalNesting = ( size_t ) 0xaaaaaaaa;

/*-----------------------------------------------------------*/

StackType_t * pxPortInitialiseStack( StackType_t * pxTopOfStack,
                                    TaskFunction_t pxCode,
                                    void * pvParameters )
{
    /* 模擬上下文切換後的堆疊內容 */
    pxTopOfStack--;
    *pxTopOfStack = ( StackType_t ) 0;                      /* Offset 30: uxCriticalNesting */

    /* 保存 x31 down to x16 */
    pxTopOfStack -= 16; 
    
    /* a0 (x10) 存放參數 */
    pxTopOfStack -= 6;                                      /* 跳過 x15 down to x11 */
    *pxTopOfStack = ( StackType_t ) pvParameters;           /* Offset 8: a0 (x10) */
    
    /* 跳過 x9 down to x5 */
    pxTopOfStack -= 5;
    
    /* ra (x1) 存放返回地址 */
    *pxTopOfStack = ( StackType_t ) portTASK_RETURN_ADDRESS; /* Offset 2: ra (x1) */

    pxTopOfStack--;
    *pxTopOfStack = ( StackType_t ) 0x1888;                  /* Offset 1: mstatus (MPIE=1, 開啟中斷) */
    
    pxTopOfStack--;
    *pxTopOfStack = ( StackType_t ) pxCode;                  /* Offset 0: mepc (任務進入點) */

    return pxTopOfStack;
}

/*-----------------------------------------------------------*/

void vPortSetupTimerInterrupt( void )
{
    /* set software is lowest priority */
    NVIC_SetPriority( Software_IRQn, 0xf0 );
    /* set systick is lowest priority */
    NVIC_SetPriority( SysTicK_IRQn, 0xf0 );

    SysTick->CTLR = 0;
    SysTick->SR = 0;
    SysTick->CNT = 0;
    SysTick->CMP = configCPU_CLOCK_HZ / configTICK_RATE_HZ;
    SysTick->CTLR = 0xf;
}

/*-----------------------------------------------------------*/

BaseType_t xPortStartScheduler( void )
{
    extern void xPortStartFirstTask( void );

    #if ( configASSERT_DEFINED == 1 )
    {
        volatile uint32_t mtvec = 0;
        __asm volatile ( "csrr %0, mtvec" : "=r" ( mtvec ) );
        configASSERT( ( mtvec & 0x03UL ) == 0x3 );
        configASSERT( ( xISRStackTop & portBYTE_ALIGNMENT_MASK ) == 0 );
    }
    #endif

    vPortSetupTimerInterrupt();

    NVIC_EnableIRQ( SysTicK_IRQn );
    NVIC_EnableIRQ( Software_IRQn );

    uxCriticalNesting = 0;

    xPortStartFirstTask();

    return pdFAIL;
}

/*-----------------------------------------------------------*/

void vPortEndScheduler( void )
{
    for( ; ; );
}

/*-----------------------------------------------------------*/

void SysTick_Handler( void ) __attribute__( ( interrupt( "WCH-Interrupt-fast" ) ) );
void SysTick_Handler( void )
{
    GET_INT_SP();
    portDISABLE_INTERRUPTS();
    SysTick->SR = 0;

    if( xTaskIncrementTick() != pdFALSE )
    {
        portYIELD();
    }

    portENABLE_INTERRUPTS();
    FREE_INT_SP();
}

/*-----------------------------------------------------------*/

void vPortEnterCritical( void )
{
    portDISABLE_INTERRUPTS();
    uxCriticalNesting++;
}

/*-----------------------------------------------------------*/

void vPortExitCritical( void )
{
    configASSERT( uxCriticalNesting );
    uxCriticalNesting--;

    if( uxCriticalNesting == 0 )
    {
        portENABLE_INTERRUPTS();
    }
}
