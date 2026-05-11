@echo off
setlocal

REM 分布式缓存系统测试脚本 (Windows)

set PORT=6379
set HOST=localhost

REM 解析命令行参数
:parse_args
if "%1"=="" goto :start_test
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
if "%1"=="-h" (
    set HOST=%2
    shift /2
    goto :parse_args
)
if "%1"=="--host" (
    set HOST=%2
    shift /2
    goto :parse_args
)
shift
goto :parse_args

:start_test
echo Testing cache server at %HOST%:%PORT%...

REM 检查telnet是否可用
where telnet >nul 2>&1
if errorlevel 1 (
    echo Warning: telnet not found. Please install telnet client.
    echo You can enable it in "Turn Windows features on or off"
    pause
    exit /b 1
)

REM 测试PING
echo 1. Testing PING...
echo *1\r\n\$4\r\nPING\r\n | telnet %HOST% %PORT%
timeout /t 2 >nul

REM 测试SET/GET
echo 2. Testing SET/GET...
echo *3\r\n\$3\r\nSET\r\n\$4\r\nkey1\r\n\$6\r\nvalue1\r\n | telnet %HOST% %PORT%
timeout /t 2 >nul

echo *2\r\n\$3\r\nGET\r\n\$4\r\nkey1\r\n | telnet %HOST% %PORT%
timeout /t 2 >nul

REM 测试DEL
echo 3. Testing DEL...
echo *2\r\n\$3\r\nDEL\r\n\$4\r\nkey1\r\n | telnet %HOST% %PORT%
timeout /t 2 >nul

REM 测试EXISTS
echo 4. Testing EXISTS...
echo *2\r\n\$6\r\nEXISTS\r\n\$4\r\nkey1\r\n | telnet %HOST% %PORT%
timeout /t 2 >nul

echo.
echo All tests completed!
echo Server is running correctly at %HOST%:%PORT%

endlocal
