# RISC-V Toolchain for MounRiver Studio 2 (WCH-specific)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR riscv)

# 設置編譯器根目錄
set(BIN_PATH "C:/MounRiver/MounRiver_Studio2/resources/app/resources/win32/components/WCH/Toolchain/RISC-V Embedded GCC12/bin")

# WCH 專有的前綴: riscv-wch-elf-
set(CMAKE_C_COMPILER "${BIN_PATH}/riscv-wch-elf-gcc.exe" CACHE FILEPATH "C Compiler" FORCE)
set(CMAKE_ASM_COMPILER "${BIN_PATH}/riscv-wch-elf-gcc.exe" CACHE FILEPATH "ASM Compiler" FORCE)
set(CMAKE_OBJCOPY "${BIN_PATH}/riscv-wch-elf-objcopy.exe" CACHE FILEPATH "Objcopy" FORCE)
set(CMAKE_SIZE "${BIN_PATH}/riscv-wch-elf-size.exe" CACHE FILEPATH "Size" FORCE)

# 編譯選項 (針對 CH32V307 / QingKe V4F)
set(MCPU_FLAGS "-march=rv32imafc -mabi=ilp32f -msmall-data-limit=8 -mno-save-restore")
set(CMAKE_C_FLAGS "${MCPU_FLAGS} -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common" CACHE STRING "" FORCE)
set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp" CACHE STRING "" FORCE)
set(CMAKE_EXE_LINKER_FLAGS "${MCPU_FLAGS} -nostartfiles -Xlinker --gc-sections --specs=nano.specs --specs=nosys.specs" CACHE STRING "" FORCE)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
