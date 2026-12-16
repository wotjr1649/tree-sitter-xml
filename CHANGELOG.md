# Changelog

## Unreleased

- The pinned tree-sitter CLI (`devDependencies.tree-sitter-cli`) moves from 0.27.2 to 0.27.3 and `xml/src` and
  `dtd/src` are regenerated. The only generated-code difference is the `tree_sitter/array.h` template in each grammar
  (fixed-width integer types and an overflow-safe `_compare_int`); `parser.c`, `grammar.json` and `node-types.json` are
  byte-identical. `scripts/compare-cst.mjs` shows identical full CSTs for every corpus input and highlight fixture.
  Patch class (CLI-pin move with identical trees; no version changes) (#19).
- AGENTS.md: CLI 0.27.3 also silently skips a corpus entry with a blank line between the test name and its attributes.

## 1.1.0

- Removed the non-Rust bindings (`bindings/{c,go,node,python,swift}`) and the build files that only served them
  (CMake, Make, `binding.gyp`, `setup.py`, `pyproject.toml`, `Package.swift`, `go.mod` and similar). `bindings/rust`,
  the grammar names and the C symbols are unchanged; `src/` is byte-identical. Dependabot now checks monthly
  (ADR-0002, #17).

## 1.0.0

The first release made from this repository, continued from tree-sitter-grammars/tree-sitter-xml at commit
5000ae8f22d11fbe93939b05c1e37cf21117162d (package version 0.7.0; ADR-0001). The version number starts the owner's own
line and is not a successor of the original's tags. Specification references are to XML 1.0 (Fifth Edition).

The public node schema is unchanged: `xml/src/node-types.json` and `dtd/src/node-types.json` are identical to the
baseline's, and no node kind, field or supertype is added, removed or renamed. The major version marks the change of the
ABI and of the runtime lower bound (below) and the number of behaviour changes.

### Migration notes

- **ABI 15, tree-sitter runtime 0.25 or later.** The parsers were generated at ABI 14 with CLI 0.25.4; they are now
  generated at ABI 15 with CLI 0.27.2 (`ci/tree-sitter-abi.txt`, `devDependencies.tree-sitter-cli`). The Rust
  dev-dependency range is `tree-sitter >=0.25, <0.28` and `Cargo.lock` resolves 0.27.2; the npm peer is
  `tree-sitter ^0.25.0`, the Python extra is `tree-sitter>=0.25,<0.28`. A full-CST comparison of every corpus input
  before and after the move showed identical trees.
- **Input that was accepted by mistake is now an error:** a tag name that starts with a digit, hyphen, dot, U+00B7,
  U+0300-U+036F or U+203F-U+2040 (2.3 [4], [5]; for example `<5>x</5>`); an end tag that shares only the low byte of
  each code point with its start tag, such as `</x굁>` for `<x걁>` (3.1, WFC "Element Type Match").
- **Input that was an error is now accepted** (see the lists below). One corpus expectation changed: a PI whose data
  contains `?>` (`<?bar is ?> invalid?>`) was expected to be an error; per 2.6 [16] the PI ends at the first `?>` and
  the rest is character data (2.4 [14]).

### Grammar fixes

- Names (the `Name` token: attribute, namespace-prefix, DOCTYPE, entity, DTD element and attribute-list names, PI
  pseudo-attribute names) follow 2.3 [4] NameStartChar and [4a] NameChar, supplementary planes included, so names such
  as `속성`, `xmlns:접두` or `日本語` parse. A name may also start with `:` ([4]).
- `Nmtoken` is one or more NameChars (2.3 [7]), so enumerations such as `(값|다른)` parse (3.3.1 [59]).
- The internal subset of a DOCTYPE follows 2.8 [28b] `(markupdecl | DeclSep)*` and [28a]: white space between
  declarations and before `]` is optional, a parameter-entity reference may stand alone, so
  `<!DOCTYPE r [<!ATTLIST r b CDATA "x">]>` no longer reports a missing white space.

### Scanner fixes

- A processing instruction ends at the first `?>` wherever it is (2.6 [16]): `<?pi d?><r/>` on one line, a PI at the end
  of the input, a PI in element content followed by text, data with line breaks or a lone `?` (upstream issue 41).
- Tag names are saved as UTF-8 code points, so names that share a low byte stay distinct (3.1 WFC "Element Type Match";
  upstream issue 40).
- Tag names and PI targets are classified by the XML 1.0 name ranges instead of `iswalpha`/`iswalnum`, which depend on
  the C locale (non-ASCII names failed on Linux and macOS) and on the width of `wchar_t` (2.3 [4], [4a], [17] PITarget).
- Tag names of any length match their end tags: names over 32 bytes are stored as their length and a 64-bit FNV-1a hash
  (before, names over 255 bytes never matched), and nest up to 78 deep instead of 3 to 29; the depth of names of 32
  bytes or fewer is unchanged (507 for a 1-byte name). The residual limits (depth, hash collisions) are in
  `docs/limitations.md`.

### Adopted from the original repository

- The vendored `array.h` of both grammars is the tree-sitter 0.26.4+ template, which fixes a strict-aliasing violation
  that GCC at -O2 can miscompile (original pull request 39 by Eric Meadows-Jönsson, authorship kept). The original's
  pull request 30 (AttValue `content` field) was not adopted; see `docs/upstream-prs.md`.

### Build, CI and documentation

- CI (`.github/workflows/ci.yml`): generated-source check for both grammars (ABI, no optimize-off pragmas, clean diff),
  corpus run that fails when the parsed count differs from the number of entries, fuzz of xml and dtd, Rust tests, and
  the lemminx example parse, on ubuntu, windows and macos. The original's publish workflow and funding file are removed
  (no registry publishing).
- `scripts/compare-cst.mjs` compares the full concrete syntax trees of two builds (used for CLI pin moves).
- Corpus entries put `:error` / `:language(...)` directly below the test name; CLI 0.27.2 silently skipped every entry
  with a blank line there. Test names cite the specification production they check.
- AGENTS.md, ADR-0001, NOTICE (original attribution), `docs/upstream-prs.md` and `docs/limitations.md`; the README
  states that only the C parsers and the Rust binding are tested here (the Node, Python, Swift and Go bindings are
  kept but not verified).
