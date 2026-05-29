// Rikitake Two-Disk Dynamo - Geomagnetic Reversal Simulation
// Butterfly Effect: tiny changes in initial conditions → completely different magnetic polarity timing
// C++17 + SFML 2.6
#include <SFML/Graphics.hpp>
#include <cmath>
#include <vector>
using namespace sf;

const float H = 0.0005f;
const int SKIP = 8;

struct Vec3 { float x, y, z; };

Vec3 derivative(Vec3 s, float mu) {
    return {
        -s.x + s.y * s.z,
        -s.y - mu * s.y + s.x * s.z,
        1.0f - s.x * s.z
    };
}

Vec3 rk4(Vec3 s, float mu) {
    Vec3 k1 = derivative(s, mu);
    Vec3 k2 = derivative({s.x + H*k1.x/2, s.y + H*k1.y/2, s.z + H*k1.z/2}, mu);
    Vec3 k3 = derivative({s.x + H*k2.x/2, s.y + H*k2.y/2, s.z + H*k2.z/2}, mu);
    Vec3 k4 = derivative({s.x + H*k3.x, s.y + H*k3.y, s.z + H*k3.z}, mu);
    return {
        s.x + (H/6.0f)*(k1.x + 2*k2.x + 2*k3.x + k4.x),
        s.y + (H/6.0f)*(k1.y + 2*k2.y + 2*k3.y + k4.y),
        s.z + (H/6.0f)*(k1.z + 2*k2.z + 2*k3.z + k4.z)
    };
}

Color hsb(float h, float s, float b) {
    h = fmod(h, 360.0f);
    int hi = int(h / 60.0f) % 6;
    float f = h / 60.0f - floor(h / 60.0f);
    float p = b * (1.0f - s);
    float q = b * (1.0f - f * s);
    float t = b * (1.0f - (1.0f - f) * s);
    float r, g, bl;
    switch(hi) {
        case 0: r=b; g=t; bl=p; break;
        case 1: r=q; g=b; bl=p; break;
        case 2: r=p; g=b; bl=t; break;
        case 3: r=p; g=q; bl=b; break;
        case 4: r=t; g=p; bl=b; break;
        case 5: r=b; g=p; bl=q; break;
    }
    return {(Uint8)(r*255), (Uint8)(g*255), (Uint8)(bl*255)};
}

int main() {
    RenderWindow w(VideoMode(1000, 800), "Rikitake Dynamo - Geomagnetic Reversal");
    w.setFramerateLimit(60);

    Vec3 s1 = {0.1f, 0.0f, 1.0f};
    Vec3 s2 = {0.1f + 0.0001f, 0.0f, 1.0f};
    float mu = 1.5f;

    VertexArray lines1(LinesStrip), lines2(LinesStrip);

    Font f;
    if (!f.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf")) {
        f.loadFromFile("/usr/share/fonts/truetype/freefont/FreeMono.ttf");
    }

    Text info;
    info.setFont(f);
    info.setCharacterSize(16);
    info.setFillColor(Color::White);
    info.setPosition(10, 10);

    Text label;
    label.setFont(f);
    label.setCharacterSize(14);
    label.setFillColor(Color(200,200,200));

    float time = 0.0f;
    int steps = 0;
    bool showLabels = true;

    while (w.isOpen()) {
        Event e;
        while (w.pollEvent(e)) {
            if (e.type == Event::Closed) w.close();
            if (e.type == Event::KeyPressed) {
                if (e.key.code == Keyboard::Escape) w.close();
                if (e.key.code == Keyboard::L) showLabels = !showLabels;
                if (e.key.code == Keyboard::R) {
                    s1 = {0.1f, 0.0f, 1.0f};
                    s2 = {0.1f + 0.0001f, 0.0f, 1.0f};
                    lines1.clear(); lines2.clear(); time=0; steps=0;
                }
                if (e.key.code == Keyboard::Space) {
                    mu += 0.1f;
                    s1 = {0.1f, 0.0f, 1.0f};
                    s2 = {0.1f + 0.0001f, 0.0f, 1.0f};
                    lines1.clear(); lines2.clear(); time=0; steps=0;
                }
            }
        }

        for (int i = 0; i < SKIP; ++i) {
            Vec3 ns1 = rk4(s1, mu);
            Vec3 ns2 = rk4(s2, mu);
            s1 = ns1; s2 = ns2;
            time += H; steps++;
        }

        auto map = [](float v, float lo, float hi, float screen_lo, float screen_hi) {
            return (v - lo) / (hi - lo) * (screen_hi - screen_lo) + screen_lo;
        };
        float x1 = map(s1.x, -3.0f, 3.0f, 0.0f, 960.0f);
        float y1 = map(s1.y, -3.0f, 3.0f, 0.0f, 760.0f);
        float x2 = map(s2.x, -3.0f, 3.0f, 0.0f, 960.0f);
        float y2 = map(s2.y, -3.0f, 3.0f, 0.0f, 760.0f);

        float hue1 = 220.0f + s1.z * 30.0f;
        float hue2 = 20.0f + s2.z * 30.0f;

        lines1.append(Vertex({x1, y1}, hsb(fmod(hue1,360.0f), 0.8f, 0.9f)));
        lines2.append(Vertex({x2, y2}, hsb(fmod(hue2,360.0f), 0.8f, 0.9f)));

        w.clear(Color(15,15,25));
        w.draw(lines1);
        w.draw(lines2);

        if (showLabels) {
            CircleShape dot1(4), dot2(4);
            dot1.setFillColor(Color(100,180,255));
            dot2.setFillColor(Color(255,150,50));
            dot1.setPosition(x1-4, y1-4);
            dot2.setPosition(x2-4, y2-4);
            w.draw(dot1); w.draw(dot2);

            label.setString("Trajectory 1 (Δ=0)");
            label.setPosition(x1+8, y1-20);
            w.draw(label);
            label.setString("Trajectory 2 (Δ=0.0001)");
            label.setPosition(x2+8, y2+4);
            w.draw(label);
        }

        info.setString("Rikitake Dynamo | t=" + std::to_string((int)time) +
            " | μ=" + std::to_string(mu).substr(0,4) +
            " | steps=" + std::to_string(steps) +
            "\n[L] toggle labels | [R] reset | [Space] +μ | [Esc] quit");
        w.draw(info);

        w.display();
    }
    return 0;
}
