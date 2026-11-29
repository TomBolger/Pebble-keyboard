/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

#include "check.h"
#include "kb_layout.h"
#include "kb_words.h"

#include <stdio.h>
#include <stdlib.h>

#ifndef KB_WORDS_BIN
#define KB_WORDS_BIN "../src/resources/data/kb_words.bin"
#endif

static FILE *s_file;

size_t kb_data_read(uint32_t offset, void *buffer, size_t size) {
  if (!s_file || fseek(s_file, (long)offset, SEEK_SET) != 0) {
    return 0;
  }
  return fread(buffer, 1, size, s_file);
}

static bool prv_has(char found[][KB_WORD_MAX], int count, const char *word) {
  for (int i = 0; i < count; i++) {
    if (strcmp(found[i], word) == 0) {
      return true;
    }
  }
  return false;
}

static void prv_test_complete(void) {
  char found[12][KB_WORD_MAX];
  int count = kb_words_complete("wor", found, 12);
  CHECK(count > 0);
  CHECK(prv_has(found, count, "work") || prv_has(found, count, "world"));
  // Best first: the most used word beats a rarer one
  count = kb_words_complete("th", found, 3);
  CHECK(count == 3 && strcmp(found[0], "the") == 0);
  // Never the prefix itself, and never a word that is not to be suggested
  count = kb_words_complete("the", found, 12);
  CHECK(!prv_has(found, count, "the"));
  count = kb_words_complete("fuck", found, 12);
  CHECK(!prv_has(found, count, "fuck") && !prv_has(found, count, "fucking"));
  // An empty prefix offers the words a message starts with
  count = kb_words_complete("", found, 3);
  CHECK(count == 3 && strcmp(found[0], "i") == 0);
  CHECK(kb_words_complete("zzzzqx", found, 3) == 0);
  CHECK(kb_words_complete("Hello", found, 3) == 0); // lowercase only
}

static void prv_test_correct(void) {
  char fixed[KB_WORD_MAX];
  CHECK(kb_words_correct("teh", fixed, sizeof(fixed)));
  CHECK_STR(fixed, "the");
  CHECK(kb_words_correct("dont", fixed, sizeof(fixed)));
  CHECK_STR(fixed, "don't");
  CHECK(!kb_words_correct("hello", fixed, sizeof(fixed)));
  CHECK(!kb_words_correct("xqzv", fixed, sizeof(fixed)));
}

static void prv_test_swipe(void) {
  char found[12][KB_WORD_MAX];
  // The keys a finger crosses going from h to o: h-e-l-l-o without the repeated l
  int count = kb_words_swipe("helo", NULL, NULL, 0, found, 3);
  CHECK(count > 0 && prv_has(found, count, "hello"));
  count = kb_words_swipe("yestrday", NULL, NULL, 0, found, 3);
  CHECK(count > 0 && strcmp(found[0], "yesterday") == 0);
  CHECK(kb_words_swipe("h", NULL, NULL, 0, found, 3) == 0);
  CHECK(kb_words_swipe("hE", NULL, NULL, 0, found, 3) == 0);

  // With the path of a finger through the keys' centres, as the layout puts them
  KbLayout l;
  kb_layout_compute(&l, 260, 260, true, false);
  const char *rows[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  const char *path = "helo";
  uint8_t xs[8];
  uint8_t ys[8];
  int n = 0;
  for (const char *c = path; *c; c++) {
    for (int r = 0; r < 3; r++) {
      for (int i = 0; rows[r][i]; i++) {
        if (rows[r][i] == *c) {
          KbRect k = l.rows[r].keys[i].rect;
          int wx;
          int wy;
          kb_layout_word_point(&l, k.x + k.w / 2, k.y + k.h / 2, &wx, &wy);
          xs[n] = (uint8_t)wx;
          ys[n] = (uint8_t)wy;
          n++;
        }
      }
    }
  }
  count = kb_words_swipe("helo", xs, ys, n, found, 3);
  CHECK(count > 0 && prv_has(found, count, "hello"));
}

int main(void) {
  s_file = fopen(KB_WORDS_BIN, "rb");
  if (!s_file) {
    printf("test_words: cannot open %s\n", KB_WORDS_BIN);
    return 1;
  }
  kb_words_init();
  prv_test_complete();
  prv_test_correct();
  prv_test_swipe();
  kb_words_deinit();
  fclose(s_file);
  if (s_failures) {
    printf("test_words: %d failures\n", s_failures);
    return 1;
  }
  printf("test_words: ok\n");
  return 0;
}
