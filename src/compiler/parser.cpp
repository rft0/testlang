#include "parser.h"
#include <iostream>

Parser::Parser(const std::vector<Token>& tokens) : tokens(tokens) {}

std::vector<std::unique_ptr<Statement>> Parser::parse() {
    std::vector<std::unique_ptr<Statement>> statements;
    while (!isAtEnd()) {
        statements.push_back(declaration());
    }
    return statements;
}

std::unique_ptr<Statement> Parser::declaration() {
    if (match(TokenType::TOKEN_FN)) return functionDeclaration();
    if (match(TokenType::TOKEN_LET) || match(TokenType::TOKEN_CONST)) return varDeclaration();
    
    return statement();
}

std::unique_ptr<Statement> Parser::functionDeclaration() {
    Token name = consume(TokenType::TOKEN_IDENTIFIER, "Expect function name.");
    consume(TokenType::TOKEN_LPAREN, "Expect '(' after function name.");
    
    std::vector<std::pair<Token, Token>> params;
    if (!check(TokenType::TOKEN_RPAREN)) {
        do {
            Token paramName = consume(TokenType::TOKEN_IDENTIFIER, "Expect parameter name.");
            consume(TokenType::TOKEN_COLON, "Expect ':' after parameter name.");
            Token paramType = consume(TokenType::TOKEN_IDENTIFIER, "Expect parameter type."); // Assuming types are identifiers for now
            params.push_back({paramName, paramType});
        } while (match(TokenType::TOKEN_COMMA));
    }
    consume(TokenType::TOKEN_RPAREN, "Expect ')' after parameters.");
    
    Token returnType;
    if (match(TokenType::TOKEN_ARROW)) {
        returnType = consume(TokenType::TOKEN_IDENTIFIER, "Expect return type.");
    }
    
    consume(TokenType::TOKEN_LBRACE, "Expect '{' before function body.");
    auto body = block();
    return std::make_unique<FunctionDecl>(name, params, returnType, std::move(body));
}

std::unique_ptr<Statement> Parser::varDeclaration() {
    Token keyword = previous();
    Token name = consume(TokenType::TOKEN_IDENTIFIER, "Expect variable name.");
    
    Token type;
    if (match(TokenType::TOKEN_COLON)) {
        type = consume(TokenType::TOKEN_IDENTIFIER, "Expect type annotation.");
    }
    
    std::unique_ptr<Expression> initializer = nullptr;
    if (match(TokenType::TOKEN_EQUAL)) {
        initializer = expression();
    }
    
    consume(TokenType::TOKEN_SEMICOLON, "Expect ';' after variable declaration.");
    
    if (keyword.type == TokenType::TOKEN_LET) {
        return std::make_unique<LetStmt>(name, type, std::move(initializer));
    } else {
        return std::make_unique<ConstStmt>(name, type, std::move(initializer));
    }
}

std::unique_ptr<Statement> Parser::statement() {
    if (match(TokenType::TOKEN_IF)) return ifStatement();
    if (match(TokenType::TOKEN_WHILE)) return whileStatement();
    if (match(TokenType::TOKEN_RETURN)) return returnStatement();
    if (match(TokenType::TOKEN_LBRACE)) return block(); // Correctly wrapping block in a statement if needed, or returning BlockStmt
    
    return expressionStatement();
}



std::unique_ptr<Statement> Parser::ifStatement() {
    // Optional parens
    if (check(TokenType::TOKEN_LPAREN)) consume(TokenType::TOKEN_LPAREN, "Expect '(' after 'if'.");
    std::unique_ptr<Expression> condition = expression();
    if (previous().type == TokenType::TOKEN_RPAREN) {
        // We already consumed it? No, expression() might have consumed RPAREN if it was part of expression?
        // Wait, expression usually doesn't consume unbalanced parens.
        // If user wrote `if (cond) ...` check for RPAREN
    }
    if (check(TokenType::TOKEN_RPAREN)) consume(TokenType::TOKEN_RPAREN, "Expect ')' after if condition.");

    consume(TokenType::TOKEN_LBRACE, "Expect '{' before if body.");
    std::unique_ptr<Statement> thenBranch = block();
    std::unique_ptr<Statement> elseBranch = nullptr;
    
    if (match(TokenType::TOKEN_ELSE)) {
        if (match(TokenType::TOKEN_IF)) {
            elseBranch = ifStatement();
        } else {
            consume(TokenType::TOKEN_LBRACE, "Expect '{' before else body.");
            elseBranch = block();
        }
    }
    
    return std::make_unique<IfStmt>(std::move(condition), std::move(thenBranch), std::move(elseBranch));
}

