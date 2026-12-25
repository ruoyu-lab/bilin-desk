#include "share_clipboard.h"

#include <rcsdk/rcsdk.hpp>

#include <QtGlobal>

void ShareClipboard::configure(rcsdk::SessionConfig &config) const
{
    config.useModule(RCS_CLIPBOARD_MODULE, settings());
}

bool ShareClipboard::setEnabled(bool enabled, rcsdk::Session *session)
{
    if (enabled == enabled_)
        return false;
    enabled_ = enabled;
    if (session) {
        rcsdk::SessionConfig change(RCS_ROLE_SHARE);
        change.useModule(RCS_CLIPBOARD_MODULE, settings());
        if (session->update(change) != RCS_OK) {
            qWarning("剪贴板同步改不了：%s", rcsdk::lastCallError().c_str());
            enabled_ = !enabled;
            return false;
        }
    }
    return true;
}

void ShareClipboard::setControllers(const QSet<int> &viewers)
{
    const QMutexLocker lock(&mutex_);
    controllers_ = viewers;
}

bool ShareClipboard::allows(const rcs_clipboard_content &content) const
{
    if (content.flow != RCS_CLIPBOARD_SEND || !content.files)
        return true;
    const QMutexLocker lock(&mutex_);
    return controllers_.contains(int(content.viewer_id));
}

// 关着时什么都不传
rcs_clipboard_settings ShareClipboard::settings() const
{
    rcs_clipboard_settings settings = rcs_clipboard_settings_init();
    settings.flow = enabled_ ? RCS_CLIPBOARD_SEND | RCS_CLIPBOARD_RECEIVE : 0u;
    settings.formats = RCS_CLIPBOARD_ALL_FORMATS | (1u << RCS_CLIPBOARD_FILES);
    settings.on_clipboard = [](const rcs_clipboard_content *content, void *self) -> int32_t {
        return static_cast<const ShareClipboard *>(self)->allows(*content) ? 1 : 0;
    };
    settings.user_data = const_cast<ShareClipboard *>(this);
    return settings;
}
