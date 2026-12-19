#pragma once
#include "Types.hpp"

namespace chess {

    class Board;

    class Wizard {
    private:
        int m_id;
        Position m_pos;
        int m_dir;
        int m_moveCount = 0;

    public:
        Wizard(int id, Position pos, int dir);

        int GetId() const { return m_id; }
        Position GetPosition() const { return m_pos; }
        int GetDirection() const { return m_dir; }
        int GetMoveCount() const { return m_moveCount; }

        void SetPosition(Position p) { m_pos = p; }
        void SetDirection(int d) { m_dir = d; }
        void IncrementMoveCount() { ++m_moveCount; }
    };

} // namespace chess