#include "OrbPopup.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/CurrencyRewardLayer.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>

#include <chrono>

using namespace orbs;

namespace {
    constexpr float WIDTH = 400.f;
    constexpr float HEIGHT = 270.f;

    struct Preset {
        char const* name;
        char const* texture;
        int orbs, newBest, stars, diamonds;  // -1 means automatic
    };

    constexpr std::array PRESETS {
        Preset { "Small", "GJ_button_01.png", 50, -1, 2, 0 },
        Preset { "Normal", "GJ_button_01.png", 125, -1, 4, 0 },
        Preset { "Demon", "GJ_button_06.png", 500, -1, 10, 5 },
        Preset { "Mega", "GJ_button_03.png", 5000, 500, 50, 100 },
        Preset { "MAX", "GJ_button_03.png", MAX_AMOUNT, MAX_AMOUNT, MAX_AMOUNT, MAX_AMOUNT },
    };

    std::optional<std::array<int, ALL_AMOUNTS.size()>> s_copied;

    CCLabelBMFont* makeLabel(std::string const& text, char const* font, float scale, float maxWidth) {
        auto label = CCLabelBMFont::create(text.c_str(), font);
        label->limitLabelWidth(maxWidth, scale, .1f);
        return label;
    }

    // The scale goes on the sprite, so the button's own press animation still works.
    ButtonSprite* makeButton(char const* text, char const* texture, float width, float height) {
        auto sprite = ButtonSprite::create(text, "bigFont.fnt", texture, .8f);
        auto const size = sprite->getContentSize();
        sprite->setScale(std::min(width / size.width, height / size.height));
        return sprite;
    }

    CCMenu* makeMenu(CCNode* parent) {
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        parent->addChild(menu, 5);
        return menu;
    }

    std::string withCommas(int64_t value) {
        auto text = fmt::format("{}", value);
        for (int i = static_cast<int>(text.size()) - 3; i > 0; i -= 3) text.insert(i, ",");
        return text;
    }
}

void OrbPopup::open(GJGameLevel* level) {
    // Clicking again while the menu is open (or still opening) must not stack a second one.
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!level || !scene || scene->getChildByID("orb-popup"_spr)) return;

    auto const start = std::chrono::steady_clock::now();
    log::info("Menu: opening");
    auto popup = OrbPopup::create(level);
    if (!popup) return;
    popup->setID("orb-popup"_spr);
    popup->show();
    log::info("Menu: open after {} ms", std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start
    ).count());
}

OrbPopup* OrbPopup::create(GJGameLevel* level) {
    auto ret = new OrbPopup();
    if (ret->init(level)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool OrbPopup::init(GJGameLevel* level) {
    if (!level || !Popup::init(WIDTH, HEIGHT, "GJ_square02.png")) return false;
    m_level = level;

    this->buildHeader();
    this->buildFooter();
    this->showTab(Rewards);  // the other pages are built when they are first opened
    return true;
}

// ---- Building blocks. Page positions are measured from the middle of the popup. ----

CCNode* OrbPopup::addPage(int tab) {
    auto page = CCNode::create();
    page->setPosition({ WIDTH / 2, HEIGHT / 2 });
    m_mainLayer->addChild(page, 2);
    m_pages[tab] = page;
    return page;
}

CCNode* OrbPopup::addCard(CCNode* page, CCPoint position, CCSize size) {
    auto card = NineSlice::create("square02b_001.png");
    card->setContentSize(size);
    card->setColor({ 0, 0, 0 });
    card->setOpacity(95);
    card->setPosition(position);
    page->addChild(card);
    return card;
}

void OrbPopup::buildHeader() {
    // Slowly bobbing orbs behind everything.
    for (int i = 0; i < 7; ++i) {
        auto orb = CCSprite::createWithSpriteFrameName("currencyOrbIcon_001.png");
        orb->setOpacity(45);
        orb->setScale(.7f + .25f * (i % 3));
        orb->setPosition({ 28.f + i * 57.f, i % 2 ? 60.f : 205.f });
        float const travel = i % 2 ? 26.f : -26.f;
        auto there = CCEaseSineInOut::create(CCMoveBy::create(2.2f + .3f * i, { 0.f, travel }));
        auto back = CCEaseSineInOut::create(CCMoveBy::create(2.2f + .3f * i, { 0.f, -travel }));
        orb->runAction(CCRepeatForever::create(CCSequence::create(there, back, nullptr)));
        m_mainLayer->addChild(orb, 1);
    }

    auto title = makeLabel("Orb Studio", "goldFont.fnt", .85f, 180.f);
    title->setPosition({ WIDTH / 2, HEIGHT - 18.f });
    m_mainLayer->addChild(title, 3);

    auto headerOrb = CCSprite::createWithSpriteFrameName("currencyOrbIcon_001.png");
    headerOrb->setPosition({ WIDTH / 2 - title->getScaledContentSize().width / 2 - 18.f, HEIGHT - 18.f });
    headerOrb->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCScaleTo::create(.7f, 1.45f)),
        CCEaseSineInOut::create(CCScaleTo::create(.7f, 1.15f)),
        nullptr
    )));
    m_mainLayer->addChild(headerOrb, 3);

    std::string const levelName = m_level->m_levelName;
    auto name = makeLabel(levelName.empty() ? "Unnamed" : levelName, "bigFont.fnt", .32f, 240.f);
    name->setPosition({ WIDTH / 2, HEIGHT - 38.f });
    name->setOpacity(190);
    m_mainLayer->addChild(name, 3);

    char const* names[] = { "Rewards", "Style", "Stats" };
    for (int i = 0; i < TabCount; ++i) {
        auto sprite = makeButton(names[i], "GJ_button_01.png", 105.f, 24.f);
        m_tabSprites[i] = sprite;
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(OrbPopup::onTab));
        button->setTag(i);
        button->setPosition({ WIDTH / 2 + (i - 1) * 115.f, HEIGHT - 60.f });
        m_buttonMenu->addChild(button);
    }
}

