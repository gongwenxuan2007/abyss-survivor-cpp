#include "game.hpp"

// ============================================================
// 绘制小工具
// ============================================================
namespace {
    void poly(sf::RenderTarget& t, const std::vector<sf::Vector2f>& pts,
              const sf::Color& fill, const sf::Color& outline = sf::Color::Transparent,
              float ow = 0.f) {
        if (pts.size() < 3) return;
        sf::ConvexShape s(pts.size());
        for (size_t i = 0; i < pts.size(); ++i) s.setPoint(i, pts[i]);
        s.setFillColor(fill);
        if (ow > 0.f) {
            s.setOutlineColor(outline);
            s.setOutlineThickness(ow);
        }
        t.draw(s);
    }

    void circle(sf::RenderTarget& t, float x, float y, float r,
                const sf::Color& c, int segments = 20) {
        sf::CircleShape s(r, segments);
        s.setOrigin(r, r);
        s.setPosition(x, y);
        s.setFillColor(c);
        t.draw(s);
    }

    void ellipse(sf::RenderTarget& t, float x, float y, float rx, float ry,
                 const sf::Color& c, int segments = 24) {
        sf::CircleShape s(1.f, segments);
        s.setScale(rx, ry);
        s.setOrigin(1.f, 1.f);
        s.setPosition(x, y);
        s.setFillColor(c);
        t.draw(s);
    }

    void line(sf::RenderTarget& t, float x1, float y1, float x2, float y2,
              const sf::Color& c, float w = 1.f) {
        sf::Vector2f d(x2 - x1, y2 - y1);
        const float len = std::hypot(d.x, d.y);
        if (len < 0.01f) return;
        sf::RectangleShape r(sf::Vector2f(len, w));
        r.setPosition(x1, y1);
        r.setRotation(std::atan2(d.y, d.x) * 180.f / PI);
        r.setFillColor(c);
        t.draw(r);
    }

    sf::Color shade(sf::Color c, float f) {
        return sf::Color(
            (sf::Uint8)clampf(c.r * f, 0.f, 255.f),
            (sf::Uint8)clampf(c.g * f, 0.f, 255.f),
            (sf::Uint8)clampf(c.b * f, 0.f, 255.f), c.a);
    }
}

void Game::text(const std::string& s, float x, float y, unsigned size,
                const sf::Color& c, bool center) {
    sf::Text t;
    t.setFont(font_);
    t.setString(s);
    t.setCharacterSize(size);
    t.setFillColor(c);
    t.setPosition(x, y);
    if (center) {
        const sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    }
    window_.draw(t);
}

