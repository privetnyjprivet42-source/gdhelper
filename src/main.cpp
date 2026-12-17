#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>

using namespace geode::prelude;

class HelperChatPopup : public CCLayer {
protected:
    ScrollLayer* m_scroll = nullptr;
    TextInput* m_input = nullptr;
    float m_totalHeight = 0.f;

    bool init(float width, float height) {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::get()->getWinSize();

        // Полупрозрачный фон на весь экран, чтобы перехватывать нажатия
        auto dim = CCLayerColor::create({ 0, 0, 0, 120 }, winSize.width, winSize.height);
        this->addChild(dim);

        // Основное окно по центру
        auto panel = CCScale9Sprite::create("GJ_square01.png");
        panel->setContentSize({ width, height });
        panel->setPosition({ winSize.width / 2.f, winSize.height / 2.f });
        this->addChild(panel);

        // Заголовок
        auto title = CCLabelBMFont::create("Helper", "goldFont.fnt");
        title->setScale(0.7f);
        title->setPosition({ width / 2.f, height - 18.f });
        panel->addChild(title);

        // Меню кнопок внутри окна
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        panel->addChild(menu, 5);

        // Кнопка закрытия
        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(
            closeSpr, this, menu_selector(HelperChatPopup::onClose)
        );
        closeBtn->setPosition({ width - 12.f, height - 12.f });
        menu->addChild(closeBtn);

        // Область сообщений
        CCSize listSize = { width - 30.f, height - 85.f };
        auto listBg = CCScale9Sprite::create("square02b_001.png");
        listBg->setColor({ 0, 0, 0 });
        listBg->setOpacity(110);
        listBg->setContentSize(listSize);
        listBg->setPosition({ width / 2.f, height / 2.f + 6.f });
        panel->addChild(listBg);

        m_scroll = ScrollLayer::create(listSize);
        m_scroll->setPosition({
            listBg->getPositionX() - listSize.width / 2.f,
            listBg->getPositionY() - listSize.height / 2.f
        });
        panel->addChild(m_scroll);

        // Поле ввода
        m_input = TextInput::create(width - 95.f, "Ask something...");
        m_input->setPosition({ width / 2.f - 30.f, 26.f });
        panel->addChild(m_input);

        // Кнопка отправки
        auto sendSpr = ButtonSprite::create("OK", "goldFont.fnt", "GJ_button_01.png", 0.65f);
        auto sendBtn = CCMenuItemSpriteExtra::create(
            sendSpr, this, menu_selector(HelperChatPopup::onSend)
        );
        sendBtn->setPosition({ width - 36.f, 26.f });
        menu->addChild(sendBtn);

        this->addMessage("Helper: Hello! Ask about editor.", { 120, 255, 140 });

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        return true;
    }

    void addMessage(std::string const& text, ccColor3B color) {
        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        label->setColor(color);
        label->setAnchorPoint({ 0.f, 1.f });
        label->setScale(0.45f);
        label->limitLabelWidth(m_scroll->getContentSize().width - 16.f, 0.45f, 0.25f);

        auto content = m_scroll->m_contentLayer;
        float h = label->getScaledContentSize().height + 8.f;
        m_totalHeight += h;

        if (m_totalHeight > content->getContentSize().height) {
            content->setContentSize({ content->getContentSize().width, m_totalHeight });
        }

        for (auto child : CCArrayExt<CCNode*>(content->getChildren())) {
            child->setPositionY(child->getPositionY() + h);
        }

        label->setPosition({ 8.f, h - 4.f });
        content->addChild(label);
        m_scroll->scrollToTop();
    }

    void onSend(CCObject*) {
        auto text = m_input->getString();
        if (text.empty()) return;

        this->addMessage("You: " + text, { 255, 255, 255 });
        m_input->setString("");

        this->addMessage("Helper: Got it! AI coming soon.", { 120, 255, 140 });
    }

    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        this->removeFromParentAndCleanup(true);
    }

public:
    static HelperChatPopup* create(float width = 340.f, float height = 230.f) {
        auto ret = new HelperChatPopup();
        if (ret && ret->init(width, height)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto winSize = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("helper-button-menu"_spr);
        menu->setPosition({ 0.f, 0.f });
        this->addChild(menu, 10);

        auto spr = ButtonSprite::create("Helper", "goldFont.fnt", "GJ_button_01.png", 0.55f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(MyEditorUI::onOpenHelper)
        );
        btn->setPosition({ 45.f, winSize.height - 65.f });
        menu->addChild(btn);

        return true;
    }

    void onOpenHelper(CCObject*) {
        if (auto popup = HelperChatPopup::create()) {
            CCScene::get()->addChild(popup, 100);
        }
    }
};
