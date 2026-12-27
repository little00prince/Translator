#pragma once
#include "token.h"
#include <string>
#include <map>

const size_t MAX_LEX_LENGTH = 32;

class Scanner {
public:
    explicit Scanner(const std::string& source);
    Token getNextToken();
    size_t getUK();
    void putUK(size_t pos);
    int getLine();
    void setLine(int line);

private:
    std::string source_code;
    size_t current_pos;
    int current_line;
    std::map<std::string, TokenType> keywords;

    char peek();
    char advance();
    void skipWhitespaceAndComments();
};
