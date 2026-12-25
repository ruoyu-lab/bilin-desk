#pragma once

#include <QPoint>
#include <QPointF>

// 滚动换成 SDK 要的：有格的滚轮发整行（RCS_INPUT_WHEEL），触控板、没有格的滚轮、手指发 1/120 行（RCS_INPUT_SCROLL），
// 对方跟着一点点滚，不是一行一行跳。正的是往右、往上（Qt 的横向正值是往左）
class WheelScroll
{
public:
    struct Step
    {
        bool smooth = false; // x、y 是 1/120 行，不然是行
        int x = 0;
        int y = 0;

        bool isNull() const { return !x && !y; }
        friend bool operator==(const Step &, const Step &) = default;
    };

    // Qt 的滚轮事件：angleDelta 一格 120，本机一格滚 linesPerNotch 行。
    // fingers：Mac 的触控板、妙控鼠标（事件分开始、滚动、惯性），按手指走了多少像素（pixelDelta）滚
    Step wheel(QPoint angleDelta, QPoint pixelDelta, bool fingers, int linesPerNotch, bool remoteIsMac);
    // 两个手指在屏幕上滑了 delta：内容跟着手指走，滑 pixelsPerLine 是一行
    Step drag(QPointF delta, qreal pixelsPerLine);

private:
    // 攒够了的 1/120 行；不够的留着下次
    Step smooth(QPointF units);

    QPointF rest_;
};
