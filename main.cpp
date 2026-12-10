// GriefBot : bot d'enregistrement et de lecture de clics pour Geometry Dash (mod Geode)
// Boutons REC / PLAY / STOP ajoutés dans le menu pause.

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <fstream>
#include <algorithm>
#include <filesystem>

using namespace geode::prelude;

// Décalage (en frames) appliqué à la lecture. Si le bot saute
// systématiquement trop tôt ou trop tard, essaie -1 ou 1 puis recompile.
constexpr int FRAME_OFFSET = 0;

enum class Mode { Off, Record, Play };

struct Input {
    int frame;
    bool down;
    int button;   // 1 = saut, 2 = gauche, 3 = droite (plateforme)
    bool player1;
};

static Mode g_mode = Mode::Off;
static std::vector<Input> g_inputs;
static size_t g_index = 0;
static bool g_botClick = false;

// ---------- Outils ----------

static int currentFrame(GJBaseGameLayer* layer) {
    return layer->m_gameState.m_currentProgress;
}

static void notify(std::string const& text) {
    Notification::create(text, NotificationIcon::Info, 2.f)->show();
}

static std::filesystem::path macroPath(int levelID) {
    auto dir = std::filesystem::path(CCFileUtils::sharedFileUtils()->getWritablePath()) / "griefbot-macros";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir / fmt::format("{}.txt", levelID);
}

static int levelIDOf(PlayLayer* pl) {
    return pl->m_level->m_levelID.value();
}

static bool saveMacro(int levelID) {
    std::ofstream file(macroPath(levelID));
    if (!file) return false;
    for (auto const& in : g_inputs) {
        file << in.frame << ' ' << in.down << ' ' << in.button << ' ' << in.player1 << '\n';
    }
    return true;
}

static bool loadMacro(int levelID) {
    std::ifstream file(macroPath(levelID));
    if (!file) return false;
    g_inputs.clear();
    Input in{};
    while (file >> in.frame >> in.down >> in.button >> in.player1) {
        g_inputs.push_back(in);
    }
    std::stable_sort(g_inputs.begin(), g_inputs.end(),
        [](Input const& a, Input const& b) { return a.frame < b.frame; });
    return !g_inputs.empty();
}

// ---------- Enregistrement et lecture des clics ----------

class $modify(BotGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        // Pendant la lecture, on ignore les vrais clics du joueur
        if (g_mode == Mode::Play && !g_botClick && PlayLayer::get()) return;

        if (g_mode == Mode::Record && PlayLayer::get()) {
            g_inputs.push_back({ currentFrame(this), down, button, isPlayer1 });
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (g_mode == Mode::Play && PlayLayer::get()) {
            int frame = currentFrame(this) + FRAME_OFFSET;
            while (g_index < g_inputs.size() && g_inputs[g_index].frame <= frame) {
                auto const& in = g_inputs[g_index++];
                g_botClick = true;
                this->handleButton(in.down, in.button, in.player1);
                g_botClick = false;
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

// ---------- Morts, checkpoints et fin de niveau ----------

class $modify(BotPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        int frame = currentFrame(this);

        if (g_mode == Mode::Record) {
            // On efface tout ce qui a été joué après le point de réapparition
            std::erase_if(g_inputs, [frame](Input const& in) { return in.frame >= frame; });

            // Si un bouton était resté appuyé, on le relâche
            for (int button = 1; button <= 3; ++button) {
                for (bool p1 : { true, false }) {
                    auto it = std::find_if(g_inputs.rbegin(), g_inputs.rend(),
                        [&](Input const& in) { return in.button == button && in.player1 == p1; });
                    if (it != g_inputs.rend() && it->down) {
                        g_inputs.push_back({ frame, false, button, p1 });
                    }
                }
            }
        }
        else if (g_mode == Mode::Play) {
            auto it = std::lower_bound(g_inputs.begin(), g_inputs.end(), frame,
                [](Input const& in, int f) { return in.frame < f; });
            g_index = static_cast<size_t>(it - g_inputs.begin());
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        if (g_mode == Mode::Record) {
            if (saveMacro(levelIDOf(this))) notify("Macro sauvegardee !");
            else notify("Erreur pendant la sauvegarde");
            g_mode = Mode::Off;
        }
    }
};

// ---------- Boutons dans le menu pause ----------

class $modify(BotPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({ winSize.width - 45.f, winSize.height / 2.f });

        auto addButton = [&](char const* label, SEL_MenuHandler callback, float y) {
            auto sprite = ButtonSprite::create(label);
            sprite->setScale(0.6f);
            auto btn = CCMenuItemSpriteExtra::create(sprite, this, callback);
            btn->setPositionY(y);
            menu->addChild(btn);
        };

        addButton("REC",  menu_selector(BotPauseLayer::onRecord), 40.f);
        addButton("PLAY", menu_selector(BotPauseLayer::onPlay), 0.f);
        addButton("STOP", menu_selector(BotPauseLayer::onStop), -40.f);

        this->addChild(menu);
    }

    void onRecord(CCObject*) {
        g_inputs.clear();
        g_index = 0;
        g_mode = Mode::Record;
        notify("Enregistrement active, recommence le niveau");
    }

    void onPlay(CCObject*) {
        auto pl = PlayLayer::get();
        if (!pl) return;
        if (!loadMacro(levelIDOf(pl))) {
            notify("Aucune macro pour ce niveau");
            return;
        }
        g_index = 0;
        g_mode = Mode::Play;
        notify("Lecture activee, recommence le niveau");
    }

    void onStop(CCObject*) {
        auto pl = PlayLayer::get();
        if (g_mode == Mode::Record && pl && !g_inputs.empty()) {
            saveMacro(levelIDOf(pl));
            notify("Bot arrete, macro sauvegardee");
        }
        else {
            notify("Bot arrete");
        }
        g_mode = Mode::Off;
    }
};
