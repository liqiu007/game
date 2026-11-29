// 玩家内存档案接口：实现统一放在 PlayerSystem.cpp。
#pragma once
#include <filesystem>
#include <array>
#include <string>
#include <vector>
namespace game {
class Account {
public:
    int coins = 0, owned = 0, unlocked = 1;
    // 养成进度：每关白饭只记一次，属性点可在移速与弹跳之间分配。
    // speedUpgrades/jumpUpgrades 保存已投入的点数；实际属性由 10 + 0.618 * 点数计算。
    int riceMask = 0;
    int attributePoints = 0;
    int speedUpgrades = 0;
    int jumpUpgrades = 0;
    // 手榴弹是商店消耗品：购买数量跨死亡、跨关卡保存在账户里，每次投掷消耗 1 枚。
    int grenades = 0;
    static constexpr int PotionPrice = 12, PotionLimit = 2;
    int potions = 0;
    bool buyPotion();
    bool usePotion();
    std::array<int, 15> bestStars{}, bestScores{};
    std::wstring nickname;
    bool ready = false;
    std::filesystem::path path;
    // 实际选中的存档目录；与默认目录不同说明自动改用了备用可写位置。
    std::filesystem::path directory;
    bool fallbackDirectory = false;
    // 最近一次落盘是否失败；界面据此提示，避免通关进度被静默丢弃。
    bool lastSaveFailed = false;
    // 同昵称打开同一份本地档案；root 为空时自动挑选第一个可写目录。
    bool login(const std::wstring& name, std::filesystem::path root = {});
    // 按候选目录顺序登录：读取第一份存在的存档，写入第一个可写目录；测试与回退共用这一入口。
    bool loginInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories);
    bool save(int balance, int items);
    bool earn(int amount);
    bool buy(int item);
    // 白饭奖励按关卡编号去重；chapter 使用 0 基下标。
    bool awardRice(int chapter);
    // 消耗 1 点属性：0 移速、1 弹跳；失败时不改变内存与存档。
    bool spendAttribute(int kind);
    // 死亡退款：把已投入的移速/弹跳点数全部退回 attributePoints，属性回到基础 10。
    bool resetUpgrades();
    // 商店手榴弹：每枚 20 金币，购买数量没有上限并随账户持久化。
    bool buyGrenade();
    // 投掷时消耗一枚；保存失败会完整回滚，避免“用了却还在”的漏洞。
    bool useGrenade();
    bool resetCampaign();
    bool complete(int chapter, int stars, int score);
};
inline Account account;
}
