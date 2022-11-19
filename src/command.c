/*
 * src/command.c — Data structure to represent our commands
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

#include <stddef.h>

#include "command.h"
#include "mem.h"
#include "panic.h"
#include "ensure.h"

typedef struct command_entry {
  command_type type;
  opcode code;
  char *mnemonic;
} command_entry;

const command_entry command_table[] = {
  { CONTROL, OP_PING,  "PING" },
  { WRITE,   OP_SET,   "SET" },
  { READ,    OP_GET,   "GET" },
  { WRITE,   OP_RM,    "RM" },
  { CONTROL, OP_STATS, "STATS" },
  { CONTROL, OP_LIST,  "LIST" },
  { WRITE,   OP_RMALL, "RMALL" },
  { CONTROL, OP_EXIT,  "EXIT" },
};

const int COMMAND_TABLE_SIZE = sizeof(command_table) / sizeof(command_entry);

command *new_command(opcode op)
{
  command *cmd = (command *) allocm(sizeof(command));
  cmd->op = op;
  return cmd;
}

void destroy_command(command **cmdd)
{
  command *cmd = *cmdd;

  ensure(cmd != NULL);

  switch (cmd->op) {
    case OP_GET:
      release_string(&cmd->key);
      break;
    case OP_SET:
      release_string(&cmd->key);
      release_string(&cmd->value);
      break;
    case OP_RM:
      release_string(&cmd->key);
      break;
    default:
     break;
  }

  mfree(cmd);
  *cmdd = NULL;
}

opcode string2opcode(string *s)
{
  for (int i = 0; i < COMMAND_TABLE_SIZE; i++) {
    if (stringeqchs(s, command_table[i].mnemonic)) {
      return command_table[i].code;
    }
  }

  return OP_INVALID;
}

char *opcode2chars(opcode op)
{
  for (int i = 0; i < COMMAND_TABLE_SIZE; i++) {
    if (op == command_table[i].code) {
      return command_table[i].mnemonic;
    }
  }

  panic("Illegal opcode %i", op);
}
