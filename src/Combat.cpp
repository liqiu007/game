// 模块说明：战斗与复合机关。updateCombat() 在一帧内依次处理：
//   坍塌平台 → 锯轮/激光伤害 → 巡逻敌人（Grok 近战、GPT 字符串弹幕、Claude 封禁图片、Gemini 双子星四芒星）
//   → 玩家射击 → BOSS 弹幕 → 炮台 → 隐藏拳头 → 推进子弹并结算命中。
// 敌人形象用 avatar 区分：0=Claude、1=GPT、2=Grok、3=Gemini。新增敌人行为时在这里加分支，
// 并在 SceneRenderer.cpp 的绘制里补对应外观。
// 战斗与复合陷阱：坍塌平台、锯轮、巡逻敌人、激光和 BOSS 弹幕。
#include "Combat.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace game {
bool laserActive(const Laser& laser, float elapsed) {
    // 周期前半段亮起为危险状态，其余时间提供安全通过的窗口。
    return std::fmod(elapsed + laser.offset, laser.period) < laser.activeSeconds;
}
// 首领共用同一套节奏：待机 → 预警 0.6 秒 → 攻击。半血后从下一轮开始加速。
static void updateBoss(World& w, float dt) {
    Rect& boss = w.level.bossBody;
    if (!w.bossActive()) return;
    const float homeX = w.level.goal.x + 40;

    const BossKind kind = w.level.bossKind;
    w.bossAttackTime = std::max(0.0f, w.bossAttackTime - dt);
    const bool wasCharging = w.bossCharging();
    w.bossTimer += dt;
    if (!wasCharging && w.bossCharging()) w.lightningX = w.player.body.x + w.player.body.w / 2;

    if (w.bossTimer >= w.bossInterval) {
        w.bossTimer = 0;
        w.bossInterval = w.bossHealth > 6 ? 2.0f : 1.3f;
        w.bossAttackTime = 0.24f;
        if (kind == BossKind::Pudding) {
            // 焦糖王爵落地，糖浆波沿跑道向左推进，跳起即可躲过。
            w.projectiles.push_back({{boss.x, boss.bottom() - 18, 30, 18}, -160, 0, 3, true});
        } else if (kind == BossKind::Kraken) {
            // 墨皇保留原终关的三发扇形弹幕。
            const float dx = w.player.body.x - boss.x, dy = w.player.body.y - (boss.y + 32);
            const float length = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
            for (float spread : {-45.0f, 0.0f, 45.0f})
                w.projectiles.push_back({{boss.x, boss.y + 32, 10, 10}, dx / length * 160, dy / length * 160 + spread, 4, true});
        } else if (kind == BossKind::Popcorn) {
            w.bossAttackTime = 0.8f;
        }
    }
    // 拳王前半程冲刺，后半程退回原位，碰撞框与贴图一起移动。
    if (kind == BossKind::Popcorn) {
        const float progress = 1 - std::abs(w.bossAttackTime - 0.4f) / 0.4f;
        boss.x = homeX - 155 * progress;
    }
    if (overlaps(w.player.body, boss)) w.hurt(L"你撞上了 BOSS");
    // 只打预警过的那一列，预警阶段本身没有伤害。
    if (kind == BossKind::Cloud && w.bossAttackTime > 0 && overlaps(w.player.body, w.lightningArea()))
        w.hurt(L"你被绯梦雷君的落雷击中了");
}

// 封禁图的中心从 Claude 身前出发，避免整张图直接伸到相邻平台或玩家面前。
static void throwBan(World& w, Enemy& enemy, int direction) {
    const float dx = w.player.body.x - enemy.body.x;
    const float dy = w.player.body.y - enemy.body.y;
    const float length = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
    const float startX = direction > 0 ? enemy.body.right() : enemy.body.x;
    Rect image{startX - BanWidth / 2, enemy.body.bottom() - BanHeight, BanWidth, BanHeight};
    w.projectiles.push_back({image, dx / length * 240, dy / length * 240, 5, true, ShotKind::Ban});
    enemy.axeFlash = 0.35f;
}

