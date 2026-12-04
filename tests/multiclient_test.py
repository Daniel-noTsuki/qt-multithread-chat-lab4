#!/usr/bin/env python3
"""Against the real Qt server, verify multi-client and failure behavior."""

import json
import socket
import time

HOST = "127.0.0.1"
PORT = 45454


class ProbeClient:
    def __init__(self, name):
        self.name = name
        self.sock = socket.create_connection((HOST, PORT), timeout=2)
        self.sock.settimeout(0.25)
        self.buffer = b""
        self.send({"type": "login", "name": name})

    def send(self, obj):
        self.sock.sendall(json.dumps(obj, ensure_ascii=False, separators=(",", ":")).encode() + b"\n")

    def collect(self, duration=0.6):
        end = time.time() + duration
        messages = []
        while time.time() < end:
            try:
                chunk = self.sock.recv(65536)
                if not chunk:
                    break
                self.buffer += chunk
                while b"\n" in self.buffer:
                    line, self.buffer = self.buffer.split(b"\n", 1)
                    if line.strip():
                        messages.append(json.loads(line))
            except socket.timeout:
                pass
        return messages

    def close_gracefully(self):
        self.send({"type": "logout"})
        self.sock.close()

    def close_abruptly(self):
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, b"\x01\x00\x00\x00\x00\x00\x00\x00")
        self.sock.close()


def latest_user_count(messages):
    lists = [m["users"] for m in messages if m.get("type") == "userlist"]
    return len(lists[-1]) if lists else None


def main():
    clients = [ProbeClient(name) for name in ("海棠", "青禾", "远山")]
    time.sleep(0.2)
    initial = [client.collect() for client in clients]
    counts = [latest_user_count(items) for items in initial]
    assert counts == [3, 3, 3], counts
    print("PASS 1: 三个客户端同时在线，三端用户列表均为3人")

    extra = socket.create_connection((HOST, PORT), timeout=2)
    extra.settimeout(1)
    try:
        rejected = extra.recv(1) == b""
    except (ConnectionResetError, BrokenPipeError):
        rejected = True
    finally:
        extra.close()
    assert rejected, "第4个连接未被QSemaphore限制"

    clients[0].send({"type": "message", "text": "并发测试-唯一广播", "target": "所有人"})
    delivered = []
    for client in clients:
        items = client.collect()
        delivered.append(sum(1 for m in items if m.get("type") == "message" and m.get("text") == "并发测试-唯一广播"))
    assert delivered == [1, 1, 1], delivered
    print("PASS 2: 广播消息在三个客户端各出现1次，无重复、无遗漏")

    for index in range(20):
        clients[0].send({"type": "message", "text": f"rapid-{index:02d}", "target": "所有人"})
    rapid = clients[2].collect(1.0)
    rapid_texts = [m.get("text") for m in rapid if str(m.get("text", "")).startswith("rapid-")]
    assert rapid_texts == [f"rapid-{index:02d}" for index in range(20)], rapid_texts
    clients[0].collect(0.5)
    clients[1].collect(0.5)
    print("PASS 3: 连续发送20条消息，顺序正确且数量为20")

    clients[0].send({"type": "message", "text": "仅远山可见的私聊", "target": "远山"})
    private_items = [client.collect() for client in clients]
    private_delivered = [
        sum(
            1
            for message in items
            if message.get("type") == "message"
            and message.get("text") == "仅远山可见的私聊"
            and message.get("private") is True
            and message.get("target") == "远山"
        )
        for items in private_items
    ]
    assert private_delivered == [1, 0, 1], private_delivered

    clients[1].close_gracefully()
    time.sleep(0.3)
    left_after_graceful = clients[0].collect()
    assert latest_user_count(left_after_graceful) == 2, left_after_graceful
    print("PASS 4: 客户端主动退出后，在线列表更新为2人")

    clients[2].close_abruptly()
    time.sleep(0.4)
    left_after_abrupt = clients[0].collect()
    assert latest_user_count(left_after_abrupt) == 1, left_after_abrupt
    clients[0].send({"type": "message", "text": "异常断线后服务器仍可用", "target": "所有人"})
    survivor = clients[0].collect()
    assert sum(1 for m in survivor if m.get("text") == "异常断线后服务器仍可用") == 1
    print("PASS 5: 客户端异常断开后服务器未崩溃，剩余客户端仍可收发")
    print("PASS 6: 私聊只送达发送者和目标客户端，非目标客户端未收到")
    print("PASS 7: QSemaphore将并发连接上限限制为3，第4个连接被拒绝")

    clients[0].close_gracefully()


if __name__ == "__main__":
    main()
