/*
 * src/main.c — aetherd main source file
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
#include <stdarg.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <dirent.h>
#include <string.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>

#include "eloop.h"
#include "mstring.h"
#include "bool.h"
#include "bus.h"
#include "command.h"
#include "parser.h"
#include "mem.h"
#include "chars.h"
#include "log.h"
#include "map.h"
#include "panic.h"

#define VERSION "0.1.0-dev"
#define RELEASE 1

#define MAX_CONNECTIONS 512

#define DATA_FILENAME "aetherd.data"
#define SNAPSHOT_FILE "snapshot.tmp"

// Listen to localhost only (can be overwritten by the -b option)
#define LISTEN_ADDR "127.0.0.1"
#define DEFAULT_PORT 3000

typedef struct reply {
  string *string;
  struct reply *next;
} reply;

typedef struct client {
  int fd;
  char ip[16];
  int port;
  bus *bus;
  parser *parser;
  reply *first;
  reply *last;
  bool quit;
  struct client *next;
} client;

typedef struct aeserver {
  int sock;
  char *bindaddr;
  int port;
  eloop *el;
  int client_count;
  client *clients;
  hash_map *map;
  int beats;
  bool snapshoting;
  pid_t snapshot_pid;
  long int commands;
  char datafile[PATH_MAX];
  char snapshot[PATH_MAX];
} aeserver;

static aeserver *server;

// TODO: check if this variables shoud be volatile
static void sig_handler(int sig);
static volatile int terminate;
static volatile int caught_signal;
static volatile int signo;

static void handle_get(client *c, command *cmd);
static void handle_set(client *c, command *cmd);
static void handle_rm(client *c, command *cmd);
static void handle_rmall(client *c, command *cmd);
static void handle_list(client *c, command *cmd);
static void handle_stats(client *c, command *cmd);
static void handle_ping(client *c, command *cmd);
static void handle_exit(client *c, command *cmd);
static void handle_ping(client *c, command *cmd);

static void log_err(error *err, int lineno, char *file, const char *fn);
#define LOG_ERR(e) log_err(e, __LINE__, __FILE__, __func__);

static void dequeue_reply(client *c)
{
  reply *next = c->first->next;
  release_string(&c->first->string);
  mfree(c->first);
  c->first = next;
  if (c->first == NULL) {
    c->last = NULL;
    unwatch(server->el, c->fd, EWRITE);
  }
}

static void rm_client(client *c)
{
  client *prev = NULL, *curr = server->clients;
  while (curr->fd != c->fd) {
    prev = curr;
    curr = curr->next;
  }

  if (prev == NULL) server->clients = curr->next;
  else prev->next = curr->next;
  server->client_count--;

  lg(INFO, "Closing client %i (%i commands from %s:%i)",
    c->fd,
    c->parser->commands,
    c->ip,
    c->port);

  // Destroy all unsent messages
  while (c->first != NULL) {
    dequeue_reply(c);
  }

  unwatch(server->el, c->fd, EREAD);
  unwatch(server->el, c->fd, EWRITE);
  unwatch(server->el, c->fd, EEXCEPT);
  destroy_parser(&c->parser);
  destroy_bus(&c->bus);
  mfree(c);

  lg(INFO, "Current client_count=%i", server->client_count);
}

static void on_client_write(int fd, void *data)
{
  client *c = (client *) data;
  error *err = NULL;
  char ch;
  bool ended = FALSE;

  if (c->first == NULL) {
    // Since que client's response queue is empty, must stop listening to
    // ready-to-write events until we've got something to write again.
    unwatch(server->el, c->fd, EWRITE);

    // If the client quited, we must remove it as soon we ain't have
    // nothing to send it anymore
    if (c->quit) rm_client(c);
    return;
  }

  lg(DBUG, "writing to client %i", fd);

  while (TRUE) {
    ch = peek(c->first->string, &ended);

    // If the current reply has ended, we must move forward
    // with the reply queue then
    if (ended && !has_error(&err)) {
      dequeue_reply(c);
      return;
    }

    writech(c->bus, ch, &err);

    // If char is a \n then we flush the response
    if (ch == LINE_FEED && !has_error(&err)) {
      flush_bus(c->bus, &err);
    }

    if (has_error(&err)) {
      if (err->code == ERR_IO_AGAIN) {
        destroy_error(&err);
        return;
      }

      LOG_ERR(err);
      rm_client(c);
      destroy_error(&err);
      return;
    }

    next(c->first->string);
  }
}

static void enqueue_reply(client *c, reply *rply)
{
  if (c->first == NULL) {
    c->first = c->last = rply;
    // Schedule the client for writing
    watch(server->el, c->fd, EWRITE, on_client_write, c);
  } else {
    c->last->next = rply;
    c->last = rply;
  }
}

static void reply_error(client *c, error **errr)
{
  error *err = *errr;
  reply *rply = (reply *) allocm(sizeof(reply));
  rply->string = new_string();

  // Build the response string
  append_char (rply->string, HYPHEN);
  append_chars(rply->string, err->label);
  append_char (rply->string, SPACE);
  append_chars(rply->string, err->message);
  append_char (rply->string, CARRY_RETURN);
  append_char (rply->string, LINE_FEED);

  // Add to the reply queue
  enqueue_reply(c, rply);

  // Release memory
  destroy_error(errr);

  // Schedule the client for writing
  watch(server->el, c->fd, EWRITE, on_client_write, c);
}

static void on_client_exception(int fd, void *data)
{
  client *c = (client *) data;
  lg(ERR, "Exception on client fd %i (%s:%i)", fd, c->ip, c->port);
  rm_client(c);
}

static void quit(client *c)
{
  c->quit = TRUE;
  unwatch(server->el, c->fd, EREAD);
}

static void on_client_read(int fd, void *data)
{
  client *c = (client *) data;
  error *err = NULL;

  while (TRUE) {
    command *cmd = next_command(c->parser, &err);

    if (cmd == NULL) {
      if (err->code == ERR_IO_AGAIN)     destroy_error(&err);
      else if (err->code == ERR_PARSING) reply_error(c, &err);
      else {
        LOG_ERR(err);
        rm_client(c);
        destroy_error(&err);
      }

      return; // Nothing more to do
    }

    lg(DBUG, "command %s from client %i", opcode2chars(cmd->op), fd);

    switch (cmd->op) {
      case OP_GET:   handle_get(c, cmd);   break;
      case OP_SET:   handle_set(c, cmd);   break;
      case OP_RM:    handle_rm(c, cmd);    break;
      case OP_LIST:  handle_list(c, cmd);  break;
      case OP_RMALL: handle_rmall(c, cmd); break;
      case OP_STATS: handle_stats(c, cmd); break;
      case OP_PING:  handle_ping(c, cmd); break;
      default:
        handle_exit(c, cmd);
        break;
    }

    server->commands++;
    destroy_command(&cmd);
  }
}

static void on_new_client()
{
  client *c = (client *) allocm(sizeof(client));
  struct sockaddr_in addrin;
  unsigned int flags, addrin_size = sizeof(addrin);

  c->fd = accept(server->sock, (struct sockaddr *) &addrin, &addrin_size);
  if (c->fd == ERROR) {
    lg(ERR, "accept(2) errno=%i %s", errno, strerror(errno));
    goto err;
  }

  c->port = ntohs(addrin.sin_port);
  inet_ntop(AF_INET, &addrin.sin_addr, c->ip, sizeof(c->ip));
  lg(INFO, "accept(2) connection from %s:%i", c->ip, c->port);

  if (server->client_count > MAX_CONNECTIONS) {
    // Ignore write errors (this is only a best effort attempt)
    write(c->fd, "500 MAX_CONNECTIONS \"Too many connections.\"\n", 45);
    lg(ERR, "Refused client %s:%i", c->ip, c->port);
    lg(ERR, "Too many connections (max_connections = %i)", MAX_CONNECTIONS);
    goto err;
  }

  if ((flags = fcntl(c->fd, F_GETFL)) == ERROR) {
    lg(ERR, "fcntl(F_GETFL): errno=%i %s", errno, strerror(errno));
    goto err;
  }

  if (fcntl(c->fd, F_SETFL, flags | O_NONBLOCK) == ERROR) {
    lg(ERR, "fcntl(F_SETFL,O_NONBLOCK): errno=%i %s", errno, strerror(errno));
    goto err;
  }

  c->bus = new_bus(c->fd, 128, BUS_TCP);
  c->parser = new_parser(c->bus);

  // One single read for each read session (it reads and then blocks)
  set_io_drip(c->bus, 1);

  // Add to the client list
  c->next = server->clients;
  server->clients = c;
  server->client_count++;

  // Listen to I/O events from the client socket
  watch(server->el, c->fd, EREAD,  on_client_read, c);
  watch(server->el, c->fd, EEXCEPT, on_client_exception, c);

  lg(INFO, "New client %i (client_count = %i)", c->fd, server->client_count);

  return;

err:
  if (c->fd > 0) close(c->fd);
  mfree(c);
}

static void reply_string(client *c, string *s)
{
  reply *rply;

  rply = (reply *) allocm(sizeof(reply));
  rply->string = new_string();
  append_char (rply->string, DOLLAR);
  append_int  (rply->string, s->length);
  append_char (rply->string, CARRY_RETURN);
  append_char (rply->string, LINE_FEED);
  enqueue_reply(c, rply);

  // Increment the string reference count to bind it to the
  // reply structure
  bind_string(s);
  rply = (reply *) allocm(sizeof(reply));
  rply->string = s;
  enqueue_reply(c, rply);

  // Add the final CRLF
  rply = (reply *) allocm(sizeof(reply));
  rply->string = new_string();
  append_char(rply->string, CARRY_RETURN);
  append_char(rply->string, LINE_FEED);
  enqueue_reply(c, rply);
}

static void reply_ok(client *c)
{
  reply *rply = (reply *) allocm(sizeof(reply));
  rply->string = new_string();
  append_char (rply->string, PLUS);
  append_chars(rply->string, "OK");
  append_char (rply->string, CARRY_RETURN);
  append_char (rply->string, LINE_FEED);
  enqueue_reply(c, rply);
}

static void reply_pong(client *c)
{
  reply *rply = (reply *) allocm(sizeof(reply));
  rply->string = new_string();
  append_char (rply->string, PLUS);
  append_chars(rply->string, "PONG");
  append_char (rply->string, CARRY_RETURN);
  append_char (rply->string, LINE_FEED);
  enqueue_reply(c, rply);
}

static void reply_exit(client *c)
{
  reply *rply = (reply *) allocm(sizeof(reply));
  rply->string = new_string();

  // Build the response string
  append_char (rply->string, PLUS);
  append_chars(rply->string, "BYE");
  append_char (rply->string, CARRY_RETURN);
  append_char (rply->string, LINE_FEED);

  // Add to the reply queue
  enqueue_reply(c, rply);

  // Schedule the client for writing
  watch(server->el, c->fd, EWRITE, on_client_write, c);
}

static void on_exception(int fd, void *data)
{
  lg(ERR, "Error on fd %i - %i, %s\n", fd, errno, strerror(errno));

  // TODO: Shoud we abort only when the exception is in the server socket?
  abort();
}

static void sink_string(bus *bus, string *s, error **err)
{
  segment *sgmt = s->first; while (sgmt != NULL) {
    for (int i = 0; i < sgmt->length; i++) {
      if (sgmt->data[i] == DOUBLE_QUOTE) {
        writech(bus, BACKSLASH, err);
      }
      writech(bus, sgmt->data[i], err);
    }
    sgmt = sgmt->next;
  }
}

#define INT_CHARS_MAX_LENGTH 32
char *int2chars(int value)
{
  char *str = (char *) allocm(sizeof(char) * INT_CHARS_MAX_LENGTH);
  snprintf(str, INT_CHARS_MAX_LENGTH, "%d", value);
  return str;
}

static void persist(bus *bus, string *key, string *val)
{
  char *length;
  error *err = NULL;
  writechs(bus, "*3\r\n", &err);
  if (has_error(&err)) goto err;

  writechs(bus, "$3\r\n", &err);
  writechs(bus, opcode2chars(OP_SET), &err);
  writechs(bus, "\r\n", &err);
  if (has_error(&err)) goto err;

  length = int2chars(key->length);
  writech(bus, DOLLAR, &err);
  writechs(bus, length, &err);
  writech(bus, CARRY_RETURN, &err);
  writech(bus, LINE_FEED, &err);
  mfree(length);
  if (has_error(&err)) goto err;

  sink_string(bus, key, &err);
  writech(bus, CARRY_RETURN, &err);
  writech(bus, LINE_FEED, &err);
  if (has_error(&err)) goto err;

  length = int2chars(val->length);
  writech(bus, DOLLAR, &err);
  writechs(bus, length, &err);
  writech(bus, CARRY_RETURN, &err);
  writech(bus, LINE_FEED, &err);
  mfree(length);
  if (has_error(&err)) goto err;

  sink_string(bus, val, &err);
  writech(bus, CARRY_RETURN, &err);
  writech(bus, LINE_FEED, &err);

err:
  if (err != NULL) {
    panic("Error snapshoting to disk! Error %s, errno=%i – %s",
      err->label,
      err->no,
      strerror(err->no));
  }
}

static int open_file(char *filepath, int fflags)
{
  int mode, flags, fd;
  flags = O_RDWR  | O_APPEND | O_SYNC | O_CREAT | fflags;
  mode  = S_IRUSR | S_IWUSR |
          S_IRGRP | S_IWGRP ;
  fd = open(filepath, flags, mode);

  if (fd == ERROR) {
    panic("Cannot open file \"%s\"! errno=%i %s",
      filepath,
      errno,
      strerror(errno));
  }

  return fd;
}

static void write_snapshot_header(char *header, int size)
{
  time_t t = time(NULL);
  struct tm tm = *localtime(&t);
  snprintf(header, size,
    "# aether v0.1.0-beta snapshot %d-%02d-%02d %02d:%02d:%02d\r\n",
    tm.tm_year + 1900,
    tm.tm_mon + 1,
    tm.tm_mday,
    tm.tm_hour,
    tm.tm_min,
    tm.tm_sec);
}

#define STORAGE_BUFF_SIZE 1024 * 4
static void create_snapshot()
{
  int fd = open_file(server->snapshot, O_TRUNC);
  bus *bus = new_bus(fd, STORAGE_BUFF_SIZE, BUS_DISK);
  error *err = NULL;

  char header[128] = "";
  write_snapshot_header(header, 128);
  writechs(bus, header, &err);
  if (err != NULL) {
    panic("Error snapshoting to disk! Error %s, errno=%i – %s",
      err->label,
      err->no,
      strerror(err->no));
  }

  hash_node *node = map_next(server->map);

  while (node != NULL) {
    if (durable(node)) {
      persist(bus, hash_node_key(node), hash_node_value(node));
    }

    node = map_next(server->map);
  }

  flush_bus(bus, &err);
  if (err != NULL) {
    panic("Error flushing the snapshot to disk! Error %s, errno=%i – %s",
      err->label,
      err->no,
      strerror(err->no));
  }

  destroy_bus(&bus);
}

static bool file_exists(char *filepath)
{
  struct stat buffer;
  return (stat (filepath, &buffer) == 0);
}

static void swap_snapshot_files()
{
  if (rename(server->snapshot, server->datafile) == ERROR) {
    remove(server->snapshot);
    panic("Error rename(2) snapshot file — errno=%i %s", errno, strerror(errno));
  }
}

static void snapshot()
{
  if ((server->snapshot_pid = fork()) == 0) {
    // TODO: Release fds and memory
    create_snapshot();
    swap_snapshot_files();
    exit(0);
  } else {
    if (server->snapshot_pid == ERROR) {
      panic("fork(2) to snapshot fail (errno=%i %s)", errno, strerror(errno));
    }
    server->snapshoting = TRUE;
    undirty(server->map);
    lg(INFO, "fork(2) pid %i to snapshot", server->snapshot_pid);
  }
}

static bool must_save()
{
  return !server->snapshoting && is_dirty(server->map);
}

static void check_snapshoting_status()
{
  // TODO: check exit status if fail
  int status;
  pid_t pid;

  pid = waitpid(-1, &status, WNOHANG);

  if (pid == ERROR) {
    panic("Wait for snapshoting process fail (errno=%i %s)",
      errno, strerror(errno));
  }

  if (pid == server->snapshot_pid) {
    server->snapshoting = FALSE;
    if (!WIFEXITED(status)) {
      panic("Background snapshotting process terminated abnormally");
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
      panic("Background snapshotting fail (exit %i)", WEXITSTATUS(status));
    }
  }
}

static char *sig2chars(int signo)
{
  switch (signo) {
    case SIGHUP:    return "SIGHUP";
    case SIGINT:    return "SIGINT";
    case SIGQUIT:   return "SIGQUIT";
    case SIGILL:    return "SIGILL";
    case SIGTRAP:   return "SIGTRAP";
    case SIGABRT:   return "SIGABRT";
    case SIGBUS:    return "SIGBUS";
    case SIGFPE:    return "SIGFPE";
    case SIGKILL:   return "SIGKILL";
    case SIGUSR1:   return "SIGUSR1";
    case SIGSEGV:   return "SIGSEGV";
    case SIGUSR2:   return "SIGUSR2";
    case SIGPIPE:   return "SIGPIPE";
    case SIGALRM:   return "SIGALRM";
    case SIGTERM:   return "SIGTERM";
    case SIGSTKFLT: return "SIGSTKFLT";
    case SIGCHLD:   return "SIGCHLD";
    case SIGCONT:   return "SIGCONT";
    case SIGSTOP:   return "SIGSTOP";
    case SIGTSTP:   return "SIGTSTP";
    case SIGTTIN:   return "SIGTTIN";
    case SIGTTOU:   return "SIGTTOU";
    case SIGURG:    return "SIGURG";
    case SIGXCPU:   return "SIGXCPU";
    case SIGXFSZ:   return "SIGXFSZ";
    case SIGVTALRM: return "SIGVTALRM";
    case SIGPROF:   return "SIGPROF";
    case SIGWINCH:  return "SIGWINCH";
    case SIGIO:     return "SIGIO";
    case SIGPWR:    return "SIGPWR";
    case SIGSYS:    return "SIGSYS";
    default:
      return "UNKNOW_SIGNAL";
  }
}

static void print_signal()
{
  lg(WARN, "%s recv (signal %i)", sig2chars(signo), signo);
}

static void teardown()
{
  if (caught_signal) print_signal();
  lg(INFO, "Gracefully terminating (%i clients)", server->client_count);

  if (!server->snapshoting) {
    snapshot();
  }

  lg(INFO, "Waiting for background snapshoting to end...");
  while (server->snapshoting) {
    check_snapshoting_status();
    sleep(1);
  }

  client *c = server->clients;
  while (c != NULL) {
    close(c->fd);
    c = c->next;
  }
  close(server->sock);

  lg(INFO, "Exiting aetherd server (via exit(0))");
  exit(0);
}

static void sbeat()
{
  if (terminate) teardown();

  /* Evict all the expired/stale keys */
  expire_keys(server->map);

  if (must_save()) snapshot();
  if (server->snapshoting) {
    check_snapshoting_status();
  }
}

