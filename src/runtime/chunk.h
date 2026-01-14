#ifndef __CHUNK_H__
#define __CHUNK_H__

#include <vector>
#include <cstdint>
#include "value.h"

struct Chunk {
    std::vector<uint8_t> code;
    std::vector<Value> constants;
    std::vector<int> lines;

    void write(uint8_t byte, int line);
    int addConstant(Value value);
};

#endif
