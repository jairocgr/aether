/*
 * src/mstring.c — Dynamic allocated string library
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
#include <stdbool.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <math.h>

#include "mstring.h"
#include "mem.h"
#include "bool.h"
#include "chars.h"
#include "err.h"
#include "panic.h"
#include "log.h"

static string_stat_t string_stat;

string_stat_t *get_string_metrics()
{
  return &string_stat;
}

string *new_string(void)
{
  string *s = (string *) allocm(sizeof(string));
  s->refcount++;
  string_stat.strings++;
  return s;
}

static segment *new_segment(void)
{
  string_stat.segments++;
  return (segment *) allocm(sizeof(segment));
}

void upprcase(string *s)
{
  segment *sgmt;
  int sgmt_pos;

  sgmt = s->first; while (sgmt != NULL) {
    for (sgmt_pos = 0; sgmt_pos < sgmt->length; sgmt_pos++) {
      sgmt->data[sgmt_pos] = toupper(sgmt->data[sgmt_pos]);
    }
    sgmt = sgmt->next;
  }
}

bool string_equals(string *a, string *b)
{
  segment *sgmta, *sgmtb;
  int i;

  if (a->length != b->length) {
    return FALSE;
  }

  sgmta = a->first;
  sgmtb = b->first;

  while (sgmta != NULL) {
    for (i = 0; i < sgmta->length; i++) {
      if (sgmta->data[i] != sgmtb->data[i]) {
        return FALSE;
      }
    }
    sgmta = sgmta->next;
    sgmtb = sgmtb->next;
  }

  return TRUE;
}

bool stringeqchs(string *s, char *chars)
{
  segment *sgmt;
  int i = 0, sgmt_pos;

  if (s->length != strlen(chars)) {
    return FALSE;
  }

  sgmt = s->first; while (sgmt != NULL) {
    for (sgmt_pos = 0; sgmt_pos < sgmt->length; sgmt_pos++) {
      if (sgmt->data[sgmt_pos] != chars[i++]) {
        return FALSE;
      }
    }
    sgmt = sgmt->next;
  }

  return TRUE;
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

#define ZERO_CHAR 48
#define NINE_CHAR 57
static bool ascii_digit(char ch)
{
  return ch >= ZERO_CHAR && ch <= NINE_CHAR;
}

static bool would_overflow(uint32_t a, uint32_t b)
{
  if (b > (UINT32_MAX - a)) {
    return TRUE;
  }

  return FALSE;
}

bool string_contains_uint32(string *s)
{
  segment *sgmt;
  int pos = s->length, sgmt_pos, chval;
  uint32_t acc = 0, term;
  char ch;

  if (s->length == 0) {
    return FALSE;
  }

  sgmt = s->first; while (sgmt != NULL) {
    for (sgmt_pos = 0; sgmt_pos < sgmt->length; sgmt_pos++) {
      ch = sgmt->data[sgmt_pos];
      if (!ascii_digit(ch)) return FALSE;
      chval = ascii2int(ch);
      if (chval > 0) {
        if (pos > 10) return FALSE;
        term = chval * pow(10, pos-1);
        if (would_overflow(acc, term)) return FALSE;
        acc = acc + term;
      }
      pos--;
    }
    sgmt = sgmt->next;
  }

  return TRUE;
}

uint32_t string2uint32(string *s)
{
  segment *sgmt;
  int pos = s->length, sgmt_pos;
  uint32_t value = 0;

  sgmt = s->first; while (sgmt != NULL) {
    for (sgmt_pos = 0; sgmt_pos < sgmt->length; sgmt_pos++) {
      value += ascii2int(sgmt->data[sgmt_pos]) * pow(10, --pos);
    }
    sgmt = sgmt->next;
  }

  return value;
}

static bool is_new_string(string *s)
{
  return s->first == NULL;
}

static void add_empty_segment(string *s)
{
  s->first = s->last = new_segment();
}

static bool sgmt_has_room(segment *sgmt)
{
  return sgmt->length < SEGMENT_SIZE;
}

static segment *append_sgmt(string *s)
{
  segment *last = s->last;
  segment *new = new_segment();

  last->next = new;
  s->last = new;

  return s->last;
}

static segment *get_segment_with_room(string *s)
{
  if (is_new_string(s)) {
    add_empty_segment(s);
    return s->last;
  }

  if (sgmt_has_room(s->last)) {
    return s->last;
  }

  return append_sgmt(s);
}

static void sgmt_append(segment *sgmt, const char ch)
{
  sgmt->data[sgmt->length++] = ch;
}

void append_char(string *s, char ch)
{
  segment *segment = get_segment_with_room(s);
  sgmt_append(segment, ch);
  s->length++;
}

void append_chars(string *s, char *chars)
{
  for (int i = 0; i < strlen(chars); i++) {
    append_char(s, chars[i]);
  }
}

#define ITOA_MAX_LENGTH 32
void append_int(string *s, int value)
{
  char str[ITOA_MAX_LENGTH];
  snprintf(str, ITOA_MAX_LENGTH, "%d", value);
  append_chars(s, str);
}

void append_string(string *s, string *appendee)
{
  bool end = FALSE;
  char ch;
  for (end = FALSE, ch = peek(appendee, &end);
    !end;
    next(appendee), ch = peek(appendee, &end)) {
    append_char(s, ch);
  }
}

char *string2chars(string *s, int maxlen)
{
  if (maxlen == 0 || maxlen > s->length) {
    maxlen = s->length;
  }

  char *chars = (char *) allocm(sizeof(char) * (maxlen + 1));
  segment *sgmt = s->first;
  int i, j = 0;

  while (sgmt != NULL) {
    for (i = 0; i < sgmt->length; i++) {
      if (j < maxlen) {
        chars[j++] = sgmt->data[i];
      }
    }
    if (j == maxlen) break;
    sgmt = sgmt->next;
  }

  // If the string is biger then max allowed lenght, we must put ellipsis
  // in the trailing chars sinalizing that the real string can't be fully
  // represented
  //
  if (s->length > maxlen && maxlen > 3) {
    chars[--j] = DOT;
    chars[--j] = DOT;
    chars[--j] = DOT;
  }

  return chars;
}

void destroy_string(string **ss)
{
  string *s = *ss;
  segment *next, *curr;

  if (s == NULL) {
    panic("Trying to destroy a string via a NULL pointer");
  }

  string_stat.strings--;

  // Destroy all data segment
  curr = s->first; while (curr != NULL) {
    string_stat.segments--;
    next = curr->next;
    mfree(curr);
    curr = next;
  }

  // Destroy the string data structure
  mfree(s);
  *ss = NULL;
}

void bind_string(string *s)
{
  s->refcount++;
}

void release_string(string **ss)
{
  if (--(*ss)->refcount == 0) {
    destroy_string(ss);
  }
}

static char eos(bool *end)
{
  if (end != NULL) *end = TRUE;
  return 0;
}

static char next_char(string *s, bool remove, bool *end)
{
  if (is_new_string(s)) return eos(end);
  if (s->curr == NULL) s->curr = s->first;
  if (s->index < s->curr->length) {
    if (remove) return s->curr->data[s->index++];
    else return s->curr->data[s->index];
  } else {

    s->curr = s->curr->next;
    s->index = 0;

    // We've reach the end of string
    if (s->curr == NULL) return eos(end);

    // Yield the next ch from the next — now current — sgmt
    return next_char(s, remove, end);
  }
}

char peek(string *s, bool *end)
{
  return next_char(s, FALSE, end);
}

void next(string *s)
{
  next_char(s, TRUE, NULL);
}

string *create_string(char *chs)
{
  string *s = new_string();
  append_chars(s, chs);
  return s;
}

int hash_code(string *s)
{
  int i, j = s->length + 31, hash = 0;

  segment *sgmt = s->first;

  while (sgmt != NULL) {
    for (i = 0; i < sgmt->length; i++) {
      hash = hash + pow(sgmt->data[i] * 31, j--);
    }
    sgmt = sgmt->next;
  }

  return hash;
}
