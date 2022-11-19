
#include <string.h>
#include <stdio.h>
#include <fcntl.h>

#include "mem.h"
#include "tokenizer.h"
#include "test_utils.h"

struct expected_token_entry {
  token_type type;
  char *chars;
  int size;
};

static void test_tokenizer_empty_input(void);
static void test_tokenizer_single_token(void);
static void test_tokenizer(void);

int main(int argc, char **argv)
{
  RUNT(test_tokenizer_empty_input);
  RUNT(test_tokenizer_single_token);
  RUNT(test_tokenizer);
  ENDTEST();
}

static void test_tokenizer_empty_input(void)
{
  int fd  = open("test/tokenizer/empty_input.txt", O_RDONLY);
  bus *bus = new_bus(fd, 64, BUS_DISK);
  tokenizer *tkz = new_tokenizer(bus);
  token *tk;
  error *err = NULL;

  tk = next_token(tkz, &err);
  if (err == NULL || err->code != ERR_EOF) {
    FAIL("EOF error expected");
  }
  destroy_error(&err);
  ASSERT_NULL(err);
  ASSERT_NULL(tk);
  destroy_tokenizer(&tkz);
  destroy_bus(&bus);
  ASSERT_NULL(tkz);
}

static void test_tokenizer_single_token(void)
{
  int fd  = open("test/tokenizer/single_token.txt", O_RDONLY);
  bus *bus = new_bus(fd, 64, BUS_DISK);
  tokenizer *tkz = new_tokenizer(bus);
  token *tk;
  error *err = NULL;
  int curr_token = 0;
  char *given;

  struct expected_token_entry expected;
  struct expected_token_entry expected_tokens[] = {
    { TK_IDENTIFIER, "single_token" },
    { TK_EOL, NULL },
  };

  int num_expected_tokens = (sizeof(expected_tokens)/sizeof(struct expected_token_entry));

  for (curr_token = 0; curr_token < num_expected_tokens; curr_token++) {
    expected = expected_tokens[curr_token];
    tk = next_token(tkz, &err);
    if (err != NULL) FAIL_ERR(err);
    if (expected.type != tk->type) FAIL("token type not equal");
    if (expected.chars != NULL) {
      given = string2chars(tk->string, 0);
      dd("expected tk %i '%s' to '%s'\n",
        curr_token+1,
        expected.chars,
        given);
      if (strcmp(expected.chars, given) != 0) {
        FAIL("token not equal");
      }
      mfree(given);
    }

    destroy_token(&tk);
    ASSERT_NULL(tk);
  }

  tk = next_token(tkz, &err);
  if (err == NULL || err->code != ERR_EOF) {
    FAIL("EOF error expected");
  }
  destroy_error(&err);
  ASSERT_NULL(err);
  ASSERT_NULL(tk);
  destroy_tokenizer(&tkz);
  destroy_bus(&bus);
  ASSERT_NULL(tkz);
}

static char *type2chars(token_type type) {
  switch (type) {
    case TK_COMMENT: return "TK_COMMENT";
    case TK_IDENTIFIER: return "TK_IDENTIFIER";
    case TK_STRING: return "TK_STRING";
    case TK_EOL: return "TK_EOL";
    case TK_ARRAY: return "TK_ARRAY";
    case TK_BIN_STRING: return "TK_BIN_STRING";
    default:
      FAIL("Invalid token type %i", type);
  }
}

