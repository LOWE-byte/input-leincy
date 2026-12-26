#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;

// Ticks left before each player's delayed release (0 = none)
static float s_pending[2] = {0.f, 0.f};
static bool s_releasing = false;

static bool enabled() {
    return Mod::get()->getSettingValue<bool>("enabled");
}

// Ship, wave and robot depend on exact hold length
static bool holdSensitive(PlayerObject* p) {
    return p && (p->m_isShip || p->m_isDart || p->m_isRobot);
}

static void release(GJBaseGameLayer* layer, int i) {
    s_pending[i] = 0.f;
    s_releasing = true;
    layer->handleButton(false, 1, i == 0);
    s_releasing = false;
}

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (s_releasing || button != 1 || !PlayLayer::get() || m_isPlatformer) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        int i = isPlayer1 ? 0 : 1;
        bool sensitive = holdSensitive(m_player1) ||
            (m_gameState.m_isDualMode && holdSensitive(m_player2));

        if (down) {
            if (s_pending[i] > 0.f) release(this, i);
        } else if (enabled() && !sensitive) {
            s_pending[i] = static_cast<float>(
                Mod::get()->getSettingValue<int64_t>("extra-frames")
            );
            return;
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);

        auto layer = PlayLayer::get();
        if (!layer || this != layer->m_player1) return;

        for (int i = 0; i < 2; i++) {
            // dt is in 60ths of a second, so 4x gives 240 ticks
            if (s_pending[i] > 0.f) {
                s_pending[i] -= dt * 4.f;
                if (s_pending[i] <= 0.f) release(layer, i);
            }
        }
    }
};

// Safe mode: assisted attempts don't count
class $modify(PlayLayer) {
    void markAssisted() {
        if (enabled()) m_isTestMode = true;
    }

    void resetLevel() {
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
