/*
 * src/tokenizer.h — A tokenizer for our small command protocol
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


#ifndef __TOKENIZER_H
#define __TOKENIZER_H

#include "mstring.h"
#include "bus.h"

typedef enum tokenizer_state {
  TKZ_WAITING_FOR_TOKEN,
  TKZ_READING_IDENTIFIER,
  TKZ_READING_STRING,
  TKZ_WAITING_SPACE_FOR_EOS,
  TKZ_WAITING_EOL,
  TKZ_READING_COMMENT,
  TKZ_READING_SIZE,
  TKZ_READING_BIN_STRING_SEPARATOR,
  TKZ_WAITING_EOBS,
  TKZ_READING_BIN_STRING,
  TKZ_SCAPE,
  TKZ_ERR,
} tokenizer_state;

typedef enum token_type {
  TK_COMMENT,    // A comment started by #
  TK_IDENTIFIER, // Unquoted character segment
  TK_STRING,     // A quoted of double quoted string
  TK_EOL,        // End of line (\n or \r\n)
  TK_ARRAY,      // RESP token telling how many BIN_STRING are expected next
  TK_BIN_STRING, // RESP pre-fixed lenght binary-safe string
} token_type;

typedef struct token {
  token_type type;
  char delimiter;
  string *string;
  int size;
} token;

typedef struct tokenizer {
  tokenizer_state state;
  token *tk;
  int lines;
  bus *bus;
} tokenizer;

tokenizer *new_tokenizer(bus *bus);
token *next_token(tokenizer *tkz, error **err);
string *unbox(token **tk);
void destroy_token(token **tk);
void destroy_tokenizer(tokenizer **tkz);

#endif // __TOKENIZER_H
