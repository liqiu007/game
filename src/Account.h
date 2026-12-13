// 玩家内存档案接口：实现统一放在 PlayerSystem.cpp。
#pragma once
#include <filesystem>
#include <array>
#include <string>
#include <vector>
namespace game {
// 登录界面只读存档预览：按当前输入昵称检索本地档案，返回通关进度、累计星数、金币与装备配色，绝不创建目录或写文件。
struct LoginPreview {
    bool empty = true;       // 去除首尾空格后是否为空
    bool validName = false;  // 是否为 1–20 个可见字符的合法昵称
    bool exists = false;     // 是否命中已有合法存档
    bool corrupted = false;  // 是否存在同名文件但内容损坏
    int clearedLevels = 0;   // 已通关关卡数（0..15）
    int totalStars = 0;      // 十五关累计最高星数（0..45）
    int coins = 0;           // 账户金币数
    int palette = 0;         // 当前装备配色（0 深海蓝 / 1 海盐青 / 2 暮光紫 / 6 暖阳金 / 7 玫瑰红）
};

class Account {
public:
    int coins = 0, owned = 0, unlocked = 1;
    // 当前装备的鲸鱼娘配色（0 深海蓝 / 1 海盐青 / 2 暮光紫 / 6 暖阳金 / 7 玫瑰红），随版本 6 尾部字段持久化并向后兼容旧档。
    int equippedPalette = 0;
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
    // 只读预览本地档案：遵循与登录一致的候选目录与最新时间戳规则，但严禁创建目录、探测文件或写入磁盘。
    static LoginPreview preview(const std::wstring& name, std::filesystem::path root = {});
    static LoginPreview previewInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories);
    bool save(int balance, int items);
    bool earn(int amount);
    bool buy(int item);
    // 切换并持久化当前装备的鲸鱼娘配色；未拥有的商店配色会被拒绝。
    bool equipPalette(int palette);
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
    // 只回退解锁上限，历史最佳纪录、成长与背包继续保留。
    bool returnToChapterEleven();
    bool complete(int chapter, int stars, int score);
};
inline Account account;
}
