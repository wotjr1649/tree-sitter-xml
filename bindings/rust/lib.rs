//! This crate provides XML and DTD language support for the [tree-sitter][] parsing library.
//!
//! Typically, you will use the [LANGUAGE_XML][] constant to add this language to a
//! tree-sitter [Parser][], and then use the parser to parse some code:
//!
//! ```
//! use tree_sitter::Parser;
//!
//! let code = r#"
//! <?xml version="1.0" encoding="UTF-8"?>
//! <note>
//!   <to>Tove</to>
//!   <from>Jani</from>
//!   <heading>Reminder</heading>
//!   <body>Don't forget me this weekend!</body>
//! </note>
//! "#;
//! let mut parser = Parser::new();
//! let language = tree_sitter_xml::LANGUAGE_XML;
//! parser
//!     .set_language(&language.into())
//!     .expect("Error loading XML parser");
//! let tree = parser.parse(code, None).unwrap();
//! assert!(!tree.root_node().has_error());
//! ```
//!
//! [Parser]: https://docs.rs/tree-sitter/*/tree_sitter/struct.Parser.html
//! [tree-sitter]: https://tree-sitter.github.io/

use tree_sitter_language::LanguageFn;

extern "C" {
    fn tree_sitter_dtd() -> *const ();
    fn tree_sitter_xml() -> *const ();
}

/// The tree-sitter [`LanguageFn`][LanguageFn] for the DTD grammar.
///
/// [LanguageFn]: https://docs.rs/tree-sitter-language/*/tree_sitter_language/struct.LanguageFn.html
pub const LANGUAGE_DTD: LanguageFn = unsafe { LanguageFn::from_raw(tree_sitter_dtd) };

/// The tree-sitter [`LanguageFn`][LanguageFn] for the XML grammar.
///
/// [LanguageFn]: https://docs.rs/tree-sitter-language/*/tree_sitter_language/struct.LanguageFn.html
pub const LANGUAGE_XML: LanguageFn = unsafe { LanguageFn::from_raw(tree_sitter_xml) };

/// The syntax highlighting queries for XML.
pub const XML_HIGHLIGHT_QUERY: &str = include_str!("../../queries/xml/highlights.scm");

/// The syntax highlighting queries for DTD.
pub const DTD_HIGHLIGHT_QUERY: &str = include_str!("../../queries/dtd/highlights.scm");

/// The content of the [`node-types.json`][] file for XML.
///
/// [`node-types.json`]: https://tree-sitter.github.io/tree-sitter/using-parsers#static-node-types
pub const XML_NODE_TYPES: &str = include_str!("../../xml/src/node-types.json");

/// The content of the [`node-types.json`][] file for DTD.
///
/// [`node-types.json`]: https://tree-sitter.github.io/tree-sitter/using-parsers#static-node-types
pub const DTD_NODE_TYPES: &str = include_str!("../../dtd/src/node-types.json");

#[cfg(test)]
mod tests {
    #[test]
    fn test_can_load_xml_grammar() {
        let mut parser = tree_sitter::Parser::new();
        parser
            .set_language(&super::LANGUAGE_XML.into())
            .expect("Error loading XML parser");
    }

    /// XML 1.0 2.6 [16]: a PI ends at the first `?>`, wherever it is (same line, end of input, line breaks in the data).
    #[test]
    fn test_pi_ends_at_the_first_close_delimiter() {
        let mut parser = tree_sitter::Parser::new();
        parser
            .set_language(&super::LANGUAGE_XML.into())
            .expect("Error loading XML parser");
        for source in [
            "<?pi d?><r/>",
            "<?pi d?>  <r/>",
            "<r/><?pi d?>",
            "<r><?pi d?>text</r>",
            "<?pi a?b?><r/>",
            "<?pi a\nb?><r/>",
        ] {
            let tree = parser.parse(source, None).expect("No XML tree");
            assert!(!tree.root_node().has_error(), "{source:?}: {}", tree.root_node().to_sexp());
        }
    }

