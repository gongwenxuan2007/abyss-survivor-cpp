#include "game.hpp"

// ------------------------------------------------------------
// 地形缓存：把静态的草地、水塘、花草画到一张大贴图，避免每帧重画
// ------------------------------------------------------------
void Game::renderTerrain() {
    terrain_.create((unsigned)MAP_W, (unsigned)MAP_H);
    terrain_.clear(sf::Color(19, 27, 43));

    // 草地底色
    sf::RectangleShape bg(sf::Vector2f(MAP_W, MAP_H));
    bg.setFillColor(sf::Color(26, 52, 42));
    terrain_.draw(bg);

    // 深浅色块
    for (const Rect& p : patches_) {
        sf::CircleShape c(p.w);
        c.setOrigin(p.w, p.w);
        c.setPosition(p.x, p.y);
        c.setFillColor(sf::Color(
            p.h < 0 ? 46 : 92,
            p.h < 0 ? 96 : 74,
            p.h < 0 ? 52 : 48,
            (sf::Uint8)(p.h * 12)));
        terrain_.draw(c);
    }

    // 水塘
    for (const Rect& p : ponds_) {
        sf::CircleShape c(1.f, 40);
        c.setScale(p.w, p.h);
        c.setOrigin(1.f, 1.f);
        c.setPosition(p.x, p.y);
        c.setFillColor(sf::Color(36, 92, 132, 220));
        terrain_.draw(c);
        sf::CircleShape inner(1.f, 40);
        inner.setScale(p.w * 0.78f, p.h * 0.72f);
        inner.setOrigin(1.f, 1.f);
        inner.setPosition(p.x - p.w * 0.08f, p.y - p.h * 0.1f);
        inner.setFillColor(sf::Color(64, 142, 186, 120));
        terrain_.draw(inner);
    }

    // 花草
    for (size_t i = 0; i < flowers_.size(); ++i) {
        const Vec2& f = flowers_[i];
        if (i % 3 == 0) {
            sf::CircleShape c(f.x > MAP_W / 2 ? 2.2f : 1.7f);
            c.setPosition(f.x, f.y);
            c.setFillColor(sf::Color(255, 209, 102, 150));
            terrain_.draw(c);
        } else {
            sf::RectangleShape blade(sf::Vector2f(1.5f, 5.f));
            blade.setPosition(f.x, f.y);
            blade.setRotation((float)(i % 17) * 11.f);
            blade.setFillColor(sf::Color(90, 170, 92, 130));
            terrain_.draw(blade);
        }
    }

    terrain_.display();
    terrainDirty_ = false;
}

// ------------------------------------------------------------
// 世界生成
// ------------------------------------------------------------
void Game::addObstacle(std::unique_ptr<Obstacle> o) {
    obstacles_.push_back(std::move(o));
}

std::vector<Rect> Game::houseWalls(const Obstacle& h) const {
    const float l = h.x - h.w / 2, r = h.x + h.w / 2;
    const float t = h.y - h.h / 2, b = h.y + h.h / 2;
    const float wt = h.wall, dw = h.doorW;
    return {
        { l, t, h.w, wt },
        { l, b - wt, (h.w - dw) / 2, wt },
        { h.x + dw / 2, b - wt, (h.w - dw) / 2, wt },
        { l, t + wt, wt, h.h - 2 * wt },
        { r - wt, t + wt, wt, h.h - 2 * wt },
    };
}

Rect Game::houseInner(const Obstacle& h) const {
    return { h.x - h.w / 2 + h.wall, h.y - h.h / 2 + h.wall,
             h.w - 2 * h.wall, h.h - 2 * h.wall };
}

Obstacle* Game::houseAt(float x, float y) {
    for (auto& up : obstacles_) {
        Obstacle* o = up.get();
        if (o->dead || o->type != ObsType::House) continue;
        const Rect in = houseInner(*o);
        if (x >= in.x && x <= in.x + in.w && y >= in.y && y <= in.y + in.h) return o;
    }
    return nullptr;
}

