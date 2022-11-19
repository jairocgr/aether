/*
 * src/eloop.h — A small event-loop library
 *
 * Basically, just a more convient way to select(2) a sockets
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

#ifndef __ELOOP_H
#define __ELOOP_H

#include <time.h>
#include <stdbool.h>

typedef enum event_type { EREAD, EWRITE, EEXCEPT } event_type;

typedef void event_handler(int fd, void *data);
typedef void beat_callback();

typedef struct eloop_entry {
  int fd;
  event_type type;
  event_handler *handler;
  void *data;
  struct eloop_entry *next;
} eloop_entry;

typedef struct eloop {
  eloop_entry *first;
  eloop_entry *last;
  long int events;
  time_t last_step;
  beat_callback *metronome;
  bool interrupted;
} eloop;

eloop *new_event_loop();
void destroy_event_loop(eloop **ell);

void on_heartbeat(eloop *el, beat_callback *metronome);
void watch(eloop *el, int fd, event_type type, event_handler *handler, void *data);
void unwatch(eloop *el, int fd, event_type type);
void loop(eloop *el);

#endif // __ELOOP_H
