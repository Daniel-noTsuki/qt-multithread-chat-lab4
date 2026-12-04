# 多线程聊天室实验工程

GitHub 仓库：<https://github.com/Daniel-noTsuki/qt-multithread-chat-lab4>

工程包含 `server` 和 `client` 两个 Qt Widgets 子项目。服务器为每个 TCP 连接创建一个 `ClientWorker`，并把它移动到独立 `QThread`；服务器主线程只维护用户表和消息路由。`QSemaphore` 将同时在线的连接数限制为 3，超限连接会被拒绝并写入服务器日志。客户端和服务器使用“每行一个紧凑 JSON 对象”的帧格式，能够处理广播、私聊、粘包、拆包、正常退出和异常断开。客户端把套接字错误映射成中文提示，并支持服务器恢复后重新连接。

## 构建

```bash
qmake ChatRoomLab.pro
make -j4
```

套接字错误信号使用版本条件分支：Qt 5.15及以上连接 `errorOccurred`，Qt 5.12连接旧版 `error` 信号。本次只在macOS、Qt 5.15.19下完成构建和运行验证，尚未在Qt 5.12.11二进制环境中实际编译。

## 运行

```bash
./server/ChatServer.app/Contents/MacOS/ChatServer --auto-start --port 45454
./client/ChatClient.app/Contents/MacOS/ChatClient --host 127.0.0.1 --port 45454 --name 海棠 --auto-connect
```

再启动两个客户端并使用不同昵称，即可测试广播、私聊、用户列表同步和异常断线。

无界面自动化测试使用：

```bash
./server/ChatServer.app/Contents/MacOS/ChatServer --headless --port 45454
python3 tests/multiclient_test.py
```
