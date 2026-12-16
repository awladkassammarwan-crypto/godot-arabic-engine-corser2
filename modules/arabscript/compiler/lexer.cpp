
#include "lexer.h"

namespace ArabScript {

Lexer::Lexer(const std::string &p_source) {
    source = p_source;
    indentation_stack.push_back(0);
}

char Lexer::current_char() const {
    if (is_at_end()) {
        return '\0';
    }

    return source[position];
}

char Lexer::peek(std::size_t p_offset) const {
    std::size_t index = position + p_offset;

    if (index >= source.size()) {
        return '\0';
    }

    return source[index];
}

bool Lexer::is_at_end() const {
    return position >= source.size();
}

void Lexer::advance() {
    if (is_at_end()) {
        return;
    }

    char c = source[position++];

    if (c == '\n') {
        line++;
        column = 1;
    } else if (c != '\r') {
        column++;
    }
}

void Lexer::add_token(
    TokenType p_type,
    const std::string &p_lexeme,
    std::size_t p_line,
    std::size_t p_column
) {
    tokens.push_back({
        p_type,
        p_lexeme,
        p_line,
        p_column
    });
}

void Lexer::add_error(
    const std::string &p_message,
    std::size_t p_line,
    std::size_t p_column
) {
    errors.push_back({
        p_message,
        p_line,
        p_column
    });
}

const std::vector<LexerError> &Lexer::get_errors() const {
    return errors;
}

bool Lexer::is_digit(char p_char) const {
    return p_char >= '0' && p_char <= '9';
}

bool Lexer::is_identifier_start(char p_char) const {
    unsigned char c = static_cast<unsigned char>(p_char);

    return
        (c >= 'a' && c <= 'z') ||
        (c >= 'A' && c <= 'Z') ||
        c == '_' ||
        c >= 128;
}

bool Lexer::is_identifier_part(char p_char) const {
    return is_identifier_start(p_char) || is_digit(p_char);
}

bool Lexer::is_keyword(const std::string &p_text) const {
    static const std::vector<std::string> keywords = {
        "متغير",
        "ثابت",
        "دالة",
        "إذا",
        "وإلا",
        "وإلا_إذا",
        "لكل",
        "طالما",
        "أرجع",
        "صحيح",
        "خطأ",
        "فارغ",
        "يرث",
        "إشارة",
        "انتظر"
    };

    for (const std::string &keyword : keywords) {
        if (keyword == p_text) {
            return true;
        }
    }

    return false;
}

void Lexer::skip_comment() {
    while (!is_at_end() && current_char() != '\n') {
        advance();
    }
}

void Lexer::handle_indentation() {
    if (!at_line_start || is_at_end()) {
        return;
    }

    std::size_t indent = 0;

    while (!is_at_end()) {
        if (current_char() == ' ') {
            indent++;
            advance();
        } else if (current_char() == '\t') {
            indent += 4;
            advance();
        } else {
            break;
        }
    }

    // Blank line: indentation does not affect the stack.
    if (current_char() == '\n') {
        std::size_t start_line = line;
        std::size_t start_column = column;

        advance();

        add_token(
            TokenType::NEWLINE,
            "\n",
            start_line,
            start_column
        );

        return;
    }

    // Comment-only line: indentation does not affect the stack.
    if (current_char() == '#') {
        skip_comment();

        if (current_char() == '\n') {
            std::size_t start_line = line;
            std::size_t start_column = column;

            advance();

            add_token(
                TokenType::NEWLINE,
                "\n",
                start_line,
                start_column
            );
        }

        return;
    }

    std::size_t previous_indent = indentation_stack.back();

    if (indent > previous_indent) {
        indentation_stack.push_back(indent);

        add_token(
            TokenType::INDENT,
            "",
            line,
            1
        );
    } else if (indent < previous_indent) {
        while (
            indentation_stack.size() > 1 &&
            indent < indentation_stack.back()
        ) {
            indentation_stack.pop_back();

            add_token(
                TokenType::DEDENT,
                "",
                line,
                1
            );
        }

        if (indent != indentation_stack.back()) {
            add_error(
                "Invalid indentation level.",
                line,
                1
            );

            indentation_stack.push_back(indent);

            add_token(
                TokenType::INDENT,
                "",
                line,
                1
            );
        }
    }

    at_line_start = false;
}

void Lexer::scan_identifier() {
    std::size_t start = position;
    std::size_t start_line = line;
    std::size_t start_column = column;

    while (
        !is_at_end() &&
        is_identifier_part(current_char())
    ) {
        advance();
    }

    std::string text = source.substr(
        start,
        position - start
    );

    TokenType type = is_keyword(text)
        ? TokenType::KEYWORD
        : TokenType::IDENTIFIER;

    add_token(
        type,
        text,
        start_line,
        start_column
    );
}

void Lexer::scan_number() {
    std::size_t start = position;
    std::size_t start_line = line;
    std::size_t start_column = column;

    while (!is_at_end() && is_digit(current_char())) {
        advance();
    }

    TokenType type = TokenType::INTEGER;

    if (
        current_char() == '.' &&
        is_digit(peek())
    ) {
        type = TokenType::FLOAT;
        advance();

        while (!is_at_end() && is_digit(current_char())) {
            advance();
        }
    }

    add_token(
        type,
        source.substr(start, position - start),
        start_line,
        start_column
    );
}

void Lexer::scan_string() {
    std::size_t start = position;
    std::size_t start_line = line;
    std::size_t start_column = column;

    char quote = current_char();

    advance();

    bool closed = false;

    while (!is_at_end()) {
        char c = current_char();

        if (c == quote) {
            advance();
            closed = true;
            break;
        }

        if (c == '\n') {
            break;
        }

        if (c == '\\') {
            advance();

            if (!is_at_end() && current_char() != '\n') {
                advance();
            }

            continue;
        }

        advance();
    }

    std::string text = source.substr(
        start,
        position - start
    );

    if (!closed) {
        add_error(
            "Unterminated string.",
            start_line,
            start_column
        );

        add_token(
            TokenType::INVALID,
            text,
            start_line,
            start_column
        );

        return;
    }

    add_token(
        TokenType::STRING,
        text,
        start_line,
        start_column
    );
}

void Lexer::scan_operator() {
    std::size_t start_line = line;
    std::size_t start_column = column;

    std::string op;
    op += current_char();

    advance();

    if (
        current_char() == '=' &&
        (
            op == "=" ||
            op == "!" ||
            op == "<" ||
            op == ">"
        )
    ) {
        op += current_char();
        advance();
    }

    add_token(
        TokenType::OPERATOR,
        op,
        start_line,
        start_column
    );
}

void Lexer::scan_token() {
    char c = current_char();

    if (c == ' ' || c == '\t' || c == '\r') {
        advance();
        return;
    }

    if (c == '#') {
        skip_comment();
        return;
    }

    if (c == '\n') {
        std::size_t start_line = line;
        std::size_t start_column = column;

        advance();

        add_token(
            TokenType::NEWLINE,
            "\n",
            start_line,
            start_column
        );

        at_line_start = true;
        return;
    }

    if (is_identifier_start(c)) {
        scan_identifier();
        return;
    }

    if (is_digit(c)) {
        scan_number();
        return;
    }

    if (c == '"' || c == '\'') {
        scan_string();
        return;
    }

    std::size_t start_line = line;
    std::size_t start_column = column;

    switch (c) {
        case ':':
            advance();
            add_token(TokenType::COLON, ":", start_line, start_column);
            return;

        case ',':
            advance();
            add_token(TokenType::COMMA, ",", start_line, start_column);
            return;

        case '(':
            advance();
            add_token(TokenType::LEFT_PAREN, "(", start_line, start_column);
            return;

        case ')':
            advance();
            add_token(TokenType::RIGHT_PAREN, ")", start_line, start_column);
            return;

        case '+':
        case '-':
        case '*':
        case '/':
        case '=':
        case '!':
        case '<':
        case '>':
            scan_operator();
            return;

        default:
            add_error(
                "Unexpected character.",
                start_line,
                start_column
            );

            advance();

            add_token(
                TokenType::INVALID,
                std::string(1, c),
                start_line,
                start_column
            );

            return;
    }
}

void Lexer::finish() {
    while (indentation_stack.size() > 1) {
        indentation_stack.pop_back();

        add_token(
            TokenType::DEDENT,
            "",
            line,
            column
        );
    }

    add_token(
        TokenType::END_OF_FILE,
        "",
        line,
        column
    );
}

std::vector<Token> Lexer::tokenize() {
    tokens.clear();
    errors.clear();

    position = 0;
    line = 1;
    column = 1;

    at_line_start = true;

    indentation_stack.clear();
    indentation_stack.push_back(0);

    while (!is_at_end()) {
        if (at_line_start) {
            handle_indentation();

            if (is_at_end()) {
                break;
            }

            // Blank or comment-only lines are already consumed.
            if (at_line_start) {
                continue;
            }
        }

        scan_token();
    }

    finish();

    return tokens;
}

} // namespace ArabScript
