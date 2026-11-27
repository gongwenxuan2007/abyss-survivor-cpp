#include "game.hpp"

// ============================================================
// 随机数
// ============================================================
float Game::rnd(float a, float b) {
    return std::uniform_real_distribution<float>(a, b)(rng_);
}
int Game::rndi(int a, int b) {
    return std::uniform_int_distribution<int>(a, b)(rng_);
}

// ============================================================
// 新游戏
// ============================================================
void Game::newGame() {
    p_ = Player();
    p_.x = MAP_W / 2; p_.y = MAP_H / 2;
    p_.weapons[100] = 1;                 // 初始飞剑

    enemies_.clear(); bullets_.clear(); enemyBullets_.clear();
    orbs_.clear(); healthDrops_.clear(); particles_.clear();
    texts_.clear(); zaps_.clear();

    gameTime_ = 0.f; spawnTimer_ = 0.f;
    kills_ = 0; wave_ = 1;
    shake_ = 0.f; timeScale_ = 1.f;
    interactCd_ = 0.f; nearInteract_ = nullptr; playerHouse_ = nullptr;
    pendingLevels_ = 0;
    bossSpawned_[0] = bossSpawned_[1] = bossSpawned_[2] = false;

    camX_ = p_.x - W_ / 2; camY_ = p_.y - H_ / 2;
    buildWorld();
    state_ = GameState::Playing;
}

// ============================================================
// 生成敌人
// ============================================================
void Game::spawnEnemy() {
    if (enemies_.size() >= CAP_ENEMIES) return;

    const float ang = rnd(0.f, TAU);
    const float d = std::max(W_, H_) * 0.62f;
    float x = clampf(p_.x + std::cos(ang) * d, 30.f, MAP_W - 30.f);
    float y = clampf(p_.y + std::sin(ang) * d, 30.f, MAP_H - 30.f);
    if (hitObstacle(x, y, 20.f)) {
        Vec2 v{ x, y }; resolveCollision(v, 20.f);
        x = clampf(v.x, 30.f, MAP_W - 30.f);
        y = clampf(v.y, 30.f, MAP_H - 30.f);
    }

    const float t = gameTime_;
    std::vector<int> pool = { 0, 1 };
    if (t > 25.f || wave_ >= 3)  pool.push_back(2);
    if (t > 40.f || wave_ >= 5)  pool.push_back(5);
    if (t > 55.f || wave_ >= 7)  pool.push_back(4);
    if (t > 85.f || wave_ >= 10) pool.push_back(3);
    if (t > 110.f || wave_ >= 13) pool.push_back(6);
    if (t > 70.f || wave_ >= 8)  pool.push_back(7);
    if (t > 130.f || wave_ >= 16) pool.push_back(8);
    if (t > 100.f || wave_ >= 12) pool.push_back(9);
    const int ti = pool[(size_t)rndi(0, (int)pool.size() - 1)];
    const EnemyType& type = ENEMY_TYPES[ti];

    const float scale = 1.f + t / 75.f * 0.42f + t * t / 10000.f;
    const bool elite = rnd(0.f, 1.f) < std::min(0.15f, std::max(0.f, (t - 75.f) / 600.f));
    const float m = elite ? 3.0f : 1.0f;
    const int star = starLevel();
    const float starMul = 1.f + star * 0.8f;

    Enemy e;
    e.id = nextEnemyId_++;
    e.x = x; e.y = y;
    e.typeIndex = ti;
    e.name = type.name;
    e.color = type.color;
    e.shape = type.shape;
    e.fly = type.fly; e.ranged = type.ranged;
    e.elite = elite; e.star = star;
    e.hp = e.maxHp = type.hp * scale * m * starMul;
    e.spd = type.spd * (elite ? 0.85f : 1.f) * rnd(0.9f, 1.1f) * (1.f + std::min(0.4f, star * 0.04f));
    e.r = type.r * (elite ? 1.5f : 1.f) * rnd(0.92f, 1.1f);
    e.dmg = type.dmg * scale * 0.42f * m * (1.f + star * 0.35f);
    e.xp = std::ceil(type.xp * m * (1.f + t / 120.f) * (1.f + star * 0.4f));
    e.wobble = rnd(0.f, TAU); e.walkT = rnd(0.f, TAU);
    enemies_.push_back(e);
}

void Game::spawnGuardian() {
    const int idx = ((wave_ / 50) - 1) % (int)GUARDIANS.size();
    const EnemyType& g = GUARDIANS[idx];
    const float ang = rnd(0.f, TAU);
    const float d = std::max(W_, H_) * 0.5f;
    const float hp = 700.f * (1.f + idx * 0.75f) * (1.f + wave_ / 45.f);

    Enemy e;
    e.id = nextEnemyId_++;
    e.x = p_.x + std::cos(ang) * d;
    e.y = p_.y + std::sin(ang) * d;
    e.name = g.name; e.color = g.color; e.shape = g.shape;
    e.boss = true; e.guardian = true; e.bossKind = idx;
    e.star = starLevel();
    e.hp = e.maxHp = hp;
    e.spd = 54.f; e.r = 38.f;
    e.dmg = 30.f * (1.f + idx * 0.22f);
    e.xp = 80.f + wave_;
    e.abilityT = 3.f;
    enemies_.push_back(e);

    addText(p_.x, p_.y - 76.f, "守关者：" + std::string(g.name), hexColor("#ff4d6d"), 22.f);
    shake_ = 18.f;
    sfx("boss");
}

void Game::spawnMinion(const Enemy& boss, int ti) {
    if (enemies_.size() >= CAP_ENEMIES) return;
    const EnemyType& type = ENEMY_TYPES[ti];
    const float a = rnd(0.f, TAU);
    const float sm = 1.f + starLevel() * 0.4f;
    Enemy e;
    e.id = nextEnemyId_++;
    e.x = boss.x + std::cos(a) * 55.f;
    e.y = boss.y + std::sin(a) * 55.f;
    e.name = type.name; e.color = type.color; e.shape = type.shape;
    e.star = starLevel();
    e.hp = e.maxHp = type.hp * sm;
    e.spd = type.spd; e.r = type.r;
    e.dmg = type.dmg * 0.42f; e.xp = 2.f;
    e.wobble = rnd(0.f, TAU);
    enemies_.push_back(e);
}