// 大图的边角容易擦到脚下或邻台。地形只挡住图心，玩家碰到整张图的任何位置仍会中招。
static bool blockedByPlatform(const World& w, const Projectile& shot) {
    if (shot.kind == ShotKind::Normal) return false;
    Rect probe = shot.body;
    if (shot.kind == ShotKind::Ban) {
        probe = {shot.body.x + shot.body.w / 2 - 2, shot.body.y + shot.body.h / 2 - 2, 4, 4};
    }
    for (std::size_t i = 0; i < w.level.platforms.size(); ++i) {
        if (overlaps(probe, w.level.platforms[i]) && w.platformSolid(i)) return true;
    }
    return false;
}

bool updateCombat(World& w, const Input& input, const Player& before, float dt) {
    // 第一步：踩过的断桥持续倒计时，离开桥面也不会取消坍塌。
    for (auto& f : w.level.fragile) {
        const auto& p = w.level.platforms[f.index];
        if (w.player.grounded && std::abs(w.player.body.bottom() - p.y) < 0.1f &&
            w.player.body.right() > p.x && w.player.body.x < p.right()) f.touched = true;
        if (f.touched && !f.collapsed) { f.timer -= dt; if (f.timer <= 0) w.collapsePlatform(f); }
    }
    // 第二步：更新锯轮的位置，检查开启中的激光和锯轮是否击中角色。
    for (auto& saw : w.level.saws) {
        saw.body.x = saw.originX + std::sin(w.elapsed * saw.rate) * saw.range;
        if (overlaps(w.player.body, saw.body)) {
            w.hurt(L"你碰到了移动锯轮");
            if (w.dead) { w.challenge.killedBySaw = true; return false; }
        }
    }
    for (const auto& laser : w.level.lasers)
        if (laserActive(laser, w.elapsed) && overlaps(w.player.body, laser.body)) {
            w.hurt(L"你被激光击中了");
            if (w.dead) { w.challenge.killedByLaser = true; return false; }
        }
    // 第三步：敌人在各自平台来回巡逻；从上往下踩中会消灭敌人并让角色弹起。
    for (auto& enemy : w.level.enemies) {
        if (!enemy.alive) continue;
        enemy.body.x += enemy.speed * enemy.direction * dt;
        if (enemy.body.x <= enemy.left || enemy.body.x >= enemy.right) {
            enemy.body.x = std::clamp(enemy.body.x, enemy.left, enemy.right); enemy.direction *= -1;
        }
        if (overlaps(w.player.body, enemy.body)) {
            if (w.player.vy > 0 && before.body.bottom() <= enemy.body.y + 6) {
                enemy.alive = false; w.player.vy = -360; w.player.jumpsLeft = 1;
                w.scoring.defeatEnemy(static_cast<std::size_t>(&enemy - w.level.enemies.data()));
            // GPT 只有远程弹幕攻击，贴身接触不会造成伤害；Claude 与 Gemini 保留接触伤害。
            } else if (enemy.avatar == 0 || enemy.avatar == 3) {
                if (enemy.avatar == 0) w.dieFromClaude();
                else w.hurt(L"你撞上了 Gemini");
                if (w.dead) return false;
            }
        }
        if (!enemy.alive) continue;
        enemy.axeFlash = std::max(0.0f, enemy.axeFlash - dt);
        const float dx = w.player.body.x - enemy.body.x;
        const bool rangedBan = enemy.avatar == 0;
        const bool isGemini = enemy.avatar == 3;
        // 只扩大 GPT 的水平识别范围，其他敌人的射程和跳跃躲避窗口保持不变。
        const float rangeX = rangedBan ? 900.0f : (enemy.avatar == 1 ? GptHorizontalRange : 520.0f);
        const float rangeY = rangedBan ? 320.0f : (isGemini ? 180.0f : 48.0f);
        if (std::abs(dx) > rangeX || std::abs(w.player.body.y - enemy.body.y) > rangeY) continue;
        enemy.attackTimer += dt;
        const int direction = dx < 0 ? -1 : 1;
        if (enemy.avatar == 2) {
            // 斧头每次挥击只判定一次，近战覆盖前后近身范围。
            if (enemy.attackTimer >= 1.4f && std::abs(dx) < 64) {
                enemy.attackTimer = 0; enemy.axeFlash = 0.35f;
                if (overlaps(w.player.body, {enemy.body.x - 48, enemy.body.y - 12, 122, 52})) w.hurt(L"你被 Grok 的斧头击中了", 2);
                if (w.dead) return false;
            }
        } else if (isGemini) {
            // Gemini 满 2.6 秒（含 0.60 秒四芒星前摇）后，朝玩家方向发射上下交织的金粉双星。
            if (enemy.attackTimer >= GeminiFireInterval) {
                enemy.attackTimer = 0;
                enemy.axeFlash = 0.35f;
                // 抬高发射中心线，给下摆的星弹留足空间，避免刚发射就撞脚下平台。
                const float centerY = enemy.body.bottom() - GeminiStarAmplitude - 15;
                const auto volley = w.nextStarVolley++;
                for (int color = 0; color < 2; ++color) {
                    w.projectiles.push_back({{enemy.body.x + 6, centerY, 14, 14},
                        direction * GeminiStarSpeed, 0, 5.0f, true, ShotKind::Star, L"", color, volley, centerY});
                }
            }
        } else if (rangedBan) {
            // 终焉关只有固定站位的守门 Claude 连发，沿路巡逻者仍按普通间隔投掷。
            const bool guard = w.level.banStorm && enemy.speed == 0 && enemy.left == enemy.right;
            const float interval = guard ? 0.9f : 4.0f;
            // 浮点累加可能比 0.9 秒少几微秒。跨过间隔的零头留给下一轮。
            if (enemy.attackTimer + 0.00001f < interval) continue;
            enemy.attackTimer = std::max(0.0f, enemy.attackTimer - interval);
            throwBan(w, enemy, direction);
        } else {
            // GPT 首发和后续发射共用同一个间隔，文字按 36 号字宽估算碰撞盒。
            if (enemy.attackTimer < GptFireInterval) continue;
            enemy.attackTimer = 0;
            static std::mt19937 rng(std::random_device{}());
            static const std::wstring gptStrings[]{L"NS方程", L"局部光滑性猜想"};
            const auto& text = gptStrings[std::uniform_int_distribution<int>(0,1)(rng)];
            const float width = static_cast<float>(text.size()) * 36.0f + 6.0f;
            const float x = direction > 0 ? enemy.body.right() : enemy.body.x - width;
            w.projectiles.push_back({{x, enemy.body.y - 12, width, 40}, direction * 260.0f, 0, 4, true, ShotKind::Text, text});
        }
    }
    // 第四步：J 可连续射击，朝向跟随最后一次水平移动；射击有冷却时间。
    if (w.player.vx != 0) w.facing = w.player.vx > 0 ? 1 : -1;
    w.shootCooldown = std::max(0.0f, w.shootCooldown - dt);
    if (input.shoot && w.shootCooldown <= 0) {
        w.projectiles.push_back({{w.player.body.x + (w.facing > 0 ? 24 : -10), w.player.body.y + 10, 10, 5},
            600.0f * w.facing, 0, 2, false});
        w.shootCooldown = 0.22f;
    }
    // 第五步：进入竞技场后才开始首领计时。
    const Rect& boss = w.level.bossBody;
    updateBoss(w, dt);
    if (w.dead) return false;
    // 炮台在附近按模拟时间射击，子弹只沿 X 轴飞行；暂停时计时冻结。
    for (auto& cannon : w.level.cannons) {
        if (std::abs(w.player.body.x - cannon.body.x) > 850) continue;
        cannon.timer += dt;
        if (cannon.timer >= cannon.period) {
            cannon.timer -= cannon.period;
            w.projectiles.push_back({{cannon.body.x - 12, cannon.body.y + 8, 12, 8}, 260.0f * cannon.direction, 0, 2.5f, true});
        }
    }
    // 隐藏拳头只在脚踩顶面时触发，提供一次空中跳跃以便落回平台。
    for (auto& fist : w.level.fists) {
        fist.timer = std::max(0.0f, fist.timer - dt);
        if (fist.timer <= 0 && w.player.grounded && w.player.body.right() > fist.body.x &&
            w.player.body.x < fist.body.right() && std::abs(w.player.body.bottom() - fist.body.bottom()) < 1) {
            fist.timer = 1.5f; w.player.vy = -900; w.player.grounded = false;
            w.player.jumpsLeft = 1; w.player.standingSky = -1;
            w.player.coyote = w.player.jumpCut = w.player.jumpBuffer = 0;
            w.player.stretch = 1;
        }
    }
    // 第六步：推进子弹，处理命中并删除过期对象，避免弹丸无限累积。
    for (auto& shot : w.projectiles) {
        shot.body.x += shot.vx * dt; shot.body.y += shot.vy * dt; shot.life -= dt;
        if (shot.kind == ShotKind::Star && shot.volley != 0) {
            shot.waveAge += dt;
            shot.body.y = shot.starY(shot.waveAge);
        }
        if (blockedByPlatform(w, shot)) shot.life = 0;
    }
    // 先用同一帧的位置结算拦截，再处理角色受击，避免结果取决于弹丸的插入顺序。
    for (auto& bullet : w.projectiles) {
        if (bullet.hostile || bullet.kind != ShotKind::Normal || bullet.life <= 0) continue;
        for (auto& star : w.projectiles) {
            if (star.hostile && star.kind == ShotKind::Star && star.life > 0 && overlaps(bullet.body, star.body)) {
                bullet.life = 0;
                star.life = 0;
                // 交汇时，子弹同时覆盖同一发的另一颗星才触发双消。
                if (star.volley != 0) {
                    for (auto& twin : w.projectiles) {
                        if (twin.volley == star.volley && twin.life > 0 && overlaps(star.body, twin.body) &&
                            overlaps(bullet.body, twin.body)) twin.life = 0;
                    }
                }
                break;
            }
        }
    }
    for (auto& shot : w.projectiles) {
        if (shot.life <= 0) continue;
        if (shot.hostile && overlaps(shot.body, w.player.body)) { shot.life = 0;
            // 测试无敌会直接吃掉封禁弹幕，不进入封禁结算。
            if (shot.kind == ShotKind::Ban) {
                w.dieFromClaude();
                if (w.dead) return false;
                continue;
            }
            // 只有 GPT 的字符串弹幕会眩晕：命中不扣血，只封锁操作 2 秒；其余敌弹照常造成伤害。
            // 已经被眩晕时不再延长，避免多个 GPT 连续命中把角色永久锁死。
            if (shot.kind == ShotKind::Text) {
                // 第十三关考查躲避，抗晕药水拦住眩晕仍然算命中。
                w.challenge.hitByGpt = true;
                if (w.player.stunShields > 0) --w.player.stunShields;
                else if (w.player.stun <= 0.0f) w.player.stun = World::GptStunSeconds;
            } else if (shot.kind == ShotKind::Star) {
                w.hurt(L"你被 Gemini 的四芒星击中了");
            } else w.hurt(L"你被敌方子弹击中了");
            if (w.dead) return false; }
        if (!shot.hostile) {
            for (auto& enemy : w.level.enemies)
                if (enemy.alive && overlaps(shot.body, enemy.body)) {
                    enemy.alive = false; shot.life = 0;
                    w.scoring.defeatEnemy(static_cast<std::size_t>(&enemy - w.level.enemies.data())); break;
                }
            if (shot.life > 0 && w.level.boss && w.bossHealth > 0 && overlaps(shot.body, boss)) {
                --w.bossHealth; shot.life = 0;
                if (w.bossHealth == 0) w.scoring.defeatBoss();
            }
        }
    }
    w.projectiles.erase(std::remove_if(w.projectiles.begin(), w.projectiles.end(), [](const auto& p) { return p.life <= 0; }), w.projectiles.end());
    return true;
}
}
