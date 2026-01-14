#include "compiler.h"
#include <iostream>
#include <cstring>
#include <cmath>

Compiler::Compiler() {}

Chunk Compiler::compile(const std::vector<std::unique_ptr<Statement>>& statements) {
    for (const auto& stmt : statements) {
        compile(stmt.get());
    }
    emitByte((uint8_t)OpCode::OP_RETURN);
    return chunk;
}

void Compiler::emitByte(uint8_t byte) {
    chunk.write(byte, currentLine);
}

void Compiler::emitBytes(uint8_t byte1, uint8_t byte2) {
    emitByte(byte1);
    emitByte(byte2);
}

void Compiler::emitLoop(int loopStart) {
    emitByte((uint8_t)OpCode::OP_LOOP);
    
    int offset = chunk.code.size() - loopStart + 2;
    if (offset > UINT16_MAX) std::cerr << "Loop body too large." << std::endl;
    
    emitByte((offset >> 8) & 0xff);
    emitByte(offset & 0xff);
}

int Compiler::emitJump(uint8_t instruction) {
    emitByte(instruction);
    emitByte(0xff);
    emitByte(0xff);
    return chunk.code.size() - 2;
}

void Compiler::patchJump(int offset) {
    // -2 to adjust for the jump offset itself
    int jump = chunk.code.size() - offset - 2;
    
    if (jump > UINT16_MAX) {
        std::cerr << "Too much code to jump over." << std::endl;
    }
    
    chunk.code[offset] = (jump >> 8) & 0xff;
    chunk.code[offset + 1] = jump & 0xff;
}

void Compiler::emitConstant(Value value) {
    int constant = chunk.addConstant(value);
    // For now supporting only 256 constants for simple OP_CONSTANT
    if (constant > 255) {
        std::cerr << "Too many constants in one chunk." << std::endl;
    }
    emitBytes((uint8_t)OpCode::OP_CONSTANT, (uint8_t)constant);
}

void Compiler::beginScope() {
    scopeDepth++;
}

void Compiler::endScope() {
    scopeDepth--;
    // Pop locals
    while (!locals.empty() && locals.back().depth > scopeDepth) {
        emitByte((uint8_t)OpCode::OP_POP);
        locals.pop_back();
    }
}

void Compiler::addLocal(Token name) {
    Local local;
    local.name = std::string(name.lexeme);
    local.depth = scopeDepth;
    locals.push_back(local);
}

int Compiler::resolveLocal(const std::string& name) {
    for (int i = locals.size() - 1; i >= 0; i--) {
        if (locals[i].name == name) {
            return i;
        }
    }
    return -1;
}

void Compiler::compile(Statement* stmt) {
    if (!stmt) return;
    
    // Determine line? Token isn't directly on stmt, but usually we track it.
    // For now we just use global currentLine, updated via expressions maybe?
    // Or we could pass tokens in Stmt.
    // Simplifying: assumes parser set current line or we don't track perfectly.
    
    if (auto s = dynamic_cast<ExpressionStmt*>(stmt)) visitExpressionStmt(s);
    else if (auto s = dynamic_cast<BlockStmt*>(stmt)) visitBlockStmt(s);
    else if (auto s = dynamic_cast<LetStmt*>(stmt)) visitLetStmt(s);
    else if (auto s = dynamic_cast<ConstStmt*>(stmt)) visitConstStmt(s);
    else if (auto s = dynamic_cast<IfStmt*>(stmt)) visitIfStmt(s);
    else if (auto s = dynamic_cast<WhileStmt*>(stmt)) visitWhileStmt(s);
    else if (auto s = dynamic_cast<ReturnStmt*>(stmt)) visitReturnStmt(s);
    else if (auto s = dynamic_cast<FunctionDecl*>(stmt)) visitFunctionDecl(s);
}

void Compiler::compile(Expression* expr) {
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
    else if (auto e = dynamic_cast<PropertyAccessExpr*>(expr)) visitPropertyAccessExpr(e);
}



