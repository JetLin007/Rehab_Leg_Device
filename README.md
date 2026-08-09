# 下肢康复机器人

#### 介绍
下肢康复

#### 软件架构
```text
软件架构说明
Rehab_Leg_Device/
├── .vscode/                # VSCode配置文件（launch.json、settings.json、c_cpp_properties.json）
├── cube_mx/                # CubeMX独立工程，存放芯片自动生成底层代码
│   ├── Core/
│   │   ├── Inc/            # CubeMX自动生成内核头文件
│   │   └── Src/            # CubeMX自动生成内核源文件
│   │       ├── freertos.c  # FreeRTOS系统底层初始化
│   │       ├── main.c      # CubeMX自动生成主函数入口
│   │       └── 其他底层外设文件
│   ├── Drivers/            # STM32 HAL标准库驱动
│   ├── LWIP/               # 以太网TCP/IP协议栈
│   ├── Middlewares/        # 中间件（FreeRTOS等）
│   ├── .cproject
│   ├── .cproject.bak
│   ├── .mxproject
│   ├── .project
│   ├── .project.bak
│   ├── rehab_f4.ioc        # STM32芯片引脚、外设配置文件
│   ├── Makefile
│   ├── startup_stm32f407xx.s  # 芯片启动汇编文件
│   ├── STM32F407ZGTX_FLASH.ld # Flash链接脚本
│   └── STM32F407ZGTX_RAM.ld   # RAM链接脚本
├── src/                    # 业务逻辑上层代码（核心应用开发区）
│   ├── app/                # 应用层：康复逻辑、电机轨迹、安全保护
│   │   ├── servo_modbus/   # YZ-AIM伺服Modbus-RTU主站驱动
│   │   ├── rehab_mode.c    # 被动康复/主动助力模式逻辑
│   │   ├── safety_task.c   # 急停、限位故障检测
│   │   └── data_upload.c   # 整机数据结构体定义
│   ├── comm/               # 通信层
│   │   ├── modbus_tcp.c    # LWIP ModbusTCP从站（对接中控网线）
│   │   └── uart_debug.c    # USART2调试打印
│   ├── driver/             # 业务层硬件封装（封装CubeMX HAL接口）
│   │   ├── eth_driver.c
│   │   ├── rs485_driver.c
│   │   └── gpio_safety.c
│   └── os/                 # FreeRTOS业务任务扩展、钩子函数
│       ├── task_def.c      # 业务任务声明、优先级分配
│       └── freertos_hook.c # RTOS自定义钩子函数
├── inc/                    # 业务代码头文件，与src目录一一对应
│   ├── app/
│   ├── comm/
│   ├── driver/
│   └── os/
├── scripts/                # 编译、下载、调试脚本、OpenOCD配置
│   ├── stlink.cfg          # OpenOCD ST-Link调试配置
│   └── flash.jlink         # JLink一键下载脚本
├── CMakeLists.txt          # 项目主构建脚本
├── CMakePresets.json       # VSCode CMake编译预设（Debug/Release）
└── README.md               # 项目说明、硬件接线、编译调试流程

# 整体开发栈说明
1. 编辑器：VS Code
2. 编译工具链：ARM GNU Toolchain（arm-none-eabi-gcc）
3. 工程构建：CMake + Ninja（替代 Keil，跨平台 Windows/Linux）
4. 外设配置：STM32CubeMX（生成 LL/HAL 底层代码，独立导出 CubeMX 代码到工程）
5. 调试：OpenOCD + ST-Link 下载调试，VSCode Cortex-Debug 插件
6. RTOS：FreeRTOS V10（CubeMX 自动生成）
7. 网络协议：LWIP2.1.2（ETH LAN8720）+ ModbusTCP
8. 电机驱动：Modbus-RTU Master（控制 5 台 YZ-AIM 一体化伺服）
9. 通信：ETH 网线 TCP 与中控交互、USART6 485 伺服总线、USART2 调试串口
