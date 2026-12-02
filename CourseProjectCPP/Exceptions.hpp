#pragma once
#include <stdexcept>
#include <string>

namespace chess {
    class InvalidMoveException : public std::runtime_error {
    public:
        explicit InvalidMoveException(const std::string& msg) : std::runtime_error(msg) {}
    };
}