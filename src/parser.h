/*
 * src/parser.h — Yields commands from the tokenizer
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

#ifndef __PARSER_H
#define __PARSER_H

#include "tokenizer.h"
#include "command.h"
#include "bus.h"

typedef enum parser_state {
  PSR_INIT,
  PSR_READING_COMMAND_LINE,
  PSR_READING_ARRAY
} parser_state;

typedef struct argument {
  string *string;
  struct line_item *next;
} argument;

typedef struct arguments {
  int count;
  argument *first;
  argument *last;
} arguments;

typedef struct parser {
  parser_state state;
  int commands;
  tokenizer *tkz;
  arguments *args;
  bool commented_line;
  int expected_strings;
} parser;

parser *new_parser(bus *bus);
void destroy_parser(parser **psrr);
command *next_command(parser *psr, error **err);
int current_lineno(parser *psr);

#endif // __PARSER_H
