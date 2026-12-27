#include "SemanticTree.h"
#include <sstream>

SemanticTree::SemanticTree() {
    root = new Symbol("global", ObjectCategory::CAT_SCOPE);
    current = root;
}
SemanticTree::~SemanticTree() { freeTree(root); }
void SemanticTree::freeTree(Symbol* node) {
    if (!node) return;
    freeTree(node->child);
    freeTree(node->next);
    delete node;
}
void SemanticTree::enterScope(const std::string& scopeName) {
    Symbol* scope = new Symbol(scopeName.empty() ? "[Scope]" : scopeName, ObjectCategory::CAT_SCOPE);
    scope->parent = current;
    if (!current->child) current->child = scope;
    else {
        Symbol* s = current->child;
        while (s->next) s = s->next;
        s->next = scope;
    }
    current = scope;
}
void SemanticTree::leaveScope() {
    if (current && current->parent) current = current->parent;
}
void SemanticTree::addToCurrent(Symbol* sym) {
    sym->parent = current;
    if (!current->child) current->child = sym;
    else {
        Symbol* s = current->child;
        while (s->next) s = s->next;
        s->next = sym;
    }
}
Symbol* SemanticTree::findInCurrentScope(const std::string& name) {
    for (Symbol* s = current->child; s; s = s->next)
        if (s->name == name && s->category != ObjectCategory::CAT_SCOPE) return s;
    return nullptr;
}
Symbol* SemanticTree::findSymbol(const std::string& name) {
    for (Symbol* scope = current; scope; scope = scope->parent)
        for (Symbol* s = scope->child; s; s = s->next)
            if (s->name == name && s->category != ObjectCategory::CAT_SCOPE) return s;
    return nullptr;
}
bool SemanticTree::declareVariable(const std::string& name, DataType type, int line) {
    if (findInCurrentScope(name)) {
        std::ostringstream oss;
        oss << "Семантическая ошибка [" << line << "]: повторное объявление идентификатора '" << name << "'";
        lastError = oss.str();
        return false;
    }
    addToCurrent(new Symbol(name, ObjectCategory::CAT_VARIABLE, type));
    return true;
}
bool SemanticTree::declareClass(const std::string& name, int line) {
    if (findInCurrentScope(name)) {
        std::ostringstream oss;
        oss << "Семантическая ошибка [" << line << "]: повторное объявление класса '" << name << "'";
        lastError = oss.str();
        return false;
    }
    addToCurrent(new Symbol(name, ObjectCategory::CAT_CLASS, DataType::TYPE_CLASS));
    enterScope(name + " members");
    return true;
}
bool SemanticTree::declareField(const std::string& name, DataType type, int line) {
    if (findInCurrentScope(name)) {
        std::ostringstream oss;
        oss << "Семантическая ошибка [" << line << "]: повторное объявление поля '" << name << "'";
        lastError = oss.str();
        return false;
    }
    addToCurrent(new Symbol(name, ObjectCategory::CAT_FIELD, type));
    return true;
}
bool SemanticTree::declareMethod(const std::string& name, DataType retType, int line) {
    if (findInCurrentScope(name)) {
        std::ostringstream oss;
        oss << "Семантическая ошибка [" << line << "]: повторное объявление метода '" << name << "'";
        lastError = oss.str();
        return false;
    }
    addToCurrent(new Symbol(name, ObjectCategory::CAT_METHOD, retType));
    enterScope(name + " body");
    return true;
}
Symbol* SemanticTree::checkIdentifier(const std::string& name, int line) {
    Symbol* s = findSymbol(name);
    if (!s) {
        std::ostringstream oss;
        oss << "Семантическая ошибка [" << line << "]: необъявленный идентификатор '" << name << "'";
        lastError = oss.str();
        return nullptr;
    }
    return s;
}
void SemanticTree::printNode(Symbol* node, int indent, std::ostream& out) const {
    if (!node) return;
    std::string pad(indent * 2, ' ');
    if (node->category == ObjectCategory::CAT_SCOPE)
        out << pad << node->name << "\n";
    else
        out << pad << node->name << " (" << categoryName(node->category)
        << ", " << typeName(node->type) << ")\n";
    for (Symbol* c = node->child; c; c = c->next)
        printNode(c, indent + 1, out);
}
void SemanticTree::printTree(std::ostream& out) const {
    out << "--- Semantic Tree ---\n";
    printNode(root, 0, out);
    out << "---------------------\n";
}
