#include "game.hpp"

sf::Color hexColor(const char* hex) {
    if (!hex || hex[0] != '#') return sf::Color::White;
    unsigned r = 0, g = 0, b = 0, a = 255;
    if (std::sscanf(hex + 1, "%2x%2x%2x", &r, &g, &b) != 3) return sf::Color::White;
    if (std::strlen(hex) >= 9) std::sscanf(hex + 7, "%2x", &a);
    return sf::Color((sf::Uint8)r, (sf::Uint8)g, (sf::Uint8)b, (sf::Uint8)a);
}

const std::array<LootDef, 5> LOOT_DEFS = {{
    { "医疗包",   hexColor("#ff5c7a"), "+" },
    { "护盾电池", hexColor("#7de3ff"), "B" },
    { "经验芯片", hexColor("#4cc9f0"), "X" },
    { "生命结晶", hexColor("#7dff9b"), "*" },
    { "强化药剂", hexColor("#ffb347"), "!" },
}};

// 技能 id 0..15
const std::array<Card, 16> SKILLS = {{
    { 0,  false, "利刃强化", "W", 20, false },
    { 1,  false, "急速射击", "S", 18, false },
    { 2,  false, "分裂弹幕", "M", 12, false },
    { 3,  false, "风之步",   "V", 16, false },
    { 4,  false, "生命上限", "H", 25, false },
    { 5,  false, "再生",     "R", 18, false },
    { 6,  false, "吸取光环", "G", 18, false },
    { 7,  false, "穿透弹",   "P", 12, false },
    { 8,  false, "环绕之刃", "O", 14, false },
    { 9,  false, "致命一击", "C", 15, false },
    { 10, false, "奥术新星", "N", 12, false },
    { 11, false, "吸血",     "L", 12, false },
    { 12, false, "圣盾",     "D", 10, false },
    { 13, false, "死亡绽放", "F", 12, false },
    { 14, false, "钢铁之躯", "A", 10, false },
    { 15, false, "立即回复", "Q", 99, true  },
}};

// 武器 id 100..106
const std::array<Card, 7> WEAPONS = {{
    { 100, true, "飞剑",     "S", 12, false },
    { 101, true, "回旋镖",   "B", 12, false },
    { 102, true, "追踪弩",   "A", 12, false },
    { 103, true, "冰霜法杖", "F", 12, false },
    { 104, true, "榴弹炮",   "G", 12, false },
    { 105, true, "连锁闪电", "Z", 12, false },
    { 106, true, "烈焰喷射", "L", 12, false },
}};

const std::array<EnemyType, 10> ENEMY_TYPES = {{
    { "史莱姆",     18.f,  52.f, 14.f,  8.f,  2.f, hexColor("#6ee76e"), 0, false, false },
    { "蝙蝠",       10.f, 105.f, 10.f,  6.f,  2.f, hexColor("#b06ee7"), 1, true,  false },
    { "骷髅兵",     32.f,  70.f, 15.f, 11.f,  3.f, hexColor("#e8e4d8"), 2, false, false },
    { "重甲兽",     80.f,  38.f, 21.f, 16.f,  6.f, hexColor("#e77e6e"), 3, false, false },
    { "疾影",       22.f, 150.f, 11.f,  9.f,  4.f, hexColor("#6ec3e7"), 4, true,  false },
    { "爆弹虫",     26.f,  92.f, 13.f, 20.f,  5.f, hexColor("#ff9f43"), 5, false, false },
    { "暗影法师",   40.f,  55.f, 15.f, 10.f,  6.f, hexColor("#9d4edd"), 6, false, true  },
    { "毒蜘蛛",     24.f, 120.f, 12.f,  9.f,  3.f, hexColor("#a3d94a"), 7, false, false },
    { "石像鬼",     55.f,  78.f, 16.f, 12.f,  5.f, hexColor("#8892a0"), 8, true,  false },
    { "分裂史莱姆", 42.f,  48.f, 18.f, 10.f,  4.f, hexColor("#4ad9b0"), 9, false, false },
}};

const std::array<EnemyType, 6> GUARDIANS = {{
    { "深渊领主", 700.f, 46.f, 38.f, 30.f, 80.f, hexColor("#ff4d6d"), 10, false, false },
    { "骸骨将军", 700.f, 46.f, 38.f, 30.f, 80.f, hexColor("#e8e4d8"), 11, false, false },
    { "腐化树精", 700.f, 46.f, 38.f, 30.f, 80.f, hexColor("#3f8548"), 12, false, false },
    { "雷影女王", 700.f, 46.f, 38.f, 30.f, 80.f, hexColor("#c77dff"), 13, false, false },
    { "熔岩巨兽", 700.f, 46.f, 38.f, 30.f, 80.f, hexColor("#ff7a3d"), 14, false, false },
    { "虚空之眼", 700.f, 46.f, 38.f, 30.f, 80.f, hexColor("#9b8cff"), 15, false, false },
}};
