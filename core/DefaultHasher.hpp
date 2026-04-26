#pragma once
#include "../interfaces/IHasher.hpp"
#include <functional>

class DefaultHasher : public IHasher {
public:
    size_t hash(const std::string& key) const override {
        // Using C++ built-in hash function
        return std::hash<std::string>{}(key); 
    }
};
