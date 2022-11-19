/*
 * src/eloop.c — A small event-loop library
 *
 * This is basically just a more convient way to select(2) a sockets.
 *
 * WARNING: select(2) is should not be used in modern day high-throughput
 * production scenarios. Things like native epoll or libevent are recommended.
 * Redis practically dropped select(2) in 2009.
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

#include "eloop.h"
#include "mem.h"
#include "bool.h"
#include "log.h"
#include "err.h"
#include "panic.h"

#define ZERO 0

eloop *new_event_loop()
{
  return (eloop *) allocm(sizeof(eloop));
}

void destroy_event_loop(eloop **ell)
{
  eloop *el = *ell;
  eloop_entry *next, *curr;

  if (el == NULL) {
    return;
  }

  // Destroy all entries
  curr = el->first; while (curr != NULL) {
    next = curr->next;
    mfree(curr);
    curr = next;
  }

  mfree(el);
  *ell = NULL;
}

static eloop_entry *new_entry()
{
  return (eloop_entry *) allocm(sizeof(eloop_entry));
}

void on_heartbeat(eloop *el, beat_callback *metronome)
{
  el->metronome = metronome;
}

void watch(eloop *el, int fd, event_type type, event_handler *handler, void *data)
{
  if (fd > FD_SETSIZE) {
    panic("fd %i is too big (FD_SETSIZE=%i)", fd, FD_SETSIZE);
  }

  eloop_entry *entry = new_entry();
  entry->fd          = fd;
  entry->type        = type;
  entry->handler     = handler;
  entry->data        = data;

  if (el->first == NULL) {
    el->first = el->last = entry;
  } else {
    el->last->next = entry;
    el->last = entry;
  }
}

void unwatch(eloop *el, int fd, event_type type)
{
  eloop_entry *prev = NULL, *curr = el->first;

  while (curr != NULL) {

    if (curr->fd == fd && curr->type == type) {
      if (prev == NULL) el->first = curr->next;
      else prev->next = curr->next;
      if (el->last == curr) el->last = prev;
      mfree(curr);
      return;
    }

    prev = curr;
    curr = curr->next;
  }
}

static void beat(eloop *el)
{
  time_t now = time(NULL);
  time_t time_elapsed;

  time_elapsed = (now - el->last_step);

  if (time_elapsed >= 1) {
    el->metronome(0);
  }

  el->last_step = now;
}

static void poll_entries(eloop *el)
{
  eloop_entry *entry;
  int fds, maxfd = 0, numfd = 0;
  fd_set rfds, wfds, efds;
  struct timeval tv;

  FD_ZERO(&rfds);
  FD_ZERO(&wfds);
  FD_ZERO(&efds);

  entry = el->first; while(entry != NULL) {
    if (entry->type == EREAD)   FD_SET(entry->fd, &rfds);
    if (entry->type == EWRITE)  FD_SET(entry->fd, &wfds);
    if (entry->type == EEXCEPT) FD_SET(entry->fd, &efds);
    if (maxfd < entry->fd) maxfd = entry->fd;
    numfd++;
    entry = entry->next;
  }

  tv.tv_sec = 1;
  tv.tv_usec = 0;

  fds = select(maxfd+1, &rfds, &wfds, &efds, &tv);
  if (fds == ERROR) {
    if (errno == EINTR) {
      el->interrupted = TRUE;
      return;
    }
    panic("event loop select(2) errno=%i %s", errno, strerror(errno));
  }

  if (fds == ZERO) {
    // select(2) return with no i/o events but the heartbeat interval
    beat(el);
    return;
  }

  el->events += fds;

  lg(DBUG, "select(2) yields %i fds", fds);

  entry = el->first; while(entry != NULL) {
    if (entry->type == EEXCEPT && FD_ISSET(entry->fd, &efds)) {
      FD_CLR(entry->fd, &efds);
      entry->handler(entry->fd, entry->data);
      entry = el->first;
    }
    else if (entry->type == EREAD && FD_ISSET(entry->fd, &rfds)) {
      FD_CLR(entry->fd, &rfds);
      entry->handler(entry->fd, entry->data);
      entry = el->first;
    }
    else if (entry->type == EWRITE && FD_ISSET(entry->fd, &wfds)) {
      FD_CLR(entry->fd, &wfds);
      entry->handler(entry->fd, entry->data);
      entry = el->first;
    }
    else {
      entry = entry->next;
    }

    beat(el); // We must continue to beat between events
  }
}

void loop(eloop *el)
{
  while (!el->interrupted) {
    poll_entries(el);
  }
}
