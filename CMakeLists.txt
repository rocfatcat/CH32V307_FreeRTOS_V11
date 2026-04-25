cmake_minimum_required(VERSION 3.16)

project(CH32V307_FreeRTOS_V11 C ASM)

set(CMAKE_EXECUTABLE_SUFFIX ".elf")

# 設置目錄路徑
set(RTOS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS)
set(USER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/User)
set(STARTUP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Startup)
set(PORT_DIR ${RTOS_DIR}/portable/GCC/ch32v307-RISC-V)
set(PERIPH_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Peripheral)
set(CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Core)

# 包含目錄
include_directories(
    ${USER_DIR}
    ${RTOS_DIR}/include
    ${PORT_DIR}
    ${PERIPH_DIR}/inc
    ${CORE_DIR}
)

# 針對彙編器的額外包含路徑
set(CMAKE_ASM_FLAGS "${CMAKE_ASM_FLAGS} -I${PORT_DIR}")

# --- 精確選擇原始碼，避免 GLOB_RECURSE 抓到衝突檔案 ---

# 1. FreeRTOS 核心檔案 (tasks.c, list.c, queue.c 等)
file(GLOB KERNEL_SRC "${RTOS_DIR}/*.c")

# 2. 移植層檔案 (port.c)
file(GLOB PORT_SRC "${PORT_DIR}/*.c")

# 3. 記憶體管理 (預設使用 heap_4.c)
file(GLOB HEAP_SRC "${RTOS_DIR}/portable/MemMang/heap_4.c")

# 4. 彙編檔案 (精確選擇啟動檔)
set(ASM_SRC 
    "${STARTUP_DIR}/startup_ch32v30x_D8C.S" 
    "${PORT_DIR}/portASM.S"
)

# 5. 週邊驅動與使用者代碼
file(GLOB_RECURSE USER_SRC 
    "${USER_DIR}/*.c" 
    "${PERIPH_DIR}/src/*.c" 
    "${CORE_DIR}/*.c"
)

# 合併所有原始碼
set(SRC_FILES 
    ${KERNEL_SRC} 
    ${PORT_SRC} 
    ${HEAP_SRC} 
    ${ASM_SRC} 
    ${USER_SRC}
)

add_executable(${PROJECT_NAME} ${SRC_FILES})

# 連結檔設置
set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/Ld/Link.ld)
target_link_options(${PROJECT_NAME} PRIVATE -T ${LINKER_SCRIPT})

# 編譯後產出
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary ${PROJECT_NAME}${CMAKE_EXECUTABLE_SUFFIX} ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex ${PROJECT_NAME}${CMAKE_EXECUTABLE_SUFFIX} ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_SIZE} --format=berkeley ${PROJECT_NAME}${CMAKE_EXECUTABLE_SUFFIX}
    COMMENT "Generating binary/hex files and displaying size info"
)
