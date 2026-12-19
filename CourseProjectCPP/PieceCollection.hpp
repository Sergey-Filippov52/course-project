#pragma once
#include <vector>
#include <memory>
#include <stdexcept>
#include <concepts>
#include "BasePiece.hpp"

namespace chess {

    // Шаблонный класс с концептом: T должен быть наследником BasePiece
    template <typename T>
        requires std::derived_from<T, BasePiece>
    class PieceCollection {
    private:
        std::vector<std::unique_ptr<T>> m_pieces;

    public:
        void Add(std::unique_ptr<T> piece) {
            m_pieces.push_back(std::move(piece));
        }

        std::size_t Size() const {
            return m_pieces.size();
        }

        T& operator[](std::size_t index) {
            return *m_pieces.at(index); // at() проверяет границы
        }

        // Шаблонный метод: принимает коллекцию наследников
        template <typename U>
            requires std::derived_from<U, T>
        void TakeAll(PieceCollection<U>& other) {
            for (std::size_t i = 0; i < other.Size(); ++i) {
                m_pieces.push_back(std::make_unique<U>(other[i])); // Используем клонирование
            }
        }
    };

}