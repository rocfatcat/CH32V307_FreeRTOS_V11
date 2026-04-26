# CH32V307 FreeRTOS 11.3.0 移植詳細指南 (全方位技術手冊)

本指南完整紀錄了將 CH32V307 (QingKe V4F 核心) 從原廠 FreeRTOS 10.4.6 升級至 11.3.0 的過程，並針對 PFIC 硬體特性、手動堆疊管理與 11.3.0 現代架構進行了深度解析。

---

## 1. 環境與工具鏈
*   **目標晶片**: CH32V307 (RISC-V V4F 核心)
*   **FreeRTOS 版本**: 11.3.0
*   **編譯工具**: MounRiver Studio 2 (GCC 12.2.0)
*   **構建系統**: CMake 3.16+ & Ninja
*   **編譯器前綴**: `riscv-wch-elf-` (針對 WCH GCC 12 特化)

---

## 2. 專案目錄結構 (符合 V11 標準架構)
移植後的專案結構如下，我們依照 FreeRTOS 11.3.0 的規範建立了獨立的移植資料夾，實現了核心與硬體適配層的解耦：
```text
CH32V307_FreeRTOS_V11/
├── CMakeLists.txt              # 專案構建主定義
├── toolchain.cmake             # 編譯器路徑與參數定義
├── FreeRTOS/                   # FreeRTOS 11.3.0 核心原始碼
│   ├── include/                # V11 官方標頭檔
│   └── portable/GCC/ch32v307-RISC-V/
│       ├── port.c              # 針對 PFIC 改寫的 C 移植邏輯
│       ├── portASM.S           # 任務切換與啟動彙編 (使用 11.3.0 巨集)
│       ├── portContext.h       # V11 引入的統一上下文管理模板
│       ├── portmacro.h         # 針對 V4F 特性定義的硬體巨集
│       └── freertos_risc_v_chip_specific_extensions.h
├── Peripheral/                 # WCH 標準週邊驅動庫 (StdPeriph)
├── Core/                       # RISC-V 核心輔助檔案 (core_riscv.h 等)
├── Startup/                    # 啟動檔 (使用 startup_ch32v30x_D8C.S)
├── Ld/                         # 連結腳本 (Link.ld)
└── User/                       # 使用者代碼 (main.c, FreeRTOSConfig.h, debug.h)
```

---

## 3. PFIC (快速可編程中斷控制器) 深度解析

CH32V307 採用的 QingKe V4F 核心摒棄了標準 RISC-V 的 CLINT 模式，改用專有的 **PFIC**。以下是移植時必須考慮的技術細節：

### 3.1 硬體壓棧 (Hardware Stack Pushing, HSP)
*   **特性**：V4F 支援在進入中斷時，由硬體自動將部分暫存器壓入堆疊。
*   **RTOS 衝突**：RTOS 需要完整管理 32 個暫存器以進行 TCB 切換。
*   **適配**：我們在 `portDISABLE_INTERRUPTS` 中使用 `0x7800` 屏蔽位，告知硬體暫時關閉自動壓棧，改由軟體手動接管。

### 3.2 軟體中斷 (Software Interrupt, SWI)
*   **機制**：任務切換（Yield）不再透過 `ecall`，而是向 PFIC 申請掛起 `Software_IRQn`。
*   **優勢**：行為類似 ARM 的 PendSV，可設置為最低優先級，確保不會打斷緊急硬體中斷。

---

## 4. 詳細程式碼修改說明

### 4.1 `port.c`：核心邏輯適配
*   **臨界區嵌套**：變數 `uxCriticalNesting` 改為 `size_t`，初始化為 `0xaaaaaaaa` 以確保調度前中斷被安全屏蔽。
*   **堆疊初始化 (`pxPortInitialiseStack`)**：
    *   **mstatus**: 設置為 `0x1888` (MPIE=1)，確保任務切換後能正確開啟中斷。
    *   **a0 (x10)**: 存放傳入任務的參數 `pvParameters`。
    *   **ra (x1)**: 指向 `prvTaskExitError` 處理器。
*   **任務退出保護 (`prvTaskExitError`)**：在 `port.c` 實作本地版本，若任務意外返回將進入死迴圈並關閉中斷，方便除錯。

