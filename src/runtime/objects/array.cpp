#include "array.h"

#define HARRAY_INITIAL_SIZE 10

HArray::HArray() : HeapObject(ObjectType::Array), length(0), size(HARRAY_INITIAL_SIZE) {
    elements = new Value[size];
}

HArray::HArray(size_t size) : HeapObject(ObjectType::Array), length(0), size(size) {
    elements = new Value[size];
}

HArray::~HArray() {
    delete[] elements;
}

void HArray::insert(size_t index, const Value& v) {
    if (index > length) {
        throw std::out_of_range("Index out of bounds");
    }

    if (length >= size) {
        size_t newSize = size * 2;
        Value* newElements = new Value[newSize];
        std::memcpy(newElements, elements, sizeof(Value) * size);
        delete[] elements;
        elements = newElements;
        size = newSize;
    }

    for (size_t i = length; i > index; --i) {
        elements[i] = elements[i - 1];
    }

    elements[index] = v;
    ++length;

    if (v.is<Base::Pointer>()) {
        // GC Code here
    }
}

void HArray::remove(size_t index) {
    if (index >= length) {
        throw std::out_of_range("Index is out of bounds");
    }

    Value v = elements[index];
    for (size_t i = index; i < length - 1; ++i) {
        elements[i] = elements[i + 1];
    }

    --length;

    if (v.is<Base::Pointer>()) {
        // GC Code here
    }
}

void HArray::push(const Value& v) {
    if (length >= size) {
        size_t newSize = size * 2;
        Value* newElements = new Value[newSize];
        std::memcpy(newElements, elements, sizeof(Value) * size);
        delete[] elements;
        elements = newElements;
        size = newSize;
    }

    elements[length++] = v;

    if (v.is<Base::Pointer>()) {
        // GC Code here
    }
}

Value HArray::pop() {
    if (length == 0) {
        throw std::out_of_range("Array is empty");
    }

    Value v = elements[length - 1];
    if (v.is<Base::Pointer>()) {
        // GC Code here
    }

    return elements[--length];
}

std::string HArray::toString() const {
    std::string result = "[";
    for (size_t i = 0; i < length; i++) {
        result += elements[i].toString();
        
        if (i < length - 1) {
            result += ", ";
        }
    }
    result += "]";
    return result;
}