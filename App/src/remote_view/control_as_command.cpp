#include "control_as_command.h"

namespace {

constexpr uint32_t Backspace = 42;
constexpr uint32_t Tab = 43;
constexpr uint32_t Space = 44;
constexpr uint32_t Delete = 76;
constexpr uint32_t Right = 79;
constexpr uint32_t Left = 80;
constexpr uint32_t LeftControl = 224;
constexpr uint32_t LeftAlt = 226;
constexpr uint32_t LeftGui = 227;
constexpr uint32_t RightControl = 228;
constexpr uint32_t RightAlt = 230;
constexpr uint32_t RightGui = 231;
constexpr uint32_t RightSide = RightControl - LeftControl; // 右边的修饰键比左边的大多少

bool any(const bool (&held)[2])
{
    return held[0] || held[1];
}

} // namespace

ControlAsCommand::StandIn ControlAsCommand::wanted(uint32_t usage)
{
    switch (usage) {
    case Tab:
    case Space: return StandIn::Control;
    case Left:
    case Right:
    case Backspace:
    case Delete: return StandIn::Option;
    default: return StandIn::Command;
    }
}

void ControlAsCommand::become(StandIn standIn, QList<Key> &keys)
{
    if (standIn == standIn_)
        return;
    for (const uint32_t side : {0u, 1u}) {
        if (!control_[side])
            continue;
        keys.append({uint32_t(standIn_) + side * RightSide, false});
        keys.append({uint32_t(standIn) + side * RightSide, true});
    }
    standIn_ = standIn;
}

QList<ControlAsCommand::Key> ControlAsCommand::key(uint32_t usage, bool down, bool repeat)
{
    QList<Key> keys;
    switch (usage) {
    case LeftControl:
    case RightControl: {
        const uint32_t side = usage == RightControl;
        const bool was = control_[side];
        control_[side] = down;
        // 没按下过的松开（按着时焦点走了、又回来）不用发
        if (down || was)
            keys.append({uint32_t(standIn_) + side * RightSide, down, repeat});
        if (!any(control_))
            standIn_ = StandIn::Command;
        return keys;
    }
    case LeftGui:
    case RightGui:
        // 和 Ctrl 换成的键可能是同一个：先换回来
        become(StandIn::Command, keys);
        win_[usage == RightGui] = down;
        keys.append({usage == RightGui ? RightControl : LeftControl, down, repeat});
        return keys;
    case LeftAlt:
    case RightAlt:
        become(StandIn::Command, keys);
        alt_[usage == RightAlt] = down;
        keys.append({usage, down, repeat});
        return keys;
    default:
        break;
    }
    // Shift 这些修饰键不影响 Ctrl 是什么（Ctrl+Shift+Tab）
    const bool modifier = usage > LeftControl && usage < RightGui;
    if (down && !modifier && any(control_))
        become(any(win_) || any(alt_) ? StandIn::Command : wanted(usage), keys);
    keys.append({usage, down, repeat});
    return keys;
}

QList<ControlAsCommand::Key> ControlAsCommand::pointer()
{
    QList<Key> keys;
    become(StandIn::Command, keys);
    return keys;
}
