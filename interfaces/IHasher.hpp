#pragma once
#include <string>

class IHasher{
    public:
        virtual ~IHasher()=default;
        virtual size_t hash(const std::string& key) const=0;
};