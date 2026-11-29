/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

#include "check.h"
#include "kb_layout.h"

#include <stdlib.h>

static const KbKey *prv_find(const KbLayout *l, int row, KbKind kind) {
  for (int i = 0; i < l->rows[row].count; i++) {
    if (l->rows[row].keys[i].kind == kind) {
      return &l->rows[row].keys[i];
    }
  }
  return NULL;
}

static bool prv_inside_circle(const KbLayout *l, int x, int y) {
  int dx = x - l->width / 2;
  int dy = y - l->height / 2;
  return dx * dx + dy * dy <= (l->width / 2) * (l->width / 2);
}

static void prv_test_round(bool overlay) {
  KbLayout l;
  kb_layout_compute(&l, 260, 260, true, overlay);
  CHECK(l.row_count == 5);
  CHECK(l.rows[0].count == 10 && l.rows[1].count == 9 && l.rows[2].count == 8);
  CHECK(l.rows[3].count == 5 && l.rows[4].count == 1);

  // Every key is inside the circle, corner by corner
  for (int r = 0; r < l.row_count; r++) {
    for (int i = 0; i < l.rows[r].count; i++) {
      KbRect k = l.rows[r].keys[i].rect;
      if (l.rows[r].keys[i].kind == KbKindSpace) {
        continue; // the half moon curves inside the circle by construction
      }
      CHECK(prv_inside_circle(&l, k.x, k.y));
      CHECK(prv_inside_circle(&l, k.x + k.w, k.y));
      CHECK(prv_inside_circle(&l, k.x, k.y + k.h));
      CHECK(prv_inside_circle(&l, k.x + k.w, k.y + k.h));
    }
  }

  // Rows use the circle's width: the margins at the two ends of a row are the circle's
  for (int r = 0; r < 4; r++) {
    const KbRow *row = &l.rows[r];
    int cx;
    int cw;
    kb_layout_chord(260, 260, row->top, row->bottom, 2, &cx, &cw);
    int left = row->keys[0].x0;
    int right = row->keys[row->count - 1].x1;
    CHECK(left - cx <= 1 && cx + cw - right <= 1);
    CHECK(right > left);
  }

  // z to m are as wide as the letters of the top row, give or take a pixel; delete is wider
  int letter = l.rows[0].keys[0].rect.w;
  for (int i = 0; i < 7; i++) {
    CHECK(abs(l.rows[2].keys[i].rect.w - letter) <= 1);
  }
  const KbKey *del = prv_find(&l, 2, KbKindDelete);
  CHECK(del && del->rect.w > letter * 3 / 2);
  CHECK(del->x1 == l.rows[2].keys[7].x1);

  // The bottom row: comma and period are letters, and the others are bigger
  const KbKey *shift = prv_find(&l, 3, KbKindShift);
  const KbKey *symbols = prv_find(&l, 3, KbKindSymbols);
  const KbKey *send = prv_find(&l, 3, KbKindSend);
  CHECK(shift && symbols && send);
  CHECK(shift->rect.w > letter && symbols->rect.w > letter && send->rect.w > letter);
  CHECK(prv_find(&l, 3, KbKindSpace) == NULL);
  int punctuation = 0;
  for (int i = 0; i < l.rows[3].count; i++) {
    const KbKey *k = &l.rows[3].keys[i];
    if (k->kind == KbKindChar) {
      punctuation++;
      CHECK(abs(k->rect.w - letter) <= 1);
    }
  }
  CHECK(punctuation == 2);
  CHECK(l.rows[3].keys[2].fixed == ',' && l.rows[3].keys[3].fixed == '.');

  // The space bar is the lowest thing on the screen
  const KbKey *space = prv_find(&l, 4, KbKindSpace);
  CHECK(space && space->rect.y > l.rows[3].bottom - 1);
  CHECK(l.moon_top + l.moon_ry <= 260);

  // The keys are big enough to hit: 22 px wide and 24 tall at least on a 260 px screen, 22 in the
  // overlay
  for (int r = 0; r < 4; r++) {
    for (int i = 0; i < l.rows[r].count; i++) {
      CHECK(l.rows[r].keys[i].rect.w >= 22 && l.rows[r].keys[i].rect.h >= (overlay ? 22 : 24));
    }
  }
  // The text field and the strip are on the screen
  CHECK(l.strip.y >= 0 && l.title_y >= 0);
  KbRect field = kb_layout_field(&l, l.field_max_lines);
  CHECK(prv_inside_circle(&l, field.x, field.y));
  CHECK(prv_inside_circle(&l, field.x + field.w, field.y));
  CHECK(kb_layout_top(&l, 2) == field.y - KB_FIELD_GAP);
  if (overlay) {
    // The space bar is a cap deep enough for its label, and the top of the circle stays the app's:
    // Pebblegram 3.8 left 88 px over one line of text and 68 over two
    CHECK(l.moon_ry >= 24);
    CHECK(kb_layout_top(&l, 1) >= 84 && kb_layout_top(&l, 2) >= 64);
  }
}

