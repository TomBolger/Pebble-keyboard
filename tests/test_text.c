/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

#include "check.h"
#include "kb_text.h"

static void prv_test_sentence_start(void) {
  CHECK(kb_text_sentence_start("", 0));
  CHECK(kb_text_sentence_start("Hi. ", 4));
  CHECK(kb_text_sentence_start("Really?  ", 9));
  CHECK(!kb_text_sentence_start("Hi", 2));
  CHECK(!kb_text_sentence_start("Hi, ", 4));
  CHECK(!kb_text_sentence_start("Hi.", 3));
  CHECK(kb_text_sentence_start("   ", 3));
}

static void prv_test_word_before_cursor(void) {
  size_t start;
  CHECK(kb_text_word_before_cursor("hello wor", 9, &start) && start == 6);
  CHECK(kb_text_word_before_cursor("don't", 5, &start) && start == 0);
  CHECK(kb_text_word_before_cursor("'quoted", 7, &start) && start == 1);
  CHECK(!kb_text_word_before_cursor("hello ", 6, &start));
  CHECK(!kb_text_word_before_cursor("hello", 3, &start)); // mid-word
  CHECK(!kb_text_word_before_cursor("2nd", 3, &start) || start != 0);
  CHECK(!kb_text_word_before_cursor("3d", 2, &start)); // next to a digit
  CHECK(!kb_text_word_before_cursor("caf\xc3\xa9", 5, &start));
}

static void prv_test_match_case(void) {
  char word[KB_WORD_MAX] = "the";
  kb_text_match_case("Teh", word);
  CHECK_STR(word, "The");
  char all[KB_WORD_MAX] = "the";
  kb_text_match_case("TEH", all);
  CHECK_STR(all, "THE");
  char lower[KB_WORD_MAX] = "the";
  kb_text_match_case("teh", lower);
  CHECK_STR(lower, "the");
  char one[KB_WORD_MAX] = "a";
  kb_text_match_case("I", one);
  CHECK_STR(one, "A");
}

static void prv_test_capitalise_i(void) {
  char a[8] = "i";
  char b[8] = "i'm";
  char c[8] = "it";
  kb_text_capitalise_i(a);
  kb_text_capitalise_i(b);
  kb_text_capitalise_i(c);
  CHECK_STR(a, "I");
  CHECK_STR(b, "I'm");
  CHECK_STR(c, "it");
}

static void prv_test_utf8(void) {
  const char *text = "a\xf0\x9f\x98\x80z"; // an emoji of 4 bytes
  CHECK(kb_text_next_char(text, 0) == 1);
  CHECK(kb_text_next_char(text, 1) == 5);
  CHECK(kb_text_next_char(text, 5) == 6);
  CHECK(kb_text_next_char(text, 6) == 6);
  CHECK(kb_text_prev_char(text, 6) == 5);
  CHECK(kb_text_prev_char(text, 5) == 1);
  CHECK(kb_text_prev_char(text, 1) == 0);
  CHECK(kb_text_prev_char(text, 0) == 0);
}

static void prv_test_replace(void) {
  char text[16] = "hello world";
  CHECK(kb_text_replace(text, sizeof(text), 6, 5, "there"));
  CHECK_STR(text, "hello there");
  CHECK(kb_text_replace(text, sizeof(text), 5, 0, "!"));
  CHECK_STR(text, "hello! there");
  CHECK(kb_text_replace(text, sizeof(text), 0, 6, ""));
  CHECK_STR(text, " there");
  // It must fit with its NUL, and a failure leaves the text alone
  char full[8] = "abcdefg";
  CHECK(!kb_text_replace(full, sizeof(full), 0, 0, "x"));
  CHECK_STR(full, "abcdefg");
  CHECK(kb_text_replace(full, sizeof(full), 0, 1, "x"));
  CHECK_STR(full, "xbcdefg");
  CHECK(!kb_text_replace(full, sizeof(full), 5, 9, ""));
}

static void prv_test_double_space(void) {
  char text[16] = "Hi  ";
  CHECK(kb_text_double_space(text, sizeof(text), 4) == false || text[2] == '.');
  char a[16] = "Hi ";
  CHECK(kb_text_double_space(a, sizeof(a), 3));
  CHECK_STR(a, "Hi. ");
  char b[16] = "Hi, ";
  CHECK(!kb_text_double_space(b, sizeof(b), 4));
  char c[16] = " ";
  CHECK(!kb_text_double_space(c, sizeof(c), 1));
  char d[16] = "(ok) ";
  CHECK(kb_text_double_space(d, sizeof(d), 5));
}

static void prv_test_trim(void) {
  char text[16] = "ok \n ";
  kb_text_trim_end(text);
  CHECK_STR(text, "ok");
  char empty[4] = "  ";
  kb_text_trim_end(empty);
  CHECK_STR(empty, "");
}

int main(void) {
  prv_test_sentence_start();
  prv_test_word_before_cursor();
  prv_test_match_case();
  prv_test_capitalise_i();
  prv_test_utf8();
  prv_test_replace();
  prv_test_double_space();
  prv_test_trim();
  if (s_failures) {
    printf("test_text: %d failures\n", s_failures);
    return 1;
  }
  printf("test_text: ok\n");
  return 0;
}
