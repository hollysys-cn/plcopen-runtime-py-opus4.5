#!/usr/bin/env python3
"""
01_example_control.py - 示例控制脚本
演示如何使用PLCOpen功能块进行控制

脚本命名规则：
- 文件名格式: [优先级]_[名称].py
- 优先级数字越小越先执行
- 必须提供 execute(dt) 函数
- 可选提供 init() 函数用于初始化
"""

import sys
import math

# 尝试导入plcopen模块
try:
    import plcopen
    PLCOPEN_AVAILABLE = True
except ImportError:
    PLCOPEN_AVAILABLE = False
    print("Warning: plcopen module not available, using simulation")

# 全局变量
pid_controller = None
pt1_filter = None
process_value = 0.0
setpoint = 100.0
cycle_count = 0

def init():
    """初始化功能块"""
    global pid_controller, pt1_filter
    
    if PLCOPEN_AVAILABLE:
        # 创建PID控制器
        pid_controller = plcopen.PID(
            Kp=2.0,
            Ki=0.5,
            Kd=0.1,
            out_min=0.0,
            out_max=100.0
        )
        pid_controller.setpoint = setpoint
        
        # 创建PT1滤波器
        pt1_filter = plcopen.PT1(
            gain=1.0,
            time_constant=0.2
        )
        
        print("PLCOpen function blocks initialized")
    else:
        print("Running in simulation mode (no function blocks)")

def execute(dt: float):
    """
    执行控制逻辑
    
    Args:
        dt: 时间步长（秒）
    """
    global process_value, cycle_count
    
    cycle_count += 1
    
    if PLCOPEN_AVAILABLE and pid_controller and pt1_filter:
        # 使用PLCOpen功能块
        
        # 模拟过程噪声
        noise = (math.sin(cycle_count * 0.1) * 0.5)
        measured_pv = process_value + noise
        
        # 执行PID控制
        control_output = pid_controller.execute(pv=measured_pv, dt=dt)
        
        # 滤波控制输出
        filtered_output = pt1_filter.execute(input=control_output, dt=dt)
        
        # 简单的一阶过程响应
        process_value += (filtered_output - process_value) * 0.05
        
        # 每100个周期打印状态
        if cycle_count % 100 == 0:
            print(f"[Control] Cycle={cycle_count}, SP={setpoint:.1f}, "
                  f"PV={process_value:.2f}, Output={control_output:.2f}, "
                  f"Error={pid_controller.error:.2f}")
    else:
        # 模拟模式
        process_value += (setpoint - process_value) * 0.01
        
        if cycle_count % 100 == 0:
            print(f"[Simulation] Cycle={cycle_count}, "
                  f"SP={setpoint:.1f}, PV={process_value:.2f}")

def set_setpoint(sp: float):
    """设置设定值"""
    global setpoint, pid_controller
    setpoint = sp
    if pid_controller:
        pid_controller.setpoint = sp

def get_status() -> dict:
    """获取控制器状态"""
    return {
        "cycle_count": cycle_count,
        "setpoint": setpoint,
        "process_value": process_value,
        "plcopen_available": PLCOPEN_AVAILABLE,
    }

# 可以在调试时直接运行此脚本
if __name__ == "__main__":
    print("Running example control script standalone...")
    init()
    
    for i in range(100):
        execute(0.01)
    
    print(f"\nFinal status: {get_status()}")
