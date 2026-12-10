#include "skills.h"
#include <algorithm>
#include <cmath>

Combat::Feedback PlayerSkills::Update(const Input& input, const Player& player, const TileMapView& map,
                                      Enemy* const* enemies, int count, float dt,
                                      BoltContact trigger, void* context) {
    using Combat::ImpactKind;
    Combat::Feedback result;
    fired = pulsed = false;
    if (!player.Alive() || dt <= 0) return result;
    auto advance = [dt](float& timer) { timer = std::max(0.0f, timer - dt); };
    advance(boltCooldown);
    advance(pulseCooldown);
    advance(pulseRemaining);
    advance(fireBuffer);
    advance(pulseBuffer);
    if (input.firePressed && Has(player.abilities, Ability::Bolt)) fireBuffer = ACTION_BUFFER;
    if (input.pulsePressed && Has(player.abilities, Ability::Pulse) && pulseCooldown <= ACTION_BUFFER)
        pulseBuffer = ACTION_BUFFER;

    const float x = player.body.x + player.body.w / 2;
    const float y = player.body.y + 1.27f;
    if (player.CanCast() && pulseBuffer > 0 && pulseCooldown <= 0) {
        pulseBuffer = 0;
        pulsed = true;
        pulseCooldown = player.PulseInterval();
        pulseRemaining = PULSE_TIME;
        pulseX = x;
        pulseY = y;
        for (int i = 0; i < count; ++i) {
            auto* enemy = enemies[i];
            if (!enemy || !enemy->Alive()) continue;
            const float dx = enemy->body.x + enemy->body.w / 2 - x;
            const float dy = enemy->body.y + enemy->body.h / 2 - y;
            if (std::hypot(dx, dy) <= player.PulseRadius() && Combat::LineClear(map, x, y, x + dx, y + dy))
                result.Hit(*enemy, 4, dx >= 0 ? 1 : -1, ImpactKind::Pulse);
        }
        // A pulse can clear incoming bolts even if it does not hit their caster.
        for (int i = 0; i < count; ++i) {
            auto* enemy = enemies[i];
            if (!enemy || !enemy->Alive()) continue;
            for (auto& shot : enemy->Projectiles()) {
                if (!shot.active) continue;
                const float bx = shot.body.x + shot.body.w / 2;
                const float by = shot.body.y + shot.body.h / 2;
                if (std::hypot(bx - x, by - y) <= player.PulseRadius() && Combat::LineClear(map, x, y, bx, by)) {
                    shot.active = false;
                    result.AddImpact({bx, by, 0, ImpactKind::Block});
                }
            }
        }
        if (result.impactCount > 0) result.hitstop = HITSTOP;
    } else if (Has(player.abilities, Ability::Bolt) && player.CanCast() &&
               boltCooldown <= 0 && (input.fireHeld || fireBuffer > 0)) {
        for (auto& bolt : bolts) {
            if (bolt.active) continue;
            const float vx = input.aimY == 0 ? player.facing * BOLT_SPEED : 0;
            const float vy = input.aimY == 0 ? 0 : std::copysign(BOLT_SPEED, static_cast<float>(input.aimY));
            bolt = {Body{x - 0.11f, y - 0.11f, vx, vy, 0.22f, 0.22f, false}, true, player.BoltRange()};
            boltCooldown = player.BoltInterval();
            fireBuffer = 0;
            fired = true;
            break;
        }
    }
    for (auto& bolt : bolts) {
        if (!bolt.active) continue;
        float travel = std::min(bolt.remaining, BOLT_SPEED * dt);
        while (bolt.active && travel > 0.0001f) {
            const float step = std::min(travel, 0.18f);
            travel -= step;
            bolt.remaining -= step;
            Body& b = bolt.body;
            const float vx = b.vx, vy = b.vy;
            const float fromX = b.x + b.w / 2;
            MoveX(map, b, vx / BOLT_SPEED * step);
            MoveY(map, b, vy / BOLT_SPEED * step, false);
            const float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
            if (vx != b.vx || vy != b.vy) {
                result.AddImpact({cx, cy, 0, ImpactKind::Wall});
                bolt.active = false;
                break;
            }
            if (trigger && trigger(b, context)) {
                result.AddImpact({cx, cy, 0, ImpactKind::Bolt});
                bolt.active = false;
                break;
            }
            for (int i = 0; i < count; ++i) {
                auto* enemy = enemies[i];
                if (!enemy || !enemy->Alive() || !Combat::Overlap(b, enemy->body)) continue;
                if (enemy->BlocksBolt(fromX)) result.AddImpact({cx, cy, 0, ImpactKind::Block});
                else {
                    const int direction = vx != 0 ? (vx > 0 ? 1 : -1) : player.facing;
                    result.Hit(*enemy, 2, direction, ImpactKind::Bolt);
                }
                bolt.active = false;
                break;
            }
        }
        if (bolt.remaining <= 0.0001f) bolt.active = false;
    }
    return result;
}
