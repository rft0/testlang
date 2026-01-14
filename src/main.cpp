#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>

#include "compiler/lexer.h"
#include "compiler/parser.h"
#include "compiler/semantic.h"
#include "compiler/compiler.h"
#include "compiler/opcode.h"
#include "runtime/vm.h"
#include "runtime/stdlib.h"

void disassembleChunk(Chunk& chunk, const char* name);

std::string readFile(const char* path) {
    std::fstream file(path);
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <source_file>" << std::endl;
        return 1;
    }

    std::string source = readFile(argv[1]);
    
    // 1. Lexing
    Lexer lexer(source);
    std::vector<Token> tokens = lexer.scanTokens();
    
    // 2. Parsing
    Parser parser(tokens);
    auto statements = parser.parse();
    
    // 3. Semantic Analysis
    SemanticAnalyzer analyzer;
    if (!analyzer.analyze(statements)) {
        std::cerr << "Semantic analysis failed." << std::endl;
        return 1;
    }
    
    // 4. Compilation
    Compiler compiler;
    Chunk chunk = compiler.compile(statements);
    
    // 5. Execution
    // disassembleChunk(chunk, "Main Chunk");
    
    VM vm;
    registerStdLib(vm);
    vm.interpret(&chunk);
    
    return 0;
}

void disassembleChunk(Chunk& chunk, const char* name) {
    std::cout << "== " << name << " ==" << std::endl;
    // ... disassembly code (omitted for brevity in run)
}