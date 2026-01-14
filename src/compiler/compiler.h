#ifndef __COMPILER_H__
#define __COMPILER_H__

#include "ast.h"
#include "opcode.h"
#include "token.h"
#include "../runtime/chunk.h"
#include "../runtime/objects/string.h"
#include <vector>
#include <map>
#include <string>

struct Local {
    std::string name;
    int depth;
};

class Compiler {
public:
    Compiler();
    Chunk compile(const std::vector<std::unique_ptr<Statement>>& statements);

private:
    Chunk chunk;
    std::vector<Local> locals;
    std::map<std::string, String*> stringTable;
    int scopeDepth = 0;
    int currentLine = 0;

    void emitByte(uint8_t byte);
    void emitBytes(uint8_t byte1, uint8_t byte2);
    void emitLoop(int loopStart);
    int emitJump(uint8_t instruction);
    void patchJump(int offset);
    void emitConstant(Value value);
    
    // Variable resolution
    void beginScope();
    void endScope();
    void addLocal(Token name);
    int resolveLocal(const std::string& name);
    String* internString(const std::string& name);

    
    // Dispatch
    void compile(Statement* stmt);
    void compile(Expression* expr);
    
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
};

#endif
