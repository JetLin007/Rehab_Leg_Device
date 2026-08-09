# ============================================================================
# CMakeLists.txt - 下肢康复设备 STM32F407 项目构建
# ============================================================================

# 1. 加载工具链
cmake_minimum_required(VERSION 3.18)
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_SOURCE_DIR}/arm-gcc.cmake)
include(${CMAKE_TOOLCHAIN_FILE})

# 2. 工程定义
project(Rehab_Leg_Device LANGUAGES C ASM)

# 3. 全局宏定义
add_compile_definitions(
    STM32F407xx
    USE_HAL_DRIVER
    USE_FULL_ASSERT
    ARM_MATH_CM4
)

# 4. C 标准
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 5. 编译选项
add_compile_options(
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
    -Wall -Wextra -Wpedantic
    -Wno-unused-parameter
    -Wno-missing-braces
    -ffunction-sections -fdata-sections
)

# Debug / Release 优化
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-O0 -g3 -gdwarf-4)
else()
    add_compile_options(-O2)
endif()

# 6. 链接选项
add_link_options(
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
    -T${CMAKE_SOURCE_DIR}/cube_mx/STM32F407ZGTX_FLASH.ld
    -Wl,--print-memory-usage
    -Wl,--gc-sections
    -specs=nosys.specs
    -specs=nano.specs
)

# 7. 头文件搜索路径
include_directories(
    # ----- CubeMX 生成的头文件 -----
    ${CMAKE_SOURCE_DIR}/cube_mx/Core/Inc
    ${CMAKE_SOURCE_DIR}/cube_mx/Drivers/STM32F4xx_HAL_Driver/Inc
    ${CMAKE_SOURCE_DIR}/cube_mx/Drivers/CMSIS/Include
    ${CMAKE_SOURCE_DIR}/cube_mx/Drivers/CMSIS/Device/ST/STM32F4xx/Include

    # ===== FreeRTOS + CMSIS-RTOS V1 (正确配置) =====
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/FreeRTOS/Source/include
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS   # <--- 这就是 cmsis_os.h 所在目录

    # ===== LWIP 核心 =====
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/include
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/include/lwip
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/include/netif

    # ===== LWIP 系统适配层 (arch/cc.h 在这里) =====
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/system
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/system/arch

    # ===== LWIP 用户应用 (ethernetif.c, lwipopts.h) =====
    ${CMAKE_SOURCE_DIR}/cube_mx/LWIP/App
    ${CMAKE_SOURCE_DIR}/cube_mx/LWIP/Target

    # ----- 业务代码头文件 (按模块组织) -----
    ${CMAKE_SOURCE_DIR}/inc
    ${CMAKE_SOURCE_DIR}/inc/app
    ${CMAKE_SOURCE_DIR}/inc/app/servo_modbus
    ${CMAKE_SOURCE_DIR}/inc/driver
    ${CMAKE_SOURCE_DIR}/inc/comm
    ${CMAKE_SOURCE_DIR}/inc/os
)

# ============================================================================
# 自动收集源文件
# ============================================================================

# 1. HAL 驱动库
file(GLOB HAL_SOURCES
    ${CMAKE_SOURCE_DIR}/cube_mx/Drivers/STM32F4xx_HAL_Driver/Src/*.c
)

# 2. CubeMX 核心代码 (Core/Src)
file(GLOB CUBE_CORE_SOURCES
    ${CMAKE_SOURCE_DIR}/cube_mx/Core/Src/*.c
)

# 3. FreeRTOS 内核
file(GLOB FREERTOS_SOURCES
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/FreeRTOS/Source/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/heap_4.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS/cmsis_os.c   # <--- V1 的源文件
)

# 4. LWIP 协议栈
file(GLOB_RECURSE LWIP_SOURCES
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/api/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/core/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/core/ipv4/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/netif/*.c
)

# 5. LWIP 用户适配层
# ===== LWIP 协议栈 =====
file(GLOB_RECURSE LWIP_SOURCES
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/api/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/core/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/core/ipv4/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/src/netif/*.c
)

# ===== LWIP 系统适配层 (sys_arch.c) =====
file(GLOB LWIP_SYSTEM_SOURCES
    ${CMAKE_SOURCE_DIR}/cube_mx/Middlewares/Third_Party/LwIP/system/OS/*.c
)

# ===== LWIP 用户应用层 =====
file(GLOB LWIP_APP_SOURCES
    ${CMAKE_SOURCE_DIR}/cube_mx/LWIP/App/*.c
    ${CMAKE_SOURCE_DIR}/cube_mx/LWIP/Target/*.c
)

# 6. 业务层源码 (自动扫描 src/ 下所有子目录)
file(GLOB_RECURSE APP_SOURCES
    ${CMAKE_SOURCE_DIR}/src/*.c
)

# 7. 启动文件
set(STARTUP_ASM ${CMAKE_SOURCE_DIR}/cube_mx/startup_stm32f407xx.s)

# ============================================================================
# 汇总所有源文件
# ============================================================================
set(ALL_SOURCES
    ${HAL_SOURCES}
    ${CUBE_CORE_SOURCES}
    ${FREERTOS_SOURCES}
    ${LWIP_SOURCES}
    ${LWIP_SYSTEM_SOURCES}
    ${LWIP_APP_SOURCES}
    ${APP_SOURCES}
    ${STARTUP_ASM}
)

# ============================================================================
# 生成可执行文件
# ============================================================================
add_executable(${PROJECT_NAME}.elf ${ALL_SOURCES})

# 链接数学库
target_link_libraries(${PROJECT_NAME}.elf -lm)

# ============================================================================
# 后处理：生成 BIN / HEX
# ============================================================================
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}.elf> ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${PROJECT_NAME}.elf> ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}.elf>
    COMMENT "生成 BIN/HEX 固件，统计内存占用"
)

# ============================================================================
# OpenOCD 一键烧录 (使用项目 scripts/stlink.cfg)
# ============================================================================
add_custom_target(flash
    COMMAND openocd
        -f ${CMAKE_SOURCE_DIR}/scripts/stlink.cfg
        -c "program ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.elf verify reset exit"
    DEPENDS ${PROJECT_NAME}.elf
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "烧录固件到 STM32F407"
)

# ============================================================================
# 打印构建信息
# ============================================================================
message(STATUS "========================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Binary Dir: ${CMAKE_BINARY_DIR}")
message(STATUS "========================================")