    /// XML 1.0 3.1 WFC "Element Type Match": names of any length (no length limit in [5] Name) match their end tags,
    /// also when a tree is reused after an edit (the scanner state is restored from the saved tree).
    #[test]
    fn test_long_tag_names_survive_an_incremental_reparse() {
        let mut parser = tree_sitter::Parser::new();
        parser
            .set_language(&super::LANGUAGE_XML.into())
            .expect("Error loading XML parser");
        let long: String = (0..100).map(|i| char::from_u32(0xAC00 + i).unwrap()).collect();
        let source = format!("<{long}>\n  <b>text</b>\n  <{long}x>y</{long}x>\n</{long}>");
        let old = parser.parse(&source, None).expect("No XML tree");
        assert!(!old.root_node().has_error(), "{}", old.root_node().to_sexp());

        let mut old = old;
        let at = source.find("text").unwrap();
        let edited = source.replacen("text", "other text", 1);
        old.edit(&tree_sitter::InputEdit {
            start_byte: at,
            old_end_byte: at + 4,
            new_end_byte: at + 10,
            start_position: tree_sitter::Point::new(1, 5),
            old_end_position: tree_sitter::Point::new(1, 9),
            new_end_position: tree_sitter::Point::new(1, 15),
        });
        let new = parser.parse(&edited, Some(&old)).expect("No XML tree");
        let fresh = parser.parse(&edited, None).expect("No XML tree");
        assert!(!new.root_node().has_error(), "{}", new.root_node().to_sexp());
        assert_eq!(new.root_node().to_sexp(), fresh.root_node().to_sexp());
    }

    /// XML 1.0 2.3 [4] NameStartChar and [4a] NameChar at every range edge: a tag name, an attribute name and a PI target
    /// parse without an error exactly when the specification allows the character in that position.
    #[test]
    fn test_name_characters_follow_the_specification() {
        const START: [(u32, u32); 15] = [
            (0x3A, 0x3A), (0x41, 0x5A), (0x5F, 0x5F), (0x61, 0x7A), (0xC0, 0xD6), (0xD8, 0xF6), (0xF8, 0x2FF),
            (0x370, 0x37D), (0x37F, 0x1FFF), (0x200C, 0x200D), (0x2070, 0x218F), (0x2C00, 0x2FEF), (0x3001, 0xD7FF),
            (0xF900, 0xFDCF), (0xFDF0, 0xFFFD),
        ];
        const EXTRA: [(u32, u32); 5] = [(0x2D, 0x2E), (0x30, 0x39), (0xB7, 0xB7), (0x300, 0x36F), (0x203F, 0x2040)];
        let in_ranges = |ranges: &[(u32, u32)], c: u32| ranges.iter().any(|&(a, b)| c >= a && c <= b);
        let is_start = |c: u32| in_ranges(&START, c) || (0x10000..=0xEFFFF).contains(&c);
        let is_name_char = |c: u32| is_start(c) || in_ranges(&EXTRA, c);

        let mut parser = tree_sitter::Parser::new();
        parser
            .set_language(&super::LANGUAGE_XML.into())
            .expect("Error loading XML parser");
        let mut chars = vec![];
        for (a, b) in START.iter().chain(EXTRA.iter()).chain([(0x10000, 0xEFFFF)].iter()) {
            chars.extend([a.wrapping_sub(1), *a, *b, b + 1]);
        }
        chars.extend([0x2F, 0x3B, 0x40, 0x5B, 0x60, 0x7B, 0xD7, 0xF7, 0x37E, 0x2000, 0x2FF0, 0xFFFE, 0xF0000]);
        for c in chars.into_iter().filter_map(char::from_u32) {
            let n = c as u32;
            // '<', '>', '&', quotes, '=', '/', '?' and white space are markup: skip them
            if matches!(n, 0x9 | 0xA | 0xD | 0x20 | 0x22 | 0x26 | 0x27 | 0x2F | 0x3C | 0x3D | 0x3E | 0x3F) {
                continue;
            }
            for (what, source, expected) in [
                ("tag name start", format!("<{c}>x</{c}>"), is_start(n)),
                ("tag name inside", format!("<a{c}>x</a{c}>"), is_name_char(n)),
                ("attribute name start", format!("<a {c}=\"1\"/>"), is_start(n)),
                ("attribute name inside", format!("<a a{c}=\"1\"/>"), is_name_char(n)),
                ("PI target start", format!("<?{c} d?>\n<r/>"), is_start(n)),
                ("PI target inside", format!("<?a{c} d?>\n<r/>"), is_name_char(n)),
            ] {
                let tree = parser.parse(&source, None).expect("No XML tree");
                assert_eq!(!tree.root_node().has_error(), expected, "{what}: U+{n:04X}");
            }
        }
    }

    #[test]
    fn test_can_load_dtd_grammar() {
        let mut parser = tree_sitter::Parser::new();
        parser
            .set_language(&super::LANGUAGE_DTD.into())
            .expect("Error loading DTD parser");
    }
}
