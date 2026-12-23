#pragma once

#include "Style.hpp"

#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

// The menu behind the orb button. Everything is saved the moment it changes.
class OrbPopup : public Popup {
    enum Tab { Rewards, StyleTab, Stats, TabCount };

    Ref<GJGameLevel> m_level;
    int m_tab = Rewards;
    std::array<CCNode*, TabCount> m_pages {};
    std::array<ButtonSprite*, TabCount> m_tabSprites {};
    std::array<TextInput*, orbs::ALL_AMOUNTS.size()> m_inputs {};
    std::array<CCLabelBMFont*, orbs::OPTION_COUNT> m_choiceLabels {};
    std::array<CCLabelBMFont*, 6> m_statLabels {};
    CCLabelBMFont* m_rankLabel = nullptr;
    CCLabelBMFont* m_hint = nullptr;
    CCMenuItemSpriteExtra* m_resetButton = nullptr;

    bool init(GJGameLevel* level);
    void buildHeader();
    void buildRewards();
    void buildStyle();
    void buildStats();
    void buildFooter();

    CCNode* addPage(int tab);
    CCNode* addCard(CCNode* page, CCPoint position, CCSize size);
    void addAmount(CCNode* page, orbs::Amount which, char const* title, char const* frame, float iconScale, std::string placeholder, CCPoint position);
    void setAmount(orbs::Amount which, int amount);
    void refreshInputs();
    void refreshStyle();
    void refreshStats();
    void showTab(int tab);

    void onTab(CCObject* sender);
    void onPreset(CCObject* sender);
    void onRandom(CCObject*);
    void onPrevious(CCObject* sender);
    void onNext(CCObject* sender);
    void onCopy(CCObject*);
    void onPaste(CCObject*);
    void onReset(CCObject*);
    void onPreview(CCObject*);

    static OrbPopup* create(GJGameLevel* level);

public:
    static void open(GJGameLevel* level);
};
