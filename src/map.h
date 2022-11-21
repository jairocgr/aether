/*
 * src/map.h — Hash map implementation for the key-val function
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

#ifndef __MAP_H
#define __MAP_H

#include <sys/time.h>
#include <stdbool.h>

#include "mstring.h"

typedef struct hash_node {
  string *key;
  string *value;
  time_t creation;
  uint32_t expiration;
  struct hash_node *next;
} hash_node;

typedef struct hash_map {
  int capacity;
  int itens;
  int dirty;
  hash_node **buckets;
  int current_bucket;

  // Internal cursor to iterate over the map keys
  hash_node *current;
  int current_item_no;
} hash_map;

hash_map *new_hash_map(int size);
bool map_exists(hash_map *m, string *key);
void map_set(hash_map *m, string *key, string *value, uint32_t expiration);
void map_rm(hash_map *m, string *key);
void map_rmall(hash_map *m);
void expire_keys(hash_map *m);
string *map_get(hash_map *m, string *key);

/* To iterate over all the nodes, use next until has_next is FALSE */
hash_node *map_next(hash_map *m);
bool has_next(hash_map *m);

#endif // __MAP_H
