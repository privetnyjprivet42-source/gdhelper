#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>

using namespace geode::prelude;

class HelperChatPopup : public Popup {
protected:
    ScrollLayer* m_scroll = nullptr;
    TextInput* m_input = nullptr;
    float m_totalHeight = 0.f;

    bool setup() override {
        this->setTitle("Helper");

        auto winSize = m_mainLayer->getContentSize();

        CCSize listSize = { winSize.width - 30.f, winSize.height - 95.f };
        auto bg = CCScale9Sprite::create("square02b_001.png");
        bg->setColor({ 0, 0, 0 });
        bg->setOpacity(110);
        bg->setContentSize(listSize);
        bg->setPosition({ winSize.width / 2, winSize.height / 2 + 8.f });
        m_mainLayer->addChild(bg);

        m_scroll = ScrollLayer::create(listSize);
        m_scroll->setPosition({ bg->getPositionX() - listSize.width / 2, bg->getPositionY() - listSize.height / 2 });
        m_mainLayer->addChild(m_scroll);

        m_input = TextInput::create(winSize.width - 95.f, "Ask something...");
        m_input->setPosition({ winSize.width / 2 - 32.f, 28.f });
        m_mainLayer->addChild(m_input);

        auto sendSpr = ButtonSprite::create("OK", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto sendBtn = CCMenuItemSpriteExtra::create(
            sendSpr, this, menu_selector(HelperChatPopup::onSend)
        );
        sendBtn->setPosition({ winSize.width - 38.f, 28.f });
        m_buttonMenu->addChild(sendBtn);

        this->addMessage("Helper: Hello! Ask about editor.", { 120, 255, 140 });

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

public:
    static HelperChatPopup* create() {
        auto ret = new HelperChatPopup();
        if (ret->initAnchored(340.f, 230.f)) {
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MyEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto winSize = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("helper-button-menu"_spr);
        menu->setPosition({ 0, 0 });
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
            popup->show();
        }
    }
};
