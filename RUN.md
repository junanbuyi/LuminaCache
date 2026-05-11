# 分布式内存缓存系统 - 运行文档

本文档详细说明如何构建、运行和测试分布式内存缓存系统。

## 目录

- [项目简介](#项目简介)
- [环境要求](#环境要求)
- [快速开始](#快速开始)
- [详细构建步骤](#详细构建步骤)
- [运行服务](#运行服务)
- [测试连接](#测试连接)
- [配置说明](#配置说明)
- [集群部署](#集群部署)
- [性能测试](#性能测试)
- [常见问题](#常见问题)

## 项目简介

这是一个高性能的分布式内存缓存系统，参考 Redis 设计，支持：

- **多种数据结构**：字符串、列表、哈希表、集合、有序集合
- **高并发访问**：基于 epoll 的事件驱动模型，支持万级并发连接
- **持久化**：AOF 异步追加日志 + RDB 快照
- **高可用**：主从复制、故障自动切换
- **内存管理**：LRU/LFU 淘汰策略、内存池

## 环境要求

### 必需环境

- **操作系统**：Linux (Ubuntu 20.04+ 推荐) 或 Windows with WSL2
- **编译器**：GCC 9+ 或 Clang 10+
- **构建工具**：CMake 3.16+, Make
- **依赖库**：pthread (通常系统自带)

### Docker 环境（推荐）

- **Docker**：20.10+
- **Docker Compose**：1.29+

### Windows 开发环境

- **WSL2**：Ubuntu 20.04+ 发行版
- **Docker Desktop**：支持 WSL2 后端
- **Visual Studio Code**：可选，配合 Remote-WSL 扩展

## 快速开始

### 使用 Docker（最简单）

1. **克隆/进入项目目录**
   ```powershell
   cd c:\Users\theodoreqin\Desktop\112113131432141\m\project
   ```

2. **一键构建并启动**
   ```powershell
   docker-compose up --build -d
   ```

3. **查看日志确认启动成功**
   ```powershell
   docker logs -f distributed-cache
   ```
   
   成功日志示例：
   ```
   ========================================
      Distributed Cache Server v1.0.0
   ========================================
   Starting server on port 6379
   Max memory: 0 bytes
   Eviction policy: noeviction
   Store created
   Server started successfully
   Listening on port 6379
   ```

4. **测试连接**
   ```powershell
   # 方法1：使用 telnet
   telnet localhost 6379
   
   # 方法2：进入容器测试
   docker exec -it distributed-cache bash -c "echo 'PING' | nc localhost 6379"
   ```

### 本地编译（Linux/WSL）

1. **安装依赖**
   ```bash
   sudo apt-get update
   sudo apt-get install -y build-essential cmake git g++ make
   ```

2. **创建构建目录**
   ```bash
   mkdir -p build && cd build
   ```

3. **生成 Makefile**
   ```bash
   cmake ..
   ```

4. **编译**
   ```bash
   make -j$(nproc)
   ```

5. **运行服务器**
   ```bash
   ./cache_server
   ```

## 详细构建步骤

### 1. 项目结构检查

确保项目结构完整：
```
project/
├── CMakeLists.txt          # CMake 配置文件
├── Dockerfile             # Docker 镜像定义
├── docker-compose.yml     # Docker Compose 配置
├── config/                # 配置目录
│   └── redis.conf        # 配置文件示例
├── include/               # 头文件目录
│   ├── common/           # 公共模块
│   ├── storage/          # 存储层
│   ├── network/          # 网络层
│   ├── persistence/      # 持久化层
│   └── cluster/         # 集群层
└── src/                  # 源文件目录
    ├── common/
    ├── storage/
    ├── network/
    ├── persistence/
    ├── cluster/
    └── main.cpp          # 主程序
```

### 2. 使用 CMake 构建

**Linux/WSL 环境：**

```bash
# 进入项目根目录
cd /path/to/project

# 创建并进入构建目录
mkdir -p build && cd build

# 生成构建文件
cmake ..

# 编译项目
make -j$(nproc)

# 安装（可选）
sudo make install
```

**Windows + WSL 环境：**

1. 打开 WSL 终端
2. 导航到项目目录（通常挂载在 `/mnt/c/...`）
3. 执行上述 Linux 命令

### 3. 使用 Docker 构建

**构建镜像：**

```bash
# 构建镜像
docker build -t distributed-cache .

# 查看镜像
docker images | grep distributed-cache
```

**运行容器：**

```bash
# 运行容器
docker run -d \
  --name cache-server \
  -p 6379:6379 \
  -v $(pwd)/data:/app/data \
  -v $(pwd)/logs:/app/logs \
  distributed-cache

# 查看容器状态
docker ps | grep cache-server

# 查看日志
docker logs -f cache-server
```

### 4. 使用 Docker Compose 部署

**启动服务：**

```bash
# 启动所有服务
docker-compose up -d

# 查看服务状态
docker-compose ps

# 查看日志
docker-compose logs -f

# 停止服务
docker-compose down
```

**扩展多个实例：**

```bash
# 扩展为 3 个实例
docker-compose up -d --scale cache-server=3

# 查看所有实例
docker-compose ps
```

## 运行服务

### 1. 直接运行（开发模式）

```bash
# 默认配置运行
./build/cache_server

# 指定端口
./build/cache_server -p 6380

# 指定配置文件
./build/cache_server -c config/redis.conf

# 指定最大内存
./build/cache_server -m 1073741824  # 1GB
```

**命令行参数：**

| 参数 | 说明 | 默认值 |
|------|------|--------|
| `-p, --port` | 监听端口 | 6379 |
| `-c, --config` | 配置文件路径 | - |
| `-m, --maxmemory` | 最大内存（字节） | 0 (不限制) |
| `-h, --help` | 显示帮助信息 | - |

### 2. 后台运行（生产模式）

**使用 nohup：**

```bash
nohup ./build/cache_server > /var/log/cache-server.log 2>&1 &
```

**使用 systemd（推荐）：**

创建服务文件 `/etc/systemd/system/cache-server.service`：

```ini
[Unit]
Description=Distributed Cache Server
After=network.target

[Service]
Type=simple
User=cache
Group=cache
WorkingDirectory=/opt/cache-server
ExecStart=/opt/cache-server/cache_server -c /opt/cache-server/redis.conf
Restart=always
RestartSec=5s

[Install]
WantedBy=multi-user.target
```

启动服务：

```bash
sudo systemctl daemon-reload
sudo systemctl enable cache-server
sudo systemctl start cache-server
sudo systemctl status cache-server
```

### 3. Docker 容器运行

**单机运行：**

```bash
docker run -d \
  --name cache-server \
  -p 6379:6379 \
  -v cache-data:/data \
  -v cache-logs:/logs \
  --restart unless-stopped \
  distributed-cache
```

**集群运行：**

```bash
docker-compose up -d --scale cache-server=3
```

## 测试连接

### 1. 使用 telnet 测试

```bash
# 连接服务器
telnet localhost 6379

# 发送 PING 命令（RESP 协议）
*1
$4
PING

# 预期响应
+PONG
```

### 2. 使用 nc (netcat) 测试

```bash
# 发送 PING 命令
echo -e "*1\r\n\$4\r\nPING\r\n" | nc localhost 6379

# 预期响应
+PONG
```

### 3. 使用 Redis CLI 测试

```bash
# 安装 redis-tools
sudo apt-get install -y redis-tools

# 连接服务器
redis-cli -h localhost -p 6379

# 测试命令
127.0.0.1:6379> PING
PONG
127.0.0.1:6379> SET key1 value1
OK
127.0.0.1:6379> GET key1
"value1"
127.0.0.1:6379> EXIT
```

### 4. 使用 Python 测试

**安装 redis-py：**

```bash
pip install redis
```

**测试脚本：**

```python
import redis

# 连接服务器
r = redis.Redis(host='localhost', port=6379, decode_responses=True)

# 测试基本命令
print(r.ping())  # True

r.set('key1', 'value1')
print(r.get('key1'))  # 'value1'

r.lpush('list1', 'item1', 'item2', 'item3')
print(r.lrange('list1', 0, -1))  # ['item3', 'item2', 'item1']

r.hset('hash1', 'field1', 'value1')
print(r.hget('hash1', 'field1'))  # 'value1'
```

### 5. 使用 Docker 容器内测试

```bash
# 进入容器
docker exec -it distributed-cache bash

# 安装测试工具
apt-get update && apt-get install -y telnet netcat-openbsd

# 测试连接
echo "PING" | nc localhost 6379
```

## 配置说明

### 配置文件位置

- **默认配置**：`config/redis.conf`
- **自定义配置**：启动时指定 `-c` 参数

### 主要配置项

| 配置项 | 说明 | 默认值 |
|--------|------|--------|
| `port` | 监听端口 | 6379 |
| `bind` | 绑定地址 | 127.0.0.1 |
| `timeout` | 客户端超时（秒） | 0 |
| `databases` | 数据库数量 | 16 |
| `maxmemory` | 最大内存（字节） | 0 |
| `maxmemory-policy` | 内存淘汰策略 | noeviction |
| `appendonly` | 启用 AOF | no |
| `appendfilename` | AOF 文件名 | appendonly.aof |
| `appendfsync` | AOF 同步策略 | everysec |
| `dbfilename` | RDB 文件名 | dump.rdb |
| `cluster-enabled` | 启用集群 | no |
| `cluster-config-file` | 集群配置文件 | nodes.conf |
| `cluster-node-timeout` | 集群节点超时（毫秒） | 15000 |
| `worker-threads` | 工作线程数 | 4 |

### 配置示例

**基础配置（config/redis.conf）：**

```conf
# 网络配置
port 6379
bind 0.0.0.0
timeout 0
tcp-keepalive 0

# 通用配置
daemonize no
loglevel notice
logfile ""
databases 16

# 内存管理
maxmemory 1073741824  # 1GB
maxmemory-policy allkeys-lru

# AOF 持久化
appendonly yes
appendfilename "appendonly.aof"
appendfsync everysec

# RDB 持久化
save 900 1
save 300 10
save 60 10000
dbfilename dump.rdb

# 集群配置
cluster-enabled yes
cluster-config-file nodes.conf
cluster-node-timeout 15000

# 线程池
worker-threads 4
```

## 集群部署

### 1. 单主多从架构

**启动主节点：**

```bash
./build/cache_server -p 6379 -c config/master.conf
```

**启动从节点：**

```bash
./build/cache_server -p 6380 -c config/slave.conf
```

**从节点配置（config/slave.conf）：**

```conf
port 6380
slaveof 127.0.0.1 6379
```

### 2. 分片集群架构

**启动多个分片节点：**

```bash
# 分片 1
./build/cache_server -p 6379 -c config/shard1.conf

# 分片 2
./build/cache_server -p 6380 -c config/shard2.conf

# 分片 3
./build/cache_server -p 6381 -c config/shard3.conf
```

**分片配置（config/shard1.conf）：**

```conf
port 6379
cluster-enabled yes
cluster-config-file nodes-6379.conf
cluster-node-timeout 15000
```

### 3. Docker Compose 集群部署

**修改 docker-compose.yml：**

```yaml
version: '3.8'

services:
  shard1:
    build: .
    ports:
      - "6379:6379"
    volumes:
      - ./data/shard1:/app/data
    command: ["./cache_server", "-p", "6379", "-c", "config/shard1.conf"]
    networks:
      - cache-cluster

  shard2:
    build: .
    ports:
      - "6380:6379"
    volumes:
      - ./data/shard2:/app/data
    command: ["./cache_server", "-p", "6379", "-c", "config/shard2.conf"]
    networks:
      - cache-cluster

  shard3:
    build: .
    ports:
      - "6381:6379"
    volumes:
      - ./data/shard3:/app/data
    command: ["./cache_server", "-p", "6379", "-c", "config/shard3.conf"]
    networks:
      - cache-cluster

networks:
  cache-cluster:
    driver: overlay
```

**启动集群：**

```bash
docker-compose up -d
```

## 性能测试

### 1. 使用 redis-benchmark 测试

**安装 redis-tools：**

```bash
sudo apt-get install -y redis-tools
```

**运行基准测试：**

```bash
# 基本测试
redis-benchmark -h localhost -p 6379 -c 50 -n 100000 -q

# 详细测试
redis-benchmark -h localhost -p 6379 -c 100 -n 1000000 -t set,get -q

# 管道测试
redis-benchmark -h localhost -p 6379 -c 50 -n 100000 -P 16 -q
```

**测试结果示例：**

```
SET: 125000.00 requests per second
GET: 151515.15 requests per second
INCR: 151515.15 requests per second
LPUSH: 125000.00 requests per second
RPUSH: 125000.00 requests per second
LPOP: 151515.15 requests per second
RPOP: 151515.15 requests per second
SADD: 151515.15 requests per second
HSET: 125000.00 requests per second
SPOP: 151515.15 requests per second
ZADD: 125000.00 requests per second
ZPOPMIN: 151515.15 requests per second
LPUSH (needed to benchmark LRANGE): 125000.00 requests per second
```

### 2. 使用自定义脚本测试

**Python 压力测试脚本：**

```python
import redis
import time
import multiprocessing

def worker(host, port, num_requests):
    r = redis.Redis(host=host, port=port, decode_responses=True)
    start = time.time()
    for i in range(num_requests):
        r.set(f'key:{i}', f'value:{i}')
    end = time.time()
    return num_requests / (end - start)

if __name__ == '__main__':
    host = 'localhost'
    port = 6379
    num_requests = 100000
    num_workers = 4
    
    workers = []
    for i in range(num_workers):
        p = multiprocessing.Process(target=worker, args=(host, port, num_requests))
        workers.append(p)
        p.start()
    
    for p in workers:
        p.join()
    
    print(f'Total QPS: {num_requests * num_workers / 10:.0f}')
```

## 常见问题

### 1. 编译错误

**问题**：`fatal error: some_header.h: No such file or directory`

**解决**：
- 检查头文件路径是否正确
- 确认 CMakeLists.txt 中 `include_directories` 配置正确
- 重新运行 `cmake ..`

**问题**：`undefined reference to 'some_function'`

**解决**：
- 检查源文件是否添加到 CMakeLists.txt
- 确认链接了正确的库
- 检查函数声明和定义是否匹配

### 2. 运行时错误

**问题**：`bind: Address already in use`

**解决**：
```bash
# 查找占用端口的进程
sudo lsof -i :6379

# 杀死进程
sudo kill -9 <PID>

# 或者修改端口
./build/cache_server -p 6380
```

**问题**：`Connection refused`

**解决**：
- 检查服务器是否正在运行：`ps aux | grep cache_server`
- 检查防火墙设置：`sudo ufw status`
- 检查绑定地址：确认配置中 `bind` 设置正确

### 3. 性能问题

**问题**：QPS 很低

**解决**：
- 检查是否启用了持久化（AOF/RDB 会影响性能）
- 增加工作线程数：`worker-threads 8`
- 使用 pipelining 批量操作
- 检查网络延迟

**问题**：内存占用过高

**解决**：
- 设置最大内存：`maxmemory 1073741824`
- 配置淘汰策略：`maxmemory-policy allkeys-lru`
- 检查是否有内存泄漏

### 4. Docker 相关问题

**问题**：`docker: Error response from daemon: ...`

**解决**：
- 确认 Docker Desktop 正在运行
- 重启 Docker Desktop
- 清理 Docker 资源：`docker system prune -a`

**问题**：容器无法访问宿主机网络

**解决**：
- Windows：使用 `host.docker.internal` 代替 `localhost`
- Linux：使用 `docker0` 网桥 IP

### 5. 集群问题

**问题**：节点无法加入集群

**解决**：
- 检查节点间网络连通性
- 确认防火墙允许集群端口通信
- 检查集群配置文件权限

**问题**：数据分片不均匀

**解决**：
- 增加虚拟节点数量：`consistent_hash_virtual_nodes 200`
- 重新分片数据

## 附录

### A. 支持的命令列表

| 命令 | 说明 | 示例 |
|------|------|------|
| PING | 测试连接 | `PING` |
| SET | 设置键值 | `SET key value` |
| GET | 获取值 | `GET key` |
| DEL | 删除键 | `DEL key` |
| EXISTS | 检查存在 | `EXISTS key` |
| EXPIRE | 设置过期 | `EXPIRE key 60` |
| TTL | 获取TTL | `TTL key` |
| LPUSH | 左推列表 | `LPUSH list val` |
| RPUSH | 右推列表 | `RPUSH list val` |
| LPOP | 左弹列表 | `LPOP list` |
| RPOP | 右弹列表 | `RPOP list` |
| HSET | 设置哈希 | `HSET hash field val` |
| HGET | 获取哈希 | `HGET hash field` |
| SADD | 添加集合 | `SADD set member` |
| SMEMBERS | 集合成员 | `SMEMBERS set` |
| ZADD | 添加有序集合 | `ZADD zset score member` |
| ZRANGE | 有序集合范围 | `ZRANGE zset 0 -1` |

### B. 性能优化建议

1. **使用连接池**：减少连接建立开销
2. **启用 pipelining**：批量执行命令
3. **合理设置内存**：避免频繁淘汰
4. **选择合适淘汰策略**：根据业务场景选择 LRU/LFU
5. **调整线程数**：根据 CPU 核心数设置
6. **使用 SSD**：提升持久化性能
7. **监控性能指标**：定期分析慢查询

### C. 监控指标

- **QPS**：每秒查询数
- **延迟**：P50/P95/P99 延迟
- **内存使用**：used_memory / used_memory_rss
- **连接数**：connected_clients
- **淘汰键数**：evicted_keys
- **过期键数**：expired_keys
- **持久化状态**：rdb_bgsave_in_progress / aof_pending_bio_fsync

---

**文档版本**：1.0.0  
**最后更新**：2026-05-11  
**维护者**：Cache Development Team
