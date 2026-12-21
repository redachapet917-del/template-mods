#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

// ==========================================
// 1. AI LAYOUT GENERATOR POPUP (EDITOR)
// ==========================================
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

        // Length Selector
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

        // Difficulty Selector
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

        // Gamemode Style Toggle
        m_modeLabel = CCLabelBMFont::create("Modes: Multi (Cube/Ship/Wave/Ball)", "chatFont.fnt");
        m_modeLabel->setScale(0.75f);
        m_modeLabel->setPosition({winSize.width / 2 - 15.f, winSize.height - 168.f});
        m_mainLayer->addChild(m_modeLabel);

        auto toggleSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        toggleSpr->setScale(0.65f);
        auto toggleBtn = CCMenuItemSpriteExtra::create(toggleSpr, this, menu_selector(AILayoutPopup::onToggleMode));
        toggleBtn->setPosition({winSize.width / 2 + 115.f, winSize.height - 168.f});
        m_buttonMenu->addChild(toggleBtn);

        // Status Label
        m_statusLabel = CCLabelBMFont::create("Set your Gemini API key in Mod Settings", "chatFont.fnt");
        m_statusLabel->setScale(0.65f);
        m_statusLabel->setColor({200, 220, 255});
        m_statusLabel->setPosition({winSize.width / 2, 58.f});
        m_mainLayer->addChild(m_statusLabel);

        // Generate Button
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
                if (auto pos = objString.find("```"); pos != std::string::npos) {
                    objString.erase(0, pos + 3);
                    if (auto endPos = objString.rfind("```"); endPos != std::string::npos) {
                        objString.erase(endPos);
                    }
                }

                // Strip optional Markdown fences and a language tag before pasting.
                auto firstFence = objString.find("```");
                if (firstFence != std::string::npos) {
                    auto lineEnd = objString.find('\n', firstFence);
                    if (lineEnd != std::string::npos) {
                        objString.erase(firstFence, lineEnd - firstFence + 1);
                    } else {
                        objString.erase(firstFence, 3);
                    }
                    auto endFence = objString.rfind("```");
                    if (endFence != std::string::npos) objString.erase(endFence);
                }

                // Trim whitespace returned by the model.
                auto first = objString.find_first_not_of(" \t\r\n");
                auto last = objString.find_last_not_of(" \t\r\n");
                if (first == std::string::npos || last == std::string::npos) {
                    m_statusLabel->setString("AI returned an empty layout.");
                    m_statusLabel->setColor({255, 100, 100});
                    return;
                }
                objString = objString.substr(first, last - first + 1);

                if (objString.find("1,") == std::string::npos) {
                    m_statusLabel->setString("AI response is not a valid object string.");
                    m_statusLabel->setColor({255, 100, 100});
                    return;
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
// ==========================================
// 2. PLAYER SUGGESTION POPUP (MAIN MENU)
// ==========================================
class SuggestionPopup : public geode::Popup<> {
protected:
TextInput* m_input = nullptr;
CCLabelBMFont* m_status = nullptr;
async::TaskHolder<web::WebResponse> m_task;
bool setup() override {
this->setTitle("Suggest an Update");
auto size = m_mainLayer->getContentSize();
m_input = TextInput::create(280.f, "Describe your feature or layout idea...");
m_input->setPosition({size.width / 2, size.height / 2 + 15.f});
m_mainLayer->addChild(m_input);
m_status = CCLabelBMFont::create("", "chatFont.fnt");
m_status->setScale(0.65f);
m_status->setPosition({size.width / 2, 55.f});
m_mainLayer->addChild(m_status);
auto sendSpr = ButtonSprite::create("Send", "goldFont.fnt", "GJ_button_01.png", 0.8f);
auto sendBtn = CCMenuItemSpriteExtra::create(sendSpr, this, menu_selector(SuggestionPopup::onSend));
sendBtn->setPosition({size.width / 2, 26.f});
m_buttonMenu->addChild(sendBtn);
return true;
}
void onSend(CCObject*) {
auto text = m_input->getString();
auto webhook = Mod::get()->getSettingValue<std::string>("suggestion-webhook");
if (text.empty()) {
m_status->setString("Enter a suggestion first!");
return;
}
if (webhook.empty()) {
m_status->setString("Suggestion webhook not configured.");
return;
}
m_status->setString("Sending...");
matjson::Value payload = matjson::makeObject({
{"content", fmt::format("New Mod Suggestion:\n{}", text)}
});
auto req = web::WebRequest();
req.header("Content-Type", "application/json");
req.bodyJSON(payload);
m_task.spawn(req.post(webhook), [this](web::WebResponse res) {
m_status->setString(res.ok() ? "Suggestion sent! Thank you!" : "Failed to send.");
});
}
public:
static SuggestionPopup* create() {
auto ret = new SuggestionPopup();
if (ret->initAnchored(320.f, 180.f)) {
ret->autorelease();
return ret;
}
delete ret;
return nullptr;
}
};
// ==========================================
// 3. ADMIN REMOTE CODE PUSH POPUP (MAIN MENU)
// ==========================================
class AdminPushPopup : public geode::Popup<> {
protected:
TextInput* m_filePathInput = nullptr;
TextInput* m_codeInput = nullptr;
CCLabelBMFont* m_status = nullptr;
async::TaskHolder<web::WebResponse> m_task;
bool setup() override {
this->setTitle("Admin: Push Code Update");
auto size = m_mainLayer->getContentSize();
m_filePathInput = TextInput::create(300.f, "File path (e.g. minimal/src/main.cpp)");
m_filePathInput->setString("minimal/src/main.cpp");
m_filePathInput->setPosition({size.width / 2, size.height - 55.f});
m_mainLayer->addChild(m_filePathInput);
m_codeInput = TextInput::create(300.f, "Paste replacement C++ / JSON code...");
m_codeInput->setPosition({size.width / 2, size.height / 2 - 5.f});
m_mainLayer->addChild(m_codeInput);
m_status = CCLabelBMFont::create("Commits trigger GitHub Actions auto-build", "chatFont.fnt");
m_status->setScale(0.6f);
m_status->setPosition({size.width / 2, 52.f});
m_mainLayer->addChild(m_status);
auto pushSpr = ButtonSprite::create("Commit & Build", "goldFont.fnt", "GJ_button_01.png", 0.8f);
auto pushBtn = CCMenuItemSpriteExtra::create(pushSpr, this, menu_selector(AdminPushPopup::onPush));
pushBtn->setPosition({size.width / 2, 25.f});
m_buttonMenu->addChild(pushBtn);
return true;
}
void onPush(CCObject*) {
auto token = Mod::get()->getSettingValue<std::string>("admin-token");
auto repo = Mod::get()->getSettingValue<std::string>("github-repo");
auto path = m_filePathInput->getString();
auto newCode = m_codeInput->getString();
if (token.empty() || newCode.empty()) {
m_status->setString("Missing Admin Token or code!");
return;
}
m_status->setString("Fetching file SHA from GitHub...");
std::string apiUrl = fmt::format("https://api.github.com/repos/{}/contents/{}", repo, path);
auto getReq = web::WebRequest();
getReq.header("Authorization", fmt::format("Bearer {}", token));
getReq.header("User-Agent", "Geode-AI-Layout-Mod");
getReq.header("Accept", "application/vnd.github+json");
m_task.spawn(getReq.get(apiUrl), [this, apiUrl, token, newCode](web::WebResponse res) {
if (!res.ok()) {
m_status->setString(fmt::format("GitHub read failed: HTTP {}", res.code()).c_str());
return;
}
auto jsonRes = res.json();
if (!jsonRes) {
m_status->setString("GitHub returned invalid JSON.");
return;
}
auto shaRes = jsonRes.unwrap()["sha"].asString();
if (!shaRes || shaRes.unwrap().empty()) {
m_status->setString("GitHub response did not contain a file SHA.");
return;
}
auto sha = shaRes.unwrap();
std::string encoded = geode::utils::base64::encode(newCode);
matjson::Value putBody = matjson::makeObject({
{"message", "Admin in-game live code update"},
{"content", encoded},
{"sha", sha}
});
auto putReq = web::WebRequest();
putReq.header("Authorization", fmt::format("Bearer {}", token));
putReq.header("User-Agent", "Geode-AI-Layout-Mod");
putReq.header("Accept", "application/vnd.github+json");
putReq.header("Content-Type", "application/json");
putReq.bodyJSON(putBody);
m_status->setString("Pushing commit to GitHub...");
m_task.spawn(putReq.put(apiUrl), [this](web::WebResponse putRes) {
m_status->setString(putRes.ok() ? "Pushed! GitHub Actions compiling..." :
fmt::format("GitHub commit failed: HTTP {}", putRes.code()).c_str());
});
});
}
public:
static AdminPushPopup* create() {
auto ret = new AdminPushPopup();
if (ret->initAnchored(350.f, 220.f)) {
ret->autorelease();
return ret;
}
delete ret;
return nullptr;
}
};
// ==========================================
// 4. HOOKS (EDITOR & MAIN MENU)
// ==========================================
class $modify(MyEditorUI, EditorUI) {
bool init(LevelEditorLayer* editorLayer) {
if (!EditorUI::init(editorLayer)) return false;
auto winSize = CCDirector::sharedDirector()->getWinSize();
auto menu = CCMenu::create();
menu->setPosition({winSize.width - 35.f, winSize.height / 2 + 40.f});
menu->setID("ai-layout-menu"_spr);
auto btnSpr = ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_04.png", 0.7f);
auto aiBtn = CCMenuItemSpriteExtra::create(
btnSpr,
this,
menu_selector(MyEditorUI::onOpenAILayoutPopup)
);
aiBtn->setID("ai-layout-generator-btn"_spr);
menu->addChild(aiBtn);
this->addChild(menu, 100);
return true;
}
void onOpenAILayoutPopup(CCObject*) {
AILayoutPopup::create()->show();
}
};
class $modify(MyMenuLayer, MenuLayer) {
bool init() {
if (!MenuLayer::init()) return false;
auto winSize = CCDirector::sharedDirector()->getWinSize();
auto menu = CCMenu::create();
menu->setPosition({45.f, winSize.height / 2});
menu->setID("ai-mod-main-menu"_spr);
auto suggestSpr = ButtonSprite::create("Suggest", "goldFont.fnt", "GJ_button_05.png", 0.55f);
auto suggestBtn = CCMenuItemSpriteExtra::create(suggestSpr, this, menu_selector(MyMenuLayer::onSuggest));
suggestBtn->setPosition({0.f, 20.f});
menu->addChild(suggestBtn);
if (!Mod::get()->getSettingValue<std::string>("admin-token").empty()) {
auto adminSpr = ButtonSprite::create("Admin", "goldFont.fnt", "GJ_button_06.png", 0.55f);
auto adminBtn = CCMenuItemSpriteExtra::create(adminSpr, this, menu_selector(MyMenuLayer::onAdmin));
adminBtn->setPosition({0.f, -20.f});
menu->addChild(adminBtn);
}
this->addChild(menu, 100);
return true;
}
void onSuggest(CCObject*) { SuggestionPopup::create()->show(); }
void onAdmin(CCObject*) { AdminPushPopup::create()->show(); }
};
