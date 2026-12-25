#include "remote_view/wheel_scroll.h"

#include <QTest>

using Step = WheelScroll::Step;

class TestWheelScroll : public QObject
{
    Q_OBJECT

private slots:
    // 有格的滚轮：一格还是整行，和以前一样
    void notchesAreLines()
    {
        WheelScroll scroll;
        QCOMPARE(scroll.wheel({0, 120}, {}, false, 3, false), (Step{false, 0, 3}));
        QCOMPARE(scroll.wheel({0, -240}, {}, false, 3, true), (Step{false, 0, -6}));
        // Qt 的横向正值是往左
        QCOMPARE(scroll.wheel({120, 0}, {}, false, 3, false), (Step{false, -3, 0}));
        QCOMPARE(scroll.wheel({0, 120}, {}, false, 1, false), (Step{false, 0, 1}));
    }

    // Windows 的触控板、没有格的滚轮：不等攒够一行，每一小步都发
    void smallStepsAreSmooth()
    {
        WheelScroll scroll;
        QCOMPARE(scroll.wheel({0, 8}, {}, false, 3, true), (Step{true, 0, 24}));
        // 一共转了一格，和一格的行数一样多
        int total = 0;
        for (int i = 0; i < 15; ++i) {
            const Step step = scroll.wheel({0, 8}, {}, false, 3, true);
            QVERIFY(step.smooth);
            total += step.y;
        }
        QCOMPARE(total, 3 * 120);
    }

    // Mac 的触控板按像素：连 Mac 时走多远滚多远（SDK 的一行是 10 像素）
    void fingersScrollByPixels()
    {
        WheelScroll scroll;
        QCOMPARE(scroll.wheel({0, 2}, {0, 1}, true, 3, true), (Step{true, 0, 12}));
        QCOMPARE(scroll.wheel({-20, 0}, {-10, 0}, true, 3, true), (Step{true, 120, 0}));
        QCOMPARE(scroll.wheel({0, 40}, {0, 20}, true, 3, false), (Step{true, 0, 120}));
        // 开始、结束的事件没有走动
        QVERIFY(scroll.wheel({}, {}, true, 3, true).isNull());
    }

    // 用过触控板再转有格的滚轮，还是整行
    void notchesAfterFingers()
    {
        WheelScroll scroll;
        scroll.drag({0, 0.1}, 18); // 留下不够 1/120 行的
        QCOMPARE(scroll.wheel({0, 120}, {}, false, 3, true), (Step{false, 0, 3}));
    }

    // 手指在屏幕上滑：不够 1/120 行的留着，一点不丢
    void dragKeepsTheRest()
    {
        WheelScroll scroll;
        int total = 0;
        for (int i = 0; i < 180; ++i)
            total += scroll.drag({0, 0.1}, 18).y;
        QVERIFY(qAbs(total - 120) <= 1);
        // 往左滑，内容往左走，是往右滚
        QCOMPARE(WheelScroll().drag({-18, 0}, 18), (Step{true, 120, 0}));
    }
};

QTEST_APPLESS_MAIN(TestWheelScroll)
#include "tst_wheel_scroll.moc"
