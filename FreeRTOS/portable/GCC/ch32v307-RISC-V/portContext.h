/*
 * FreeRTOS Kernel V11.3.0
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * Modified for CH32V307 (QingKe V4F) with PFIC support.
 */

#ifndef PORTCONTEXT_H
#define PORTCONTEXT_H

#ifndef configENABLE_FPU
    #define configENABLE_FPU 0
#endif

#if __riscv_xlen == 32
    #define store_x          sw
    #define load_x           lw
    #define portWORD_SIZE    4
#else
    #error Only RV32 is supported in this specific port.
#endif

#include "freertos_risc_v_chip_specific_extensions.h"

#define portCONTEXT_SIZE               ( 31 * portWORD_SIZE )
#define portCRITICAL_NESTING_OFFSET    30

.extern pxCurrentTCB
.extern xISRStackTop
.extern uxCriticalNesting

/*-----------------------------------------------------------*/

.macro portCONTEXT_SAVE
    addi sp, sp, -portCONTEXT_SIZE
    store_x x1,  2  * portWORD_SIZE( sp )
    store_x x5,  3  * portWORD_SIZE( sp )
    store_x x6,  4  * portWORD_SIZE( sp )
    store_x x7,  5  * portWORD_SIZE( sp )
    store_x x8,  6  * portWORD_SIZE( sp )
    store_x x9,  7  * portWORD_SIZE( sp )
    store_x x10, 8  * portWORD_SIZE( sp )
    store_x x11, 9  * portWORD_SIZE( sp )
    store_x x12, 10 * portWORD_SIZE( sp )
    store_x x13, 11 * portWORD_SIZE( sp )
    store_x x14, 12 * portWORD_SIZE( sp )
    store_x x15, 13 * portWORD_SIZE( sp )
    store_x x16, 14 * portWORD_SIZE( sp )
    store_x x17, 15 * portWORD_SIZE( sp )
    store_x x18, 16 * portWORD_SIZE( sp )
    store_x x19, 17 * portWORD_SIZE( sp )
    store_x x20, 18 * portWORD_SIZE( sp )
    store_x x21, 19 * portWORD_SIZE( sp )
    store_x x22, 20 * portWORD_SIZE( sp )
    store_x x23, 21 * portWORD_SIZE( sp )
    store_x x24, 22 * portWORD_SIZE( sp )
    store_x x25, 23 * portWORD_SIZE( sp )
    store_x x26, 24 * portWORD_SIZE( sp )
    store_x x27, 25 * portWORD_SIZE( sp )
    store_x x28, 26 * portWORD_SIZE( sp )
    store_x x29, 27 * portWORD_SIZE( sp )
    store_x x30, 28 * portWORD_SIZE( sp )
    store_x x31, 29 * portWORD_SIZE( sp )

    /* 保存臨界區嵌套 */
    la t0, uxCriticalNesting
    lw t1, 0(t0)
    store_x t1, portCRITICAL_NESTING_OFFSET * portWORD_SIZE( sp )

    csrr t0, mstatus
    store_x t0, 1 * portWORD_SIZE( sp )
    
    csrr t0, mepc
    store_x t0, 0 * portWORD_SIZE( sp )

    portasmSAVE_ADDITIONAL_REGISTERS
.endm

/*-----------------------------------------------------------*/

.macro portCONTEXT_RESTORE
    /* 恢復額外暫存器 */
    portasmRESTORE_ADDITIONAL_REGISTERS

    /* 恢復 mstatus */
    load_x t0, 1 * portWORD_SIZE( sp )
    csrw mstatus, t0

    /* 恢復 mepc */
    load_x t0, 0 * portWORD_SIZE( sp )
    csrw mepc, t0

    /* 恢復臨界區嵌套 */
    load_x t1, portCRITICAL_NESTING_OFFSET * portWORD_SIZE( sp )
    la t0, uxCriticalNesting
    sw t1, 0(t0)

    load_x x1,  2  * portWORD_SIZE( sp )
    load_x x5,  3  * portWORD_SIZE( sp )
    load_x x6,  4  * portWORD_SIZE( sp )
    load_x x7,  5  * portWORD_SIZE( sp )
    load_x x8,  6  * portWORD_SIZE( sp )
    load_x x9,  7  * portWORD_SIZE( sp )
    load_x x10, 8  * portWORD_SIZE( sp )
    load_x x11, 9  * portWORD_SIZE( sp )
    load_x x12, 10 * portWORD_SIZE( sp )
    load_x x13, 11 * portWORD_SIZE( sp )
    load_x x14, 12 * portWORD_SIZE( sp )
    load_x x15, 13 * portWORD_SIZE( sp )
    load_x x16, 14 * portWORD_SIZE( sp )
    load_x x17, 15 * portWORD_SIZE( sp )
    load_x x18, 16 * portWORD_SIZE( sp )
    load_x x19, 17 * portWORD_SIZE( sp )
    load_x x20, 18 * portWORD_SIZE( sp )
    load_x x21, 19 * portWORD_SIZE( sp )
    load_x x22, 20 * portWORD_SIZE( sp )
    load_x x23, 21 * portWORD_SIZE( sp )
    load_x x24, 22 * portWORD_SIZE( sp )
    load_x x25, 23 * portWORD_SIZE( sp )
    load_x x26, 24 * portWORD_SIZE( sp )
    load_x x27, 25 * portWORD_SIZE( sp )
    load_x x28, 26 * portWORD_SIZE( sp )
    load_x x29, 27 * portWORD_SIZE( sp )
    load_x x30, 28 * portWORD_SIZE( sp )
    load_x x31, 29 * portWORD_SIZE( sp )
    
    addi sp, sp, portCONTEXT_SIZE
.endm

#endif /* PORTCONTEXT_H */
