/*
 * src/map.c — Hash map implementation for the key-val function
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
#include <stddef.h>
#include <time.h>

#include "map.h"
#include "mem.h"

struct hash_node {
  string *key;
  string *value;
  time_t creation;
  uint32_t expiration;
  struct hash_node *next;
};

struct hash_map {
  int capacity;
  int itens;
  int dirty;
  hash_node **buckets;
  int current_bucket;

  // Internal cursor to iterate over the map keys
  hash_node *current;
  int current_item_no;
};

hash_map *new_hash_map(int capacity)
{
  hash_map *map = (hash_map *) allocm(sizeof(hash_map));
  map->capacity = capacity;
  map->buckets = (hash_map *) allocm(sizeof(hash_map *) * capacity);
  return map;
}

static hash_node *new_hash_node(string *key, string *value, uint32_t expiration)
{
  hash_node *node = (hash_node *) allocm(sizeof(hash_node));
  bind_string(key);
  bind_string(value);
  node->key = key;
  node->value = value;
  node->expiration = expiration;
  node->creation = time(NULL);
  return node;
}

bool map_exists(hash_map *m, string *key)
{
  return map_get(m, key) != NULL;
}

void map_set(hash_map *m, string *key, string *value, uint32_t expiration)
{
  int index = hash_code(key) & m->capacity;
  hash_node *curr;

  if (m->buckets[index] == NULL) {
    m->buckets[index] = new_hash_node(key, value, expiration);
    m->itens++;
    m->dirty++;
    return;
  }

  curr = m->buckets[index]; while (curr != NULL) {
    if (string_equals(curr->key, key)) {
      release_string(&curr->value);
      curr->value = value; // Update it's value and expiration
      curr->expiration = expiration;
      bind_string(curr->value);
      m->dirty++;
      return;
    }
    if (curr->next == NULL) {
      curr->next = new_hash_node(key, value, expiration);
      m->itens++;
      m->dirty++;
      return;
    }
    curr = curr->next;
  }
}

static void destroy_hash_node(hash_node *node)
{
  release_string(&node->key);
  release_string(&node->value);
  mfree(node);
  return;
}

void map_rm(hash_map *m, string *searched)
{
  int index = hash_code(searched) & m->capacity;
  hash_node *prev = NULL, *curr;

  curr = m->buckets[index];

  while (curr != NULL) {
    if (string_equals(curr->key, searched)) {
      if (curr == m->buckets[index]) {
        m->buckets[index] = curr->next;
      } else {
        prev->next = curr->next;
      }
      m->dirty++;
      m->itens--;
      destroy_hash_node(curr);
      return;
    } else {
      prev = curr;
      curr = curr->next;
    }
  }
}

void expire_keys(hash_map *m)
{
  hash_node *next = NULL, *curr, *prev;
  time_t now = time(NULL), age;

  for(int i = 0; i < m->capacity; i++) {
    curr = m->buckets[i];
    prev = NULL;
    while (curr != NULL) {
      next = curr->next;
      age = now - curr->creation;
      if (curr->expiration > 0 && age >= curr->expiration) {
        destroy_hash_node(curr);
        m->dirty++;
        m->itens--;
        if (prev == NULL) m->buckets[i] = next;
        else prev->next = next;
        curr = next;
      } else {
        prev = curr;
        curr = next;
      }
    }
  }
}

void map_rmall(hash_map *m)
{
  hash_node *next = NULL, *curr;

  for(int i = 0; i < m->capacity; i++) {
    curr = m->buckets[i];
    while (curr != NULL) {
      next = curr->next;
      destroy_hash_node(curr);
      m->dirty++;
      m->itens--;
      curr = next;
    }

    m->buckets[i] = NULL;
  }
}

string *map_get(hash_map *m, string *searched)
{
  int index = hash_code(searched) & m->capacity;
  hash_node *prev = NULL, *curr;

  curr = m->buckets[index];

  while (curr != NULL) {
    if (string_equals(curr->key, searched)) {
      return curr->value;
    } else {
      prev = curr;
      curr = curr->next;
    }
  }
}

hash_node *map_next(hash_map *m)
{
  if (m->current == NULL) {
    for (m->current_bucket = 0; m->current_bucket < m->capacity; m->current_bucket++) {
      if (m->buckets[m->current_bucket] != NULL) {
        m->current_item_no++;
        m->current = m->buckets[m->current_bucket];
        return m->current;
      }
    }
    return m->current;
  } else {
    if (m->current->next == NULL) {
      for (m->current_bucket++; m->current_bucket < m->capacity; m->current_bucket++) {
        if (m->buckets[m->current_bucket] != NULL) {
          m->current_item_no++;
          m->current = m->buckets[m->current_bucket];
          return m->current;
        }
      }
      m->current_item_no = 0;
      m->current = NULL;
    } else {
      m->current_item_no++;
      m->current = m->current->next;
    }
    return m->current;
  }
}

bool has_next(hash_map *m)
{
  return m->current_item_no < m->itens;
}

bool is_dirty(hash_map *m)
{
  return m->dirty > 0;
}

void undirty(hash_map *m)
{
  return m->dirty = 0;
}

int map_size(hash_map *m)
{
  return m->itens;
}

bool durable(hash_node *n)
{
  return n->expiration == 0;
}

string *hash_node_key(hash_node *n)
{
  return n->key;
}

string *hash_node_value(hash_node *n)
{
  return n->value;
}
