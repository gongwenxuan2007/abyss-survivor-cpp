#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <cstdio>
#include <cstring>
#include <list>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// ============================================================
// 常量
// ============================================================
constexpr float MAP_W = 3600.f;
constexpr float MAP_H = 3600.f;
constexpr float TAU = 6.283185307179586f;
constexpr float PI = 3.141592653589793f;
constexpr int WAVE_KILLS = 10;

constexpr int KEY_UP = 128, KEY_DOWN = 129, KEY_LEFT = 130, KEY_RIGHT = 131;

constexpr size_t CAP_ENEMIES   = 300;
constexpr size_t CAP_BULLETS   = 600;
constexpr size_t CAP_ORBS      = 500;
constexpr size_t CAP_PARTICLES = 700;
constexpr size_t CAP_TEXTS     = 90;
constexpr size_t CAP_EENEMY_BULLETS = 300;
constexpr size_t CAP_GROUND_LOOT = 160;

// ============================================================
// 基础工具
// ============================================================
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float dist2(float ax, float ay, float bx, float by) {
    const float dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}
inline float angleDiff(float a, float b) {
    float d = std::fmod(a - b + 3.f * PI, TAU) - PI;
    return d;
}

sf::Color hexColor(const char* hex);

struct Vec2 { float x = 0.f, y = 0.f; };
struct Rect { float x = 0.f, y = 0.f, w = 0.f, h = 0.f; };

// ============================================================
// 物资
// ============================================================
enum class LootType : int { Medkit = 0, Battery = 1, Chip = 2, Crystal = 3, Tonic = 4 };

struct LootDef {
    const char* name;
    sf::Color color;
    const char* icon;
};
extern const std::array<LootDef, 5> LOOT_DEFS;

struct GroundItem {
    float x = 0.f, y = 0.f, r = 9.f, spin = 0.f, t = 0.f;
    LootType type = LootType::Medkit;
    bool dead = false;
};

// ============================================================
// 障碍物
// ============================================================
enum class ObsType : int { Tree = 0, Rock = 1, Pillar = 2, Crate = 3, House = 4, Prop = 5 };

struct Obstacle {
    ObsType type = ObsType::Tree;
    float x = 0.f, y = 0.f, r = 0.f, seed = 0.f;
    bool dead = false, broken = false, opened = false, search = false;

    // 房屋专用
    float w = 0.f, h = 0.f, wall = 0.f, doorW = 0.f;
    std::vector<Rect> walls;

    // 室内家具专用
    int kind = 0;                 // 0 table 1 bed 2 shelf 3 barrel 4 chest 5 crate 6 stove
    Obstacle* house = nullptr;    // 指向所属房屋（稳定指针）
};

// ============================================================
// 实体
// ============================================================
struct Enemy {
    int id = 0;
    float x = 0.f, y = 0.f, r = 0.f;
    float hp = 0.f, maxHp = 0.f, spd = 0.f, dmg = 0.f, xp = 0.f;
    int typeIndex = 0;            // ENEMY_TYPES 索引
    int shape = 0;                // 0..9 普通怪; 10..15 守关者
    bool fly = false, boss = false, ranged = false, elite = false;
    bool dead = false, mini = false, guardian = false;
    int bossKind = -1, star = 0;
    float wobble = 0.f, flash = 0.f, walkT = 0.f;
    float slowT = 0.f, burnT = 0.f, burnDot = 0.f;
    float charging = 0.f, shootT = 0.f, abilityT = 0.f, dashT = 0.f, dashA = 0.f;
    std::string name;
    sf::Color color;
};

struct Bullet {
    int kind = 0;                 // 0 sword 1 boomerang 2 arrow 3 frost 4 bomb
    float x = 0.f, y = 0.f, vx = 0.f, vy = 0.f, r = 0.f;
    float life = 0.f, dmg = 0.f, pierce = 0.f, t = 0.f, R = 0.f;
    bool dead = false;
    std::unordered_set<int> hitSet;
    std::unordered_map<int, float> hitTimes;
};

struct EnemyBullet {
    float x = 0.f, y = 0.f, vx = 0.f, vy = 0.f, r = 0.f, dmg = 0.f, life = 0.f;
    bool homing = false, dead = false;
};

