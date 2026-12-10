#include "test.h"
void CampaignTests();
int checks = 0, failures = 0;
int main() {
    PhysicsTests(); PlayerTests(); CombatTests(); CampaignTests();
    std::cout << checks - failures << '/' << checks << " PASS\n";
    return failures ? 1 : 0;
}
