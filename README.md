# STM32 PWM Hardware-in-the-Loop (HIL) Auto-Tester

# STM32 PWM 硬件在环(HIL)高精度自动测试与测量机理剖析平台

[English](#english) | [简体中文](#chinese)

## 🇨🇳 简体中文

### 📖 项目简介

本项目是一个基于 STM32F401 的 **PWM 硬件在环（Hardware-in-the-Loop, HIL）自动测试与数据分析平台**。 本项目最大的意义不在于“产生和捕获 PWM 波形”，而在于**提供了一个极佳的仪器仪表测量问题研究模型**。通过高精度（如 0.01% 步长）的半自动遍历与扫频测试，平台完美揭示了数字系统在极限边缘工作时的物理限制与误差放大效应。

### 🛠️ 开发环境与依赖

要完全运行本项目并进行数据可视化分析，需要以下软硬件环境支持：

#### 🔧 硬件平台

- **核心控制板**: STM32F401 最小系统板 (主频配置为 84MHz)
- **显示模块**: 0.96寸 I2C OLED 屏幕 (可选，用于实时监控测试进度)
- **测试连接**: 杜邦线 (用于短接发送端 PB4 与 捕获端 PB3)
- **通信线路**: Type-C / Micro-USB 数据线 (负责供电与 USB CDC 虚拟串口通信)

#### 💻 软件工具链

- **下位机开发 (C 语言)**:
   - **STM32CubeMX**: 用于生成底层外设 (TIM, USB, I2C) 的初始化代码。
   - **Keil MDK-ARM (v5.3+)**: 用于编译下位机 C 语言工程并烧录固件。
- **上位机开发 (Python)**:
   - **Python 3.8+**: 运行自动化交互与数据绘图脚本。
   - **Python 依赖库**: 需通过 pip 安装 `pyserial`, `pandas`, `numpy`, `matplotlib`。

### 🔬 仪器仪表测量核心问题诠释

在使用高精度（1%、0.1%、0.01%）步进试探物理极限时，本系统直观地呈现了以下三大经典仪器仪表测量难题：

#### 1. 底层数字量化截断与“锯齿状”误差

- **现象**：当以上位机 0.01% 的超高精度步长要求单片机输出占空比时，绝对误差数据并没有随机散布，而是呈现出极其规律的、平行倾斜向下的“锯齿状色带”。
- **机理诠释**：这是 C 语言浮点运算向硬件寄存器妥协的完美具象化。PWM 的脉宽由捕获比较寄存器（CCR）决定，由于 CCR 只能存储整数，浮点数的小数部分被强制丢弃。设定值在缓慢增加，但物理波形卡在当前整数对应的脉宽不变，导致误差线性爬坡；直到浮点累加跨过下一个整数阈值，发生进位，物理波形跟上，误差瞬间跌落为零。**每一道锯齿的落差，精确代表了底层定时器的 1 个机器计数值 (Tick)。**

#### 2. 相对误差在极值边缘的“数学奇点”陷阱

- **现象**：当测试占空比逼近 0%（如 0.01%）时，频率和绝对误差依然保持在极低水平，但“相对误差”却发生了灾难性的指数级爆发（飙升至 106% 级别）。
- **机理诠释**：在仪器仪表学中，相对误差公式为 δ=Dset​∣ΔD∣​。当目标设定值 Dset​ 无限趋近于 0 时，极微小的物理测量扰动 ΔD 会被分母无限放大。这印证了测量学的一个重要准则：**在极小值域附近测试时，相对误差将失去评价意义，必须以绝对物理误差作为唯一研判标准。**

#### 3. 物理带宽限制与极窄脉冲“吞噬”效应

- **现象**：在高达 84kHz 的频率下测试 0.1% 的占空比时，无论软件算法多么精确，输入捕获端必定发生“超时/丢包”报错。
- **机理诠释**：暴露出硬件电路的物理带宽上限。在该条件下，对应的高低电平持续时间仅约 11.9ns。如此短暂的瞬态脉冲，极易被单片机 IO 引脚的寄生电容、走线电感以及内部施密特触发器当作“高频毛刺”给硬件滤除。它证明了**“理论数字分辨率”永远大于“实际物理可测分辨率”**。

### 🚀 高精度半自动测量工作流示例

系统融合了 **Human-in-the-loop (人机交互反馈)** 的设计思想。以下是一次典型的高精度探寻工作流：

#### 阶段一：向 0 逼近的频率扫描 (找寻稳定极限 Fmax)

上位机 Python 脚本下发起始极高频指令，固定 50% 占空比，单片机开始以指定步长降频试探，直至捕获结果落在容差范围内。

```
>>> 开始频率遍历 (向0逼近) <<<
[设定起点] 40000 Hz, 占空比: 50.00 %, 测量精度: 1.000 %, 降频步长: 1000 Hz

[扫频试探] 设定:F=8000Hz, D=50.00% -> 捕获:F=8001Hz, D=49.99% | 判定:[XX] (超差)
[扫频试探] 设定:F=7000Hz, D=50.00% -> 捕获:F=7001Hz, D=49.99% | 判定:[XX] (超差)
[扫频试探] 设定:F=6000Hz, D=50.00% -> 捕获:F=6000Hz, D=49.99% | 判定:[OK] (进入稳定区)
[扫频试探] 设定:F=5000Hz, D=50.00% -> 捕获:F=5000Hz, D=49.99% | 判定:[OK] (持续稳定)

>>> 系统提示: 请锁定临界最高频率 6000Hz，并发送边界扫宽指令。
```

#### 阶段二：边缘向中心的占空比边界逼近 (探明可用区间)

用户在上位机输入上一轮测得的极限频率 `6000`，系统开始在极限频率下，分别从 0% 和 100% 两端向 50% 中心逼近扫描。

```
>>> 开始占空比边界遍历 (固定极端频率 6000 Hz) <<<
[测量精度设置] 1.000 %

[扫下限] 设定:F=6000Hz, D=0.10% -> 捕获: [硬件超时超时, 无跳变沿] | 判定:[XX]
[扫下限] 设定:F=6000Hz, D=1.00% -> 捕获: F=6000Hz, D=0.98% | 判定:[OK] (找到可靠下限!)

[扫上限] 设定:F=6000Hz, D=99.90% -> 捕获: [硬件超时超时, 无跳变沿] | 判定:[XX]
[扫上限] 设定:F=6000Hz, D=99.00% -> 捕获: F=6000Hz, D=98.99% | 判定:[OK] (找到可靠上限!)

>>> 自动测试结束 <<<
最终测定系统在 6000Hz 的恶劣工况下，基于 1% 精度的安全发收死区为: 1.00% ~ 99.00%
```

### 🗂️ 工程目录结构

```
├── App/                      # 核心用户驱动代码区
│   ├── app_system.c/h        # 核心状态机大管家 (解析指令、半自动扫频调度)
│   ├── bsp_pwm.c/h           # PWM 波形发生底层驱动 (TIM3)
│   ├── bsp_pwm_in.c/h        # PWM 硬件捕获底层驱动 (TIM2)
│   └── bsp_usb.c/h           # USB CDC 虚拟串口非阻塞收发解析模块
├── Core/ & MDK-ARM/          # STM32CubeMX 生成的基础工程与 Keil 编译目录
└── serial.py                 # 上位机 Python 自动化打点与解析交互脚本
```

### 🔌 引脚接线图

| 单片机引脚 | 外设 / 功能 | 接线备注 |
| --- | --- | --- |
| **PB4** | PWM 信号输出端 (TIM3_CH1) | ⚠️ **测试时必须用短接线将 PB4 连至 PB3** |
| **PB3** | PWM 输入捕获端 (TIM2_CH2) | 读取 PB4 发出的物理波形 |
| **PA11/PA12** | USB D- / USB D+ | 虚拟串口通信线，直连电脑 |

## 🇬🇧 English

### 📖 Introduction

This project is a **PWM Hardware-in-the-Loop (HIL) Auto-Tester** based on STM32F401. Its core value is providing an excellent model for **instrumentation measurement methodology**. By deploying high-precision (e.g., 0.01% steps) semi-automatic frequency and duty-cycle scanning, the platform visualizes the physical limitations and error amplification effects inherent in digital systems working at extreme boundaries.

### 🛠️ Development Environment

To fully compile and run this project including the data visualization, the following hardware and software tools are required:

#### 🔧 Hardware

- **MCU Board**: STM32F401 Development Board (Clock configured at 84MHz)
- **Display**: 0.96" I2C OLED Screen (Optional, for real-time status monitoring)
- **Testing Link**: Dupont wires (Short-circuiting the output pin PB4 with the capture pin PB3)
- **Communication**: Type-C / Micro-USB cable (Provides power and USB CDC virtual serial communication)

#### 💻 Software & Toolchain

- **Firmware Development (C)**:
   - **STM32CubeMX**: Used to generate initialization code for peripherals (TIM, USB, I2C).
   - **Keil MDK-ARM (v5.3+)**: IDE to compile the C project and flash the firmware.
- **Host Application (Python)**:
   - **Python 3.8+**: To run automation and plotting scripts.
   - **Dependencies**: Require `pyserial`, `pandas`, `numpy`, and `matplotlib` (install via `pip`).

### 🔬 Deep Analysis of Instrumentation Problems

The system elegantly demonstrates three classic instrumentation challenges:

1. **Digital Quantization & Sawtooth Error:** When stepping at a 0.01% resolution, float-to-integer conversion for the timer's Capture/Compare Register (CCR) creates distinct "sawtooth" absolute error bands. Each drop in the sawtooth perfectly represents exactly 1 hardware clock tick.
2. **The "Singularity" Trap of Relative Error:** Near a 0% duty cycle, absolute error remains tiny, but relative error mathematically explodes towards infinity. This practically proves why relative error is invalid for extreme boundary measurements.
3. **Physical Bandwidth Limit:** At ultra-high frequencies (e.g., 84kHz), extreme duty cycles (like 0.1%) result in 11.9ns pulses. The IO pin's parasitic capacitance acts as an RC filter, swallowing the pulse completely, illustrating that theoretical resolution always exceeds physical testability.

### 🚀 Workflow Example

The system utilizes a **Human-in-the-Loop** design.

1. **Frequency Scanning:** The script commands the MCU to drop frequency iteratively from a theoretical max until the hardware successfully locks onto valid readings.
2. **Duty Cycle Boundary Seeking:** Locking the tested maximum frequency, the system scans inward from 0% and 100% towards 50%, until valid edge-capture responses are detected, scientifically mapping the system's operational dead-zones.

*(See Chinese section for detailed console interaction examples).*