struct Orb {
    float x = 0.f, y = 0.f, vx = 0.f, vy = 0.f, r = 6.f;
    float val = 0.f, pull = 0.f, spin = 0.f, life = 0.f;
    bool dead = false;
};

struct HealthDrop {
    float x = 0.f, y = 0.f, r = 8.f;
    bool dead = false;
};

struct Particle {
    bool ring = false;
    float x = 0.f, y = 0.f, vx = 0.f, vy = 0.f;
    float r = 0.f, maxR = 0.f, life = 0.f, life0 = 0.f;
    sf::Color color;
};

struct FloatText {
    float x = 0.f, y = 0.f, vy = 0.f, life = 0.f, size = 12.f;
    std::string str;
    sf::Color color;
};

struct Zap {
    std::vector<Vec2> pts;
    float life = 0.f;
};

// ============================================================
// 玩家
// ============================================================
struct OrbitBlade { float ang = 0.f, r = 78.f, x = 0.f, y = 0.f, hitCd = 0.f; };

struct Player {
    float x = 0.f, y = 0.f, r = 13.f, hp = 120.f, maxHp = 120.f;
    float dmgMul = 1.f, rateMul = 1.f, spdMul = 1.f;
    int projectiles = 1, pierce = 0;
    float magnet = 110.f, regen = 0.f, crit = 0.05f;
    int orbs = 0;
    std::vector<OrbitBlade> orbitBlades;
    float lifesteal = 0.f, armor = 0.f;
    int shield = 0, shieldMax = 0;
    float shieldCd = 20.f, shieldTimer = 20.f;
    int boomLv = 0;
    std::unordered_map<int, int> weapons;        // 武器 id -> 等级
    std::unordered_map<int, float> wpnCd;        // 武器 id -> 冷却
    int novaLv = 0;
    float novaCd = 8.f, novaTimer = 4.f, atkCd = 0.f, iframe = 0.f;
    int level = 1;
    float xp = 0.f, xpNext = 5.f;
    std::unordered_map<int, int> skillLv;        // 技能 id -> 等级
    float weaponAng = 0.f;
    int facing = 1;
    float walkT = 0.f;
    bool moving = false;
};

// ============================================================
// 卡片定义
// ============================================================
struct Card {
    int id = 0;
    bool weapon = false;
    const char* name = "";
    const char* icon = "";
    int max = 1;
    bool instant = false;
};

// 技能 id 0..15；武器 id 100..106
extern const std::array<Card, 16> SKILLS;
extern const std::array<Card, 7> WEAPONS;

// ============================================================
// 敌人类型定义
// ============================================================
struct EnemyType {
    const char* name;
    float hp, spd, r, dmg, xp;
    sf::Color color;
    int shape;
    bool fly = false, ranged = false;
};
extern const std::array<EnemyType, 10> ENEMY_TYPES;
extern const std::array<EnemyType, 6> GUARDIANS;

// ============================================================
// 游戏主类
// ============================================================
enum class GameState { Title, Playing, LevelUp, GameOver, Paused };

class Game {
public:
    Game();
    bool init();
    void run();

private:
    // ---- 窗口 / 渲染 ----
    sf::RenderWindow window_;
    sf::Font font_;
    bool chineseFont_ = false;
    float W_ = 1280.f, H_ = 720.f;

    sf::View view_;
    sf::RenderTexture terrain_;     // 静态地形缓存
    bool terrainDirty_ = true;

    // ---- 音效 ----
    std::unordered_map<std::string, sf::SoundBuffer> soundBuffers_;
    std::vector<sf::Sound> sounds_;
    std::unordered_map<std::string, float> sfxLast_;
    bool muted_ = false;
    float masterVol_ = 1.f;

    // ---- 状态 ----
    GameState state_ = GameState::Title;
    std::mt19937 rng_;
    Player p_;
    std::vector<std::unique_ptr<Obstacle>> obstacles_;
    std::vector<Obstacle*> houses_;
    std::vector<Rect> ponds_;
    std::vector<Rect> patches_;      // 地形色块
    std::vector<Vec2> flowers_;

