# CH32V307 FreeRTOS 11.3.0 移植詳細指南 (標準化架構版)

本指南記錄了如何依照 FreeRTOS 11.3.0 官方建議的架構，將 CH32V307 (QingKe V4F) 移植完成。

## 1. 專案目錄結構 (標準化)
為了符合官方規範並方便維護，我們採用了以下目錄層級：
```text
CH32V307_FreeRTOS_V11/
├── FreeRTOS/
│   ├── include/                # V11 官方標頭檔
│   └── portable/GCC/ch32v307-RISC-V/
│       ├── port.c              # 針對 PFIC 改寫的移植邏輯
│       ├── portASM.S           # 任務切換與啟動彙編
│       ├── portContext.h       # V11 引入的統一上下文管理
│       ├── portmacro.h         # 針對 V4F 特性定義的巨集
│       └── freertos_risc_v_chip_specific_extensions.h
├── Peripheral/                 # WCH StdPeriph Driver
├── Core/                       # RISC-V Core Files
└── User/                       # FreeRTOSConfig.h & main.c
```

## 2. 核心代碼適配細節

### 2.1 任務堆疊初始化 (`pxPortInitialiseStack`)
在 `port.c` 中我們實作了符合 `portContext.h` 預期的堆疊佈局：
*   **mepc (Offset 0)**: 設置為任務進入點。
*   **mstatus (Offset 1)**: 設置為 `0x1888` (MPIE=1)，確保任務啟動後中斷是開啟的。
*   **a0 (x10)**: 存放 `pvParameters`。
*   **ra (x1)**: 指向 `prvTaskExitError`。
*   **Critical Nesting (Offset 30)**: 初始化為 0。

### 2.2 任務退出保護 (`prvTaskExitError`)
由於 V11 核心函數的可見性限制，我們在 `port.c` 實作了本地版本：
```c
void prvTaskExitError( void ) {
    portDISABLE_INTERRUPTS();
    for( ;; ); // 若任務返回則卡死在此，方便除錯
}
```

### 2.3 PFIC 上下文切換邏輯
我們在 `portASM.S` 中利用 `portCONTEXT_SAVE` 和 `portCONTEXT_RESTORE` 巨集，配合 PFIC 的 `Software_Handler` 實現了極速的任務切換。

## 3. 構建系統 (CMake)
`toolchain.cmake` 已針對 MounRiver Studio 2 的 GCC 12 進行優化，使用 `riscv-wch-elf-` 前綴。

## 4. 驗證
*   **編譯**: `ninja` 產出 `.elf` 與 `.bin`。
*   **運行**: 燒錄後應能看到 `V11.3.0` 字樣且任務能正常調度。
