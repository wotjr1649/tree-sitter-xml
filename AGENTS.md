# AGENTS.md — tree-sitter-xml

This owner-maintained XML and DTD grammar continues from tree-sitter-grammars/tree-sitter-xml. See
[ADR-0001](docs/decisions/ADR-0001-continue-from-upstream.md) for the baseline and the rules for later upstream changes.
It is consumed from Rust through the official `tree-sitter` crate (0.27 series) as a git dependency on this
repository's crate (`bindings/rust`). It is in maintenance mode and carries only the Rust binding
([ADR-0002](docs/decisions/ADR-0002-rust-only-bindings.md)); do not add other language bindings or their build files.

## Rules

- Sources are `xml/grammar.js`, `dtd/grammar.js`, the shared rules in `common/common.mjs` and the hand-written
  scanners (`common/scanner.h`, `xml/src/scanner.c`, `dtd/src/scanner.c`). `{xml,dtd}/src/parser.c`,
  `grammar.json`, `node-types.json` and `tree_sitter/*.h` are generated. Regenerate each grammar from its directory
  with the pinned CLI using the CI generate command (`tree-sitter generate --abi <ABI> --js-runtime native`), commit
  the generated files with the source change and run the tests. A change to `common/` regenerates both grammars.
  Never edit generated files by hand or by post-processing. A generated `parser.c` must not contain the generator's
  optimize-off pragmas (CI checks it).
- The CLI pin is `devDependencies.tree-sitter-cli` in `package.json`; CI reads it. Move it in its own PR:
  regenerate, compare full CSTs of every corpus input before and after (`node scripts/compare-cst.mjs <before-dir>
  <after-dir>`) and record the generated-code difference. Identical trees are a patch release; otherwise follow the
  SemVer rules below.
- The ABI is in `ci/tree-sitter-abi.txt`; the CI generate command reads it. The runtime lower bound is the Cargo
  dev-dependency range. Changing the ABI or a
  runtime lower bound needs the owner's approval and a major release.
- Corpus tests are in `test/corpus`. Write the `:error` / `:language(xml|dtd)` attributes on the lines directly below
  the test name: CLI 0.27.2 and 0.27.3 silently skip an entry with a blank line between them. Always check the "Total parses"
  count of `tree-sitter test` (CI compares it with the number of entries). `:language(...)` needs a parser-directory
  config; see the "Set up the parser directory" step of `.github/workflows/ci.yml` for the recipe, or pass
  `--config-path` to `tree-sitter test` (`TREE_SITTER_DIR` for `tree-sitter fuzz`).
- Releases are `vMAJOR.MINOR.PATCH` tags; v1.0.0 is released. Record every release in `CHANGELOG.md`. Valid input is
  input that is well-formed under XML 1.0 (or valid DTD syntax for the `dtd` grammar).
  - MAJOR: a node kind, field or supertype subtype is removed or renamed, the CST of valid input that the previous
    release parsed without an error changes, or the ABI or a runtime lower bound changes. Add migration notes.
  - MINOR: additions, error-to-ok fixes, accepted invalid input becoming an error, changes to the tree of input that
    is an error before and after (`ERROR` and `MISSING` included), and tree-identical performance work.
  - PATCH: build, tooling and documentation changes, and a CLI-pin move with identical trees.
- The release PR sets the release version in every manifest and its own lockfile entries (`package.json`,
  `package-lock.json`, `Cargo.toml`, `Cargo.lock`, `tree-sitter.json` `metadata.version`) and regenerates `src/` because `parser.c` embeds that version. Fix PRs change none of them.
- Keep the grammar names `xml` and `dtd` and the C symbols `tree_sitter_xml` and `tree_sitter_dtd`.
- Start each fix with a failing corpus case and cite its evidence. Keep existing corpus tests passing unless the fix
  intentionally changes their expectations and records why.
- Upstream changes are adopted case by case, one PR per upstream PR, bringing its commits with the original authorship
  (`git cherry-pick -x` or a merge) and linking the original as a plain link. Fetch with `git fetch upstream --no-tags
  pull/<N>/head:refs/upstream-pr/<N>`. Every open upstream PR and its decision is recorded in
  `docs/upstream-prs.md`. Never push to, comment on or open anything in the original repository without an explicit
  decision of the owner.
- Preserve commit history so pinned commits remain reachable. Keep every copyright line in `LICENSE` and the original
  grammar's attribution in `NOTICE`.
- Rust: `cargo test` must pass with the `tree-sitter` 0.27.x that `Cargo.lock` pins (the dev-dependency range is
  `>=0.25, <0.28`). `Cargo.toml` `include` must ship the generated sources, the scanners
  and `common/`; check with `cargo package --list`.
- Agents may prepare branches, commits and pull requests. The owner separately approves every merge, tag, release,
  publication, repository-setting change and deletion. Do not publish to registries; there is no publish workflow.
