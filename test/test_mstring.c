
#include <stdio.h>
#include <string.h>

#include "bool.h"
#include "mstring.h"
#include "mem.h"
#include "test_utils.h"

void test_basic_create(void);
void test_int_detection(void);
void test_int_conversion(void);
void test_crop_strings(void);
void test_crop_long_strings(void);
void test_single_char(void);
void test_empty_string(void);
void test_long_string(void);
void test_compare_string(void);
void test_destroyer(void);

int main(int argc, char **argv)
{
  RUNT(test_basic_create);
  RUNT(test_int_detection);
  RUNT(test_int_conversion);
  RUNT(test_crop_strings);
  RUNT(test_crop_long_strings);
  RUNT(test_single_char);
  RUNT(test_empty_string);
  RUNT(test_long_string);
  RUNT(test_compare_string);
  RUNT(test_destroyer);
  ENDTEST();
}

void test_basic_create(void)
{
  string *s = new_string();
  append_char(s, 's');
  append_char(s, 't');
  append_char(s, 'r');
  append_char(s, 'i');
  append_char(s, 'n');
  append_char(s, 'g');

  char *result = string2chars(s, 0);

  ASSERT_STR_EQUALS(result, "string");

  mfree(result);
  destroy_string(&s);
  ASSERT_NULL(s);
}

static char *bool2str(bool val)
{
  if (val) return "TRUE";
  else return "FALSE";
}

static void assert_int(char *chs, bool expected)
{
  string *s = create_string(chs);
  if (string_contains_uint32(s) != expected) {
    FAIL("assert_int '%s' expected %i", chs, bool2str(expected));
  }
  destroy_string(&s);
}

static void assert_int_conversion(char *chs, uint32_t expected)
{
  string *s = create_string(chs);
  if (string2uint32(s) != expected) {
    FAIL("int conversion fail '%s' to %lu", chs, expected);
  }
  destroy_string(&s);
}

void test_int_detection(void)
{
  assert_int("0", TRUE);
  assert_int("1", TRUE);
  assert_int("3", TRUE);
  assert_int("22093929", TRUE);
  assert_int("022093929", TRUE);
  assert_int("4294967295", TRUE);
  assert_int("04294967295", TRUE);
  assert_int("004294967295", TRUE);
  assert_int("0000004294967295", TRUE);
  assert_int("1000000001", TRUE);

  // Invalid ints
  assert_int("4294967296", FALSE);
  assert_int("10000000001", FALSE);
  assert_int("42949672950", FALSE);
  assert_int("3 ", FALSE);
  assert_int("429 7296", FALSE);
  assert_int("-1", FALSE);
  assert_int(" ", FALSE);
  assert_int("232F", FALSE);
}

void test_int_conversion(void)
{
  assert_int_conversion("0", 0);
  assert_int_conversion("1", 1);
  assert_int_conversion("2", 2);
  assert_int_conversion("03", 3);
  assert_int_conversion("1023903290", 1023903290);
  assert_int_conversion("00000001023903290", 1023903290);
  assert_int_conversion("00987654321", 987654321);
  assert_int_conversion("4294967294", UINT32_MAX - 1);
  assert_int_conversion("4294967295", UINT32_MAX);
}

void test_crop_strings(void)
{
  string *s = new_string();
  append_char(s, 's');
  append_char(s, 't');
  append_char(s, 'r');
  append_char(s, 'i');
  append_char(s, 'n');
  append_char(s, 'g');

  char *result = string2chars(s, 7);
  ASSERT_STR_EQUALS(result, "string");
  mfree(result);

  result = string2chars(s, 6);
  ASSERT_STR_EQUALS(result, "string");
  mfree(result);

  result = string2chars(s, 5);
  ASSERT_STR_EQUALS(result, "st...");
  mfree(result);

  result = string2chars(s, 3);
  ASSERT_STR_EQUALS(result, "str");
  mfree(result);

  result = string2chars(s, 2);
  ASSERT_STR_EQUALS(result, "st");
  mfree(result);

  result = string2chars(s, 1);
  ASSERT_STR_EQUALS(result, "s");
  mfree(result);

  result = string2chars(s, 0);
  ASSERT_STR_EQUALS(result, "string");
  mfree(result);

  destroy_string(&s);
  ASSERT_NULL(s);
}

