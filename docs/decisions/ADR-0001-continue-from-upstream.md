# ADR-0001 — Continue from tree-sitter-grammars/tree-sitter-xml

- Status: accepted by the owner on 2026-12-02.
- Origin: `tree-sitter-grammars/tree-sitter-xml` (`master`) at `5000ae8f22d11fbe93939b05c1e37cf21117162d`
  (package version 0.7.0; no tag of the original is the baseline).

## Decision

The owner maintains this repository for the XML and DTD grammars. It starts from the origin commit above, with the
origin's history preserved and its MIT notices kept (`LICENSE`, `NOTICE`). It is not a GitHub fork.

- Fixes are made here. The first two were carried as patches by another project and are ported with failing corpus
  cases first: the XML 1.0 `Name` character ranges and the tag-name comparison by code points (upstream issue
  [#40](https://github.com/tree-sitter-grammars/tree-sitter-xml/issues/40); patches
  [0001](https://github.com/wotjr1649/go-treesitter/blob/7c290639e73bed2de4a38dc6a65a55c06ae6a455/tools/gen/patches/xml/0001-non-ascii-names.patch) and
  [0002](https://github.com/wotjr1649/go-treesitter/blob/7c290639e73bed2de4a38dc6a65a55c06ae6a455/tools/gen/patches/xml/0002-tag-name-code-points.patch)).
- Later changes of the origin are adopted case by case on their merits (a real defect or a useful feature, test
  coverage, conflicts with fixes made here, risk). Each adopted upstream pull request is its own pull request here,
  brings the original commits with their authorship and links the original. Every open upstream pull request and its
  decision are recorded in `docs/upstream-prs.md`. Synchronization is manual.
- This repository does not push to, comment on or open pull requests or issues in the origin without a separate
  decision of the owner.
- The `upstream` remote is only a read source. Fetch pull requests with `git fetch upstream --no-tags
  pull/<N>/head:refs/upstream-pr/<N>`.

## Toolchain

The baseline uses tree-sitter CLI 0.27.2 (`devDependencies.tree-sitter-cli`), ABI 15 (`ci/tree-sitter-abi.txt`) and
the native JavaScript runtime. The consumer is the official Rust `tree-sitter` crate (0.27 series) through
`bindings/rust`. Moving the CLI pin follows AGENTS.md (own PR, full-CST comparison). Moving the ABI or a runtime lower
bound needs the owner's approval.

## Versions

Versions follow the semantic-versioning rules in AGENTS.md. The manifests keep the origin's 0.7.0 until a release PR
sets the version. The owner plans the first release made here as v1.0.0 (decided 2026-12-02; recorded in the
changelog, nothing is tagged). Tags and any GitHub Release are separate owner
approvals. Registry publishing is disabled: the `tree-sitter-xml` packages on npm, crates.io and PyPI belong to the
origin, and the origin's publish workflow is removed.
