#ifndef __VM_H__
#define __VM_H__

#include <vector>
#include <map>
#include <string>
#include "chunk.h"
#include "value.h"

// Stack size
#define STACK_MAX 256

class VM {
public:
    VM();
    ~VM();
    
    void interpret(Chunk* chunk);
    void defineGlobal(const std::string& name, Value value);

private:
    Chunk* chunk;
    uint8_t* ip;
    Value stack[STACK_MAX];
    Value* stackTop;
    std::map<std::string, Value> globals;
    
    void resetStack();
    void push(Value value);
    Value pop();
    Value peek(int distance);
    
    void run();
};

#endif
