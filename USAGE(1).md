# 多线程网络服务器使用说明

## 快速开始

### 1. 编译项目

**Linux/macOS:**
```bash
make
```

**Windows:**
```bash
make -f Makefile.win
```

### 2. 运行服务器

**基本运行:**
```bash
./bin/server
```

**指定端口和线程数:**
```bash
./bin/server -p 8080 -t 8
```

**查看帮助:**
```bash
./bin/server -h
```

### 3. 测试服务器

**Linux/macOS:**
```bash
./test_server.sh
```

**Windows:**
```bash
test_server.bat
```

## 功能演示

### 1. 访问主页
打开浏览器访问: `http://localhost:8080/`

### 2. 测试API接口
- 服务器状态: `http://localhost:8080/api/status`
- 回显服务: `http://localhost:8080/api/echo?msg=hello`

### 3. 静态文件访问
- 示例页面: `http://localhost:8080/static/index.html`
- CSS样式: `http://localhost:8080/static/style.css`
- JavaScript: `http://localhost:8080/static/script.js`

## 性能测试

### 使用内置前端测试
1. 访问 `http://localhost:8080/static/index.html`
2. 点击"开始压力测试"按钮
3. 观察实时性能指标

### 使用命令行测试
```bash
# 并发测试
for i in {1..100}; do curl -s http://localhost:8080/api/status & done

# 响应时间测试
curl -w "响应时间: %{time_total}s\n" http://localhost:8080/api/status
```

## 配置选项

| 参数 | 说明 | 默认值 | 示例 |
|------|------|--------|------|
| `-p` | 服务器端口 | 8080 | `-p 9000` |
| `-t` | 工作线程数 | 4 | `-t 8` |
| `-h` | 显示帮助 | - | `-h` |

## 日志信息

服务器运行时会输出详细的日志信息：

```
[2024-01-01 12:00:00] 启动多线程网络服务器...
[2024-01-01 12:00:00] 端口: 8080, 线程数: 4
[2024-01-01 12:00:00] 服务器初始化成功
[2024-01-01 12:00:00] 服务器初始化完成，开始监听...
[2024-01-01 12:00:00] 服务器开始运行，监听端口 8080
[2024-01-01 12:00:00] epoll初始化成功
[2024-01-01 12:00:00] 线程池创建成功，线程数: 4
[2024-01-01 12:00:01] 新客户端连接: 127.0.0.1:12345 (fd: 5)
[2024-01-01 12:00:01] HTTP请求解析完成: GET /
[2024-01-01 12:00:01] 线程 140123456789 处理客户端请求: fd 5
[2024-01-01 12:00:01] 处理HTTP请求: GET /
[2024-01-01 12:00:01] HTTP响应已发送: 200
```

## 常见问题

### Q: 编译失败怎么办？
A: 确保安装了GCC编译器和pthread库：
```bash
# Ubuntu/Debian
sudo apt-get install build-essential

# CentOS/RHEL
sudo yum install gcc make

# Windows (使用MinGW或WSL)
```

### Q: 端口被占用怎么办？
A: 使用不同的端口：
```bash
./bin/server -p 8081
```

### Q: 服务器启动失败怎么办？
A: 检查错误日志，常见原因：
- 端口被占用
- 权限不足（使用1024以上端口）
- 内存不足

### Q: 如何停止服务器？
A: 按 `Ctrl+C` 或发送信号：
```bash
# 查找进程ID
ps aux | grep server

# 停止服务器
kill <PID>
```

## 开发调试

### 编译调试版本
```bash
make debug
```

### 使用GDB调试
```bash
gdb ./bin/server
(gdb) run -p 8080 -t 4
```

### 内存检查
```bash
# 使用Valgrind检查内存泄漏
valgrind --leak-check=full ./bin/server
```

## 扩展开发

### 添加新的API接口
1. 在 `src/http_handler.c` 中添加处理函数
2. 在 `handle_api_request` 中添加路由
3. 重新编译运行

### 添加新的静态文件类型
1. 在 `src/static_handler.c` 的 `get_mime_type` 函数中添加映射
2. 将文件放入 `static/` 目录
3. 通过 `/static/filename` 访问

### 修改服务器配置
1. 编辑 `include/server.h` 中的常量定义
2. 重新编译运行

## 性能优化建议

1. **调整线程数**: 根据CPU核心数调整 `-t` 参数
2. **优化缓冲区**: 修改 `BUFFER_SIZE` 常量
3. **调整连接数**: 修改 `MAX_CLIENTS` 常量
4. **启用优化**: 使用 `-O2` 或 `-O3` 编译选项

## 安全注意事项

1. **生产环境**: 本服务器仅用于学习和测试
2. **网络安全**: 添加防火墙和访问控制
3. **输入验证**: 加强URL和参数验证
4. **错误处理**: 避免信息泄露

---


项目结构
Multithreaded_network_server/
├── include/server.h          # 主头文件
├── src/                      # 源代码目录
│   ├── main.c               # 程序入口
│   ├── server.c             # 服务器核心
│   ├── epoll_handler.c      # epoll事件处理
│   ├── thread_pool.c        # 线程池实现
│   ├── http_parser.c        # HTTP协议解析
│   ├── http_handler.c       # HTTP请求处理
│   ├── static_handler.c     # 静态文件处理
│   └── utils.c              # 工具函数
├── static/                   # 静态文件目录
│   ├── index.html           # 示例页面
│   ├── style.css            # CSS样式
│   └── script.js            # JavaScript
├── Makefile                  # Linux编译配置
├── Makefile.win             # Windows编译配置
├── test_server.sh           # Linux测试脚本
├── test_server.bat          # Windows测试脚本
├── README.md                # 项目说明
├── USAGE.md                 # 使用指南
└── PROJECT_SUMMARY.md       # 项目总结