void OrbPopup::addAmount(
    CCNode* page, Amount which, char const* title, char const* frame,
    float iconScale, std::string placeholder, CCPoint position
) {
    this->addCard(page, position, { 182.f, 48.f });

    auto icon = CCSprite::createWithSpriteFrameName(frame);
    icon->setScale(iconScale);
    icon->setPosition(position + CCPoint { -73.f, 0.f });
    page->addChild(icon, 1);

    auto label = makeLabel(title, "bigFont.fnt", .33f, 125.f);
    label->setPosition(position + CCPoint { 14.f, 14.f });
    page->addChild(label, 1);

    auto input = TextInput::create(CCSize { 130.f, 24.f }, std::move(placeholder));
    input->setCommonFilter(CommonFilter::Uint);
    input->setMaxCharCount(7);
    input->setPosition(position + CCPoint { 14.f, -7.f });
    // An empty box goes back to the automatic amount.
    input->setCallback([this, which](std::string const& value) {
        setCustomAmount(m_level, which, utils::numFromString<int>(value).unwrapOr(-1));
    });
    page->addChild(input, 2);
    m_inputs[static_cast<size_t>(which)] = input;
}

void OrbPopup::buildRewards() {
    auto page = this->addPage(Rewards);
    auto menu = makeMenu(page);
    bool const moons = givesMoons(m_level);

    this->addAmount(page, Amount::CompleteOrbs, "Orbs: Complete", "currencyOrbIcon_001.png", 1.4f,
        fmt::format("{}", defaultWorth(m_level)), { -94.f, 30.f });
    this->addAmount(page, Amount::NewBestOrbs, "Orbs: New Best", "currencyOrbIcon_001.png", 1.4f,
        "Auto", { 94.f, 30.f });
    this->addAmount(page, Amount::Stars, moons ? "Moons" : "Stars",
        moons ? "GJ_bigMoon_001.png" : "GJ_bigStar_001.png", .65f,
        fmt::format("{}", defaultStars(m_level)), { -94.f, -22.f });
    this->addAmount(page, Amount::Diamonds, "Diamonds", "GJ_bigDiamond_001.png", .65f,
        "0", { 94.f, -22.f });

    float x = -157.f;
    for (size_t i = 0; i <= PRESETS.size(); ++i, x += 62.8f) {
        bool const dice = i == PRESETS.size();
        auto sprite = makeButton(dice ? "Random" : PRESETS[i].name, dice ? "GJ_button_02.png" : PRESETS[i].texture, 58.f, 22.f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, dice ? menu_selector(OrbPopup::onRandom) : menu_selector(OrbPopup::onPreset)
        );
        button->setTag(static_cast<int>(i));
        button->setPosition({ x, -63.f });
        menu->addChild(button);
    }
    this->refreshInputs();
}

