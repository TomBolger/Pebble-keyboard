/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

// Prints the key centres of a layout as "row index kind char x y", for driving an emulator.
// cc -I../src/c -o layout_dump layout_dump.c ../src/c/kb_layout.c && ./layout_dump 260 260 round
// An optional fourth argument, overlay, is the layout of the keyboard layer.

#include "kb_layout.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
  if (argc < 4) {
    return 1;
  }
  KbLayout l;
  kb_layout_compute(&l, atoi(argv[1]), atoi(argv[2]), strcmp(argv[3], "round") == 0,
                    argc > 4 && strcmp(argv[4], "overlay") == 0);
  for (int r = 0; r < l.row_count; r++) {
    for (int i = 0; i < l.rows[r].count; i++) {
      const KbKey *k = &l.rows[r].keys[i];
      printf("%d %d %d %d %c %d %d %d %d\n", r, i, k->kind, k->index, k->fixed ? k->fixed : '-',
             k->rect.x + k->rect.w / 2, k->rect.y + k->rect.h / 2, k->rect.w, k->rect.h);
    }
  }
  printf("strip %d %d %d %d\n", l.strip.x, l.strip.y, l.strip.w, l.strip.h);
  printf("field %d %d bottom %d lines %d title_y %d\n", l.field_x, l.field_w, l.field_bottom,
         l.field_max_lines, l.title_y);
  printf("moon cx %d top %d rx %d ry %d\n", l.moon_cx, l.moon_top, l.moon_rx, l.moon_ry);
  return 0;
}
