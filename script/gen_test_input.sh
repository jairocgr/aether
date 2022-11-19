#!/usr/bin/env bash
#
# We run `bash bin/gen_test_input.sh` to generate the input text files
# used in the test directory
#

LARGE_STRING="ejk6PiJIQCZBNHpvdHpMejk6;}qN+OW2rPiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMQmFzZTY0IGlzIGEgd2F5IHRvIGNvbnZlcnQgdGV4dCBhbmQgYmluYXJ5IGNvZGUgdG8gQVNDSUkgY2hhcmFjdGVycy4gVGhpcyBlbmNvZGluZyBpcyB1c2VkLCBhbW9uZyBvdGhlciB0aGluZ3MsIGZvciBlLW1haWwgYXR0YWNobWVudHMuIFRoZSB0b29sIG9uIHRoaXMgcGFnZSB1c2VzIEphdmFzY3JpcHQgdG8gY29udmVydCBzdHJpbmdzIHRvIGFuZCBmcm9tIEJhc2U2NC4KQmFzZTY0IGlzIGEgd2F5IHRvIGNvbnZlcnQgdGV4dCBhbmQgYmluYXJ5IGNvZGUgdG8gQVNDSUkgY2hhcmFjdGVycy4gVGhpcyBlbmNvZGluZyBpcyB1c2VkLCBhbW9uZyBvdGhlciB0aGluZ3MsIGZvciBlLW1haWwgYXR0YWNobWVudHMuIFRoZSB0b29sIG9uIHRoaXMgcGFnZSB1c2VzIEphdmFzY3JpcHQgdG8gY29udmVydCBzdHJpbmdzIHRvIGFuZCBmcm9tIEJhc2U2NC4Kejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMejk6PiJIQCZBNHpvdHpMQmFzZTY0IGlzIGEgd2F5IHRvIGNvbnZlcnQgdGV4dCBhbmQgYmluYXJ5IGNvZGUgdG8gQVNDSUkgY2hhcmFjdGVycy4gVGhpcyBlbmNvZGluZyBpcyB1c2VkLCBhbW9uZyBvdGhlciB0aGluZ3MsIGZvciBlLW1haWwgYXR0YWNobWVudHMuIFRoZSB0b29sIG9uIHRoaXMgcGFnZSB1c2VzIEphdmFzY3JpcHQgdG8gY29udmVydCBzdHJpbmdzIHRvIGFuZCBmcm9tIEJhc2U2NC4KQmFzZTY0IGlzIGEgd2F5IHRvIGNvbnZlcnQgdGV4dCBhbmQgYmluYXJ5IGNvZGUgdG8gQVNDSUkgY2hhcmFjdGVycy4gVGhpcyBlbmNvZGluZyBpcyB1c2VkLCBhbW9uZyBvdGhlciB0aGluZ3MsIGZvciBlLW1haWwgYXR0YWNobWVudHMuIFRoZSB0b29sIG9uIHRoaXMgcGFnZSB1c2VzIEphdmFzY3JpcHQgdG8gY29udmVydCBzdHJpbmdzIHRvIGFuZCBmcm9tIEJhc2U2NC4KCkJhc2U2NCBpcyBhIHdheSB0byBjb252ZXJ0IHRleHQgYW5kIGJpbmFyeSBjb2RlIHRvIEFTQ0lJIGNoYXJhY3RlcnMuIFRoaXMgZW5jb2RpbmcgaXMgdXNlZCwgYW1vbmcgb3RoZXIgdGhpbmdzLCBmb3IgZS1tYWlsIGF0dGFjaG1lbnRzLiBUaGUgdG9vbCBvbiB0aGlzIHBhZ2UgdXNlcyBKYXZhc2NyaXB0IHRvIGNvbnZlcnQgc3RyaW5ncyB0byBhbmQgZnJvbSBCYXNlNjQuCgpCYXNlNjQgaXMgYSB3YXkgdG8gY29udmVydCB0ZXh0IGFuZCBiaW5hcnkgY29kZSB0byBBU0NJSSBjaGFyYWN0ZXJzLiBUaGlzIGVuY29kaW5nIGlzIHVzZWQsIGFtb25nIG90aGVyIHRoaW5ncywgZm9yIGUtbWFpbCBhdHRhY2htZW50cy4gVGhlIHRvb2wgb24gdGhpcyBwYWdlIHVzZXMgSmF2YXNjcmlwdCB0byBjb252ZXJ0IHN0cmluZ3MgdG8gYW5kIGZyb20gQmFzZTY0LgoKCkJhc2U2NCBpcyBhIHdheSB0byBjb252ZXJ0IHRleHQgYW5kIGJpbmFyeSBjb2RlIHRvIEFTQ0lJIGNoYXJhY3RlcnMuIFRoaXMgZW5jb2RpbmcgaXMgdXNlZCwgYW1vbmcgb3RoZXIgdGhpbmdzLCBmb3IgZS1tYWlsIGF0dGFjaG1lbnRzLiBUaGUgdG9vbCBvbiB0aGlzIHBhZ2UgdXNlcyBKYXZhc2NyaXB0IHRvIGNvbnZlcnQgc3RyaW5ncyB0byBhbmQgZnJvbSBCYXNlNjQuCgpCYXNlNjQgaXMgYSB3YXkgdG8gY29udmVydCB0ZXh0IGFuZCBiaW5hcnkgY29kZSB0byBBU0NJSSBjaGFyYWN0ZXJzLiBUaGlzIGVuY29kaW5nIGlzIHVzZWQsIGFtb25nIG90aGVyIHRoaW5ncywgZm9yIGUtbWFpbCBhdHRhY2htZW50cy4gVGhlIHRvb2wgb24gdGhpcyBwYWdlIHVzZXMgSmF2YXNjcmlwdCB0byBjb252ZXJ0IHN0cmluZ3MgdG8gYW5kIGZyb20gQmFzZTY0LgoK"

