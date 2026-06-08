# FileTransfer - 跨平台文件传输工具

基于 **Qt 6** 开发的跨平台局域网文件传输工具，支持文件发送与接收，操作简单，界面简洁。

## 功能特点

- **TCP 协议传输**：基于 TCP Socket 实现稳定可靠的文件传输
- **双向传输**：同时支持发送和接收文件
- **实时进度**：显示文件传输进度和日志
- **跨平台**：基于 Qt 框架，支持 Windows、macOS、Linux
- **简洁界面**：直观的图形用户界面，操作便捷

## 使用说明

### 环境要求

- Qt 6.x (需要 `core` `gui` `network` `widgets` 模块)
- C++17 编译器
- CMake 或 qmake

### 编译运行

```bash
qmake FileTransfer.pro
make
./FileTransfer
```

或者用 Qt Creator 打开 `FileTransfer.pro` 直接编译运行。

### 使用步骤

1. **发送端**：点击"选择文件"选择要发送的文件，输入接收方的 IP 地址，点击"发送文件"
2. **接收端**：启动程序后自动监听 **8888** 端口，等待发送端连接即可自动接收

## 项目结构

```
FileTransfer/
├── main.cpp          # 程序入口
├── mainwindow.h      # 主窗口头文件
├── mainwindow.cpp    # 主窗口实现
├── FileTransfer.pro  # Qt 项目文件
└── README.md
```

## 协议说明

- 默认端口：`8888`
- 传输协议：自定义文件头（文件名长度 + 文件名 + 文件大小）+ 文件数据流