// ============================================================
// 房屋
// ============================================================
void Game::drawHouse(const Obstacle& h, bool inside) {
    const float l = h.x - h.w / 2, r = h.x + h.w / 2;
    const float t = h.y - h.h / 2, b = h.y + h.h / 2;
    const float dx = h.x, dw = h.doorW;
    const float doorL = dx - dw / 2, doorR = dx + dw / 2;
    const float ridge = t - 10.f;      // 屋脊在北侧
    const float eave = b + 10.f;       // 南檐

    // 投影
    ellipse(window_, h.x + 14.f, b + 16.f, h.w * 0.58f, 15.f, sf::Color(0, 0, 0, 80));

    // 屋内地板（屋顶透明时可见）
    const Rect in = houseInner(h);
    sf::RectangleShape floor(sf::Vector2f(in.w, in.h));
    floor.setPosition(in.x, in.y);
    floor.setFillColor(sf::Color(48, 36, 28));
    window_.draw(floor);
    for (float y = in.y + 22.f; y < in.y + in.h; y += 22.f)
        line(window_, in.x, y, in.x + in.w, y, sf::Color(0, 0, 0, 55), 1.f);
    for (int row = 0; row < (int)(in.h / 22.f) + 1; ++row) {
        const float yy = in.y + row * 22.f;
        const float off = (row % 2) * 44.f;
        for (float x = in.x + off; x < in.x + in.w; x += 88.f)
            line(window_, x, yy, x, yy + 22.f, sf::Color(0, 0, 0, 45), 1.f);
    }
    // 地毯
    sf::RectangleShape rug(sf::Vector2f(150.f, 84.f));
    rug.setPosition(h.x - 75.f, h.y - 34.f);
    rug.setFillColor(sf::Color(112, 62, 58));
    window_.draw(rug);
    sf::RectangleShape rugEdge(sf::Vector2f(136.f, 70.f));
    rugEdge.setPosition(h.x - 68.f, h.y - 27.f);
    rugEdge.setFillColor(sf::Color::Transparent);
    rugEdge.setOutlineColor(sf::Color(201, 162, 39, 160));
    rugEdge.setOutlineThickness(2.f);
    window_.draw(rugEdge);

    const float alpha = inside ? 0.10f : 1.f;
    auto A = [&](sf::Color c) { c.a = (sf::Uint8)(c.a * alpha); return c; };

    // 石砌墙体
    for (const Rect& w : h.walls) {
        sf::RectangleShape ws(sf::Vector2f(w.w, w.h));
        ws.setPosition(w.x, w.y);
        ws.setFillColor(A(sf::Color(124, 112, 95)));
        window_.draw(ws);
        line(window_, w.x, w.y + 2.f, w.x + w.w, w.y + 2.f, A(sf::Color(255, 255, 255, 45)), 2.f);
        line(window_, w.x, w.y + w.h - 3.f, w.x + w.w, w.y + w.h - 3.f, A(sf::Color(0, 0, 0, 70)), 3.f);
        if (w.w > w.h) {
            for (float xx = w.x + 18.f; xx < w.x + w.w; xx += 20.f)
                line(window_, xx, w.y, xx, w.y + w.h, A(sf::Color(48, 40, 32, 100)), 1.f);
            line(window_, w.x, w.y + w.h / 2, w.x + w.w, w.y + w.h / 2, A(sf::Color(48, 40, 32, 100)), 1.f);
        } else {
            for (float yy = w.y + 18.f; yy < w.y + w.h; yy += 20.f)
                line(window_, w.x, yy, w.x + w.w, yy, A(sf::Color(48, 40, 32, 100)), 1.f);
        }
    }

    // 南立面（屋檐下：暖色墙 + 两扇窗 + 门洞）
    const float fy = eave - 6.f, fh = 30.f;
    sf::RectangleShape facade(sf::Vector2f(h.w + 8.f, fh));
    facade.setPosition(l - 4.f, fy);
    facade.setFillColor(A(sf::Color(214, 190, 150)));
    window_.draw(facade);
    // 木框架
    line(window_, l - 4.f, fy, r + 4.f, fy, A(sf::Color(92, 62, 38)), 4.f);
    line(window_, l - 4.f, fy + fh, r + 4.f, fy + fh, A(sf::Color(92, 62, 38)), 4.f);
    line(window_, l + 6.f, fy, l + 6.f, fy + fh, A(sf::Color(92, 62, 38)), 4.f);
    line(window_, r - 6.f, fy, r - 6.f, fy + fh, A(sf::Color(92, 62, 38)), 4.f);

    // 窗户
    for (int side = 0; side < 2; ++side) {
        const float wx = side == 0 ? l + 24.f : r - 48.f;
        const float wy = fy + 7.f;
        // 暖光晕
        circle(window_, wx + 10.f, wy + 8.f, 26.f, A(sf::Color(255, 209, 102, 50)));
        sf::RectangleShape wf(sf::Vector2f(20.f, 17.f));
        wf.setPosition(wx, wy);
        wf.setFillColor(A(sf::Color(255, 209, 102)));
        window_.draw(wf);
        wf.setFillColor(sf::Color::Transparent);
        wf.setOutlineColor(A(sf::Color(70, 48, 30)));
        wf.setOutlineThickness(2.f);
        window_.draw(wf);
        line(window_, wx + 10.f, wy, wx + 10.f, wy + 17.f, A(sf::Color(70, 48, 30)), 2.f);
        line(window_, wx, wy + 8.5f, wx + 20.f, wy + 8.5f, A(sf::Color(70, 48, 30)), 2.f);
        // 窗台花箱
        sf::RectangleShape box(sf::Vector2f(22.f, 5.f));
        box.setPosition(wx - 1.f, wy + 17.f);
        box.setFillColor(A(sf::Color(110, 74, 44)));
        window_.draw(box);
        circle(window_, wx + 5.f, wy + 15.f, 2.5f, A(sf::Color(255, 143, 163)));
        circle(window_, wx + 15.f, wy + 15.f, 2.5f, A(sf::Color(199, 125, 255)));
    }

    // 门洞（深色开口 + 半开的门扇）
    sf::RectangleShape door(sf::Vector2f(dw, fh));
    door.setPosition(doorL, fy);
    door.setFillColor(A(sf::Color(32, 22, 14)));
    window_.draw(door);
    sf::RectangleShape frame(sf::Vector2f(dw + 8.f, fh + 4.f));
    frame.setPosition(doorL - 4.f, fy - 2.f);
    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineColor(A(sf::Color(90, 62, 36)));
    frame.setOutlineThickness(4.f);
    window_.draw(frame);
    // 半开门扇
    poly(window_, {
        { doorL + 3.f, fy + 3.f }, { doorL + dw * 0.56f, fy + 3.f },
        { doorL + dw * 0.56f, fy + fh - 3.f }, { doorL + 3.f, fy + fh - 3.f }
    }, A(sf::Color(138, 96, 56)));
    circle(window_, doorR - 8.f, fy + fh / 2, 2.f, A(sf::Color(232, 192, 122)));

    // 门灯 + 石板路
    circle(window_, dx, b + 16.f, 34.f, A(sf::Color(255, 209, 102, 38)));
    circle(window_, doorL - 6.f, fy + 4.f, 4.f, A(sf::Color(255, 209, 102)));
    circle(window_, doorR + 6.f, fy + 4.f, 4.f, A(sf::Color(255, 209, 102)));
    for (int i = 0; i < 4; ++i)
        ellipse(window_, dx + std::sin(i * 1.7f + h.seed * 8.f) * 6.f, b + 24.f + i * 17.f,
                7.f, 3.4f, A(sf::Color(160, 140, 100, 110)));

    // 屋顶：一整片连续斜瓦面（屋脊在北、屋檐在南）
    const float ex1 = l - 14.f, ex2 = r + 14.f;      // 南檐外挑
    poly(window_, { { l + 8.f, ridge }, { r - 8.f, ridge }, { ex2, eave }, { ex1, eave } },
         A(sf::Color(154, 76, 60)));
    // 瓦垄（顺坡向）
    for (int i = 1; i < 18; ++i) {
        const float k = i / 18.f;
        line(window_, l + 8.f + (r - 8.f - l - 8.f) * k, ridge,
             ex1 + (ex2 - ex1) * k, eave, A(sf::Color(60, 24, 18, 90)), 1.f);
    }
    // 横向瓦片分层 + 交错短缝
    for (int j = 1; j < 6; ++j) {
        const float k = j / 6.f;
        const float yy = ridge + (eave - ridge) * k;
        const float xa = (l + 8.f) + (ex1 - l - 8.f) * k;
        const float xb = (r - 8.f) + (ex2 - r + 8.f) * k;
        line(window_, xa, yy, xb, yy, A(sf::Color(60, 24, 18, 90)), 1.f);
        for (int i = (j % 2); i < 18; i += 2) {
            const float kk = i / 18.f;
            const float x2 = xa + (xb - xa) * kk;
            line(window_, x2, yy, x2, yy + (eave - ridge) / 6.f * 0.8f,
                 A(sf::Color(60, 24, 18, 70)), 1.f);
        }
    }
    // 屋脊高光与檐口
    line(window_, l + 6.f, ridge, r - 6.f, ridge, A(sf::Color(74, 35, 29)), 5.f);
    line(window_, l + 6.f, ridge - 2.f, r - 6.f, ridge - 2.f, A(sf::Color(255, 190, 150, 90)), 2.f);
    line(window_, ex1, eave, ex2, eave, A(sf::Color(92, 42, 34)), 5.f);

    // 烟囱与炊烟
    const float cx = dx + h.w * 0.26f;
    sf::RectangleShape chim(sf::Vector2f(12.f, 24.f));
    chim.setPosition(cx - 6.f, ridge - 26.f);
    chim.setFillColor(A(sf::Color(93, 100, 112)));
    window_.draw(chim);
    line(window_, cx - 6.f, ridge - 18.f, cx + 6.f, ridge - 18.f, A(sf::Color(20, 20, 24, 140)), 1.f);
    line(window_, cx - 6.f, ridge - 10.f, cx + 6.f, ridge - 10.f, A(sf::Color(20, 20, 24, 140)), 1.f);
    const float sm = gameTime_ * 0.8f;
    line(window_, cx, ridge - 28.f, cx + std::sin(sm) * 8.f, ridge - 44.f,
         A(sf::Color(200, 200, 200, 70)), 3.f);
    line(window_, cx + std::sin(sm) * 8.f, ridge - 44.f,
         cx + std::sin(sm + 1.f) * 12.f, ridge - 58.f, A(sf::Color(200, 200, 200, 45)), 3.f);

    // 靠近门口的提示
    if (!inside && std::hypot(p_.x - dx, p_.y - b) < 210.f) {
        sf::RectangleShape tip(sf::Vector2f(96.f, 18.f));
        tip.setPosition(dx - 48.f, b + 52.f);
        tip.setFillColor(sf::Color(20, 16, 12, 165));
        window_.draw(tip);
        text("走进门试试", dx, b + 61.f, 11.f, sf::Color(255, 222, 150), true);
    }
}

