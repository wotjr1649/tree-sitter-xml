# Open upstream pull requests

Open pull requests of [tree-sitter-grammars/tree-sitter-xml](https://github.com/tree-sitter-grammars/tree-sitter-xml/pulls)
as of 2026-12-02, with the decision taken under
[ADR-0001](decisions/ADR-0001-continue-from-upstream.md). Each adopted pull request is its own pull request here with
the original commits (authorship kept) and a link to the original. Update this file in the pull request that adopts,
rejects or re-evaluates an entry.

| Upstream PR | Author | Decision | Here |
|---|---|---|---|
| [#39](https://github.com/tree-sitter-grammars/tree-sitter-xml/pull/39) Sync vendored array.h to the tree-sitter 0.26.4+ template | Eric Meadows-Jönsson | Adopted | [#1](https://github.com/wotjr1649/tree-sitter-xml/pull/1) |
| [#30](https://github.com/tree-sitter-grammars/tree-sitter-xml/pull/30) Fix the AttValue content field (closes upstream issue [#29](https://github.com/tree-sitter-grammars/tree-sitter-xml/issues/29)) | justinMBullard | Not adopted (needs a different design) | none |

## #39: adopted

The vendored `src/tree_sitter/array.h` of both grammars predates tree-sitter 0.26.4 and carries the strict-aliasing
violation fixed in tree-sitter/tree-sitter@ed6e42c (the `_array__*` helpers write `contents` through `Array(void) *`,
the macros read it through the concrete array type). GCC at -O2 may miscompile the scanners' tag stack, and the author
reports heap corruption on aarch64-linux. The change replaces two headers with what the pinned CLI (0.27.2) generates
byte for byte, touches no grammar, parser or scanner source and does not conflict with any fix here. Real defect,
header-only, no behaviour change, no risk: adopted with the original commit (`cherry-pick -x`).

## #30: not adopted

The defect is real: in `AttValue` the `content` field covers only the entity and character references, because the
literal characters are anonymous tokens, so `node.child_by_field_name("content")` is empty for `b="plain"` and
cannot be used to read the value (issue #29). The proposed fix, `optional(alias(field('content', repeat1(...)),
"content"))` in `common/common.mjs`, is not adopted as written:

- It changes the tree of valid input. The references (`EntityRef`, `CharRef`) move from direct children of
  `AttValue` to children of a new anonymous `content` node, so a query such as `(AttValue (EntityRef))` stops
  matching, and every non-empty attribute value gains an anonymous child. Trial run on this repository's branch
  (CLI 0.27.2, a trial merge of its grammar change with the fixes here, parsers regenerated): comparing the full CSTs of
  the 31 corpus inputs and highlight fixtures against the base gave 11 different trees, among them inputs with plain
  attribute values and without references; the named-node corpus trees did not change, but anonymous nodes and ranges
  did. That is a MAJOR change under AGENTS.md.
- The new anonymous node type is called `content`, like the existing named `content` of an element, so
  `node.kind() == "content"` is ambiguous and `node-types.json` lists two entries of the same type string with
  different `named` values. The `content` field becomes
  `multiple: false`, and an unrelated `required` flag in `node-types.json` flips from true to false.
- It has no test (no corpus, binding or query change): the named-node corpus passes before and after, so the
  corpus cannot show the change.
- Its commits regenerate `parser.c`, `grammar.json` and the headers with an older CLI (ABI 14, an older `parser.h`),
  conflicting with this repository's regenerated files, and the first commit's Makefile and `common.mak` changes are already in the base.
  Only its three-line grammar change matters.
- The value text is available without the field: `AttValue` spans the quotes, so consumers can slice one byte off
  each end.

A better design (a named wrapper or token for the unquoted value, with corpus and binding tests, released as a major
version) needs an owner decision; the trial result above is the starting evidence. No code is carried here. Re-evaluate
if upstream changes it or the owner asks for the field.

## Related upstream issues (not pull requests)

- [#40](https://github.com/tree-sitter-grammars/tree-sitter-xml/issues/40) non-ASCII names and tag-name comparison:
  fixed here (see the pull requests for the two fixes).
- [#41](https://github.com/tree-sitter-grammars/tree-sitter-xml/issues/41) a processing instruction with data before a
  root element on the same line fails: not addressed here yet.
- [#29](https://github.com/tree-sitter-grammars/tree-sitter-xml/issues/29): see #30 above.
