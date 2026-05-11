#!/bin/bash

# 分布式缓存系统启动脚本

set -e

# 默认配置
PORT=6379
CONFIG_FILE="config/redis.conf"
MAX_MEMORY=0
DAEMONIZE=false

# 解析命令行参数
while [[ $# -gt 0 ]]; do
    case $1 in
        -p|--port)
            PORT="$2"
            shift 2
            ;;
        -c|--config)
            CONFIG_FILE="$2"
            shift 2
            ;;
        -m|--maxmemory)
            MAX_MEMORY="$2"
            shift 2
            ;;
        -d|--daemonize)
            DAEMONIZE=true
            shift
            ;;
        -h|--help)
            echo "Usage: $0 [OPTIONS]"
            echo "Options:"
            echo "  -p, --port PORT        Server port (default: 6379)"
            echo "  -c, --config FILE      Config file path"
            echo "  -m, --maxmemory BYTES Max memory in bytes"
            echo "  -d, --daemonize       Run as daemon"
            echo "  -h, --help            Show this help"
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

# 检查可执行文件是否存在
if [[ ! -f "build/cache_server" ]]; then
    echo "Error: build/cache_server not found. Please build the project first."
    echo "Run: mkdir -p build && cd build && cmake .. && make"
    exit 1
fi

# 构建启动命令
CMD="build/cache_server -p $PORT"

if [[ -f "$CONFIG_FILE" ]]; then
    CMD="$CMD -c $CONFIG_FILE"
fi

if [[ "$MAX_MEMORY" -gt 0 ]]; then
    CMD="$CMD -m $MAX_MEMORY"
fi

# 启动服务器
if [[ "$DAEMONIZE" == true ]]; then
    echo "Starting cache server as daemon on port $PORT..."
    nohup $CMD > logs/cache-server.log 2>&1 &
    PID=$!
    echo $PID > logs/cache-server.pid
    echo "Server started with PID: $PID"
    echo "Log file: logs/cache-server.log"
else
    echo "Starting cache server on port $PORT..."
    $CMD
fi
