#define TS_XML
#include "../../common/scanner.h"
#include "tree_sitter/array.h"

#include <stdint.h>
#include <string.h>

/// Names of up to INLINE_NAME_MAX bytes are kept, compared and serialized as bytes. Longer names are kept as their
/// length in bytes and a 64-bit FNV-1a hash of all their bytes, so a name of any length matches its end tag; two
/// different names of the same length and the same hash would be taken for equal (see docs/limitations.md).
#define INLINE_NAME_MAX 32

/// Marks a hashed entry in the serialized state; inline entries start with their length (at most INLINE_NAME_MAX)
#define HASHED_ENTRY 0xFF

#define FNV_OFFSET 0xcbf29ce484222325ULL
#define FNV_PRIME 0x100000001b3ULL

typedef struct {
    uint32_t length;
    uint64_t hash;
    char name[INLINE_NAME_MAX];
} Tag;

typedef Array(Tag) Vector;

static inline bool tag_eq(const Tag *a, const Tag *b) {
    if (a->length != b->length) {
        return false;
    }
    if (a->length <= INLINE_NAME_MAX) {
        return memcmp(a->name, b->name, a->length) == 0;
    }
    return a->hash == b->hash;
}

static inline void tag_push_byte(Tag *tag, uint8_t byte) {
    if (tag->length < INLINE_NAME_MAX) {
        tag->name[tag->length] = (char)byte;
    }
    if (tag->length < UINT32_MAX) {
        tag->length++;
    }
    tag->hash = (tag->hash ^ byte) * FNV_PRIME;
}

/// Append a code point as UTF-8, so names that differ only above the low byte stay distinct
static void push_code_point(Tag *tag, int32_t c) {
    if (c < 0x80) {
        tag_push_byte(tag, (uint8_t)c);
    } else if (c < 0x800) {
        tag_push_byte(tag, (uint8_t)(0xC0 | (c >> 6)));
        tag_push_byte(tag, (uint8_t)(0x80 | (c & 0x3F)));
    } else if (c < 0x10000) {
        tag_push_byte(tag, (uint8_t)(0xE0 | (c >> 12)));
        tag_push_byte(tag, (uint8_t)(0x80 | ((c >> 6) & 0x3F)));
        tag_push_byte(tag, (uint8_t)(0x80 | (c & 0x3F)));
    } else {
        tag_push_byte(tag, (uint8_t)(0xF0 | (c >> 18)));
        tag_push_byte(tag, (uint8_t)(0x80 | ((c >> 12) & 0x3F)));
        tag_push_byte(tag, (uint8_t)(0x80 | ((c >> 6) & 0x3F)));
        tag_push_byte(tag, (uint8_t)(0x80 | (c & 0x3F)));
    }
}

static Tag scan_tag_name(TSLexer *lexer) {
    Tag tag_name;
    memset(&tag_name, 0, sizeof tag_name);
    tag_name.hash = FNV_OFFSET;
    // XML 1.0 [5]: a name starts with a NameStartChar; a NameChar such as a digit does not start one
    if (!is_valid_name_start_char(lexer->lookahead)) {
        return tag_name;
    }
    push_code_point(&tag_name, lexer->lookahead);
    advance(lexer);
    while (is_valid_name_char(lexer->lookahead)) {
        push_code_point(&tag_name, lexer->lookahead);
        advance(lexer);
    }
    return tag_name;
}

static bool scan_start_tag_name(Vector *tags, TSLexer *lexer) {
    Tag tag_name = scan_tag_name(lexer);
    if (tag_name.length == 0) {
        return false;
    }

    lexer->result_symbol = START_TAG_NAME;
    array_push(tags, tag_name);
    return true;
}

static bool scan_end_tag_name(Vector *tags, TSLexer *lexer) {
    Tag tag_name = scan_tag_name(lexer);
    if (tag_name.length == 0) {
        return false;
    }

    if (tags->size > 0 && tag_eq(array_back(tags), &tag_name)) {
        (void)array_pop(tags);
        lexer->result_symbol = END_TAG_NAME;
    } else {
        lexer->result_symbol = ERRONEOUS_END_NAME;
    }
    return lexer->result_symbol == END_TAG_NAME;
}

static bool scan_self_closing_tag_delimiter(Vector *tags, TSLexer *lexer) {
    advance(lexer);
    advance_if_eq(lexer, '>');
    if (tags->size > 0) {
        (void)array_pop(tags);
        lexer->result_symbol = SELF_CLOSING_TAG_DELIMITER;
    }
    return true;
}

/// Check if the lexer is in error recovery mode
static inline bool in_error_recovery(const bool *valid_symbols) {
    return valid_symbols[PI_TARGET] && valid_symbols[PI_CONTENT] && valid_symbols[COMMENT] &&
           valid_symbols[CHAR_DATA] && valid_symbols[CDATA];
}

/// Check if the lexer is in a char data node
static inline bool in_char_data(TSLexer *lexer) {
    return !lexer->eof(lexer) && lexer->lookahead != '<' && lexer->lookahead != '&';
}

/// Scan for a CharData node
static bool scan_char_data(TSLexer *lexer) {
    bool advanced_once = false;

    while (in_char_data(lexer)) {
        if (lexer->lookahead == ']') {
            lexer->mark_end(lexer);
            advance(lexer);
            if (lexer->lookahead == ']') {
                advance(lexer);
                if (lexer->lookahead == '>') {
                    advance(lexer);
                    if (advanced_once) {
                        lexer->result_symbol = CHAR_DATA;
                        return false;
                    }
                }
            }
        }
        advanced_once = true;
        if (in_char_data(lexer)) {
            advance(lexer);
        }
    }

    if (advanced_once) {
        lexer->mark_end(lexer);
        lexer->result_symbol = CHAR_DATA;
        return true;
    }
    return false;
}

