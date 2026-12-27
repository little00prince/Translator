#pragma once
#include "scanner.h"
#include "SemanticTree.h"
#include <ostream>
#include <string>

class Parser {
public:
    Parser(Scanner& sc, std::ostream& o, std::ostream& l);
    bool parseProgram();
    SemanticTree& getTree() { return tree; }

private:
    Scanner& scanner;
    std::ostream& out;
    std::ostream& log;
    Token cur;
    Token pending;
    bool hasPending = false;
    bool failed = false;
    SemanticTree tree;

    Token peek();
    void nextToken();
    void trace(const std::string& name);
    bool match(TokenType t, const std::string& expected);
    void error(const std::string& expected);
    void semError();

    bool parseProgram_impl();
    void parseDescriptions();
    void parseDescription();
    void parseMain();
    void parseData();
    void parseClass();
    void parseMember();
    void parseCompound();
    void parseStatement();
    void parseIf();
    void parseExpression();
    void parsePrimary();
    void parseConst();

    DataType tokenToDataType(TokenType t);
};
