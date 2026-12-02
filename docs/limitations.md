# Known limitations

## Tag stack of the XML scanner

The external scanner (`xml/src/scanner.c`) keeps the names of the open elements and compares each end-tag name with the
innermost one (XML 1.0 3.1, well-formedness constraint "Element Type Match"). The tree-sitter runtime saves this state
after every external token in a buffer of `TREE_SITTER_SERIALIZATION_BUFFER_SIZE` = 1024 bytes and restores it before the
next scan, so the limits below apply to a fresh parse as well as to an incremental one.

### Entry format

- Names of up to 32 bytes (UTF-8) are saved as one length byte and the bytes, and compared byte for byte.
- Longer names are saved as a marker byte, the length in bytes (4 bytes) and a 64-bit FNV-1a hash of all their bytes
  (13 bytes in total), whatever their length, and compared by length and hash.
- The state header takes 8 bytes. Entries are saved from the outermost element inward and an entry is only saved if one
  byte stays free; the entries that do not fit (the innermost ones) are restored as empty names that match no end tag.

### Measured limits

Measured with the `tree-sitter` crate 0.27.2 on Windows (GNU toolchain), fresh parses of `<n>…<n>x</n>…</n>`, the largest
nesting depth that parses without an error; "main 0eb9a4e" is the scanner before this change (each name was saved as
bytes, cut to 255 bytes). All deeper nestings fail, and a single name that fails does so at every longer length.

| Case | main 0eb9a4e | this change |
|---|---|---|
| Single ASCII name, longest that parses | 255 characters | no limit found (tested to 330) |
| Single Hangul name (3 bytes per syllable), longest that parses | 85 syllables | no limit found (tested to 150) |
| Nesting of the 1-byte name `a` | 507 | 507 |
| Nesting of a 2-byte name | 338 | 338 |
| Nesting of a 10-byte name | 92 | 92 |
| Nesting of 1 Hangul syllable (3 bytes) | 253 | 253 |
| Nesting of 5 Hangul syllables (15 bytes) | 63 | 63 |
| Nesting of distinct names `a0`…`aN` | 224 | 224 |
| Nesting of a 32-byte name | 30 | 30 |
| Nesting of a 33-byte name | 29 | 78 |
| Nesting of a 40-byte name | 24 | 78 |
| Nesting of a 100-byte name | 10 | 78 |
| Nesting of a 200-byte name | 5 | 78 |
| Nesting of a 255-byte name | 3 | 78 |
| Nesting of a 300-byte name | 0 (a single name fails) | 78 |

Names of 32 bytes or fewer behave exactly as before; names of more than 32 bytes no longer fail by length and nest deeper
because they take 13 bytes instead of 1 + length.

### What breaks past a limit

- Before this change a name longer than 255 bytes was saved cut to 255 bytes, so its end tag never matched: the parse
  had an ERROR at the end tag for a well-formed input.
- Nesting deeper than the figures above (in all versions) is still reported as an error although the input is
  well-formed: the innermost names are not in the restored state, so the first end tag that needs one reports an ERROR
  (the measured document of 508 nested `a` elements has one ERROR node). The limit comes from the runtime's 1024-byte
  state buffer and is not lifted by this change; the corpus keeps the 507/508 boundary (`test/corpus/long-tag-names.txt`)
  so that a change in it is noticed.

### Residual hash-collision limit

A name of more than 32 bytes is identified by its length and a 64-bit FNV-1a hash. Two different names with the same
length and the same hash are taken for equal, so an end tag that differs from its start tag could be accepted (the
well-formedness constraint would be violated without an ERROR). For names that are not chosen to collide the chance is
about 2^-64 per comparison. FNV-1a is not collision resistant: a crafted pair of long names can be built, so the parser
must not be used to certify that a document is well-formed. Names of 32 bytes or fewer are compared exactly, and a long
name is never confused with a short one (the lengths differ).