void Game::spawnBoss() {
    const EnemyType& t = GUARDIANS[0];
    const float ang = rnd(0.f, TAU);
    const float d = std::max(W_, H_) * 0.5f;
    const float scale = 1.f + gameTime_ / 60.f * 0.28f;
    Enemy e;
    e.id = nextEnemyId_++;
    e.x = p_.x + std::cos(ang) * d;
    e.y = p_.y + std::sin(ang) * d;
    e.name = t.name; e.color = t.color; e.shape = t.shape;
    e.boss = true; e.bossKind = 0; e.star = starLevel();
    e.hp = e.maxHp = t.hp * scale;
    e.spd = t.spd; e.r = 34.f;
    e.dmg = t.dmg * scale * 0.5f;
    e.xp = 60.f; e.abilityT = 3.f;
    enemies_.push_back(e);
    addText(p_.x, p_.y - 60.f, "深渊领主出现！", hexColor("#ff4d6d"), 22.f);
    shake_ = 14.f;
    sfx("boss");
}

void Game::bossAbility(Enemy& e) {
    switch (e.bossKind) {
    case 0: case 4: {
        const int n = e.bossKind == 4 ? 12 : 8;
        for (int i = 0; i < n; ++i) {
            const float a = i * TAU / n + gameTime_ * 0.4f;
            EnemyBullet b;
            b.x = e.x; b.y = e.y;
            b.vx = std::cos(a) * 155.f; b.vy = std::sin(a) * 155.f;
            b.r = 7.f; b.dmg = e.dmg * 0.45f; b.life = 4.f;
            enemyBullets_.push_back(b);
        }
        Particle p; p.ring = true; p.x = e.x; p.y = e.y;
        p.maxR = e.r + 30.f; p.life = p.life0 = 0.4f; p.color = e.color;
        addParticle(p);
        sfx("eshoot");
        break;
    }
    case 1:
        for (int i = 0; i < 4; ++i) spawnMinion(e, 2);
        addText(e.x, e.y - e.r - 28.f, "骸骨召唤！", hexColor("#e8e4d8"), 15.f);
        sfx("boss");
        break;
    case 2: {
        Particle p; p.ring = true; p.x = e.x; p.y = e.y;
        p.maxR = 190.f; p.life = p.life0 = 0.45f; p.color = hexColor("#7de08a");
        addParticle(p);
        if (dist2(e.x, e.y, p_.x, p_.y) < 190.f * 190.f) hurtPlayer(e.dmg * 0.8f);
        sfx("nova");
        break;
    }
    case 3:
        e.dashT = 0.5f;
        e.dashA = std::atan2(p_.y - e.y, p_.x - e.x);
        addText(e.x, e.y - e.r - 24.f, "雷影突袭！", hexColor("#c77dff"), 15.f);
        sfx("explode");
        break;
    case 5:
        for (int i = 0; i < 3; ++i) {
            const float a = i * TAU / 3.f;
            EnemyBullet b;
            b.x = e.x; b.y = e.y;
            b.vx = std::cos(a) * 130.f; b.vy = std::sin(a) * 130.f;
            b.r = 7.f; b.dmg = e.dmg * 0.5f; b.life = 5.f; b.homing = true;
            enemyBullets_.push_back(b);
        }
        sfx("eshoot");
        break;
    }
}

// ============================================================
// 伤害 / 击杀
// ============================================================
void Game::onKill() {
    ++kills_;
    if (kills_ % WAVE_KILLS == 0) {
        ++wave_;
        const int st = starLevel();
        addText(p_.x, p_.y - 62.f, "第 " + std::to_string(wave_) + " 关" + (st > 0 ? " · " + std::to_string(st) + "★" : ""),
                hexColor("#ffd166"), 20.f);
        if (wave_ % 50 == 0) spawnGuardian();
        if (wave_ % 100 == 0)
            addText(p_.x, p_.y - 84.f, "怪物升星 " + std::to_string(starLevel()) + "★", hexColor("#ff9f43"), 18.f);
    }
}

Enemy* Game::nearestEnemy() {
    Enemy* best = nullptr;
    float bd = std::numeric_limits<float>::max();
    for (auto& e : enemies_) {
        if (e.dead) continue;
        const float d = dist2(e.x, e.y, p_.x, p_.y);
        if (d < bd) { bd = d; best = &e; }
    }
    return best;
}

void Game::hurtPlayer(float dmg) {
    if (p_.iframe > 0.f || state_ != GameState::Playing) return;
    if (p_.shield > 0) {
        --p_.shield;
        p_.iframe = 0.8f;
        addText(p_.x, p_.y - 30.f, "格挡！", hexColor("#7de3ff"), 16.f);
        sfx("block");
        return;
    }
    const float taken = dmg * (1.f - p_.armor);
    p_.hp -= taken;
    p_.iframe = 0.55f;
    shake_ = std::min(12.f, 4.f + taken * 0.3f);
    addText(p_.x, p_.y - 30.f, "-" + std::to_string((int)std::round(taken)), hexColor("#ff6b6b"), 15.f);
    sfx("hurt");
    if (p_.hp <= 0.f) {
        p_.hp = 0.f;
        state_ = GameState::GameOver;
    }
}

void Game::damageEnemy(Enemy& e, float dmg, float kx, float ky) {
    if (e.dead) return;
    const bool crit = rnd(0.f, 1.f) < p_.crit;
    const float val = dmg * (crit ? 2.f : 1.f);
    e.hp -= val;
    e.flash = 0.1f;
    addText(e.x, e.y - e.r - 14.f, (crit ? "暴击 " : "") + std::to_string((int)std::round(val)),
            crit ? hexColor("#ffd166") : sf::Color::White, crit ? 15.f : 12.f);
    if ((kx != 0.f || ky != 0.f) && !e.fly) {
        e.x += kx; e.y += ky;
        resolveCollision(e);
    }
    if (e.hp <= 0.f) killEnemy(e);
}

