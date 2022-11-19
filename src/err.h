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

#ifndef __ERR_H
#define __ERR_H

#include <stdarg.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <stdbool.h>

#include "log.h"

#define has_errno(err) (err->no != 0)

#define log_err(err) \
  if (err->no == 0) \
    lg(ERR, "%s (%s:%i) / %s — %s", \
      __func__, \
      __FILE__, \
      __LINE__, \
      err->label, \
      err->message); \
  else \
    lg(ERR, "%s (%s:%i) / %s — %s (errno=%i %s)", \
      __func__, \
      __FILE__, \
      __LINE__, \
      err->label, \
      err->message, \
      err->no, \
      strerror(err->no));

#define ERROR -1

typedef enum errcode {
  ERR_MEMALLOC = 2,
  ERR_TOKEN_TOO_BIG = 16,
  ERR_IO_AGAIN = 31,
  ERR_IO_READ = 32,
  ERR_IO_WRITE = 33,

  ERR_OPEN_FILE = 128,

  ERR_TOKEN_READ = 2048,

  ERR_EOF = 3001,

  ERR_IO_INCOMPLETE_WRITE = 3004,

  ERR_CREATING_BACKUP_FILE = 4001,
  ERR_RENAMING_BKP_FILE = 4002,
  ERR_REMOVING_SNAPSHOT_FILE = 503,
  ERR_REMOVING_BACKUP_FILE = 4004,
  ERR_REMOVING_BCK_FILE = 4005,
  ERR_RENAMING_SNAP_FILE = 4006,

  ERR_PARSING = 5001,
  ERR_KEY_NOT_FOUND = 5002,

  ERR_PROTOCOL = 5003,
} errcode;

#define MAXLEN_ERROR_MESSAGE 256
#define MAXLEN_ERROR_LABEL 32
typedef struct error {
  errcode code;
  char label[MAXLEN_ERROR_LABEL];
  char message[MAXLEN_ERROR_MESSAGE];
  int no;
} error;

error *new_error(errcode code);

void put_error(error **err, errcode code);
void read_errno(error **err);
bool has_error(error **err);
void fmt_message(error **err, char *message, ...);
void destroy_error(error **errr);

#endif // __ERR_H