std::unique_ptr<Statement> Parser::whileStatement() {
    if (check(TokenType::TOKEN_LPAREN)) consume(TokenType::TOKEN_LPAREN, "Expect '(' after 'while'.");
    std::unique_ptr<Expression> condition = expression();
    if (check(TokenType::TOKEN_RPAREN)) consume(TokenType::TOKEN_RPAREN, "Expect ')' after while condition.");
    
    consume(TokenType::TOKEN_LBRACE, "Expect '{' before while body.");
    std::unique_ptr<Statement> body = block();
    
    return std::make_unique<WhileStmt>(std::move(condition), std::move(body));
}

std::unique_ptr<Statement> Parser::returnStatement() {
    Token keyword = previous();
    std::unique_ptr<Expression> value = nullptr;
    if (!check(TokenType::TOKEN_SEMICOLON)) {
        value = expression();
    }
    
    consume(TokenType::TOKEN_SEMICOLON, "Expect ';' after return value.");
    return std::make_unique<ReturnStmt>(keyword, std::move(value));
}

std::unique_ptr<BlockStmt> Parser::block() {
    std::vector<std::unique_ptr<Statement>> statements;
    while (!check(TokenType::TOKEN_RBRACE) && !isAtEnd()) {
        statements.push_back(declaration());
    }
    consume(TokenType::TOKEN_RBRACE, "Expect '}' after block.");
    return std::make_unique<BlockStmt>(std::move(statements));
}

std::unique_ptr<Statement> Parser::expressionStatement() {
    std::unique_ptr<Expression> expr = expression();
    consume(TokenType::TOKEN_SEMICOLON, "Expect ';' after expression.");
    return std::make_unique<ExpressionStmt>(std::move(expr));
}

std::unique_ptr<Expression> Parser::expression() {
    return assignment();
}

