// 星级回归：覆盖独立条件组合、门槛边界、击杀保留与真实通关冻结。
#include "StarSystem.h"
#include "World.h"
#include <stdexcept>

namespace game {
namespace {
void requireStar(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
}
void runStarTests() {
    // 第一组：每关枚举八种条件组合，确认不是必须先取得前一星才能取得后一星。
    // 按玩家看到的关号列出限时，0 表示第一星不计时。用独立的目标值检查压线和超时一帧。
    constexpr int limits[] = {60, 0, 0, 0, 0, 90, 85, 100, 0, 0, 0, 0, 0, 75, 0};
    for (int chapter = 0; chapter < 15; ++chapter) {
        const auto rules = starRules(chapter);
        for (int mask = 0; mask < 8; ++mask) {
            World w; w.load(chapter); w.won = true;
            requireStar(rules.coinTarget <= static_cast<int>(w.level.coins.size()), "Star coin quota exceeds available coins");
            const bool pass = (mask & 1) != 0;
            w.challenge.fellIntoPit = !pass;
            w.challenge.killedByLaser = !pass;
            w.challenge.killedBySaw = !pass;
            w.challenge.killedByClaude = !pass;
            w.challenge.blastedClaude = pass;
            w.challenge.hitByGpt = !pass;
            if (chapter == 2) {
                w.scoring.defeatEnemy(0); w.scoring.defeatEnemy(1);
                w.scoring.defeatEnemy(pass ? 2 : 0);
            }
            if ((chapter + 1) % 5 == 0 && pass) w.scoring.defeatBoss();
            if (chapter == 13) w.deaths = 2;
            // 非计时任务即使超时也能拿星。
            w.elapsed = 999;
            if (limits[chapter] > 0) w.elapsed = limits[chapter] + (pass ? 0.0f : FixedStep);
            w.level.feathers.front().collected = (mask & 2) != 0;
            const int coins = rules.coinTarget - ((mask & 4) ? 0 : 1);
            for (int i = 0; i < coins; ++i) w.scoring.collectCoin(i);
            const auto result = evaluateStars(w);
            requireStar(result.count == !!(mask & 1) + !!(mask & 2) + !!(mask & 4), "Independent star combination failed");
            for (int i = 0; i < 3; ++i) requireStar(result.achieved[i] == ((mask & (1 << i)) != 0), "Wrong star objective state");
            w.won = false; requireStar(evaluateStars(w).count == 0, "Unfinished challenge cannot settle stars");
            w.won = true; w.endless = true; requireStar(evaluateStars(w).count == 0, "Endless mode cannot settle stars");
        }
    }
    // 第二组：第三关必须存在可击败的敌人；击杀、收集和累计时间跨重生保留，重开清除。
    World w; w.load(2);
    requireStar(!w.level.enemies.empty(), "Missing Grok");
    w.scoring.defeatEnemy(0); w.scoring.collectCoin(0); w.level.feathers.front().collected = true; w.elapsed = 23;
    w.die(L"星级重生测试"); w.respawn();
    requireStar(w.scoring.defeatedEnemyCount() == 1 && w.scoring.coinsCollected() == 1 &&
        w.level.feathers.front().collected && w.elapsed == 23, "Respawn lost challenge objective progress");
    w.restart();
    requireStar(w.scoring.defeatedEnemyCount() == 0 && w.scoring.coinsCollected() == 0 &&
        !w.level.feathers.front().collected && w.elapsed == 0, "Restart retained old objectives");
    // 通过实际碰撞验证任务记录，重生不能洗掉失败，重开才算新的一局。
    w.load(1); w.player.body.y = 750; w.update({}, FixedStep);
    requireStar(w.respawn() && w.challenge.fellIntoPit, "Pit failure lost on respawn");
    w.restart(); requireStar(!w.challenge.fellIntoPit, "Pit failure retained on restart");
    w.load(11);
    const Rect target = w.level.enemies.front().body;
    w.detonateGrenade(target.x, target.y);
    requireStar(w.challenge.blastedClaude, "Direct grenade kill missing");
    w.load(12); w.player.stunShields = 1;
    w.projectiles.push_back({w.player.body, 0, 0, 1, true, ShotKind::Text});
    w.update({}, FixedStep);
    requireStar(w.challenge.hitByGpt && w.player.stun == 0 && !w.challenge.blastedClaude, "Shielded hit or chapter reset");
    w.load(13); w.won = true; w.deaths = 3;
    requireStar(!evaluateStars(w).achieved[0], "Fourth life counted as speedrun");
    w.load(14); w.dieFromClaude();
    requireStar(w.banPending && !w.respawn(), "Unsaved ban bypassed");
    w.banPending = false;
    requireStar(w.respawn() && w.chapter == 10 && !w.challenge.killedByClaude, "Wrong chapter after ban");
    w.checkpointActive = true; w.dieFromClaude(); w.banPending = false;
    requireStar(w.respawn() && !w.checkpointActive && w.challenge.killedByClaude, "Chapter eleven ban lost");
    w.load(0, true); w.dieFromClaude();
    requireStar(w.dead && !w.banPending && w.respawn() && w.endless, "Endless ban affected campaign");
    // 第三组：通过实际终点触发结算，随后规则更新不得改变分数、用时与星级。
    w.load(0); w.elapsed = 30; w.player.body = w.level.goal; w.update({}, FixedStep);
    requireStar(w.won && evaluateStars(w).count == 1, "Goal did not award timed completion star");
    const auto time = w.elapsed; const auto score = w.scoring.total();
    w.update({false, true, true}, 10);
    requireStar(w.elapsed == time && w.scoring.total() == score && evaluateStars(w).count == 1, "Victory did not freeze result");
    // 第 5 关的 BOSS 现在可以选择绕过；第 15 关仍必须击败 BOSS 才开放终点。
    w.load(4); w.player.body = w.level.goal; w.update({}, FixedStep);
    requireStar(w.won, "Optional boss must not lock the fifth chapter goal");
    w.load(14); w.player.body = w.level.goal; w.update({}, FixedStep);
    requireStar(!w.won, "Final chapter must require the boss before victory");
    // 第四组：按钮边界及空白点击映射，防止全屏坐标转换后误操作。
    requireStar(victoryScreenClick(160, 506) == VictoryAction::Next &&
        victoryScreenClick(400, 530) == VictoryAction::Restart &&
        victoryScreenClick(700, 530) == VictoryAction::Home &&
        victoryScreenClick(360, 530) == VictoryAction::None, "Victory button hit regions mismatch");
}
}