void OrbPopup::buildStyle() {
    auto page = this->addPage(StyleTab);
    auto menu = makeMenu(page);

    for (size_t i = 0; i < OPTION_COUNT; ++i) {
        CCPoint const position { i % 2 ? 94.f : -94.f, 32.f - 46.f * (i / 2) };
        this->addCard(page, position, { 182.f, 42.f });

        auto title = makeLabel(info(static_cast<Option>(i)).title, "goldFont.fnt", .45f, 170.f);
        title->setPosition(position + CCPoint { 0.f, 11.f });
        page->addChild(title, 1);

        auto value = CCLabelBMFont::create("", "bigFont.fnt");
        value->setPosition(position + CCPoint { 0.f, -8.f });
        page->addChild(value, 1);
        m_choiceLabels[i] = value;

        for (int side : { -1, 1 }) {
            auto arrow = CCSprite::createWithSpriteFrameName("navArrowBtn_001.png");
            arrow->setScale(20.f / arrow->getContentSize().height);
            arrow->setFlipX(side < 0);
            auto button = CCMenuItemSpriteExtra::create(
                arrow, this, side < 0 ? menu_selector(OrbPopup::onPrevious) : menu_selector(OrbPopup::onNext)
            );
            button->setTag(static_cast<int>(i));
            button->setPosition(position + CCPoint { side * 76.f, -5.f });
            menu->addChild(button);
        }
    }
    this->refreshStyle();
}

void OrbPopup::buildStats() {
    auto page = this->addPage(Stats);
    this->addCard(page, { 0.f, 37.f }, { 370.f, 32.f });
    m_rankLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_rankLabel->setPosition({ 0.f, 38.f });
    page->addChild(m_rankLabel, 1);

    char const* titles[] = { "Orbs Shown", "Stars Shown", "Levels Beaten", "New Bests", "Jackpots", "Biggest Burst" };
    for (size_t i = 0; i < m_statLabels.size(); ++i) {
        CCPoint const position { (static_cast<int>(i % 3) - 1) * 125.f, i < 3 ? -4.f : -53.f };
        this->addCard(page, position, { 120.f, 44.f });
        auto title = makeLabel(titles[i], "bigFont.fnt", .28f, 110.f);
        title->setPosition(position + CCPoint { 0.f, 12.f });
        title->setOpacity(190);
        page->addChild(title, 1);
        m_statLabels[i] = CCLabelBMFont::create("0", "goldFont.fnt");
        m_statLabels[i]->setPosition(position + CCPoint { 0.f, -7.f });
        page->addChild(m_statLabels[i], 1);
    }
}

void OrbPopup::buildFooter() {
    m_hint = CCLabelBMFont::create("", "chatFont.fnt");
    m_hint->setPosition({ WIDTH / 2, 45.f });
    m_hint->setOpacity(190);
    m_mainLayer->addChild(m_hint, 3);

    auto add = [this](char const* text, char const* texture, float width, float height, float x, SEL_MenuHandler callback) {
        auto button = CCMenuItemSpriteExtra::create(makeButton(text, texture, width, height), this, callback);
        button->setPosition({ WIDTH / 2 + x, 21.f });
        m_buttonMenu->addChild(button);
        return button;
    };
    add("Copy", "GJ_button_05.png", 60.f, 24.f, -152.f, menu_selector(OrbPopup::onCopy));
    add("Paste", "GJ_button_05.png", 60.f, 24.f, -86.f, menu_selector(OrbPopup::onPaste));
    add("Preview", "GJ_button_01.png", 110.f, 30.f, 10.f, menu_selector(OrbPopup::onPreview));
    m_resetButton = add("Reset", "GJ_button_06.png", 70.f, 24.f, 145.f, menu_selector(OrbPopup::onReset));
}

// ---- Keeping the screen up to date ----

void OrbPopup::setAmount(Amount which, int amount) {
    setCustomAmount(m_level, which, amount);
}

void OrbPopup::refreshInputs() {
    for (auto which : ALL_AMOUNTS) {
        int const amount = customAmount(m_level, which);
        m_inputs[static_cast<size_t>(which)]->setString(amount >= 0 ? fmt::format("{}", amount) : "");
    }
}

void OrbPopup::refreshStyle() {
    for (size_t i = 0; i < OPTION_COUNT; ++i) {
        auto const& choice = chosen(static_cast<Option>(i));
        m_choiceLabels[i]->setString(choice.name);
        m_choiceLabels[i]->limitLabelWidth(115.f, .45f, .1f);
        m_choiceLabels[i]->setColor(choice.color);
    }
}

void OrbPopup::refreshStats() {
    auto const total = getStat(Stat::Orbs);
    m_rankLabel->setString(fmt::format("Rank: {}", rankFor(total).name).c_str());
    m_rankLabel->limitLabelWidth(340.f, .7f, .1f);
    for (size_t i = 0; i < m_statLabels.size(); ++i) {
        m_statLabels[i]->setString(withCommas(getStat(static_cast<Stat>(i))).c_str());
        m_statLabels[i]->limitLabelWidth(108.f, .55f, .1f);
    }
}

