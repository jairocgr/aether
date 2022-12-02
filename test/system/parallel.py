#!/usr/bin/env python3

from aether import AetherClient
from threading import Thread
from test_utils import SpawnThread
from test_utils import eprint
from test_utils import sysarg
from test_utils import sysargint

import random

MAX_THREADS          = 32  # Number of threads
KEYS_PER_THREAD      = 128 # Number of keys worked on per thread
TIMEOUT_PER_THREAD   = 32  # Max duration time per threads
RANDOM_STRING_FACTOR = 8   # Multiplier used to determine the test string size

def gen_string(string_size):
  random_string = ''
  for _ in range(string_size):
    # Random int from ascii 65 to 90
    random_integer = random.randint(65, 90)
    random_string += (chr(random_integer))
  return str(random_string)

def setup():
  global host, port
  host = sysarg(1, "localhost")
  port = sysargint(2, 3000)
  print("Running parallel testing (server {}:{})".format(host, port))

def read_and_write(spawn_thread):

  thread_no = spawn_thread.number

  print("Inside read_and_write ({})".format(spawn_thread.name))

  reader = AetherClient(host, port, "READER-{}".format(thread_no))
  reader.verbose = False
  reader.connect()

  writer = AetherClient(host, port, "WRITER-{}".format(thread_no))
  writer.verbose = False
  writer.connect()

  print("Working with {} keys ({})".format(KEYS_PER_THREAD, spawn_thread.name))

  key_prefix = "key__{}".format(thread_no)

  for i in range(KEYS_PER_THREAD):
    key = key_prefix + "__" + str(i)
    string = gen_string(i * RANDOM_STRING_FACTOR)
    writer.test_command("SET " + key + "  '"+string+"'", [ "+OK" ])
    reader.test_command("GET " + key, [
      "$" + (str(len(string))),
      string
    ])

  for i in range(0, KEYS_PER_THREAD):
    key = key_prefix + "__" + str(i)
    writer.test_command("rm " + key , [ "+OK" ])
    reader.test_command("GET " + key, [
      "-KEY_NOT_FOUND Key \"{}\" not found!".format(key)
    ])

  writer.close()
  reader.close()

  print("read_and_write ended ({})".format(spawn_thread.name))


def spawn_pairs(npairs):
  global threads
  threads = []
  for thread_no in range(npairs):
    t = SpawnThread(thread_no, read_and_write)
    t.start()
    threads.append(t)

def wait4all():
  for i, thread in enumerate(threads):
    thread.join(TIMEOUT_PER_THREAD)

def print_results():
  failures = []
  for i, thread in enumerate(threads):
    if not thread.success:
      failures.append(thread)

  if len(failures) == 0:
    print("SUCCESS: All {} threads end successfully!".format(len(threads)))
  else:
    for i, thread in enumerate(failures):
      eprint("FAIL: {} fail".format(thread.name))
    failmsg = "{} threads of {} failed!".format(len(failures), len(threads))
    eprint("FAIL: {}".format(failmsg))
    exit(64)

def main():
  setup()
  spawn_pairs(MAX_THREADS)
  wait4all()
  print_results()

if __name__=="__main__":
  main()
