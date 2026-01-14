#ifndef __BUILTIN_METHODS_H__
#define __BUILTIN_METHODS_H__

#include "value.h"

// Array methods
Value arrayPushNative(int argCount, Value* args);
Value arrayPopNative(int argCount, Value* args);

// Map methods
Value mapKeysNative(int argCount, Value* args);
Value mapValuesNative(int argCount, Value* args);

#endif
