#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <algorithm>
#include <cctype>
#include <vector>

using namespace geode::prelude;

struct ChatMsg {
    std::string sender;
    std::string text;
    bool isUser;
};

enum class HelperMood {
    Neutral,
    Happy,
    Unhappy,
    Love
};

static std::string toLowerCopy(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

class ScissorChatNode : public CCNode {
public:
    CCRect m_scissorRect;

    void visit() override {
        glEnable(GL_SCISSOR_TEST);

        auto glView = CCEGLView::get();
        auto winSize = CCDirector::get()->getWinSize();
        auto frameSize = glView->getFrameSize();
        float scaleX = frameSize.width / winSize.width;
        float scaleY = frameSize.height / winSize.height;

        GLint sx = static_cast<GLint>(m_scissorRect.origin.x * scaleX);
        GLint sy = static_cast<GLint>(m_scissorRect.origin.y * scaleY);
        GLsizei sw = static_cast<GLsizei>(m_scissorRect.size.width * scaleX);
        GLsizei sh = static_cast<GLsizei>(m_scissorRect.size.height * scaleY);

        glScissor(sx, sy, sw, sh);
        CCNode::visit();
        glDisable(GL_SCISSOR_TEST);
    }
};

class HelperCubeWidget : public CCNode {
protected:
    CCScale9Sprite* m_cubeBody = nullptr;
    CCNode* m_faceLayer = nullptr;
    HelperMood m_mood = HelperMood::Neutral;
    float m_size = 34.f;

public:
    bool init(float size = 34.f) {
        if (!CCNode::init()) return false;
        m_size = size;
        this->setContentSize({ m_size, m_size });

        m_cubeBody = CCScale9Sprite::create("square02b_001.png");
        m_cubeBody->setContentSize({ m_size, m_size });
        m_cubeBody->setAnchorPoint({ 0.5f, 0.5f });
        m_cubeBody->setPosition({ m_size / 2.f, m_size / 2.f });
        m_cubeBody->setColor({ 70, 210, 95 });
        m_cubeBody->setOpacity(240);
        this->addChild(m_cubeBody, 0);

        m_faceLayer = CCNode::create();
        m_faceLayer->setPosition({ m_size / 2.f, m_size / 2.f });
        this->addChild(m_faceLayer, 1);

        setMood(HelperMood::Neutral, false);
        return true;
    }

    void setMood(HelperMood mood, bool animate = true) {
        m_mood = mood;
        m_faceLayer->removeAllChildren();

        // Цвет куба под настроение
        switch (m_mood) {
            case HelperMood::Happy:
                m_cubeBody->setColor({ 80, 230, 105 });
                break;
            case HelperMood::Unhappy:
                m_cubeBody->setColor({ 95, 120, 175 });
                break;
            case HelperMood::Love:
                m_cubeBody->setColor({ 235, 95, 155 });
                break;
            case HelperMood::Neutral:
            default:
                m_cubeBody->setColor({ 70, 210, 95 });
                break;
        }

        // Глаза из GD (белые квадратики/иконки как у классических кубов GD)
        auto makeEye = [&](float x, float y, float w, float h, ccColor3B col = { 255, 255, 255 }) {
            auto eye = CCLayerColor::create(col, w, h);
            eye->setAnchorPoint({ 0.5f, 0.5f });
            eye->setPosition({ x, y });
            m_faceLayer->addChild(eye, 2);
            return eye;
        };

        auto makePupil = [&](float x, float y, float w, float h, ccColor3B col = { 20, 20, 25 }) {
            auto p = CCLayerColor::create(col, w, h);
            p->setAnchorPoint({ 0.5f, 0.5f });
            p->setPosition({ x, y });
            m_faceLayer->addChild(p, 3);
            return p;
        };

        float eyeOffsetX = m_size * 0.20f;
        float eyeOffsetY = m_size * 0.06f;

        if (m_mood == HelperMood::Happy) {
            // Радостные прищуренные/сияющие глазки и улыбка
            makeEye(-eyeOffsetX, eyeOffsetY + 1.f, 7.f, 5.f, { 255, 250, 140 });
            makeEye(eyeOffsetX, eyeOffsetY + 1.f, 7.f, 5.f, { 255, 250, 140 });
            makePupil(-eyeOffsetX, eyeOffsetY + 2.f, 5.f, 2.f, { 40, 120, 50 });
            makePupil(eyeOffsetX, eyeOffsetY + 2.f, 5.f, 2.f, { 40, 120, 50 });

            auto smile = CCLayerColor::create({ 255, 255, 255 }, 11.f, 2.5f);
            smile->setAnchorPoint({ 0.5f, 0.5f });
            smile->setPosition({ 0.f, -m_size * 0.22f });
            m_faceLayer->addChild(smile, 2);
        }
        else if (m_mood == HelperMood::Unhappy) {
            // Грустные глаза со зрачками вниз и опущенные уголки
            makeEye(-eyeOffsetX, eyeOffsetY - 1.f, 7.f, 7.f, { 220, 230, 255 });
            makeEye(eyeOffsetX, eyeOffsetY - 1.f, 7.f, 7.f, { 220, 230, 255 });
            makePupil(-eyeOffsetX, eyeOffsetY - 2.5f, 3.5f, 3.5f);
            makePupil(eyeOffsetX, eyeOffsetY - 2.5f, 3.5f, 3.5f);

            auto frown = CCLayerColor::create({ 210, 220, 245 }, 9.f, 2.f);
            frown->setAnchorPoint({ 0.5f, 0.5f });
            frown->setPosition({ 0.f, -m_size * 0.24f });
            m_faceLayer->addChild(frown, 2);
        }
        else if (m_mood == HelperMood::Love) {
            // Влюблённые глазки
            makeEye(-eyeOffsetX, eyeOffsetY + 1.f, 7.5f, 7.5f, { 255, 190, 220 });
            makeEye(eyeOffsetX, eyeOffsetY + 1.f, 7.5f, 7.5f, { 255, 190, 220 });
            makePupil(-eyeOffsetX, eyeOffsetY + 1.5f, 4.f, 4.f, { 210, 35, 95 });
            makePupil(eyeOffsetX, eyeOffsetY + 1.5f, 4.f, 4.f, { 210, 35, 95 });

            auto heartLbl = CCLabelBMFont::create("<3", "goldFont.fnt");
            heartLbl->setScale(0.35f);
            heartLbl->setColor({ 255, 95, 150 });
            heartLbl->setPosition({ 0.f, -m_size * 0.22f });
            m_faceLayer->addChild(heartLbl, 3);
        }
        else {
            // Обычные глаза куба GD
            makeEye(-eyeOffsetX, eyeOffsetY, 7.f, 7.f);
            makeEye(eyeOffsetX, eyeOffsetY, 7.f, 7.f);
            makePupil(-eyeOffsetX + 0.5f, eyeOffsetY, 3.5f, 3.5f);
            makePupil(eyeOffsetX + 0.5f, eyeOffsetY, 3.5f, 3.5f);
        }

        if (animate) {
            m_cubeBody->stopAllActions();
            m_faceLayer->stopAllActions();
            m_cubeBody->setScale(1.f);
            m_faceLayer->setScale(1.f);

            auto stretch = CCScaleTo::create(0.08f, 1.15f, 0.85f);
            auto jumpUp = CCScaleTo::create(0.10f, 0.90f, 1.15f);
            auto back = CCScaleTo::create(0.10f, 1.f, 1.f);
            auto seq = CCSequence::create(stretch, jumpUp, back, nullptr);
            m_cubeBody->runAction(seq);
            m_faceLayer->runAction(seq->copy());

            if (m_mood == HelperMood::Love) {
                spawnHeart();
            }
        }
    }

    void spawnHeart() {
        CCNode* heartNode = nullptr;
        if (auto spr = CCSprite::createWithSpriteFrameName("gj_heart_001.png")) {
            spr->setScale(0.75f);
            heartNode = spr;
        } else {
            auto lbl = CCLabelBMFont::create("<3", "goldFont.fnt");
            lbl->setScale(0.55f);
            lbl->setColor({ 255, 80, 140 });
            heartNode = lbl;
        }

        heartNode->setPosition({ m_size / 2.f, m_size + 2.f });
        this->addChild(heartNode, 10);

        auto moveUp = CCMoveBy::create(0.75f, { 0.f, 26.f });
        auto fadeOut = CCFadeOut::create(0.75f);
        auto spawnAct = CCSpawn::create(moveUp, fadeOut, nullptr);
        auto removeAct = CCRemoveSelf::create(true);
        heartNode->runAction(CCSequence::create(spawnAct, removeAct, nullptr));
    }

    static HelperCubeWidget* create(float size = 34.f) {
        auto ret = new HelperCubeWidget();
        if (ret && ret->init(size)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class HelperChatPopup : public CCLayer {
protected:
    TextInput* m_input = nullptr;
    ScissorChatNode* m_messagesContainer = nullptr;
    HelperCubeWidget* m_helperCube = nullptr;
    CCRect m_chatRect;
    float m_scrollOffset = 0.f;
    float m_maxScroll = 0.f;
    bool m_draggingChat = false;
    std::vector<ChatMsg> m_history;

    bool init(float width, float height) {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::get()->getWinSize();

        auto dim = CCLayerColor::create({ 0, 0, 0, 140 }, winSize.width, winSize.height);
        this->addChild(dim, 0);

        float left = (winSize.width - width) / 2.f;
        float bottom = (winSize.height - height) / 2.f;

        auto panel = CCScale9Sprite::create("GJ_square01.png");
        panel->setContentSize({ width, height });
        panel->setAnchorPoint({ 0.f, 0.f });
        panel->setPosition({ left, bottom });
        this->addChild(panel, 1);

        // Куб-помощник в шапке окна
        m_helperCube = HelperCubeWidget::create(28.f);
        m_helperCube->setAnchorPoint({ 0.5f, 0.5f });
        m_helperCube->setPosition({ left + 30.f, bottom + height - 20.f });
        this->addChild(m_helperCube, 5);

        auto title = CCLabelBMFont::create("HELPER CHAT", "goldFont.fnt");
        title->setScale(0.65f);
        title->setPosition({ left + width / 2.f + 8.f, bottom + height - 18.f });
        this->addChild(title, 3);

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        this->addChild(menu, 6);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.72f);
        auto closeBtn = CCMenuItemSpriteExtra::create(
            closeSpr, this, menu_selector(HelperChatPopup::onClose)
        );
        closeBtn->setPosition({ left + width - 10.f, bottom + height - 10.f });
        menu->addChild(closeBtn);

        float bottomBarY = bottom + 26.f;
        float sendBtnWidth = 56.f;
        float inputWidth = width - sendBtnWidth - 36.f;

        m_input = TextInput::create(inputWidth, "Message...", "chatFont.fnt");
        m_input->setAnchorPoint({ 0.f, 0.5f });
        m_input->setPosition({ left + 14.f, bottomBarY });
        this->addChild(m_input, 5);

        auto sendSpr = ButtonSprite::create("Send", "goldFont.fnt", "GJ_button_01.png", 0.55f);
        auto sendBtn = CCMenuItemSpriteExtra::create(
            sendSpr, this, menu_selector(HelperChatPopup::onSend)
        );
        sendBtn->setPosition({ left + width - 34.f, bottomBarY });
        menu->addChild(sendBtn);

        float chatLeft = left + 14.f;
        float chatBottom = bottom + 48.f;
        float chatWidth = width - 28.f;
        float chatHeight = height - 84.f;

        m_chatRect = { chatLeft, chatBottom, chatWidth, chatHeight };

        auto chatBg = CCScale9Sprite::create("square02b_001.png");
        chatBg->setColor({ 15, 18, 24 });
        chatBg->setOpacity(185);
        chatBg->setContentSize({ chatWidth, chatHeight });
        chatBg->setAnchorPoint({ 0.f, 0.f });
        chatBg->setPosition({ chatLeft, chatBottom });
        this->addChild(chatBg, 2);

        m_messagesContainer = new ScissorChatNode();
        m_messagesContainer->init();
        m_messagesContainer->autorelease();
        m_messagesContainer->m_scissorRect = { chatLeft + 2.f, chatBottom + 2.f, chatWidth - 4.f, chatHeight - 4.f };
        m_messagesContainer->setPosition({ 0.f, 0.f });
        this->addChild(m_messagesContainer, 4);

        pushMessage("Helper", "Try: Happy, Unhappy, or Love!", false);

        this->setKeypadEnabled(true);
        return true;
    }

    void onEnter() override {
        CCLayer::onEnter();
        CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
    }

    void onExit() override {
        CCTouchDispatcher::get()->removeDelegate(this);
        CCLayer::onExit();
    }

    void pushMessage(std::string const& sender, std::string const& text, bool isUser) {
        m_history.push_back({ sender, text, isUser });
        rebuildMessages();
    }

    void rebuildMessages() {
        m_messagesContainer->removeAllChildren();

        float padX = 8.f;
        float bubbleMaxW = m_chatRect.size.width * 0.78f;
        float topLimit = m_chatRect.origin.y + m_chatRect.size.height - 4.f;
        float bottomLimit = m_chatRect.origin.y + 4.f;
        float y = topLimit - 4.f + m_scrollOffset;
        float totalContentHeight = 8.f;

        for (auto const& msg : m_history) {
            std::string header = msg.isUser ? "You" : msg.sender;
            auto nameLbl = CCLabelBMFont::create(header.c_str(), "goldFont.fnt");
            nameLbl->setScale(0.36f);
            nameLbl->setAnchorPoint({ msg.isUser ? 1.f : 0.f, 1.f });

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

            float boxBottom = y - boxH;
            totalContentHeight += (boxH + 8.f);

            if (y >= bottomLimit - boxH && boxBottom <= topLimit + boxH) {
                auto bubble = CCScale9Sprite::create("square02b_001.png");
                bubble->setContentSize({ boxW, boxH });
                bubble->setAnchorPoint({ 0.f, 1.f });
                bubble->setPosition({ boxX, y });
                bubble->setOpacity(160);
                bubble->setColor(msg.isUser ? ccColor3B{ 45, 75, 120 } : ccColor3B{ 35, 55, 45 });
                m_messagesContainer->addChild(bubble);

                nameLbl->setPosition({
                    msg.isUser ? (boxX + boxW - 7.f) : (boxX + 7.f),
                    y - 4.f
                });
                m_messagesContainer->addChild(nameLbl);

                bodyLbl->setPosition({ boxX + 7.f, y - 4.f - nameH });
                m_messagesContainer->addChild(bodyLbl);
            }

            y -= (boxH + 8.f);
        }

        m_maxScroll = std::max(0.f, totalContentHeight - m_chatRect.size.height);
        m_scrollOffset = std::clamp(m_scrollOffset, 0.f, m_maxScroll);

        if (m_maxScroll > 0.f) {
            float trackH = m_chatRect.size.height - 12.f;
            float thumbH = std::max(18.f, trackH * (m_chatRect.size.height / totalContentHeight));
            float ratio = m_scrollOffset / m_maxScroll;
            float thumbY = m_chatRect.origin.y + 6.f + (trackH - thumbH) * (1.f - ratio);

            auto thumb = CCLayerColor::create({ 220, 220, 220, 140 }, 4.f, thumbH);
            thumb->setPosition({ m_chatRect.origin.x + m_chatRect.size.width - 6.f, thumbY });
            m_messagesContainer->addChild(thumb, 10);
        }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        m_draggingChat = m_chatRect.containsPoint(touch->getLocation());
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (!m_draggingChat || m_maxScroll <= 0.f) return;

        float dy = touch->getLocation().y - touch->getPreviousLocation().y;
        m_scrollOffset = std::clamp(m_scrollOffset - dy, 0.f, m_maxScroll);
        rebuildMessages();
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        m_draggingChat = false;
    }

    void onSend(CCObject*) {
        std::string text = m_input->getString();
        if (text.empty()) return;

        m_input->setString("");
        pushMessage("You", text, true);

        std::string cmd = toLowerCopy(text);
        if (cmd == "happy") {
            if (m_helperCube) m_helperCube->setMood(HelperMood::Happy, true);
            pushMessage("Helper", "Yay! Building cool levels makes me happy!", false);
        }
        else if (cmd == "unhappy") {
            if (m_helperCube) m_helperCube->setMood(HelperMood::Unhappy, true);
            pushMessage("Helper", "Aww... too many ungrouped objects...", false);
        }
        else if (cmd == "love") {
            if (m_helperCube) m_helperCube->setMood(HelperMood::Love, true);
            pushMessage("Helper", "Sending love to creators!", false);
        }
        else {
            pushMessage("Helper", "Got it! Try commands: Happy, Unhappy, Love.", false);
        }

        m_scrollOffset = m_maxScroll;
        rebuildMessages();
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
