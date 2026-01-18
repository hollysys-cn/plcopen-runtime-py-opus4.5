#!/usr/bin/env python3
"""
main_runner.py - 主运行脚本
负责初始化运行时并执行所有控制脚本
"""

import sys
import time
import importlib
import os
from pathlib import Path

# 添加构建目录到路径（用于导入plcopen模块）
build_dir = Path(__file__).parent.parent / "build"
if build_dir.exists():
    sys.path.insert(0, str(build_dir))

# 尝试导入plcopen C扩展模块
try:
    import plcopen
    print(f"PLCOpen module loaded: version {plcopen.__version__}")
    PLCOPEN_AVAILABLE = True
except ImportError as e:
    print(f"Warning: PLCOpen C extension not available: {e}")
    print("Running in simulation mode...")
    PLCOPEN_AVAILABLE = False

# 控制脚本列表（按优先级排序）
CONTROL_SCRIPTS = [
    "01_example_control",
]

def load_scripts():
    """加载所有控制脚本"""
    scripts = []
    scripts_dir = Path(__file__).parent
    
    for script_name in CONTROL_SCRIPTS:
        try:
            module = importlib.import_module(script_name)
            scripts.append({
                "name": script_name,
                "module": module,
                "execute": getattr(module, "execute", None),
                "init": getattr(module, "init", None),
            })
            print(f"Loaded script: {script_name}")
        except ImportError as e:
            print(f"Failed to load script {script_name}: {e}")
    
    return scripts

def main():
    """主循环"""
    print("\n=== PLCOpen Runtime Python Main Runner ===\n")
    
    # 加载脚本
    scripts = load_scripts()
    
    # 初始化脚本
    for script in scripts:
        if script["init"]:
            try:
                script["init"]()
                print(f"Initialized: {script['name']}")
            except Exception as e:
                print(f"Init error in {script['name']}: {e}")
    
    # 主循环参数
    dt = 0.01  # 10ms 周期
    cycle_count = 0
    max_cycles = 1000  # 测试运行1000个周期
    
    print(f"\nStarting main loop (dt={dt}s, max_cycles={max_cycles})...")
    print("-" * 50)
    
    try:
        while cycle_count < max_cycles:
            cycle_start = time.time()
            
            # 执行所有脚本
            for script in scripts:
                if script["execute"]:
                    try:
                        script["execute"](dt)
                    except Exception as e:
                        print(f"Execute error in {script['name']}: {e}")
            
            cycle_count += 1
            
            # 每100个周期打印状态
            if cycle_count % 100 == 0:
                print(f"Cycle {cycle_count} completed")
            
            # 等待剩余时间
            elapsed = time.time() - cycle_start
            if elapsed < dt:
                time.sleep(dt - elapsed)
    
    except KeyboardInterrupt:
        print("\nInterrupted by user")
    
    print("-" * 50)
    print(f"Main loop finished after {cycle_count} cycles")
    print("=== Runtime stopped ===")

if __name__ == "__main__":
    main()