void Game::killEnemy(Enemy& e) {
    if (e.dead) return;
    e.dead = true;
    onKill();
    if (p_.lifesteal > 0.f)
        p_.hp = std::min(p_.maxHp, p_.hp + p_.lifesteal);
    sfx("kill");

    if (p_.boomLv > 0) {
        const float R = 70.f + p_.boomLv * 15.f;
        const float D = 15.f + 8.f * p_.boomLv;
        Particle p; p.ring = true; p.x = e.x; p.y = e.y;
        p.maxR = R; p.life = p.life0 = 0.35f; p.color = hexColor("#ffb347");
        addParticle(p);
        for (auto& o : enemies_) {
            if (o.dead || o.id == e.id) continue;
            if (dist2(o.x, o.y, e.x, e.y) < R * R) damageEnemy(o, D, 0.f, 0.f);
        }
    }

    if (rnd(0.f, 1.f) < 0.035f) {
        HealthDrop h; h.x = e.x; h.y = e.y;
        healthDrops_.push_back(h);
    }

    if (e.shape == 9 && !e.mini && enemies_.size() < CAP_ENEMIES) {
        for (int i = 0; i < 2; ++i) {
            const float a = i * PI + rnd(-0.5f, 0.5f);
            Enemy m;
            m.id = nextEnemyId_++;
            m.x = e.x + std::cos(a) * 18.f;
            m.y = e.y + std::sin(a) * 18.f;
            m.name = ENEMY_TYPES[0].name;
            m.color = ENEMY_TYPES[0].color;
            m.shape = 0; m.mini = true; m.star = e.star;
            const float hp = 12.f * (1.f + starLevel() * 0.4f);
            m.hp = m.maxHp = hp;
            m.spd = 78.f; m.r = 8.f;
            m.dmg = 5.f * (1.f + starLevel() * 0.2f);
            m.xp = 1.f; m.wobble = rnd(0.f, TAU);
            enemies_.push_back(m);
        }
    }

    const int n = e.boss ? 8 : (e.elite ? 3 : 1);
    for (int i = 0; i < n; ++i) {
        Orb o;
        o.x = e.x + rnd(-10.f, 10.f);
        o.y = e.y + rnd(-14.f, 4.f);
        o.vx = rnd(-40.f, 40.f); o.vy = rnd(-40.f, 40.f);
        o.val = std::ceil(e.xp / n);
        o.spin = rnd(0.f, TAU);
        orbs_.push_back(o);
    }
    for (int i = 0; i < 8; ++i) {
        Particle p;
        p.x = e.x; p.y = e.y - 6.f;
        p.vx = rnd(-120.f, 120.f); p.vy = rnd(-120.f, 120.f);
        p.life = p.life0 = rnd(0.3f, 0.6f);
        p.color = e.color; p.r = rnd(2.f, 4.f);
        addParticle(p);
    }
    if (e.boss) {
        shake_ = 16.f;
        addText(e.x, e.y - 50.f, "领主已消灭！", hexColor("#ffd166"), 20.f);
    }
}

void Game::addText(float x, float y, const std::string& str, const sf::Color& color, float size) {
    if (texts_.size() >= CAP_TEXTS) {
        if (size < 18.f) return;
        texts_.erase(texts_.begin());
    }
    FloatText t;
    t.x = x; t.y = y; t.str = str; t.color = color;
    t.size = size; t.life = 0.8f; t.vy = -40.f;
    texts_.push_back(t);
}

void Game::addParticle(const Particle& p) {
    if (particles_.size() < CAP_PARTICLES) particles_.push_back(p);
}

// ============================================================
// 物资 / 交互
// ============================================================
LootType Game::rollLoot(int tier) {
    const float r = rnd(0.f, 1.f);
    if (tier > 0) {
        if (r < 0.16f) return LootType::Medkit;
        if (r < 0.32f) return LootType::Battery;
        if (r < 0.52f) return LootType::Chip;
        if (r < 0.76f) return LootType::Crystal;
        return LootType::Tonic;
    }
    if (r < 0.38f) return LootType::Medkit;
    if (r < 0.62f) return LootType::Chip;
    if (r < 0.80f) return LootType::Battery;
    if (r < 0.93f) return LootType::Crystal;
    return LootType::Tonic;
}

void Game::makeGroundItem(float x, float y, LootType type) {
    if (groundLoot_.size() >= CAP_GROUND_LOOT) return;
    GroundItem it;
    it.x = x; it.y = y; it.type = type;
    it.spin = rnd(0.f, TAU); it.t = rnd(0.f, 4.f);
    groundLoot_.push_back(it);
}

void Game::dropLoot(float x, float y, int tier, int n, Obstacle* house) {
    for (int i = 0; i < n; ++i) {
        if (groundLoot_.size() >= CAP_GROUND_LOOT) break;
        const float a = rnd(0.f, TAU), d = rnd(8.f, 34.f);
        float px = x + std::cos(a) * d, py = y + std::sin(a) * d;
        if (house) {
            const Rect in = houseInner(*house);
            px = clampf(px, in.x + 12.f, in.x + in.w - 12.f);
            py = clampf(py, in.y + 12.f, in.y + in.h - 12.f);
        }
        makeGroundItem(px, py, rollLoot(tier));
    }
}

void Game::pickUpItem(const GroundItem& it) {
    switch (it.type) {
    case LootType::Medkit:
        p_.hp = std::min(p_.maxHp, p_.hp + 35.f); break;
    case LootType::Battery:
        p_.shieldMax = std::min(6, p_.shieldMax + 1);
        p_.shield = p_.shieldMax; p_.shieldTimer = p_.shieldCd; break;
    case LootType::Chip:
        gainXP(16.f); break;
    case LootType::Crystal:
        p_.maxHp += 14.f; p_.hp += 14.f; break;
    case LootType::Tonic:
        p_.dmgMul += 0.12f; break;
    }
    addText(p_.x, p_.y - 34.f, "+" + std::string(LOOT_DEFS[(int)it.type].name),
            LOOT_DEFS[(int)it.type].color, 14.f);
    sfx("heart");
}

Obstacle* Game::findNearInteract() {
    if (interactCd_ > 0.f) return nullptr;
    Obstacle* best = nullptr;
    float bd = std::numeric_limits<float>::max();
    for (auto& up : obstacles_) {
        Obstacle* o = up.get();
        if (o->dead) continue;
        float range = 0.f;
        if (o->type == ObsType::Crate) range = o->r + 46.f;
        else if (o->type == ObsType::Prop && o->search && !o->opened) range = o->r + 44.f;
        else continue;
        const float d = std::hypot(p_.x - o->x, p_.y - o->y);
        if (d < range && d < bd) { bd = d; best = o; }
    }
    return best;
}

