/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdio.h>
#include <string.h>

static int s_failures;

#define CHECK(cond)                                                   \
  do {                                                                \
    if (!(cond)) {                                                    \
      printf("%s:%d: check failed: %s\n", __FILE__, __LINE__, #cond); \
      s_failures++;                                                   \
    }                                                                 \
  } while (0)

#define CHECK_STR(actual, expected)                                                      \
  do {                                                                                   \
    if (strcmp((actual), (expected)) != 0) {                                             \
      printf("%s:%d: \"%s\" is not \"%s\"\n", __FILE__, __LINE__, (actual), (expected)); \
      s_failures++;                                                                      \
    }                                                                                    \
  } while (0)
