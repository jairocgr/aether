
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>

#include <sys/stat.h>

#include "bus.h"
#include "test_utils.h"
#include "err.h"
#include "bool.h"
#include "mem.h"

static void test_empty_input(void);
static void test_short_string(void);
static void test_large_string(void);

int main(int argc, char **argv)
{
  RUNT(test_empty_input);
  RUNT(test_short_string);
  RUNT(test_large_string);
  ENDTEST();
}

#define SHORT_TEST_STRING "-c\0M@gFie6i>\rAZ1K.h=a`s<\"rdYqt9] \0@zçéàqü\b\f\a"
#define TMP_WRITE_FILE    "local/write.tmp"

static void test_empty_input(void)
{
  int fd  = open("test/bus/empty_input.txt", O_RDONLY);
  bus *bus = new_bus(fd, 64, BUS_DISK);
  error *err = NULL;
  nextch(bus, &err);
  if (err == NULL || err->code != ERR_EOF) {
    FAIL("expected EOF error from a empty file!");
  }
  destroy_bus(&bus);
  ASSERT_NULL(bus);
  mfree(err);
}

static void test_read(char *filepath, char *expected_chars, int length)
{
  int fd  = open(filepath, O_RDONLY);
  bus *bus = new_bus(fd, 32, BUS_DISK);
  error *err = NULL;
  char expected, given;

  for (int i = 0; i < length; i++) {
    expected = expected_chars[i];
    given = nextch(bus, &err);
    if (err != NULL) FAIL_ERR(err);
    if (expected != given) {
      FAIL("Expected char i=%i to be '%c' but was '%c'", i, expected, given);
    }
  }

  given = nextch(bus, &err);
  if (err == NULL || err->code != ERR_EOF) {
    FAIL("Expected last call to return EOF char");
  }

  destroy_error(&err);
  destroy_bus(&bus);
  ASSERT_NULL(bus);
}

static bool compare_files(char *filea, char *fileb)
{
  int ret;
  char cmd[64] = "";
  snprintf(cmd, sizeof(cmd), "cmp -s %s %s", filea, fileb);
  ret = system(cmd);
  if (ret == 0) return TRUE;
  if (errno != 0) FAIL("system(3) cmp errno=%i %s", errno, strerror(errno));
  return FALSE;
}

static void test_write(char *expected_file, char *write_payload, int len)
{
  int flags = O_WRONLY | O_CREAT | O_TRUNC;
  int mode  = S_IRUSR  | S_IWUSR | S_IRGRP | S_IWGRP;
  int fd  = open(TMP_WRITE_FILE, flags, mode);
  bus *bus = new_bus(fd, 32, BUS_DISK);
  error *err = NULL;

  for (int i = 0; i < len; i++) {
    writech(bus, write_payload[i], &err);
    if (err != NULL) FAIL_ERR(err);
  }

  flush_bus(bus, &err);
  if (err != NULL) FAIL_ERR(err);
  destroy_bus(&bus);
  ASSERT_NULL(bus);

  if (compare_files(TMP_WRITE_FILE, expected_file)) {} else {
    FAIL("Writen not equals to %s", expected_file);
  }
}

static void create_dir(const char *dirpath)
{
  struct stat st = {0};
  if (stat(dirpath, &st) == -1) {
    mkdir(dirpath, 0755);
  }
}

static void test_short_string(void)
{
  create_dir("local");
  int length = sizeof(SHORT_TEST_STRING);
  test_read("test/bus/short_string.txt", SHORT_TEST_STRING, length);
  test_write("test/bus/short_string.txt", SHORT_TEST_STRING, length);
}

static void test_large_string(void)
{
  int length = strlen(LARGE_TEST_STRING);
  test_read("test/bus/large_string.txt", LARGE_TEST_STRING, length);
  test_write("test/bus/large_string.txt", LARGE_TEST_STRING, length);
}
