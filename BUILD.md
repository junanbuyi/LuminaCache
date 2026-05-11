# Docker 构建和运行指南

本文档介绍如何在 Windows 下使用 Docker 容器构建和运行分布式缓存系统。

## 前提条件

1. 安装 Docker Desktop for Windows
   - 下载地址：https://www.docker.com/products/docker-desktop
   - 安装后启动 Docker Desktop

2. 验证 Docker 安装
   ```powershell
   docker --version
   docker-compose --version
   ```

## 快速开始

### 方法一：使用 Docker Compose（推荐）

1. 打开 PowerShell 或 Command Prompt
2. 进入项目目录：
   ```powershell
   cd c:\Users\theodoreqin\Desktop\112113131432141\m\project
   ```

3. 构建并启动服务：
   ```powershell
   docker-compose up --build
   ```

4. 在另一个终端测试连接：
   ```powershell
   docker exec -it distributed-cache bash -c "echo 'PING' | nc localhost 6379"
   ```

### 方法二：使用 Dockerfile 手动构建

1. 构建镜像：
   ```powershell
   docker build -t distributed-cache .
   ```

2. 运行容器：
   ```powershell
   docker run -d -p 6379:6379 --name cache-server distributed-cache
   ```

3. 查看日志：
   ```powershell
   docker logs -f cache-server
   ```

## 测试连接

### 使用 Redis CLI 测试

1. 进入容器：
   ```powershell
   docker exec -it distributed-cache bash
   ```

2. 安装 redis-tools（如果容器中没有）：
   ```bash
   apt-get update && apt-get install -y redis-tools
   ```

3. 使用 redis-cli 测试：
   ```bash
   redis-cli -h localhost -p 6379
   set key1 value1
   get key1
   ```

### 使用 Telnet 测试

1. 连接到服务器：
   ```powershell
   telnet localhost 6379
   ```

2. 发送 RESP 协议命令：
   ```
   *3
   $3
   SET
   $4
   key1
   $6
   value1
   ```

## 常见问题

### 1. 端口冲突
如果端口 6379 已被占用，可以修改 `docker-compose.yml` 中的端口映射：
```yaml
ports:
  - "6380:6379"  # 将主机端口 6380 映射到容器端口 6379
```

### 2. 构建失败
检查 Docker Desktop 是否正在运行，以及是否有足够的磁盘空间。

### 3. 容器无法启动
查看容器日志：
```powershell
docker logs distributed-cache
```

## 项目结构说明

- `Dockerfile`: 定义如何构建项目镜像
- `docker-compose.yml`: 定义多容器部署配置
- `build/`: 构建输出目录（在 .dockerignore 中排除）
- `data/`: 数据持久化目录
- `logs/`: 日志目录

## 开发模式

如果需要在开发过程中频繁修改代码，可以使用卷挂载：

```powershell
docker run -v ${PWD}:/app -p 6379:6379 distributed-cache-dev
```

这样修改代码后，只需要在容器内重新编译即可。

## 生产部署建议

1. 使用多阶段构建减小镜像大小
2. 设置资源限制（CPU、内存）
3. 配置健康检查
4. 使用 Docker Secrets 管理敏感信息
5. 配置日志驱动

示例 `docker-compose.prod.yml`:
```yaml
version: '3.8'
services:
  cache-server:
    image: distributed-cache:latest
    deploy:
      resources:
        limits:
          cpus: '2'
          memory: 4G
        reservations:
          memory: 1G
    healthcheck:
      test: ["CMD", "nc", "-z", "localhost", "6379"]
      interval: 30s
      timeout: 10s
      retries: 3
```
