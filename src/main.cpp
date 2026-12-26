#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <chrono>
#include <deque>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

static int s_clicks = 0;
static std::deque<Clock::time_point> s_recent;

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (down && button == 1 && PlayLayer::get()) {
            s_clicks++;
            s_recent.push_back(Clock::now());
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        s_clicks = 0;
        s_recent.clear();
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        auto label = CCLabelBMFont::create("Clicks: 0  CPS: 0", "bigFont.fnt");
        label->setAnchorPoint({0.f, 1.f});
        label->setPosition({5.f, CCDirector::get()->getWinSize().height - 5.f});
        label->setScale(0.4f);
        label->setOpacity(150);
        label->setID("counter"_spr);
        m_uiLayer->addChild(label);
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        // Keep only clicks from the last second
        auto now = Clock::now();
        while (!s_recent.empty() && now - s_recent.front() > std::chrono::seconds(1)) {
            s_recent.pop_front();
        }

        auto label = static_cast<CCLabelBMFont*>(
            m_uiLayer->getChildByID("counter"_spr)
        );
        if (label) {
            auto text = fmt::format("Clicks: {}  CPS: {}", s_clicks, s_recent.size());
            label->setString(text.c_str());
        }
    }

    void resetLevel() {
        s_clicks = 0;
        s_recent.clear();
        PlayLayer::resetLevel();
    }
};
