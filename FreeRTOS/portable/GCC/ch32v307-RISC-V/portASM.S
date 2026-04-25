/*
 * FreeRTOS Kernel V11.3.0
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * Modified for CH32V307 (QingKe V4F) with PFIC support.
 */

#include "portContext.h"

.global xPortStartFirstTask
.global Software_Handler
.global uxCriticalNesting
.global pxCurrentTCB
.global vTaskSwitchContext
.global xISRStackTop

/*-----------------------------------------------------------*/

.align 8
Software_Handler:
    /* CH32V307 (V4F) Context Switch. 
       PFIC 觸發此中斷來進行 Yield。 */
    
    portCONTEXT_SAVE

    /* 處理臨界區嵌套 */
    la t0, uxCriticalNesting
    lw t1, 0(t0)
    addi sp, sp, -portWORD_SIZE
    sw t1, 0(sp)

    /* 切換 TCB */
    la t0, pxCurrentTCB
    lw t1, 0(t0)
    sw sp, 0(t1)

    jal vTaskSwitchContext

    la t0, pxCurrentTCB
    lw t1, 0(t0)
    lw sp, 0(t1)

    /* 恢復臨界區嵌套 */
    la t0, uxCriticalNesting
    lw t1, 0(sp)
    sw t1, 0(t0)
    addi sp, sp, portWORD_SIZE

    portCONTEXT_RESTORE
    mret

/*-----------------------------------------------------------*/

.align 8
xPortStartFirstTask:
    /* 初始化中斷堆疊暫存器 mscratch */
    la t0, xISRStackTop
    lw t0, 0(t0)
    csrw mscratch, t0

    /* 獲取第一個任務的堆疊 */
    la t0, pxCurrentTCB
    lw t1, 0(t0)
    lw sp, 0(t1)

    /* 恢復第一個任務的臨界區 (預設為 0) */
    la t0, uxCriticalNesting
    lw t1, 0(sp)
    sw t1, 0(t0)
    addi sp, sp, portWORD_SIZE

    portCONTEXT_RESTORE
    mret

/*-----------------------------------------------------------*/
