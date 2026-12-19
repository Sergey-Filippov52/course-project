#pragma once
#include <stdexcept>
#include <string>

namespace chess {

    class ChessException : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };

    class InvalidMoveException : public ChessException {
    public:
        explicit InvalidMoveException(const std::string& msg)
            : ChessException("Недопустимый ход: " + msg) {
        }
    };

    class NotEnoughManaException : public ChessException {
    public:
        NotEnoughManaException(int required, int available)
            : ChessException("Недостаточно маны: нужно " + std::to_string(required) +
                ", есть " + std::to_string(available)) {
        }
    };

    class WizardCaptureException : public ChessException {
    public:
        WizardCaptureException()
            : ChessException("Нельзя взять волшебника без активированного усиления") {
        }
    };

    class GameOverException : public ChessException {
    public:
        explicit GameOverException(const std::string& msg)
            : ChessException("Партия завершена: " + msg) {
        }
    };

} // namespace chess