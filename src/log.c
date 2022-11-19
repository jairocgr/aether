/*
 * src/log.c — A multi-level logging library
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
#include <time.h>
#include <string.h>

#include "bool.h"
#include "log.h"
#include "chars.h"

static bool print_time = FALSE;

void log_time(bool enable)
{
  print_time = enable;
}

#define LOG_OUTPUT_BUFF 256
void lg(log_level level, char *msg, ...)
{
  char output[LOG_OUTPUT_BUFF] = "", ch;

  // To be more UNIX/Posix, we must write errors to the error stream.
  // Check the man page for stderr(3)
  FILE *out = level >= ERR ? stderr : stdout;

  va_list args;
  va_start(args, msg);
  vsnprintf(output, sizeof(output), msg, args);
  va_end(args);

  if (print_time) {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    fprintf(out, "\033[2;37m%d%02d%02d %02d:%02d:%02d\033[0m ",
      tm.tm_year + 1900,
      tm.tm_mon + 1,
      tm.tm_mday,
      tm.tm_hour,
      tm.tm_min,
      tm.tm_sec);
  }

  switch (level) {
    case INFO:  fprintf(out, "\033[36mINFO\033[0m  "); break;
    case WARN:  fprintf(out, "\033[1;33mWARN\033[0m  "); break;
    case ERR:   fprintf(out, "\033[1;31mERROR\033[0m "); break;
    case DBUG:
    default:
      fprintf(out, "\033[37mDEBUG\033[0m ");
  }

  for (int i = 0; i < strlen(output); i++) {
    ch = output[i];

    if (ch == LINE_FEED) {
      fprintf(out, "{lf}");
    } else if (ch == CARRY_RETURN) {
      fprintf(out, "{cr}");
    } else if (ch == 0) {
      fprintf(out, "{nil}");
    } else {
      fprintf(out, "%c", ch);
    }
  }

  fprintf(out, "\n"); // Append a line-break char to every log entry
}
