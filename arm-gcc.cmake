# ============================================================================
# arm-gcc.cmake - ARM 交叉编译工具链配置
# ============================================================================
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# 工具链路径 (可根据实际安装位置修改)
set(TOOLCHAIN_ROOT "C:/Program Files (x86)/GNU Tools ARM Embedded/5.4 2016q3/bin")
set(CMAKE_C_COMPILER   ${TOOLCHAIN_ROOT}/arm-none-eabi-gcc.exe)
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_ROOT}/arm-none-eabi-gcc.exe)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_ROOT}/arm-none-eabi-g++.exe)
set(CMAKE_OBJCOPY      ${TOOLCHAIN_ROOT}/arm-none-eabi-objcopy.exe)
set(CMAKE_SIZE         ${TOOLCHAIN_ROOT}/arm-none-eabi-size.exe)

# 关键：防止 CMake 添加 Windows 平台链接器参数
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# 禁用默认的 C++ 编译器检测 (本项目仅使用 C)
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_CXX_COMPILER_WORKS 1)