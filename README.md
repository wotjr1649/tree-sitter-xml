# tree-sitter-xml

[![CI][ci]](https://github.com/wotjr1649/tree-sitter-xml/actions/workflows/ci.yml)

XML and DTD grammars for [tree-sitter](https://github.com/tree-sitter/tree-sitter).

**Origin.** This repository continues from
[tree-sitter-grammars/tree-sitter-xml](https://github.com/tree-sitter-grammars/tree-sitter-xml) at commit
`5000ae8` ([ADR-0001](docs/decisions/ADR-0001-continue-from-upstream.md)). Fixes are made here; later changes of
the original are adopted case by case ([docs/upstream-prs.md](docs/upstream-prs.md)). See [NOTICE](NOTICE).

It is not published to package registries; the `tree-sitter-xml` packages on crates.io, npm and PyPI belong to the
original repository. From Rust, depend on this repository's crate (`tree-sitter-xml`, with `LANGUAGE_XML` and
`LANGUAGE_DTD`) as a git dependency together with the `tree-sitter` crate (0.27 series).

## What is tested

Only the C parsers and the Rust binding exist and are tested in this repository: the corpus, highlight and fuzz runs
of the `tree-sitter` CLI on the generated C parsers, the example parse in CI, and `cargo test` of `bindings/rust` with
the `tree-sitter` crate 0.27. The Node, Python, Swift, Go and C bindings and their packaging files (CMake, Make,
`binding.gyp`, `setup.py`, `pyproject.toml`, `Package.swift`, `go.mod`) were removed
([ADR-0002](docs/decisions/ADR-0002-rust-only-bindings.md)); the repository is in maintenance mode.

## Limitations

See [docs/limitations.md](docs/limitations.md) (the scanner's tag stack: nesting depth and the comparison of long tag names).

## References

- [Extensible Markup Language (XML) 1.0](https://www.w3.org/TR/xml/)
- [Associating Schemas with XML documents 1.0](https://www.w3.org/TR/xml-model/)
- [Associating Style Sheets with XML documents 1.0](https://www.w3.org/TR/xml-stylesheet/)

[ci]: https://img.shields.io/github/actions/workflow/status/wotjr1649/tree-sitter-xml/ci.yml?branch=main&logo=github&label=CI
