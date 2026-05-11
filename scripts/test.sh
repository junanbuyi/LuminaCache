#!/bin/bash

# 分布式缓存系统测试脚本

set -e

PORT=6379
HOST="localhost"

# 解析命令行参数
while [[ $# -gt 0 ]]; do
    case $1 in
        -p|--port)
            PORT="$2"
            shift 2
            ;;
        -h|--host)
            HOST="$2"
            shift 2
            ;;
        *)
            shift
            ;;
    esac
done

echo "Testing cache server at $HOST:$PORT..."

# 检查服务器是否运行
echo "1. Testing PING..."
RESPONSE=$(echo -e "*1\r\n\$4\r\nPING\r\n" | nc -q 1 $HOST $PORT 2>/dev/null || true)
if [[ "$RESPONSE" == *"PONG"* ]]; then
    echo "   PASS: PING -> PONG"
else
    echo "   FAIL: PING -> $RESPONSE"
    exit 1
fi

# 测试 SET/GET
echo "2. Testing SET/GET..."
RESPONSE=$(echo -e "*3\r\n\$3\r\nSET\r\n\$4\r\nkey1\r\n\$6\r\nvalue1\r\n" | nc -q 1 $HOST $PORT 2>/dev/null || true)
if [[ "$RESPONSE" == *"OK"* ]]; then
    echo "   PASS: SET key1 value1 -> OK"
else
    echo "   FAIL: SET -> $RESPONSE"
    exit 1
fi

RESPONSE=$(echo -e "*2\r\n\$3\r\nGET\r\n\$4\r\nkey1\r\n" | nc -q 1 $HOST $PORT 2>/dev/null || true)
if [[ "$RESPONSE" == *"value1"* ]]; then
    echo "   PASS: GET key1 -> value1"
else
    echo "   FAIL: GET -> $RESPONSE"
    exit 1
fi

# 测试 DEL
echo "3. Testing DEL..."
RESPONSE=$(echo -e "*2\r\n\$3\r\nDEL\r\n\$4\r\nkey1\r\n" | nc -q 1 $HOST $PORT 2>/dev/null || true)
if [[ "$RESPONSE" == *"1"* ]]; then
    echo "   PASS: DEL key1 -> 1"
else
    echo "   FAIL: DEL -> $RESPONSE"
    exit 1
fi

# 测试 EXISTS
echo "4. Testing EXISTS..."
RESPONSE=$(echo -e "*2\r\n\$6\r\nEXISTS\r\n\$4\r\nkey1\r\n" | nc -q 1 $HOST $PORT 2>/dev/null || true)
if [[ "$RESPONSE" == *"0"* ]]; then
    echo "   PASS: EXISTS key1 -> 0"
else
    echo "   FAIL: EXISTS -> $RESPONSE"
    exit 1
fi

echo ""
echo "All tests passed!"
echo "Server is running correctly at $HOST:$PORT"
