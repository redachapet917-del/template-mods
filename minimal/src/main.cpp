#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

class AILayoutPopup : public geode::Popup<> {
protected:
    int m_lengthIndex = 1;
    int m_diffIndex = 3;
    bool m_multiGamemode = true;

    CCLabelBMFont* m_lengthLabel = nullptr;
    CCLabelBMFont* m_diffLabel = nullptr;
    CCLabelBMFont* m_modeLabel = nullptr;
    CCLabelBMFont* m_statusLabel = nullptr;
    CCMenuItemSpriteExtra* m_generateBtn = nullptr;

    async::TaskHolder<web::WebResponse> m_webTask;

    const std::vector<std::string> m_lengths = {
        "Tiny (~10s)",
        "Short (~25s)",
        "Medium (~45s)",
        "Long (~1m 15s)",
        "XL (~2m+)"
    };

    const std::vector<std::string> m_difficulties = {
        "Easy (2*)",
        "Normal (3*)",
        "Hard (4-5*)",
        "Harder (6-7*)",
        "Insane (8-9*)",
        "Easy Demon (10*)",
        "Extreme Demon (10*)"
    };

    bool setup() override {
        this->setTitle("AI Layout Generator");

        auto winSize = m_mainLayer->getContentSize();

        // --- LENGTH SELECTOR ---
        auto lenTitle = CCLabelBMFont::create("Length:", "goldFont.fnt");
        lenTitle->setScale(0.65f);
        lenTitle->setPosition({winSize.width / 2, winSize.height - 55.f});
        m_mainLayer->addChild(lenTitle);

        m_lengthLabel = CCLabelBMFont::create(m_lengths[m_lengthIndex].c_str(), "bigFont.fnt");
        m_lengthLabel->setScale(0.55f);
        m_lengthLabel->setPosition({winSize.width / 2, winSize.height - 78.f});
        m_mainLayer->addChild(m_lengthLabel);

        auto lenLeftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        lenLeftSpr->setScale(0.65f);
        auto lenLeftBtn = CCMenuItemSpriteExtra::create(lenLeftSpr, this, menu_selector(AILayoutPopup::onPrevLength));
        lenLeftBtn->setPosition({winSize.width / 2 - 115.f, winSize.height - 78.f});
        m_buttonMenu->addChild(lenLeftBtn);

        auto lenRightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        lenRightSpr->setFlipX(true);
        lenRightSpr->setScale(0.65f);
        auto lenRightBtn = CCMenuItemSpriteExtra::create(lenRightSpr, this, menu_selector(AILayoutPopup::onNextLength));
        lenRightBtn->setPosition({winSize.width / 2 + 115.f, winSize.height - 78.f});
        m_buttonMenu->addChild(lenRightBtn);

        // --- DIFFICULTY SELECTOR ---
        auto diffTitle = CCLabelBMFont::create("Difficulty:", "goldFont.fnt");
        diffTitle->setScale(0.65f);
        diffTitle->setPosition({winSize.width / 2, winSize.height - 110.f});
        m_mainLayer->addChild(diffTitle);

        m_diffLabel = CCLabelBMFont::create(m_difficulties[m_diffIndex].c_str(), "bigFont.fnt");
        m_diffLabel->setScale(0.55f);
        m_diffLabel->setPosition({winSize.width / 2, winSize.height - 133.f});
        m_mainLayer->addChild(m_diffLabel);

        auto diffLeftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        diffLeftSpr->setScale(0.65f);
        auto diffLeftBtn = CCMenuItemSpriteExtra::create(diffLeftSpr, this, menu_selector(AILayoutPopup::onPrevDiff));
        diffLeftBtn->setPosition({winSize.width / 2 - 115.f, winSize.height - 133.f});
        m_buttonMenu->addChild(diffLeftBtn);

        auto diffRightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        diffRightSpr->setFlipX(true);
        diffRightSpr->setScale(0.65f);
        auto diffRightBtn = CCMenuItemSpriteExtra::create(diffRightSpr, this, menu_selector(AILayoutPopup::onNextDiff));
        diffRightBtn->setPosition({winSize.width / 2 + 115.f, winSize.height - 133.f});
        m_buttonMenu->addChild(diffRightBtn);

        // --- GAMEMODE STYLE TOGGLE ---
        m_modeLabel = CCLabelBMFont::create("Modes: Multi (Cube/Ship/Wave/Ball)", "chatFont.fnt");
        m_modeLabel->setScale(0.75f);
        m_modeLabel->setPosition({winSize.width / 2 - 15.f, winSize.height - 168.f});
        m_mainLayer->addChild(m_modeLabel);

        auto toggleSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        toggleSpr->setScale(0.65f);
        auto toggleBtn = CCMenuItemSpriteExtra::create(toggleSpr, this, menu_selector(AILayoutPopup::onToggleMode));
        toggleBtn->setPosition({winSize.width / 2 + 115.f, winSize.height - 168.f});
        m_buttonMenu->addChild(toggleBtn);

        // --- STATUS LABEL ---
        m_statusLabel = CCLabelBMFont::create("Set your API key in Geode Mod Settings", "chatFont.fnt");
        m_statusLabel->setScale(0.65f);
        m_statusLabel->setColor({200, 220, 255});
        m_statusLabel->setPosition({winSize.width / 2, 58.f});
        m_mainLayer->addChild(m_statusLabel);

        // --- GENERATE BUTTON ---
        auto genSpr = ButtonSprite::create("Generate", "goldFont.fnt", "GJ_button_01.png", 0.85f);
        m_generateBtn = CCMenuItemSpriteExtra::create(genSpr, this, menu_selector(AILayoutPopup::onGenerate));
        m_generateBtn->setPosition({winSize.width / 2, 28.f});
        m_buttonMenu->addChild(m_generateBtn);

        return true;
    }

