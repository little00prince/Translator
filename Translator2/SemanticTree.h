#pragma once
#include <string>
#include <iostream>

enum class ObjectCategory {
    CAT_UNDEFINED, CAT_VARIABLE, CAT_CLASS, CAT_FIELD, CAT_METHOD, CAT_SCOPE
};

enum class DataType {
    TYPE_UNDEFINED, TYPE_INT, TYPE_BOOL, TYPE_DOUBLE, TYPE_CLASS
};

inline const char* categoryName(ObjectCategory c) {
    switch (c) {
    case ObjectCategory::CAT_VARIABLE: return "variable";
    case ObjectCategory::CAT_CLASS:    return "class";
    case ObjectCategory::CAT_FIELD:    return "field";
    case ObjectCategory::CAT_METHOD:   return "method";
    case ObjectCategory::CAT_SCOPE:    return "scope";
    default: return "undefined";
    }
}

inline const char* typeName(DataType t) {
    switch (t) {
    case DataType::TYPE_INT:    return "int";
    case DataType::TYPE_BOOL:   return "bool";
    case DataType::TYPE_DOUBLE: return "double";
    case DataType::TYPE_CLASS:  return "class";
    default: return "undefined";
    }
}

struct Symbol {
    std::string name;
    ObjectCategory category = ObjectCategory::CAT_UNDEFINED;
    DataType type = DataType::TYPE_UNDEFINED;
    Symbol* classRef = nullptr;
    Symbol* parent = nullptr;
    Symbol* child = nullptr;
    Symbol* next = nullptr;
    Symbol(const std::string& n = "", ObjectCategory cat = ObjectCategory::CAT_UNDEFINED,
        DataType t = DataType::TYPE_UNDEFINED)
        : name(n), category(cat), type(t) {}
};

class SemanticTree {
public:
    SemanticTree();
    ~SemanticTree();
    void enterScope(const std::string& scopeName = "");
    void leaveScope();
    bool declareVariable(const std::string& name, DataType type, int line);
    bool declareClass(const std::string& name, int line);
    bool declareField(const std::string& name, DataType type, int line);
    bool declareMethod(const std::string& name, DataType retType, int line);
    Symbol* findSymbol(const std::string& name);
    Symbol* findInCurrentScope(const std::string& name);
    Symbol* checkIdentifier(const std::string& name, int line);
    void printTree(std::ostream& out = std::cout) const;
    const std::string& getLastError() const { return lastError; }
    bool hasError() const { return !lastError.empty(); }
    void clearError() { lastError.clear(); }
private:
    Symbol* root;
    Symbol* current;
    std::string lastError;
    void freeTree(Symbol* node);
    void printNode(Symbol* node, int indent, std::ostream& out) const;
    void addToCurrent(Symbol* sym);
};