// ============================================================
// 障碍物：树 / 岩石 / 石柱 / 木箱 / 家具
// ============================================================
void Game::drawObstacle(const Obstacle& o) {
    if (o.dead) return;
    const float s = o.seed;

    if (o.type == ObsType::House) {
        drawHouse(o, playerHouse_ == &o);
        return;
    }

    if (o.type == ObsType::Tree) {
        const float hh = 34.f + s * 16.f;
        const float sway = std::sin(gameTime_ * 1.2f + s * 10.f) * 2.f;
        ellipse(window_, o.x + 6.f, o.y + 4.f, 22.f, 8.f, sf::Color(0, 0, 0, 75));
        // 根须
        for (int i = -1; i <= 1; ++i)
            line(window_, o.x, o.y - 2.f, o.x + i * 13.f, o.y + 6.f, sf::Color(84, 58, 34), 4.f);
        sf::RectangleShape trunk(sf::Vector2f(11.f, hh * 0.55f));
        trunk.setPosition(o.x - 5.5f, o.y - hh * 0.5f);
        trunk.setFillColor(sf::Color(107, 74, 46));
        window_.draw(trunk);
        for (int i = 0; i < 3; ++i)
            line(window_, o.x - 4.f, o.y - hh * 0.45f + i * 10.f,
                 o.x + 4.f, o.y - hh * 0.40f + i * 10.f, sf::Color(70, 46, 28), 1.5f);
        // 三层树冠
        circle(window_, o.x + sway, o.y - hh, 24.f, sf::Color(36, 83, 44));
        circle(window_, o.x - 10.f + sway, o.y - hh + 8.f, 16.f, sf::Color(47, 107, 56));
        circle(window_, o.x + 11.f + sway, o.y - hh + 6.f, 15.f, sf::Color(47, 107, 56));
        circle(window_, o.x - 4.f + sway, o.y - hh - 9.f, 13.f, sf::Color(63, 133, 72));
        circle(window_, o.x - 8.f + sway, o.y - hh - 13.f, 6.f, sf::Color(120, 200, 120, 90));
        if (s > 0.6f) {
            circle(window_, o.x + 9.f + sway, o.y - hh + 2.f, 3.f, sf::Color(255, 120, 90));
            circle(window_, o.x - 14.f + sway, o.y - hh - 2.f, 3.f, sf::Color(255, 120, 90));
        }
        return;
    }

    if (o.type == ObsType::Rock) {
        const float rr = o.r;
        ellipse(window_, o.x + 4.f, o.y + 4.f, rr * 1.05f, rr * 0.4f, sf::Color(0, 0, 0, 70));
        poly(window_, {
            { o.x - rr, o.y + rr * 0.5f }, { o.x - rr * 0.8f, o.y - rr * 0.5f },
            { o.x, o.y - rr }, { o.x + rr * 0.85f, o.y - rr * 0.4f },
            { o.x + rr, o.y + rr * 0.5f }
        }, sf::Color(126, 134, 146));
        poly(window_, {
            { o.x - rr * 0.8f, o.y - rr * 0.5f }, { o.x, o.y - rr },
            { o.x + rr * 0.2f, o.y - rr * 0.1f }, { o.x - rr * 0.3f, o.y + rr * 0.1f }
        }, sf::Color(160, 168, 178));
        line(window_, o.x - rr * 0.2f, o.y - rr * 0.1f, o.x + rr * 0.35f, o.y + rr * 0.35f,
             sf::Color(70, 76, 86), 1.5f);
        if (s > 0.5f) circle(window_, o.x - rr * 0.4f, o.y - rr * 0.1f, 3.f, sf::Color(80, 140, 70, 140));
        return;
    }

    if (o.type == ObsType::Pillar) {
        const float rr = o.r;
        ellipse(window_, o.x + 3.f, o.y + 4.f, rr * 1.4f, rr * 0.5f, sf::Color(0, 0, 0, 70));
        sf::RectangleShape body(sf::Vector2f(rr * 1.7f, rr * 2.6f));
        body.setPosition(o.x - rr * 0.85f, o.y - rr * 1.55f);
        body.setFillColor(sf::Color(146, 142, 132));
        window_.draw(body);
        for (int i = 0; i < 4; ++i)
            line(window_, o.x - rr * 0.5f, o.y - rr * 1.3f + i * rr * 0.55f,
                 o.x + rr * 0.5f, o.y - rr * 1.3f + i * rr * 0.55f,
                 sf::Color(100, 96, 88), 1.f);
        sf::RectangleShape cap(sf::Vector2f(rr * 2.2f, 7.f));
        cap.setPosition(o.x - rr * 1.1f, o.y - rr * 1.75f);
        cap.setFillColor(sf::Color(164, 160, 150));
        window_.draw(cap);
        if (s > 0.55f) circle(window_, o.x + rr * 0.4f, o.y - rr * 0.6f, 3.f, sf::Color(80, 140, 70, 140));
        return;
    }

    if (o.type == ObsType::Crate) {
        const float rr = o.r;
        ellipse(window_, o.x + 3.f, o.y + 4.f, rr * 1.1f, rr * 0.45f, sf::Color(0, 0, 0, 70));
        sf::RectangleShape box(sf::Vector2f(rr * 1.8f, rr * 1.6f));
        box.setPosition(o.x - rr * 0.9f, o.y - rr * 1.5f);
        box.setFillColor(sf::Color(163, 122, 69));
        window_.draw(box);
        for (int i = 0; i < 3; ++i)
            line(window_, o.x - rr * 0.9f, o.y - rr * 1.5f + i * rr * 0.53f,
                 o.x + rr * 0.9f, o.y - rr * 1.5f + i * rr * 0.53f,
                 sf::Color(110, 78, 42), 1.5f);
        line(window_, o.x - rr * 0.9f, o.y - rr * 1.5f, o.x + rr * 0.9f, o.y + rr * 0.1f,
             sf::Color(110, 78, 42), 2.f);
        line(window_, o.x + rr * 0.9f, o.y - rr * 1.5f, o.x - rr * 0.9f, o.y + rr * 0.1f,
             sf::Color(110, 78, 42), 2.f);
        // 铁角
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sy = -1; sy <= 1; sy += 2)
                circle(window_, o.x + sx * rr * 0.8f, o.y - rr * 1.4f + (sy + 1) * rr * 0.7f,
                       2.f, sf::Color(70, 70, 76));
        return;
    }

    if (o.type == ObsType::Prop) {
        const float rr = o.r;
        ellipse(window_, o.x + 2.f, o.y + 3.f, rr, rr * 0.38f, sf::Color(0, 0, 0, 60));
        switch (o.kind) {
        case 0: { // 桌子
            sf::RectangleShape top(sf::Vector2f(rr * 2.f, rr * 1.3f));
            top.setPosition(o.x - rr, o.y - rr * 1.2f);
            top.setFillColor(sf::Color(128, 88, 52));
            window_.draw(top);
            sf::RectangleShape edge(sf::Vector2f(rr * 2.f, 4.f));
            edge.setPosition(o.x - rr, o.y - rr * 1.2f);
            edge.setFillColor(sf::Color(86, 58, 34));
            window_.draw(edge);
            break;
        }
        case 1: { // 床
            sf::RectangleShape bed(sf::Vector2f(rr * 2.2f, rr * 1.5f));
            bed.setPosition(o.x - rr * 1.1f, o.y - rr * 1.5f);
            bed.setFillColor(sf::Color(96, 66, 44));
            window_.draw(bed);
            sf::RectangleShape sheet(sf::Vector2f(rr * 2.f, rr * 0.9f));
            sheet.setPosition(o.x - rr, o.y - rr * 1.4f);
            sheet.setFillColor(sf::Color(214, 200, 178));
            window_.draw(sheet);
            sf::RectangleShape pillow(sf::Vector2f(rr * 0.8f, rr * 0.45f));
            pillow.setPosition(o.x - rr * 0.9f, o.y - rr * 1.35f);
            pillow.setFillColor(sf::Color(246, 240, 224));
            window_.draw(pillow);
            break;
        }
        case 2: { // 书架
            sf::RectangleShape sh(sf::Vector2f(rr * 1.8f, rr * 2.2f));
            sh.setPosition(o.x - rr * 0.9f, o.y - rr * 2.f);
            sh.setFillColor(sf::Color(94, 62, 38));
            window_.draw(sh);
            for (int i = 0; i < 3; ++i) {
                const float yy = o.y - rr * 1.8f + i * rr * 0.7f;
                line(window_, o.x - rr * 0.8f, yy, o.x + rr * 0.8f, yy, sf::Color(58, 38, 24), 2.f);
                for (int j = 0; j < 5; ++j) {
                    sf::RectangleShape bk(sf::Vector2f(rr * 0.22f, rr * 0.5f));
                    bk.setPosition(o.x - rr * 0.75f + j * rr * 0.3f, yy - rr * 0.5f);
                    bk.setFillColor(j % 2 ? sf::Color(180, 70, 60) : sf::Color(70, 110, 150));
                    window_.draw(bk);
                }
            }
            if (o.opened) text("已搜", o.x, o.y - rr * 2.4f, 10.f, sf::Color(140, 140, 140), true);
            break;
        }
        case 3: { // 木桶
            sf::RectangleShape bar(sf::Vector2f(rr * 1.5f, rr * 1.7f));
            bar.setPosition(o.x - rr * 0.75f, o.y - rr * 1.6f);
            bar.setFillColor(sf::Color(132, 92, 54));
            window_.draw(bar);
            for (int i = 0; i < 2; ++i)
                line(window_, o.x - rr * 0.75f, o.y - rr * 1.3f + i * rr * 0.9f,
                     o.x + rr * 0.75f, o.y - rr * 1.3f + i * rr * 0.9f,
                     sf::Color(70, 70, 76), 2.f);
            break;
        }
        case 4: case 5: { // 宝箱 / 木箱
            sf::RectangleShape ch(sf::Vector2f(rr * 1.8f, rr * 1.5f));
            ch.setPosition(o.x - rr * 0.9f, o.y - rr * 1.4f);
            ch.setFillColor(o.kind == 4 ? sf::Color(150, 106, 52) : sf::Color(140, 104, 60));
            window_.draw(ch);
            sf::RectangleShape lid(sf::Vector2f(rr * 1.9f, 5.f));
            lid.setPosition(o.x - rr * 0.95f, o.y - rr * 1.4f);
            lid.setFillColor(o.kind == 4 ? sf::Color(224, 184, 90) : sf::Color(96, 68, 38));
            window_.draw(lid);
            circle(window_, o.x, o.y - rr * 0.7f, 2.5f, sf::Color(240, 210, 120));
            if (o.opened) text("已搜", o.x, o.y - rr * 1.9f, 10.f, sf::Color(140, 140, 140), true);
            break;
        }
        case 6: { // 火炉
            sf::RectangleShape st(sf::Vector2f(rr * 1.5f, rr * 1.3f));
            st.setPosition(o.x - rr * 0.75f, o.y - rr * 1.2f);
            st.setFillColor(sf::Color(80, 74, 70));
            window_.draw(st);
            circle(window_, o.x, o.y - rr * 0.6f, rr * 0.4f, sf::Color(255, 140, 50, 200));
            break;
        }
        }
        return;
    }
}