void Game::buildWorld() {
    obstacles_.clear();
    houses_.clear();
    ponds_.clear();
    patches_.clear();
    flowers_.clear();
    groundLoot_.clear();

    // 地形色块
    for (int i = 0; i < 300; ++i) {
        const float t = rnd(0.f, 1.f);
        Rect p;
        p.x = rnd(0.f, MAP_W);
        p.y = rnd(0.f, MAP_H);
        p.w = rnd(70.f, 200.f);
        p.h = t < 0.42f ? -1.f : (t < 0.72f ? -0.6f : 1.f);
        patches_.push_back(p);
    }

    // 水塘（避开中心）
    for (int i = 0; i < 4; ++i) {
        float x = 0.f, y = 0.f;
        int tries = 0;
        do {
            x = rnd(350.f, MAP_W - 350.f);
            y = rnd(350.f, MAP_H - 350.f);
            ++tries;
        } while (tries < 50 && std::hypot(x - MAP_W / 2, y - MAP_H / 2) < 480.f);
        Rect p;
        p.x = x; p.y = y;
        p.w = rnd(100.f, 180.f);
        p.h = rnd(75.f, 140.f);
        ponds_.push_back(p);
    }

    auto tooClose = [&](float x, float y, float rad, float gap) {
        for (const auto& up : obstacles_) {
            const Obstacle* o = up.get();
            if (std::hypot(o->x - x, o->y - y) < o->r + rad + gap) return true;
        }
        for (const Rect& p : ponds_) {
            if (std::fabs(p.x - x) < p.w + rad + 60.f &&
                std::fabs(p.y - y) < p.h + rad + 60.f) return true;
        }
        return false;
    };

    auto place = [&](ObsType type, float rad, float gap) {
        float x = 0.f, y = 0.f;
        int tries = 0;
        do {
            x = rnd(220.f, MAP_W - 220.f);
            y = rnd(220.f, MAP_H - 220.f);
            ++tries;
        } while (tries < 80 &&
                 (std::hypot(x - MAP_W / 2, y - MAP_H / 2) < 300.f || tooClose(x, y, rad, gap)));
        auto o = std::make_unique<Obstacle>();
        o->type = type; o->x = x; o->y = y; o->r = rad;
        o->seed = rnd(0.f, 1.f);
        o->broken = rnd(0.f, 1.f) < 0.35f;
        Obstacle* ptr = o.get();
        addObstacle(std::move(o));
        return ptr;
    };

    // 房屋（9 座，带家具）
    struct PropDef { int kind; float x, y, r; bool search; };
    const PropDef propDefs[] = {
        { 0, -45.f, -18.f, 26.f, false },  // table
        { 1,  50.f, -34.f, 30.f, false },  // bed
        { 2, -70.f,  28.f, 18.f, true  },  // shelf
        { 3,  68.f,  26.f, 15.f, false },  // barrel
        { 4,   8.f, -42.f, 18.f, true  },  // chest
        { 5,   0.f,  26.f, 16.f, true  },  // crate
        { 6, -55.f, -38.f, 15.f, false },  // stove
    };

    for (int i = 0; i < 9; ++i) {
        float x = 0.f, y = 0.f;
        int tries = 0;
        bool ok = false;
        while (!ok && tries < 100) {
            ++tries;
            x = rnd(300.f, MAP_W - 300.f);
            y = rnd(300.f, MAP_H - 300.f);
            if (std::hypot(x - MAP_W / 2, y - MAP_H / 2) < 340.f) continue;
            ok = true;
            for (const auto& up : obstacles_) {
                const Obstacle* o = up.get();
                if (std::hypot(o->x - x, o->y - y) < 170.f + o->r) { ok = false; break; }
            }
            if (ok) for (const Rect& p : ponds_) {
                if (std::fabs(p.x - x) < p.w + 150.f && std::fabs(p.y - y) < p.h + 130.f) { ok = false; break; }
            }
        }
        if (!ok) continue;

        auto h = std::make_unique<Obstacle>();
        h->type = ObsType::House;
        h->x = x; h->y = y; h->w = 216.f; h->h = 160.f;
        h->wall = 16.f; h->doorW = 52.f; h->r = 120.f;
        h->seed = rnd(0.f, 1.f);
        h->walls = houseWalls(*h);
        Obstacle* hptr = h.get();
        addObstacle(std::move(h));
        houses_.push_back(hptr);

        for (const PropDef& def : propDefs) {
            auto pr = std::make_unique<Obstacle>();
            pr->type = ObsType::Prop;
            pr->kind = def.kind;
            pr->search = def.search;
            pr->opened = false;
            pr->x = x + def.x; pr->y = y + def.y; pr->r = def.r;
            pr->house = hptr;
            pr->seed = rnd(0.f, 1.f);
            addObstacle(std::move(pr));
        }
    }

    // 植被与杂物
    for (int i = 0; i < 95; ++i) place(ObsType::Tree,  15.f, 42.f);
    for (int i = 0; i < 42; ++i) place(ObsType::Rock,  rnd(17.f, 30.f), 40.f);
    for (int i = 0; i < 16; ++i) place(ObsType::Pillar, rnd(14.f, 19.f), 46.f);
    for (int i = 0; i < 26; ++i) place(ObsType::Crate, 16.f, 40.f);

    // 花草
    for (int i = 0; i < 230; ++i) {
        Vec2 f{ rnd(0.f, MAP_W), rnd(0.f, MAP_H) };
        flowers_.push_back(f);
    }

    // 散落物资
    for (int i = 0; i < 24; ++i) {
        const float x = rnd(180.f, MAP_W - 180.f);
        const float y = rnd(180.f, MAP_H - 180.f);
        if (hitObstacle(x, y, 16.f)) continue;
        makeGroundItem(x, y, rollLoot(0));
    }
    for (const auto& up : obstacles_) {
        Obstacle* o = up.get();
        if (o->type == ObsType::Crate && rnd(0.f, 1.f) < 0.62f) {
            const float a = rnd(0.f, TAU), d = o->r + 26.f;
            makeGroundItem(o->x + std::cos(a) * d, o->y + std::sin(a) * d, rollLoot(0));
        }
        if (o->type == ObsType::House) {
            makeGroundItem(o->x + rnd(-16.f, 16.f), o->y + o->h / 2 + 34.f, LootType::Medkit);
            const int n = 2 + rndi(0, 2);
            const Rect in = houseInner(*o);
            for (int k = 0; k < n; ++k) {
                makeGroundItem(rnd(in.x + 22.f, in.x + in.w - 22.f),
                               rnd(in.y + 22.f, in.y + in.h - 22.f), rollLoot(1));
            }
        }
    }

    terrainDirty_ = true;
}