void Game::tryInteract() {
    Obstacle* o = findNearInteract();
    if (!o) return;
    interactCd_ = 0.45f;
    if (o->type == ObsType::Crate) {
        o->dead = true;
        dropLoot(o->x, o->y, 0, 2 + rndi(0, 1), nullptr);
        for (int i = 0; i < 8; ++i) {
            Particle p;
            p.x = o->x; p.y = o->y - 10.f;
            p.vx = rnd(-110.f, 110.f); p.vy = rnd(-110.f, 20.f);
            p.life = p.life0 = rnd(0.25f, 0.5f);
            p.color = hexColor("#a37a45"); p.r = rnd(2.f, 4.f);
            addParticle(p);
        }
        sfx("explode");
    } else {
        o->opened = true;
        const bool chest = (o->kind == 4);
        dropLoot(o->x, o->y, chest ? 1 : 0, chest ? 3 : 2, o->house);
        addText(o->x, o->y - o->r - 16.f, "搜到物资！", hexColor("#ffd166"), 14.f);
        sfx("pickup");
    }
    nearInteract_ = nullptr;
}

// ============================================================
// 升级
// ============================================================
void Game::gainXP(float v) {
    p_.xp += v;
    if (state_ == GameState::LevelUp) return;
    settleXP();
}

void Game::settleXP() {
    while (p_.xp >= p_.xpNext) {
        p_.xp -= p_.xpNext;
        ++p_.level;
        p_.xpNext = std::floor(4.f + p_.level * 2.6f + std::pow(p_.level, 1.5f) * 0.6f);
        ++pendingLevels_;
    }
    if (pendingLevels_ > 0) openLevelUp();
}

void Game::openLevelUp() {
    if (pendingLevels_ <= 0) return;
    --pendingLevels_;
    state_ = GameState::LevelUp;

    struct Available { int id; bool weapon; int lv; int max; };
    std::vector<Available> avail;
    for (const Card& c : SKILLS) {
        int lv = p_.skillLv.count(c.id) ? p_.skillLv[c.id] : 0;
        if (lv < c.max) avail.push_back({ c.id, false, lv, c.max });
    }
    for (const Card& c : WEAPONS) {
        int lv = p_.weapons.count(c.id) ? p_.weapons[c.id] : 0;
        if (lv < c.max) avail.push_back({ c.id, true, lv, c.max });
    }

    currentChoices_.clear();
    while (currentChoices_.size() < 3 && !avail.empty()) {
        const size_t i = (size_t)rndi(0, (int)avail.size() - 1);
        currentChoices_.push_back(avail[i].id);
        avail.erase(avail.begin() + i);
    }
    sfx("levelup");
}

void Game::applySkill(int id) {
    if (id >= 100) {
        p_.weapons[id] = (p_.weapons.count(id) ? p_.weapons[id] : 0) + 1;
        return;
    }
    switch (id) {
    case 0:  p_.dmgMul += 0.25f; break;
    case 1:  p_.rateMul = std::max(0.12f, p_.rateMul * 0.88f); break;
    case 2:  p_.projectiles += 1; break;
    case 3:  p_.spdMul += 0.12f; break;
    case 4:  p_.maxHp += 25.f; p_.hp = std::min(p_.maxHp, p_.hp + 20.f); break;
    case 5:  p_.regen += 0.8f; break;
    case 6:  p_.magnet += 55.f; break;
    case 7:  p_.pierce += 1; break;
    case 8: {
        ++p_.orbs;
        p_.orbitBlades.clear();
        for (int i = 0; i < p_.orbs; ++i) {
            OrbitBlade b;
            b.ang = i * TAU / p_.orbs;
            p_.orbitBlades.push_back(b);
        }
        break;
    }
    case 9:  p_.crit = std::min(1.f, p_.crit + 0.10f); break;
    case 10:
        ++p_.novaLv;
        p_.novaCd = std::max(3.f, 7.5f - p_.novaLv * 0.6f);
        break;
    case 11: p_.lifesteal += 1.f; break;
    case 12:
        ++p_.shieldMax;
        p_.shieldCd = std::max(6.f, 20.f - 2.f * p_.shieldMax);
        p_.shieldTimer = p_.shieldCd;
        break;
    case 13: ++p_.boomLv; break;
    case 14: p_.armor = std::min(0.8f, p_.armor + 0.08f); break;
    case 15: p_.hp = std::min(p_.maxHp, p_.hp + p_.maxHp * 0.5f); break;
    }
    if (id != 15) p_.skillLv[id] = (p_.skillLv.count(id) ? p_.skillLv[id] : 0) + 1;
}

void Game::chooseSkill(int cardId) {
    if (state_ != GameState::LevelUp) return;
    applySkill(cardId);
    if (pendingLevels_ > 0) { openLevelUp(); return; }
    state_ = GameState::Playing;
    settleXP();
}

