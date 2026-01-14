#include "vm.h"
#include "../compiler/opcode.h"
#include "objects/string.h"
#include "objects/native.h"
#include "objects/array.h"
#include "objects/map.h"

#include <iostream>
#include <cstdio>
#include "objects/bound_method.h"
#include "builtin_methods.h"
#include <map>

VM::VM() {
    resetStack();
}

VM::~VM() {
}

void VM::resetStack() {
    stackTop = stack;
}

void VM::push(Value value) {
    if (stackTop - stack >= STACK_MAX) {
        std::cerr << "Stack overflow!" << std::endl;
        return;
    }
    *stackTop = value;
    stackTop++;
}

Value VM::pop() {
    if (stackTop == stack) {
        std::cerr << "Stack underflow!" << std::endl;
        return Value(0);
    }
    stackTop--;
    return *stackTop;
}

Value VM::peek(int distance) {
    return stackTop[-1 - distance];
}

void VM::defineGlobal(const std::string& name, Value value) {
    globals[name] = value;
}

void VM::interpret(Chunk* chunk) {
    this->chunk = chunk;
    this->ip = chunk->code.data();
    run();
}

void VM::run() {
#define READ_BYTE() (*ip++)
#define READ_CONSTANT() (chunk->constants[READ_BYTE()])
#define READ_SHORT() (ip += 2, (uint16_t)((ip[-2] << 8) | ip[-1]))

    for (;;) {
#ifdef DEBUG_TRACE_EXECUTION
        printf("          ");
        for (Value* slot = stack; slot < stackTop; slot++) {
            printf("[ ");
            if (slot->is<int>()) printf("%d", slot->as<int>());
            else if (slot->is<double>()) printf("%g", slot->as<double>());
            else if (slot->is<bool>()) printf("%s", slot->as<bool>() ? "true" : "false");
            else printf("val");
            printf(" ]");
        }
        printf("\n");
#endif
        
        uint8_t instruction;
        switch (instruction = READ_BYTE()) {
            case (uint8_t)OpCode::OP_RETURN: {
                return;
            }
            case (uint8_t)OpCode::OP_CONSTANT: {
                Value constant = READ_CONSTANT();
                push(constant);
                break;
            }
            case (uint8_t)OpCode::OP_TRUE: {
                push(Value(true));
                break;
            }
            case (uint8_t)OpCode::OP_FALSE: {
                push(Value(false));
                break;
            }
            case (uint8_t)OpCode::OP_NIL: {
                push(Value()); 
                break;
            }
            case (uint8_t)OpCode::OP_AND: {\
                Value b = pop();\
                Value a = pop();\
                push(Value(Value::ToBoolean(a) && Value::ToBoolean(b)));\
                break;\
            }\
            case (uint8_t)OpCode::OP_OR: {\
                Value b = pop();\
                Value a = pop();\
                push(Value(Value::ToBoolean(a) || Value::ToBoolean(b)));\
                break;\
            }\
            case (uint8_t)OpCode::OP_BIT_AND: {\
                Value b = pop();\
                Value a = pop();\
                push(Value(Value::ToInteger(a) & Value::ToInteger(b)));\
                break;\
            }\
            case (uint8_t)OpCode::OP_BIT_OR: {\
                Value b = pop();\
                Value a = pop();\
                push(Value(Value::ToInteger(a) | Value::ToInteger(b)));\
                break;\
            }\
            case (uint8_t)OpCode::OP_BIT_XOR: {\
                Value b = pop();\
                Value a = pop();\
                push(Value(Value::ToInteger(a) ^ Value::ToInteger(b)));\
                break;\
            }\
            case (uint8_t)OpCode::OP_BIT_NOT: {\
                Value a = pop();\
                push(Value(~Value::ToInteger(a)));\
                break;\
            }\
            case (uint8_t)OpCode::OP_LSHIFT: {\
                Value b = pop();\
                Value a = pop();\
                push(Value(Value::ToInteger(a) << Value::ToInteger(b)));\
                break;\
            }\
            case (uint8_t)OpCode::OP_RSHIFT: {\
                Value b = pop();\
                Value a = pop();\
                push(Value(Value::ToInteger(a) >> Value::ToInteger(b)));\
                break;\
            }
            case (uint8_t)OpCode::OP_NEGATE: {
                if (!stackTop[-1].is<double>() && !stackTop[-1].is<int>()) {
                    std::cerr << "Operand must be a number." << std::endl;
                    return;
                }
                
                Value v = pop();
                if (v.is<int>()) push(Value(-v.as<int>()));
                else push(Value(-v.as<double>()));
                break;
            }
            case (uint8_t)OpCode::OP_ADD: {
                Value b = pop();
                Value a = pop();
                
                if (a.is<int>() && b.is<int>()) {
                    push(Value(a.as<int>() + b.as<int>()));
                } else {
                    double da = Value::ToDouble(a);
                    double db = Value::ToDouble(b);
                    push(Value(da + db));
                }
                break;
            }
            case (uint8_t)OpCode::OP_SUBTRACT: {
                Value b = pop();
                Value a = pop();
                double da = Value::ToDouble(a);
                double db = Value::ToDouble(b);
                push(Value(da - db));
                break;
            }
            case (uint8_t)OpCode::OP_MULTIPLY: {
                Value b = pop();
                Value a = pop();
                double da = Value::ToDouble(a);
                double db = Value::ToDouble(b);
                push(Value(da * db));
                break;
            }
            case (uint8_t)OpCode::OP_DIVIDE: {
                Value b = pop();
                Value a = pop();
                double da = Value::ToDouble(a);
                double db = Value::ToDouble(b);
                push(Value(da / db));
                break;
            }
            case (uint8_t)OpCode::OP_NOT: {
                Value v = pop();
                push(Value(!Value::ToBoolean(v)));
                break;
            }
            case (uint8_t)OpCode::OP_EQUAL: {
                Value b = pop();
                Value a = pop();
                if (a.is<int>() && b.is<int>()) push(Value(a.as<int>() == b.as<int>()));
                else if (a.is<bool>() && b.is<bool>()) push(Value(a.as<bool>() == b.as<bool>()));
                else {
                    double da = Value::ToDouble(a);
                    double db = Value::ToDouble(b);
                    push(Value(da == db));
                }
                break;
            }
            case (uint8_t)OpCode::OP_GREATER: {
                Value b = pop();
                Value a = pop();
                push(Value(Value::ToDouble(a) > Value::ToDouble(b)));
                break;
            }
            case (uint8_t)OpCode::OP_LESS: {
                Value b = pop();
                Value a = pop();
                push(Value(Value::ToDouble(a) < Value::ToDouble(b)));
                break;
            }
            case (uint8_t)OpCode::OP_PRINT: {
                // OP_PRINT removed from standard execution flow in favor of native print
                // But keeping opcode in switch to avoid crash if old bytecode used?
                // Actually Compiler no longer emits it.
                // But let's keep it safe or remove it.
                // Removing it creates a hole in switch or default case.
                break; 
            }
            case (uint8_t)OpCode::OP_POP: {
                pop();
                break;
            }
            case (uint8_t)OpCode::OP_GET_LOCAL: {
                uint8_t slot = READ_BYTE();
                push(stack[slot]);
                break;
            }
            case (uint8_t)OpCode::OP_SET_LOCAL: {
                uint8_t slot = READ_BYTE();
                stack[slot] = peek(0);
                break;
            }
            case (uint8_t)OpCode::OP_JUMP_IF_FALSE: {
                uint16_t offset = READ_SHORT();
                if (!Value::ToBoolean(peek(0))) {
                    ip += offset;
                }
                break;
            }
            case (uint8_t)OpCode::OP_JUMP: {
                uint16_t offset = READ_SHORT();
                ip += offset;
                break;
            }
            case (uint8_t)OpCode::OP_LOOP: {
                uint16_t offset = READ_SHORT();
                ip -= offset;
                break;
            }
            case (uint8_t)OpCode::OP_DEFINE_GLOBAL: {
                uint8_t constant = READ_BYTE();
                Value nameVal = chunk->constants[constant];
                String* name = (String*)nameVal.as<HeapObject*>();
                globals[name->value] = pop();
                break;
            }
            case (uint8_t)OpCode::OP_GET_GLOBAL: {
                uint8_t constant = READ_BYTE();
                Value nameVal = chunk->constants[constant];
                if (!nameVal.is<HeapObject*>()) {
                    std::cerr << "Global name must be a string." << std::endl;
                    return;
                }
                HeapObject* obj = nameVal.as<HeapObject*>();
                if (obj->type != ObjectType::String) {
                     std::cerr << "Global name must be a string." << std::endl;
                    return;
                }
                String* str = (String*)obj;
                
                auto it = globals.find(str->value);
                if (it == globals.end()) {
                    std::cerr << "Undefined variable '" << str->value << "'." << std::endl;
                    return;
                }
                push(it->second);
                break;
            }
            case (uint8_t)OpCode::OP_SET_GLOBAL: {
                uint8_t constant = READ_BYTE();
                Value nameVal = chunk->constants[constant];
                String* name = (String*)nameVal.as<HeapObject*>();
                
                if (globals.find(name->value) == globals.end()) {
                    std::cerr << "Undefined variable '" << name->value << "'." << std::endl;
                    return;
                }
                
                globals[name->value] = peek(0);
                break;
            }
            case (uint8_t)OpCode::OP_CALL: {
                uint8_t argCount = READ_BYTE();
                Value callee = peek(argCount);
                
                if (callee.is<HeapObject*>()) {
                    HeapObject* obj = callee.as<HeapObject*>();
                    
                    if (obj->type == ObjectType::BoundMethod) {
                        BoundMethod* bound = (BoundMethod*)obj;
                        // For bound methods, receiver is the first argument
                        std::vector<Value> args;
                        args.reserve(argCount + 1);
                        args.push_back(bound->receiver);
                        for (int i = 0; i < argCount; i++) {
                            args.push_back(stackTop[-argCount + i]);
                        }
                        
                        Value result = bound->method(argCount + 1, args.data());
                        stackTop -= argCount + 1; // pop args and callee
                        push(result);
                        break;
                    }
                    
                    if (obj->type == ObjectType::Native) {
                         Native* native = (Native*)obj;
                         Value result = native->function(argCount, stackTop - argCount);
                         stackTop -= argCount + 1;
                         push(result);
                         break;
                    }
                }
                
                std::cerr << "Can only call functions and classes." << std::endl;
                return;
            }
            case (uint8_t)OpCode::OP_ARRAY: {
                uint8_t count = READ_BYTE();
                HArray* arr = new HArray(count);

                // Correct loop:
                // elements are on stack in order [e1, e2, e3]. Top is e3.
                // Vector push_back expects e1, e2, e3.
                // e1 is at peek(count-1).
                for (int i = 0; i < count; i++) {
                    arr->push(peek(count - 1 - i));
                }
                stackTop -= count;
                push(Value(arr));
                break;
            }
            case (uint8_t)OpCode::OP_GET_INDEX: {
                Value index = pop();
                Value obj = pop();
                
                if (!obj.is<HeapObject*>()) {
                    std::cerr << "Only arrays/strings can be indexed." << std::endl;
                    return;
                }
                
                HeapObject* heapObj = obj.as<HeapObject*>();
                if (heapObj->type == ObjectType::Array) {
                    HArray* arr = (HArray*)heapObj;
                    int idx = -1;
                    if (index.is<int>()) {
                        idx = index.as<int>();
                    } else if (index.is<double>()) {
                        double d = index.as<double>();
                        if ((int)d == d) {
                            idx = (int)d;
                        } else {
                            std::cerr << "Array index must be integer." << std::endl;
                            return;
                        }
                    } else {
                        std::cerr << "Array index must be integer." << std::endl;
                        return;
                    }

                    if (idx < 0 || idx >= (int)arr->length) {
                        std::cerr << "Array index out of bounds." << std::endl;
                        return;
                    }
                    push(arr->elements[idx]); // elements is Value* array.
                } else if (heapObj->type == ObjectType::Map) {
                    HMap* map = (HMap*)heapObj;
                    if (map->entries.count(index)) {
                        push(map->entries[index]);
                    } else {
                        push(Value()); // Return nil if key not found
                    }
                } else {
                    std::cerr << "Type not indexable." << std::endl;
                    return;
                }
                break;
            }

            case (uint8_t)OpCode::OP_SET_INDEX: {
                Value val = pop();
                Value index = pop();
                Value obj = pop();
                
                 if (!obj.is<HeapObject*>()) {
                    std::cerr << "Only arrays can be indexed." << std::endl;
                    return;
                }
                
                HeapObject* heapObj = obj.as<HeapObject*>();
                if (heapObj->type == ObjectType::Array) {
                    HArray* arr = (HArray*)heapObj;
                    int idx = -1;
                    if (index.is<int>()) {
                        idx = index.as<int>();
                    } else if (index.is<double>()) {
                        double d = index.as<double>();
                        if ((int)d == d) {
                            idx = (int)d;
                        } else {
                            std::cerr << "Array index must be integer." << std::endl;
                            return;
                        }
                    } else {
                        std::cerr << "Array index must be integer." << std::endl;
                        return;
                    }

                    if (idx < 0 || idx >= (int)arr->length) {
                        std::cerr << "Array index out of bounds." << std::endl;
                        return;
                    }
                    arr->elements[idx] = val;
                    push(val);
                } else if (heapObj->type == ObjectType::Map) {
                    HMap* map = (HMap*)heapObj;
                    map->entries[index] = val;
                    push(val);
                } else {
                     std::cerr << "Type not indexable." << std::endl;
                    return;
                }
                break;
            }

            case (uint8_t)OpCode::OP_MAP: {
                uint8_t count = READ_BYTE();
                HMap* map = new HMap();
                // Entries are on stack as [k1, v1, k2, v2, ...]. v_count is at top.
                // We want to pop them in pairs.
                // Loop backwards or handle stack carefully.
                // peek(2*count - 1) is k1, peek(2*count - 2) is v1.
                for (int i = 0; i < count; i++) {
                    Value value = peek((count - 1 - i) * 2);
                    Value key = peek((count - 1 - i) * 2 + 1);
                    map->entries[key] = value;
                }
                stackTop -= count * 2;
                push(Value(map));
                break;
            }

            case (uint8_t)OpCode::OP_GET_PROPERTY: {
                uint8_t constant = READ_BYTE();
                Value propName = chunk->constants[constant];
                Value obj = pop();
                
                if (!obj.is<HeapObject*>()) {
                    std::cerr << "Can only access properties on objects." << std::endl;
                    return;
                }
                
                HeapObject* heapObj = obj.as<HeapObject*>();
                String* prop = (String*)propName.as<HeapObject*>();
                std::string propStr = prop->value;
                
                if (heapObj->type == ObjectType::Array) {
                    if (propStr == "push") {
                        push(Value(new BoundMethod(obj, arrayPushNative, "push")));
                    } else if (propStr == "pop") {
                        push(Value(new BoundMethod(obj, arrayPopNative, "pop")));
                    } else if (propStr == "length") {
                        HArray* arr = (HArray*)heapObj;
                        push(Value((int)arr->length));
                    } else {
                        std::cerr << "Unknown property '" << propStr << "' on array." << std::endl;
                        return;
                    }
                } else if (heapObj->type == ObjectType::Map) {
                    if (propStr == "keys") {
                        push(Value(new BoundMethod(obj, mapKeysNative, "keys")));
                    } else if (propStr == "values") {
                        push(Value(new BoundMethod(obj, mapValuesNative, "values")));
                    } else if (propStr == "size") {
                        HMap* map = (HMap*)heapObj;
                        push(Value((int)map->entries.size()));
                    } else {
                        std::cerr << "Unknown property '" << propStr << "' on map." << std::endl;
                        return;
                    }
                } else {
                    std::cerr << "Property access not supported on this type." << std::endl;
                    return;
                }
                break;
            }
        }
    }
}
