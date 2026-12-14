#ifndef MUTANT_TYPES_IOS_H_
#define MUTANT_TYPES_IOS_H_

#include <ostream>
#include <sstream>

std::string operator+(std::string const &str, size_t n)
{
    std::stringstream ss;
    ss << n;
    return str + ss.str();
}

std::string operator+(std::string const &str, int n)
{
    std::stringstream ss;
    ss << n;
    return str + ss.str();
}

std::string operator+(std::string const &str, float n)
{
    std::stringstream ss;
    ss << n;
    return str + ss.str();
}

#endif
