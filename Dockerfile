# 使用 Ubuntu 作为基础镜像
FROM ubuntu:22.04

# 设置环境变量，避免交互式安装
ENV DEBIAN_FRONTEND=noninteractive

# 安装必要的依赖
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    g++ \
    make \
    && rm -rf /var/lib/apt/lists/*

# 设置工作目录
WORKDIR /app

# 复制项目文件
COPY . .

# 创建构建目录并编译
RUN mkdir -p build && cd build && cmake .. && make -j$(nproc)

# 暴露端口
EXPOSE 6379

# 默认命令：运行服务器
CMD ["./build/cache_server"]
