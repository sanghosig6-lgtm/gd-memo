#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

static char const* TAGS[] = { "BUG", "DECO", "SYNC", "PLAY" };
static ccColor3B const COLORS[] = { {255, 80, 80}, {200, 110, 255}, {70, 180, 255}, {90, 230, 100} };

static int tagOf(matjson::Value const& m) {
    int t = static_cast<int>(m["tag"].asInt().unwrapOr(0));
    return t >= 0 && t < 4 ? t : 0;
}

static std::string keyOf(LevelEditorLayer* editor) {
    return fmt::format("memo-{}", std::string(editor->m_level->m_levelName));
}

static void drawFlags(LevelEditorLayer* editor, std::vector<matjson::Value> const& memos) {
    auto layer = editor->m_objectLayer;
    if (auto old = layer->getChildByID("flags"_spr)) old->removeFromParent();
    auto root = CCNode::create();
    root->setID("flags"_spr);
    layer->addChild(root, 10000);

    int number = 1;
    for (auto const& m : memos) {
        float x = m["x"].asDouble().unwrapOr(0);
        float y = m["y"].asDouble().unwrapOr(150);
        auto c = COLORS[tagOf(m)];
        if (m["done"].asBool().unwrapOr(false)) c = {130, 130, 130};
        auto color = ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, 1.f);

        auto draw = CCDrawNode::create();
        draw->drawSegment({x, y}, {x, y + 45.f}, 1.f, color);
        CCPoint flag[] = { {x, y + 45.f}, {x + 24.f, y + 37.f}, {x, y + 29.f} };
        draw->drawPolygon(flag, 3, color, 0.f, color);
        root->addChild(draw);

        auto label = CCLabelBMFont::create(fmt::format("{}", number++).c_str(), "bigFont.fnt");
        label->setScale(.35f);
        label->setPosition({x, y + 55.f});
        root->addChild(label);
    }
}

static std::vector<matjson::Value> loadMemos(LevelEditorLayer* editor) {
    auto saved = Mod::get()->getSavedValue<matjson::Value>(keyOf(editor), matjson::Value::array());
    if (auto arr = saved.asArray()) return arr.unwrap();
    return {};
}

class MemoPopup : public geode::Popup {
    LevelEditorLayer* m_editor = nullptr;
    std::string m_key;
    std::vector<matjson::Value> m_memos;
    int m_index = 0;
    int m_tag = 0;
    CCLabelBMFont* m_info = nullptr;
    CCLabelBMFont* m_text = nullptr;
    TextInput* m_input = nullptr;

    void save() {
        auto arr = matjson::Value::array();
        for (auto const& m : m_memos) arr.push(m);
        Mod::get()->setSavedValue(m_key, arr);
        drawFlags(m_editor, m_memos);
    }

    void refresh() {
        if (m_memos.empty()) {
            m_info->setString(fmt::format("0 / 0   New: {}", TAGS[m_tag]).c_str());
            m_info->setColor(COLORS[m_tag]);
            m_text->setString("No memo");
        } else {
            auto& m = m_memos[m_index];
            bool done = m["done"].asBool().unwrapOr(false);
            int x = static_cast<int>(m["x"].asDouble().unwrapOr(0));
            m_info->setString(fmt::format("{} / {}  {}  X: {}  {}",
                m_index + 1, m_memos.size(), TAGS[tagOf(m)], x, done ? "DONE" : "TODO").c_str());
            m_info->setColor(COLORS[tagOf(m)]);
            m_text->setString(m["text"].asString().unwrapOr("").c_str());
        }
        m_text->limitLabelWidth(300.f, .6f, .1f);
    }

    float centerX() {
        auto layer = m_editor->m_objectLayer;
        float half = CCDirector::get()->getWinSize().width / 2;
        return (half - layer->getPositionX()) / layer->getScale();
    }

    float centerY() {
        auto layer = m_editor->m_objectLayer;
        float half = CCDirector::get()->getWinSize().height / 2;
        return (half - layer->getPositionY()) / layer->getScale();
    }

