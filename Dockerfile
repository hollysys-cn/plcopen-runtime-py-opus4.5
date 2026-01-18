# PLCOpen Runtime Development Environment
# 支持多平台开发 (Windows/macOS/Linux)

FROM python:3.11-slim-bookworm

# 注意: 如果国内镜像不可用，可以注释下面两行
# 使用阿里云镜像源（适用于中国大陆用户）
# RUN sed -i 's/deb.debian.org/mirrors.aliyun.com/g' /etc/apt/sources.list.d/debian.sources \
#     && sed -i 's/security.debian.org/mirrors.aliyun.com/g' /etc/apt/sources.list.d/debian.sources

# 安装开发工具
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    gdb \
    gdbserver \
    python3-dev \
    git \
    curl \
    && rm -rf /var/lib/apt/lists/*

# 设置pip使用清华镜像（可选）
# 如果网络问题，可以注释此行使用默认源
RUN pip config set global.index-url https://pypi.tuna.tsinghua.edu.cn/simple \
    && pip config set global.trusted-host pypi.tuna.tsinghua.edu.cn \
    || true

# 安装Python调试工具
RUN pip install --no-cache-dir \
    debugpy \
    pytest \
    numpy

# 创建工作目录
WORKDIR /app

# 设置环境变量
ENV PYTHONPATH=/app/build:/app/scripts
ENV PYTHONDONTWRITEBYTECODE=1
ENV PYTHONUNBUFFERED=1

# 暴露调试端口
EXPOSE 5678

# 创建必要的目录
RUN mkdir -p /app/build /app/scripts

# 默认命令 - 等待调试器连接
CMD ["python", "-m", "debugpy", "--listen", "0.0.0.0:5678", "--wait-for-client", "-c", "print('Debugger attached, ready to run scripts')"]
