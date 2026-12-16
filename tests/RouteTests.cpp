// 独立实战路线测试：从出生点开始，保留完整关卡，只通过按键推进世界。
#include "World.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace game {
namespace {
// 优先向终点前进，兼顾落地后可以再次起跳。锁门时留在门前攻击首领。
float progress(const World& world) {
    float x = world.player.body.x;
    if (world.level.bossGate && world.bossHealth > 0) {
        // 在跑道入口前一台对准首领射击，避免同时进入两位守门者的攻击范围。
        const auto& approach = world.level.platforms[world.level.platforms.size() - 4];
        const float firingPoint = approach.x + 32;
        x = firingPoint - std::abs(x - firingPoint) + (12 - world.bossHealth) * 30;
    }
    // 地面等待能躲过激光，还能等下一次射击。避免把所有路线都挤到空中。
    return x + world.player.jumpsLeft * 30 + (world.player.grounded ? 65 : 0) - world.player.stun * 60;
}

// 同一位置保留不同的跳跃阶段，避免每次都选到相同的落点和时机。
bool similar(const Player& a, const Player& b) {
    return a.jumpsLeft == b.jumpsLeft && std::abs(a.body.x - b.body.x) < 20 &&
        std::abs(a.body.y - b.body.y) < 24 && std::abs(a.vy - b.vy) < 150;
}

bool findRoute(const World& start, int frames, std::size_t width) {
    std::vector<World> routes{start};
    float farthest = 0;
    // 每段可选择向右或等待，配合起跳、正常移动或快速下落。全程按住 J。
    for (int round = 0; round < 360 && !routes.empty(); ++round) {
        std::vector<World> next;
        next.reserve(routes.size() * 6);
        for (const auto& route : routes) {
            for (bool right : {true, false}) {
                for (int action = 0; action < 3; ++action) {
                    if (action == 1 && route.player.jumpsLeft == 0) continue;
                    if (action == 2 && route.player.grounded) continue;
                    World trial = route;
                    for (int frame = 0; frame < frames && !trial.dead; ++frame) {
                        const bool jump = action == 1 && frame == 0;
                        // 每段最后一帧松开跳跃键，下一段才能再按。
                        trial.update({false, right, jump, true, action == 2, action == 1 && frame + 1 < frames}, FixedStep);
                        if (trial.won) {
                            std::cout << "PASS chapter " << start.chapter + 1 << " in " << trial.elapsed << "s" << std::endl;
                            return true;
                        }
                    }
                    if (trial.dead) continue;
                    // 已用完二段跳且跌到所有可达平台下方的路线没有落点。
                    if (!trial.player.grounded && trial.player.jumpsLeft == 0 && trial.player.vy > 0) {
                        bool landing = false;
                        for (const auto& p : trial.level.platforms)
                            if (p.right() > trial.player.body.x && p.x < trial.player.body.x + 230 &&
                                p.y >= trial.player.body.bottom()) landing = true;
                        if (!landing) continue;
                    }
                    farthest = std::max(farthest, trial.player.body.x);
                    next.push_back(std::move(trial));
                }
            }
        }
        // 只排序下标，避免排序时反复移动整份地图。
        std::vector<std::size_t> order;
        for (std::size_t i = 0; i < next.size(); ++i) order.push_back(i);
        std::sort(order.begin(), order.end(), [&](auto a, auto b) { return progress(next[a]) > progress(next[b]); });
        routes.clear();
        for (auto i : order) {
            bool duplicate = false;
            for (const auto& kept : routes)
                if (similar(kept.player, next[i].player)) duplicate = true;
            if (!duplicate) routes.push_back(std::move(next[i]));
            if (routes.size() == width) break;
        }
    }
    std::cout << "No route found in chapter " << start.chapter + 1 << ", farthest x=" << farthest << std::endl;
    return false;
}
}

// 各关独立记录结果，便于一次定位多处可能卡住的位置。
int runRouteTests() {
    int failed = 0;
    // 第十关额外抽取四组原生巡逻配置，覆盖不同的 GPT 和 Gemini 分布。
    for (int run = 0; run < 19; ++run) {
        World start;
        start.load(run < 15 ? run : 9);
        // 同一张地图上再试更细的跳跃时机，不重新抽取敌人。
        if (findRoute(start, 20, 18) || findRoute(start, 18, 65) || findRoute(start, 24, 85)) continue;
        // 终焉关守门封禁图横跨多个落点，再以八分之一秒为单位搜索起跳窗口，保留原怪物和伤害。
        if (start.chapter == 14 && findRoute(start, 15, 85)) continue;
        ++failed;
    }
    return failed == 0 ? 0 : 1;
}
}
