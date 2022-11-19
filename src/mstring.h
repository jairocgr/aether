/*
 * src/mstring.h — Dynamic allocated string library
 *
 * A memory efficient way to store strings. It can store large strings in using
 * a linked list of small fix-sized segments.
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

#ifndef __MSTRING_H
#define __MSTRING_H

#include <stdbool.h>
#include <stdint.h>

#define SEGMENT_SIZE 64

typedef struct segment {
  char data[SEGMENT_SIZE];
  int length;
  struct segment *next;
} segment;

typedef struct string {
  int length;
  segment *first;
  segment *last;
  segment *curr;
  int index;
  int refcount;
} string;

typedef struct string_stat {
  int strings;
  int segments;
} string_stat_t;

string_stat_t *get_string_metrics();

string *new_string(void);
void destroy_string(string **ss);
string *create_string(char *chs);

int hash_code(string *s);
void bind_string(string *s);
void release_string(string **ss);
void append_char(string *s, char ch);
void append_chars(string *s, char *chars);
void append_int(string *s, int value);
void append_string(string *s, string *appendee);
char *string2chars(string *s, int maxlen);
bool stringeqchs(string *s, char *chars);
void upprcase(string *s);
bool string_equals(string *a, string *b);
bool string_contains_uint32(string *s);
uint32_t string2uint32(string *s);

void next(string *s);
char peek(string *s, bool *end);

#endif // __MSTRING_H