std::unique_ptr<Expression> Parser::assignment() {
    std::unique_ptr<Expression> expr = equality();
    
    if (match(TokenType::TOKEN_EQUAL)) {
        Token equals = previous();
        std::unique_ptr<Expression> value = assignment();
        
        if (auto varExpr = dynamic_cast<VariableExpr*>(expr.get())) {
            Token name = varExpr->name;
            return std::make_unique<AssignmentExpr>(name, std::move(value));
        } else if (auto indexExpr = dynamic_cast<IndexExpr*>(expr.get())) {
            return std::make_unique<SetIndexExpr>(std::move(indexExpr->object), std::move(indexExpr->index), std::move(value));
        }
        
        std::cerr << "Invalid assignment target." << std::endl;
    }
    
    // Compound assignment operators
    if (match({TokenType::TOKEN_PLUS_EQUAL, TokenType::TOKEN_MINUS_EQUAL, 
               TokenType::TOKEN_STAR_EQUAL, TokenType::TOKEN_SLASH_EQUAL})) {
        Token compoundOp = previous();
        std::unique_ptr<Expression> value = assignment();
        
        // Convert compound assignment to regular assignment
        // a += b  =>  a = a + b
        TokenType binaryOp;
        if (compoundOp.type == TokenType::TOKEN_PLUS_EQUAL) binaryOp = TokenType::TOKEN_PLUS;
        else if (compoundOp.type == TokenType::TOKEN_MINUS_EQUAL) binaryOp = TokenType::TOKEN_MINUS;
        else if (compoundOp.type == TokenType::TOKEN_STAR_EQUAL) binaryOp = TokenType::TOKEN_STAR;
        else binaryOp = TokenType::TOKEN_SLASH;
        
        Token syntheticOp = {binaryOp, "", compoundOp.line, compoundOp.column};
        
        if (auto varExpr = dynamic_cast<VariableExpr*>(expr.get())) {
            Token name = varExpr->name;
            auto leftCopy = std::make_unique<VariableExpr>(name);
            auto binaryExpr = std::make_unique<BinaryExpr>(std::move(leftCopy), syntheticOp, std::move(value));
            return std::make_unique<AssignmentExpr>(name, std::move(binaryExpr));
        } else if (auto indexExpr = dynamic_cast<IndexExpr*>(expr.get())) {
            // For a[i] += b  =>  a[i] = a[i] + b
            // Need to copy object and index expressions
            // This is tricky since we don't have a copy method. Let me create new IndexExpr.
            // Actually we can't easily copy unique_ptrs, so let's handle this case specially.
            std::cerr << "Compound assignment for array/map indexing not yet supported." << std::endl;
        }
        
        std::cerr << "Invalid compound assignment target." << std::endl;
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::equality() {
    return logicalOr();
}

std::unique_ptr<Expression> Parser::logicalOr() {
    std::unique_ptr<Expression> expr = logicalAnd();
    
    while (match(TokenType::TOKEN_OR_OR)) {
        Token op = previous();
        std::unique_ptr<Expression> right = logicalAnd();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::logicalAnd() {
    std::unique_ptr<Expression> expr = bitwiseOr();
    
    while (match(TokenType::TOKEN_AND_AND)) {
        Token op = previous();
        std::unique_ptr<Expression> right = bitwiseOr();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::bitwiseOr() {
    std::unique_ptr<Expression> expr = bitwiseXor();
    
    while (match(TokenType::TOKEN_PIPE)) {
        Token op = previous();
        std::unique_ptr<Expression> right = bitwiseXor();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::bitwiseXor() {
    std::unique_ptr<Expression> expr = bitwiseAnd();
    
    while (match(TokenType::TOKEN_CARET)) {
        Token op = previous();
        std::unique_ptr<Expression> right = bitwiseAnd();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::bitwiseAnd() {
    std::unique_ptr<Expression> expr = equalityComparison();
    
    while (match(TokenType::TOKEN_AMPERSAND)) {
        Token op = previous();
        std::unique_ptr<Expression> right = equalityComparison();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::equalityComparison() {
    std::unique_ptr<Expression> expr = comparison();
    
    while (match({TokenType::TOKEN_BANG_EQUAL, TokenType::TOKEN_EQUAL_EQUAL})) {
        Token op = previous();
        std::unique_ptr<Expression> right = comparison();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expression> Parser::comparison() {
    std::unique_ptr<Expression> expr = shift();
    
    while (match({TokenType::TOKEN_GREATER, TokenType::TOKEN_GREATER_EQUAL, TokenType::TOKEN_LESS, TokenType::TOKEN_LESS_EQUAL})) {
        Token op = previous();
        std::unique_ptr<Expression> right = shift();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expression> Parser::shift() {
    std::unique_ptr<Expression> expr = term();
    
    while (match({TokenType::TOKEN_LSHIFT, TokenType::TOKEN_RSHIFT})) {
        Token op = previous();
        std::unique_ptr<Expression> right = term();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expression> Parser::term() {
    std::unique_ptr<Expression> expr = factor();
    
    while (match({TokenType::TOKEN_MINUS, TokenType::TOKEN_PLUS})) {
        Token op = previous();
        std::unique_ptr<Expression> right = factor();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expression> Parser::factor() {
    std::unique_ptr<Expression> expr = unary();
    
    while (match({TokenType::TOKEN_SLASH, TokenType::TOKEN_STAR})) {
        Token op = previous();
        std::unique_ptr<Expression> right = unary();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expression> Parser::unary() {
    if (match({TokenType::TOKEN_BANG, TokenType::TOKEN_MINUS, TokenType::TOKEN_TILDE})) { // !, -, ~
        Token op = previous();
        std::unique_ptr<Expression> right = unary();
        return std::make_unique<UnaryExpr>(op, std::move(right));
    }
    return call();
}

std::unique_ptr<Expression> Parser::call() {
    std::unique_ptr<Expression> expr = primary();
    
    while (true) {
        if (match(TokenType::TOKEN_LPAREN)) {
            expr = finishCall(std::move(expr));
        } else if (match(TokenType::TOKEN_LBRACKET)) {
            expr = finishIndex(std::move(expr));
        } else if (match(TokenType::TOKEN_DOT)) {
            Token name = consume(TokenType::TOKEN_IDENTIFIER, "Expect property name after '.'.");
            expr = std::make_unique<PropertyAccessExpr>(std::move(expr), name);
        } else {
            break;
        }
    }
    return expr;
}

std::unique_ptr<Expression> Parser::finishIndex(std::unique_ptr<Expression> callee) {
    std::unique_ptr<Expression> index = expression();
    consume(TokenType::TOKEN_RBRACKET, "Expect ']' after index.");
    // Assignment check handles if this is target?
    // In parser::assignment(), it checks if expr is index expr?
    // Actually current assignment logic only supports VariableExpr target.
    // I need to update assignment() logic to support IndexExpr as lvalue.
    return std::make_unique<IndexExpr>(std::move(callee), std::move(index));
}

std::unique_ptr<Expression> Parser::finishCall(std::unique_ptr<Expression> callee) {
    std::vector<std::unique_ptr<Expression>> arguments;
    if (!check(TokenType::TOKEN_RPAREN)) {
        do {
            arguments.push_back(expression());
        } while (match(TokenType::TOKEN_COMMA));
    }
    consume(TokenType::TOKEN_RPAREN, "Expect ')' after arguments.");
    return std::make_unique<CallExpr>(std::move(callee), std::move(arguments));
}

std::unique_ptr<Expression> Parser::primary() {
    if (match(TokenType::TOKEN_NUMBER) || match(TokenType::TOKEN_STRING) || 
        match(TokenType::TOKEN_TRUE) || match(TokenType::TOKEN_FALSE) || match(TokenType::TOKEN_NIL)) {
        return std::make_unique<LiteralExpr>(previous());
    }
    
    if (match(TokenType::TOKEN_IDENTIFIER)) {
        return std::make_unique<VariableExpr>(previous());
    }
    
    if (match(TokenType::TOKEN_LBRACKET)) {
        std::vector<std::unique_ptr<Expression>> elements;
        if (!check(TokenType::TOKEN_RBRACKET)) {
             do {
                 elements.push_back(expression());
             } while (match(TokenType::TOKEN_COMMA));
        }
        consume(TokenType::TOKEN_RBRACKET, "Expect ']' after array elements.");
        return std::make_unique<ArrayLiteralExpr>(std::move(elements));
    }

    if (match(TokenType::TOKEN_LBRACE)) {
        std::vector<std::pair<std::unique_ptr<Expression>, std::unique_ptr<Expression>>> entries;
        if (!check(TokenType::TOKEN_RBRACE)) {
            do {
                std::unique_ptr<Expression> key = expression();
                consume(TokenType::TOKEN_COLON, "Expect ':' after map key.");
                std::unique_ptr<Expression> value = expression();
                entries.push_back({std::move(key), std::move(value)});
            } while (match(TokenType::TOKEN_COMMA));
        }
        consume(TokenType::TOKEN_RBRACE, "Expect '}' after map entries.");
        return std::make_unique<MapLiteralExpr>(std::move(entries));
    }

    if (match(TokenType::TOKEN_LPAREN)) {
        std::unique_ptr<Expression> expr = expression();
        consume(TokenType::TOKEN_RPAREN, "Expect ')' after expression.");
        return expr;
    }
    
    // Error handling?
    std::cerr << "Expect expression at line " << peek().line << std::endl;
    return nullptr;
}

// Helpers
bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::match(const std::vector<TokenType>& types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

bool Parser::check(TokenType type) {
    if (isAtEnd()) return false;
    return peek().type == type;
}

Token Parser::advance() {
    if (!isAtEnd()) current++;
    return previous();
}

bool Parser::isAtEnd() {
    return peek().type == TokenType::TOKEN_EOF;
}

Token Parser::peek() {
    return tokens[current];
}

Token Parser::previous() {
    return tokens[current - 1];
}

Token Parser::consume(TokenType type, const char* message) {
    if (check(type)) return advance();
    std::cerr << message << " at line " << peek().line << std::endl;
    // Simple error recovery: panic
    throw std::runtime_error(message);
}
