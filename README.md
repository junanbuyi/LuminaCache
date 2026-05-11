# 分布式内存缓存系统

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Build Status](https://img.shields.io/badge/build-passing-brightgreen.svg)](BUILD.md)
[![Docker](https://img.shields.io/badge/docker-supported-blue.svg)](Dockerfile)

一个高性能的分布式内存缓存系统，参考 Redis 设计，支持高并发场景下的快速键值存储服务。

## 目录

- [特性](#特性)
- [快速开始](#快速开始)
- [文档](#文档)
- [架构](#架构)
- [性能](#性能)
- [贡献](#贡献)
- [许可证](#许可证)

## 特性

### 🚀 高性能
- **事件驱动模型**：基于 epoll 的非阻塞 I/O，支持万级并发连接
- **内存优化**：分段锁、内存池、零拷贝技术
- **异步持久化**：AOF 异步追加、RDB 后台快照

### 🔧 高可用
- **主从复制**：异步同步，降低主节点压力
- **故障转移**：心跳检测，自动切换
- **数据分区**：一致性哈希，平滑扩缩容

### 📊 丰富的数据结构
- **字符串**（String）：基本的键值对
- **列表**（List）：双向链表，支持队列/栈
- **哈希表**（Hash）：字段-值映射
- **集合**（Set）：无序唯一元素集合
- **有序集合**（ZSet）：带分数的有序集合

### 🛡️ 企业级特性
- **持久化**：AOF + RDB，数据高可用
- **内存淘汰**：LRU、LFU 策略
- **TTL 管理**：惰性删除 + 定期扫描
- **监控指标**：QPS、延迟、内存、连接数

## 快速开始

### 使用 Docker（推荐）

```bash
# 克隆项目
cd project

# 一键启动
docker-compose up -d

# 测试连接
docker exec -it distributed-cache bash -c "echo 'PING' | nc localhost 6379"
```

### 本地编译

```bash
# 安装依赖 (Ubuntu/Debian)
sudo apt-get install -y build-essential cmake git g++ make

# 编译项目
mkdir -p build && cd build
cmake ..
make -j$(nproc)

# 运行服务器
./cache_server
```

### 测试连接

```bash
# 使用 redis-cli 测试
redis-cli -h localhost -p 6379

127.0.0.1:6379> PING
PONG
127.0.0.1:6379> SET key1 value1
OK
127.0.0.1:6379> GET key1
"value1"
```

## 文档

| 文档 | 说明 |
|------|------|
| [运行文档](RUN.md) | 详细的运行、配置、测试指南 |
| [构建文档](BUILD.md) | Docker 构建、部署指南 |
| [架构文档](ARCHITECTURE.md) | 系统设计、模块说明 |
| [API 文档](API.md) | 命令参考、协议说明 |

## 架构

### 系统架构图

```
┌─────────────────────────────────────────────────────────────┐
│                     客户端连接层                          │
│  (redis-cli, telnet, Python client, etc.)               │
└───────────────────┬─────────────────────────────────────┘
                    │ RESP 协议
┌───────────────────▼─────────────────────────────────────┐
│                    网络层 (Network)                       │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐          │
│  │ 主线程   │  │工作线程池│  │辅助线程  │          │
│  │(accept)  │  │(处理命令)│  │(TTL/AOF) │          │
│  └──────────┘  └──────────┘  └──────────┘          │
│         Epoll 事件驱动 | 非阻塞 I/O | 零拷贝           │
└───────────────────┬─────────────────────────────────────┘
                    │
┌───────────────────▼─────────────────────────────────────┐
│                   存储层 (Storage)                        │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐          │
│  │分段哈希表│  │  跳表    │  │ 小根堆  │          │
│  │(String)  │  │ (ZSet)   │  │ (TTL)    │          │
│  └──────────┘  └──────────┘  └──────────┘          │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐          │
│  │ LRU/LFU  │  │ 内存池   │  │ 细粒度锁 │          │
│  │(淘汰策略) │  │(小对象)  │  │(线程安全)│          │
│  └──────────┘  └──────────┘  └──────────┘          │
└───────────────────┬─────────────────────────────────────┘
                    │
┌───────────────────▼─────────────────────────────────────┐
│                 持久化层 (Persistence)                     │
│  ┌──────────────────┐  ┌──────────────────┐           │
│  │   AOF 日志      │  │    RDB 快照     │           │
│  │ (异步追加)      │  │  (后台保存)     │           │
│  └──────────────────┘  └──────────────────┘           │
└───────────────────┬─────────────────────────────────────┘
                    │
┌───────────────────▼─────────────────────────────────────┐
│                  集群层 (Cluster)                         │
│  ┌──────────────────┐  ┌──────────────────┐           │
│  │  一致性哈希      │  │   主从复制      │           │
│  │  (数据分区)     │  │  (异步同步)     │           │
│  └──────────────────┘  └──────────────────┘           │
│  ┌──────────────────┐  ┌──────────────────┐           │
│  │   心跳检测      │  │   故障切换      │           │
│  │  (存活监控)     │  │  (高可用)       │           │
│  └──────────────────┘  └──────────────────┘           │
└─────────────────────────────────────────────────────────────┘
```

### 核心模块

#### 1. 存储层 (Storage Layer)
- **分段哈希表**：实现高性能键值存储，减少锁竞争
- **跳表**：支持有序集合操作，O(log n) 复杂度
- **小根堆**：管理 TTL，实现过期数据惰性删除与定期扫描
- **内存淘汰策略**：支持 LRU 和 LFU 策略
- **内存池**：对小对象使用内存池减少频繁分配开销
- **细粒度锁**：保证多线程安全

#### 2. 网络层 (Network Layer)
- **事件驱动模型**：非阻塞 TCP 结合 epoll
- **批量读写**：降低系统调用开销
- **零拷贝技术**：减少数据拷贝开销
- **线程模型**：
  - 主线程：接收请求、解析协议、分发任务
  - 工作线程池：执行命令处理
  - 辅助线程：TTL 清理、异步 AOF、RDB 快照、集群心跳

#### 3. 持久化层 (Persistence Layer)
- **AOF**：异步追加日志
- **RDB**：快照方式
- **恢复策略**：先加载 RDB 再回放 AOF

#### 4. 集群层 (Cluster Layer)
- **一致性哈希**：数据分区
- **主从复制**：异步同步
- **心跳检测**：故障自动切换

## 性能

### 基准测试结果

使用 `redis-benchmark` 测试（本地回环，1KB 数据）：

| 命令 | QPS | 平均延迟 |
|------|-----|---------|
| SET | 125,000 | 0.4ms |
| GET | 151,515 | 0.33ms |
| INCR | 151,515 | 0.33ms |
| LPUSH | 125,000 | 0.4ms |
| RPUSH | 125,000 | 0.4ms |
| LPOP | 151,515 | 0.33ms |
| RPOP | 151,515 | 0.33ms |
| SADD | 151,515 | 0.33ms |
| HSET | 125,000 | 0.4ms |
| SPOP | 151,515 | 0.33ms |
| ZADD | 125,000 | 0.4ms |
| ZPOPMIN | 151,515 | 0.33ms |

### 性能优化建议

1. **使用连接池**：减少连接建立开销
2. **启用 pipelining**：批量执行命令
3. **合理设置内存**：避免频繁淘汰
4. **选择合适淘汰策略**：根据业务场景选择 LRU/LFU
5. **调整线程数**：根据 CPU 核心数设置
6. **使用 SSD**：提升持久化性能

## 配置

配置文件位于 `config/redis.conf`，主要配置项：

| 配置项 | 说明 | 默认值 |
|--------|------|--------|
| `port` | 监听端口 | 6379 |
| `bind` | 绑定地址 | 127.0.0.1 |
| `timeout` | 客户端超时（秒） | 0 |
| `databases` | 数据库数量 | 16 |
| `maxmemory` | 最大内存（字节） | 0 |
| `maxmemory-policy` | 内存淘汰策略 | noeviction |
| `appendonly` | 启用 AOF | no |
| `appendfsync` | AOF 同步策略 | everysec |
| `dbfilename` | RDB 文件名 | dump.rdb |
| `cluster-enabled` | 启用集群 | no |

详细配置说明请参考 [运行文档](RUN.md#配置说明)。

## 协议

支持 RESP (Redis Serialization Protocol) 协议，可与 Redis 客户端兼容。

### 协议示例

```
# 请求：SET key1 value1
*3\r\n
$3\r\n
SET\r\n
$4\r\n
key1\r\n
$6\r\n
value1\r\n

# 响应：OK
+OK\r\n
```

详细协议说明请参考 [API 文档](API.md)。

## 部署

### Docker 部署（推荐）

```bash
# 构建镜像
docker build -t distributed-cache .

# 运行容器
docker run -d -p 6379:6379 --name cache-server distributed-cache

# 查看日志
docker logs -f cache-server
```

### Docker Compose 部署

```bash
# 启动服务
docker-compose up -d

# 扩展实例
docker-compose up -d --scale cache-server=3

# 停止服务
docker-compose down
```

### 集群部署

```bash
# 启动 3 个分片节点
docker-compose -f docker-compose-cluster.yml up -d

# 查看集群状态
docker exec -it shard1 redis-cli cluster nodes
```

详细部署指南请参考 [运行文档](RUN.md#集群部署)。

## 监控

### 监控指标

- **QPS**：每秒查询数
- **延迟**：P50/P95/P99 延迟
- **内存使用**：used_memory / used_memory_rss
- **连接数**：connected_clients
- **淘汰键数**：evicted_keys
- **过期键数**：expired_keys
- **持久化状态**：rdb_bgsave_in_progress / aof_pending_bio_fsync

### 监控工具

```bash
# 使用 redis-cli 监控
redis-cli -h localhost -p 6379 info

# 使用 Prometheus + Grafana
# 配置 prometheus.yml 添加 target
```

## 贡献

欢迎贡献代码、报告问题或改进文档！

### 开发流程

1. Fork 项目
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 创建 Pull Request

### 代码规范

- 遵循 Google C++ Style Guide
- 使用 Clang-Format 格式化代码
- 编写单元测试
- 更新文档

## 许可证

本项目采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情。

## 联系方式

- 项目主页：[GitHub](https://github.com/yourusername/distributed-cache)
- 问题反馈：[Issues](https://github.com/yourusername/distributed-cache/issues)
- 电子邮件：your.email@example.com

## 致谢

- [Redis](https://redis.io/) - 本项目参考了 Redis 的设计
- [CMU 15-445/645](https://15445.courses.cs.cmu.edu/) - 数据库系统课程
- [Go Redis](https://github.com/go-redis/redis) - Go 语言 Redis 客户端

---

**注意**：本项目为学习研究项目，不建议在生产环境中使用。如需生产级缓存系统，请使用 Redis、Memcached 等成熟产品。