SHORT_STRING="-c\0M@gFie6i>\rAZ1K.h=a\`s<\"rdYqt9] \0@zçéàqü\b\f\a\0"

function gen_tokenizer_test_input {

  rm -rf test/tokenizer/empty_input.txt
  touch test/tokenizer/empty_input.txt

  echo -ne "single_token\r\n" > test/tokenizer/single_token.txt

  echo -ne "æther \" = абвгдеёжзиклмнопрстуфхцч''\"\n" > test/tokenizer/input.txt
  echo -ne "'p' k \"val\"\r\ndk\r\n" >> test/tokenizer/input.txt
  echo -ne " get\tkey_name\r\n" >> test/tokenizer/input.txt
  echo -ne "set key value   \n"  >> test/tokenizer/input.txt
  echo -ne "\t\tset\tkey     "   >> test/tokenizer/input.txt
  echo -ne "value expr 360  \r\n" >> test/tokenizer/input.txt
  echo -ne "set  \"*NxVyH;}qN+OW2r\" " >> test/tokenizer/input.txt
  echo -ne "${LARGE_STRING}  \n" >> test/tokenizer/input.txt
  echo -ne "\n" >> test/tokenizer/input.txt
  echo -ne " \n" >> test/tokenizer/input.txt
  echo -ne " \t\n" >> test/tokenizer/input.txt
  echo -ne " \r\n" >> test/tokenizer/input.txt
  echo -ne "\t\r\n" >> test/tokenizer/input.txt
  echo -ne "coração latin1 \t份非常简单的说明书    \t\t \r\n" >> test/tokenizer/input.txt
  echo -ne "set text \t\"  aXB0IHRvIGNvbnZlcnQgc3RyaW5ncyB0byBhbmQgZnJv \\\"quoted part\\\" \"\r\n" >> test/tokenizer/input.txt
  echo -ne "set text \t' 5ncyB0byBhbmQgZnJv \\'quoted part\\''\r\n" >> test/tokenizer/input.txt
  echo -ne "get \t'key with space  \b\f'\n" >> test/tokenizer/input.txt
  echo -ne "\t\r\n" >> test/tokenizer/input.txt
  echo -ne "# comment\t line \r\n" >> test/tokenizer/input.txt
  echo -ne "#comment line\n" >> test/tokenizer/input.txt
  echo -ne "#commentline  \n" >> test/tokenizer/input.txt
  echo -ne "#\r\n" >> test/tokenizer/input.txt
  echo -ne "get \t'key with space \\\n and line break\''\n" >> test/tokenizer/input.txt
  echo -ne "get \t\"key with\\\r\\\nline break\\\n\"\n" >> test/tokenizer/input.txt
  echo -ne "\t\n" >> test/tokenizer/input.txt
  echo -ne "stats g '' ' ' \"\" \" \" \"X\" bin \n" >> test/tokenizer/input.txt
  echo -ne "stats '' b\n" >> test/tokenizer/input.txt
  echo -ne "stats 'string \"quoted\" and \'scaped\''\n" >> test/tokenizer/input.txt
  echo -ne " # test comment line\n"  >> test/tokenizer/input.txt
  echo -ne "stats # test comment line\r\n"  >> test/tokenizer/input.txt

  echo -ne "\n" >> test/tokenizer/input.txt
  echo -ne "\t \r\n" >> test/tokenizer/input.txt
  echo -ne "*3\r\n" >> test/tokenizer/input.txt
  echo -ne "\$3\r\n" >> test/tokenizer/input.txt
  echo -ne "set\r\n" >> test/tokenizer/input.txt
  echo -ne "\$5\r\n" >> test/tokenizer/input.txt
  echo -ne "image\r\n" >> test/tokenizer/input.txt
  echo -ne "$" >> test/tokenizer/input.txt
  echo -ne "$LARGE_STRING" | wc -m | tr -d '\n' | tee -a test/tokenizer/input.txt &> /dev/null
  echo -ne "\r\n" >> test/tokenizer/input.txt
  echo -ne "$LARGE_STRING" | tee -a test/tokenizer/input.txt &> /dev/null
  echo -ne "\r\n" >> test/tokenizer/input.txt
  echo -ne "\n" >> test/tokenizer/input.txt
  echo -ne "  *2\n\$3\nget\n\$13\nF94AB5DB78D83\n" >> test/tokenizer/input.txt


  echo -ne "$" >> test/tokenizer/input.txt
  wc -c < test/tokenizer/image.jpg | tr -d '\n' | tee -a test/tokenizer/input.txt &> /dev/null
  echo -ne "\n" >> test/tokenizer/input.txt
  cat test/tokenizer/image.jpg | tee -a test/tokenizer/input.txt &> /dev/null
  echo -ne "\n" >> test/tokenizer/input.txt

  echo -ne "  last_token  \n" >> test/tokenizer/input.txt
  echo -ne "\n" >> test/tokenizer/input.txt
}

function gen_bus_test_input {

  rm -rf test/bus/empty_input.txt
  touch test/bus/empty_input.txt

  echo -ne "${LARGE_STRING}" > test/bus/large_string.txt
  echo -ne "${SHORT_STRING}" > test/bus/short_string.txt
}

function main {
  gen_bus_test_input
  gen_tokenizer_test_input
}

main
