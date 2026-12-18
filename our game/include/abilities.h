// 由郭嘉通在ai辅助下完成。
#pragma once
#include <cstdint>

enum class Ability : std::uint8_t { AirJump = 1, Bolt = 2, Dash = 4, Pulse = 8 };
using AbilitySet = std::uint8_t;
constexpr AbilitySet AllAbilities = 15;
constexpr bool Has(AbilitySet set, Ability skill) {
    return (set & static_cast<AbilitySet>(skill)) != 0;
}
constexpr void Grant(AbilitySet& set, Ability skill) {
    set |= static_cast<AbilitySet>(skill);
}

enum class Upgrade : std::uint8_t {
    Vitality = 0, DashCoil = 1, Lens = 2, Blade = 4, Resonator = 8, Capacitor = 16, Emitter = 32
};
using UpgradeSet = std::uint8_t;
constexpr bool HasUpgrade(UpgradeSet set, Upgrade upgrade) {
    return (set & static_cast<UpgradeSet>(upgrade)) != 0;
}
constexpr void GrantUpgrade(UpgradeSet& set, Upgrade upgrade) {
    set |= static_cast<UpgradeSet>(upgrade);
}