static void prv_test_rect(void) {
  KbLayout l;
  kb_layout_compute(&l, 200, 228, false, false);
  CHECK(l.row_count == 4);
  CHECK(l.rows[0].count == 10 && l.rows[1].count == 9 && l.rows[2].count == 9);
  CHECK(l.rows[3].count == 5);
  CHECK(l.rows[2].keys[0].kind == KbKindShift && l.rows[2].keys[8].kind == KbKindDelete);
  CHECK(l.rows[3].keys[2].kind == KbKindSpace);
  CHECK(l.rows[3].bottom <= 228);
}

static void prv_test_rect_overlay(void) {
  KbLayout l;
  kb_layout_compute(&l, 200, 228, false, true);
  CHECK(l.row_count == 4);
  CHECK(l.rows[0].count == 10 && l.rows[2].keys[8].kind == KbKindDelete);
  // The rows of Pebblegram 3.8: 22 px, the keys 91 px from the bottom, the field 3 lines at most
  CHECK(l.rows[0].bottom - l.rows[0].top == 22 && l.rows[3].bottom == 225);
  CHECK(l.rows[0].top == 137 && l.strip.y == 115 && l.field_bottom == 113);
  CHECK(kb_layout_top(&l, 1) == 86 && kb_layout_top(&l, 3) == 46);
  CHECK(l.field_max_lines == 3);
}

static void prv_test_hit(void) {
  KbLayout l;
  kb_layout_compute(&l, 260, 260, true, false);
  // The middle of each key hits it, whatever the layer
  for (int r = 0; r < l.row_count; r++) {
    for (int i = 0; i < l.rows[r].count; i++) {
      KbRect k = l.rows[r].keys[i].rect;
      KbHit hit = kb_layout_hit(&l, k.x + k.w / 2, k.y + k.h / 2);
      CHECK(hit.target == KbTargetKey && hit.row == r && hit.index == i);
    }
  }
  // No gaps: between two keys of a row, the touch goes to one of them
  for (int x = 0; x < 260; x++) {
    CHECK(kb_layout_hit(&l, x, l.rows[1].top + 5).target == KbTargetKey);
  }
  // Off the ends of a row it is the end key
  KbHit left = kb_layout_hit(&l, 0, l.rows[0].top + 5);
  CHECK(left.row == 0 && left.index == 0);
  KbHit right = kb_layout_hit(&l, 259, l.rows[2].top + 5);
  CHECK(right.row == 2 && right.index == 7);
  // The half moon, anywhere across the bottom
  CHECK(kb_layout_hit(&l, 130, 250).row == 4);
  CHECK(kb_layout_hit(&l, 130, 255).target == KbTargetKey);
  CHECK(kb_layout_hit(&l, 130, l.strip.y + 5).target == KbTargetSuggestion);
  CHECK(kb_layout_hit(&l, 20, l.strip.y + 5).index == 0);
  CHECK(kb_layout_hit(&l, 240, l.strip.y + 5).index == 2);
  CHECK(kb_layout_hit(&l, 130, l.field_bottom - 5).target == KbTargetField);
  CHECK(kb_layout_hit(&l, 130, 5).target == KbTargetNone);
}

static void prv_test_word_point(void) {
  KbLayout l;
  int wx;
  int wy;
  for (int round = 0; round < 2; round++) {
    kb_layout_compute(&l, round ? 260 : 200, round ? 260 : 228, round, false);
    // The middle of q is in the first half key's neighbourhood, of p in the last
    KbRect q = l.rows[0].keys[0].rect;
    kb_layout_word_point(&l, q.x + q.w / 2, q.y + q.h / 2, &wx, &wy);
    CHECK(wx >= 4 && wx <= 12 && wy >= 4 && wy <= 12);
    KbRect p = l.rows[0].keys[9].rect;
    kb_layout_word_point(&l, p.x + p.w / 2, p.y + p.h / 2, &wx, &wy);
    CHECK(wx >= 148 && wx <= 156);
    // a sits a half key in from q, z three half keys in, whichever the layout does with them
    KbRect a = l.rows[1].keys[0].rect;
    kb_layout_word_point(&l, a.x + a.w / 2, a.y + a.h / 2, &wx, &wy);
    CHECK(wx >= 12 && wx <= 20 && wy >= 20 && wy <= 28);
    KbRect z = l.rows[2].keys[round ? 0 : 1].rect;
    kb_layout_word_point(&l, z.x + z.w / 2, z.y + z.h / 2, &wx, &wy);
    CHECK(wx >= 28 && wx <= 36 && wy >= 36 && wy <= 44);
    // Anywhere on the screen is in range
    kb_layout_word_point(&l, -50, -50, &wx, &wy);
    CHECK(wx == 0 && wy == 0);
    kb_layout_word_point(&l, 999, 999, &wx, &wy);
    CHECK(wx <= 159 && wy == 47);
  }
}

int main(void) {
  prv_test_round(false);
  prv_test_round(true);
  prv_test_rect();
  prv_test_rect_overlay();
  prv_test_hit();
  prv_test_word_point();
  if (s_failures) {
    printf("test_layout: %d failures\n", s_failures);
    return 1;
  }
  printf("test_layout: ok\n");
  return 0;
}
