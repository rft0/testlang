#include "vm.h"
#include "objects/native.h"
#include "objects/string.h"
#include "value.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>

Value exitNative(int argCount, Value* args) {
    int exitCode = 0;
    if (argCount >= 1) {
        Value v = args[0];
        if (v.is<int>()) {
            exitCode = v.as<int>();
        } else if (v.is<double>()) {
            exitCode = (int)v.as<double>();
        }
    }
    std::exit(exitCode);
    return Value(); // Never reached
}

Value printNative(int argCount, Value* args) {
    for (int i = 0; i < argCount; i++) {
        Value v = args[i];
        if (v.is<int>()) std::cout << v.as<int>();
        else if (v.is<Base::QNaN>()) std::cout << "nil";
        else if (v.is<double>()) std::cout << v.as<double>();
        else if (v.is<bool>()) std::cout << (v.as<bool>() ? "true" : "false");
        else if (v.is<HeapObject*>()) {
             HeapObject* obj = v.as<HeapObject*>();
             std::cout << obj->toString();
        }
        else std::cout << "nil";
        
        if (i < argCount - 1) std::cout << " ";
    }
    std::cout << std::endl;
    return Value(); // Return nil
}

Value readFileNative(int argCount, Value* args) {
    if (argCount != 1) {
        std::cerr << "read_file expects 1 argument." << std::endl;
        return Value();
    }
    
    Value pathVal = args[0];
    if (!pathVal.is<HeapObject*>()) return Value();
    HeapObject* obj = pathVal.as<HeapObject*>();
    if (obj->type != ObjectType::String) return Value();
    
    String* pathStr = (String*)obj;
    std::ifstream t(pathStr->value);
    if (!t.is_open()) return Value();
    
    std::stringstream buffer;
    buffer << t.rdbuf();
    
    return Value(new String(buffer.str()));
}

Value intNative(int argCount, Value* args) {
    if (argCount != 1) return Value(0);
    Value v = args[0];
    
    if (v.is<int>()) return v;
    if (v.is<double>()) return Value((int)v.as<double>());
    if (v.is<bool>()) return Value((int)v.as<bool>());
    if (v.is<HeapObject*>()) {
        HeapObject* obj = v.as<HeapObject*>();
        if (obj->type == ObjectType::String) {
            try {
                return Value(std::stoi(((String*)obj)->value));
            } catch (...) {
                return Value(0);
            }
        }
    }
    return Value(0);
}

Value strNative(int argCount, Value* args) {
    if (argCount != 1) return Value(new String(""));
    return Value(new String(args[0].toString()));
}

void registerStdLib(VM& vm) {
    vm.defineGlobal("print", Value(new Native(printNative, "print")));
    vm.defineGlobal("exit", Value(new Native(exitNative, "exit")));
    vm.defineGlobal("read_file", Value(new Native(readFileNative, "read_file")));
    vm.defineGlobal("int", Value(new Native(intNative, "int")));
    vm.defineGlobal("str", Value(new Native(strNative, "str")));
}