void test_crop_long_strings(void)
{
  char *crop, *expected = "stringCiNpbmNsdWRlIDxzdGRpby5oPgojaW5jbHVkZSA8c3RkYXJnLmg+CiNpbmNsdWRlIDxzdGRsaWIuaD4KI2luY2x1ZGUgPHN5cy90eXBlcy5oPgojaW5jbHVkZSA8c3lzL3NvY2tldC5oPgojaW5jbHVkZSA8c3lzL3N0YXQuaD4KI2luY2x1ZGUgPHN0ZGJvb2wuaD4KI2luY2x1ZGUgPG5ldGRiLmg+CiNpbmNsdWRlIDxzdHJpbmcuaD4KI2luY2x1ZGUgPGN0eXBlLmg+CiNpbmNsdWRlIDxzaWduYWwuaD4KI2luY2x1ZGUgPGZjbnRsLmg+CgojaW5jbHVkZSA8ZXJybm8uaD4KCiNpbmNsdWRlICJhZXN0cmluZy5oIgoKI2luY2x1ZGUgInRlc3RfdXRpbHMuaCIKCnZvaWQgdGVzdF9iYXNpY19jcmVhdGUodm9pZCk7CgppbnQgbWFpbihpbnQgYXJnYywgY2hhciAqKmFyZ3YpCnsKICB0ZXN0X2Jhc2ljX2NyZWF0ZSgpOwogIHRlc3RfbG9uZ19zdHJpbmcoKTsKCiAgcHJpbnRmKCJcbiVzOiB0ZXN0IG9rIVxuIiwgX19GSUxFX18pOwogIHJldHVybiAwOwp9Cgp2b2lkIHRlc3RfYmFzaWNfY3JlYXRlKHZvaWQpCnsKICBzdHJpbmcgKnMgPSBuZXdfc3RyaW5nKCk7CiAgYXBwZW5kX3N0cmluZyhzLCAncycpOwogIGFwcGVuZF9zdHJpbmcocywgJ3QnKTsKICBhcHBlbmRfc3RyaW5nKHMsICdyJyk7CiAgYXBwZW5kX3N0cmluZyhzLCAnaScpOwogIGFwcGVuZF9zdHJpbmcocywgJ24nKTsKICBhcHBlbmRfc3RyaW5nKHMsICdnJyk7CgogIGNoYXIgKnJlc3VsdCA9IHN0cmluZzJjaGFyKHMpOwoKICBBU1NFUlRfU1RSX0VRVUFMUyhyZXN1bHQsICJzdHJpbmciKTsKfQoKdm9pZCB0ZXN0X2xvbmdfc3RyaW5nKHZvaWQpCnsKICBjaGFyICpleHBlY3RlZCA9CiAgc3RyaW5nICpzID0gbmV3X3N0cmluZygpOwogIGFwcGVuZF9zdHJpbmcocywgJ3MnKTsKICBhcHBlbmRfc3RyaW5nKHMsICd0Jyk7CiAgYXBwZW5kX3N0cmluZyhzLCAncicpOwogIGFwcGVuZF9zdHJpbmcocywgJ2knKTsKICBhcHBlbmRfc3RyaW5nKHMsICduJyk7CiAgYXBwZW5kX3N0cmluZyhzLCAnZycpOwoKICBjaGFyICpyZXN1bHQgPSBzdHJpbmcyY2hhcihzKTsKCiAgQVNTRVJUX1NUUl9FUVVBTFMocmVzdWx0LCAic3RyaW5nIik7Cn0K";
  string *s = new_string();
  append_chars(s, expected);

  crop = string2chars(s, strlen(expected) + 32);
  ASSERT_STR_EQUALS(crop, expected);
  mfree(crop);

  crop = string2chars(s, 0);
  ASSERT_STR_EQUALS(crop, expected);
  mfree(crop);

  crop = string2chars(s, s->length);
  ASSERT_STR_EQUALS(crop, expected);
  mfree(crop);

  crop = string2chars(s, 257);
  ASSERT_STR_EQUALS(crop, "stringCiNpbmNsdWRlIDxzdGRpby5oPgojaW5jbHVkZSA8c3RkYXJnLmg+CiNpbmNsdWRlIDxzdGRsaWIuaD4KI2luY2x1ZGUgPHN5cy90eXBlcy5oPgojaW5jbHVkZSA8c3lzL3NvY2tldC5oPgojaW5jbHVkZSA8c3lzL3N0YXQuaD4KI2luY2x1ZGUgPHN0ZGJvb2wuaD4KI2luY2x1ZGUgPG5ldGRiLmg+CiNpbmNsdWRlIDxzdHJpbmcu...");
  mfree(crop);

  crop = string2chars(s, 128);
  ASSERT_STR_EQUALS(crop, "stringCiNpbmNsdWRlIDxzdGRpby5oPgojaW5jbHVkZSA8c3RkYXJnLmg+CiNpbmNsdWRlIDxzdGRsaWIuaD4KI2luY2x1ZGUgPHN5cy90eXBlcy5oPgojaW5jbHV...");
  mfree(crop);

  crop = string2chars(s, 65);
  ASSERT_STR_EQUALS(crop, "stringCiNpbmNsdWRlIDxzdGRpby5oPgojaW5jbHVkZSA8c3RkYXJnLmg+CiNp...");
  mfree(crop);

  crop = string2chars(s, 32);
  ASSERT_STR_EQUALS(crop, "stringCiNpbmNsdWRlIDxzdGRpby5...");
  mfree(crop);

  crop = string2chars(s, 32);
  ASSERT_STR_EQUALS(crop, "stringCiNpbmNsdWRlIDxzdGRpby5...");
  mfree(crop);

  destroy_string(&s);
  ASSERT_NULL(s);
}

