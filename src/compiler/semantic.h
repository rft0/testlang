#ifndef __SEMANTIC_H__
#define __SEMANTIC_H__

#include "ast.h"
#include <map>
#include <vector>
#include <string>
#include <string_view>

struct Scope {
    std::map<std::string, bool> variables; // name -> isConst
    // We could track types here too
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer();
    bool analyze(const std::vector<std::unique_ptr<Statement>>& statements);

private:
    std::vector<Scope> scopes;
    bool hasError = false;

    void beginScope();
    void endScope();
    void declare(Token name, bool isConst);
    bool isDeclared(std::string_view name);
    void resolve(Statement* stmt);
    void resolve(Expression* expr);
    
    void visitBinaryExpr(BinaryExpr* expr);
    void visitUnaryExpr(UnaryExpr* expr);
    void visitLiteralExpr(LiteralExpr* expr);
    void visitVariableExpr(VariableExpr* expr);
    void visitAssignmentExpr(AssignmentExpr* expr);
    void visitCallExpr(CallExpr* expr);
    void visitArrayLiteralExpr(ArrayLiteralExpr* expr);
    void visitIndexExpr(IndexExpr* expr);
    void visitSetIndexExpr(SetIndexExpr* expr);
    void visitMapLiteralExpr(MapLiteralExpr* expr);
    void visitPropertyAccessExpr(PropertyAccessExpr* expr);

    
    void visitExpressionStmt(ExpressionStmt* stmt);
    void visitBlockStmt(BlockStmt* stmt);
    void visitLetStmt(LetStmt* stmt);
    void visitConstStmt(ConstStmt* stmt);
    void visitIfStmt(IfStmt* stmt);
    void visitWhileStmt(WhileStmt* stmt);
    void visitReturnStmt(ReturnStmt* stmt);
    void visitFunctionDecl(FunctionDecl* stmt);
    
    void error(Token token, const char* message);
};

#endif
