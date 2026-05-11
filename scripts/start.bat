@echo off
setlocal enabledelayedexpansion

REM 分布式缓存系统启动脚本 (Windows)

set PORT=6379
set CONFIG_FILE=config\redis.conf
set MAX_MEMORY=0
set DAEMONIZE=false

REM 解析命令行参数
:parse_args
if "%1"=="" goto :start
if "%1"=="-p" (
    set PORT=%2
    shift /2
    goto :parse_args
)
if "%1"=="--port" (
    set PORT=%2
    shift /2
    goto :parse_args
)
if "%1"=="-c" (
    set CONFIG_FILE=%2
    shift /2
    goto :parse_args
)
if "%1"=="--config" (
    set CONFIG_FILE=%2
    shift /2
    goto :parse_args
)
if "%1"=="-m" (
    set MAX_MEMORY=%2
    shift /2
    goto :parse_args
)
if "%1"=="--maxmemory" (
    set MAX_MEMORY=%2
    shift /2
    goto :parse_args
)
if "%1"=="-d" (
    set DAEMONIZE=true
    shift
    goto :parse_args
)
if "%1"=="--daemonize" (
    set DAEMONIZE=true
    shift
    goto :parse_args
)
if "%1"=="-h" (
    goto :help
)
if "%1"=="--help" (
    goto :help
)
shift
goto :parse_args

:help
echo Usage: %0 [OPTIONS]
echo Options:
echo   -p, --port PORT        Server port (default: 6379)
echo   -c, --config FILE      Config file path
echo   -m, --maxmemory BYTES Max memory in bytes
echo   -d, --daemonize       Run as daemon (not supported on Windows)
echo   -h, --help            Show this help
exit /b 0

:start
REM 检查可执行文件是否存在
if not exist "build\cache_server.exe" (
    echo Error: build\cache_server.exe not found. Please build the project first.
    echo Run: mkdir build ^&^& cd build ^&^& cmake .. ^&^& cmake --build .
    exit /b 1
)

REM 构建启动命令
set CMD=build\cache_server.exe -p %PORT%

if exist "%CONFIG_FILE%" (
    set CMD=%CMD% -c %CONFIG_FILE%
)

if not "%MAX_MEMORY%"=="0" (
    set CMD=%CMD% -m %MAX_MEMORY%
)

REM 启动服务器
echo Starting cache server on port %PORT%...
%CMD%

endlocal