static void data_file_panic(error *err)
{
  if (has_errno(err)) {
    panic("%s %s — %s (errno=%i %s)",
      server->datafile,
      err->label,
      err->message,
      err->no,
      strerror(err->no));
  } else {
    panic("%s %s — %s",
      server->datafile,
      err->label,
      err->message);
  }
}

static void load_data_file()
{
  int fd = open_file(server->datafile, 0);
  bus *bus = new_bus(fd, STORAGE_BUFF_SIZE, BUS_DISK);
  parser *psr = new_parser(bus);
  error *err = NULL;
  command *cmd = NULL;

  lg(INFO, "Loading %s data file", server->datafile);

  while (TRUE) {
    cmd = next_command(psr, &err);
    if (cmd == NULL) {
      if (err->code == ERR_EOF) goto end;
      else data_file_panic(err);
    }

    switch (cmd->op) {
      case OP_SET:
        map_set(server->map, cmd->key, cmd->value, cmd->expiration);
        destroy_command(&cmd);
        break;
      default:
        panic("%s illegal command '%s' (line %i)",
          server->datafile,
          opcode2chars(cmd->op),
          current_lineno(psr)
        );
    }
  }

end:
  lg(INFO, "%s loaded", server->datafile);
  if (err != NULL) destroy_error(&err);
  destroy_parser(&psr);
  destroy_bus(&bus);
}

