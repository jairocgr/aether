#!/usr/bin/env python3

from aether import AetherClient

from test_utils import sysarg
from test_utils import sysargint

import time

def setup():
  global server

  host = sysarg(1, "localhost")
  port = sysargint(2, 3000)

  print("Running basic testing (server {}:{})".format(host, port))

  server = AetherClient(host, port)
  server.connect()

def clean_up():
  server.close()

def test_ping():
  server.test_command("PING", [ "+PONG" ])
  server.test_command("ping", [ "+PONG" ])

def test_rw():
  server.test_command("RMALL", [ "+OK" ]) # Clean slate
  server.test_command("LIST", [
    "$2",
    "[]",
  ])

  # Set 3 keys
  server.test_command("SET key_0  value0", [ "+OK" ]),
  server.test_command("SET key_1  \"Y7zI$yçãóà4U[_+ezchI  [\{pH[8t^a.2B|p\"", [ "+OK" ]),
  server.test_command("SET key_2  value2", [ "+OK" ]),

  # Check if the keys are being listed
  server.test_command("LIST", [
    "$29",
    "[ \"key_0\", \"key_1\", \"key_2\" ]"
  ])

  # Check if they are recorded correctly
  server.test_command("GET key_1", [
    "$41",
    "Y7zI$yçãóà4U[_+ezchI  [\{pH[8t^a.2B|p"
  ])
  server.test_command("GET key_2", [
    "$6",
    "value2"
  ])
  server.test_command("GET key_0", [
    "$6",
    "value0"
  ])

  # Remove one of those keys
  server.test_command("RM key_2", [ "+OK" ])

  # Make sure it disapears
  server.test_command("LIST", [
    "$20",
    "[ \"key_0\", \"key_1\" ]",
  ])

def test_temp_key():
  ttl = 3 # Key should live for 3 seconds
  set_cmd = "SET tempkey '6895E9D1ACDC51F5B12ADF3F92D51' exp {}".format(ttl)
  server.test_command(set_cmd, [ "+OK" ])
  server.test_command("GET tempkey", [
    "$29",
    "6895E9D1ACDC51F5B12ADF3F92D51"
  ])

  time.sleep(ttl + 1) # Wait for key to expire

  server.test_command("GET tempkey", [
    "-KEY_NOT_FOUND Key \"tempkey\" not found!"
  ])

def test_exit():
  server.test_command("EXIT",  [ "+BYE" ])

def run(test_id):
  print("=> Running test {}".format(test_id))
  fnname = "test_" + test_id
  func = globals()[fnname]
  func()
  print("{} OK".format(fnname))
  print("")

def main():
  setup()
  run('ping')
  run('rw')
  run('temp_key')
  run('exit')
  clean_up()

if __name__=="__main__":
  main()