// ============================================================
// 物资 / 经验球 / 药水
// ============================================================
void Game::drawGroundItem(const GroundItem& it) {
    const LootDef& d = LOOT_DEFS[(int)it.type];
    const float bob = std::sin(it.t * 3.f) * 2.f;
    const float y = it.y + bob;
    circle(window_, it.x, y + 6.f, 12.f, sf::Color(d.color.r, d.color.g, d.color.b, 40));
    sf::RectangleShape gem(sf::Vector2f(13.f, 13.f));
    gem.setOrigin(6.5f, 6.5f);
    gem.setPosition(it.x, y);
    gem.setRotation(it.spin * 57.f);
    gem.setFillColor(d.color);
    gem.setOutlineColor(sf::Color(255, 255, 255, 150));
    gem.setOutlineThickness(1.f);
    window_.draw(gem);
    text(d.icon, it.x, y, 11.f, sf::Color(20, 20, 30), true);
}

// ============================================================
// 玩家
// ============================================================
void Game::drawPlayer() {
    const float x = p_.x, y = p_.y;
    const float bob = p_.moving ? std::sin(p_.walkT) * 2.f : std::sin(gameTime_ * 2.f) * 0.8f;

    ellipse(window_, x + 2.f, y + 12.f, 13.f, 5.f, sf::Color(0, 0, 0, 90));

    // 护盾环
    for (int i = 0; i < p_.shield; ++i) {
        const float a = gameTime_ * 1.4f + i * TAU / std::max(1, p_.shield);
        circle(window_, x + std::cos(a) * 22.f, y - 6.f + std::sin(a) * 16.f, 5.f,
               sf::Color(125, 227, 255, 210), 12);
    }

    // 身体
    const bool flash = p_.iframe > 0.f && (int)(p_.iframe * 18.f) % 2 == 0;
    const sf::Color body = flash ? sf::Color(255, 255, 255) : sf::Color(76, 201, 176);
    const sf::Color dark = flash ? sf::Color(220, 220, 220) : sf::Color(38, 140, 124);

    // 腿
    line(window_, x - 4.f, y + 2.f + bob, x - 6.f + (p_.moving ? std::sin(p_.walkT) * 4.f : 0.f), y + 11.f, dark, 4.f);
    line(window_, x + 4.f, y + 2.f + bob, x + 6.f - (p_.moving ? std::sin(p_.walkT) * 4.f : 0.f), y + 11.f, dark, 4.f);
    // 斗篷
    poly(window_, { { x - 11.f, y - 2.f + bob }, { x + 11.f, y - 2.f + bob },
                    { x + 7.f, y + 6.f + bob }, { x - 7.f, y + 6.f + bob } }, dark);
    // 躯干
    circle(window_, x, y - 4.f + bob, 9.f, body);
    // 头
    circle(window_, x, y - 16.f + bob, 7.f, body);
    // 眼睛（朝向）
    circle(window_, x + p_.facing * 2.5f, y - 17.f + bob, 1.6f, sf::Color(18, 32, 40));

    // 挥剑动画
    if (p_.atkCd > 0.28f) {
        const float a = p_.weaponAng;
        const float k = (p_.atkCd - 0.28f) / 0.27f;
        line(window_, x + std::cos(a) * 8.f, y - 8.f + std::sin(a) * 8.f,
             x + std::cos(a - 0.8f + k * 1.6f) * 30.f,
             y - 8.f + std::sin(a - 0.8f + k * 1.6f) * 30.f,
             sf::Color(220, 240, 255, 220), 4.f);
    }
}

