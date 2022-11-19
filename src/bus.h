/*
 * src/bus.h — Uniformly read and write bytes to a file descriptor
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

#ifndef __BUS_H
#define __BUS_H

#include <stdbool.h>

#include "err.h"

typedef enum bus_type { BUS_TCP, BUS_DISK } bus_type;

typedef struct iostream {
  int pos;
  int size;
  char *buff;
  int bytes;
} iostream;

typedef struct bus {
  int fd;
  int reads;
  int writes;
  int buffsize;
  int sent;
  int drip;
  int read_calls;
  bus_type type;
  iostream *in;
  iostream *out;
} bus;

typedef struct iostat_s {
  long int reads;
  long int writes;
  long int in;
  long int out;
} iostat_t;

iostat_t *get_iostat(bus_type type);

bus *new_bus(int fd, int buffsize, bus_type type);
void set_io_drip(bus *bus, unsigned int drip);

char peekch(bus *bus, error **err);
char nextch(bus *bus, error **err);
void rmch(bus *bus);

void writech(bus *bus, const char ch, error **err);
void writechs(bus *bus, const char *chs, error **err);

bool flush_bus(bus *bus, error **err);
void destroy_bus(bus **buss);

#endif // __BUS_H
