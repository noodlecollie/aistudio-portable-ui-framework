#!/usr/bin/env python3
# Generated using Google AI Studio (2026-12-12).
"""
Cui Host-Side QEMU Automated Runner for Windows NT 3.1.

Workflow:
  1. Creates a disposable qcow2 overlay backed by the user's golden NT 3.1 VM image.
  2. Boots `qemu-system-i386` with `-M pc -cpu 486` (avoiding NT 3.1 CPUID BSODs),
     headless display, user-mode TCP port forwarding to the guest agent (port 9000),
     and `-loadvm <snapshot>` for fast deterministic starts.
  3. Sends the compiled NT 3.1 PE32 test binary over TCP, executes it on the live
     NT 3.1 desktop, captures stdout/stderr + exit code (and optional screendump).
  4. Shuts down QEMU, removes the temporary overlay, and exits with the test code.
"""

import argparse
import os
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time

AGENT_MAGIC = 0x54495543  # 'CUIT'


def pick_free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def recv_exact(sock: socket.socket, n: int) -> bytes:
    chunks = []
    got = 0
    while got < n:
        chunk = sock.recv(n - got)
        if not chunk:
            raise ConnectionError(f"Unexpected EOF after {got}/{n} bytes")
        chunks.append(chunk)
        got += len(chunk)
    return b"".join(chunks)


def connect_with_retry(port: int, timeout_s: float) -> socket.socket:
    deadline = time.monotonic() + timeout_s
    last_err = None
    while time.monotonic() < deadline:
        try:
            sock = socket.create_connection(("127.0.0.1", port), timeout=5.0)
            return sock
        except OSError as exc:
            last_err = exc
            time.sleep(0.5)
    raise TimeoutError(f"Timed out connecting to NT 3.1 guest agent on port {port}: {last_err}")


def run_test_in_qemu(
    golden_image: str,
    snapshot: str,
    binary_path: str,
    nic_model: str,
    timeout_s: float,
    screenshot_out: str = "",
) -> int:
    qemu_bin = shutil.which("qemu-system-i386")
    qemu_img = shutil.which("qemu-img")
    if not qemu_bin or not qemu_img:
        print("Error: qemu-system-i386 and qemu-img must be installed on PATH.", file=sys.stderr)
        return 2

    if not os.path.isfile(golden_image):
        print(f"Error: Golden NT 3.1 VM image not found: {golden_image}", file=sys.stderr)
        return 2

    with open(binary_path, "rb") as f:
        exe_bytes = f.read()

    tmp_dir = tempfile.mkdtemp(prefix="cui_nt31_")
    overlay = os.path.join(tmp_dir, "overlay.qcow2")
    host_port = pick_free_port()
    mon_port = pick_free_port()
    proc = None

    try:
        subprocess.run(
            [
                qemu_img,
                "create",
                "-f",
                "qcow2",
                "-F",
                "qcow2",
                "-b",
                os.path.abspath(golden_image),
                overlay,
            ],
            check=True,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE,
        )

        qemu_cmd = [
            qemu_bin,
            "-name",
            "Cui-NT31-Test",
            "-M",
            "pc",
            "-m",
            "64",
            "-cpu",
            "486",
            "-drive",
            f"file={overlay},format=qcow2,if=ide,index=0",
            "-vga",
            "std",
            "-display",
            "none",
            "-net",
            f"nic,model={nic_model}",
            "-net",
            f"user,hostfwd=tcp:127.0.0.1:{host_port}-:9000",
            "-monitor",
            f"tcp:127.0.0.1:{mon_port},server,nowait",
            "-no-reboot",
        ]
        if snapshot:
            qemu_cmd.extend(["-loadvm", snapshot])

        proc = subprocess.Popen(
            qemu_cmd,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE,
        )

        sock = connect_with_retry(host_port, timeout_s=min(timeout_s, 45.0))
        with sock:
            sock.settimeout(timeout_s)
            sock.sendall(struct.pack("<II", AGENT_MAGIC, len(exe_bytes)))
            sock.sendall(exe_bytes)

            resp_hdr = recv_exact(sock, 8)
            exit_code, log_len = struct.unpack("<II", resp_hdr)
            output = recv_exact(sock, log_len) if log_len > 0 else b""

        if screenshot_out:
            try:
                with socket.create_connection(("127.0.0.1", mon_port), timeout=3.0) as mon:
                    mon.sendall(f"screendump {os.path.abspath(screenshot_out)}\n".encode("ascii"))
                    time.sleep(0.3)
            except OSError:
                pass

        if output:
            sys.stdout.write(output.decode("utf-8", errors="replace"))
            sys.stdout.flush()
        return int(exit_code)
    finally:
        if proc is not None:
            try:
                with socket.create_connection(("127.0.0.1", mon_port), timeout=1.0) as mon:
                    mon.sendall(b"quit\n")
            except OSError:
                pass
            try:
                proc.wait(timeout=5.0)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
        shutil.rmtree(tmp_dir, ignore_errors=True)


def main() -> int:
    parser = argparse.ArgumentParser(description="Run a compiled NT 3.1 test binary inside QEMU.")
    parser.add_argument("--image", required=True, help="Path to golden NT 3.1 qcow2 image")
    parser.add_argument("--snapshot", default="ready", help="Saved QEMU snapshot name (default: ready)")
    parser.add_argument("--binary", required=True, help="Path to PE32 NT 3.1 test executable")
    parser.add_argument("--nic", default="ne2k_isa", choices=["ne2k_isa", "pcnet"], help="QEMU NIC model")
    parser.add_argument("--timeout", type=float, default=90.0, help="Execution timeout in seconds")
    parser.add_argument("--screenshot", default="", help="Optional PPM path for QEMU screendump")
    args = parser.parse_args()

    return run_test_in_qemu(
        golden_image=args.image,
        snapshot=args.snapshot,
        binary_path=args.binary,
        nic_model=args.nic,
        timeout_s=args.timeout,
        screenshot_out=args.screenshot,
    )


if __name__ == "__main__":
    sys.exit(main())