// ============================================================
// 武器开火
// ============================================================
void Game::fireWeapon(int id, int lv, Enemy* target) {
    switch (id) {
    case 100: { // 飞剑
        const int n = p_.projectiles + (lv - 1) / 2;
        const float base = p_.weaponAng, spread = n > 1 ? 0.16f : 0.f;
        const float hx = p_.x + std::cos(base) * 16.f;
        const float hy = p_.y - 8.f + std::sin(base) * 10.f;
        for (int i = 0; i < n; ++i) {
            const float a = base + (i - (n - 1) / 2.f) * spread;
            Bullet b;
            b.kind = 0; b.x = hx; b.y = hy;
            b.vx = std::cos(a) * 460.f; b.vy = std::sin(a) * 460.f;
            b.r = 5.f;
            b.dmg = 12.f * p_.dmgMul * (1.f + 0.15f * (lv - 1));
            b.pierce = (float)p_.pierce; b.life = 1.4f;
            bullets_.push_back(b);
        }
        sfx("shoot");
        break;
    }
    case 101: { // 回旋镖
        const int n = 1 + (lv - 1) / 3;
        for (int i = 0; i < n; ++i) {
            const float a = p_.weaponAng + (i - (n - 1) / 2.f) * 0.55f;
            Bullet b;
            b.kind = 1; b.x = p_.x; b.y = p_.y - 6.f;
            b.vx = std::cos(a) * 360.f; b.vy = std::sin(a) * 360.f;
            b.r = 10.f;
            b.dmg = 10.f * p_.dmgMul * (1.f + 0.2f * (lv - 1));
            b.life = 1.7f; b.t = 0.f;
            bullets_.push_back(b);
        }
        sfx("shoot");
        break;
    }
    case 102: { // 追踪弩
        const int n = 1 + (lv - 1) / 3;
        for (int i = 0; i < n; ++i) {
            const float a = p_.weaponAng + (i - (n - 1) / 2.f) * 0.4f;
            Bullet b;
            b.kind = 2; b.x = p_.x; b.y = p_.y - 6.f;
            b.vx = std::cos(a) * 400.f; b.vy = std::sin(a) * 400.f;
            b.r = 4.f;
            b.dmg = 11.f * p_.dmgMul * (1.f + 0.15f * (lv - 1));
            b.life = 2.2f;
            bullets_.push_back(b);
        }
        sfx("shoot");
        break;
    }
    case 103: { // 冰霜
        const int n = 1 + (lv - 1) / 3;
        for (int i = 0; i < n; ++i) {
            const float a = p_.weaponAng + (i - (n - 1) / 2.f) * 0.35f;
            Bullet b;
            b.kind = 3; b.x = p_.x; b.y = p_.y - 6.f;
            b.vx = std::cos(a) * 400.f; b.vy = std::sin(a) * 400.f;
            b.r = 6.f;
            b.dmg = 9.f * p_.dmgMul * (1.f + 0.15f * (lv - 1));
            b.pierce = (float)p_.pierce; b.life = 1.6f;
            bullets_.push_back(b);
        }
        sfx("eshoot");
        break;
    }
    case 104: { // 榴弹
        if (!target) return;
        const float a = std::atan2(target->y - p_.y, target->x - p_.x);
        Bullet b;
        b.kind = 4; b.x = p_.x; b.y = p_.y - 6.f;
        b.vx = std::cos(a) * 280.f; b.vy = std::sin(a) * 280.f;
        b.r = 8.f; b.life = 0.75f;
        b.R = 70.f + lv * 6.f; b.dmg = 20.f + 8.f * lv;
        bullets_.push_back(b);
        sfx("eshoot");
        break;
    }
    case 105: { // 连锁闪电
        if (!target) return;
        const int jumps = 2 + lv;
        std::unordered_set<int> hit;
        Zap z; z.life = 0.2f;
        z.pts.push_back({ p_.x, p_.y - 8.f });
        Enemy* cur = target;
        for (int i = 0; i < jumps && cur; ++i) {
            z.pts.push_back({ cur->x, cur->y - 6.f });
            hit.insert(cur->id);
            damageEnemy(*cur, 14.f * p_.dmgMul * (1.f + 0.15f * (lv - 1)), 0.f, 0.f);
            Enemy* nxt = nullptr;
            float nd = std::numeric_limits<float>::max();
            for (auto& e : enemies_) {
                if (e.dead || hit.count(e.id)) continue;
                const float dd = dist2(e.x, e.y, cur->x, cur->y);
                if (dd < nd && dd < 170.f * 170.f) { nd = dd; nxt = &e; }
            }
            cur = nxt;
        }
        zaps_.push_back(z);
        sfx("nova");
        break;
    }
    case 106: { // 烈焰
        const float R = 110.f + lv * 8.f;
        const float a0 = p_.weaponAng;
        for (auto& e : enemies_) {
            if (e.dead) continue;
            const float a = std::atan2(e.y - p_.y, e.x - p_.x);
            if (dist2(e.x, e.y, p_.x, p_.y) < R * R &&
                std::fabs(angleDiff(a, a0)) < 0.75f) {
                damageEnemy(e, 8.f * p_.dmgMul * (1.f + 0.18f * (lv - 1)), 0.f, 0.f);
                e.burnT = 2.f; e.burnDot = 0.5f;
            }
        }
        for (int i = 0; i < 12; ++i) {
            const float a = a0 + rnd(-0.7f, 0.7f);
            const float dd = rnd(20.f, R);
            Particle p;
            p.x = p_.x + std::cos(a) * dd;
            p.y = p_.y + std::sin(a) * dd;
            p.vx = std::cos(a) * 40.f; p.vy = std::sin(a) * 40.f - 20.f;
            p.life = p.life0 = rnd(0.2f, 0.45f);
            p.color = rnd(0.f, 1.f) < 0.5f ? hexColor("#ff9f43") : hexColor("#ffd166");
            p.r = rnd(3.f, 7.f);
            addParticle(p);
        }
        sfx("explode");
        break;
    }
    }
}

