/*
 * src/command.h — Data structure to represent our commands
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

#ifndef __COMMAND_H
#define __COMMAND_H

#include "mstring.h"

typedef enum opcode {
  OP_INVALID = -1,
  OP_SET     = 0,
  OP_GET     = 1,
  OP_RM      = 2,
  OP_RMALL   = 4,
  OP_STATS   = 8,
  OP_LIST    = 16,
  OP_PING    = 32,
  OP_EXIT    = 64,
} opcode;

typedef enum command_type {
  READ, WRITE, CONTROL
} command_type;

typedef struct command {
  opcode op;
  void *params;
  string *key;
  string *value;
  uint32_t expiration;
  int client;
  int queued;
  int time;
} command;

command *new_command(opcode op);
void destroy_command(command **cmdd);

opcode string2opcode(string *s);
char *opcode2chars(opcode op);

#endif // __COMMAND_H
