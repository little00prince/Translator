#include "scanner.h"
#include <cctype>

Scanner::Scanner(const std::string& source)
    : source_code(source), current_pos(0), current_line(1) {
    keywords["class"] = T_CLASS;
    keywords["int"] = T_INT;
    keywords["bool"] = T_BOOL;
    keywords["double"] = T_DOUBLE;
    keywords["if"] = T_IF;
    keywords["else"] = T_ELSE;
    keywords["true"] = T_TRUE;
    keywords["false"] = T_FALSE;
}

char Scanner::peek() {
    if (current_pos >= source_code.length()) return '\0';
    return source_code[current_pos];
}

char Scanner::advance() {
    if (current_pos < source_code.length()) {
        if (source_code[current_pos] == '\n') {
            current_line++;
        }
        return source_code[current_pos++];
    }
    return '\0';
}

void Scanner::skipWhitespaceAndComments() {
    while (true) {
        char c = peek();
        if (isspace(c)) {
            advance();
        }
        else if (c == '/' && (current_pos + 1 < source_code.length() && source_code[current_pos + 1] == '/')) {
            while (peek() != '\n' && peek() != '\0') {
                advance();
            }
        }
        else {
            break;
        }
    }
}

Token Scanner::getNextToken() {
    skipWhitespaceAndComments();

    size_t start_pos = current_pos;
    int start_line = current_line;

    if (current_pos >= source_code.length()) {
        return { T_EOF, "EOF", start_line };
    }

    char c = advance();

    // 1. Идентификаторы и ключевые слова
    if (isalpha(c) || c == '_') {
        while (isalnum(peek()) || peek() == '_') {
            if (current_pos - start_pos < MAX_LEX_LENGTH) {
                advance();
            }
            else {
                while (isalnum(peek()) || peek() == '_') advance();
                return { T_ERROR, source_code.substr(start_pos, current_pos - start_pos), start_line };
            }
        }
        std::string text = source_code.substr(start_pos, current_pos - start_pos);
        auto it = keywords.find(text);
        if (it != keywords.end()) {
            return { it->second, text, start_line };
        }
        return { T_IDENT, text, start_line };
    }

    // 2. Десятичные целые константы
    if (isdigit(c)) {
        size_t digit_count = 1;
        while (isdigit(peek())) {
            advance();
            digit_count++;
        }

        // Проверка длины (максимум 10 цифр для int)
        if (digit_count > 10) {
            return { T_ERROR, source_code.substr(start_pos, current_pos - start_pos), start_line };
        }

        char next_char = peek();
        std::string valid_followers = " \t\n\r(){};,+-*/%<>=&|!.";
        if (next_char != '\0' && valid_followers.find(next_char) == std::string::npos) {
            return { T_ERROR, source_code.substr(start_pos, current_pos - start_pos + 1), start_line };
        }

        return { T_DEC_CONST, source_code.substr(start_pos, current_pos - start_pos), start_line };
    }

    // 3. Операторы и разделители
    switch (c) {
    case '(': return { T_LPAREN, "(", start_line };
    case ')': return { T_RPAREN, ")", start_line };
    case '{': return { T_LBRACE, "{", start_line };
    case '}': return { T_RBRACE, "}", start_line };
    case ';': return { T_SEMICOLON, ";", start_line };
    case ',': return { T_COMMA, ",", start_line };
    case '+': return { T_PLUS, "+", start_line };
    case '-': return { T_MINUS, "-", start_line };
    case '*': return { T_MUL, "*", start_line };
    case '/': return { T_DIV, "/", start_line };
    case '%': return { T_MOD, "%", start_line };
    case '.': return { T_DOT, ".", start_line };

    case '|':
        if (peek() == '|') { advance(); return { T_OR, "||", start_line }; }
        return { T_ERROR, "|", start_line }; // Одиночная | недопустима
    case '&':
        if (peek() == '&') { advance(); return { T_AND, "&&", start_line }; }
        return { T_ERROR, "&", start_line }; // Одиночная & недопустима
    case '=':
        if (peek() == '=') { advance(); return { T_EQ, "==", start_line }; }
        return { T_ASSIGN, "=", start_line };
    case '!':
        if (peek() == '=') { advance(); return { T_NE, "!=", start_line }; }
        return { T_NOT, "!", start_line };
    case '<':
        if (peek() == '=') { advance(); return { T_LE, "<=", start_line }; }
        return { T_LT, "<", start_line };
    case '>':
        if (peek() == '=') { advance(); return { T_GE, ">=", start_line }; }
        return { T_GT, ">", start_line };
    }

    // 5. Ошибка
    return { T_ERROR, std::string(1, c), start_line };
}

size_t Scanner::getUK() { return current_pos; }
void Scanner::putUK(size_t pos) { current_pos = pos; }
int Scanner::getLine() { return current_line; }
void Scanner::setLine(int line) { current_line = line; }