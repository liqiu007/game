// 音乐与音效开关属于本机偏好，登录前即可读取，不改变任何昵称存档。
#pragma once
#include <filesystem>
#include <fstream>

namespace game {
struct AudioSettings {
    bool music = true;
    bool effects = true;

    // 文件不存在或不完整时保留默认值，两个开关必须一起读成功。
    void load(const std::filesystem::path& path) {
        std::ifstream input(path);
        bool bgm = true, sfx = true;
        if (input >> bgm >> sfx) {
            music = bgm;
            effects = sfx;
        }
    }

    // 只在玩家切换选项时写入。目录不可写时仍能在本次游戏中使用。
    bool save(const std::filesystem::path& path) const {
        if (path.empty()) return false;
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) return false;
        std::ofstream output(path);
        output << music << ' ' << effects << '\n';
        output.close();
        return output.good();
    }
};
}
