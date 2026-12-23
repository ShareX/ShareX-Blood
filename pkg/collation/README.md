# `pkg/collation`

Shared Blood library implementing the full Unicode Collation Algorithm (UCA) with the CLDR root collation table (tertiary strength, punctuation and symbols non-ignorable) to match ShareX Canary's `icu_collator` root ordering.

## API

```blood
collation.compare(a: str, b: str) -> Ordering
```

- Compares UTF-8 strings under the CLDR root collation: primary, secondary, and tertiary weights, contractions (including discontiguous combining-mark contractions and `U+FDD1` script-boundary contractions), expansions, `l·`/`L·` prefix rules, Hangul syllable decomposition, canonical equivalence (NFD + canonical combining-class reordering), and implicit weights for Han Unified Ideographs and unassigned code points.
- Strings that compare equal under collation are ordered by their UTF-8 bytes so `collation.compare` is a strict total order.
- Plain ASCII pairs use a single-pass, zero-allocation fast path (`ASCII_PRIMARY` / `ASCII_TERTIARY`) that matches the full Unicode path. Ordinary Unicode names (up to 64 NFD scalars and 128 collation elements) also compare with zero heap allocations on stack buffers, spilling to heap vectors only for very long inputs.

## Data Version & Provenance

Matches ShareX Canary's `icu_collator 2.4.1` / `icu_collator_data 2.4.0` / `icu_normalizer_data 2.4.0`:

- **CLDR version:** `49.0.0` (tag `release-49`, commit `96e54b273d2da4ec6fbad350ba19ff23fa24a588`)
  - `FractionalUCA.txt`: `https://raw.githubusercontent.com/unicode-org/cldr/release-49/common/uca/FractionalUCA.txt`
    - SHA-256: `90549e48dc1dfdfcbb3b79dbf79c257c23eef87c9896b6c2119ba713cd849f4f`
  - Conformance test (`CollationTest_CLDR_NON_IGNORABLE_SHORT.txt`): `https://raw.githubusercontent.com/unicode-org/cldr/release-49/common/uca/CollationTest_CLDR_NON_IGNORABLE_SHORT.txt`
    - SHA-256: `ab127bf9522fcc9d61a9d6d409817065713a32ec2fe54fd4b966e41c8a835802`
- **Unicode version:** `18.0.0`
  - `UnicodeData.txt`: `https://www.unicode.org/Public/18.0.0/ucd/UnicodeData.txt`
    - SHA-256: `0736451de439ae7baf1425136617da495e09ee5afbe6e394374db7009ea08950`

## Embedded Table Size

All tables live in static read-only data in `pkg/collation/table.blood` with zero startup parsing cost (`149,228` bytes / `145.7 KiB` total):

| Table | Purpose | Bytes |
| --- | --- | ---: |
| `ASCII_PRIMARY` / `ASCII_TERTIARY` | Direct 128-byte ASCII fast-path lookup | 384 |
| `HAN_RANGES` | 16 CLDR `Unified_Ideograph` ranges (101,997 Han ideographs) | 192 |
| `CCC_TABLE` | Non-zero Canonical Combining Classes (1,002 entries) | 4,008 |
| `NFD_INDEX` + `NFD_POOL` | Recursive canonical decompositions (2,081 entries) | 20,755 |
| `RUNS_TABLE` | Contiguous `+1` primary runs (length >= 2) | 9,170 |
| `IGN_RUNS` | Completely ignorable code point ranges | 558 |
| `SINGLE_CE` | Remaining single-CE code points (packed 32-bit CEs) | 58,240 |
| `MULTI_INDEX` | Multi-CE expansion index | 14,166 |
| `CE_POOL` | Shared packed 32-bit CE pool for expansions and contractions | 31,132 |
| `CONTRACT_STARTERS` + `CONTRACT2` + `CONTRACT3` | 2- and 3-scalar CLDR root contractions | 10,623 |
| **Total** | | **149,228** |

## Regenerating `table.blood`

The generator is pure Blood (`pkg/collation/gen.blood`) and produces byte-for-byte reproducible output:

```sh
blood run --release pkg/collation/gen.blood -- \
  /path/to/FractionalUCA.txt \
  /path/to/UnicodeData.txt \
  pkg/collation/table.blood
```

## Unicode License V3 Notice

The embedded collation and normalization tables are derived from Unicode CLDR 49.0.0 and Unicode Character Database 18.0.0 data files, licensed under the Unicode License V3 (`SPDX-License-Identifier: Unicode-3.0`):

```text
UNICODE LICENSE V3

COPYRIGHT AND PERMISSION NOTICE

Copyright © 1991-2026 Unicode, Inc.

NOTICE TO USER: Carefully read the following legal agreement. BY
DOWNLOADING, INSTALLING, COPYING OR OTHERWISE USING DATA FILES, AND/OR
SOFTWARE, YOU UNEQUIVOCALLY ACCEPT, AND AGREE TO BE BOUND BY, ALL OF THE
TERMS AND CONDITIONS OF THIS AGREEMENT. IF YOU DO NOT AGREE, DO NOT
DOWNLOAD, INSTALL, COPY, DISTRIBUTE OR USE THE DATA FILES OR SOFTWARE.

Permission is hereby granted, free of charge, to any person obtaining a
copy of data files and any associated documentation (the "Data Files") or
software and any associated documentation (the "Software") to deal in the
Data Files or Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, and/or sell
copies of the Data Files or Software, and to permit persons to whom the
Data Files or Software are furnished to do so, provided that either (a)
this copyright and permission notice appear with all copies of the Data
Files or Software, or (b) this copyright and permission notice appear in
associated Documentation.

THE DATA FILES AND SOFTWARE ARE PROVIDED "AS IS", WITHOUT WARRANTY OF ANY
KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF
THIRD PARTY RIGHTS.

IN NO EVENT SHALL THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE
BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL INDIRECT OR CONSEQUENTIAL DAMAGES,
OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THE DATA
FILES OR SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall
not be used in advertising or otherwise to promote the sale, use or other
dealings in these Data Files or Software without prior written
authorization of the copyright holder.

SPDX-License-Identifier: Unicode-3.0
```
