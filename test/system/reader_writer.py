#!/usr/bin/env python3

from aether import AetherClient

from test_utils import sysarg
from test_utils import sysargint

def setup():
  global reader, writer

  host = sysarg(1, "localhost")
  port = sysargint(2, 3000)

  print("Running Reader & Writer testing (server {}:{})".format(host, port))

  reader = AetherClient(host, port, "READER")
  reader.connect()

  writer = AetherClient(host, port, "WRITER")
  writer.connect()

def clean_up():
  writer.close()
  reader.close()

def test_rw_pair():
  writer.test_command("RMALL", [ "+OK" ]) # Clean slate
  reader.test_command("LIST", [
    "$2",
    "[]",
  ])

  # Set 3 keys
  writer.test_command("SET key_0  value0", [ "+OK" ]),
  writer.test_command("SET key_1  value1", [ "+OK" ]),

  # Check if the keys are being listed
  reader.test_command("LIST", [
    "$20",
    "[ \"key_0\", \"key_1\" ]"
  ])

  # Check if they are recorded correctly
  reader.test_command("GET key_1", [
    "$6",
    "value1"
  ])
  reader.test_command("GET key_0", [
    "$6",
    "value0"
  ])

  # Remove one of those keys
  writer.test_command("RM key_0", [ "+OK" ])

  # Make sure it disapears
  reader.test_command("LIST", [
    "$11",
    "[ \"key_1\" ]",
  ])

def main():
  setup()
  test_rw_pair()
  clean_up()

if __name__=="__main__":
  main()
