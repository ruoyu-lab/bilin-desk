#include "user_agent.h"

#include "system_mode.h"

#include <rc/log_file.h>
#include <rc/paths.h>
#include <rc/transport.h>

#include <rcsdk/clipboard.h>
#include <rcsdk/file_transfer.h>
#include <rcsdk/rcsdk.hpp>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QMutex>

#include <windows.h>

#include <vector>

namespace user_agent {

namespace {

class SameProgramGate final : public rcsdk::AgentGate
{
public:
    SameProgramGate()
        : program_(QDir::cleanPath(QCoreApplication::applicationFilePath()))
    {
        ProcessIdToSessionId(GetCurrentProcessId(), &session_);
    }

    bool attach(const rcs_agent_info &agent) override
    {
        const QString program = QDir::cleanPath(QDir::fromNativeSeparators(QString::fromUtf8(agent.program)));
        QString problem;
        if (program.compare(program_, Qt::CaseInsensitive) != 0)
            problem = QStringLiteral("进程 %1 是 %2，不是本程序").arg(agent.process_id).arg(program);
        else if (agent.os_session != session_)
            problem = QStringLiteral("它在会话 %1 里，这里是 %2").arg(agent.os_session).arg(session_);
        // 同一个原因只记一次（它过一会儿再来）
        const QMutexLocker lock(&mutex_);
        if (!problem.isEmpty() && problem != last_)
            qWarning("不认这个用户的助手：%s", qUtf8Printable(problem));
        last_ = problem;
        return problem.isEmpty();
    }

private:
    const QString program_;
    DWORD session_ = 0;
    QMutex mutex_;
    QString last_;
};

} // namespace

std::string endpoint(const rcsdk::ConnectionKey &key, QLatin1StringView access)
{
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData("bilin user agent endpoint");
    hash.addData(QByteArrayView(reinterpret_cast<const char *>(key.data()), qsizetype(key.size())));
    return "com.bilindesk.bilin.user." + hash.result().first(16).toHex().toStdString() + "." + access.data();
}

std::unique_ptr<rcsdk::AgentGate> gate()
{
    return std::make_unique<SameProgramGate>();
}

int run()
{
    rc::openLogFile(rc::stateDirectory(), QStringLiteral("user-agent.log"));
    rcsdk::registerModule(*rcs_clipboard_module());
    rcsdk::registerModule(*rcs_file_transfer_module());
    std::vector<std::unique_ptr<rcsdk::Agent>> agents;
    try {
        const rcsdk::ConnectionKey key = rcsdk::helperKey();
        for (const QLatin1StringView access : rc::ShareAccesses) {
            rcsdk::AgentConfig config(endpoint(key, access), key);
            // 分享会话不一定都开着（比如没有信任的设备）：隔一会儿再找
            config.setReconnect(true, 2000).setModulesOnly();
            agents.push_back(std::make_unique<rcsdk::Agent>(config));
            if (agents.back()->start() != RCS_OK)
                qCritical("连不上分享会话 %s：%s", access.data(), rcsdk::lastCallError().c_str());
        }
    } catch (const rcsdk::Error &error) {
        qCritical("不是系统服务启动的：%s", error.what());
        return 1;
    }
    qInfo("用户的助手开始运行");
    system_mode::onStopRequest([] { QCoreApplication::quit(); });
    const int code = QCoreApplication::exec();
    for (const auto &agent : agents)
        agent->stop();
    return code;
}

} // namespace user_agent
