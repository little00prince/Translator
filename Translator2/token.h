#pragma once
#include <string>

enum TokenType {
    T_EOF, T_ERROR,
    T_IDENT, T_DEC_CONST,
    T_CLASS, T_INT, T_BOOL, T_DOUBLE, T_IF, T_ELSE, T_TRUE, T_FALSE,
    T_LPAREN, T_RPAREN, T_LBRACE, T_RBRACE, T_SEMICOLON, T_COMMA, T_DOT,
    T_PLUS, T_MINUS, T_MUL, T_DIV, T_MOD,
    T_ASSIGN, T_EQ, T_NE, T_LT, T_LE, T_GT, T_GE,
    T_AND, T_OR, T_NOT
};

struct Token {
    TokenType type;
    std::string text;
    int line;
};
