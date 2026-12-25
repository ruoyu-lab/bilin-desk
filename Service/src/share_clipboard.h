#pragma once

#include <rcsdk/clipboard.h>

#include <QMutex>
#include <QSet>

namespace rcsdk {
class Session;
class SessionConfig;
}

// 被控这一面的剪贴板同步：分享会话里的剪贴板模块读写本机的系统剪贴板，文字、HTML、RTF、图片两个方向都传，
// 连着的人共用。本机的人可以关掉（所有人一起）：本机复制的不发出去，对方复制的也不放到本机；
// 对方那一面看得出这边不收了（SDK 告诉它），说"对方关了剪贴板同步"。
// - 文件也传：复制时只告诉对方有哪些文件，在另一台上粘贴时才传内容（经文件传输模块，rc::FileTransfers）。
//   本机复制的文件只给控制着本机的人（setControllers）：只让看的拿不到文件
// - 复制它的程序标了不要分享的（密码管理器）留在本机（SDK 默认）
// - 连上时本机已经复制着的不传：连上不改对方的剪贴板，之后复制的才传
// - 对方那一面也开着才同步
class ShareClipboard
{
public:
    bool enabled() const { return enabled_; }

    // 分享会话用剪贴板模块，按现在开没开
    void configure(rcsdk::SessionConfig &config) const;
    // 开关变了时返回 true。session：正在运行的分享会话，马上生效；没有时下一次开分享会话时用
    bool setEnabled(bool enabled, rcsdk::Session *session);

    // 连着的人里能控制本机的（分享会话给的编号），变了就说
    void setControllers(const QSet<int> &viewers);

private:
    rcs_clipboard_settings settings() const;
    // 本机复制的要发给 viewer、对方复制的要放到本机：行不行（SDK 的线程上）
    bool allows(const rcs_clipboard_content &content) const;

    bool enabled_ = true;
    mutable QMutex mutex_;
    QSet<int> controllers_; // mutex_ 保护
};