    void updateLabels() {
        m_lengthLabel->setString(m_lengths[m_lengthIndex].c_str());
        m_diffLabel->setString(m_difficulties[m_diffIndex].c_str());
    }

    void onPrevLength(CCObject*) {
        m_lengthIndex = (m_lengthIndex - 1 + m_lengths.size()) % m_lengths.size();
        updateLabels();
    }

    void onNextLength(CCObject*) {
        m_lengthIndex = (m_lengthIndex + 1) % m_lengths.size();
        updateLabels();
    }

    void onPrevDiff(CCObject*) {
        m_diffIndex = (m_diffIndex - 1 + m_difficulties.size()) % m_difficulties.size();
        updateLabels();
    }

    void onNextDiff(CCObject*) {
        m_diffIndex = (m_diffIndex + 1) % m_difficulties.size();
        updateLabels();
    }

    void onToggleMode(CCObject* sender) {
        m_multiGamemode = !m_multiGamemode;
        auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
        auto sprName = m_multiGamemode ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png";
        auto newSpr = CCSprite::createWithSpriteFrameName(sprName);
        newSpr->setScale(0.65f);
        btn->setNormalImage(newSpr);
        m_modeLabel->setString(m_multiGamemode ? "Modes: Multi (Cube/Ship/Wave/Ball)" : "Modes: Cube Focus");
    }

