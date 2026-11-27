#include "game.hpp"

#include <iostream>

Game::Game() : rng_(std::random_device{}()) {
    window_.setView(view_);
}

bool Game::init() {
    W_ = 1280.f; H_ = 720.f;

    // 窗口居中、可调整大小
    window_.create(sf::VideoMode((unsigned)W_, (unsigned)H_), "深渊幸存者 Abyss Survivor — C++ Edition",
                   sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize);
    window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);

    view_.setSize(W_, H_);
    view_.setCenter(W_ / 2.f, H_ / 2.f);

    // 字体：优先中文字体
    const char* fontPaths[] = {
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/simsun.ttc",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
        "/System/Library/Fonts/PingFang.ttc"
    };
    for (const char* path : fontPaths) {
        if (font_.loadFromFile(path)) {
            chineseFont_ = true;
            std::cout << "Font loaded: " << path << std::endl;
            break;
        }
    }
    if (!chineseFont_) {
        std::cerr << "Warning: no CJK font found; Chinese text may not render." << std::endl;
    }

    buildSoundBuffers();
    return true;
}

void Game::run() {
    sf::Clock clock;

    while (window_.isOpen()) {
        // ---------------- 事件 ----------------
#ifdef SFML3
        while (const std::optional<sf::Event> evOpt = window_.pollEvent()) {
            const sf::Event& ev = *evOpt;
            if (ev.is<sf::Event::Closed>()) { window_.close(); continue; }
            if (const auto* rs = ev.getIf<sf::Event::Resized>()) {
                W_ = (float)rs->size.x;
                H_ = (float)rs->size.y;
                view_.setSize(W_, H_);
                continue;
            }
            const auto* kp = ev.getIf<sf::Event::KeyPressed>();
            if (!kp) continue;
            const auto k = kp->code;
#else
        sf::Event ev;
        while (window_.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) { window_.close(); continue; }
            if (ev.type == sf::Event::Resized) {
                W_ = (float)ev.size.width;
                H_ = (float)ev.size.height;
                view_.setSize(W_, H_);
                continue;
            }
            if (ev.type != sf::Event::KeyPressed) continue;
            const auto k = ev.key.code;
#endif

            if (k == sf::Keyboard::Key::Space) {
                if (state_ == GameState::Title || state_ == GameState::GameOver) {
                    sfx("levelup");
                    newGame();
                }
            } else if (k == sf::Keyboard::Key::Escape) {
                if (state_ == GameState::Playing) state_ = GameState::Paused;
                else if (state_ == GameState::Paused) state_ = GameState::Playing;
            } else if (k == sf::Keyboard::Key::M) {
                muted_ = !muted_;
            } else if (k == sf::Keyboard::Key::E) {
                if (state_ == GameState::Playing) tryInteract();
            } else if (state_ == GameState::LevelUp) {
                int idx = -1;
                if (k == sf::Keyboard::Key::Num1 || k == sf::Keyboard::Key::Numpad1) idx = 0;
                else if (k == sf::Keyboard::Key::Num2 || k == sf::Keyboard::Key::Numpad2) idx = 1;
                else if (k == sf::Keyboard::Key::Num3 || k == sf::Keyboard::Key::Numpad3) idx = 2;
                if (idx >= 0 && idx < (int)currentChoices_.size())
                    chooseSkill(currentChoices_[idx]);
            }
        }

        // ---------------- 持续按键 ----------------
#ifdef SFML3
        keys_['w'] = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
        keys_['a'] = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
        keys_['s'] = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
        keys_['d'] = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
        keys_[KEY_UP]    = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up);
        keys_[KEY_DOWN]  = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);
        keys_[KEY_LEFT]  = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);
        keys_[KEY_RIGHT] = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);
#else
        keys_['w'] = sf::Keyboard::isKeyPressed(sf::Keyboard::W);
        keys_['a'] = sf::Keyboard::isKeyPressed(sf::Keyboard::A);
        keys_['s'] = sf::Keyboard::isKeyPressed(sf::Keyboard::S);
        keys_['d'] = sf::Keyboard::isKeyPressed(sf::Keyboard::D);
        keys_[KEY_UP]    = sf::Keyboard::isKeyPressed(sf::Keyboard::Up);
        keys_[KEY_DOWN]  = sf::Keyboard::isKeyPressed(sf::Keyboard::Down);
        keys_[KEY_LEFT]  = sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
        keys_[KEY_RIGHT] = sf::Keyboard::isKeyPressed(sf::Keyboard::Right);
#endif

        // ---------------- 时间 ----------------
        const float rawDt = std::min(0.05f, clock.restart().asSeconds());

        // 升级时慢动作，选择后平滑恢复
        const float target = (state_ == GameState::LevelUp) ? 0.12f : 1.f;
        timeScale_ += (target - timeScale_) * std::min(1.f, rawDt * 7.f);

        if (state_ == GameState::Playing) {
            update(rawDt * timeScale_);
        } else if (state_ == GameState::LevelUp) {
            update(rawDt * timeScale_ * 0.35f);  // 弹窗期间世界极慢运行
        }

        draw();
    }
}

int main() {
    try {
        Game game;
        if (!game.init()) return 1;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
