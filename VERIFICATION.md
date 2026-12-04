# 本次验证记录

- 验证日期：2026-12-04
- 系统：macOS 27.2.1，arm64
- Qt：5.15.19（工程代码仅使用 Qt 5.12 已有接口）
- 构建命令：`qmake ChatRoomLab.pro && make -j4`
- 测试端口：45454

自动化多客户端测试结果：

```text
PASS 1: 三个客户端同时在线，三端用户列表均为3人
PASS 2: 广播消息在三个客户端各出现1次，无重复、无遗漏
PASS 3: 连续发送20条消息，顺序正确且数量为20
PASS 4: 客户端主动退出后，在线列表更新为2人
PASS 5: 客户端异常断开后服务器未崩溃，剩余客户端仍可收发
```

GitHub 公开仓库：<https://github.com/Daniel-noTsuki/qt-multithread-chat-lab4>，默认分支为 `main`，本记录已随源码推送。