static bool has_data_file(void)
{
  return file_exists(server->datafile);
}

static void sig_handler(int sig)
{
  // Flag it so that in the next heartbeat we can
  // trigger the teardown
  terminate = TRUE;
  caught_signal = TRUE;
  signo = sig;
}

static void usage(char *name)
{
  printf("Usage: %s [-b bind-addr] [-p port] [-h]\n", name);
}

static long int chars2int(char *chars)
{
  char *laststr;
  return strtol(chars, &laststr, 10);
}

static void read_opts(int argc, char **argv)
{
  int opt;
  while((opt = getopt(argc, argv, "b:p")) != -1) {
    switch(opt) {
    case 'b':
        server->bindaddr = optarg;
        break;
    case 'p':
        server->port = chars2int(optarg);
        break;
    default:
        usage(argv[0]);
        exit(32);
        break;
    }
  }
}

static void set_server_conf()
{
  if (server->bindaddr == NULL) {
    server->bindaddr = LISTEN_ADDR;
  }

  if (server->port == 0) {
    server->port = DEFAULT_PORT;
  }

  strncat(server->datafile, DATA_FILENAME, PATH_MAX);
  strncat(server->snapshot, SNAPSHOT_FILE, PATH_MAX);
}

static aeserver *new_server()
{
  return (aeserver *) allocm(sizeof(aeserver));
}

