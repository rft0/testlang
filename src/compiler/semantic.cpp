#include "semantic.h"
#include <iostream>

SemanticAnalyzer::SemanticAnalyzer() {}

bool SemanticAnalyzer::analyze(const std::vector<std::unique_ptr<Statement>>& statements) {
    beginScope(); // Global scope
    auto& globals = scopes.back().variables;
    globals["print"] = true;
    globals["read_file"] = true;
    globals["int"] = true;
    globals["str"] = true;
    for (const auto& stmt : statements) {
        resolve(stmt.get());
    }
    endScope();
    return !hasError;
}

void SemanticAnalyzer::beginScope() {
    scopes.push_back(Scope());
}

void SemanticAnalyzer::endScope() {
    scopes.pop_back();
}

void SemanticAnalyzer::declare(Token name, bool isConst) {
    if (scopes.empty()) return;
    Scope& scope = scopes.back();
    std::string strName(name.lexeme);
    
    if (scope.variables.count(strName)) {
        error(name, "Variable already declared in this scope.");
        return;
    }
    scope.variables[strName] = isConst;
}

bool SemanticAnalyzer::isDeclared(std::string_view name) {
    std::string strName(name);
    for (int i = scopes.size() - 1; i >= 0; i--) {
        if (scopes[i].variables.count(strName)) {
            return true;
        }
    }
    return false;
}

void SemanticAnalyzer::error(Token token, const char* message) {
    std::cerr << "Error at line " << token.line << ": " << message << std::endl;
    hasError = true;
}

void SemanticAnalyzer::resolve(Statement* stmt) {
    if (!stmt) return;
    
    if (auto s = dynamic_cast<ExpressionStmt*>(stmt)) visitExpressionStmt(s);
    else if (auto s = dynamic_cast<BlockStmt*>(stmt)) visitBlockStmt(s);
    else if (auto s = dynamic_cast<LetStmt*>(stmt)) visitLetStmt(s);
    else if (auto s = dynamic_cast<ConstStmt*>(stmt)) visitConstStmt(s);
    else if (auto s = dynamic_cast<IfStmt*>(stmt)) visitIfStmt(s);
    else if (auto s = dynamic_cast<WhileStmt*>(stmt)) visitWhileStmt(s);
    else if (auto s = dynamic_cast<ReturnStmt*>(stmt)) visitReturnStmt(s);
    else if (auto s = dynamic_cast<FunctionDecl*>(stmt)) visitFunctionDecl(s);
}

void SemanticAnalyzer::resolve(Expression* expr) {
    if (!expr) return;

    if (auto e = dynamic_cast<BinaryExpr*>(expr)) visitBinaryExpr(e);
    else if (auto e = dynamic_cast<UnaryExpr*>(expr)) visitUnaryExpr(e);
    else if (auto e = dynamic_cast<LiteralExpr*>(expr)) visitLiteralExpr(e);
    else if (auto e = dynamic_cast<VariableExpr*>(expr)) visitVariableExpr(e);
    else if (auto e = dynamic_cast<AssignmentExpr*>(expr)) visitAssignmentExpr(e);
    else if (auto e = dynamic_cast<CallExpr*>(expr)) visitCallExpr(e);
    else if (auto e = dynamic_cast<ArrayLiteralExpr*>(expr)) visitArrayLiteralExpr(e);
    else if (auto e = dynamic_cast<IndexExpr*>(expr)) visitIndexExpr(e);
    else if (auto e = dynamic_cast<SetIndexExpr*>(expr)) visitSetIndexExpr(e);
    else if (auto e = dynamic_cast<MapLiteralExpr*>(expr)) visitMapLiteralExpr(e);
}

void SemanticAnalyzer::visitArrayLiteralExpr(ArrayLiteralExpr* expr) {
    for (auto& element : expr->elements) {
        resolve(element.get());
    }
}

void SemanticAnalyzer::visitIndexExpr(IndexExpr* expr) {
    resolve(expr->object.get());
    resolve(expr->index.get());
}

