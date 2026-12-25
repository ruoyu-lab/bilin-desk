#include "remote_view/control_as_command.h"

#include <QTest>

using Key = ControlAsCommand::Key;
using Keys = QList<Key>;

namespace {

constexpr uint32_t A = 4;
constexpr uint32_t C = 6;
constexpr uint32_t Backspace = 42;
constexpr uint32_t Tab = 43;
constexpr uint32_t Space = 44;
constexpr uint32_t Left = 80;
constexpr uint32_t LeftControl = 224;
constexpr uint32_t LeftShift = 225;
constexpr uint32_t LeftAlt = 226;
constexpr uint32_t LeftGui = 227;
constexpr uint32_t RightControl = 228;
constexpr uint32_t RightGui = 231;

} // namespace

class TestControlAsCommand : public QObject
{
    Q_OBJECT

private:
    ControlAsCommand keys;
    QSet<uint32_t> held; // 对方那里按着的

    Keys send(uint32_t usage, bool down, bool repeat = false)
    {
        const Keys out = keys.key(usage, down, repeat);
        apply(out);
        return out;
    }
    void apply(const Keys &out)
    {
        for (const Key &key : out) {
            if (key.down)
                held.insert(key.usage);
            else
                held.remove(key.usage);
        }
    }

private slots:
    void init()
    {
        keys.clear();
        held.clear();
    }

    void controlIsCommand()
    {
        QCOMPARE(send(LeftControl, true), (Keys{{LeftGui, true}}));
        QCOMPARE(send(C, true), (Keys{{C, true}}));
        QCOMPARE(send(C, true, true), (Keys{{C, true, true}}));
        QCOMPARE(send(C, false), (Keys{{C, false}}));
        QCOMPARE(send(LeftControl, false), (Keys{{LeftGui, false}}));
        QCOMPARE(send(RightControl, true), (Keys{{RightGui, true}}));
        QCOMPARE(send(RightControl, false), (Keys{{RightGui, false}}));
        QVERIFY(held.isEmpty());
    }

    // 终端里中断：Win+C 是 Control+C
    void winIsControl()
    {
        send(LeftGui, true);
        send(C, true);
        QCOMPARE(held, (QSet<uint32_t>{LeftControl, C}));
        send(C, false);
        send(LeftGui, false);
        QVERIFY(held.isEmpty());
        // 按着 Win 时，Ctrl 照样是 Command，不和 Win 换成的 Control 撞上
        send(LeftGui, true);
        send(LeftControl, true);
        send(Tab, true);
        QCOMPARE(held, (QSet<uint32_t>{LeftControl, LeftGui, Tab}));
    }

    void keysThatAreNotCommandOnAMac_data()
    {
        QTest::addColumn<uint32_t>("usage");
        QTest::addColumn<uint32_t>("modifier");
        QTest::newRow("切换标签") << Tab << LeftControl;
        QTest::newRow("切换输入法") << Space << LeftControl;
        QTest::newRow("按单词移动") << Left << LeftAlt;
        QTest::newRow("按单词删") << Backspace << LeftAlt;
    }
    void keysThatAreNotCommandOnAMac()
    {
        QFETCH(uint32_t, usage);
        QFETCH(uint32_t, modifier);
        send(LeftControl, true);
        send(LeftShift, true);
        send(usage, true);
        QCOMPARE(held, (QSet<uint32_t>{modifier, LeftShift, usage}));
        // 按着 Ctrl 再按一次，中间不松开它（切换标签的列表不会关掉）
        QCOMPARE(send(usage, false), (Keys{{usage, false}}));
        QCOMPARE(send(usage, true), (Keys{{usage, true}}));
        send(usage, false);
        // 接着按别的：换回 Command
        send(A, true);
        QCOMPARE(held, (QSet<uint32_t>{LeftGui, LeftShift, A}));
        send(A, false);
        send(LeftShift, false);
        send(LeftControl, false);
        QVERIFY(held.isEmpty());
    }

    void releasedAsWhatItStandsFor()
    {
        send(LeftControl, true);
        send(Tab, true);
        send(LeftControl, false);
        send(Tab, false);
        QVERIFY(held.isEmpty());
        // 下一次又从 Command 开始
        QCOMPARE(send(LeftControl, true), (Keys{{LeftGui, true}}));
    }

    void altKeepsItsKey()
    {
        send(LeftControl, true);
        send(Left, true);
        send(Left, false);
        send(LeftAlt, true);
        send(A, true);
        QCOMPARE(held, (QSet<uint32_t>{LeftGui, LeftAlt, A}));
        send(A, false);
        send(LeftControl, false);
        send(LeftAlt, false);
        QVERIFY(held.isEmpty());
    }

    void clickingIsCommandClick()
    {
        send(LeftControl, true);
        send(Tab, true);
        send(Tab, false);
        apply(keys.pointer());
        QCOMPARE(held, (QSet<uint32_t>{LeftGui}));
        QVERIFY(keys.pointer().isEmpty());
    }

    void nothingHeldAfterClear()
    {
        send(LeftControl, true);
        send(Tab, true);
        keys.clear();
        QVERIFY(keys.pointer().isEmpty());
        QVERIFY(keys.key(LeftControl, false, false).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestControlAsCommand)
#include "tst_control_as_command.moc"
