#pragma once

#include <QList>

#include <cstdint>

// Windows 的键盘控制 Mac 时，Ctrl 当 Command 用：Ctrl+C 在 Mac 上也是复制，Win 键当 Control（终端里的 Control+C 是
// Win+C）。和 Mac 连别的电脑时 Command 当 Ctrl 用（remote_input::keyUsage）对称。
//
// 有几个组合键 Mac 上不是用 Command 按的，只按着 Ctrl（可以加 Shift）时 Ctrl 换成别的键：
// - Tab（切换标签）、空格（切换输入法）：Control
// - 左、右方向键（按单词移动），退格、Delete（按单词删）：Option
//
// 进来的是本机键盘上的键，出去的是要发给对方的（都是 HID 键盘用法）
class ControlAsCommand
{
public:
    struct Key
    {
        uint32_t usage = 0;
        bool down = false;
        bool repeat = false;

        bool operator==(const Key &) const = default;
    };

    QList<Key> key(uint32_t usage, bool down, bool repeat);
    // 要按鼠标、滚滚轮了：按着的 Ctrl 换回 Command（Ctrl+Tab 以后没松 Ctrl 就点）
    QList<Key> pointer();
    // 对方那里的键都松开了（RCS_INPUT_RELEASE_ALL）
    void clear() { *this = {}; }

private:
    // Ctrl 现在在对方那里是哪个键（左边那个的用法）
    enum class StandIn : uint32_t { Control = 224, Option = 226, Command = 227 };

    static StandIn wanted(uint32_t usage);
    void become(StandIn standIn, QList<Key> &keys);

    StandIn standIn_ = StandIn::Command;
    // 本机按着的：左、右
    bool control_[2] = {};
    bool win_[2] = {};
    bool alt_[2] = {};
};