// ------------------------------------------------------------
// 碰撞
// ------------------------------------------------------------
void Game::rectCirclePush(Vec2& ent, float r, const Rect& rc) const {
    const float cx = clampf(ent.x, rc.x, rc.x + rc.w);
    const float cy = clampf(ent.y, rc.y, rc.y + rc.h);
    const float dx = ent.x - cx, dy = ent.y - cy;
    const float d2 = dx * dx + dy * dy;
    if (d2 >= r * r) return;
    if (d2 > 0.0001f) {
        const float d = std::sqrt(d2);
        ent.x = cx + dx / d * r;
        ent.y = cy + dy / d * r;
    } else {
        const float dl = ent.x - rc.x, dr = rc.x + rc.w - ent.x;
        const float dt = ent.y - rc.y, db = rc.y + rc.h - ent.y;
        const float m = std::min(std::min(dl, dr), std::min(dt, db));
        if (m == dl) ent.x = rc.x - r;
        else if (m == dr) ent.x = rc.x + rc.w + r;
        else if (m == dt) ent.y = rc.y - r;
        else ent.y = rc.y + rc.h + r;
    }
}

bool Game::rectHitsCircle(float x, float y, float r, const Rect& rc) const {
    const float cx = clampf(x, rc.x, rc.x + rc.w);
    const float cy = clampf(y, rc.y, rc.y + rc.h);
    return dist2(x, y, cx, cy) < r * r;
}

void Game::resolveCollision(Vec2& ent, float r) {
    ent.x = clampf(ent.x, r, MAP_W - r);
    ent.y = clampf(ent.y, r, MAP_H - r);

    for (const auto& up : obstacles_) {
        const Obstacle* o = up.get();
        if (o->dead) continue;
        if (o->type == ObsType::House) {
            for (const Rect& w : o->walls) rectCirclePush(ent, r, w);
            continue;
        }
        const float dx = ent.x - o->x, dy = ent.y - o->y;
        const float rr = o->r + r;
        const float d2 = dx * dx + dy * dy;
        if (d2 < rr * rr && d2 > 0.001f) {
            const float d = std::sqrt(d2);
            ent.x = o->x + dx / d * rr;
            ent.y = o->y + dy / d * rr;
        }
    }

    for (const Rect& p : ponds_) {
        const float dx = ent.x - p.x, dy = ent.y - p.y;
        const float nx = dx / p.w, ny = dy / p.h;
        const float d2 = nx * nx + ny * ny;
        if (d2 < 1.f) {
            const float d = std::sqrt(d2) > 0.01f ? std::sqrt(d2) : 0.01f;
            const float a = std::atan2(dy, dx);
            ent.x = p.x + std::cos(a) * (p.w + r * 0.4f);
            ent.y = p.y + std::sin(a) * (p.h + r * 0.4f);
        }
    }
}

bool Game::hitObstacle(float x, float y, float r) const {
    for (const auto& up : obstacles_) {
        const Obstacle* o = up.get();
        if (o->dead) continue;
        if (o->type == ObsType::House) {
            for (const Rect& w : o->walls) {
                if (rectHitsCircle(x, y, r, w.x, w.y, w.w, w.h)) return true;
            }
            continue;
        }
        const float dx = x - o->x, dy = y - o->y;
        const float rr = o->r * 0.85f + r;
        if (dx * dx + dy * dy < rr * rr) return true;
    }
    for (const Rect& p : ponds_) {
        const float dx = x - p.x, dy = y - p.y;
        if ((dx * dx) / (p.w * p.w) + (dy * dy) / (p.h * p.h) < 1.f) return true;
    }
    return false;
}

bool Game::rectHitsCircle(float x, float y, float r, float rx, float ry, float rw, float rh) const {
    return rectHitsCircle(x, y, r, Rect{rx, ry, rw, rh});
}