// ============================================================
// 敌人
// ============================================================
void Game::drawEnemy(const Enemy& e) {
    const float x = e.x, y = e.y - 6.f;
    const float r = e.r;
    const sf::Color base = e.flash > 0.f ? sf::Color(255, 255, 255) : e.color;

    ellipse(window_, e.x + 3.f, e.y + 5.f, r * 0.95f, r * 0.35f, sf::Color(0, 0, 0, 80));
    if (e.boss) circle(window_, x, y, r * 1.5f, sf::Color(base.r, base.g, base.b, 35));

    const float wob = std::sin(e.wobble) * 0.09f;
    const float sc = 1.f + wob;

    switch (e.shape) {
    case 0: { // 史莱姆
        const float sq = 1.f + std::sin(e.wobble) * 0.12f;
        ellipse(window_, x, y + r * 0.2f, r, r / sq, base);
        circle(window_, x - r * 0.32f, y - r * 0.3f, r * 0.28f, sf::Color(255, 255, 255, 90));
        circle(window_, x - r * 0.3f, y, 2.5f, sf::Color(12, 16, 20));
        circle(window_, x + r * 0.3f, y, 2.5f, sf::Color(12, 16, 20));
        break;
    }
    case 1: { // 蝙蝠
        const float flap = std::sin(e.walkT * 2.f) * r * 0.5f;
        poly(window_, { { x, y }, { x - r * 1.7f, y - flap }, { x - r * 1.1f, y + r * 0.5f } }, shade(base, 0.8f));
        poly(window_, { { x, y }, { x + r * 1.7f, y - flap }, { x + r * 1.1f, y + r * 0.5f } }, shade(base, 0.8f));
        circle(window_, x, y, r * 0.7f, base);
        line(window_, x - r * 0.7f, y - flap + 2.f, x - r * 1.4f, y - flap, sf::Color(240, 220, 240, 120), 1.f);
        line(window_, x + r * 0.7f, y - flap + 2.f, x + r * 1.4f, y - flap, sf::Color(240, 220, 240, 120), 1.f);
        circle(window_, x - 2.5f, y - 1.f, 1.7f, sf::Color(255, 224, 102));
        circle(window_, x + 2.5f, y - 1.f, 1.7f, sf::Color(255, 224, 102));
        break;
    }
    case 2: { // 骷髅
        circle(window_, x, y - r * 0.35f, r * 0.72f, base);
        sf::RectangleShape jaw(sf::Vector2f(r * 0.7f, r * 0.3f));
        jaw.setPosition(x - r * 0.35f, y + r * 0.05f);
        jaw.setFillColor(shade(base, 0.92f));
        window_.draw(jaw);
        circle(window_, x - r * 0.28f, y - r * 0.4f, r * 0.2f, sf::Color(20, 20, 26));
        circle(window_, x + r * 0.28f, y - r * 0.4f, r * 0.2f, sf::Color(20, 20, 26));
        circle(window_, x - r * 0.28f, y - r * 0.4f, r * 0.08f, sf::Color(255, 80, 80));
        circle(window_, x + r * 0.28f, y - r * 0.4f, r * 0.08f, sf::Color(255, 80, 80));
        line(window_, x - r * 0.2f, y + r * 0.12f, x + r * 0.2f, y + r * 0.12f, sf::Color(60, 50, 46), 1.f);
        break;
    }
    case 3: { // 重甲兽
        circle(window_, x, y, r * 0.85f, shade(base, 0.75f));
        poly(window_, { { x, y - r * 0.85f }, { x + r * 0.6f, y - r * 0.15f },
                        { x, y + r * 0.25f }, { x - r * 0.6f, y - r * 0.15f } }, base);
        for (int i = -1; i <= 1; ++i)
            circle(window_, x + i * r * 0.35f, y - r * 0.15f, 1.8f, sf::Color(255, 220, 160));
        line(window_, x - r * 0.5f, y + r * 0.4f, x - r * 0.7f, y + r * 0.8f, shade(base, 0.6f), 4.f);
        line(window_, x + r * 0.5f, y + r * 0.4f, x + r * 0.7f, y + r * 0.8f, shade(base, 0.6f), 4.f);
        break;
    }
    case 4: { // 疾影
        for (int i = 1; i <= 3; ++i)
            circle(window_, x - std::cos(e.walkT) * i * 6.f, y - std::sin(e.walkT) * i * 4.f,
                   r * (1.f - i * 0.2f), sf::Color(base.r, base.g, base.b, 70 - i * 15));
        circle(window_, x, y, r, base);
        circle(window_, x, y, r * 0.45f, sf::Color(255, 255, 255, 120));
        break;
    }
    case 5: { // 爆弹虫
        const float pulse = e.charging > 0.f ? 1.f + e.charging * 0.5f : 1.f;
        circle(window_, x, y, r * pulse, base);
        for (int i = 0; i < 6; ++i) {
            const float a = i * TAU / 6.f + gameTime_ * 2.f;
            line(window_, x + std::cos(a) * r * 0.8f, y + std::sin(a) * r * 0.8f,
                 x + std::cos(a) * r * 1.3f, y + std::sin(a) * r * 1.3f, shade(base, 0.6f), 2.f);
        }
        line(window_, x, y - r, x + 3.f, y - r - 6.f, sf::Color(60, 50, 40), 2.f);
        circle(window_, x + 3.f, y - r - 7.f, 2.5f, sf::Color(255, 230, 120));
        circle(window_, x - r * 0.25f, y, 1.7f, sf::Color(40, 20, 16));
        circle(window_, x + r * 0.25f, y, 1.7f, sf::Color(40, 20, 16));
        break;
    }
    case 6: { // 法师
        poly(window_, { { x, y - r * 1.2f }, { x + r, y + r * 0.8f }, { x - r, y + r * 0.8f } }, base);
        circle(window_, x, y - r * 0.6f, r * 0.55f, shade(base, 0.7f));
        circle(window_, x - r * 0.2f, y - r * 0.6f, 1.8f, sf::Color(255, 90, 120));
        circle(window_, x + r * 0.2f, y - r * 0.6f, 1.8f, sf::Color(255, 90, 120));
        circle(window_, x + r * 0.9f, y, 3.f, sf::Color(200, 160, 255, 200));
        break;
    }
    case 7: { // 蜘蛛
        for (int i = 0; i < 4; ++i) {
            const float yy = (i - 1.5f) * r * 0.35f;
            const float lg = std::sin(e.walkT + i) * 3.f;
            line(window_, x + r * 0.2f, y + yy, x + r * 1.5f, y + yy * 1.6f + lg, shade(base, 0.6f), 2.f);
            line(window_, x + r * 0.2f, y + yy, x + r * 1.5f, y + yy * 1.6f - lg, shade(base, 0.6f), 2.f);
        }
        circle(window_, x + r * 0.3f, y, r * 0.7f, shade(base, 0.8f));
        circle(window_, x - r * 0.25f, y, r * 0.6f, base);
        for (int i = 0; i < 4; ++i)
            circle(window_, x - r * 0.45f + (i % 2) * r * 0.4f,
                   y - r * 0.25f + (i / 2) * r * 0.5f, 1.7f, sf::Color(255, 77, 109));
        break;
    }
    case 8: { // 石像鬼
        poly(window_, { { x, y }, { x - r * 1.5f, y - r * 0.9f }, { x - r * 0.9f, y + r * 0.6f } }, shade(base, 0.7f));
        poly(window_, { { x, y }, { x + r * 1.5f, y - r * 0.9f }, { x + r * 0.9f, y + r * 0.6f } }, shade(base, 0.7f));
        ellipse(window_, x, y, r * 0.75f, r * 0.9f, base);
        poly(window_, { { x - r * 0.5f, y - r * 0.5f }, { x - r * 0.8f, y - r * 1.3f }, { x - r * 0.1f, y - r * 0.7f } }, base);
        poly(window_, { { x + r * 0.5f, y - r * 0.5f }, { x + r * 0.8f, y - r * 1.3f }, { x + r * 0.1f, y - r * 0.7f } }, base);
        circle(window_, x - r * 0.25f, y - r * 0.2f, 2.f, sf::Color(255, 90, 90));
        circle(window_, x + r * 0.25f, y - r * 0.2f, 2.f, sf::Color(255, 90, 90));
        break;
    }
    case 9: { // 分裂史莱姆
        ellipse(window_, x, y + r * 0.2f, r, r * 0.85f, base);
        circle(window_, x - r * 0.3f, y - r * 0.3f, r * 0.3f, sf::Color(255, 255, 255, 90));
        line(window_, x, y - r * 0.5f, x, y + r * 0.5f, sf::Color(20, 90, 80, 120), 1.5f);
        circle(window_, x - r * 0.3f, y, 2.5f, sf::Color(12, 16, 20));
        circle(window_, x + r * 0.3f, y, 2.5f, sf::Color(12, 16, 20));
        break;
    }
    default: { // 守关者 10..15
        const int kind = e.shape - 10;
        // 身体
        ellipse(window_, x, y + r * 0.15f, r * 0.9f, r, base);
        circle(window_, x, y - r * 0.35f, r * 0.6f, shade(base, 0.85f));
        // 头冠 / 角
        if (kind == 1) { // 骷髅将军
            poly(window_, { { x - r * 0.6f, y - r * 0.8f }, { x, y - r * 1.6f }, { x + r * 0.6f, y - r * 0.8f } }, sf::Color(230, 220, 190));
        } else if (kind == 2) { // 树精
            for (int i = -1; i <= 1; ++i)
                line(window_, x + i * r * 0.5f, y - r * 0.7f, x + i * r * 0.8f, y - r * 1.5f, sf::Color(90, 150, 80), 5.f);
        } else if (kind == 3) { // 女王
            for (int i = -2; i <= 2; ++i)
                line(window_, x + i * r * 0.28f, y - r * 0.8f, x + i * r * 0.4f, y - r * 1.4f, sf::Color(199, 125, 255), 2.f);
        } else if (kind == 4) { // 熔岩巨兽
            circle(window_, x - r * 0.3f, y, r * 0.2f, sf::Color(255, 200, 80));
            circle(window_, x + r * 0.3f, y, r * 0.2f, sf::Color(255, 200, 80));
        } else if (kind == 5) { // 虚空之眼
            circle(window_, x, y - r * 0.3f, r * 0.5f, sf::Color(20, 16, 40));
            circle(window_, x, y - r * 0.3f, r * 0.25f, sf::Color(200, 180, 255));
        }
        circle(window_, x - r * 0.22f, y - r * 0.4f, 3.f, sf::Color(255, 100, 120));
        circle(window_, x + r * 0.22f, y - r * 0.4f, 3.f, sf::Color(255, 100, 120));
        break;
    }
    }

    // 冰霜减速
    if (e.slowT > 0.f) circle(window_, x, y, r * 1.15f, sf::Color(120, 200, 255, 50));
    // 灼烧
    if (e.burnT > 0.f) circle(window_, x, y + r * 0.5f, r * 0.5f, sf::Color(255, 140, 50, 80));
    // 血条
    if (e.hp < e.maxHp || e.boss || e.elite) {
        const float bw = e.boss ? 60.f : (e.elite ? 34.f : 26.f);
        const float by = e.y - e.r - (e.boss ? 20.f : 12.f);
        sf::RectangleShape bg(sf::Vector2f(bw, 4.f));
        bg.setPosition(x - bw / 2, by);
        bg.setFillColor(sf::Color(30, 20, 24, 210));
        window_.draw(bg);
        sf::RectangleShape fg(sf::Vector2f(bw * clampf(e.hp / e.maxHp, 0.f, 1.f), 4.f));
        fg.setPosition(x - bw / 2, by);
        fg.setFillColor(e.boss ? sf::Color(255, 77, 109) : sf::Color(120, 230, 140));
        window_.draw(fg);
    }
    if (e.star > 0)
        text(std::to_string(e.star) + "★", x, e.y - e.r - 26.f, 11.f, sf::Color(255, 209, 102), true);
}