static void test_tokenizer(void)
{
  int fd  = open("test/tokenizer/input.txt", O_RDONLY);
  bus *bus = new_bus(fd, 64, BUS_DISK);
  tokenizer *tkz = new_tokenizer(bus);
  token *tk;
  error *err = NULL;
  int curr_token = 0;
  char *given;

  char image_bytes[] = {
    // This is a octal byte-by-byte representation of the image.jpg file
    // hexdump -b test/tonekinzer/image.jpg
    0377, 0330, 0377, 0340, 0000, 0020, 0112, 0106, 0111, 0106, 0000, 0001, 0001, 0000, 0000, 0001,
    0000, 0001, 0000, 0000, 0377, 0376, 0000, 0037, 0103, 0157, 0155, 0160, 0162, 0145, 0163, 0163,
    0145, 0144, 0040, 0142, 0171, 0040, 0152, 0160, 0145, 0147, 0055, 0162, 0145, 0143, 0157, 0155,
    0160, 0162, 0145, 0163, 0163, 0377, 0333, 0000, 0204, 0000, 0004, 0004, 0004, 0004, 0004, 0004,
    0004, 0004, 0004, 0004, 0006, 0006, 0005, 0006, 0006, 0010, 0007, 0007, 0007, 0007, 0010, 0014,
    0011, 0011, 0011, 0011, 0011, 0014, 0023, 0014, 0016, 0014, 0014, 0016, 0014, 0023, 0021, 0024,
    0020, 0017, 0020, 0024, 0021, 0036, 0027, 0025, 0025, 0027, 0036, 0042, 0035, 0033, 0035, 0042,
    0052, 0045, 0045, 0052, 0064, 0062, 0064, 0104, 0104, 0134, 0001, 0004, 0004, 0004, 0004, 0004,
    0004, 0004, 0004, 0004, 0004, 0006, 0006, 0005, 0006, 0006, 0010, 0007, 0007, 0007, 0007, 0010,
    0014, 0011, 0011, 0011, 0011, 0011, 0014, 0023, 0014, 0016, 0014, 0014, 0016, 0014, 0023, 0021,
    0024, 0020, 0017, 0020, 0024, 0021, 0036, 0027, 0025, 0025, 0027, 0036, 0042, 0035, 0033, 0035,
    0042, 0052, 0045, 0045, 0052, 0064, 0062, 0064, 0104, 0104, 0134, 0377, 0302, 0000, 0021, 0010,
    0000, 0005, 0000, 0005, 0003, 0001, 0042, 0000, 0002, 0021, 0001, 0003, 0021, 0001, 0377, 0304,
    0000, 0024, 0000, 0001, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000,
    0000, 0000, 0000, 0007, 0377, 0332, 0000, 0010, 0001, 0001, 0000, 0000, 0000, 0000, 0025, 0377,
    0304, 0000, 0024, 0001, 0001, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000,
    0000, 0000, 0000, 0000, 0007, 0377, 0332, 0000, 0010, 0001, 0002, 0020, 0000, 0000, 0000, 0053,
    0377, 0304, 0000, 0024, 0001, 0001, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000,
    0000, 0000, 0000, 0000, 0000, 0007, 0377, 0332, 0000, 0010, 0001, 0003, 0020, 0000, 0000, 0000,
    0023, 0377, 0304, 0000, 0024, 0020, 0001, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000,
    0000, 0000, 0000, 0000, 0000, 0000, 0000, 0377, 0332, 0000, 0010, 0001, 0001, 0000, 0001, 0077,
    0000, 0177, 0377, 0304, 0000, 0024, 0021, 0001, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000,
    0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0377, 0332, 0000, 0010, 0001, 0002, 0001, 0001,
    0077, 0000, 0177, 0377, 0304, 0000, 0024, 0021, 0001, 0000, 0000, 0000, 0000, 0000, 0000, 0000,
    0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0000, 0377, 0332, 0000, 0010, 0001, 0003, 0001,
    0001, 0077, 0000, 0177, 0377, 0331
  };

  struct expected_token_entry expected;
  struct expected_token_entry expected_tokens[] = {
    { TK_IDENTIFIER, "æther" },
    { TK_STRING,     " = абвгдеёжзиклмнопрстуфхцч''" },
    { TK_EOL, NULL },

    { TK_STRING,     "p" },
    { TK_IDENTIFIER, "k" },
    { TK_STRING,     "val" },
    { TK_EOL, NULL },
    { TK_IDENTIFIER, "dk" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "get" },
    { TK_IDENTIFIER, "key_name" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "set" },
    { TK_IDENTIFIER, "key" },
    { TK_IDENTIFIER, "value" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "set" },
    { TK_IDENTIFIER, "key" },
    { TK_IDENTIFIER, "value" },
    { TK_IDENTIFIER, "expr" },
    { TK_IDENTIFIER, "360" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "set" },
    { TK_STRING,     "*NxVyH;}qN+OW2r" },
    { TK_IDENTIFIER, LARGE_TEST_STRING },
    { TK_EOL, NULL },

    { TK_EOL, NULL },
    { TK_EOL, NULL },
    { TK_EOL, NULL },
    { TK_EOL, NULL },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "coração" },
    { TK_IDENTIFIER, "latin1" },
    { TK_IDENTIFIER, "份非常简单的说明书" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "set" },
    { TK_IDENTIFIER, "text" },
    { TK_STRING,     "  aXB0IHRvIGNvbnZlcnQgc3RyaW5ncyB0byBhbmQgZnJv \\\"quoted part\\\" " },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "set" },
    { TK_IDENTIFIER, "text" },
    { TK_STRING,     " 5ncyB0byBhbmQgZnJv \\\'quoted part\\\'" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "get" },
    { TK_STRING,     "key with space  \b\f" },
    { TK_EOL, NULL },

    { TK_EOL, NULL },

    { TK_COMMENT, NULL },
    { TK_EOL, NULL },
    { TK_COMMENT, NULL },
    { TK_EOL, NULL },
    { TK_COMMENT, NULL },
    { TK_EOL, NULL },
    { TK_COMMENT, NULL },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "get" },
    { TK_STRING,     "key with space \\n and line break\\\'" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "get" },
    { TK_STRING,     "key with\\r\\nline break\\n" },
    { TK_EOL, NULL },

    { TK_EOL, NULL },

    { TK_IDENTIFIER, "stats" },
    { TK_IDENTIFIER, "g" },
    { TK_STRING,     "" },
    { TK_STRING,     " " },
    { TK_STRING,     "" },
    { TK_STRING,     " " },
    { TK_STRING,     "X" },
    { TK_IDENTIFIER, "bin" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "stats" },
    { TK_STRING,     "" },
    { TK_IDENTIFIER, "b" },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "stats" },
    { TK_STRING,     "string \\\"quoted\\\" and \\'scaped\\'" },
    { TK_EOL, NULL },

    { TK_COMMENT, NULL },
    { TK_EOL, NULL },

    { TK_IDENTIFIER, "stats" },
    { TK_COMMENT, NULL },
    { TK_EOL, NULL },

    { TK_EOL, NULL },
    { TK_EOL, NULL },

    { TK_ARRAY, NULL, 3 },
    { TK_EOL, NULL },
    { TK_BIN_STRING, "set", 3 },
    { TK_BIN_STRING, "image", 5 },
    { TK_BIN_STRING, LARGE_TEST_STRING, strlen(LARGE_TEST_STRING) },
    { TK_EOL, NULL },

    { TK_ARRAY, NULL, 2 },
    { TK_EOL, NULL },
    { TK_BIN_STRING, "get", 3 },
    { TK_BIN_STRING, "F94AB5DB78D83", 13 },

    { TK_BIN_STRING,  image_bytes, 406 },

    { TK_IDENTIFIER, "last_token" },
    { TK_EOL, NULL },
    { TK_EOL, NULL },
  };

  int num_expected_tokens = (sizeof(expected_tokens)/sizeof(struct expected_token_entry));

  for (curr_token = 0; curr_token < num_expected_tokens; curr_token++) {
    expected = expected_tokens[curr_token];
    tk = next_token(tkz, &err);
    if (err != NULL) FAIL_ERR(err);
    dd("expected %s, given %s\n",
      type2chars(expected.type),
      type2chars(tk->type));
    if (expected.type != tk->type) FAIL("token type not equal");
    if (expected.chars != NULL) {
      given = string2chars(tk->string, 0);

      if (expected.type != TK_BIN_STRING) {
        dd("expected tk %i '%s' to '%s'\n",
          curr_token+1,
          expected.chars,
          given);
      }

      if (expected.type == TK_BIN_STRING || expected.type == TK_ARRAY) {
        dd("expected size %i, given %i\n", expected.size, tk->size);
        if (expected.size != tk->size) {
          FAIL("size not equals");
        }
      }

      if (expected.type == TK_BIN_STRING) {
        for (int i = 0; i < tk->size; i++) {
          char expected_char = expected.chars[i];
          char given_char    = given[i];
          dd("binary string byte #%i  expected=%c/%i given=%c/%i\n",
            i, expected_char, expected_char, given_char, given_char);
          if (expected_char != given_char) {
            FAIL("Binnary string not equals");
          }
        }
      } else {
        if (strcmp(expected.chars, given) != 0) {
          FAIL("token not equal");
        }
      }

      mfree(given);
    }

    destroy_token(&tk);
    ASSERT_NULL(tk);
  }

  tk = next_token(tkz, &err);
  if (err == NULL || err->code != ERR_EOF) {
    FAIL("EOF error expected");
  }
  destroy_error(&err);
  ASSERT_NULL(err);
  ASSERT_NULL(tk);
  destroy_tokenizer(&tkz);
  destroy_bus(&bus);
  ASSERT_NULL(tkz);
}