void test_single_char(void)
{
  string *s = new_string();
  append_char(s, '1');

  char *result = string2chars(s, 0);

  ASSERT_STR_EQUALS(result, "1");

  mfree(result);
  destroy_string(&s);
  ASSERT_NULL(s);
}

void test_empty_string(void)
{
  string *s = new_string();
  char *result = string2chars(s, 0);
  ASSERT_STR_EQUALS(result, "");
  ASSERT_TRUE(s->length == 0);

  mfree(result);
  destroy_string(&s);
  ASSERT_NULL(s);
}

#define LONG_STRING "CiNpbmNsdWRlIDxzdGRpby5oPgojaW5jbHVkZSA8c3RkYXJnLmg+CiNpbmNsdWRlIDxzdGRsaWIuaD4KI2luY2x1ZGUgPHN5cy90eXBlcy5oPgojaW5jbHVkZSA8c3lzL3NvY2tldC5oPgojaW5jbHVkZSA8c3lzL3N0YXQuaD4KI2luY2x1ZGUgPHN0ZGJvb2wuaD4KI2luY2x1ZGUgPG5ldGRiLmg+CiNpbmNsdWRlIDxzdHJpbmcuaD4KI2luY2x1ZGUgPGN0eXBlLmg+CiNpbmNsdWRlIDxzaWduYWwuaD4KI2luY2x1ZGUgPGZjbnRsLmg+CgojaW5jbHVkZSA8ZXJybm8uaD4KCiNpbmNsdWRlICJhZXN0cmluZy5oIgoKI2luY2x1ZGUgInRlc3RfdXRpbHMuaCIKCnZvaWQgdGVzdF9iYXNpY19jcmVhdGUodm9pZCk7CgppbnQgbWFpbihpbnQgYXJnYywgY2hhciAqKmFyZ3YpCnsKICB0ZXN0X2Jhc2ljX2NyZWF0ZSgpOwogIHRlc3RfbG9uZ19zdHJpbmcoKTsKCiAgcHJpbnRmKCJcbiVzOiB0ZXN0IG9rIVxuIiwgX19GSUxFX18pOwogIHJldHVybiAwOwp9Cgp2b2lkIHRlc3RfYmFzaWNfY3JlYXRlKHZvaWQpCnsKICBzdHJpbmcgKnMgPSBuZXdfc3RyaW5nKCk7CiAgYXBwZW5kX3N0cmluZyhzLCAncycpOwogIGFwcGVuZF9zdHJpbmcocywgJ3QnKTsKICBhcHBlbmRfc3RyaW5nKHMsICdyJyk7CiAgYXBwZW5kX3N0cmluZyhzLCAnaScpOwogIGFwcGVuZF9zdHJpbmcocywgJ24nKTsKICBhcHBlbmRfc3RyaW5nKHMsICdnJyk7CgogIGNoYXIgKnJlc3VsdCA9IHN0cmluZzJjaGFyKHMpOwoKICBBU1NFUlRfU1RSX0VRVUFMUyhyZXN1bHQsICJzdHJpbmciKTsKfQoKdm9pZCB0ZXN0X2xvbmdfc3RyaW5nKHZvaWQpCnsKICBjaGFyICpleHBlY3RlZCA9CiAgc3RyaW5nICpzID0gbmV3X3N0cmluZygpOwogIGFwcGVuZF9zdHJpbmcocywgJ3MnKTsKICBhcHBlbmRfc3RyaW5nKHMsICd0Jyk7CiAgYXBwZW5kX3N0cmluZyhzLCAncicpOwogIGFwcGVuZF9zdHJpbmcocywgJ2knKTsKICBhcHBlbmRfc3RyaW5nKHMsICduJyk7CiAgYXBwZW5kX3N0cmluZyhzLCAnZycpOwoKICBjaGFyICpyZXN1bHQgPSBzdHJpbmcyY2hhcihzKTsKCiAgQVNTRVJUX1NUUl9FUVVBTFMocmVzdWx0LCAic3RyaW5nIik7Cn0K"

void test_long_string(void)
{
  char expected[] = LONG_STRING;
  string *s = new_string();

  for (int i = 0; i < strlen(expected); append_char(s, expected[i]), i++);

  char *result = string2chars(s, 0);

  ASSERT_STR_EQUALS(result, expected);
  ASSERT_TRUE(stringeqchs(s, result));

  mfree(result);
  destroy_string(&s);
  ASSERT_NULL(s);
}

void test_compare_string(void)
{
  char expected[] = LONG_STRING;
  string *s = new_string();

  for (int i = 0; i < strlen(expected); append_char(s, expected[i]), i++);

  ASSERT_TRUE(stringeqchs(s, expected));

  append_char(s, 'D');
  ASSERT_FALSE(stringeqchs(s, expected));

  destroy_string(&s);
  ASSERT_NULL(s);
}

void test_destroyer(void)
{
  string *s = new_string();
  char src[] = LONG_STRING;

  for (int i = 0; i < strlen(src); append_char(s, src[i]), i++);

  ASSERT_TRUE(s->length == strlen(src));

  destroy_string(&s);
  ASSERT_NULL(s);
}
