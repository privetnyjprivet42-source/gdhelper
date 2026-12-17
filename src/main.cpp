#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <vector>

using namespace geode::prelude;

struct ChatMsg {
    std::string sender;
    std::string text;
    bool isUser;
};

class HelperChatPopup : public CCLayer {
protected:
    TextInput* m_input = nullptr;
    CCNode* m_messagesContainer = nullptr;
    CCRect m_chatRect;
    float m_scrollOffset = 0.f;
    float m_maxScroll = 0.f;
    std::vector<ChatMsg> m_history;

    bool init(float width, float height) {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::get()->getWinSize();

        // Затемнение фона
        auto dim = CCLayerColor::create({ 0, 0, 0, 140 }, winSize.width, winSize.height);
        this->addChild(dim);

        // Главное окно по центру экрана
        float left = (winSize.width - width) / 2.f;
        float bottom = (winSize.height - height) / 2.f;

        auto panel = CCScale9Sprite::create("GJ_square01.png");
        panel->setContentSize({ width, height });
        panel->setAnchorPoint({ 0.f, 0.f });
        panel->setPosition({ left, bottom });
        this->addChild(panel);

        // Заголовок
        auto title = CCLabelBMFont::create("HELPER CHAT", "goldFont.fnt");
        title->setScale(0.65f);
        title->setPosition({ left + width / 2.f, bottom + height - 18.f });
        this->addChild(title, 2);

        // Кнопки окна
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        this->addChild(menu, 5);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.72f);
        auto closeBtn = CCMenuItemSpriteExtra::create(
            closeSpr, this, menu_selector(HelperChatPopup::onClose)
        );
        closeBtn->setPosition({ left + width - 10.f, bottom + height - 10.f });
        menu->addChild(closeBtn);

        // Нижняя строка: поле ввода + кнопка отправки
        float bottomBarY = bottom + 26.f;
        float sendBtnWidth = 52.f;
        float inputWidth = width - sendBtnWidth - 36.f;

        m_input = TextInput::create(inputWidth, "Message...", "chatFont.fnt");
        m_input->setAnchorPoint({ 0.f, 0.5f });
        m_input->setPosition({ left + 14.f, bottomBarY });
        this->addChild(m_input, 3);

        auto sendSpr = ButtonSprite::create("Send", "goldFont.fnt", "GJ_button_01.png", 0.55f);
        auto sendBtn = CCMenuItemSpriteExtra::create(
            sendSpr, this, menu_selector(HelperChatPopup::onSend)
        );
        sendBtn->setPosition({ left + width - 34.f, bottomBarY });
        menu->addChild(sendBtn);

        // Область чата между заголовком и строкой ввода
        float chatLeft = left + 14.f;
        float chatBottom = bottom + 48.f;
        float chatWidth = width - 28.f;
        float chatHeight = height - 84.f;

        m_chatRect = { chatLeft, chatBottom, chatWidth, chatHeight };

        auto chatBg = CCScale9Sprite::create("square02b_001.png");
        chatBg->setColor({ 15, 18, 24 });
        chatBg->setOpacity(175);
        chatBg->setContentSize({ chatWidth, chatHeight });
        chatBg->setAnchorPoint({ 0.f, 0.f });
        chatBg->setPosition({ chatLeft, chatBottom });
        this->addChild(chatBg, 1);

        // Жёсткая маска, чтобы текст никогда не вылезал за пределы чата
        auto stencil = CCDrawNode::create();
        CCPoint rectPoly[4] = {
            { chatLeft, chatBottom },
            { chatLeft + chatWidth, chatBottom },
            { chatLeft + chatWidth, chatBottom + chatHeight },
            { chatLeft, chatBottom + chatHeight }
        };
        stencil->drawPolygon(rectPoly, 4, { 1.f, 1.f, 1.f, 1.f }, 0.f, { 0.f, 0.f, 0.f, 0.f });

        auto clipper = CCClippingNode::create(stencil);
        clipper->setAlphaThreshold(0.05f);
        this->addChild(clipper, 2);

        m_messagesContainer = CCNode::create();
        m_messagesContainer->setPosition({ 0.f, 0.f });
        clipper->addChild(m_messagesContainer);

