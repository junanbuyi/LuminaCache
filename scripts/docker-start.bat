@echo off
setlocal

REM Docker 启动脚本 (Windows)

echo Starting distributed cache server with Docker...

REM 检查Docker是否运行
docker version >nul 2>&1
if errorlevel 1 (
    echo Error: Docker is not running. Please start Docker Desktop.
    pause
    exit /b 1
)

REM 构建并启动
echo Building Docker image...
docker-compose up --build -d

REM 等待服务启动
echo Waiting for service to start...
timeout /t 5 >nul

REM 查看日志
echo.
echo Service logs:
docker-compose logs --tail=20

echo.
echo Service started successfully!
echo You can test the server with:
echo   telnet localhost 6379
echo.
echo To stop the service, run:
echo   docker-compose down
echo.
echo To view logs, run:
echo   docker-compose logs -f

endlocal
