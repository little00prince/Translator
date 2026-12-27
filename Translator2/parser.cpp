#include "parser.h"
#include <iostream>

Parser::Parser(Scanner& sc, std::ostream& o, std::ostream& l)
    : scanner(sc), out(o), log(l) {
    nextToken();
}

Token Parser::peek() {
    if (!hasPending) { pending = scanner.getNextToken(); hasPending = true; }
    return pending;
}

void Parser::nextToken() {
    if (hasPending) { cur = pending; hasPending = false; }
    else cur = scanner.getNextToken();
}

void Parser::trace(const std::string& name) {
    (void)name;
}

bool Parser::match(TokenType t, const std::string& expected) {
    if (cur.type == t) { nextToken(); return true; }
    error(expected); return false;
}

void Parser::error(const std::string& expected) {
    if (!failed) {
        failed = true;
        std::string msg = "Синтаксическая ошибка [" + std::to_string(cur.line) + "]: " +
            "Ожидалось: " + expected + ". Получено: '" + cur.text + "'.";
        out << msg << std::endl;
        log << msg << std::endl;
    }
}

void Parser::semError() {
    if (!failed && tree.hasError()) {
        failed = true;
        out << tree.getLastError() << std::endl;
        log << tree.getLastError() << std::endl;
    }
}

DataType Parser::tokenToDataType(TokenType t) {
    if (t == T_INT) return DataType::TYPE_INT;
    if (t == T_BOOL) return DataType::TYPE_BOOL;
    if (t == T_DOUBLE) return DataType::TYPE_DOUBLE;
    return DataType::TYPE_UNDEFINED;
}

bool Parser::parseProgram() {
    trace("Программа");
    parseDescriptions();
    parseMain();
    parseDescriptions();
    if (!failed && cur.type != T_EOF) error("конец файла");
    return !failed;
}

void Parser::parseDescriptions() {
    while (!failed) {
        if (cur.type == T_INT) {
            Token t = peek();
            if (t.type == T_IDENT && t.text == "main") break;
        }
        if (cur.type == T_INT || cur.type == T_BOOL ||
            cur.type == T_DOUBLE || cur.type == T_CLASS ||
            cur.type == T_IDENT) {
            parseDescription();
        }
        else break;
    }
}

void Parser::parseDescription() {
    trace("Описание");
    if (cur.type == T_CLASS) parseClass();
    else parseData();
}

void Parser::parseMain() {
    trace("Главная функция");
    match(T_INT, "'int'");
    match(T_IDENT, "'main'");
    match(T_LPAREN, "'('");
    match(T_RPAREN, "')'");
    parseCompound();
}

void Parser::parseData() {
    trace("Описание данных");
    DataType dtype = DataType::TYPE_UNDEFINED;

    if (cur.type == T_IDENT) {
        // named type (class name)
        Symbol* s = tree.findSymbol(cur.text);
        if (!s || s->category != ObjectCategory::CAT_CLASS) {
            // still consume; semantic error if class not found
            if (!tree.checkIdentifier(cur.text, cur.line)) { semError(); return; }
        }
        dtype = DataType::TYPE_CLASS;
        nextToken();
    }
    else {
        trace("Тип");
        if (cur.type == T_INT || cur.type == T_BOOL || cur.type == T_DOUBLE) {
            dtype = tokenToDataType(cur.type);
            nextToken();
        }
        else { error("тип"); return; }
    }

    do {
        if (cur.type != T_IDENT) { match(T_IDENT, "идентификатор"); return; }
        std::string name = cur.text;
        int ln = cur.line;
        nextToken();
        if (!tree.declareVariable(name, dtype, ln)) { semError(); return; }
        if (cur.type == T_ASSIGN) { nextToken(); parseExpression(); }
    } while (!failed && cur.type == T_COMMA && (nextToken(), true));

    match(T_SEMICOLON, "';'");
}

void Parser::parseClass() {
    trace("Класс");
    match(T_CLASS, "'class'");
    if (cur.type != T_IDENT) { match(T_IDENT, "идентификатор"); return; }
    std::string cname = cur.text;
    int ln = cur.line;
    nextToken();
    if (!tree.declareClass(cname, ln)) { semError(); return; }
    // declareClass already entered members scope
    match(T_LBRACE, "'{'");
    while (!failed && (cur.type == T_INT || cur.type == T_BOOL ||
        cur.type == T_DOUBLE || cur.type == T_IDENT)) {
        parseMember();
    }
    match(T_RBRACE, "'}'");
    match(T_SEMICOLON, "';'");
    tree.leaveScope(); // leave class members
}