void OrbPopup::showTab(int tab) {
    if (!m_pages[tab]) {
        log::info("Menu: building tab {}", tab);
        if (tab == Rewards) this->buildRewards();
        else if (tab == StyleTab) this->buildStyle();
        else this->buildStats();
    }
    m_tab = tab;
    for (int i = 0; i < TabCount; ++i) {
        if (m_pages[i]) m_pages[i]->setVisible(i == tab);
        m_tabSprites[i]->setColor(i == tab ? ccColor3B { 255, 255, 255 } : ccColor3B { 130, 130, 130 });
    }
    if (tab == Stats) this->refreshStats();
    m_resetButton->setVisible(tab != Stats);

    char const* hints[] = {
        "Just for looks. Empty = automatic, 0 = off.",
        "These are used on every level.",
        "Everything this mod has shown you so far.",
    };
    m_hint->setString(hints[tab]);
    m_hint->limitLabelWidth(360.f, .6f, .1f);
}

// ---- Buttons ----

void OrbPopup::onTab(CCObject* sender) {
    this->showTab(sender->getTag());
}

void OrbPopup::onPreset(CCObject* sender) {
    auto const& preset = PRESETS[sender->getTag()];
    this->setAmount(Amount::CompleteOrbs, preset.orbs);
    this->setAmount(Amount::NewBestOrbs, preset.newBest);
    this->setAmount(Amount::Stars, preset.stars);
    this->setAmount(Amount::Diamonds, preset.diamonds);
    this->refreshInputs();
}

void OrbPopup::onRandom(CCObject*) {
    this->setAmount(Amount::CompleteOrbs, 10 + std::rand() % 2991);
    this->setAmount(Amount::NewBestOrbs, 10 + std::rand() % 491);
    this->setAmount(Amount::Stars, 1 + std::rand() % 50);
    this->setAmount(Amount::Diamonds, std::rand() % 51);
    this->refreshInputs();
}

void OrbPopup::onPrevious(CCObject* sender) {
    auto const option = static_cast<Option>(sender->getTag());
    setPick(option, pick(option) - 1);
    this->refreshStyle();
}

void OrbPopup::onNext(CCObject* sender) {
    auto const option = static_cast<Option>(sender->getTag());
    setPick(option, pick(option) + 1);
    this->refreshStyle();
}

void OrbPopup::onCopy(CCObject*) {
    s_copied.emplace();
    for (auto which : ALL_AMOUNTS) (*s_copied)[static_cast<size_t>(which)] = customAmount(m_level, which);
    Notification::create("Copied this level's rewards", NotificationIcon::Success)->show();
}

void OrbPopup::onPaste(CCObject*) {
    if (!s_copied) {
        Notification::create("Copy a level's rewards first", NotificationIcon::Info)->show();
        return;
    }
    for (auto which : ALL_AMOUNTS) this->setAmount(which, (*s_copied)[static_cast<size_t>(which)]);
    this->refreshInputs();
    this->showTab(Rewards);
}

void OrbPopup::onReset(CCObject*) {
    if (m_tab == StyleTab) {
        for (size_t i = 0; i < OPTION_COUNT; ++i) {
            auto const option = static_cast<Option>(i);
            setPick(option, info(option).fallback);
        }
        this->refreshStyle();
        return;
    }
    for (auto which : ALL_AMOUNTS) this->setAmount(which, -1);
    this->refreshInputs();
}

void OrbPopup::onPreview(CCObject*) {
    int const orbCount = completeAmount(m_level);
    int const stars = starAmount(m_level);
    int const diamonds = diamondAmount(m_level);
    bool const moons = givesMoons(m_level);
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (orbCount + stars + diamonds <= 0 || !scene) return;

    // Never stack two previews.
    if (auto old = scene->getChildByID("preview"_spr)) old->removeFromParent();

    auto const size = CCDirector::sharedDirector()->getWinSize();
    s_previewing = true;
    auto reward = CurrencyRewardLayer::create(
        orbCount, moons ? 0 : stars, moons ? stars : 0, diamonds,
        CurrencySpriteType::Icon, 0, CurrencySpriteType::Icon, 0,
        { size.width / 2, size.height / 2 }, CurrencyRewardType::Default, 0.f, 1.f
    );
    s_previewing = false;
    if (!reward) return;
    reward->setID("preview"_spr);
    scene->addChild(reward, 10000);
    FMODAudioEngine::sharedEngine()->playEffect(orbCount > 0 ? "magicExplosion.ogg" : "gold02.ogg");
    log::info("Preview with {} orbs, {} stars, {} diamonds", orbCount, stars, diamonds);
}