### 4.2 `portmacro.h`：PFIC 屏蔽位
*   **中斷控制**：
    *   `portDISABLE_INTERRUPTS()` -> `csrw mstatus, 0x7800` (關閉中斷並禁用硬體壓棧)
    *   `portENABLE_INTERRUPTS()` -> `csrw mstatus, 0x7888`
*   **Yield 觸發**：`#define portYIELD() NVIC_SetPendingIRQ(Software_IRQn)`

### 4.3 手動管理 TCB 堆疊與硬體壓棧 (HSP) 的衝突處理
RTOS 核心是 **TCB (Task Control Block)** 切換。當任務切換發生時，系統必須將當前「所有」32 個暫存器保存到該任務的專屬堆疊中。
*   **解決方案**：在任務切換中斷（SWI）中，我們強制讓 PFIC 進入「非硬體壓棧模式」，確保 `portCONTEXT_SAVE` 執行時，堆疊指標（SP）不會與硬體壓入的值重疊。
*   **堆疊幀佈局 (Stack Frame)**：共 31 個 words，從 Offset 30 (`uxCriticalNesting`) 延伸至 Offset 0 (`mepc`)。

### 4.4 技術特論：強制「非硬體壓棧模式」的必要性

在 `portmacro.h` 中，我們定義 `portDISABLE_INTERRUPTS` 為 `csrw mstatus, 0x7800`。這裡的 `0x7800` 是一個經過精心設計的數值，其背後的技術意義如下：

1.  **位元定義**：在 QingKe V4F 核心中，`mstatus` 的特定高位元被用來控制 **HSP (Hardware Stack Pushing)** 的開關。
2.  **為什麼要「強制」進入**：
    *   **硬體行為**：預設情況下，一旦發生中斷，硬體會在軟體介入前搶先將 `x1, x5-x7, x10-x17` 等暫存器壓入。
    *   **RTOS 困境**：如果硬體壓了一半，軟體又接著壓全部，堆疊內容會發生「重疊」與「污染」。RTOS 之後在恢復任務時，將無法區分哪些是硬體存的，哪些是軟體存的。
3.  **`0x7800` 的效果**：
    *   它同時關閉了全域中斷與中斷嵌套。
    *   最關鍵的是，它告知硬體控制器：「停止所有自動壓棧動作」。
    *   這使得 FreeRTOS 的 `portCONTEXT_SAVE` 可以在一個**完全確定的、乾淨的**堆疊指針位置開始工作，這對於維護 TCB 鏈表的正確性至關重要。

---

## 5. 技術深度探討：為什麼新版 portASM.S 差異如此之大？

### 5.1 核心邏輯「巨集化」 (Abstraction)
*   **11.3.0 版本** 引入了 `portContext.h`，將 30 多個暫存器的保存（Save）與恢復（Restore）邏輯封裝成巨集。
*   這使得 `portASM.S` 只需要呼叫 `portCONTEXT_SAVE`，不需要再寫冗長的暫存器操作指令，大幅提高了可讀性。

### 5.2 針對 PFIC 的精簡化
*   **舊版移植** 通常為了相容標準 RISC-V 包含大量分支判斷。
*   **新版移植** 完全針對 **PFIC**。任務切換（Yield）被視為一個標準硬體中斷（SWI），因此彙編邏輯變得極度精簡且高效。

---

## 6. 災難警示：若錯誤使用標準 RISC-V 移植的後果

若不使用此針對 PFIC 優化的版本而強行套用官方標準 RISC-V 移植，會引發：
1.  **心跳停擺**：標準版會讀取不存在的 `mtime` 暫存器，導致 `vTaskDelay` 永遠無法返回。
2.  **HardFault (ecall Trap)**：CH32 在向量模式下遇到 `ecall` 會拋出異常，若無對應處理器，系統會崩潰。
3.  **暫存器損壞**：硬體自動壓棧與軟體手動壓棧衝突，導致堆疊錯位與隨機重啟。

---

## 7. 驗證與構建
1.  **CMake 配置**：
    ```bash
    mkdir build && cd build
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE="../toolchain.cmake" ..
    ```
2.  **編譯**：執行 `ninja` 產出 `.elf` 與 `.bin` 檔案。
3.  **運行**：透過序列埠觀察 `tskKERNEL_VERSION_NUMBER` 應顯示為 `V11.3.0`。
