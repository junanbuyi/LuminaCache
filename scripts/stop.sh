#!/bin/bash

# 分布式缓存系统停止脚本

# 检查PID文件
if [[ -f "logs/cache-server.pid" ]]; then
    PID=$(cat logs/cache-server.pid)
    if [[ -n "$PID" ]]; then
        echo "Stopping cache server with PID: $PID..."
        kill -TERM $PID 2>/dev/null || true
        sleep 2
        if kill -0 $PID 2>/dev/null; then
            echo "Force killing..."
            kill -KILL $PID 2>/dev/null || true
        fi
        rm -f logs/cache-server.pid
        echo "Server stopped."
    else
        echo "Invalid PID file."
        rm -f logs/cache-server.pid
    fi
else
    echo "PID file not found. Trying to find process..."
    PIDS=$(pgrep -f "cache_server" || true)
    if [[ -n "$PIDS" ]]; then
        echo "Found processes: $PIDS"
        for PID in $PIDS; do
            echo "Stopping PID: $PID..."
            kill -TERM $PID 2>/dev/null || true
        done
        sleep 2
        echo "Server stopped."
    else
        echo "No running cache server found."
    fi
fi
