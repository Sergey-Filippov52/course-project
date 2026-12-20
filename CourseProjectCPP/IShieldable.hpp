#pragma once

namespace chess {

    class IShieldable {
    public:
        virtual ~IShieldable() = default;
        virtual void ActivateShield() = 0;
        virtual bool IsShieldActive() const = 0;
        virtual void BreakShield() = 0;
    };

} // namespace chess