/*
 * src/err.h — Error module
 *
 *
 * MIT License
 *
 * Copyright (c) 2021 @jairocgr
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stdio.h>
#include <string.h>

#include "err.h"
#include "mem.h"
#include "panic.h"

typedef struct error_entry {
  errcode code;
  char *label;
  char *message;
} error_entry;

static const error_entry error_table[] = {
  { ERR_TOKEN_TOO_BIG, "TOKEN_TOO_BIG", "Token length bigger than allowed" },
  { ERR_IO_READ,       "IO_READ",       "Reading error" },
  { ERR_IO_WRITE,      "IO_WRITE",      "Writing error" },
  { ERR_IO_AGAIN,      "IO_AGAIN",      "Read again" },
  { ERR_EOF,           "EOF",           "Reach the end of file or connection" },
  { ERR_PARSING,       "PARSING",       "Parsing error" },
  { ERR_KEY_NOT_FOUND, "KEY_NOT_FOUND", "Key not found"},
  { ERR_PROTOCOL,      "PROTOCOL",      "Comm protocol error"},
};

static const int ERROR_TABLE_SIZE = sizeof(error_table) / sizeof(error_entry);

static const char *get_err_label(errcode code)
{
  for (int i = 0; i < ERROR_TABLE_SIZE; i++) {
    if (error_table[i].code == code) {
      return error_table[i].label;
    }
  }

  panic("Invalid opcode '%i'", code);
}

static const char *get_err_message(errcode code)
{
  for (int i = 0; i < ERROR_TABLE_SIZE; i++) {
    if (error_table[i].code == code) {
      return error_table[i].message;
    }
  }

  panic("Invalid opcode '%i'", code);
}

error *new_error(errcode code)
{
  error *err = (error *) allocm(sizeof(error));
  err->code = code;
  strncpy(err->label,   get_err_label(code),   MAXLEN_ERROR_LABEL);
  strncpy(err->message, get_err_message(code), MAXLEN_ERROR_MESSAGE);
  return err;
}

void fmt_message(error **err, char *message, ...)
{
  error *e = *err;
  va_list args;
  va_start(args, message);
  vsnprintf(e->message, sizeof(e->message), message, args);
  va_end(args);
}

void read_errno(error **err)
{
  error *e = *err;
  e->no = errno;
}

void destroy_error(error **errr)
{
  error *err = *errr;

  if (err == NULL) {
    return;
  }

  mfree(err);
  *errr = NULL;
}

void put_error(error **err, errcode code)
{
  error *e = new_error(code);
  *err = e;
}

bool has_error(error **err)
{
  return (*err) != NULL;
}

void log_panic(char *msg, int line, char *file, const char *fn, ...)
{
  char output[256];

  va_list args;
  va_start(args, fn);
  vsnprintf(output, sizeof(output), msg, args);
  va_end(args);

  lg(ERR, "%s (%s:%i) / %s", fn, file, line, output);
}
