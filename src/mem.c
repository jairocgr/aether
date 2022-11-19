/*
 * src/mem.c — A wrapper arround libc's malloc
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

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "err.h"
#include "panic.h"

static size_t allocated_mem = 0;

size_t get_allocated_mem()
{
  return allocated_mem;
}

void *allocm(size_t size)
{
  size_t total_size = size + sizeof(size_t);
  void *ptr = malloc(total_size);

  if (ptr == NULL) {
    //
    // Since we couldn't allocate new memory, we can't expect to have enought
    // memory to perform any fancy gracefull exiting.
    //
    // It's best to promptly exit the program
    //
    fprintf(stderr, "Can not allocate memory (exiting)\n");
    exit(ERR_MEMALLOC);
  }

  // Zero the memory block
  memset(ptr, 0, total_size);

  // Record the block size in the begining of
  // the allocated block
  *((size_t *) ptr) = size;

  // Add the new allocated space to the global counter
  allocated_mem += total_size;

  // Return a pointer to the offsetted address
  return (char *) ptr + sizeof(size_t);
}

void mfree(void *ptr)
{
  void *block_ptr;
  size_t block_size;

  if (ptr == NULL) {
    panic("Try to free a NULL pointer");
  }

  // Retrieve the pointer to the full block
  block_ptr = (char *) ptr - sizeof(size_t);

  // Decrease the global mem counter
  block_size = *((size_t *) block_ptr);
  allocated_mem -= block_size;

  free(block_ptr);
}
