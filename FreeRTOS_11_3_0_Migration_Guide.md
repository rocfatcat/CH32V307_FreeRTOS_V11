# CH32V307 FreeRTOS 10.4.6 -> 11.3.0 移植指南 (針對 PFIC 優化版)

本指南專為 CH32V307 (QingKe V4F 核心) 設計。由於該核心使用了 **PFIC (快速可編程中斷控制器)**，移植過程與標準 RISC-V 截然不同。

## 核心技術背景：PFIC 與標準 RISC-V 的差異
1. **中斷控制器：** 不使用 CLINT，使用 PFIC。
2. **任務切換 (Yield)：** 透過觸發 PFIC 的 `Software_IRQn` (SWI) 實現，而非標準的 `msoftware` 中斷。
3. **系統心跳 (Tick)：** 使用 WCH 自定義的 `SysTick` 暫存器。
4. **硬體壓棧 (HSP)：** V4F 支援中斷時硬體自動保存暫存器，但 FreeRTOS 的任務切換需要手動管理堆疊，這部分在 `portASM.S` 中處理。

---

## 階段 1：檔案結構替換 (嚴格執行)
**注意：** 絕對不能直接把 FreeRTOS 11.3.0 的 `portable/GCC/RISC-V` 全部覆蓋過去，因為那邊是給標準 CLINT 使用的。

### 步驟：
1. **保留舊有的 `portable`：** 保留 `CH32_FreeRTOS_Core_10.4.6/FreeRTOS/portable` 資料夾。
2. **更新核心組件：** 從 `FreeRTOS_11.3.0` 複製以下檔案到專案中：
   - `tasks.c`, `list.c`, `queue.c`, `timers.c`, `event_groups.c`, `stream_buffer.c`
3. **更新標頭檔：** 複製 `FreeRTOS_11.3.0/include/*.h` 到專案的 `include` 目錄。

### 如何驗證：
* **編譯檢查：** 確保編譯器能找到新版 `task.h`，但會報出 `port.c` 相關的錯誤。

---

## 階段 2：PFIC 關鍵代碼適配
我們需要修改 `port.c` 和 `portmacro.h` 以符合 V11 的函數簽名。

### 步驟：
1. **修改 `portmacro.h` 中的中斷屏蔽：**
   CH32V307 的 `mstatus` 屏蔽位與標準不同。
   ```c
   /* WCH 特有的屏蔽方式 */
   #define portDISABLE_INTERRUPTS()    __asm volatile( "csrw mstatus,%0" ::"r"(0x7800) )
   #define portENABLE_INTERRUPTS()     __asm volatile( "csrw mstatus,%0" ::"r"(0x7888) )
   ```
2. **確認軟體中斷觸發任務切換：**
   ```c
   #define portYIELD()   NVIC_SetPendingIRQ(Software_IRQn)
   ```

### 如何驗證：
* **手動觸發測試：** 在 `main()` 中呼叫 `portYIELD()`。
* **預期結果：** 程式碼應該跳轉到 `Software_Handler`（定義在啟動檔或 `portASM.S` 中）。

---

## 階段 3：PFIC 硬體壓棧與向量模式配置
CH32V307 必須運行在 **向量模式 (Vector Mode)** 下，FreeRTOS 才能正確運作。

### 步驟：
1. **檢查 `mtvec` 配置：**
   在 `xPortStartScheduler` 函數中，確認 `mtvec` 的最後兩位是 `11`（表示向量模式）。
2. **中斷函數宣告：**
   確保 `SysTick_Handler` 使用了 WCH 特有的屬性：
   ```c
   void SysTick_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
   ```

### 如何驗證：
* **Debug 查看：** 在啟動後查看 `mtvec` 暫存器的值。
* **現象：** 如果值不以 `3` 結尾（例如 `0x00000003`），任務切換會導致 HardFault。

---

## 階段 4：驗證階段 - SWI 與任務切換
這是最重要的一步，確保 PFIC 的軟體中斷能正確驅動 RTOS 切換。

### 測試程式碼：
```c
void vTask1(void *pv) {
    for(;;) {
        printf("Task 1 Running\r\n");
        vTaskDelay(100);
    }
}

void vTask2(void *pv) {
    for(;;) {
        printf("Task 2 Running\r\n");
        vTaskDelay(100);
    }
}
```

### 如何驗證：
1. **觀察序列埠：** 是否交替出現 Task 1 與 Task 2？
2. **驗證 PFIC 優先級：** 確保 `Software_IRQn` 的優先級被設置為最低（通常是 `0xf0`），否則會導致中斷嵌套錯誤。

---

## 階段 5：核心穩定性測試 (V11 新特性)
驗證 FreeRTOS V11 的核心功能。

### 測試步驟：
1. 啟用 `configASSERT` 並故意在任務中呼叫一個會失敗的 `xQueueSemaphoreTake`。
2. **驗證點：** 是否能正確進入 `configASSERT` 指出的檔案行號？這能確保異常處理流程在 PFIC 下依然有效。