// ============================================================
// 世界绘制
// ============================================================
void Game::drawWorld() {
    if (terrainDirty_) renderTerrain();

    sf::Sprite terrainSprite(terrain_.getTexture());
    window_.draw(terrainSprite);

    struct DrawItem { float y; int kind; const void* ptr; };
    std::vector<DrawItem> items;
    for (const auto& up : obstacles_) {
        const Obstacle* o = up.get();
        if (!o->dead && std::hypot(o->x - (camX_ + W_ / 2), o->y - (camY_ + H_ / 2)) < 900.f)
            items.push_back({ o->y, 0, o });
    }
    for (const Enemy& e : enemies_) {
        if (std::hypot(e.x - (camX_ + W_ / 2), e.y - (camY_ + H_ / 2)) < 900.f)
            items.push_back({ e.y, 1, &e });
    }
    items.push_back({ p_.y, 2, nullptr });
    std::sort(items.begin(), items.end(), [](const DrawItem& a, const DrawItem& b) { return a.y < b.y; });

    for (const DrawItem& d : items) {
        if (d.kind == 0) drawObstacle(*(const Obstacle*)d.ptr);
        else if (d.kind == 1) drawEnemy(*(const Enemy*)d.ptr);
        else drawPlayer();
    }

    // 子弹
    for (const Bullet& b : bullets_) {
        if (b.x < camX_ - 40.f || b.x > camX_ + W_ + 40.f || b.y < camY_ - 40.f || b.y > camY_ + H_ + 40.f) continue;
        switch (b.kind) {
        case 0:
            line(window_, b.x - std::cos(std::atan2(b.vy, b.vx)) * 12.f,
                 b.y - std::sin(std::atan2(b.vy, b.vx)) * 12.f,
                 b.x, b.y, sf::Color(200, 235, 255), 3.f);
            circle(window_, b.x, b.y, 4.f, sf::Color(255, 255, 255));
            break;
        case 1: {
            sf::RectangleShape r(sf::Vector2f(18.f, 7.f));
            r.setOrigin(9.f, 3.5f);
            r.setPosition(b.x, b.y);
            r.setRotation(gameTime_ * 900.f);
            r.setFillColor(sf::Color(232, 168, 72));
            window_.draw(r);
            break;
        }
        case 2: {
            const float a = std::atan2(b.vy, b.vx);
            poly(window_, { { b.x + std::cos(a) * 10.f, b.y + std::sin(a) * 10.f },
                            { b.x + std::cos(a + 2.5f) * 5.f, b.y + std::sin(a + 2.5f) * 5.f },
                            { b.x + std::cos(a - 2.5f) * 5.f, b.y + std::sin(a - 2.5f) * 5.f } },
                 sf::Color(180, 230, 255));
            break;
        }
        case 3:
            circle(window_, b.x, b.y, 7.f, sf::Color(140, 220, 255, 180));
            circle(window_, b.x, b.y, 3.f, sf::Color(240, 255, 255));
            break;
        case 4:
            circle(window_, b.x, b.y, b.r, sf::Color(90, 90, 96));
            circle(window_, b.x, b.y - 4.f, 3.f, sf::Color(255, 180, 80));
            break;
        }
    }

    // 敌方弹幕
    for (const EnemyBullet& b : enemyBullets_) {
        circle(window_, b.x, b.y, b.r + 3.f, sf::Color(199, 125, 255, 45));
        circle(window_, b.x, b.y, b.r, sf::Color(199, 125, 255));
    }

    // 闪电链
    for (const Zap& z : zaps_) {
        const sf::Color c(169, 214, 255, (sf::Uint8)(255.f * clampf(z.life / 0.2f, 0.f, 1.f)));
        for (size_t i = 1; i < z.pts.size(); ++i)
            line(window_, z.pts[i - 1].x, z.pts[i - 1].y, z.pts[i].x, z.pts[i].y, c, 2.5f);
    }

    // 经验球
    for (const Orb& o : orbs_) {
        circle(window_, o.x, o.y, 8.f, sf::Color(76, 201, 240, 40));
        sf::RectangleShape g(sf::Vector2f(8.f, 8.f));
        g.setOrigin(4.f, 4.f);
        g.setPosition(o.x, o.y);
        g.setRotation(o.spin * 57.f);
        g.setFillColor(sf::Color(76, 201, 240));
        window_.draw(g);
    }

    // 药水
    for (const HealthDrop& h : healthDrops_) {
        circle(window_, h.x, h.y, 10.f, sf::Color(125, 255, 155, 45));
        sf::RectangleShape c(sf::Vector2f(12.f, 12.f));
        c.setOrigin(6.f, 6.f);
        c.setPosition(h.x, h.y);
        c.setFillColor(sf::Color(125, 255, 155));
        window_.draw(c);
        line(window_, h.x - 4.f, h.y, h.x + 4.f, h.y, sf::Color(20, 90, 50), 3.f);
        line(window_, h.x, h.y - 4.f, h.x, h.y + 4.f, sf::Color(20, 90, 50), 3.f);
    }

    // 地面物资
    for (const GroundItem& it : groundLoot_)
        if (std::hypot(it.x - (camX_ + W_ / 2), it.y - (camY_ + H_ / 2)) < 700.f)
            drawGroundItem(it);

    // 粒子
    for (const Particle& p : particles_) {
        const float a = 255.f * clampf(p.life / (p.life0 > 0.f ? p.life0 : 0.4f), 0.f, 1.f);
        if (p.ring) {
            // 环形冲击波
            const int seg = 32;
            for (int i = 0; i < seg; ++i) {
                const float a1 = i * TAU / seg, a2 = (i + 1) * TAU / seg;
                line(window_, p.x + std::cos(a1) * p.r, p.y + std::sin(a1) * p.r,
                     p.x + std::cos(a2) * p.r, p.y + std::sin(a2) * p.r,
                     sf::Color(p.color.r, p.color.g, p.color.b, (sf::Uint8)(a * 0.8f)), 3.f);
            }
        } else {
            circle(window_, p.x, p.y, p.r, sf::Color(p.color.r, p.color.g, p.color.b, (sf::Uint8)a));
        }
    }

    // 飘字
    for (const FloatText& t : texts_) {
        const sf::Color c(t.color.r, t.color.g, t.color.b,
                          (sf::Uint8)(255.f * clampf(t.life / 0.8f, 0.f, 1.f)));
        text(t.str, t.x, t.y, (unsigned)t.size, c, true);
    }

    // 交互提示
    if (nearInteract_) {
        const char* label = nearInteract_->type == ObsType::Crate ? "撬开木箱" :
                            nearInteract_->kind == 4 ? "打开宝箱" :
                            nearInteract_->kind == 2 ? "搜刮书架" : "翻找木箱";
        sf::RectangleShape bg(sf::Vector2f(112.f, 26.f));
        bg.setPosition(W_ / 2 - 56.f, H_ - 100.f);
        bg.setFillColor(sf::Color(10, 14, 24, 210));
        sf::View old = window_.getView();
        window_.setView(window_.getDefaultView());
        window_.draw(bg);
        text(std::string("[E] ") + label, W_ / 2, H_ - 87.f, 13.f, sf::Color(255, 222, 150), true);
        window_.setView(old);
    }
}

