import json
import struct

N = 500
SEED = 42


def send_msg(sock, obj):
    """Serialize obj to JSON and send it with a 4-byte length prefix."""
    data = json.dumps(obj).encode("utf-8")
    sock.sendall(struct.pack(">I", len(data)) + data)


def _recv_exact(sock, n):
    buf = bytearray()
    while len(buf) < n:
        chunk = sock.recv(n - len(buf))
        if not chunk:
            raise ConnectionError("Connection closed early")
        buf.extend(chunk)
    return buf


def recv_msg(sock):
    """Receive one length-prefixed JSON message."""
    (length,) = struct.unpack(">I", _recv_exact(sock, 4))
    return json.loads(_recv_exact(sock, length).decode("utf-8"))


def multiply(a_rows, b):
    """Multiply (r x m) by (m x p) in plain Python. Returns r x p."""
    m, p = len(b), len(b[0])
    result = []
    for row in a_rows:
        out = [0] * p
        for k in range(m):
            a_ik = row[k]
            b_k = b[k]
            for j in range(p):
                out[j] += a_ik * b_k[j]
        result.append(out)
    return result
