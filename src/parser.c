/*
 * src/parser.c — Yields commands from a I/O bus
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

#include "chars.h"
#include "tokenizer.h"
#include "parser.h"
#include "mem.h"
#include "bool.h"
#include "log.h"
#include "panic.h"

typedef void read_command_params(command *cmd, arguments *arg, error **err);

typedef struct parser_entry {
  opcode code;
  int min_params;
  int max_params;
  read_command_params *reader;
} parser_entry;

static void read_get_params(command *cmd, arguments *arg, error **err);
static void read_set_params(command *cmd, arguments *arg, error **err);
static void read_rm_params(command *cmd, arguments *arg, error **err);

static const parser_entry parser_table[] = {
  { OP_EXIT,  0, 0, NULL,            },
  { OP_PING,  0, 0, NULL,            },
  { OP_GET,   1, 1, read_get_params  },
  { OP_SET,   2, 4, read_set_params  },
  { OP_RM,    1, 1, read_rm_params   },
  { OP_LIST,  0, 0, NULL             },
  { OP_RMALL, 0, 0, NULL             },
  { OP_STATS, 0, 0, NULL             },
};

static const int PARSER_TABLE_SIZE =
  sizeof(parser_table) / sizeof(parser_entry);

static arguments *new_arguments()
{
  return (arguments *) allocm(sizeof(arguments));
}

parser *new_parser(bus *bus)
{
  parser *psr = (parser *) allocm(sizeof(parser));
  psr->tkz = new_tokenizer(bus);
  psr->state = PSR_INIT;
  return psr;
}

void destroy_parser(parser **psrr)
{
  parser *psr = *psrr;
  destroy_tokenizer(&psr->tkz);
  mfree(psr);
  *psrr = NULL;
}

static string *rm_string(arguments *args)
{
  if (args->first == NULL) {
    return NULL;
  }

  argument *current = args->first;
  string *s = current->string;
  args->first = current->next;

  if (args->last == current) {
    args->last = NULL;
  }

  mfree(current);
  return s; // TODO: decrease arg count
}

static void destroy_args(arguments **argss)
{
  if (*argss == NULL) {
    return;
  }

  arguments *args = *argss;
  argument *next, *i = args->first;

  while (i != NULL) {
    next = i->next;
    destroy_string(&i->string);
    mfree(i);
    i = next;
  }

  mfree(args);
  *argss = NULL;
}

static void add_argument(arguments *args, string *s)
{
  argument *new = (argument *) allocm(sizeof(argument));
  argument *last = args->last;

  new->string = s;

  if (last == NULL) {
    args->first = args->last = new;
  } else {
    last->next = args->last = new;
  }

  args->count++;
}

static argument *yield_args(parser *psr)
{
  arguments *args = psr->args;
  psr->args = NULL;
  return args;
}

static parser_entry get_entry(command *cmd)
{
  for (int i = 0; i < PARSER_TABLE_SIZE; i++) {
    if (parser_table[i].code == cmd->op) {
      return parser_table[i];
    }
  }

  panic("Invalid command %i\n", cmd->op);
}

int current_lineno(parser *psr)
{
  return psr->tkz->lines;
}

command *next_command(parser *psr, error **err)
{
  command *cmd = NULL;
  arguments *args = NULL;
  string *opcode_string = NULL;

  token *tk; while (TRUE) {
    tk = next_token(psr->tkz, err);
    if (tk == NULL) {
      if ((*err)->code == ERR_IO_AGAIN) {
        return NULL;
      }
      goto err;
    }

    switch (psr->state) {
      case PSR_INIT:
        switch (tk->type) {
          case TK_EOL:
          case TK_COMMENT:
            destroy_token(&tk);
            psr->state = PSR_INIT;
            break;

          case TK_BIN_STRING:
            goto bin_string_before_array;

          case TK_STRING:
          case TK_IDENTIFIER:
            psr->args = new_arguments();
            add_argument(psr->args, unbox(&tk));
            psr->state = PSR_READING_COMMAND_LINE;
            break;

          case TK_ARRAY:
            psr->args = new_arguments();
            psr->expected_strings = tk->size;
            destroy_token(&tk);
            psr->state = PSR_READING_ARRAY;
        }
        break;

      case PSR_READING_COMMAND_LINE:
        if (tk->type == TK_EOL) {
          psr->state = PSR_INIT;
          destroy_token(&tk);
          goto parse_arguments;
        }
        else if (tk->type == TK_STRING || tk->type == TK_IDENTIFIER) {
          add_argument(psr->args, unbox(&tk));
          psr->state = PSR_READING_COMMAND_LINE;
        }
        else if (tk->type == TK_COMMENT) {
          destroy_token(&tk);
          psr->state = PSR_READING_COMMAND_LINE;
        }
        else if (tk->type == TK_BIN_STRING) {
          destroy_token(&tk);
          goto bin_string_before_array;
        }
        else if (tk->type == TK_ARRAY) {
          destroy_token(&tk);
          goto array_midle_of_line;
        }
        break;

      case PSR_READING_ARRAY:
        if (tk->type == TK_EOL) {
          destroy_token(&tk);
          psr->state = PSR_READING_ARRAY;
        }
        else if (tk->type == TK_STRING || tk->type == TK_IDENTIFIER) {
          destroy_token(&tk);
          goto invalid_token_middle_of_array;
        }
        else if (tk->type == TK_COMMENT) {
          destroy_token(&tk);
          goto invalid_token_middle_of_array;
        }
        else if (tk->type == TK_BIN_STRING) {
          add_argument(psr->args, unbox(&tk));
          psr->state = PSR_READING_ARRAY;
          if (psr->args->count == psr->expected_strings) {
            psr->state = PSR_INIT;
            goto parse_arguments;
          }
        }
        else if (tk->type == TK_ARRAY) {
          destroy_token(&tk);
          goto array_inside_array;
        }
        break;

      default:
        panic("Invalid parser state %i", psr->state);
    }
  }

parse_arguments: ;

  args = yield_args(psr);


  if (args->count == 0) {
    // Just assert that the arguments structure has at least one argument.
    // A empty command line should not yield any command from this parser.
    //
    panic("Illegal state! Empty command line");
  }

  // Read the first token to get the opcode
  opcode_string = rm_string(args);
  upprcase(opcode_string);
  opcode op = string2opcode(opcode_string);
  if (op == OP_INVALID) {
    // Truncate by 16 (opcode_string can be absurdly large)
    char *chs = string2chars(opcode_string, 16);
    put_error(err, ERR_PARSING);
    fmt_message(err, "Invalid command \"%s\"", chs);
    mfree(chs);
    goto err;
  }
  destroy_string(&opcode_string);

  cmd = new_command(op);

  parser_entry entry = get_entry(cmd);

  int nparams = args->count - 1;

  if (nparams < entry.min_params) {
    put_error(err, ERR_PARSING);
    fmt_message(err, "To few args, expected min %i", entry.min_params);
    goto err;
  }

  if (nparams > entry.max_params) {
    put_error(err, ERR_PARSING);
    fmt_message(err, "Unknow args, expected max %i given %i",
      entry.max_params,
      nparams);
    goto err;
  }

  if (entry.reader != NULL) {
    entry.reader(cmd, args, err);
    if (*err != NULL) {
      goto err;
    }
  }

  destroy_args(&args);
  psr->commands++;
  return cmd;

array_inside_array:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Invalida array declaration (already inside an array)");
  goto err;

invalid_token_middle_of_array:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Invalid token in the middle of an array");
  goto err;

array_midle_of_line:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Array declaration in the middle of a command line");
  goto err;

bin_string_before_array:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Binary string before a array declaration");

err:
  // Cleanup before return
  if (cmd != NULL) destroy_command(&cmd);
  if (tk != NULL) destroy_token(&tk);
  if (args != NULL) destroy_args(&args);
  if (opcode_string != NULL) destroy_string(&opcode_string);
  return NULL;
}

static void read_get_params(command *cmd, arguments *args, error **err)
{
  cmd->key = rm_string(args);
}

static void read_rm_params(command *cmd, arguments *args, error **err)
{
  cmd->key = rm_string(args);
}

static bool invalid_key(string *key)
{
  bool ended = FALSE, valid;

  while (TRUE) {
    char ch = peek(key, &ended);
    if (ended) break;

    valid = (ch>=65 && ch<=90)  || // Uppercased ascii letter
            (ch>=97 && ch<=122) || // Lowercase
            (ch>=48 && ch<=57)  || // 0 to 9
            (ch == DOT)         ||
            (ch == HYPHEN)      ||
            (ch == UNDERSCORE);


    if (!valid) return TRUE;
    else next(key);
  }

  return FALSE;
}

static void read_set_params(command *cmd, arguments *args, error **err)
{
  if (args->count == 4) {
    put_error(err, ERR_PARSING);
    fmt_message(err, "Unknown 3th argument for SET command");
    return;
  }

  string *tmp = NULL, *tmp2 = NULL;

  cmd->key   = rm_string(args);
  cmd->value = rm_string(args);

  if (invalid_key(cmd->key)) {
    put_error(err, ERR_PARSING);
    fmt_message(err, "Invalid key for SET command");
    return;
  }

  if (args->count == 5) {
    tmp = rm_string(args);
    upprcase(tmp);
    if (stringeqchs(tmp, "EXP")) {
      tmp2 = rm_string(args);
      if (string_contains_uint32(tmp2)) {
        cmd->expiration = string2uint32(tmp2);
      } else {
        char *invalid = string2chars(tmp2, 32);
        put_error(err, ERR_PARSING);
        fmt_message(err, "Invalid expiration time \"%s\"", invalid);
        mfree(invalid);
      }
    } else {
      char *unknown = string2chars(tmp, 32);
      put_error(err, ERR_PARSING);
      fmt_message(err, "Unknown argument \"%s\"", unknown);
      mfree(unknown);
    }
  }

cleanup:
  if (tmp  != NULL) destroy_string(&tmp);
  if (tmp2 != NULL) destroy_string(&tmp2);
}
