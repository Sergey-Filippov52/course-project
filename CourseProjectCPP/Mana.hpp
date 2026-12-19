#pragma once
#include <iostream>
#include <compare>
#include <iomanip>

namespace chess {

    class Mana {
    private:
        long long m_amount{ 0 };

    public:
        Mana() = default;

        // Конструктор с explicit, чтобы компилятор не превращал int в Mana неявно
        explicit Mana(long long amount) : m_amount(amount) {}

        // Составное присваивание (метод, меняет сам объект)
        Mana& operator+=(Mana other) {
            m_amount += other.m_amount;
            return *this;
        }

        // Бинарные операторы (свободные функции-друзья)
        friend Mana operator+(Mana left, Mana right) {
            left += right;
            return left;
        }

        friend Mana operator*(Mana mana, int count) {
            mana.m_amount *= count;
            return mana;
        }

        friend Mana operator*(int count, Mana mana) {
            return mana * count;
        }

        // Оператор сравнения "космический корабль" (C++20) создает ==, !=, <, >, <=, >=
        auto operator<=>(const Mana&) const = default;

        // Дружественная функция вывода в поток
        friend std::ostream& operator<<(std::ostream& out, Mana mana) {
            return out << mana.m_amount << " единиц маны";
        }
    };

}