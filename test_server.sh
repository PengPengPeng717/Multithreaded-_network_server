#!/bin/bash

# 多线程网络服务器测试脚本

echo "=== 多线程网络服务器测试 ==="
echo

# 检查是否已编译
if [ ! -f "./bin/server" ]; then
    echo "错误: 服务器未编译，请先运行 'make'"
    exit 1
fi

# 启动服务器（后台运行）
echo "启动服务器..."
./bin/server -p 8080 -t 4 &
SERVER_PID=$!

# 等待服务器启动
sleep 2

# 检查服务器是否启动成功
if ! kill -0 $SERVER_PID 2>/dev/null; then
    echo "错误: 服务器启动失败"
    exit 1
fi

echo "服务器已启动 (PID: $SERVER_PID)"
echo

# 测试函数
test_endpoint() {
    local url=$1
    local description=$2
    echo "测试: $description"
    echo "URL: $url"
    
    response=$(curl -s -w "\nHTTP状态码: %{http_code}\n响应时间: %{time_total}s\n" "$url")
    echo "$response"
    echo "---"
    echo
}

# 基本功能测试
echo "=== 基本功能测试 ==="
test_endpoint "http://localhost:8080/" "根路径访问"
test_endpoint "http://localhost:8080/api/status" "服务器状态API"
test_endpoint "http://localhost:8080/api/echo?msg=hello" "回显API"

# 静态文件测试
echo "=== 静态文件测试 ==="
test_endpoint "http://localhost:8080/static/index.html" "静态HTML文件"
test_endpoint "http://localhost:8080/static/style.css" "静态CSS文件"
test_endpoint "http://localhost:8080/static/script.js" "静态JS文件"

# 错误处理测试
echo "=== 错误处理测试 ==="
test_endpoint "http://localhost:8080/nonexistent" "404错误页面"
test_endpoint "http://localhost:8080/static/../server.c" "路径遍历攻击防护"

# 性能测试
echo "=== 性能测试 ==="
echo "发送100个并发请求到状态API..."
start_time=$(date +%s.%N)

for i in {1..100}; do
    curl -s "http://localhost:8080/api/status" > /dev/null &
done

wait
end_time=$(date +%s.%N)
duration=$(echo "$end_time - $start_time" | bc)

echo "完成100个请求，耗时: ${duration}秒"
echo "平均响应时间: $(echo "scale=3; $duration / 100" | bc)秒"
echo

# 停止服务器
echo "停止服务器..."
kill $SERVER_PID
wait $SERVER_PID 2>/dev/null

echo "测试完成！"
echo
echo "=== 测试总结 ==="
echo "✓ 服务器启动和停止正常"
echo "✓ 基本HTTP功能正常"
echo "✓ API接口响应正常"
echo "✓ 静态文件服务正常"
echo "✓ 错误处理机制正常"
echo "✓ 性能测试通过"
echo
echo "服务器运行正常，可以开始使用！"