#define SERVER_BACKLOG_SIZE 16
#define __SOCK_ERR_EXIT 32
int open_sock(char *bind_addr, int port)
{
  int sock, on = 1;
  struct sockaddr_in sa;

  lg(INFO, "Opening TCP/IP socket %s (port=%i)", bind_addr, port);

  if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == ERROR) {
    panic("socket(2): %i - %s", errno, strerror(errno));
  }

  if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) == ERROR) {
    lg(ERR, "setsockopt SO_REUSEADDR: %i - %s", errno, strerror(errno));
    goto err;
  }

  memset(&sa, 0, sizeof(sa));
  sa.sin_family = AF_INET;
  sa.sin_port = htons(port);

  if (inet_aton(bind_addr, &sa.sin_addr) == 0) {
    lg(ERR, "Invalid bind address '%s'", bind_addr);
    goto err;
  }

  if (bind(sock, (struct sockaddr*) &sa, sizeof(sa)) == ERROR) {
    lg(ERR, "bind: %i - %s", errno, strerror(errno));
    goto err;
  }

  if (listen(sock, SERVER_BACKLOG_SIZE) == ERROR) {
    lg(ERR, "listen: %i - %s", errno, strerror(errno));
    goto err;
  }

  return sock;

err:
  close(sock);
  exit(__SOCK_ERR_EXIT);
}

