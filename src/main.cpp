#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

class MemoPopup : public geode::Popup {
    LevelEditorLayer* m_editor = nullptr;
    std::string m_key;
    std::vector<matjson::Value> m_memos;
    int m_index = 0;
    CCLabelBMFont* m_info = nullptr;
    CCLabelBMFont* m_text = nullptr;
    TextInput* m_input = nullptr;

    void save() {
        auto arr = matjson::Value::array();
        for (auto const& m : m_memos) arr.push(m);
        Mod::get()->setSavedValue(m_key, arr);
    }

    void refresh() {
        if (m_memos.empty()) {
            m_info->setString("0 / 0");
            m_text->setString("No memo");
        } else {
            auto& m = m_memos[m_index];
            bool done = m["done"].asBool().unwrapOr(false);
            int x = static_cast<int>(m["x"].asDouble().unwrapOr(0));
            m_info->setString(fmt::format("{} / {}   X: {}   {}",
                m_index + 1, m_memos.size(), x, done ? "DONE" : "TODO").c_str());
            m_text->setString(m["text"].asString().unwrapOr("").c_str());
        }
        m_text->limitLabelWidth(300.f, .6f, .1f);
    }

    float centerX() {
        auto layer = m_editor->m_objectLayer;
        float half = CCDirector::get()->getWinSize().width / 2;
        return (half - layer->getPositionX()) / layer->getScale();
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
        m_key = fmt::format("memo-{}", std::string(editor->m_level->m_levelName));
        this->setTitle("Level Memo");

        auto saved = Mod::get()->getSavedValue<matjson::Value>(m_key, matjson::Value::array());
        if (auto arr = saved.asArray()) m_memos = arr.unwrap();

        m_info = CCLabelBMFont::create("", "goldFont.fnt");
        m_info->setScale(.5f);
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

        button("Add", 70.f, 65.f, [this] {
            auto text = m_input->getString();
            if (text.empty()) return;
            m_memos.push_back(matjson::makeObject({
                {"text", std::string(text)}, {"x", centerX()}, {"done", false}
            }));
            m_index = m_memos.size() - 1;
            m_input->setString("");
            save();
            refresh();
        });
        button("Done", 180.f, 65.f, [this] {
            if (m_memos.empty()) return;
            auto& m = m_memos[m_index];
            m["done"] = !m["done"].asBool().unwrapOr(false);
            save();
            refresh();
        });
        button("Delete", 290.f, 65.f, [this] {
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
