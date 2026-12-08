"""Coordinator (System 1) for 500 x 500 matrix multiplication.

Usage:
  python main.py <worker_ip> [port]           # Coordinator and one worker
  python main.py <ip1>:<port1> <ip2>:<port2>  # Two remote workers
"""

import random
import socket
import sys
import time
from concurrent.futures import ThreadPoolExecutor

from common import N, SEED, multiply, recv_msg, send_msg


def make_matrices():
    random.seed(SEED)
    A = [[random.randint(0, 9) for _ in range(N)] for _ in range(N)]
    B = [[random.randint(0, 9) for _ in range(N)] for _ in range(N)]
    return A, B


def parse(addr):
    host, _, port = addr.partition(":")
    return host, int(port) if port else 5000


def remote_multiply(addr, rows, B):
    host, port = parse(addr)
    with socket.create_connection((host, port), timeout=30) as sock:
        sock.settimeout(120)
        send_msg(sock, {"rows": rows, "B": B})
        return recv_msg(sock)["result"]


def distributed(A, B, workers):
    half = len(A) // 2
    top, bottom = A[:half], A[half:]

    with ThreadPoolExecutor(max_workers=len(workers)) as executor:
        if len(workers) == 1:
            bottom_job = executor.submit(remote_multiply, workers[0], bottom, B)
            top_result = multiply(top, B)
        else:
            top_job = executor.submit(remote_multiply, workers[0], top, B)
            bottom_job = executor.submit(remote_multiply, workers[1], bottom, B)
            top_result = top_job.result()
        return top_result + bottom_job.result()


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1

    args = sys.argv[1:]
    if len(args) == 2 and args[1].isdigit():
        workers = [f"{args[0]}:{args[1]}"]
    else:
        workers = args[:2]
    A, B = make_matrices()

    start = time.perf_counter()
    single = multiply(A, B)
    single_time = time.perf_counter() - start

    start = time.perf_counter()
    try:
        dist = distributed(A, B, workers)
    except OSError as exc:
        print(f"Worker communication failed: {exc}", file=sys.stderr)
        return 1
    dist_time = time.perf_counter() - start

    results_match = single == dist
    print(f"Matrix size          : {N} x {N}")
    print(f"Results match        : {results_match}")
    print(f"Single-system time   : {single_time * 1000:.3f} ms")
    print(f"Distributed time     : {dist_time * 1000:.3f} ms")
    print(f"Speedup (single / distributed): {single_time / dist_time:.2f}x")
    return 0 if results_match else 1


if __name__ == "__main__":
    sys.exit(main())
