import socket
import os
import sys
import time

tested_instance = os.environ['TESTED_INSTANCE'].split(":")
host = tested_instance[0]
port = int(tested_instance[1])

max_iterations = int(os.environ['ITERATIONS'])

pid = os.getpid()

s = socket.socket(socket.AF_INET)

def read_byte(s):
  bytes = s.recv(1)
  return bytes[0]

LINE_FEED = 10 # ASCII for line-feed ()
def read_line_from(s):
  read_data = []
  while True:
    byte = read_byte(s)
    print("<read byte {}".format(byte))
    read_data.append(byte)
    if byte == LINE_FEED:
      break
  print("<read bytes {}".format(read_data))
  str = bytes(read_data).decode("utf-8")
  print("<read string {}".format(str.encode()))
  return str

def eprint(*args, **kwargs):
  print(*args, file=sys.stderr, **kwargs)

commads = [
  ("PING",  [ "+PONG" ]),

  ("SET key_{}_0  87DB61DEA64D23DA14F29F2D351F2".format(pid), [ "+OK" ]),

  ("GET key_{}_0".format(pid), [
    "$29",
    "87DB61DEA64D23DA14F29F2D351F2"
  ]),

  ("rm key_{}_0".format(pid), [ "+OK" ]),

  ("GET key_{}_0".format(pid), [
    "-KEY_NOT_FOUND Key \"key_{}_0\" not found!".format(pid)
  ]),

  ("ping",  [ "+PONG" ]),
  ("EXIT",  [ "+BYE" ]),
]

for i in range(1, max_iterations):
  print("-- iteration {} of {}".format(i, max_iterations))
  start = time.time()
  s = socket.socket(socket.AF_INET)
  s.connect((host, port))
  for i, command in enumerate(commads):
    sent = command[0] + "\r\n"
    expected_lines = command[1]
    print(">sending command #{} {}".format(i+1, sent.encode()))
    s.sendall(sent.encode())
    for i, expected in enumerate(expected_lines):
      expected = expected + "\r\n"
      recvd = read_line_from(s)
      print("<rcvd {}".format(recvd.encode()))
      print("<expc {}".format(expected.encode()))
      if recvd != expected:
        eprint("")
        eprint(" FAIL: Received data not as expected")
        eprint("")
        exit(32)
    print("")
  s.close()
  end = time.time()
  print("duration {} seconds".format(end - start))
  print("")