    std::list<Enemy> enemies_;    // list：遍历中击杀分裂怪/BOSS召唤时新增元素不会使迭代器失效
    std::vector<Bullet> bullets_;
    std::vector<EnemyBullet> enemyBullets_;
    std::vector<Orb> orbs_;
    std::vector<HealthDrop> healthDrops_;
    std::vector<GroundItem> groundLoot_;
    std::vector<Particle> particles_;
    std::vector<FloatText> texts_;
    std::vector<Zap> zaps_;

    float camX_ = 0.f, camY_ = 0.f;
    float gameTime_ = 0.f, spawnTimer_ = 0.f;
    int kills_ = 0, wave_ = 1;
    int nextEnemyId_ = 1;
    float shake_ = 0.f;
    float timeScale_ = 1.f;
    float interactCd_ = 0.f;
    Obstacle* nearInteract_ = nullptr;
    Obstacle* playerHouse_ = nullptr;
    int pendingLevels_ = 0;
    std::vector<int> currentChoices_;   // 卡片 id 列表

    bool bossSpawned_[3] = { false, false, false };
    float statsT_ = 0.f, fps_ = 60.f;

    // ---- 输入 ----
    bool keys_[256] = {};

    // ============================================================
    // 内部方法
    // ============================================================
    float rnd(float a, float b);
    int rndi(int a, int b);

    // 音效
    void buildSoundBuffers();
    void sfx(const std::string& name);
    void playTone(float freq, float dur, int type, float vol, float slide = 0.f);
    void playNoise(float dur, float vol);

    // 世界
    void buildWorld();
    void addObstacle(std::unique_ptr<Obstacle> o);
    std::vector<Rect> houseWalls(const Obstacle& h) const;
    Rect houseInner(const Obstacle& h) const;
    Obstacle* houseAt(float x, float y);
    void rectCirclePush(Vec2& ent, float r, const Rect& rc) const;
    bool rectHitsCircle(float x, float y, float r, const Rect& rc) const;
    bool rectHitsCircle(float x, float y, float r, float rx, float ry, float rw, float rh) const;
    void resolveCollision(Vec2& ent, float r);
    void resolveCollision(Player& p) { Vec2 v{p.x, p.y}; resolveCollision(v, p.r); p.x = v.x; p.y = v.y; }
    void resolveCollision(Enemy& e) { Vec2 v{e.x, e.y}; resolveCollision(v, e.r); e.x = v.x; e.y = v.y; }
    void resolveCollision(Orb& o) { Vec2 v{o.x, o.y}; resolveCollision(v, o.r); o.x = v.x; o.y = v.y; }
    bool hitObstacle(float x, float y, float r) const;
    void renderTerrain();

    // 游戏流程
    void newGame();
    void spawnEnemy();
    void spawnGuardian();
    void spawnMinion(const Enemy& boss, int typeIndex);
    void spawnBoss();
    void bossAbility(Enemy& e);
    void onKill();
    int starLevel() const { return wave_ / 100; }
    Enemy* nearestEnemy();
    void hurtPlayer(float dmg);
    void damageEnemy(Enemy& e, float dmg, float kx, float ky);
    void killEnemy(Enemy& e);
    void addText(float x, float y, const std::string& str, const sf::Color& color, float size);
    void addParticle(const Particle& p);

    // 物资 / 交互
    LootType rollLoot(int tier);
    void makeGroundItem(float x, float y, LootType type);
    void dropLoot(float x, float y, int tier, int n, Obstacle* house);
    void pickUpItem(const GroundItem& it);
    void tryInteract();
    Obstacle* findNearInteract();

    // 升级
    void gainXP(float v);
    void settleXP();
    void openLevelUp();
    void chooseSkill(int cardId);
    void applySkill(int id);

    // 武器
    void fireWeapon(int id, int lv, Enemy* target);

    // 更新 / 绘制
    void update(float dt);
    void draw();
    void drawWorld();
    void drawObstacle(const Obstacle& o);
    void drawHouse(const Obstacle& h, bool inside);
    void drawGroundItem(const GroundItem& it);
    void drawPlayer();
    void drawEnemy(const Enemy& e);
    void drawMinimap();
    void drawHUD();
    void drawTitle();
    void drawLevelUp();
    void drawGameOver();
    void drawPause();

    // 文本工具
    void text(const std::string& s, float x, float y, unsigned size,
              const sf::Color& c, bool center = false);
};
