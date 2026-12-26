#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

static bool enabled() {
    return Mod::get()->getSettingValue<bool>("enabled");
}

// Ticks left before a delayed release fires (0 = none), per player
static int s_pending[2] = {0, 0};

class $modify(LeniencyLayer, GJBaseGameLayer) {
    // Ship, wave and robot depend on exact hold length, so leave them alone
    bool holdSensitive() {
        auto check = [](PlayerObject* p) {
            return p && (p->m_isShip || p->m_isDart || p->m_isRobot);
        };
        return check(m_player1) || (m_gameState.m_isDualMode && check(m_player2));
    }

    void release(int i) {
        s_pending[i] = 0;
        GJBaseGameLayer::handleButton(false, 1, i == 0);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        // Button 1 is jump
        if (button != 1 || !PlayLayer::get() || m_isPlatformer) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        int i = isPlayer1 ? 0 : 1;

        if (down) {
            // Finish the old click first so the new one registers
            if (s_pending[i] > 0) release(i);
        } else if (enabled() && !holdSensitive()) {
            s_pending[i] = static_cast<int>(
                Mod::get()->getSettingValue<int64_t>("extra-frames")
            );
            return;
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        if (isHalfTick) return;

        for (int i = 0; i < 2; i++) {
            if (s_pending[i] > 0 && --s_pending[i] == 0) {
                release(i);
            }
        }
    }
};

// Safe mode: assisted attempts are treated as test mode so they don't count
class $modify(SafePlayLayer, PlayLayer) {
    void markAssisted() {
        if (enabled()) m_isTestMode = true;
    }

    void resetLevel() {
        s_pending[0] = s_pending[1] = 0;
        PlayLayer::resetLevel();
        markAssisted();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        markAssisted();
        PlayLayer::destroyPlayer(player, object);
    }

    void levelComplete() {
        markAssisted();
        PlayLayer::levelComplete();
    }
};
