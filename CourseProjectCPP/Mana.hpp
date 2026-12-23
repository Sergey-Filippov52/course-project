#pragma once
#include <compare>
#include <iostream>

namespace chess {

    class Mana {
    private:
        long long m_units{ 0 };

    public:
        Mana() = default;
        explicit Mana(long long units) : m_units(units) {}

        long long Value() const { return m_units; }

        Mana& operator+=(Mana other) {
            m_units += other.m_units;
            return *this;
        }

        friend Mana operator+(Mana left, Mana right) {
            left += right;
            return left;
        }

        friend Mana operator*(Mana mana, int count) {
            mana.m_units *= count;
            return mana;
        }

        friend Mana operator*(int count, Mana mana) {
            return mana * count;
        }

        auto operator<=>(const Mana&) const = default;

        friend std::ostream& operator<<(std::ostream& out, Mana mana) {
            return out << mana.m_units << " маны";
        }
    };

} // namespace chess