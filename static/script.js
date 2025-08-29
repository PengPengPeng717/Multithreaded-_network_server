// 全局变量
let loadTestInterval = null;
let requestCount = 0;
let successCount = 0;
let totalResponseTime = 0;

// API测试函数
async function getStatus() {
    const resultElement = document.getElementById('status-result');
    resultElement.textContent = '加载中...';
    
    try {
        const startTime = performance.now();
        const response = await fetch('/api/status');
        const endTime = performance.now();
        
        if (response.ok) {
            const data = await response.json();
            resultElement.textContent = JSON.stringify(data, null, 2);
            console.log(`状态API响应时间: ${(endTime - startTime).toFixed(2)}ms`);
        } else {
            resultElement.textContent = `错误: ${response.status} ${response.statusText}`;
        }
    } catch (error) {
        resultElement.textContent = `请求失败: ${error.message}`;
        console.error('状态API请求失败:', error);
    }
}

async function sendEcho() {
    const inputElement = document.getElementById('echo-input');
    const resultElement = document.getElementById('echo-result');
    const message = inputElement.value.trim();
    
    if (!message) {
        resultElement.textContent = '请输入消息';
        return;
    }
    
    resultElement.textContent = '发送中...';
    
    try {
        const startTime = performance.now();
        const response = await fetch(`/api/echo?msg=${encodeURIComponent(message)}`);
        const endTime = performance.now();
        
        if (response.ok) {
            const data = await response.json();
            resultElement.textContent = JSON.stringify(data, null, 2);
            console.log(`回显API响应时间: ${(endTime - startTime).toFixed(2)}ms`);
        } else {
            resultElement.textContent = `错误: ${response.status} ${response.statusText}`;
        }
    } catch (error) {
        resultElement.textContent = `请求失败: ${error.message}`;
        console.error('回显API请求失败:', error);
    }
}

// 性能测试函数
function startLoadTest() {
    if (loadTestInterval) {
        alert('测试已在运行中');
        return;
    }
    
    // 重置计数器
    requestCount = 0;
    successCount = 0;
    totalResponseTime = 0;
    
    // 更新状态
    document.getElementById('test-status').textContent = '运行中';
    document.getElementById('test-status').style.background = '#d4edda';
    document.getElementById('test-status').style.color = '#155724';
    
    // 开始压力测试
    loadTestInterval = setInterval(async () => {
        await performLoadTest();
    }, 100); // 每100ms发送一个请求
    
    console.log('压力测试已开始');
}

function stopLoadTest() {
    if (loadTestInterval) {
        clearInterval(loadTestInterval);
        loadTestInterval = null;
        
        // 更新状态
        document.getElementById('test-status').textContent = '已停止';
        document.getElementById('test-status').style.background = '#f8d7da';
        document.getElementById('test-status').style.color = '#721c24';
        
        console.log('压力测试已停止');
    }
}

async function performLoadTest() {
    const startTime = performance.now();
    
    try {
        const response = await fetch('/api/status');
        const endTime = performance.now();
        
        requestCount++;
        
        if (response.ok) {
            successCount++;
            totalResponseTime += (endTime - startTime);
        }
        
        // 更新显示
        updateTestResults();
        
    } catch (error) {
        requestCount++;
        console.error('压力测试请求失败:', error);
        updateTestResults();
    }
}

function updateTestResults() {
    document.getElementById('request-count').textContent = requestCount;
    
    const successRate = requestCount > 0 ? ((successCount / requestCount) * 100).toFixed(1) : 0;
    document.getElementById('success-rate').textContent = successRate + '%';
    
    const avgResponseTime = successCount > 0 ? (totalResponseTime / successCount).toFixed(2) : 0;
    document.getElementById('avg-response-time').textContent = avgResponseTime + 'ms';
}

// 页面加载完成后的初始化
document.addEventListener('DOMContentLoaded', function() {
    console.log('多线程网络服务器前端已加载');
    
    // 自动获取一次状态
    setTimeout(getStatus, 1000);
    
    // 添加键盘事件监听
    document.getElementById('echo-input').addEventListener('keypress', function(e) {
        if (e.key === 'Enter') {
            sendEcho();
        }
    });
    
    // 添加页面可见性变化监听
    document.addEventListener('visibilitychange', function() {
        if (document.hidden && loadTestInterval) {
            // 页面隐藏时停止测试
            stopLoadTest();
        }
    });
});

// 工具函数
function formatBytes(bytes) {
    if (bytes === 0) return '0 Bytes';
    const k = 1024;
    const sizes = ['Bytes', 'KB', 'MB', 'GB'];
    const i = Math.floor(Math.log(bytes) / Math.log(k));
    return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
}

function formatTime(seconds) {
    if (seconds < 60) return seconds + '秒';
    if (seconds < 3600) return Math.floor(seconds / 60) + '分钟';
    return Math.floor(seconds / 3600) + '小时';
}

// 错误处理
window.addEventListener('error', function(e) {
    console.error('JavaScript错误:', e.error);
});

window.addEventListener('unhandledrejection', function(e) {
    console.error('未处理的Promise拒绝:', e.reason);
});

// 性能监控
if ('performance' in window) {
    // 监控页面加载性能
    window.addEventListener('load', function() {
        const perfData = performance.getEntriesByType('navigation')[0];
        console.log('页面加载时间:', perfData.loadEventEnd - perfData.loadEventStart, 'ms');
        console.log('DOM内容加载时间:', perfData.domContentLoadedEventEnd - perfData.domContentLoadedEventStart, 'ms');
    });
}