void Compiler::visitBinaryExpr(BinaryExpr* expr) {
    compile(expr->left.get());
    compile(expr->right.get());
    
    switch (expr->op.type) {
        case TokenType::TOKEN_PLUS: emitByte((uint8_t)OpCode::OP_ADD); break;
        case TokenType::TOKEN_MINUS: emitByte((uint8_t)OpCode::OP_SUBTRACT); break;
        case TokenType::TOKEN_STAR: emitByte((uint8_t)OpCode::OP_MULTIPLY); break;
        case TokenType::TOKEN_SLASH: emitByte((uint8_t)OpCode::OP_DIVIDE); break;
        case TokenType::TOKEN_EQUAL_EQUAL: emitByte((uint8_t)OpCode::OP_EQUAL); break;
        case TokenType::TOKEN_BANG_EQUAL: emitBytes((uint8_t)OpCode::OP_EQUAL, (uint8_t)OpCode::OP_NOT); break;
        case TokenType::TOKEN_GREATER: emitByte((uint8_t)OpCode::OP_GREATER); break;
        case TokenType::TOKEN_GREATER_EQUAL: emitBytes((uint8_t)OpCode::OP_LESS, (uint8_t)OpCode::OP_NOT); break;
        case TokenType::TOKEN_LESS: emitByte((uint8_t)OpCode::OP_LESS); break;
        case TokenType::TOKEN_LESS_EQUAL: emitBytes((uint8_t)OpCode::OP_GREATER, (uint8_t)OpCode::OP_NOT); break;
        case TokenType::TOKEN_AND_AND: emitByte((uint8_t)OpCode::OP_AND); break;
        case TokenType::TOKEN_OR_OR: emitByte((uint8_t)OpCode::OP_OR); break;
        case TokenType::TOKEN_AMPERSAND: emitByte((uint8_t)OpCode::OP_BIT_AND); break;
        case TokenType::TOKEN_PIPE: emitByte((uint8_t)OpCode::OP_BIT_OR); break;
        case TokenType::TOKEN_CARET: emitByte((uint8_t)OpCode::OP_BIT_XOR); break;
        case TokenType::TOKEN_LSHIFT: emitByte((uint8_t)OpCode::OP_LSHIFT); break;
        case TokenType::TOKEN_RSHIFT: emitByte((uint8_t)OpCode::OP_RSHIFT); break;
        default: return; // Unreachable
    }
}

void Compiler::visitAssignmentExpr(AssignmentExpr* expr) {
    compile(expr->value.get());
    
    int arg = resolveLocal(std::string(expr->name.lexeme));
    if (arg != -1) {
        emitBytes((uint8_t)OpCode::OP_SET_LOCAL, (uint8_t)arg);
    } else {
        // Global
        String* name = internString(std::string(expr->name.lexeme));
        int constant = chunk.addConstant(Value(name));
        emitBytes((uint8_t)OpCode::OP_SET_GLOBAL, (uint8_t)constant);
    }
}

void Compiler::visitArrayLiteralExpr(ArrayLiteralExpr* expr) {
    for (auto& element : expr->elements) {
        compile(element.get());
    }
    emitBytes((uint8_t)OpCode::OP_ARRAY, (uint8_t)expr->elements.size());
}

void Compiler::visitIndexExpr(IndexExpr* expr) {
    compile(expr->object.get());
    compile(expr->index.get());
    emitByte((uint8_t)OpCode::OP_GET_INDEX);
}

void Compiler::visitSetIndexExpr(SetIndexExpr* expr) {
    compile(expr->object.get());
    compile(expr->index.get());
    compile(expr->value.get());
    emitByte((uint8_t)OpCode::OP_SET_INDEX);
}

void Compiler::visitUnaryExpr(UnaryExpr* expr) {
    compile(expr->right.get());
    switch (expr->op.type) {
        case TokenType::TOKEN_MINUS: emitByte((uint8_t)OpCode::OP_NEGATE); break;
        case TokenType::TOKEN_BANG: emitByte((uint8_t)OpCode::OP_NOT); break;
        case TokenType::TOKEN_TILDE: emitByte((uint8_t)OpCode::OP_BIT_NOT); break;
        default: return;
    }
}

String* Compiler::internString(const std::string& name) {
    auto it = stringTable.find(name);
    if (it != stringTable.end()) {
        return it->second;
    }
    String* str = new String(name);
    stringTable[name] = str;
    return str;
}

void Compiler::visitLiteralExpr(LiteralExpr* expr) {
    currentLine = expr->value.line;
    if (expr->value.type == TokenType::TOKEN_NUMBER) {
        double value = std::stod(std::string(expr->value.lexeme));
        emitConstant(Value(value));
    } else if (expr->value.type == TokenType::TOKEN_STRING) {
        // String literal
        std::string s = std::string(expr->value.lexeme);
        // Remove quotes
        if (s.length() >= 2) s = s.substr(1, s.length() - 2);
        String* str = internString(s);
        emitConstant(Value(str));
    } else if (expr->value.type == TokenType::TOKEN_TRUE) {
        emitByte((uint8_t)OpCode::OP_TRUE);
    } else if (expr->value.type == TokenType::TOKEN_FALSE) {
        emitByte((uint8_t)OpCode::OP_FALSE);
    } else if (expr->value.type == TokenType::TOKEN_NIL) {
        emitByte((uint8_t)OpCode::OP_NIL);
    }
}