/// Scan for a CData node
static bool scan_cdata(TSLexer *lexer) {
    bool advanced_once = false;

    while (!lexer->eof(lexer)) {
        if (lexer->lookahead == ']') {
            lexer->mark_end(lexer);
            advance(lexer);
            if (lexer->lookahead == ']') {
                advance(lexer);
                if (lexer->lookahead == '>' && advanced_once) {
                    lexer->result_symbol = CDATA;
                    return true;
                }
            }
        }
        advanced_once = true;
        advance(lexer);
    }

    return false;
}

bool tree_sitter_xml_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    Vector *tags = (Vector *)payload;

    if (in_error_recovery(valid_symbols)) {
        return false;
    }

    if (valid_symbols[PI_TARGET]) {
        return scan_pi_target(lexer, valid_symbols);
    }

    if (valid_symbols[PI_CONTENT]) {
        return scan_pi_content(lexer);
    }

    if (valid_symbols[CHAR_DATA] && scan_char_data(lexer)) {
        return true;
    }

    if (valid_symbols[CDATA] && scan_cdata(lexer)) {
        return true;
    }

    switch (lexer->lookahead) {
        case '<':
            lexer->mark_end(lexer);
            advance(lexer);
            if (lexer->lookahead == '!') {
                advance(lexer);
                return scan_comment(lexer);
            }
            break;
        case '/':
            if (valid_symbols[SELF_CLOSING_TAG_DELIMITER]) {
                return scan_self_closing_tag_delimiter(tags, lexer);
            }
            break;
        case '\0':
            break;
        default:
            if (valid_symbols[START_TAG_NAME]) {
                return scan_start_tag_name(tags, lexer);
            }
            if (valid_symbols[END_TAG_NAME]) {
                return scan_end_tag_name(tags, lexer);
            }
    }

    return false;
}

void *tree_sitter_xml_external_scanner_create() {
    Vector *tags = (Vector *)ts_calloc(1, sizeof(Vector));
    if (tags == NULL) abort();
    array_init(tags);
    return tags;
}

void tree_sitter_xml_external_scanner_destroy(void *payload) {
    Vector *tags = (Vector *)payload;
    array_delete(tags);
    ts_free(tags);
}

/// State: u32 serialized tag count, u32 tag count, then per tag either one length byte (at most INLINE_NAME_MAX) and
/// that many name bytes, or HASHED_ENTRY, the u32 length and the u64 hash. Tags that do not fit the buffer (the
/// innermost ones) are dropped and come back as empty tags that match no end tag.
unsigned tree_sitter_xml_external_scanner_serialize(void *payload, char *buffer) {
    Vector *tags = (Vector *)payload;
    uint32_t tag_count = tags->size > UINT16_MAX ? UINT16_MAX : tags->size;
    uint32_t serialized_tag_count = 0, size = sizeof tag_count;

    memcpy(&buffer[size], &tag_count, size);
    size += sizeof tag_count;

    for (; serialized_tag_count < tag_count; ++serialized_tag_count) {
        const Tag *tag = array_get(tags, serialized_tag_count);
        bool hashed = tag->length > INLINE_NAME_MAX;
        uint32_t entry_size = hashed ? 1 + sizeof tag->length + sizeof tag->hash : 1 + tag->length;
        if (size + entry_size + 1 >= TREE_SITTER_SERIALIZATION_BUFFER_SIZE) {
            break;
        }
        if (hashed) {
            buffer[size++] = (char)HASHED_ENTRY;
            memcpy(&buffer[size], &tag->length, sizeof tag->length);
            size += sizeof tag->length;
            memcpy(&buffer[size], &tag->hash, sizeof tag->hash);
            size += sizeof tag->hash;
        } else {
            buffer[size++] = (char)tag->length;
            memcpy(&buffer[size], tag->name, tag->length);
            size += tag->length;
        }
    }

    memcpy(&buffer[0], &serialized_tag_count, sizeof serialized_tag_count);
    return size;
}

void tree_sitter_xml_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
    Vector *tags = (Vector *)payload;

    array_clear(tags);

    if (length == 0) return;

    uint32_t size = 0, tag_count = 0, serialized_tag_count = 0;
    memcpy(&serialized_tag_count, &buffer[size], sizeof serialized_tag_count);
    size += sizeof serialized_tag_count;
    memcpy(&tag_count, &buffer[size], sizeof tag_count);
    size += sizeof tag_count;

    if (tag_count == 0) return;

    array_reserve(tags, tag_count);

    uint32_t iter = 0;
    for (; iter < serialized_tag_count && size < length; ++iter) {
        Tag tag;
        memset(&tag, 0, sizeof tag);
        uint8_t first = (uint8_t)buffer[size++];
        if (first == HASHED_ENTRY) {
            if (size + sizeof tag.length + sizeof tag.hash > length) break;
            memcpy(&tag.length, &buffer[size], sizeof tag.length);
            size += sizeof tag.length;
            memcpy(&tag.hash, &buffer[size], sizeof tag.hash);
            size += sizeof tag.hash;
        } else if (first <= INLINE_NAME_MAX && size + first <= length) {
            tag.length = first;
            memcpy(tag.name, &buffer[size], first);
            size += first;
        } else {
            break;
        }
        array_push(tags, tag);
    }
    // add empty tags for the ones that did not fit the buffer
    for (; tags->size < tag_count;) {
        Tag tag;
        memset(&tag, 0, sizeof tag);
        array_push(tags, tag);
    }
}
