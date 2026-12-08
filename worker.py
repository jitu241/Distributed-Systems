"""Run this on a worker machine: python worker.py [port]"""

import socket
import sys

from common import multiply, recv_msg, send_msg

port = int(sys.argv[1]) if len(sys.argv) > 1 else 5000

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
server.bind(("0.0.0.0", port))
server.listen()
print(f"Worker listening on port {port} ... (Ctrl+C to stop)")

while True:
    conn, addr = server.accept()
    with conn:
        job = recv_msg(conn)
        print(f"Got {len(job['rows'])} rows from {addr[0]}, computing...")
        partial = multiply(job["rows"], job["B"])
        send_msg(conn, {"result": partial})
        print("Result sent back.")