void SemanticAnalyzer::visitSetIndexExpr(SetIndexExpr* expr) {
    resolve(expr->object.get());
    resolve(expr->index.get());
    resolve(expr->value.get());
}

void SemanticAnalyzer::visitMapLiteralExpr(MapLiteralExpr* expr) {
    for (auto& entry : expr->entries) {
        resolve(entry.first.get());
        resolve(entry.second.get());
    }
}

void SemanticAnalyzer::visitPropertyAccessExpr(PropertyAccessExpr* expr) {
    resolve(expr->object.get());
    // Property name doesn't need resolution - it's just a string
}

void SemanticAnalyzer::visitAssignmentExpr(AssignmentExpr* expr) {
    if (!isDeclared(expr->name.lexeme)) {
        error(expr->name, "Undefined variable.");
    }
    
    // Check const correctness
    std::string strName(expr->name.lexeme);
    // Find scope
    for (int i = scopes.size() - 1; i >= 0; i--) {
        if (scopes[i].variables.count(strName)) {
            if (scopes[i].variables[strName]) { // isConst
                error(expr->name, "Cannot assign to constant.");
            }
            break;
        }
    }
    
    resolve(expr->value.get());
}

void SemanticAnalyzer::visitBinaryExpr(BinaryExpr* expr) {
    resolve(expr->left.get());
    resolve(expr->right.get());
}

void SemanticAnalyzer::visitUnaryExpr(UnaryExpr* expr) {
    resolve(expr->right.get());
}

void SemanticAnalyzer::visitLiteralExpr(LiteralExpr* expr) {
    // No semantic checks for literals
}

void SemanticAnalyzer::visitVariableExpr(VariableExpr* expr) {
    if (!isDeclared(expr->name.lexeme)) {
        error(expr->name, "Undefined variable.");
    }
}

void SemanticAnalyzer::visitCallExpr(CallExpr* expr) {
    resolve(expr->callee.get());
    for (const auto& arg : expr->arguments) {
        resolve(arg.get());
    }
}

void SemanticAnalyzer::visitExpressionStmt(ExpressionStmt* stmt) {
    resolve(stmt->expression.get());
}

void SemanticAnalyzer::visitBlockStmt(BlockStmt* stmt) {
    beginScope();
    for (const auto& s : stmt->statements) {
        resolve(s.get());
    }
    endScope();
}

void SemanticAnalyzer::visitLetStmt(LetStmt* stmt) {
    declare(stmt->name, false);
    if (stmt->initializer) {
        resolve(stmt->initializer.get());
    }
}

void SemanticAnalyzer::visitConstStmt(ConstStmt* stmt) {
    declare(stmt->name, true);
    if (stmt->initializer) {
        resolve(stmt->initializer.get());
    }
}

void SemanticAnalyzer::visitIfStmt(IfStmt* stmt) {
    resolve(stmt->condition.get());
    resolve(stmt->thenBranch.get());
    if (stmt->elseBranch) resolve(stmt->elseBranch.get());
}

void SemanticAnalyzer::visitWhileStmt(WhileStmt* stmt) {
    resolve(stmt->condition.get());
    resolve(stmt->body.get());
}

void SemanticAnalyzer::visitReturnStmt(ReturnStmt* stmt) {
    if (stmt->value) resolve(stmt->value.get());
}



void SemanticAnalyzer::visitFunctionDecl(FunctionDecl* stmt) {
    declare(stmt->name, true); // Functions are constant in their scope
    
    beginScope();
    for (const auto& param : stmt->params) {
        declare(param.first, false);
    }
    
    // Visit body (BlockStmt handles scope creation, but we want params in that scope?
    // Usually params are in the function body scope.
    // My BlockStmt creates a NEW scope.
    // So either I manually process block content here OR I let BlockStmt create a sub-scope.
    // Standard C scoping: params are in the implementation block scope.
    // But my BlockStmt implementation creates a scope.
    // I can just "visit" the statements of the block without calling visitBlockStmt if I want to merge scopes,
    // or just let it nest. Nesting is fine.
    
    resolve(stmt->body.get());
    endScope();
}