// ============================================================
// HUD
// ============================================================
void Game::drawMinimap() {
    const float size = 140.f;
    const float x = W_ - size - 16.f;
    const float y = H_ - size - 16.f;
    const float scale = size / MAP_W;

    sf::RectangleShape bg(sf::Vector2f(size, size));
    bg.setPosition(x, y);
    bg.setFillColor(sf::Color(8, 12, 22, 200));
    bg.setOutlineColor(sf::Color(255, 209, 102, 90));
    bg.setOutlineThickness(1.f);
    window_.draw(bg);

    for (const auto& up : obstacles_) {
        const Obstacle& o = *up;
        if (o.dead || o.type == ObsType::Prop) continue;
        sf::Color c = o.type == ObsType::House ? sf::Color(255, 209, 102) :
                      o.type == ObsType::Crate ? sf::Color(180, 130, 70) : sf::Color(90, 150, 100);
        circle(window_, x + o.x * scale, y + o.y * scale, o.type == ObsType::House ? 3.f : 1.5f, c, 6);
    }
    for (const Enemy& e : enemies_) {
        if (e.dead) continue;
        circle(window_, x + e.x * scale, y + e.y * scale,
               e.boss ? 3.5f : 1.5f, e.boss ? sf::Color(255, 77, 109) : sf::Color(230, 100, 100), 6);
    }
    circle(window_, x + p_.x * scale, y + p_.y * scale, 3.f, sf::Color(120, 255, 180), 8);
}

void Game::drawHUD() {
    window_.setView(window_.getDefaultView());

    // 生命 / 经验条
    sf::RectangleShape hpBg(sf::Vector2f(230.f, 16.f));
    hpBg.setPosition(16.f, 16.f);
    hpBg.setFillColor(sf::Color(20, 20, 28, 210));
    window_.draw(hpBg);
    sf::RectangleShape hp(sf::Vector2f(230.f * clampf(p_.hp / p_.maxHp, 0.f, 1.f), 16.f));
    hp.setPosition(16.f, 16.f);
    hp.setFillColor(sf::Color(230, 70, 90));
    window_.draw(hp);
    text(std::to_string((int)p_.hp) + " / " + std::to_string((int)p_.maxHp), 20.f, 18.f, 12.f, sf::Color::White);

    sf::RectangleShape xpBg(sf::Vector2f(230.f, 7.f));
    xpBg.setPosition(16.f, 35.f);
    xpBg.setFillColor(sf::Color(20, 20, 28, 210));
    window_.draw(xpBg);
    sf::RectangleShape xp(sf::Vector2f(230.f * clampf(p_.xp / p_.xpNext, 0.f, 1.f), 7.f));
    xp.setPosition(16.f, 35.f);
    xp.setFillColor(sf::Color(76, 201, 240));
    window_.draw(xp);

    text("Lv " + std::to_string(p_.level), 16.f, 46.f, 13.f, sf::Color(255, 209, 102));

    // 右上角统计
    const int mins = (int)(gameTime_ / 60.f);
    const int secs = (int)gameTime_ % 60;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%02d:%02d   击杀 %d   第 %d 关", mins, secs, kills_, wave_);
    // 右上角统计右对齐
    sf::Text tmp;
    tmp.setFont(font_);
    tmp.setString(buf);
    tmp.setCharacterSize(14);
    tmp.setPosition(W_ - 16.f - tmp.getLocalBounds().width, 16.f);
    window_.draw(tmp);

    if (starLevel() > 0)
        text(std::to_string(starLevel()) + "★ 怪物强化", W_ - 16.f, 34.f, 12.f, sf::Color(255, 159, 67), false);

    // 工具栏
    text("[M] " + std::string(muted_ ? "取消静音" : "静音") + "   [E] 交互   [ESC] 暂停",
         16.f, H_ - 22.f, 12.f, sf::Color(150, 160, 175));

    // 技能列表
    std::string equipped = "装备：";
    for (const auto& kv : p_.weapons)
        equipped += (kv.first == 100 ? "飞剑 Lv" : "武器 Lv") + std::to_string(kv.second) + "  ";
    for (const auto& kv : p_.skillLv)
        equipped += std::to_string(kv.first) + " Lv" + std::to_string(kv.second) + "  ";
    text(equipped, 16.f, 64.f, 12.f, sf::Color(180, 200, 190));

    drawMinimap();
}

