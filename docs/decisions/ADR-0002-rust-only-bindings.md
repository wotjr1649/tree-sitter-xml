# ADR-0002 — Keep only the Rust binding

- Status: accepted by the owner on 2026-12-03.
- Supersedes: the stance recorded in the README and the 1.0.0 changelog (see ADR-0001, Toolchain) that the Node,
  Python, Swift and Go binding templates stay in the repository from the original but are untested.

## Decision

The repository is in maintenance mode (v1.0.0 released, development finished). Its consumers are Rust programs that
depend on release tags through `bindings/rust`; no Go, Node, Python, Swift or C consumer exists.

- The non-Rust bindings under `bindings/` and the build files that only served them are removed: `go.mod`, `go.sum`,
  `CMakeLists.txt`, `Makefile`, `Package.swift`, `Package.resolved`, `binding.gyp`, `setup.py`, `pyproject.toml`,
  `common/common.mak` and the per-grammar `Makefile` and `CMakeLists.txt`.
- Kept: `bindings/rust`, `xml/` and `dtd/` sources, `queries/`, `package.json` (CLI pin and scripts, without
  binding fields), `tree-sitter.json` (`bindings`: only `rust` is true), the CI jobs and `scripts/compare-cst.mjs`.
- Dependabot checks monthly.
- The grammar names `xml` and `dtd` and the C symbols are unchanged; `src/` is unchanged.
- ADR-0001 stays as history.