#define INIT_HASH_TABLE_SIZE 1024
int main(int argc, char **argv)
{
  // Prepend the datetime to the log messages
  log_time(TRUE);

  server = new_server();
  read_opts(argc, argv);
  set_server_conf();

  server->el   = new_event_loop();
  server->map  = new_hash_map(1024);

  // Load all keys from the aetherd.data file
  if (has_data_file()) {
    load_data_file();
  }

  // Only open socket after loading the data file
  server->sock = open_sock(server->bindaddr, server->port);

  terminate = FALSE;
  caught_signal = FALSE;
  // Listen to these signals so we can trigger the teardown and
  // greacefully terminate the aether server
  signal(SIGTERM, sig_handler);
  signal(SIGHUP,  sig_handler);
  signal(SIGINT,  sig_handler);
  signal(SIGQUIT, sig_handler);


  // Setup the event loop
  on_heartbeat(server->el, sbeat);
  watch(server->el, server->sock, EREAD, on_new_client, NULL);
  watch(server->el, server->sock, EEXCEPT, on_exception, NULL);
  loop(server->el);

  teardown();
}

static void log_err(error *err, int lineno, char *file, const char *fn)
{
  lg(ERR, "%s — %s (%s:%i)", err->label, fn, file, lineno);
  if (!has_errno(err)) lg(ERR, "%s — %s", err->label, err->message);
  else
    lg(ERR, "%s — %s (errno=%i %s)",
      err->label,
      err->message,
      err->no,
      strerror(err->no));
}

