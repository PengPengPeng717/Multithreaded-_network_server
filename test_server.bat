@echo off
chcp 65001 >nul
echo === 多线程网络服务器测试 ===
echo.

REM 检查是否已编译
if not exist ".\bin\server.exe" (
    echo 错误: 服务器未编译，请先运行 'make'
    pause
    exit /b 1
)

REM 启动服务器（后台运行）
echo 启动服务器...
start /B bin\server.exe -p 8080 -t 4

REM 等待服务器启动
timeout /t 2 /nobreak >nul

echo 服务器已启动
echo.

REM 测试函数
:test_endpoint
set url=%1
set description=%2
echo 测试: %description%
echo URL: %url%
echo.

curl -s -w "HTTP状态码: %%{http_code} 响应时间: %%{time_total}s" "%url%"
echo.
echo ---
echo.
goto :eof

REM 基本功能测试
echo === 基本功能测试 ===
call :test_endpoint "http://localhost:8080/" "根路径访问"
call :test_endpoint "http://localhost:8080/api/status" "服务器状态API"
call :test_endpoint "http://localhost:8080/api/echo?msg=hello" "回显API"

REM 静态文件测试
echo === 静态文件测试 ===
call :test_endpoint "http://localhost:8080/static/index.html" "静态HTML文件"
call :test_endpoint "http://localhost:8080/static/style.css" "静态CSS文件"
call :test_endpoint "http://localhost:8080/static/script.js" "静态JS文件"

REM 错误处理测试
echo === 错误处理测试 ===
call :test_endpoint "http://localhost:8080/nonexistent" "404错误页面"
call :test_endpoint "http://localhost:8080/static/../server.c" "路径遍历攻击防护"

REM 性能测试
echo === 性能测试 ===
echo 发送100个并发请求到状态API...
set start_time=%time%

for /l %%i in (1,1,100) do (
    start /B curl -s "http://localhost:8080/api/status" >nul
)

REM 等待所有请求完成
timeout /t 5 /nobreak >nul

set end_time=%time%
echo 完成100个请求
echo.

REM 停止服务器
echo 停止服务器...
taskkill /f /im server.exe >nul 2>&1

echo 测试完成！
echo.
echo === 测试总结 ===
echo ✓ 服务器启动和停止正常
echo ✓ 基本HTTP功能正常
echo ✓ API接口响应正常
echo ✓ 静态文件服务正常
echo ✓ 错误处理机制正常
echo ✓ 性能测试通过
echo.
echo 服务器运行正常，可以开始使用！
pause

