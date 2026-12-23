#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <vector>

using namespace geode::prelude;

static const char* modeName(int mode) {
    if (mode == 1) return "TEMPRANO";
    if (mode == 2) return "AMBOS";
    return "TARDE";
}

static int framesForLevel(int level) {
    if (level == 1) return 2;
    if (level == 2) return 4;
    if (level == 3) return 8;
    return 0;
}

struct QueuedInput {
    bool down;
    int button;
    bool isPlayer1;
    int delay;
};

class ClickFixerPopup : public Popup {
protected:
    CCLabelBMFont* m_levelLabel = nullptr;
    CCLabelBMFont* m_modeLabel = nullptr;

    bool setup() override {
        this->setTitle("CLICK FIXER");
        m_bgSprite->setColor({45, 10, 70});

        auto winSize = CCDirector::get()->getWinSize();
        float cx = winSize.width / 2;
        float cy = winSize.height / 2;

        auto subtitle = CCLabelBMFont::create(
            "by ZENTER-24 - v2.2", "goldFont.fnt");
        subtitle->setScale(0.5f);
        subtitle->setPosition({cx, cy + 70});
        m_mainLayer->addChild(subtitle);

        auto text = CCLabelBMFont::create(
            "Nivel de ayuda", "bigFont.fnt");
        text->setScale(0.6f);
        text->setPosition({cx, cy + 38});
        m_mainLayer->addChild(text);

        int level = Mod::get()->getSettingValue<int64_t>("level");
        m_levelLabel = CCLabelBMFont::create(
            fmt::format("{}", level).c_str(), "bigFont.fnt");
        m_levelLabel->setScale(0.9f);
        m_levelLabel->setColor({200, 120, 255});
        m_levelLabel->setPosition({cx, cy + 5});
        m_mainLayer->addChild(m_levelLabel);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);

        auto minusSpr = ButtonSprite::create("-");
        minusSpr->setColor({160, 60, 255});
        auto minusBtn = CCMenuItemSpriteExtra::create(
            minusSpr, this, menu_selector(ClickFixerPopup::onMinus));
        minusBtn->setPosition({cx - 60, cy + 5});
        menu->addChild(minusBtn);

        auto plusSpr = ButtonSprite::create("+");
        plusSpr->setColor({160, 60, 255});
        auto plusBtn = CCMenuItemSpriteExtra::create(
            plusSpr, this, menu_selector(ClickFixerPopup::onPlus));
        plusBtn->setPosition({cx + 60, cy + 5});
        menu->addChild(plusBtn);

        auto modeSpr = ButtonSprite::create("MODO");
        modeSpr->setColor({160, 60, 255});
        modeSpr->setScale(0.8f);
        auto modeBtn = CCMenuItemSpriteExtra::create(
            modeSpr, this, menu_selector(ClickFixerPopup::onMode));
        modeBtn->setPosition({cx - 55, cy - 38});
        menu->addChild(modeBtn);

        int mode = Mod::get()->getSavedValue<int>("mode", 0);
        m_modeLabel = CCLabelBMFont::create(
            modeName(mode), "bigFont.fnt");
        m_modeLabel->setScale(0.55f);
        m_modeLabel->setColor({200, 120, 255});
        m_modeLabel->setPosition({cx + 55, cy - 38});
        m_mainLayer->addChild(m_modeLabel);

        auto info = CCLabelBMFont::create(
            "TARDE = perdona tarde   TEMPRANO = estilo AfterDav",
            "chatFont.fnt");
        info->setScale(0.65f);
        info->setPosition({cx, cy - 68});
        m_mainLayer->addChild(info);

        return true;
    }

    void updateLevel(int change) {
        int level = Mod::get()->getSettingValue<int64_t>("level");
        level += change;
        if (level < 0) level = 0;
        if (level > 3) level = 3;
        Mod::get()->setSettingValue<int64_t>("level", level);
        m_levelLabel->setString(fmt::format("{}", level).c_str());
    }

    void onMinus(CCObject*) { updateLevel(-1); }
    void onPlus(CCObject*) { updateLevel(1); }

    void onMode(CCObject*) {
        int mode = Mod::get()->getSavedValue<int>("mode", 0);
        mode = (mode + 1) % 3;
        Mod::get()->setSavedValue<int>("mode", mode);
        m_modeLabel->setString(modeName(mode));
        log::info("Click Fixer modo: {}", modeName(mode));
    }

public:
    static ClickFixerPopup* create() {
        auto ret = new ClickFixerPopup();
        if (ret->initAnchored(340.f, 230.f)) {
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
        btn->setID("click-fixer-button"_spr);
        btn->setPosition({0, 0});

        auto menu = CCMenu::create();
        menu->addChild(btn);

        auto winSize = CCDirector::get()->getWinSize();
        menu->setPosition({35, winSize.height - 35});
        this->addChild(menu, 100);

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
        std::vector<QueuedInput> queue;
    };

    void handleButton(bool down, int button, bool isPlayer1) {
        int level = Mod::get()->getSettingValue<int64_t>("level");
        int mode = Mod::get()->getSavedValue<int>("mode", 0);
        int delay = framesForLevel(level);

        bool earlyMode = (mode == 1 || mode == 2);

        if (earlyMode && delay > 0) {
            m_fields->queue.push_back({down, button, isPlayer1, delay});
            return;
        }

        if (down) m_fields->framesSinceClick = 0;
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        m_fields->framesSinceClick++;
        if (m_fields->cooldown > 0) m_fields->cooldown--;

        auto& q = m_fields->queue;
        for (auto& input : q) input.delay--;

        while (!q.empty() && q.front().delay <= 0) {
            auto input = q.front();
            q.erase(q.begin());
            if (input.down) m_fields->framesSinceClick = 0;
            GJBaseGameLayer::handleButton(
                input.down, input.button, input.isPlayer1);
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        int level = Mod::get()->getSettingValue<int64_t>("level");
        int mode = Mod::get()->getSavedValue<int>("mode", 0);
        int allowed = framesForLevel(level);

        bool lateMode = (mode == 0 || mode == 2);

        if (lateMode && allowed > 0 && m_fields->cooldown == 0 &&
            m_fields->framesSinceClick <= allowed) {
            m_fields->cooldown = 30;
            log::info("Click Fixer te salvo!");
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }
};