    void onGenerate(CCObject*) {
        auto apiKey = Mod::get()->getSettingValue<std::string>("api-key");
        auto apiUrl = Mod::get()->getSettingValue<std::string>("api-url");
        auto modelName = Mod::get()->getSettingValue<std::string>("model-name");

        if (apiKey.empty()) {
            m_statusLabel->setString("Error: Add your API Key in Mod Settings!");
            m_statusLabel->setColor({255, 100, 100});
            return;
        }

        m_generateBtn->setEnabled(false);
        m_statusLabel->setString("Generating layout with AI... please wait...");
        m_statusLabel->setColor({255, 255, 120});

        std::string prompt = fmt::format(
            "You are a Geometry Dash 2.2 level creator. Output ONLY a valid Geometry Dash level object string "
            "(format: 1,OBJ_ID,2,X,3,Y; separated by semicolons, NO markdown, NO explanation, NO backticks). "
            "Create a playable, fun, rate-worthy layout. Length: {}. Difficulty: {}. Gamemodes: {}. "
            "Use standard IDs: 1=block, 8=spike, 35=yellow pad, 36=yellow orb, 84=blue orb, "
            "12=cube portal, 13=ship portal, 47=ball portal, 660=wave portal, 200=slow, 201=normal, 202=fast. "
            "Start at X=300, ground Y=15 (each grid block is 30 units). Ensure jumps are physically clearable.",
            m_lengths[m_lengthIndex],
            m_difficulties[m_diffIndex],
            m_multiGamemode ? "Cube, Ship, Wave, Ball with speed & gravity portals" : "Cube only"
        );

        matjson::Value body = matjson::makeObject({
            {"model", modelName},
            {"messages", matjson::makeArray({
                matjson::makeObject({
                    {"role", "user"},
                    {"content", prompt}
                })
            })},
            {"temperature", 0.7}
        });

        auto req = web::WebRequest();
        req.header("Authorization", fmt::format("Bearer {}", apiKey));
        req.header("Content-Type", "application/json");
        req.bodyJSON(body);

        m_webTask.spawn(
            req.post(apiUrl),
            [this](web::WebResponse res) {
                m_generateBtn->setEnabled(true);
                if (!res.ok()) {
                    m_statusLabel->setString(fmt::format("HTTP Error: {}", res.code()).c_str());
                    m_statusLabel->setColor({255, 100, 100});
                    return;
                }

                auto jsonRes = res.json();
                if (!jsonRes) {
                    m_statusLabel->setString("Failed to parse AI JSON response.");
                    m_statusLabel->setColor({255, 100, 100});
                    return;
                }

                auto json = jsonRes.unwrap();
                auto contentRes = json["choices"][0]["message"]["content"].asString();
                if (!contentRes) {
                    m_statusLabel->setString("Unexpected API response format.");
                    m_statusLabel->setColor({255, 100, 100});
                    return;
                }

                std::string objString = contentRes.unwrap();
                // Clean any accidental markdown code fences
                if (auto pos = objString.find("```"); pos != std::string::npos) {
                    objString.erase(0, pos + 3);
                    if (auto endPos = objString.rfind("```"); endPos != std::string::npos) {
                        objString.erase(endPos);
                    }
                }

                auto editor = LevelEditorLayer::get();
                if (editor && editor->m_editorUI) {
                    editor->m_editorUI->pasteObjects(objString, false, false);
                    editor->m_editorUI->deselectAll();
                    m_statusLabel->setString("Layout spawned in editor!");
                    m_statusLabel->setColor({100, 255, 120});
                } else {
                    m_statusLabel->setString("Error: Editor not active.");
                    m_statusLabel->setColor({255, 100, 100});
                }
            }
        );
    }

public:
    static AILayoutPopup* create() {
        auto ret = new AILayoutPopup();
        if (ret->initAnchored(340.f, 235.f)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MyEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto btnSpr = ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_04.png", 0.65f);
        auto aiBtn = CCMenuItemSpriteExtra::create(
            btnSpr,
            this,
            menu_selector(MyEditorUI::onOpenAILayoutPopup)
        );
        aiBtn->setID("ai-layout-generator-btn"_spr);

        if (auto menu = this->getChildByID("editor-buttons-menu")) {
            menu->addChild(aiBtn);
            menu->updateLayout();
        } else {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto fallbackMenu = CCMenu::create();
            fallbackMenu->setPosition({winSize.width - 45.f, winSize.height - 95.f});
            fallbackMenu->addChild(aiBtn);
            this->addChild(fallbackMenu);
        }

        return true;
    }

    void onOpenAILayoutPopup(CCObject*) {
        AILayoutPopup::create()->show();
    }
};
