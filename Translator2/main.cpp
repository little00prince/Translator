#include <iostream>
#include <fstream>
#include <sstream>
#include "scanner.h"
#include "parser.h"
#include <windows.h>

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    std::string inputFile = "input.txt";
    if (argc > 1) inputFile = argv[1];

    std::ifstream file(inputFile);
    if (!file.is_open()) {
        std::cerr << "Ошибка: файл не найден " << inputFile << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    std::ofstream log("log.txt");
    Scanner scanner(source);
    Parser parser(scanner, std::cout, log);

    bool ok = parser.parseProgram();
    if (ok) {
        parser.getTree().printTree(std::cout);
        parser.getTree().printTree(log);
        std::cout << "Семантический анализ завершён успешно." << std::endl;
        log << "Семантический анализ завершён успешно." << std::endl;
    }
    else {
        std::cout << "Анализ завершён с ошибкой." << std::endl;
        log << "Анализ завершён с ошибкой." << std::endl;
    }

    return ok ? 0 : 1;
}