static void handle_get(client *c, command *cmd)
{
  if (map_exists(server->map, cmd->key)) {
    string *value = (string *) map_get(server->map, cmd->key);
    reply_string(c, value);
  } else {
    char *key = string2chars(cmd->key, 48);
    error *err = new_error(ERR_KEY_NOT_FOUND);
    fmt_message(&err, "Key \"%s\" not found!", key);
    mfree(key);
    reply_error(c, &err);
  }
}

static void handle_set(client *c, command *cmd)
{
  lg(DBUG, "client %i, set exp %i", c->fd, cmd->expiration);
  map_set(server->map, cmd->key, cmd->value, cmd->expiration);
  reply_ok(c);
}

static void handle_rm(client *c, command *cmd)
{
  map_rm(server->map, cmd->key);
  reply_ok(c);
}

static void handle_exit(client *c, command *cmd)
{
  lg(DBUG, "client %i, exit command!", c->fd);
  reply_exit(c);
  quit(c);
}

static void handle_ping(client *c, command *cmd)
{
  lg(DBUG, "client %i, PING", c->fd);
  reply_pong(c);
}

static void handle_rmall(client *c, command *cmd)
{
  map_rmall(server->map);
  reply_ok(c);
}

static void handle_list(client *c, command *cmd)
{
  string *response = create_string("[");

  hash_node *node = map_next(server->map);
  while (node != NULL) {
    append_char  (response, SPACE);
    append_char  (response, DOUBLE_QUOTE);
    append_string(response, hash_node_key(node));
    append_char  (response, DOUBLE_QUOTE);
    if (has_next(server->map)) append_char(response, COMMA);
    else append_char(response, SPACE);
    node = map_next(server->map);
  }

  append_chars(response, "]");

  reply_string(c, response);
  release_string(&response);
}

static void handle_stats(client *c, command *cmd)
{
  char tmp[512];
  string *response = new_string();
  iostat_t *iostat = get_iostat(BUS_TCP);
  string_stat_t *string_metrics = get_string_metrics();

  snprintf(tmp, 512, "{ \"connections\": %i, \"commands\": %ld, \"keys\": %i, \"allocated_memory\": %lu, \"time\": %li, \"event_loop\": { \"events\": %ld }, \"string_metrics\": { \"string_count\": %i, \"segments\": %i, \"segment_size\": %i }, \"tcp\": { \"writes\": %ld, \"reads\": %ld, \"in\": %ld, \"out\": %ld } }",
    server->client_count,
    server->commands,
    map_size(server->map),
    get_allocated_mem(),

    time(NULL),

    server->el->events,

    string_metrics->strings,
    string_metrics->segments,
    SEGMENT_SIZE,

    iostat->writes,
    iostat->reads,
    iostat->in,
    iostat->out
  );

  append_chars(response, tmp);
  reply_string(c, response);
  release_string(&response);
}