void Parser::parseMember() {
    trace("Член класса");
    DataType dtype = DataType::TYPE_UNDEFINED;
    if (cur.type == T_IDENT) {
        nextToken();
        dtype = DataType::TYPE_CLASS;
    }
    else if (cur.type == T_INT || cur.type == T_BOOL || cur.type == T_DOUBLE) {
        dtype = tokenToDataType(cur.type);
        nextToken();
    }
    else { error("тип"); return; }

    if (cur.type != T_IDENT) { match(T_IDENT, "идентификатор"); return; }
    std::string mname = cur.text;
    int mln = cur.line;
    nextToken();

    if (cur.type == T_LPAREN) {
        trace("Метод");
        match(T_LPAREN, "'('");
        match(T_RPAREN, "')'");
        if (!tree.declareMethod(mname, dtype, mln)) { semError(); return; }
        // declareMethod entered method body scope
        parseCompound();
        tree.leaveScope(); // leave method body
    }
    else {
        match(T_SEMICOLON, "';'");
        if (!tree.declareField(mname, dtype, mln)) { semError(); return; }
    }
}

void Parser::parseCompound() {
    trace("Составной оператор");
    match(T_LBRACE, "'{'");
    tree.enterScope();
    while (!failed) {
        if (cur.type == T_INT || cur.type == T_BOOL || cur.type == T_DOUBLE) {
            parseData();
        }
        else if (cur.type == T_IDENT) {
            Token t = peek();
            if (t.type == T_IDENT) parseData();   // MyClass obj;
            else parseStatement();
        }
        else if (cur.type == T_SEMICOLON || cur.type == T_LBRACE || cur.type == T_IF) {
            parseStatement();
        }
        else break;
    }
    match(T_RBRACE, "'}'");
    tree.leaveScope();
}

void Parser::parseStatement() {
    trace("Оператор");
    if (cur.type == T_SEMICOLON) { nextToken(); return; }
    if (cur.type == T_LBRACE) { parseCompound(); return; }
    if (cur.type == T_IF) { parseIf(); return; }
    if (cur.type == T_IDENT) {
        std::string name = cur.text;
        int ln = cur.line;
        nextToken();
        if (cur.type == T_DOT) {
            trace("Вызов метода");
            // check object declared
            if (!tree.checkIdentifier(name, ln)) { semError(); return; }
            match(T_DOT, "'.'");
            match(T_IDENT, "идентификатор");
            match(T_LPAREN, "'('");
            match(T_RPAREN, "')'");
            match(T_SEMICOLON, "';'");
            return;
        }
        if (cur.type == T_ASSIGN) {
            if (!tree.checkIdentifier(name, ln)) { semError(); return; }
            nextToken();
            parseExpression();
            match(T_SEMICOLON, "';'");
            return;
        }
        error("'=' или вызов метода");
        return;
    }
    error("оператор");
}

void Parser::parseIf() {
    trace("Оператор if");
    match(T_IF, "'if'");
    match(T_LPAREN, "'('");
    parseExpression();
    match(T_RPAREN, "')'");
    parseStatement();
    if (cur.type == T_ELSE) { nextToken(); parseStatement(); }
}

void Parser::parseExpression() {
    trace("Выражение");
    parsePrimary();
    while (!failed) {
        if (cur.type == T_OR || cur.type == T_AND || cur.type == T_EQ || cur.type == T_NE ||
            cur.type == T_LT || cur.type == T_LE || cur.type == T_GT || cur.type == T_GE ||
            cur.type == T_PLUS || cur.type == T_MINUS || cur.type == T_MUL ||
            cur.type == T_DIV || cur.type == T_MOD) {
            nextToken();
            parsePrimary();
        }
        else break;
    }
}

void Parser::parsePrimary() {
    if (cur.type == T_PLUS || cur.type == T_MINUS || cur.type == T_NOT) {
        nextToken(); parsePrimary(); return;
    }
    if (cur.type == T_LPAREN) {
        nextToken(); parseExpression(); match(T_RPAREN, "')'"); return;
    }
    if (cur.type == T_IDENT) {
        std::string name = cur.text;
        int ln = cur.line;
        nextToken();
        if (cur.type == T_DOT) {
            trace("Вызов метода");
            if (!tree.checkIdentifier(name, ln)) { semError(); return; }
            match(T_DOT, "'.'");
            match(T_IDENT, "идентификатор");
            match(T_LPAREN, "'('");
            match(T_RPAREN, "')'");
        }
        else {
            if (!tree.checkIdentifier(name, ln)) { semError(); return; }
        }
        return;
    }
    if (cur.type == T_DEC_CONST || cur.type == T_TRUE || cur.type == T_FALSE) {
        parseConst(); return;
    }
    error("выражение");
}

void Parser::parseConst() {
    trace("Константа");
    nextToken();
}
