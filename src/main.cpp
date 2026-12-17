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
    CCNode* m_cubeRoot = nullptr;
    HelperMood m_mood = HelperMood::Neutral;
    float m_size = 26.f;

public:
    bool init(float size = 26.f) {
        if (!CCNode::init()) return false;
        m_size = size;
        this->setContentSize({ m_size, m_size });
        this->setAnchorPoint({ 0.5f, 0.5f });

        m_cubeRoot = CCNode::create();
        m_cubeRoot->setPosition({ m_size * 0.5f, m_size * 0.5f });
        this->addChild(m_cubeRoot, 1);

        setMood(HelperMood::Neutral, false);
        return true;
    }

    void setMood(HelperMood mood, bool animate = true) {
        m_mood = mood;
        m_cubeRoot->removeAllChildren();

        ccColor4B borderCol = { 10, 10, 12, 255 };
        ccColor4B bodyCol = { 255, 242, 0, 255 };
        ccColor4B accentCol = { 0, 195, 255, 255 };

        if (m_mood == HelperMood::Happy) {
            bodyCol = { 255, 245, 35, 255 };
            accentCol = { 45, 230, 130, 255 };
        } else if (m_mood == HelperMood::Unhappy) {
            bodyCol = { 215, 200, 50, 255 };
            accentCol = { 80, 145, 220, 255 };
        } else if (m_mood == HelperMood::Love) {
            bodyCol = { 255, 115, 175, 255 };
            accentCol = { 255, 50, 120, 255 };
        }

        float half = m_size * 0.5f;
        float b = 2.f;

        auto addRect = [&](CCNode* parent, float cx, float cy, float w, float h, ccColor4B col, int z) {
            auto r = CCLayerColor::create(col, w, h);
            r->ignoreAnchorPointForPosition(false);
            r->setAnchorPoint({ 0.5f, 0.5f });
            r->setPosition({ cx, cy });
            parent->addChild(r, z);
            return r;
        };

        // Заливка тела куба
        addRect(m_cubeRoot, 0.f, 0.f, m_size - b * 2.f, m_size - b * 2.f, bodyCol, 0);

        // Четыре стороны чёрной рамки
        addRect(m_cubeRoot, 0.f, half - b * 0.5f, m_size, b, borderCol, 2);
        addRect(m_cubeRoot, 0.f, -half + b * 0.5f, m_size, b, borderCol, 2);
        addRect(m_cubeRoot, -half + b * 0.5f, 0.f, b, m_size, borderCol, 2);
        addRect(m_cubeRoot, half - b * 0.5f, 0.f, b, m_size, borderCol, 2);

        float eyeW = 4.f;
        float eyeH = 4.f;
        float eyeX = half * 0.44f;
        float eyeY = half * 0.25f;

        float mouthW = std::max(8.f, m_size * 0.50f);
        float mouthH = 2.5f;
        float mouthY = -half * 0.45f;

        auto drawEyesAndMouth = [&](float eOffsetY, float eHScale, float mOffsetY, float mWScale) {
            float curEyeH = std::max(2.f, eyeH * eHScale);
            float curMouthW = std::max(6.f, mouthW * mWScale);

            addRect(m_cubeRoot, -eyeX, eOffsetY, eyeW + 2.f, curEyeH + 2.f, borderCol, 3);
            addRect(m_cubeRoot, -eyeX, eOffsetY, eyeW, curEyeH, accentCol, 4);

            addRect(m_cubeRoot, eyeX, eOffsetY, eyeW + 2.f, curEyeH + 2.f, borderCol, 3);
            addRect(m_cubeRoot, eyeX, eOffsetY, eyeW, curEyeH, accentCol, 4);

            addRect(m_cubeRoot, 0.f, mOffsetY, curMouthW + 2.f, mouthH + 2.f, borderCol, 3);
            addRect(m_cubeRoot, 0.f, mOffsetY, curMouthW, mouthH, accentCol, 4);
        };

        if (m_mood == HelperMood::Happy) {
            drawEyesAndMouth(eyeY + 0.5f, 0.65f, mouthY + 0.5f, 1.15f);
        } else if (m_mood == HelperMood::Unhappy) {
            drawEyesAndMouth(eyeY - 0.5f, 1.0f, mouthY - 0.5f, 0.75f);
        } else if (m_mood == HelperMood::Love) {
            drawEyesAndMouth(eyeY + 0.5f, 0.80f, mouthY + 0.5f, 1.0f);
        } else {
            drawEyesAndMouth(eyeY, 1.0f, mouthY, 1.0f);
        }

        if (animate) {
            this->stopAllActions();
            this->setScale(1.f);

            auto seq = CCSequence::create(
                CCScaleTo::create(0.08f, 1.15f, 0.85f),
                CCScaleTo::create(0.10f, 0.90f, 1.15f),
                CCScaleTo::create(0.10f, 1.f, 1.f),
                nullptr
            );
            this->runAction(seq);

            if (m_mood == HelperMood::Love) {
                spawnHeart();
            }
        }
    }

    void spawnHeart() {
        auto heart = CCNode::create();
        heart->setPosition({ m_size * 0.5f, m_size + 7.f });
        this->addChild(heart, 10);

        float px = 2.2f;
        ccColor4B fill = { 255, 55, 125, 255 };
        ccColor4B out = { 10, 10, 12, 255 };

        auto addCell = [&](float gx, float gy, ccColor4B col, int z) {
            auto cell = CCLayerColor::create(col, px, px);
            cell->ignoreAnchorPointForPosition(false);
            cell->setAnchorPoint({ 0.5f, 0.5f });
            cell->setPosition({ gx * px, gy * px });
            heart->addChild(cell, z);
        };

        // Пиксельное сердечко 5x4
        addCell(-1.f, 1.f, fill, 1);
        addCell( 1.f, 1.f, fill, 1);
        addCell(-2.f, 0.f, fill, 1);
        addCell(-1.f, 0.f, fill, 1);
        addCell( 0.f, 0.f, fill, 1);
        addCell( 1.f, 0.f, fill, 1);
        addCell( 2.f, 0.f, fill, 1);
        addCell(-1.f,-1.f, fill, 1);
        addCell( 0.f,-1.f, fill, 1);
        addCell( 1.f,-1.f, fill, 1);
        addCell( 0.f,-2.f, fill, 1);

        // Тёмный контур по краям
        addCell(-1.f, 2.f, out, 0);
        addCell( 1.f, 2.f, out, 0);
        addCell( 0.f, 1.f, out, 0);
        addCell(-2.f, 1.f, out, 0);
        addCell( 2.f, 1.f, out, 0);
        addCell(-3.f, 0.f, out, 0);
        addCell( 3.f, 0.f, out, 0);
        addCell(-2.f,-1.f, out, 0);
        addCell( 2.f,-1.f, out, 0);
        addCell(-1.f,-2.f, out, 0);
        addCell( 1.f,-2.f, out, 0);
        addCell( 0.f,-3.f, out, 0);

        auto moveUp = CCMoveBy::create(0.75f, { 0.f, 16.f });
        auto scaleUp = CCScaleTo::create(0.75f, 1.25f);
        auto spawnAct = CCSpawn::create(moveUp, scaleUp, nullptr);
        auto removeAct = CCRemoveSelf::create(true);
        heart->runAction(CCSequence::create(spawnAct, removeAct, nullptr));
    }

    static HelperCubeWidget* create(float size = 26.f) {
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
    bool m_touchRegistered = false;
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

        m_helperCube = HelperCubeWidget::create(24.f);
        m_helperCube->setPosition({ left + 30.f, bottom + height - 25.f });
        this->addChild(m_helperCube, 5);

        auto title = CCLabelBMFont::create("HELPER CHAT", "goldFont.fnt");
        title->setScale(0.62f);
        title->setPosition({ left + width / 2.f + 10.f, bottom + height - 24.f });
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
        float chatHeight = height - 92.f;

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

    void syncTouchDelegate() {
        bool shouldAttach = this->isVisible() && this->getParent() != nullptr;
        if (shouldAttach && !m_touchRegistered) {
            CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
            m_touchRegistered = true;
        } else if (!shouldAttach && m_touchRegistered) {
            CCTouchDispatcher::get()->removeDelegate(this);
            m_touchRegistered = false;
            m_draggingChat = false;
        }
    }

    void onEnter() override {
        CCLayer::onEnter();
        syncTouchDelegate();
    }

    void onExit() override {
        if (m_touchRegistered) {
            CCTouchDispatcher::get()->removeDelegate(this);
            m_touchRegistered = false;
        }
        m_draggingChat = false;
        CCLayer::onExit();
    }

    void setVisible(bool visible) override {
        CCLayer::setVisible(visible);
        syncTouchDelegate();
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
        if (!this->isVisible()) return false;
        m_draggingChat = m_chatRect.containsPoint(touch->getLocation());
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (!this->isVisible() || !m_draggingChat || m_maxScroll <= 0.f) return;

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
        hidePopup();
    }

    void keyBackClicked() override {
        hidePopup();
    }

public:
    void showPopup() {
        this->setVisible(true);
    }

    void hidePopup() {
        this->setVisible(false);
    }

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
    struct Fields {
        Ref<HelperChatPopup> m_chatPopup = nullptr;
    };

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
        auto fields = m_fields.self();
        if (!fields->m_chatPopup) {
            if (auto popup = HelperChatPopup::create()) {
                fields->m_chatPopup = popup;
                if (auto scene = CCScene::get()) {
                    scene->addChild(popup, 100);
                }
            }
        } else {
            if (!fields->m_chatPopup->getParent()) {
                if (auto scene = CCScene::get()) {
                    scene->addChild(fields->m_chatPopup, 100);
                }
            }
            fields->m_chatPopup->showPopup();
        }
    }

    ~MyEditorUI() {
        auto fields = m_fields.self();
        if (fields->m_chatPopup) {
            fields->m_chatPopup->removeFromParentAndCleanup(true);
            fields->m_chatPopup = nullptr;
        }
    }
};
