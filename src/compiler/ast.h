#ifndef __AST_H__
#define __AST_H__

#include "token.h"
#include <memory>
#include <vector>
#include <string>

// Forward declarations
struct Expression;
struct Statement;

struct ASTNode {
    virtual ~ASTNode() = default;
};

// Expressions
struct Expression : ASTNode {
    virtual ~Expression() = default;
};

struct BinaryExpr : Expression {
    std::unique_ptr<Expression> left;
    Token op;
    std::unique_ptr<Expression> right;
    
    BinaryExpr(std::unique_ptr<Expression> l, Token o, std::unique_ptr<Expression> r)
        : left(std::move(l)), op(o), right(std::move(r)) {}
};

struct UnaryExpr : Expression {
    Token op;
    std::unique_ptr<Expression> right;
    
    UnaryExpr(Token o, std::unique_ptr<Expression> r)
        : op(o), right(std::move(r)) {}
};

struct LiteralExpr : Expression {
    Token value;
    LiteralExpr(Token v) : value(v) {}
};

struct VariableExpr : Expression {
    Token name;
    VariableExpr(Token n) : name(n) {}
};

struct AssignmentExpr : Expression {
    Token name;
    std::unique_ptr<Expression> value;
    
    AssignmentExpr(Token n, std::unique_ptr<Expression> v)
        : name(n), value(std::move(v)) {}
};

struct CallExpr : Expression {
    std::unique_ptr<Expression> callee;
    std::vector<std::unique_ptr<Expression>> arguments;
    
    CallExpr(std::unique_ptr<Expression> c, std::vector<std::unique_ptr<Expression>> args)
        : callee(std::move(c)), arguments(std::move(args)) {}
};

struct PropertyAccessExpr : Expression {
    std::unique_ptr<Expression> object;
    Token property;
    
    PropertyAccessExpr(std::unique_ptr<Expression> obj, Token prop)
        : object(std::move(obj)), property(prop) {}
};

struct ArrayLiteralExpr : Expression {
    std::vector<std::unique_ptr<Expression>> elements;
    ArrayLiteralExpr(std::vector<std::unique_ptr<Expression>> elements) : elements(std::move(elements)) {}
};

struct IndexExpr : Expression {
    std::unique_ptr<Expression> object;
    std::unique_ptr<Expression> index;
    IndexExpr(std::unique_ptr<Expression> object, std::unique_ptr<Expression> index)
        : object(std::move(object)), index(std::move(index)) {}
};

struct SetIndexExpr : Expression {
    std::unique_ptr<Expression> object;
    std::unique_ptr<Expression> index;
    std::unique_ptr<Expression> value;
    SetIndexExpr(std::unique_ptr<Expression> object, std::unique_ptr<Expression> index, std::unique_ptr<Expression> value)
        : object(std::move(object)), index(std::move(index)), value(std::move(value)) {}
};

struct MapLiteralExpr : Expression {
    std::vector<std::pair<std::unique_ptr<Expression>, std::unique_ptr<Expression>>> entries;
    MapLiteralExpr(std::vector<std::pair<std::unique_ptr<Expression>, std::unique_ptr<Expression>>> entries)
        : entries(std::move(entries)) {}
};


// Statements
struct Statement : ASTNode {
    virtual ~Statement() = default;
};

struct ExpressionStmt : Statement {
    std::unique_ptr<Expression> expression;
    ExpressionStmt(std::unique_ptr<Expression> expr) : expression(std::move(expr)) {}
};

struct BlockStmt : Statement {
    std::vector<std::unique_ptr<Statement>> statements;
    BlockStmt(std::vector<std::unique_ptr<Statement>> stmts) : statements(std::move(stmts)) {}
};

struct LetStmt : Statement {
    Token name;
    Token type;
    std::unique_ptr<Expression> initializer;
    
    LetStmt(Token n, Token t, std::unique_ptr<Expression> init)
        : name(n), type(t), initializer(std::move(init)) {}
};

struct ConstStmt : Statement {
    Token name;
    Token type;
    std::unique_ptr<Expression> initializer;
    
    ConstStmt(Token n, Token t, std::unique_ptr<Expression> init)
        : name(n), type(t), initializer(std::move(init)) {}
};

struct IfStmt : Statement {
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Statement> thenBranch;
    std::unique_ptr<Statement> elseBranch;
    
    IfStmt(std::unique_ptr<Expression> cond, std::unique_ptr<Statement> thenB, std::unique_ptr<Statement> elseB)
        : condition(std::move(cond)), thenBranch(std::move(thenB)), elseBranch(std::move(elseB)) {}
};

struct WhileStmt : Statement {
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Statement> body;
    
    WhileStmt(std::unique_ptr<Expression> cond, std::unique_ptr<Statement> b)
        : condition(std::move(cond)), body(std::move(b)) {}
};

struct ReturnStmt : Statement {
    Token keyword;
    std::unique_ptr<Expression> value;
    
    ReturnStmt(Token kw, std::unique_ptr<Expression> val)
        : keyword(kw), value(std::move(val)) {}
};

struct FunctionDecl : Statement {
    Token name;
    std::vector<std::pair<Token, Token>> params;
    Token returnType;
    std::unique_ptr<BlockStmt> body;
    
    FunctionDecl(Token n, std::vector<std::pair<Token, Token>> p, Token rt, std::unique_ptr<BlockStmt> b)
        : name(n), params(std::move(p)), returnType(rt), body(std::move(b)) {}
};

#endif
