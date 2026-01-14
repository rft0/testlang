#ifndef __PARSER_H__
#define __PARSER_H__

#include "token.h"
#include "ast.h"
#include <vector>
#include <memory>

class Parser {
public:
    Parser(const std::vector<Token>& tokens);
    std::vector<std::unique_ptr<Statement>> parse();

private:
    const std::vector<Token>& tokens;
    int current = 0;

    // Helper methods
    bool match(TokenType type);
    bool match(const std::vector<TokenType>& types);
    bool check(TokenType type);
    Token advance();
    bool isAtEnd();
    Token peek();
    Token previous();
    Token consume(TokenType type, const char* message);

    // Parsing methods
    std::unique_ptr<Statement> declaration();
    std::unique_ptr<Statement> functionDeclaration();
    std::unique_ptr<Statement> varDeclaration();
    std::unique_ptr<Statement> statement();
    std::unique_ptr<Statement> ifStatement();
    std::unique_ptr<Statement> whileStatement();
    std::unique_ptr<Statement> returnStatement();
    std::unique_ptr<BlockStmt> block();
    std::unique_ptr<Statement> expressionStatement();

    std::unique_ptr<Expression> expression(); // Now handles assignment
    std::unique_ptr<Expression> assignment();
    std::unique_ptr<Expression> equality();
    std::unique_ptr<Expression> logicalOr();
    std::unique_ptr<Expression> logicalAnd();
    std::unique_ptr<Expression> bitwiseOr();
    std::unique_ptr<Expression> bitwiseXor();
    std::unique_ptr<Expression> bitwiseAnd();
    std::unique_ptr<Expression> equalityComparison();
    std::unique_ptr<Expression> comparison();
    std::unique_ptr<Expression> shift();
    std::unique_ptr<Expression> term();
    std::unique_ptr<Expression> factor();
    std::unique_ptr<Expression> unary();
    std::unique_ptr<Expression> call();
    std::unique_ptr<Expression> primary();
    std::unique_ptr<Expression> finishCall(std::unique_ptr<Expression> callee);
    std::unique_ptr<Expression> finishIndex(std::unique_ptr<Expression> callee);
};

#endif
