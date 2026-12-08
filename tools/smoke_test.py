#!/usr/bin/env python3
"""Black-box checks for the chat server's multi-client protocol."""

import argparse
import json
import os
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path


class ChatClient:
    def __init__(self, host, port, name):
        self.name = name
        self.sock = socket.create_connection((host, port), timeout=2.0)
        self.sock.settimeout(0.25)
        self.buffer = b""
        self.pending = []
        self.send({"type": "login", "username": name})
        welcome = self.wait_for(lambda p: p.get("type") in ("welcome", "error"), 3.0)
        if welcome.get("type") == "error":
            self.sock.close()
            raise AssertionError("login rejected for %s: %s" % (name, welcome.get("message")))
        if welcome.get("username") != name:
            raise AssertionError("unexpected welcome packet: %r" % welcome)

    def send(self, packet):
        self.sock.sendall(self.encode(packet))

    @staticmethod
    def encode(packet):
        return json.dumps(packet, ensure_ascii=False, separators=(",", ":")).encode("utf-8") + b"\n"

    def send_fragmented(self, packet):
        frame = self.encode(packet)
        self.sock.sendall(frame[:3])
        time.sleep(0.05)
        self.sock.sendall(frame[3:])

    def send_batch(self, packets):
        self.sock.sendall(b"".join(self.encode(packet) for packet in packets))

    def _read_packets(self, timeout):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                chunk = self.sock.recv(65536)
                if not chunk:
                    return
                self.buffer += chunk
                while b"\n" in self.buffer:
                    line, self.buffer = self.buffer.split(b"\n", 1)
                    if line.strip():
                        self.pending.append(json.loads(line.decode("utf-8")))
            except socket.timeout:
                continue

    def wait_for(self, predicate, timeout=3.0):
        deadline = time.monotonic() + timeout
        while True:
            for index, packet in enumerate(self.pending):
                if predicate(packet):
                    return self.pending.pop(index)
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise AssertionError("timed out waiting for a packet for %s; pending=%r" % (self.name, self.pending))
            self._read_packets(min(remaining, 0.35))

    def wait_for_users(self, expected, timeout=4.0):
        expected = sorted(expected, key=str.casefold)
        return self.wait_for(lambda p: p.get("type") == "users" and p.get("users") == expected, timeout)

    def drain(self, quiet_period=0.2):
        self._read_packets(quiet_period)
        packets, self.pending = self.pending, []
        return packets

    def close_abruptly(self):
        try:
            self.sock.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass
        self.sock.close()


def choose_port():
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def wait_server(host, port, process):
    deadline = time.monotonic() + 8.0
    while time.monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError("server exited during startup (code %s)" % process.returncode)
        try:
            with socket.create_connection((host, port), timeout=0.2):
                return
        except OSError:
            time.sleep(0.1)
    raise RuntimeError("server did not begin listening")


