#include "raylib.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>

// LOWENDPCS | Rotating Hexagon
// A ball collides with a rotating boundary. Because the wall is moving,
// collision response must be calculated in the wall's reference frame.

namespace {
constexpr int SCREEN_W = 960;
constexpr int SCREEN_H = 1120;
constexpr int SIDES = 6;
constexpr float POLY_RADIUS = 335.0f;
constexpr float BALL_RADIUS = 18.0f;
constexpr float GRAVITY = 900.0f;       // pixels / second^2
constexpr float OMEGA = 1.48f;          // radians / second
constexpr float RESTITUTION = 0.93f;    // 1 = perfectly elastic
constexpr float FIXED_DT = 1.0f / 360.0f;

struct Ball {
    Vector2 position{SCREEN_W * 0.5f + 30.0f, SCREEN_H * 0.5f - 165.0f};
    Vector2 velocity{365.0f, -285.0f};
    std::deque<Vector2> trail;
};

Vector2 Add(Vector2 a, Vector2 b) {
    return {a.x + b.x, a.y + b.y};
}

Vector2 Sub(Vector2 a, Vector2 b) {
    return {a.x - b.x, a.y - b.y};
}

Vector2 Scale(Vector2 v, float scalar) {
    return {v.x * scalar, v.y * scalar};
}

float Dot(Vector2 a, Vector2 b) {
    return a.x * b.x + a.y * b.y;
}

Vector2 Perp(Vector2 v) {
    return {-v.y, v.x};
}

Vector2 Reflect(Vector2 velocity, Vector2 normal, float restitution) {
    // normal points into the allowed region of the hexagon.
    const float normalSpeed = Dot(velocity, normal);
    return Sub(velocity, Scale(normal, (1.0f + restitution) * normalSpeed));
}

std::array<Vector2, SIDES> MakeVertices(Vector2 center, float angle) {
    std::array<Vector2, SIDES> points{};
    for (int i = 0; i < SIDES; ++i) {
        const float a = angle + (2.0f * PI * static_cast<float>(i) / SIDES);
        points[i] = {
            center.x + std::cos(a) * POLY_RADIUS,
            center.y + std::sin(a) * POLY_RADIUS
        };
    }
    return points;
}

float ResolveBallAgainstRotatingHexagon(
    Ball& ball,
    const std::array<Vector2, SIDES>& points,
    Vector2 center
) {
    float strongestImpact = 0.0f;

    // Multiple passes help resolve a ball touching near a polygon corner.
    for (int pass = 0; pass < 3; ++pass) {
        for (int i = 0; i < SIDES; ++i) {
            const Vector2 a = points[i];
            const Vector2 b = points[(i + 1) % SIDES];
            const Vector2 edge = Sub(b, a);
            const Vector2 normal = Scale(Perp(edge), 1.0f / std::sqrt(Dot(edge, edge)));
            const float distance = Dot(Sub(ball.position, a), normal);

            if (distance < BALL_RADIUS) {
                // Keep the ball inside the moving polygon.
                ball.position = Add(ball.position, Scale(normal, BALL_RADIUS - distance));

                const Vector2 contact = Sub(ball.position, Scale(normal, BALL_RADIUS));
                const Vector2 r = Sub(contact, center);

                // Rigid-body velocity at the contact point: omega cross r.
                const Vector2 wallV = {-OMEGA * r.y, OMEGA * r.x};
                const Vector2 relV = Sub(ball.velocity, wallV);
                const float vn = Dot(relV, normal);

                // Only reflect when the ball is moving into the wall.
                if (vn < 0.0f) {
                    strongestImpact = std::max(strongestImpact, -vn);
                    const Vector2 reflected = Reflect(relV, normal, RESTITUTION);
                    ball.velocity = Add(wallV, reflected);
                }
            }
        }
    }
    return strongestImpact;
}

void ResetBall(Ball& ball) {
    ball.position = {SCREEN_W * 0.5f + 30.0f, SCREEN_H * 0.5f - 165.0f};
    ball.velocity = {365.0f, -285.0f};
    ball.trail.clear();
}
} // namespace

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "LOWENDPCS | Rotating Hexagon Physics");
    SetTargetFPS(120);

    const Vector2 center{SCREEN_W * 0.5f, SCREEN_H * 0.5f - 5.0f};
    Ball ball;
    float angle = 0.0f;
    float accumulator = 0.0f;
    bool paused = false;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        if (IsKeyPressed(KEY_R)) {
            ResetBall(ball);
            angle = 0.0f;
            accumulator = 0.0f;
        }

        const float frameTime = std::min(GetFrameTime(), 1.0f / 30.0f);
        if (!paused) accumulator += frameTime;

        while (!paused && accumulator >= FIXED_DT) {
            angle += OMEGA * FIXED_DT;
            ball.velocity.y += GRAVITY * FIXED_DT;
            ball.position = Add(ball.position, Scale(ball.velocity, FIXED_DT));

            const auto points = MakeVertices(center, angle);
            ResolveBallAgainstRotatingHexagon(ball, points, center);

            ball.trail.push_back(ball.position);
            if (ball.trail.size() > 120) ball.trail.pop_front();
            accumulator -= FIXED_DT;
        }

        const auto points = MakeVertices(center, angle);

        BeginDrawing();
        ClearBackground(Color{12, 17, 29, 255});
        DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H,
                               Color{12, 17, 29, 255}, Color{19, 31, 47, 255});
        DrawCircleGradient(static_cast<int>(center.x), static_cast<int>(center.y),
                           390.0f, Color{24, 69, 88, 55}, Color{12, 17, 29, 0});

        DrawText("LOWENDPCS  /  C++ PHYSICS", 42, 35, 20, Color{169, 190, 207, 255});
        DrawText("CAN IT ESCAPE?", 42, 78, 42, Color{246, 249, 252, 255});
        DrawText("A ball colliding with a moving boundary", 44, 132, 19,
                 Color{151, 174, 194, 255});

        // Dark interior, bright cyan boundary and subtle amber accent.
        DrawPoly(center, SIDES, POLY_RADIUS, angle * RAD2DEG, Color{30, 39, 54, 255});
        for (int i = 0; i < SIDES; ++i) {
            const Vector2 a = points[i];
            const Vector2 b = points[(i + 1) % SIDES];
            DrawLineEx(a, b, 11.0f, Color{25, 104, 146, 110});
            DrawLineEx(a, b, 5.0f, Color{54, 196, 239, 255});
            DrawLineEx(a, b, 1.5f, Color{181, 230, 255, 255});
        }

        for (std::size_t i = 1; i < ball.trail.size(); ++i) {
            const float age = static_cast<float>(i) / ball.trail.size();
            const unsigned char alpha = static_cast<unsigned char>(40 + 190 * age);
            const float thickness = 1.5f + 5.0f * age;
            DrawLineEx(ball.trail[i - 1], ball.trail[i], thickness,
                       Color{35, 205, 226, alpha});
        }

        // Ball shadow, warm body, and specular highlight.
        DrawCircle(static_cast<int>(ball.position.x + 4),
                   static_cast<int>(ball.position.y + 7), BALL_RADIUS + 4,
                   Color{3, 7, 14, 130});
        DrawCircleGradient(static_cast<int>(ball.position.x),
                           static_cast<int>(ball.position.y), BALL_RADIUS + 2,
                           Color{255, 207, 126, 255}, Color{226, 91, 40, 255});
        DrawCircle(static_cast<int>(ball.position.x - 6),
                   static_cast<int>(ball.position.y - 7), 5,
                   Color{255, 246, 221, 240});

        DrawText(TextFormat("g = %.0f px/s^2", GRAVITY), 45, SCREEN_H - 82, 18,
                 Color{114, 207, 232, 255});
        DrawText(TextFormat("omega = %.2f rad/s", OMEGA), 45, SCREEN_H - 52, 18,
                 Color{246, 184, 105, 255});
        DrawText(paused ? "SPACE: resume  |  R: reset" : "SPACE: pause  |  R: reset",
                 490, SCREEN_H - 52, 17, Color{155, 174, 193, 255});
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
