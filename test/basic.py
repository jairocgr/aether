import socket
import os
import sys

def eprint(*args, **kwargs):
    print(*args, file=sys.stderr, **kwargs)

tested_instance = os.environ['TESTED_INSTANCE'].split(":")
host = tested_instance[0]
port = int(tested_instance[1])

s = socket.socket(socket.AF_INET)
s.connect((host, port))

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

commads = [
  ("PING",  [ "+PONG" ]),
  ("RMALL", [ "+OK" ]),

  ("LIST", [
    "$2",
    "[]",
  ]),

  ("SET key_0  value0", [ "+OK" ]),
  ("SET key_1  \"Y7zI$yçãóà4U[_+ezchI  [\{pH[8t^a.2B|p\"", [ "+OK" ]),
  ("SET key_2  value2", [ "+OK" ]),

  ("LIST", [
    "$29",
    "[ \"key_0\", \"key_1\", \"key_2\" ]"
  ]),

  ("GET key_1", [
    "$41",
    "Y7zI$yçãóà4U[_+ezchI  [\{pH[8t^a.2B|p"
  ]),

  ("GET key_2", [
    "$6",
    "value2"
  ]),

  ("RM key_2", [ "+OK" ]),

  ("LIST", [
    "$20",
    "[ \"key_0\", \"key_1\" ]",
  ]),

  ("ping",  [ "+PONG" ]),
  ("EXIT",  [ "+BYE" ]),
]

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