// ============================================================
// 更新
// ============================================================
void Game::update(float dt) {
    interactCd_ = std::max(0.f, interactCd_ - dt);
    gameTime_ += dt;
    playerHouse_ = houseAt(p_.x, p_.y);

    // 玩家移动
    float mx = 0.f, my = 0.f;
    if (keys_['w'] || keys_['W'] || keys_[KEY_UP]) my -= 1.f;
    if (keys_['s'] || keys_['S'] || keys_[KEY_DOWN]) my += 1.f;
    if (keys_['a'] || keys_['A'] || keys_[KEY_LEFT]) mx -= 1.f;
    if (keys_['d'] || keys_['D'] || keys_[KEY_RIGHT]) mx += 1.f;
    p_.moving = (mx != 0.f || my != 0.f);
    if (p_.moving) {
        const float len = std::hypot(mx, my);
        const float spd = 190.f * p_.spdMul;
        p_.x += mx / len * spd * dt;
        p_.y += my / len * spd * dt;
        p_.facing = mx != 0.f ? (mx > 0.f ? 1 : -1) : p_.facing;
        p_.walkT += dt * 11.f;
        resolveCollision(p_);
    }

    if (p_.regen > 0.f) p_.hp = std::min(p_.maxHp, p_.hp + p_.regen * dt);
    p_.iframe = std::max(0.f, p_.iframe - dt);

    // 自动攻击
    Enemy* target = nearestEnemy();
    const bool inRange = target && dist2(target->x, target->y, p_.x, p_.y) < 480.f * 480.f;
    if (inRange) {
        p_.weaponAng = std::atan2(target->y - 6.f - p_.y, target->x - p_.x);
        if (!p_.moving) p_.facing = std::cos(p_.weaponAng) >= 0.f ? 1 : -1;
    }
    for (auto& kv : p_.weapons) {
        const int id = kv.first;
        if (id != 100 && id != 101 && id != 102 && id != 103 && id != 104 && id != 105 && id != 106) continue;
        const int lv = kv.second;
        p_.wpnCd[id] = (p_.wpnCd.count(id) ? p_.wpnCd[id] : 0.f) - dt;
        if (inRange && p_.wpnCd[id] <= 0.f) {
            fireWeapon(id, lv, target);
            float cd = 0.55f;
            if (id == 101) cd = 1.5f;
            else if (id == 102) cd = 0.9f;
            else if (id == 103) cd = 1.1f;
            else if (id == 104) cd = 1.8f;
            else if (id == 105) cd = 1.6f;
            else if (id == 106) cd = 1.3f;
            p_.wpnCd[id] = cd * p_.rateMul;
        }
    }
    p_.atkCd = std::max(0.f, p_.wpnCd.count(100) ? p_.wpnCd[100] : 0.f);

    // 环绕之刃
    for (OrbitBlade& b : p_.orbitBlades) {
        b.ang += dt * 2.6f;
        b.x = p_.x + std::cos(b.ang) * b.r;
        b.y = p_.y - 6.f + std::sin(b.ang) * b.r * 0.6f;
        for (auto& e : enemies_) {
            if (e.dead) continue;
            if (dist2(b.x, b.y, e.x, e.y) < (e.r + 13.f) * (e.r + 13.f) && b.hitCd <= 0.f) {
                damageEnemy(e, 14.f * p_.dmgMul, 0.f, 0.f);
                b.hitCd = 0.35f;
            }
        }
        b.hitCd = std::max(0.f, b.hitCd - dt);
    }

    // 奥术新星
    if (p_.novaLv > 0) {
        p_.novaTimer -= dt;
        if (p_.novaTimer <= 0.f) {
            p_.novaTimer = p_.novaCd;
            sfx("nova");
            const float R = 120.f + p_.novaLv * 40.f;
            Particle p; p.ring = true; p.x = p_.x; p.y = p_.y;
            p.maxR = R; p.life = p.life0 = 0.4f; p.color = hexColor("#9b8cff");
            addParticle(p);
            for (auto& e : enemies_) {
                if (e.dead) continue;
                const float d = std::sqrt(dist2(e.x, e.y, p_.x, p_.y));
                if (d < R) {
                    const float a = std::atan2(e.y - p_.y, e.x - p_.x);
                    damageEnemy(e, 22.f * p_.novaLv * p_.dmgMul, std::cos(a) * 46.f, std::sin(a) * 46.f);
                }
            }
        }
    }

    // 玩家弹幕
    for (auto& b : bullets_) {
        if (b.dead) continue;
        if (b.kind == 1) { // 回旋镖
            b.t += dt; b.life -= dt;
            if (b.t < 0.45f) {
                b.x += b.vx * dt; b.y += b.vy * dt;
            } else {
                const float a = std::atan2(p_.y - b.y, p_.x - b.x);
                b.x += std::cos(a) * 430.f * dt;
                b.y += std::sin(a) * 430.f * dt;
                if (dist2(b.x, b.y, p_.x, p_.y) < 400.f) b.dead = true;
            }
            if (b.life <= 0.f) b.dead = true;
            for (auto& e : enemies_) {
                if (e.dead) continue;
                if (dist2(b.x, b.y, e.x, e.y) < (e.r + b.r) * (e.r + b.r)) {
                    auto it = b.hitTimes.find(e.id);
                    const float last = (it == b.hitTimes.end()) ? -1.f : it->second;
                    if (gameTime_ - last > 0.3f) {
                        b.hitTimes[e.id] = gameTime_;
                        damageEnemy(e, b.dmg, 0.f, 0.f);
                    }
                }
            }
            continue;
        }
        if (b.kind == 4) { // 榴弹
            b.x += b.vx * dt; b.y += b.vy * dt; b.life -= dt;
            bool boom = b.life <= 0.f || b.x < 0.f || b.y < 0.f || b.x > MAP_W || b.y > MAP_H ||
                        hitObstacle(b.x, b.y, b.r);
            for (auto& e : enemies_) {
                if (!e.dead && dist2(b.x, b.y, e.x, e.y) < (e.r + b.r) * (e.r + b.r)) { boom = true; break; }
            }
            if (boom) {
                b.dead = true;
                sfx("explode");
                Particle p; p.ring = true; p.x = b.x; p.y = b.y;
                p.maxR = b.R; p.life = p.life0 = 0.35f; p.color = hexColor("#ff9f43");
                addParticle(p);
                for (int i = 0; i < 10; ++i) {
                    Particle q;
                    q.x = b.x; q.y = b.y;
                    q.vx = rnd(-160.f, 160.f); q.vy = rnd(-160.f, 160.f);
                    q.life = q.life0 = rnd(0.25f, 0.5f);
                    q.color = hexColor("#ff9f43"); q.r = rnd(2.f, 5.f);
                    addParticle(q);
                }
                for (auto& e : enemies_) {
                    if (!e.dead && dist2(e.x, e.y, b.x, b.y) < b.R * b.R)
                        damageEnemy(e, b.dmg * p_.dmgMul, 0.f, 0.f);
                }
            }
            continue;
        }
        if (b.kind == 2) { // 追踪弩
            Enemy* t = nullptr;
            float bd = std::numeric_limits<float>::max();
            for (auto& e : enemies_) {
                if (e.dead) continue;
                const float dd = dist2(e.x, e.y, b.x, b.y);
                if (dd < bd) { bd = dd; t = &e; }
            }
            if (t) {
                const float a = std::atan2(t->y - b.y, t->x - b.x);
                const float cur = std::atan2(b.vy, b.vx);
                const float na = cur + clampf(angleDiff(a, cur), -4.f * dt, 4.f * dt);
                b.vx = std::cos(na) * 400.f; b.vy = std::sin(na) * 400.f;
            }
        }
        b.x += b.vx * dt; b.y += b.vy * dt; b.life -= dt;
        if (b.life <= 0.f || b.x < 0.f || b.y < 0.f || b.x > MAP_W || b.y > MAP_H) b.dead = true;
        if (!b.dead && hitObstacle(b.x, b.y, b.r)) {
            b.dead = true;
            for (int i = 0; i < 4; ++i) {
                Particle p;
                p.x = b.x; p.y = b.y;
                p.vx = rnd(-80.f, 80.f); p.vy = rnd(-80.f, 80.f);
                p.life = p.life0 = 0.25f; p.color = sf::Color(204, 204, 204); p.r = 2.f;
                addParticle(p);
            }
        }
        if (b.dead) continue;
        for (auto& e : enemies_) {
            if (e.dead || b.hitSet.count(e.id)) continue;
            if (dist2(b.x, b.y, e.x, e.y) < (e.r + b.r) * (e.r + b.r)) {
                b.hitSet.insert(e.id);
                const float a = std::atan2(b.vy, b.vx);
                if (b.kind == 3) e.slowT = 1.8f;
                damageEnemy(e, b.dmg, std::cos(a) * 10.f, std::sin(a) * 10.f);
                if ((float)b.hitSet.size() > b.pierce) { b.dead = true; break; }
            }
        }
    }
    bullets_.erase(std::remove_if(bullets_.begin(), bullets_.end(),
        [](const Bullet& b) { return b.dead; }), bullets_.end());

    for (Zap& z : zaps_) z.life -= dt;
    zaps_.erase(std::remove_if(zaps_.begin(), zaps_.end(),
        [](const Zap& z) { return z.life <= 0.f; }), zaps_.end());

    // 敌人
    for (auto& e : enemies_) {
        if (e.dead) continue;
        e.wobble += dt * 6.f;
        e.flash = std::max(0.f, e.flash - dt);
        if (e.slowT > 0.f) e.slowT -= dt;

        if (e.burnT > 0.f) {
            e.burnT -= dt;
            e.burnDot -= dt;
            if (e.burnDot <= 0.f) { e.burnDot = 0.5f; damageEnemy(e, 6.f * p_.dmgMul, 0.f, 0.f); }
            if (e.dead) continue;
        }
        if (e.boss) {
            e.abilityT -= dt;
            if (e.abilityT <= 0.f) { e.abilityT = 5.5f; bossAbility(e); }
        }

        const float a = std::atan2(p_.y - e.y, p_.x - e.x);
        float wob = std::sin(e.wobble) * 0.3f;

        if (e.shape == 5) { // 爆弹虫
            const float db = std::sqrt(dist2(e.x, e.y, p_.x, p_.y));
            if (db < 82.f) {
                e.charging += dt;
                if (e.charging >= 0.9f) {
                    Particle p; p.ring = true; p.x = e.x; p.y = e.y;
                    p.maxR = 95.f; p.life = p.life0 = 0.4f; p.color = hexColor("#ff9f43");
                    addParticle(p);
                    for (int i = 0; i < 14; ++i) {
                        Particle q;
                        q.x = e.x; q.y = e.y;
                        q.vx = rnd(-200.f, 200.f); q.vy = rnd(-200.f, 200.f);
                        q.life = q.life0 = rnd(0.3f, 0.6f);
                        q.color = hexColor("#ff9f43"); q.r = rnd(2.f, 5.f);
                        addParticle(q);
                    }
                    shake_ = std::max(shake_, 8.f);
                    sfx("explode");
                    if (db < 95.f) hurtPlayer(e.dmg);
                    killEnemy(e);
                    continue;
                }
            } else {
                e.charging = std::max(0.f, e.charging - dt * 1.5f);
            }
        }

        if (e.ranged) {
            const float db = std::sqrt(dist2(e.x, e.y, p_.x, p_.y));
            e.shootT -= dt;
            if (e.shootT <= 0.f && db < 430.f) {
                e.shootT = 2.6f;
                const float aa = std::atan2(p_.y - 10.f - e.y, p_.x - e.x);
                EnemyBullet b;
                b.x = e.x; b.y = e.y - 8.f;
                b.vx = std::cos(aa) * 185.f; b.vy = std::sin(aa) * 185.f;
                b.r = 6.f; b.dmg = e.dmg * 0.9f; b.life = 3.f;
                enemyBullets_.push_back(b);
                sfx("eshoot");
            }
        }

        if (!e.fly) {
            const float fx = e.x + std::cos(a) * e.r * 2.2f;
            const float fy = e.y + std::sin(a) * e.r * 2.2f;
            if (hitObstacle(fx, fy, e.r * 0.7f))
                wob += 0.85f * (std::fmod(e.wobble, 2.f) > 1.f ? 1.f : -1.f);
        }
        float moveA = a + wob;
        float spd = e.spd * (e.slowT > 0.f ? 0.5f : 1.f);
        if (e.dashT > 0.f) { e.dashT -= dt; moveA = e.dashA; spd *= 3.6f; }
        if (e.ranged) {
            const float db = std::sqrt(dist2(e.x, e.y, p_.x, p_.y));
            if (db < 200.f) moveA = a + PI;
            else if (db < 270.f) moveA = a + PI / 2.f * (std::fmod(e.wobble, 4.f) > 2.f ? 1.f : -1.f);
        }
        e.x += std::cos(moveA) * spd * dt;
        e.y += std::sin(moveA) * spd * dt;
        if (!e.fly) resolveCollision(e);
        else {
            e.x = clampf(e.x, e.r, MAP_W - e.r);
            e.y = clampf(e.y, e.r, MAP_H - e.r);
        }
        e.walkT += dt * 9.f;
        if (dist2(e.x, e.y, p_.x, p_.y) < (e.r + p_.r) * (e.r + p_.r)) hurtPlayer(e.dmg);
    }
    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
        [](const Enemy& e) { return e.dead; }), enemies_.end());

    // 敌方弹幕
    for (auto& b : enemyBullets_) {
        if (b.dead) continue;
        if (b.homing) {
            const float a = std::atan2(p_.y - b.y, p_.x - b.x);
            const float cur = std::atan2(b.vy, b.vx);
            const float na = cur + clampf(angleDiff(a, cur), -1.6f * dt, 1.6f * dt);
            b.vx = std::cos(na) * 160.f; b.vy = std::sin(na) * 160.f;
        }
        b.x += b.vx * dt; b.y += b.vy * dt; b.life -= dt;
        if (b.life <= 0.f || b.x < 0.f || b.y < 0.f || b.x > MAP_W || b.y > MAP_H ||
            hitObstacle(b.x, b.y, b.r)) {
            b.dead = true;
            for (int i = 0; i < 3; ++i) {
                Particle p;
                p.x = b.x; p.y = b.y;
                p.vx = rnd(-60.f, 60.f); p.vy = rnd(-60.f, 60.f);
                p.life = p.life0 = 0.2f; p.color = hexColor("#c77dff"); p.r = 2.f;
                addParticle(p);
            }
            continue;
        }
        if (dist2(b.x, b.y, p_.x, p_.y) < (b.r + p_.r) * (b.r + p_.r)) {
            b.dead = true;
            hurtPlayer(b.dmg);
        }
    }
    enemyBullets_.erase(std::remove_if(enemyBullets_.begin(), enemyBullets_.end(),
        [](const EnemyBullet& b) { return b.dead; }), enemyBullets_.end());

    // 治疗药水
    for (auto& h : healthDrops_) {
        const float d2 = dist2(h.x, h.y, p_.x, p_.y);
        if (d2 < p_.magnet * p_.magnet) {
            const float a = std::atan2(p_.y - h.y, p_.x - h.x);
            h.x += std::cos(a) * 260.f * dt;
            h.y += std::sin(a) * 260.f * dt;
        }
        if (d2 < (p_.r + h.r + 4.f) * (p_.r + h.r + 4.f)) {
            h.dead = true;
            p_.hp = std::min(p_.maxHp, p_.hp + 15.f);
            addText(p_.x, p_.y - 32.f, "+15 HP", hexColor("#7dff9b"), 14.f);
            sfx("heart");
        }
    }
    healthDrops_.erase(std::remove_if(healthDrops_.begin(), healthDrops_.end(),
        [](const HealthDrop& h) { return h.dead; }), healthDrops_.end());

    // 地面物资（隔墙不吸附）
    for (auto& it : groundLoot_) {
        it.t += dt; it.spin += dt * 1.8f;
        const float d2 = dist2(it.x, it.y, p_.x, p_.y);
        Obstacle* ih = houseAt(it.x, it.y);
        const bool sameSide = (ih == playerHouse_);
        if (sameSide && d2 < p_.magnet * p_.magnet * 0.64f) {
            const float a = std::atan2(p_.y - it.y, p_.x - it.x);
            it.x += std::cos(a) * 200.f * dt;
            it.y += std::sin(a) * 200.f * dt;
        }
        if (sameSide && d2 < (p_.r + it.r + 5.f) * (p_.r + it.r + 5.f)) {
            it.dead = true;
            pickUpItem(it);
        }
    }
    groundLoot_.erase(std::remove_if(groundLoot_.begin(), groundLoot_.end(),
        [](const GroundItem& it) { return it.dead; }), groundLoot_.end());

    nearInteract_ = findNearInteract();

    // 圣盾充能
    if (p_.shieldMax > 0 && p_.shield < p_.shieldMax) {
        p_.shieldTimer -= dt;
        if (p_.shieldTimer <= 0.f) {
            ++p_.shield;
            p_.shieldTimer = p_.shieldCd;
            addText(p_.x, p_.y - 34.f, "圣盾就绪", hexColor("#7de3ff"), 14.f);
            sfx("block");
        }
    }

    // 经验球
    for (auto& o : orbs_) {
        o.life += dt; o.spin += dt * 3.f;
        const float d2 = dist2(o.x, o.y, p_.x, p_.y);
        if (d2 < p_.magnet * p_.magnet) {
            o.pull = std::min(1.f, o.pull + dt * 3.f);
            const float a = std::atan2(p_.y - o.y, p_.x - o.x);
            const float sp = 240.f * o.pull + 60.f;
            o.x += std::cos(a) * sp * dt;
            o.y += std::sin(a) * sp * dt;
        } else {
            o.x += o.vx * dt; o.y += o.vy * dt;
            o.vx *= 0.9f; o.vy *= 0.9f;
        }
        resolveCollision(o);
        if (d2 < (p_.r + o.r + 4.f) * (p_.r + o.r + 4.f)) {
            o.dead = true;
            gainXP(o.val);
            addText(p_.x, p_.y - 32.f, "+" + std::to_string((int)o.val) + " XP", hexColor("#4cc9f0"), 12.f);
            sfx("pickup");
        }
    }
    orbs_.erase(std::remove_if(orbs_.begin(), orbs_.end(),
        [](const Orb& o) { return o.dead; }), orbs_.end());

    // 粒子
    for (auto& p : particles_) {
        p.life -= dt;
        if (p.ring) p.r = std::max(0.f, p.maxR * (1.f - p.life / (p.life0 > 0.f ? p.life0 : 0.4f)));
        else {
            p.x += p.vx * dt; p.y += p.vy * dt;
            p.vx *= 0.92f; p.vy *= 0.92f;
        }
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
        [](const Particle& p) { return p.life <= 0.f; }), particles_.end());

    for (auto& t : texts_) { t.life -= dt; t.y += t.vy * dt; }
    texts_.erase(std::remove_if(texts_.begin(), texts_.end(),
        [](const FloatText& t) { return t.life <= 0.f; }), texts_.end());

    // 生成节奏
    spawnTimer_ -= dt;
    const float interval = std::max(0.25f, 1.6f - gameTime_ / 130.f);
    if (spawnTimer_ <= 0.f) {
        spawnTimer_ = interval;
        const int batch = std::min(6, 1 + (int)(gameTime_ / 70.f));
        for (int i = 0; i < batch; ++i) spawnEnemy();
    }
    if (gameTime_ > 60.f && !bossSpawned_[0]) { bossSpawned_[0] = true; spawnBoss(); }
    if (gameTime_ > 150.f && !bossSpawned_[1]) { bossSpawned_[1] = true; spawnBoss(); }
    if (gameTime_ > 260.f && !bossSpawned_[2]) { bossSpawned_[2] = true; spawnBoss(); }

    // 摄像机
    camX_ += ((p_.x - W_ / 2) - camX_) * std::min(1.f, dt * 6.f);
    camY_ += ((p_.y - H_ / 2) - camY_) * std::min(1.f, dt * 6.f);
    camX_ = clampf(camX_, 0.f, MAP_W - W_);
    camY_ = clampf(camY_, 0.f, MAP_H - H_);

    if (shake_ > 0.f) shake_ = std::max(0.f, shake_ - dt * 30.f);

    // 硬上限
    if (orbs_.size() > CAP_ORBS) {
        const size_t excess = orbs_.size() - CAP_ORBS;
        for (size_t i = 0; i < excess; ++i) gainXP(orbs_[i].val);
        orbs_.erase(orbs_.begin(), orbs_.begin() + excess);
    }
    if (bullets_.size() > CAP_BULLETS) bullets_.erase(bullets_.begin(), bullets_.begin() + (bullets_.size() - CAP_BULLETS));
    if (enemyBullets_.size() > CAP_EENEMY_BULLETS)
        enemyBullets_.erase(enemyBullets_.begin(), enemyBullets_.begin() + (enemyBullets_.size() - CAP_EENEMY_BULLETS));
    if (particles_.size() > CAP_PARTICLES) particles_.erase(particles_.begin(), particles_.begin() + (particles_.size() - CAP_PARTICLES));

    obstacles_.erase(std::remove_if(obstacles_.begin(), obstacles_.end(),
        [](const std::unique_ptr<Obstacle>& o) { return o->dead; }), obstacles_.end());
}