    void button(char const* label, float x, float y, std::function<void()> action) {
        auto spr = ButtonSprite::create(label);
        spr->setScale(.55f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [action](auto) { action(); });
        btn->setPosition({x, y});
        m_buttonMenu->addChild(btn);
    }

    bool init(LevelEditorLayer* editor) {
        if (!Popup::init(360.f, 220.f)) return false;
        m_editor = editor;
        m_key = keyOf(editor);
        this->setTitle("Level Memo");

        m_memos = loadMemos(editor);

        m_info = CCLabelBMFont::create("", "bigFont.fnt");
        m_info->setScale(.4f);
        m_info->setPosition({180.f, 175.f});
        m_mainLayer->addChild(m_info);

        m_text = CCLabelBMFont::create("", "bigFont.fnt");
        m_text->setPosition({180.f, 147.f});
        m_mainLayer->addChild(m_text);

        m_input = TextInput::create(300.f, "Write memo");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(80);
        m_input->setPosition({180.f, 108.f});
        m_mainLayer->addChild(m_input);

        button("Add", 55.f, 65.f, [this] {
            auto text = m_input->getString();
            if (text.empty()) return;
            m_memos.push_back(matjson::makeObject({
                {"text", std::string(text)}, {"x", centerX()}, {"y", centerY()},
                {"tag", m_tag}, {"done", false}
            }));
            m_index = m_memos.size() - 1;
            m_input->setString("");
            save();
            refresh();
        });
        button("Tag", 135.f, 65.f, [this] {
            if (m_memos.empty()) {
                m_tag = (m_tag + 1) % 4;
            } else {
                auto& m = m_memos[m_index];
                m_tag = (tagOf(m) + 1) % 4;
                m["tag"] = m_tag;
                save();
            }
            refresh();
        });
        button("Done", 220.f, 65.f, [this] {
            if (m_memos.empty()) return;
            auto& m = m_memos[m_index];
            m["done"] = !m["done"].asBool().unwrapOr(false);
            save();
            refresh();
        });
        button("Delete", 305.f, 65.f, [this] {
            if (m_memos.empty()) return;
            createQuickPopup("Delete", "Delete this memo?", "No", "Yes", [this](auto, bool yes) {
                if (!yes) return;
                m_memos.erase(m_memos.begin() + m_index);
                if (m_index > 0) m_index--;
                save();
                refresh();
            });
        });
        button("Prev", 70.f, 28.f, [this] {
            if (m_index > 0) m_index--;
            refresh();
        });
        button("Go", 180.f, 28.f, [this] {
            if (m_memos.empty()) return;
            auto layer = m_editor->m_objectLayer;
            float x = m_memos[m_index]["x"].asDouble().unwrapOr(0);
            float half = CCDirector::get()->getWinSize().width / 2;
            layer->setPositionX(half - x * layer->getScale());
            if (m_memos[m_index].contains("y")) {
                float y = m_memos[m_index]["y"].asDouble().unwrapOr(0);
                float halfY = CCDirector::get()->getWinSize().height / 2;
                layer->setPositionY(halfY - y * layer->getScale());
            }
            this->onClose(nullptr);
        });
        button("Next", 290.f, 28.f, [this] {
            if (m_index + 1 < static_cast<int>(m_memos.size())) m_index++;
            refresh();
        });

        refresh();
        return true;
    }

public:
    static MemoPopup* create(LevelEditorLayer* editor) {
        auto ret = new MemoPopup();
        if (ret->init(editor)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MemoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;
        drawFlags(editor, loadMemos(editor));

        auto spr = ButtonSprite::create("Memo");
        spr->setScale(.5f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [editor](auto) {
            MemoPopup::create(editor)->show();
        });
        auto menu = CCMenu::create();
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({size.width / 2, size.height - 55.f});
        menu->addChild(btn);
        this->addChild(menu, 100);
        return true;
    }
};
