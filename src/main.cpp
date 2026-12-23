#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(ClickFixer, PlayLayer) {
    struct Fields {
        int framesSinceClick = 999;
        int cooldown = 0;
    };

    bool handleButton(bool down, int button, bool isPlayer1) {
        if (down) {
            m_fields->framesSinceClick = 0;
        }
        return PlayLayer::handleButton(down, button, isPlayer1);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        m_fields->framesSinceClick++;
        if (m_fields->cooldown > 0) m_fields->cooldown--;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        int level = Mod::get()->getSettingValue<int64_t>("level");
        int allowed = 0;
        if (level == 1) allowed = 2;
        if (level == 2) allowed = 4;
        if (level == 3) allowed = 8;

        if (allowed > 0 && m_fields->cooldown == 0 &&
            m_fields->framesSinceClick <= allowed) {
            m_fields->cooldown = 30;
            log::info("Click Fixer te salvo!");
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }
};
