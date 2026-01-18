# PLCOpen Runtime with Python Scripting

嵌入式PLCOpen运行时环境，使用C11实现核心功能块，支持Python脚本调用。

## 特性

- **PLCOpen功能块**: PID控制器、一阶惯性(PT1)等标准功能块
- **Python脚本支持**: 通过嵌入式CPython解释器调用功能块
- **跨平台开发**: 支持Windows、macOS、Linux开发环境
- **远程调试**: 支持VSCode远程调试Python脚本
- **Docker开发环境**: 提供统一的开发环境
- **ARM Cortex-M4**: 支持ARM目标架构交叉编译

## 快速开始

### 前置要求

- Docker & Docker Compose
- Python 3.11+
- CMake 3.16+
- Git Bash (Windows) 或终端 (macOS/Linux)

### 开发环境启动

```bash
# 构建并启动Docker容器
docker-compose up --build

# 或者在后台运行
docker-compose up -d --build
```

### 远程调试

1. 启动Docker容器
2. 在VSCode中打开项目
3. 按F5附加调试器到容器

## 项目结构

```
plcopen-runtime-py/
├── src/
│   ├── core/           # 核心框架
│   ├── blocks/         # 功能块实现
│   └── python/         # Python集成
├── scripts/            # Python脚本目录
├── tests/              # 测试代码
└── toolchain/          # 交叉编译工具链
```

## Python脚本约定

脚本放置在 `scripts/` 目录，命名格式：`[优先级]_[名称].py`

示例：
- `01_main_control.py` - 主控制逻辑
- `02_data_logger.py` - 数据记录

## 许可证

MIT License
