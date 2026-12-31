#!/usr/bin/env python3
"""A DNS server and a question, for testing/netcheck.sh.

serve ADDR PORT ANSWER   answer every A query with ANSWER, for ever
ask NAME                 ask 127.0.0.1 for NAME's address and print it
"""
import random
import socket
import struct
import sys


def serve(addr, port, answer):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind((addr, port))
    while True:
        d, peer = s.recvfrom(4096)
        i = 12
        while d[i]:
            i += d[i] + 1
        end = i + 5
        a = d[i + 1:i + 3] == b"\0\1"
        r = d[:2] + b"\x81\x80\0\1" + struct.pack(">H", a) + bytes(4) + d[12:end]
        if a:
            r += b"\xc0\x0c\0\1\0\1\0\0\0\5\0\4" + socket.inet_aton(answer)
        s.sendto(r, peer)


def ask(name):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(5)
    q = b"".join(bytes([len(x)]) + x.encode() for x in name.split("."))
    s.sendto(struct.pack(">HHHHHH", random.randrange(65536), 0x100, 1, 0, 0, 0)
             + q + b"\0\0\1\0\1", ("127.0.0.1", 53))
    try:
        d = s.recv(4096)
    except (socket.timeout, OSError):
        return "nothing"
    return socket.inet_ntoa(d[-4:]) if d[6:8] != b"\0\0" else "rcode %d" % (d[3] & 15)


if sys.argv[1] == "serve":
    serve(sys.argv[2], int(sys.argv[3]), sys.argv[4])
else:
    print(ask(sys.argv[2]))