def run_checks(server_exe, qt_bin=None, log_output=None):
    host = "127.0.0.1"
    port = choose_port()
    env = os.environ.copy()
    env["QT_QPA_PLATFORM"] = "offscreen"
    env["PYTHONIOENCODING"] = "utf-8"
    if log_output:
        log_path = Path(log_output).resolve()
        log_path.parent.mkdir(parents=True, exist_ok=True)
    else:
        log_path = Path(tempfile.gettempdir()) / ("chatroom-smoke-%s.log" % os.getpid())
    conflict_log = Path(tempfile.gettempdir()) / ("chatroom-conflict-%s.log" % os.getpid())
    for path in (log_path, conflict_log):
        if path.exists():
            path.unlink()
    if qt_bin:
        qt_bin = str(Path(qt_bin).resolve())
        env["PATH"] = qt_bin + os.pathsep + env.get("PATH", "")
        env["QT_PLUGIN_PATH"] = str(Path(qt_bin).parent / "plugins")

    def launch_server():
        return subprocess.Popen(
            [str(server_exe), "--headless", "--port", str(port), "--log-file", str(log_path)],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            encoding="utf-8",
            errors="replace",
            env=env,
        )

    process = launch_server()
    clients = []
    try:
        wait_server(host, port, process)
        conflict = subprocess.run(
            [str(server_exe), "--headless", "--port", str(port), "--log-file", str(conflict_log)],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            env=env,
            timeout=5,
        )
        if conflict.returncode != 3:
            raise AssertionError("server did not reject an occupied port (exit code %s)" % conflict.returncode)
        print("PASS: second server was refused on an occupied port")
        # Readiness probe connects without logging in; the server removes it on close.
        time.sleep(0.15)
        alice = ChatClient(host, port, "Alice")
        clients.append(alice)
        bob = ChatClient(host, port, "Bob")
        clients.append(bob)
        carol = ChatClient(host, port, "Carol")
        clients.append(carol)
        everyone = ["Alice", "Bob", "Carol"]
        for client in clients:
            client.wait_for_users(everyone)
        print("PASS: three clients logged in; all user lists converged")

        for client in clients:
            client.drain()
        try:
            ChatClient(host, port, "Alice")
        except AssertionError as exc:
            if "login rejected" not in str(exc):
                raise
        else:
            raise AssertionError("duplicate nickname was not rejected")
        time.sleep(0.25)
        for client in clients:
            updated_lists = [p for p in client.drain() if p.get("type") == "users"]
            if updated_lists:
                raise AssertionError("duplicate login unexpectedly broadcast a user-list update: %r" % updated_lists)
        print("PASS: duplicate nickname was rejected without changing the online list")

        # Broadcast is delivered once to each logged-in socket, including its sender.
        for client in clients:
            client.drain()
        alice.send_fragmented({"type": "message", "text": "broadcast-check-001"})
        for client in clients:
            client.wait_for(lambda p: p.get("type") == "broadcast" and p.get("text") == "broadcast-check-001")
        duplicates = 0
        for client in clients:
            duplicates += sum(1 for p in client.drain() if p.get("type") == "broadcast" and p.get("text") == "broadcast-check-001")
        if duplicates:
            raise AssertionError("broadcast delivered more than once to a client")
        batch = [
            {"type": "message", "text": "rapid-check-001"},
            {"type": "message", "text": "rapid-check-002"},
        ]
        bob.send_batch(batch)
        for client in clients:
            for text in ("rapid-check-001", "rapid-check-002"):
                client.wait_for(lambda p, text=text: p.get("type") == "broadcast" and p.get("text") == text)
        print("PASS: fragmented and coalesced TCP frames were parsed; broadcasts reached each client once")

        # A private message reaches its target and sender echo, but not a third client.
        for client in clients:
            client.drain()
        alice.send({"type": "private", "recipient": "Bob", "text": "private-check-002"})
        for client in (alice, bob):
            client.wait_for(lambda p: p.get("type") == "private" and p.get("text") == "private-check-002")
        if any(p.get("type") == "private" and p.get("text") == "private-check-002" for p in carol.drain(0.4)):
            raise AssertionError("private message was visible to a non-recipient")
        print("PASS: private message reached sender and recipient only")

        # Normal client exit updates the remaining clients' shared list.
        for client in clients:
            client.drain()
        carol.send({"type": "logout"})
        for client in (alice, bob):
            client.wait_for_users(["Alice", "Bob"])
        carol.sock.settimeout(2.0)
        try:
            closed_data = carol.sock.recv(1)
        except ConnectionResetError:
            closed_data = b""
        if closed_data != b"":
            raise AssertionError("server did not close the socket after logout")
        carol.close_abruptly()
        clients.remove(carol)
        print("PASS: explicit logout removed the user from all lists")

        # Simulate a process crash / network loss without sending a logout packet.
        alice.drain()
        bob.close_abruptly()
        clients.remove(bob)
        alice.wait_for_users(["Alice"])
        alice.send({"type": "message", "text": "after-disconnect-check-003"})
        alice.wait_for(lambda p: p.get("type") == "broadcast" and p.get("text") == "after-disconnect-check-003")
        print("PASS: abrupt disconnect cleaned up the user; the remaining session stayed usable")

        # Simulate a server shutdown, observe client disconnection, then restart on the same port.
        process.terminate()
        process.communicate(timeout=4)
        alice.sock.settimeout(2.0)
        try:
            shutdown_data = alice.sock.recv(1)
        except ConnectionResetError:
            shutdown_data = b""  # Windows may report a reset instead of a clean EOF on process shutdown.
        if shutdown_data != b"":
            raise AssertionError("client received unexpected data after server shutdown")
        alice.close_abruptly()
        clients.remove(alice)
        process = launch_server()
        wait_server(host, port, process)
        time.sleep(0.15)
        reconnected = ChatClient(host, port, "Alice")
        clients.append(reconnected)
        reconnected.wait_for_users(["Alice"])
        print("PASS: client observed server shutdown; server restarted and accepted a reconnection")
    finally:
        for client in clients:
            try:
                client.close_abruptly()
            except Exception:
                pass
        if process.poll() is None:
            process.terminate()
        try:
            output, _ = process.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
            output, _ = process.communicate()
        print("\n--- server log ---")
        if log_path.is_file():
            print(log_path.read_text(encoding="utf-8", errors="replace").rstrip())
            if not log_output and log_path.exists():
                log_path.unlink()
        if conflict_log.is_file():
            conflict_log.unlink()
        elif output.strip():
            print(output.rstrip())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--server", required=True, help="path to the built chat_server executable")
    parser.add_argument("--qt-bin", help="Qt bin directory to add to PATH, for example Qt/6.9.1/mingw_64/bin")
    parser.add_argument("--log-output", help="keep the server event log at this path")
    args = parser.parse_args()
    server_exe = Path(args.server).resolve()
    if not server_exe.is_file():
        parser.error("server executable not found: %s" % server_exe)
    try:
        run_checks(server_exe, args.qt_bin, args.log_output)
    except Exception as exc:
        print("FAIL:", exc, file=sys.stderr)
        raise


if __name__ == "__main__":
    main()
