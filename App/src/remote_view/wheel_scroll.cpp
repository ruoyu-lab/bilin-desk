#include "remote_view/wheel_scroll.h"

namespace {

constexpr int Notch = 120; // Qt 的 angleDelta 一格、一行里的份数都是 120

// 触控板上走多少像素是对方的一行。Mac 上一行是 10 像素：和直接在那台 Mac 上滚一样远；
// 别的系统一行大得多，走 20 像素滚一行
constexpr qreal MacLinePx = 10;
constexpr qreal OtherLinePx = 20;

} // namespace

WheelScroll::Step WheelScroll::wheel(QPoint angleDelta, QPoint pixelDelta, bool fingers, int linesPerNotch,
                                     bool remoteIsMac)
{
    if (fingers)
        return smooth(QPointF(-pixelDelta.x(), pixelDelta.y()) * Notch / (remoteIsMac ? MacLinePx : OtherLinePx));
    if (angleDelta.x() % Notch == 0 && angleDelta.y() % Notch == 0)
        return {false, -angleDelta.x() / Notch * linesPerNotch, angleDelta.y() / Notch * linesPerNotch};
    return smooth(QPointF(-angleDelta.x(), angleDelta.y()) * linesPerNotch);
}

WheelScroll::Step WheelScroll::drag(QPointF delta, qreal pixelsPerLine)
{
    return smooth(QPointF(-delta.x(), delta.y()) * Notch / pixelsPerLine);
}

WheelScroll::Step WheelScroll::smooth(QPointF units)
{
    const QPointF total = rest_ + units;
    const Step step{true, int(total.x()), int(total.y())};
    rest_ = total - QPointF(step.x, step.y);
    return step;
}
