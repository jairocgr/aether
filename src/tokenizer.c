/*
 * src/tokenizer.c — A tokenizer for our small command protocol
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

#include <math.h>

#include "tokenizer.h"
#include "mem.h"
#include "bool.h"
#include "si.h"
#include "chars.h"
#include "panic.h"

#define TOKEN_MAX_LEN 1024 * 1024 * 128 // 128mb
#define SCAPE BACKSLASH  // The backslash char "\"

static bool printable(char c)
{
  return c >= SPACE;
}

static bool space_char(char ch)
{
  return ch == SPACE || ch == TAB;
}

static token *new_token(token_type type)
{
  token *tk = (token *) allocm(sizeof(token));
  switch (type) {
    case TK_STRING:
    case TK_IDENTIFIER:
    case TK_BIN_STRING:
      tk->string = new_string();

    default:
      tk->type = type;
  }

  return tk;
}

tokenizer *new_tokenizer(bus *bus)
{
  tokenizer *tkz = allocm(sizeof(tokenizer));
  tkz->state = TKZ_WAITING_FOR_TOKEN;
  tkz->bus = bus;
  return tkz;
}

void destroy_token(token **tkk)
{
  token *tk = *tkk;
  if (tk->string != NULL) {
    release_string(&tk->string);
  }
  mfree(tk);
  *tkk = NULL;
}

void destroy_tokenizer(tokenizer **tkzz)
{
  tokenizer *tkz = *tkzz;
  if (tkz->tk != NULL) destroy_token(&tkz->tk);
  mfree(tkz);
  *tkzz = NULL;
}

string *unbox(token **tkk)
{
  token *tk = *tkk;
  string *s = tk->string;
  mfree(tk);
  *tkk = NULL;
  return s;
}

static string *yield_token(tokenizer *tkz)
{
  token *tk = tkz->tk;
  if (tk->type == TK_EOL) tkz->lines++;
  tkz->tk = NULL;
  return tk;
}

static string discard_token(tokenizer *tkz)
{
  if (tkz->tk != NULL) {
    token *tk = yield_token(tkz);
    destroy_token(&tk);
  }
}

static bool non_ascii(int ch)
{
  return ch > 127 || ch < 0;
}

#define ZERO_CHAR 48
#define NINE_CHAR 57
static bool ascii_digit(char ch)
{
  return ch >= ZERO_CHAR && ch <= NINE_CHAR;
}

static int ascii2int(char ch)
{
  switch (ch) {
    case 48: return 0;
    case 49: return 1;
    case 50: return 2;
    case 51: return 3;
    case 52: return 4;
    case 53: return 5;
    case 54: return 6;
    case 55: return 7;
    case 56: return 8;
    case 57: return 9;
    default:
      panic("Invalid ASCII '%c' to int", ch);
  }
}

static bool reach_size_limit(tokenizer *tkz)
{
  return tkz->tk->string->length == TOKEN_MAX_LEN;
}

#define STRING_SIZE_RADIX 10
static void increase_size(token *tk, char digit)
{
  int value = ascii2int(digit);
  tk->size = tk->size * STRING_SIZE_RADIX + value;
}

token *next_token(tokenizer *tkz, error **err)
{
  char ch;

  while(TRUE) {
    ch = peekch(tkz->bus, err);
    if (has_error(err)) {
      if ((*err)->code == ERR_IO_AGAIN) {
        return NULL;
      }
      // Go to the tear down label
      goto err;
    }

    switch (tkz->state) {
      case TKZ_WAITING_FOR_TOKEN:
        if (ch == DOLLAR) {
          tkz->tk = new_token(TK_BIN_STRING);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_SIZE;
        }
        else if (ch == ASTERISK) {
          tkz->tk = new_token(TK_ARRAY);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_SIZE;
        }
        else if (non_ascii(ch)) {
          // We assume that a unicoded or extended ascci token is coming, so
          // we prepare the tokenizer to start reading to a incoming token
          // from the i/o bus
          //
          tkz->tk = new_token(TK_IDENTIFIER);
          append_char(tkz->tk->string, ch);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_IDENTIFIER;
        }
        else if (ch == NUMBER_SIGN) {
          tkz->tk = new_token(TK_COMMENT);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_COMMENT;
        }
        else if (ch == SPACE || ch == TAB) {
          // Eat and ignore the space between tokens
          rmch(tkz->bus);
          tkz->state = TKZ_WAITING_FOR_TOKEN;
        }
        else if (ch == CARRY_RETURN) {
          // Then we are waiting for a \n to come and end the line
          tkz->tk = new_token(TK_EOL);
          rmch(tkz->bus);
          tkz->state = TKZ_WAITING_EOL;
        }
        else if (ch == LINE_FEED) {
          // We've reach the end of the line and we must release a EOL token
          rmch(tkz->bus);
          tkz->state = TKZ_WAITING_FOR_TOKEN;
          tkz->lines++;
          return new_token(TK_EOL);
        }
        else if (ch == SINGLE_QUOTE || ch == DOUBLE_QUOTE) {
          tkz->tk = new_token(TK_STRING);
          tkz->tk->delimiter = ch;
          tkz->state = TKZ_READING_STRING;
          rmch(tkz->bus);
        }
        else if (printable(ch)) {
          // Prepare the tokenizer to start reading to a incoming token
          tkz->tk = new_token(TK_IDENTIFIER);
          append_char(tkz->tk->string, ch);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_IDENTIFIER;
        }
        else {
          goto illegal_char;
        }
        break;

      case TKZ_READING_STRING:
        if (ch == CARRY_RETURN || ch == LINE_FEED) {
          goto unexpected_eol;
        }
        else if (ch == SCAPE) {
          if (reach_size_limit(tkz)) goto token_too_big;
          append_char(tkz->tk->string, ch);
          rmch(tkz->bus);
          tkz->state = TKZ_SCAPE;
        }
        else if (ch == tkz->tk->delimiter) {
          // We've reached the end of the string
          rmch(tkz->bus);
          tkz->state = TKZ_WAITING_SPACE_FOR_EOS;
          return yield_token(tkz);
        }
        else {
          // If we've got a DOUBLE_QUOTE char here it means that we are reading
          // a SINGLE_QUOTED string and we should store the " properly SCAPED
          if (ch == DOUBLE_QUOTE) append_char(tkz->tk->string, SCAPE);
          if (reach_size_limit(tkz)) goto token_too_big;
          // Add whatever ch is to the string being read
          append_char(tkz->tk->string, ch);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_STRING;
        }
        break;

      case TKZ_READING_IDENTIFIER:
        if (ch == CARRY_RETURN || ch == LINE_FEED) {
          tkz->state = TKZ_WAITING_FOR_TOKEN;
          return yield_token(tkz);
        }
        else if (ch == SPACE || ch == TAB) {
          tkz->state = TKZ_WAITING_FOR_TOKEN;
          return yield_token(tkz);
        }
        else if (ch == DOUBLE_QUOTE || ch == SINGLE_QUOTE) {
          goto unexpected_quote;
        }
        else if (printable(ch) || non_ascii(ch)) {
          if (reach_size_limit(tkz)) goto token_too_big;
          append_char(tkz->tk->string, ch);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_IDENTIFIER;
        }
        else {
          goto illegal_char;
        }
        break;

      case TKZ_READING_COMMENT:
        if (ch == CARRY_RETURN || ch == LINE_FEED) {
          tkz->state = TKZ_WAITING_FOR_TOKEN;
          return yield_token(tkz);
        }
        else {
          rmch(tkz->bus);
          tkz->state = TKZ_READING_COMMENT;
        }
        break;

      case TKZ_SCAPE:
        if (reach_size_limit(tkz)) goto token_too_big;
        append_char(tkz->tk->string, ch);
        rmch(tkz->bus);
        tkz->state = TKZ_READING_STRING;
        break;

      case TKZ_WAITING_EOL:
        if (ch != LINE_FEED) goto missing_lf;
        rmch(tkz->bus);
        tkz->state = TKZ_WAITING_FOR_TOKEN;
        return yield_token(tkz);

      case TKZ_WAITING_SPACE_FOR_EOS:
        if (ch == LINE_FEED || ch == CARRY_RETURN || ch == SPACE)
          tkz->state = TKZ_WAITING_FOR_TOKEN;
        else goto unexpected_char_eos;
        break;

      case TKZ_READING_SIZE:
        if (ascii_digit(ch)) {
          increase_size(tkz->tk, ch);
          rmch(tkz->bus);
          tkz->state = TKZ_READING_SIZE;
        }
        else if (ch == CARRY_RETURN || ch == LINE_FEED) {
          if (tkz->tk->type == TK_ARRAY) {
            tkz->state = TKZ_WAITING_FOR_TOKEN;
            return yield_token(tkz);
          } else {
            tkz->state = TKZ_READING_BIN_STRING_SEPARATOR;
          }
        }
        else goto illegal_char;
        break;

      case TKZ_READING_BIN_STRING_SEPARATOR:
        if (ch == CARRY_RETURN) {
          // Not counting the number of CR read, we will accept the odd
          // case of we have multiples CR before a LF
          //
          // Something like this will be accepted
          //  "$343\r\r\r\r\r\n{string_content...}\r\n..."
          //
          // TODO: Reconsider this case!
          //
          rmch(tkz->bus);
          tkz->state = TKZ_READING_BIN_STRING_SEPARATOR;
        }
        else if (ch == LINE_FEED) {
          rmch(tkz->bus);
          tkz->state = TKZ_READING_BIN_STRING;
          tkz->lines++;
        }

        else goto illegal_char;
        break;

      case TKZ_READING_BIN_STRING:
        if (tkz->tk->string->length == tkz->tk->size) {
          tkz->state = TKZ_WAITING_EOBS;
          break;
        }
        append_char(tkz->tk->string, ch);
        rmch(tkz->bus);
        tkz->state = TKZ_READING_BIN_STRING;
        break;

      case TKZ_WAITING_EOBS:
        if (ch == CARRY_RETURN) {
          // Not counting the number of CR read, we will accept the odd
          // case of we have multiples CR before a LF
          //
          // Something like this will be accepted
          //  "${size}\r\n{string_content}\r\r\r\n..."
          //
          // TODO: Reconsider this case!
          //
          rmch(tkz->bus);
          tkz->state = TKZ_WAITING_EOBS;
        }
        else if (ch == LINE_FEED) {
          // We've reached the EOBS
          rmch(tkz->bus);
          tkz->state = TKZ_WAITING_FOR_TOKEN;
          tkz->lines++;
          return yield_token(tkz);
        }
        else goto illegal_char;
        break;

      default:
        panic("Invalid tokenizer state %i", tkz->state);
    }
  }

missing_lf:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Missing line feed char (line %i)", tkz->lines);
  goto err;

illegal_char:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Illegal char int=%i (line %i)", ch, tkz->lines);
  goto err;

unexpected_quote:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Unexpected quote (line %i)", tkz->lines);
  goto err;

unexpected_char_eos:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Unexpected '%c' next to EOS (line %i)", ch, tkz->lines);
  goto err;

unexpected_eol:
  put_error(err, ERR_PROTOCOL);
  fmt_message(err, "Unexpected EOL (line %i)", tkz->lines);
  goto err;

token_too_big:
  put_error(err, ERR_TOKEN_TOO_BIG);
  fmt_message(err, "Token larger than %imb (line %i)",
    bytes2mb(TOKEN_MAX_LEN), tkz->lines);

err:
  discard_token(tkz);
  tkz->state = TKZ_ERR;
  return NULL;
}
