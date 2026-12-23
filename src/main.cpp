#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <string>

using namespace geode::prelude;

class ClickFixerPopup : public Popup {
protected:
    CCLabelBMFont* m_levelLabel = nullptr;

    bool init() {
        if (!Popup::init(320.f, 200.f)) return false;
        this->setTitle("CLICK FIXER");

        auto size = m_mainLayer->getContentSize();
        float cx = size.width / 2;
        float cy = size.height / 2;

        auto subtitle = CCLabelBMFont::create("by ZENTER-24 - v2.0", "goldFont.fnt");
        subtitle->setScale(0.5f);
        subtitle->setPosition({cx, cy + 55});
        m_mainLayer->addChild(subtitle);

        auto text = CCLabelBMFont::create("Nivel de ayuda", "bigFont.fnt");
        text->setScale(0.6f);
        text->setPosition({cx, cy + 20});
        m_mainLayer->addChild(text);

        int level = Mod::get()->getSettingValue<int64_t>("level");
        m_levelLabel = CCLabelBMFont::create(std::to_string(level).c_str(), "bigFont.fnt");
        m_levelLabel->setScale(0.9f);
        m_levelLabel->setColor({200, 120, 255});
        m_levelLabel->setPosition({cx, cy - 15});
        m_mainLayer->addChild(m_levelLabel);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);

        auto minusSpr = ButtonSprite::create("-");
        minusSpr->setColor({160, 60, 255});
        auto minusBtn = CCMenuItemSpriteExtra::create(
            minusSpr, this, menu_selector(ClickFixerPopup::onMinus));
        minusBtn->setPosition({cx - 60, cy - 15});
        menu->addChild(minusBtn);

        auto plusSpr = ButtonSprite::create("+");
        plusSpr->setColor({160, 60, 255});
        auto plusBtn = CCMenuItemSpriteExtra::create(
            plusSpr, this, menu_selector(ClickFixerPopup::onPlus));
        plusBtn->setPosition({cx + 60, cy - 15});
        menu->addChild(plusBtn);

        auto info = CCLabelBMFont::create("1 = suave   2 = medio   3 = fuerte", "chatFont.fnt");
        info->setScale(0.7f);
        info->setPosition({cx, cy - 55});
        m_mainLayer->addChild(info);

        return true;
    }

    void updateLevel(int change) {
        int level = Mod::get()->getSettingValue<int64_t>("level");
        level += change;
        if (level < 0) level = 0;
        if (level > 3) level = 3;
        Mod::get()->setSettingValue<int64_t>("level", level);
        m_levelLabel->setString(std::to_string(level).c_str());
    }

    void onMinus(CCObject*) { updateLevel(-1); }
    void onPlus(CCObject*) { updateLevel(1); }

public:
    static ClickFixerPopup* create() {
        auto ret = new ClickFixerPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(ClickFixerMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        spr->setColor({190, 90, 255});
        spr->setScale(0.8f);

        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(ClickFixerMenu::onClickFixer));

        auto menu = CCMenu::create();
        auto winSize = CCDirector::get()->getWinSize();
menu->setPosition({35, winSize.height - 35});
        menu->addChild(btn);
        this->addChild(menu);
        return true;
    }

    void onClickFixer(CCObject*) {
        ClickFixerPopup::create()->show();
    }
};

class $modify(ClickFixer, PlayLayer) {
    struct Fields {
        int framesSinceClick = 999;
        int cooldown = 0;
    };

    void handleButton(bool down, int button, bool isPlayer1) {
        if (down) m_fields->framesSinceClick = 0;
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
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
