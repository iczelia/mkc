/*  Copyright (C) 2026 Kamila Szewczyk

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, version 3.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

#ifndef MKC_SEED_H
#define MKC_SEED_H

#include "common.h"

#define SEED_BLOCK 512u

SI u32 seed_rank(u32 x) {
  x ^= x >> 16;  x *= UINT32_C(0x7FEB352D);
  x ^= x >> 15;  x *= UINT32_C(0x846CA68B);
  return x ^ (x >> 16);
}

SI u32 seed_s(u32 m) { return m & 1 ? 3 : 4; }

SI int seed_split(u32 m) { return m >= seed_s(m) + 2; }

SI u32 seed_srank(u32 x) {
  x = (x + 1) * 0x9E37u & 0xFFFFu;  x ^= x >> 7;
  x = x * 0x5BD1u & 0xFFFFu;
  return x ^ (x >> 8);
}

SI u32 seed_canon(u32 f, u32 s) {
  u32 i, r = 0;
  Fi(s, r = r << 2 | (3 - (f >> (2 * i) & 3)));
  return f < r ? f : r;
}

SI u32 seed_tier(u32 x, u32 m) {
  u32 s = seed_s(m), n = m - s + 1, i, r[16], lo = 0xFFFFu;
  if (!seed_split(m)) return 0;
  Fi(n, r[i] = seed_srank(seed_canon(x >> (2 * (n - 1 - i))
                                     & ((1u << 2 * s) - 1), s));
        lo = r[i] < lo ? r[i] : lo);
  if (r[(n - 1) / 2] == lo) return 0;
  return r[0] == lo || r[n - 1] == lo ? 1 : 2;
}

SI u32 seed_order(u32 seed, u32 m) {
  return (seed_rank(seed) >> 2) | seed_tier(seed, m) << 30;
}

SI void seed_table(u32 m, u8 * tab) {
  const u32 s = seed_s(m), n = 1u << 2 * s;
  u32 i, j, v[256];
  Fi(n, v[i] = seed_srank(seed_canon(i, s)));
  Fi(n, tab[i] = 0;  Fj(n, tab[i] = (u8) (tab[i] + (v[j] < v[i]))));
}

SI void seed_tiers(const u8 * p, sz count, u32 m, const u8 * tab, u8 * t) {
  const u32 s = seed_s(m), n = m - s + 1, c = (n - 1) / 2,
            sm = (1u << 2 * s) - 1;
  u8 r[SEED_BLOCK + 16], x[SEED_BLOCK + 16], y[SEED_BLOCK + 16];
  sz b, e, i, j, nr, valid;
  u32 span, f;
  if (!seed_split(m)) { memset(t, 0, count);  return; }
  for (b = 0; b < count; b = e) {
    const u8 * q = p + b - (m - 1), * a = r;
    u8 * o = x;
    e = count - b < SEED_BLOCK ? count : b + SEED_BLOCK;
    nr = e - b + n - 1;  valid = nr;  f = 0;
    Fi(s - 1, f = f << 2 | q[i]);
    Fi(nr, f = (f << 2 | q[i + s - 1]) & sm;  r[i] = tab[f]);
    for (span = 1; 2 * span <= n; span *= 2) {
      valid -= span;
      Fi(valid, o[i] = a[i + span] < a[i] ? a[i + span] : a[i]);
      a = o;  o = o == x ? y : x;
    }
    Fj(e - b,
      u8 w = a[j + n - span] < a[j] ? a[j + n - span] : a[j];
      t[b + j] = (u8) (r[j + c] == w ? 0
                       : r[j] == w || r[j + n - 1] == w ? 1 : 2));
  }
}

#endif
