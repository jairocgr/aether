/*
 * src/bus.c — A small library to unify how we do io
 *
 * Uniformly read and write bytes to a file descriptor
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

#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>

#include "bool.h"
#include "bus.h"
#include "mem.h"
#include "log.h"
#include "panic.h"
#include "ensure.h"

#define ZERO 0

struct iostat_entry { int type; iostat_t stat; };
static struct iostat_entry iostats[] = {
  { BUS_TCP, { 0 } },
  { BUS_DISK, { 0 } },
  { -1, { 0 } }
};

iostat_t *get_iostat(bus_type type)
{
  int i = 0;
  while (iostats[i].type != -1) {
    if (iostats[i].type == type) {
      return &iostats[i].stat;
    }
    i++;
  }

  // TODO: remove panic call... this is unreachable
  panic("Invalid bus type %i", type);
}

bus *new_bus(const int fd, int buffsize, bus_type type)
{
  bus *b = (bus *) allocm(sizeof(bus));
  b->fd = fd;
  b->buffsize = buffsize;
  b->type = type;
  b->in  = (iostream *) allocm(sizeof(iostream));
  b->out = (iostream *) allocm(sizeof(iostream));
  b->in->buff  = allocm(b->buffsize);
  b->out->buff = allocm(b->buffsize);
  return b;
}

void destroy_bus(bus **buss)
{
  bus *bus = *buss;
  ensure(bus != NULL);
  close(bus->fd);
  mfree(bus->in->buff);
  mfree(bus->out->buff);
  mfree(bus->in);
  mfree(bus->out);
  mfree(bus);
  *buss = NULL;
}

void set_io_drip(bus *bus, unsigned int drip)
{
  bus->drip = drip;
}

static bool has_unread_input(bus *bus)
{
  return bus->in->size > 0 &&
         bus->in->pos < bus->in->size;
}

static char remove_char(bus *bus)
{
  return bus->in->buff[bus->in->pos++];
}

static char peek_char(bus *bus)
{
  return bus->in->buff[bus->in->pos];
}

static bool ioagain(int no)
{
  return no == EWOULDBLOCK || no == EAGAIN || no == EINTR;
}

static bool drip_read(bus *bus)
{
  if (bus->drip == 0) return FALSE;
  return ++bus->read_calls % bus->drip+1 == 0;
}

static void add_input_bytes(bus *bus, int nbytes)
{
  iostat_t *iostat = get_iostat(bus->type);
  bus->in->bytes += nbytes;
  iostat->in += nbytes;
}

static void increment_reads(bus *bus)
{
  iostat_t *iostat = get_iostat(bus->type);
  bus->reads++;
  iostat->reads++;
}

static bool load_input(bus *bus, error **err)
{
  if (drip_read(bus)) {
    put_error(err, ERR_IO_AGAIN);
    return FALSE;
  }

  memset(bus->in->buff, 0, bus->buffsize);
  bus->in->pos = 0;
  bus->in->size = 0;

  ssize_t nbytes = read(bus->fd, bus->in->buff, bus->buffsize);

  increment_reads(bus);

  switch (nbytes) {
    case 0: // We've reach the EOF or the socket was closed
      put_error(err, ERR_EOF);
      return FALSE;

    case -1: // An error occured with the read(2) call
      if (ioagain(errno)) put_error(err, ERR_IO_AGAIN);
      else put_error(err, ERR_IO_READ);
      read_errno(err);
      return FALSE;

    default: // Successful read
      bus->in->size   = nbytes;
      add_input_bytes(bus, nbytes); // Increment the total number of bytes recv
                                    // from the input iostream
      return TRUE;
  }
}

static char read_char(bus *bus, const bool remove, error **err)
{
  if (has_unread_input(bus)) {
    if (remove) return remove_char(bus);
    else return peek_char(bus);
  }

  if (load_input(bus, err)) {
    return read_char(bus, remove, err);
  } else {
    return ERROR;
  }
}

void rmch(bus *bus)
{
  remove_char(bus);
}

char peekch(bus *bus, error **err)
{
  return read_char(bus, FALSE, err);
}

char nextch(bus *bus, error **err)
{
  return read_char(bus, TRUE, err);
}

void writechs(bus *bus, const char *chs, error **err)
{
  for (int i = 0; i < strlen(chs); i++) {
    writech(bus, chs[i], err);
  }
}

static void append_to_buff(bus *bus, char ch)
{
  bus->out->buff[bus->out->size++] = ch;
}

static bool buff_not_full(bus *bus)
{
  return bus->out->size < bus->buffsize;
}

void writech(bus *bus, const char ch, error **err)
{
  if (buff_not_full(bus) || flush_bus(bus, err)) {
    append_to_buff(bus, ch);
  }
}

static int remaining_bytes(bus *bus)
{
  return bus->out->size - bus->sent;
}

static void add_output_bytes(bus *bus, int nbytes)
{
  iostat_t *iostat = get_iostat(bus->type);
  bus->out->bytes += nbytes;
  iostat->out += nbytes;
}

static void increment_writes(bus *bus)
{
  iostat_t *iostat = get_iostat(bus->type);
  bus->writes++;
  iostat->writes++;
}

bool flush_bus(bus *bus, error **err)
{
  int nbytes = write(bus->fd, bus->out->buff + bus->sent, remaining_bytes(bus));
  increment_writes(bus);
  switch (nbytes) {
    case ERROR: // Failed write(2)
      if (ioagain(errno)) put_error(err, ERR_IO_AGAIN);
      else put_error(err, ERR_IO_WRITE);
      read_errno(err);
      return FALSE;
    default:
      add_output_bytes(bus, nbytes);
      if (nbytes < remaining_bytes(bus)) {
        bus->sent = bus->sent + nbytes;
        return flush_bus(bus, err);
      } else {
        memset(bus->out->buff, 0, bus->buffsize);
        bus->sent = 0;
        bus->out->size = 0;
        bus->out->pos = 0;
        return TRUE;
      }
  }
}