// ============================================================
// 覆盖界面
// ============================================================
void Game::drawTitle() {
    window_.setView(window_.getDefaultView());
    sf::RectangleShape dim(sf::Vector2f(W_, H_));
    dim.setFillColor(sf::Color(6, 8, 18, 205));
    window_.draw(dim);

    text("深 渊 幸 存 者", W_ / 2, H_ / 2 - 150.f, 54.f, sf::Color(255, 209, 102), true);
    text("ABYSS  SURVIVOR", W_ / 2, H_ / 2 - 96.f, 18.f, sf::Color(120, 200, 230), true);
    text("WASD / 方向键移动 · 攻击全自动 · E 开箱搜刮 · M 静音", W_ / 2, H_ / 2 - 30.f, 15.f, sf::Color(220, 225, 235), true);
    text("走进亮灯房屋的门口即可进屋；地上的物资走近自动拾取", W_ / 2, H_ / 2 + 2.f, 13.f, sf::Color(150, 190, 170), true);
    text("按  空格  开始", W_ / 2, H_ / 2 + 80.f, 24.f, sf::Color(255, 222, 150), true);
    text("v1.0  ·  C++ / SFML Edition", W_ / 2, H_ - 40.f, 12.f, sf::Color(120, 130, 150), true);
}

void Game::drawLevelUp() {
    window_.setView(window_.getDefaultView());
    sf::RectangleShape dim(sf::Vector2f(W_, H_));
    dim.setFillColor(sf::Color(5, 6, 16, 215));
    window_.draw(dim);

    text("升 级 ！  Lv " + std::to_string(p_.level), W_ / 2, 90.f, 36.f, sf::Color(255, 209, 102), true);

    const float cardW = 230.f, cardH = 280.f, gap = 26.f;
    const float total = currentChoices_.size() * cardW + (currentChoices_.size() - 1) * gap;
    float startX = W_ / 2 - total / 2.f;

    for (size_t i = 0; i < currentChoices_.size(); ++i) {
        const int id = currentChoices_[i];
        const Card* card = nullptr;
        if (id >= 100) card = &WEAPONS[id - 100];
        else card = &SKILLS[id];
        const float x = startX + i * (cardW + gap);
        const float y = H_ / 2 - cardH / 2 + 30.f;

        sf::RectangleShape box(sf::Vector2f(cardW, cardH));
        box.setPosition(x, y);
        box.setFillColor(sf::Color(26, 32, 48, 245));
        box.setOutlineColor(sf::Color(255, 209, 102, 130));
        box.setOutlineThickness(2.f);
        window_.draw(box);

        text(card->icon, x + cardW / 2, y + 50.f, 40.f, sf::Color(255, 209, 102), true);
        text(card->name, x + cardW / 2, y + 108.f, 20.f, sf::Color::White, true);
        text(card->weapon ? "【武器】" : "【技能】", x + cardW / 2, y + 140.f, 13.f,
             card->weapon ? sf::Color(255, 140, 120) : sf::Color(120, 220, 160), true);

        int lv = 0;
        if (card->weapon) lv = p_.weapons.count(id) ? p_.weapons[id] : 0;
        else lv = p_.skillLv.count(id) ? p_.skillLv[id] : 0;
        text("Lv " + std::to_string(lv) + "  →  Lv " + std::to_string(lv + 1),
             x + cardW / 2, y + 172.f, 14.f, sf::Color(255, 222, 150), true);

        // 描述
        std::string desc;
        switch (id) {
        case 0: desc = "攻击伤害 +25%"; break;
        case 1: desc = "攻击间隔 -12%"; break;
        case 2: desc = "额外发射 1 发弹幕"; break;
        case 3: desc = "移动速度 +12%"; break;
        case 4: desc = "生命上限 +25 并回复"; break;
        case 5: desc = "每秒回复 +0.8 生命"; break;
        case 6: desc = "吸取范围 +55"; break;
        case 7: desc = "弹幕穿透 +1"; break;
        case 8: desc = "环绕飞刃 +1"; break;
        case 9: desc = "暴击率 +10%"; break;
        case 10: desc = "新星伤害提升 / 冷却缩短"; break;
        case 11: desc = "每次击杀 +1 生命"; break;
        case 12: desc = "圣盾充能加快"; break;
        case 13: desc = "击杀时爆炸"; break;
        case 14: desc = "受到伤害 -8%"; break;
        case 15: desc = "立即回复 50% 生命"; break;
        case 100: desc = "剑气齐射伤害提升"; break;
        case 101: desc = "回旋镖反复切割敌人"; break;
        case 102: desc = "发射自动追踪的弩箭"; break;
        case 103: desc = "冰弹使命主减速"; break;
        case 104: desc = "抛射榴弹造成范围伤害"; break;
        case 105: desc = "闪电在敌人间跳跃"; break;
        case 106: desc = "扇形喷射烈焰灼烧"; break;
        }
        text(desc, x + cardW / 2, y + 210.f, 12.f, sf::Color(190, 200, 215), true);
        text("按 " + std::to_string(i + 1) + " 选择", x + cardW / 2, y + cardH - 28.f, 13.f,
             sf::Color(255, 209, 102), true);
    }
}

void Game::drawGameOver() {
    window_.setView(window_.getDefaultView());
    sf::RectangleShape dim(sf::Vector2f(W_, H_));
    dim.setFillColor(sf::Color(8, 4, 10, 215));
    window_.draw(dim);

    text("你 死 了", W_ / 2, H_ / 2 - 120.f, 48.f, sf::Color(255, 90, 110), true);
    text("存活 " + std::to_string((int)gameTime_) + " 秒  ·  击杀 " + std::to_string(kills_) +
         "  ·  到达第 " + std::to_string(wave_) + " 关  ·  Lv " + std::to_string(p_.level),
         W_ / 2, H_ / 2 - 30.f, 16.f, sf::Color(220, 225, 235), true);
    text("按  空格  重新开始", W_ / 2, H_ / 2 + 60.f, 22.f, sf::Color(255, 222, 150), true);
}

void Game::drawPause() {
    window_.setView(window_.getDefaultView());
    sf::RectangleShape dim(sf::Vector2f(W_, H_));
    dim.setFillColor(sf::Color(6, 8, 18, 170));
    window_.draw(dim);
    text("暂 停", W_ / 2, H_ / 2 - 30.f, 44.f, sf::Color(255, 209, 102), true);
    text("按 ESC 继续", W_ / 2, H_ / 2 + 40.f, 18.f, sf::Color(220, 225, 235), true);
}

// ============================================================
// 主绘制
// ============================================================
void Game::draw() {
    window_.clear(sf::Color(19, 27, 43));

    const float sx = shake_ > 0.f ? rnd(-shake_, shake_) : 0.f;
    const float sy = shake_ > 0.f ? rnd(-shake_, shake_) : 0.f;

    view_.setCenter(camX_ + W_ / 2.f + sx, camY_ + H_ / 2.f + sy);
    window_.setView(view_);

    if (state_ != GameState::Title) drawWorld();

    if (state_ == GameState::Playing || state_ == GameState::LevelUp || state_ == GameState::Paused)
        drawHUD();

    if (state_ == GameState::Title) drawTitle();
    else if (state_ == GameState::LevelUp) drawLevelUp();
    else if (state_ == GameState::GameOver) drawGameOver();
    else if (state_ == GameState::Paused) drawPause();

    window_.display();
}