        // Стартовое сообщение
        pushMessage("Helper", "Ask me anything about GD editor!", false);

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        return true;
    }

    void pushMessage(std::string const& sender, std::string const& text, bool isUser) {
        m_history.push_back({ sender, text, isUser });
        rebuildMessages();
    }

    void rebuildMessages() {
        m_messagesContainer->removeAllChildren();

        float padX = 8.f;
        float bubbleMaxW = m_chatRect.size.width * 0.78f;
        float y = m_chatRect.origin.y + m_chatRect.size.height - 8.f + m_scrollOffset;
        float totalContentHeight = 8.f;

        for (auto const& msg : m_history) {
            // Заголовок отправителя
            std::string header = msg.isUser ? "You" : msg.sender;
            auto nameLbl = CCLabelBMFont::create(header.c_str(), "goldFont.fnt");
            nameLbl->setScale(0.36f);
            nameLbl->setAnchorPoint({ msg.isUser ? 1.f : 0.f, 1.f });

            // Текст сообщения
            auto bodyLbl = CCLabelBMFont::create(msg.text.c_str(), "bigFont.fnt");
            bodyLbl->setScale(0.38f);
            bodyLbl->limitLabelWidth(bubbleMaxW - 14.f, 0.38f, 0.22f);
            bodyLbl->setAnchorPoint({ 0.f, 1.f });
            bodyLbl->setColor(msg.isUser ? ccColor3B{ 255, 255, 255 } : ccColor3B{ 150, 255, 175 });

            float nameH = nameLbl->getScaledContentSize().height + 2.f;
            float bodyH = bodyLbl->getScaledContentSize().height;
            float boxW = std::max(nameLbl->getScaledContentSize().width + 14.f, bodyLbl->getScaledContentSize().width + 14.f);
            boxW = std::clamp(boxW, 70.f, bubbleMaxW);
            float boxH = nameH + bodyH + 10.f;

            float boxX = msg.isUser
                ? (m_chatRect.origin.x + m_chatRect.size.width - padX - boxW)
                : (m_chatRect.origin.x + padX);

            // "Пузырёк" сообщения
            auto bubble = CCScale9Sprite::create("square02b_001.png");
            bubble->setContentSize({ boxW, boxH });
            bubble->setAnchorPoint({ 0.f, 1.f });
            bubble->setPosition({ boxX, y });
            bubble->setOpacity(140);
            bubble->setColor(msg.isUser ? ccColor3B{ 45, 75, 120 } : ccColor3B{ 35, 55, 45 });
            m_messagesContainer->addChild(bubble);

            nameLbl->setPosition({
                msg.isUser ? (boxX + boxW - 7.f) : (boxX + 7.f),
                y - 4.f
            });
            m_messagesContainer->addChild(nameLbl);

            bodyLbl->setPosition({ boxX + 7.f, y - 4.f - nameH });
            m_messagesContainer->addChild(bodyLbl);

            y -= (boxH + 8.f);
            totalContentHeight += (boxH + 8.f);
        }

        m_maxScroll = std::max(0.f, totalContentHeight - m_chatRect.size.height);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        auto loc = touch->getLocation();
        if (m_chatRect.containsPoint(loc)) {
            return true;
        }
        return true; // Блокируем клики по редактору под окном
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        auto loc = touch->getLocation();
        if (!m_chatRect.containsPoint(loc) || m_maxScroll <= 0.f) return;

        float dy = touch->getLocation().y - touch->getPreviousLocation().y;
        m_scrollOffset = std::clamp(m_scrollOffset + dy, 0.f, m_maxScroll);
        rebuildMessages();
    }

    void onSend(CCObject*) {
        std::string text = m_input->getString();
        if (text.empty()) return;

        m_input->setString("");
        m_scrollOffset = 0.f;
        pushMessage("You", text, true);
        pushMessage("Helper", "Got it! AI reply coming soon.", false);
    }

    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        this->removeFromParentAndCleanup(true);
    }

public:
    static HelperChatPopup* create(float width = 350.f, float height = 235.f) {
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

        auto spr = ButtonSprite::create("Helper", "goldFont.fnt", "GJ_button_01.png", 0.45f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(MyEditorUI::onOpenHelper)
        );
        btn->setPosition({ winSize.width * 0.25f, winSize.height - 24.f });
        menu->addChild(btn);

        return true;
    }

    void onOpenHelper(CCObject*) {
        if (auto popup = HelperChatPopup::create()) {
            CCScene::get()->addChild(popup, 100);
        }
    }
};