void Compiler::visitVariableExpr(VariableExpr* expr) {
    std::string name(expr->name.lexeme);
    int arg = resolveLocal(name);
    
    if (arg != -1) {
        emitBytes((uint8_t)OpCode::OP_GET_LOCAL, (uint8_t)arg);
    } else {
        // Global
        String* str = internString(name);
        int constant = chunk.addConstant(Value(str));
        emitBytes((uint8_t)OpCode::OP_GET_GLOBAL, (uint8_t)constant);
    }
}

void Compiler::visitCallExpr(CallExpr* expr) {
    compile(expr->callee.get());
    for (const auto& arg : expr->arguments) {
        compile(arg.get());
    }
    emitBytes((uint8_t)OpCode::OP_CALL, (uint8_t)expr->arguments.size());
}

void Compiler::visitPropertyAccessExpr(PropertyAccessExpr* expr) {
    compile(expr->object.get());
    String* propName = internString(std::string(expr->property.lexeme));
    int constant = chunk.addConstant(Value(propName));
    emitBytes((uint8_t)OpCode::OP_GET_PROPERTY, (uint8_t)constant);
}

void Compiler::visitExpressionStmt(ExpressionStmt* stmt) {
    compile(stmt->expression.get());
    emitByte((uint8_t)OpCode::OP_POP);
}

void Compiler::visitBlockStmt(BlockStmt* stmt) {
    beginScope();
    for (const auto& s : stmt->statements) {
        compile(s.get());
    }
    endScope();
}

void Compiler::visitLetStmt(LetStmt* stmt) {
    if (stmt->initializer) {
        compile(stmt->initializer.get());
    } else {
        emitConstant(Value(0.0)); // Default Init
    }
    addLocal(stmt->name);
}

void Compiler::visitConstStmt(ConstStmt* stmt) {
    if (stmt->initializer) {
        compile(stmt->initializer.get());
    } else {
        emitConstant(Value(0.0));
    }
    addLocal(stmt->name);
}

void Compiler::visitIfStmt(IfStmt* stmt) {
    compile(stmt->condition.get());
    
    int thenJump = emitJump((uint8_t)OpCode::OP_JUMP_IF_FALSE);
    emitByte((uint8_t)OpCode::OP_POP); // Pop condition
    
    compile(stmt->thenBranch.get());
    
    int elseJump = emitJump((uint8_t)OpCode::OP_JUMP);
    patchJump(thenJump);
    emitByte((uint8_t)OpCode::OP_POP); // Pop condition if we jumped here? No, JUMP_IF_FALSE doesn't pop? 
    // Usually JUMP_IF_FALSE keeps value on stack? 
    // Lox: JUMP_IF_FALSE reads value, but doesn't pop. We need to pop it if we take the jump?
    // Let's assume JUMP_IF_FALSE DOES NOT pop.
    // So we need a POP there?
    // Wait, if it jumps, it lands AFTER the then block.
    // The "elseJump" is for the THEN block to skip the ELSE block.
    // My bytecode is simple.
    
    if (stmt->elseBranch) {
        compile(stmt->elseBranch.get());
    }
    patchJump(elseJump);
}

void Compiler::visitWhileStmt(WhileStmt* stmt) {
    int loopStart = chunk.code.size();
    compile(stmt->condition.get());
    
    int exitJump = emitJump((uint8_t)OpCode::OP_JUMP_IF_FALSE);
    emitByte((uint8_t)OpCode::OP_POP); // Pop condition
    
    compile(stmt->body.get());
    emitLoop(loopStart);
    
    patchJump(exitJump);
    emitByte((uint8_t)OpCode::OP_POP); // Pop condition
}

void Compiler::visitReturnStmt(ReturnStmt* stmt) {
    if (stmt->value) {
        compile(stmt->value.get());
    } else {
        emitConstant(Value(0.0)); // Null/Void return
    }
    emitByte((uint8_t)OpCode::OP_RETURN);
}

void Compiler::visitMapLiteralExpr(MapLiteralExpr* expr) {
    for (auto& entry : expr->entries) {
        compile(entry.first.get());
        compile(entry.second.get());
    }
    emitBytes((uint8_t)OpCode::OP_MAP, (uint8_t)expr->entries.size());
}

void Compiler::visitFunctionDecl(FunctionDecl* stmt) {
    // Function compilation is complex: needs separate chunk usually.
    // For now, skipping full function support in single-chunk compiler.
    // We would need to create a new Compiler instance or Chunk for the function body.
}
