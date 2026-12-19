import os
import socket
import subprocess
import time

with socket.socket() as probe:
    probe.bind(("127.0.0.1", 0))
    address = probe.getsockname()
env = dict(os.environ, MINI_PORT=str(address[1]))
server = subprocess.Popen(["./server"], env=env, stdout=subprocess.PIPE)
try:
    assert server.stdout.readline()
    with socket.create_connection(address, 3) as a, socket.create_connection(address, 3) as b:
        with a.makefile("rb") as reader:
            def check(command, expected):
                a.sendall((command + "\n").encode())
                actual = reader.readline().decode().rstrip("\n")
                assert actual == expected, (command, actual, expected)

            a.sendall(b"SE")
            b.sendall(b"PING\r\n")
            assert b.recv(1) == b"P"
            a.sendall(b"T nome Vitor Collatto\r\nGET nome\n")
            assert reader.readline() == b"OK\n"
            assert reader.readline() == b"Vitor Collatto\n"
            result = subprocess.check_output(["./client"], input="get nome\nquit\n",
                                             env=env, text=True, timeout=3)
            assert result == "Vitor Collatto\n"
            check("expire nome 10", "1")
            check("SET nome novo", "OK")
            check("ttl nome", "-1")
            check("DEL nome", "1")
            check("del nome", "0")
            check("get nome", "(nil)")
            check("set x", "ERR comando ou argumentos inválidos")
            check("expire x 99999999999999999999", "ERR comando ou argumentos inválidos")
            check("set x teste", "OK")
            check("expire x 1", "1")
            time.sleep(1.05)
            check("ttl x", "-2")
            check("set x " + "a"*4090, "OK")
            check("get x", "a"*4090)
finally:
    server.terminate()
    assert server.wait(timeout=3) == 0
print("TCP e cliente OK")
