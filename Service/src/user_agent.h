#pragma once

#include <rcsdk/agent.hpp>

#include <QLatin1StringView>

#include <memory>
#include <string>

// Windows 装好时，剪贴板和读写文件在用户自己的助手里做（SDK 的 module link）：后台服务以 SYSTEM 运行，好跟着登录界面、
// UAC 录屏；可用户的剪贴板里的文件只有以他自己的身份才能放、能取，收发的文件也该用他自己的权限读写。
// 系统服务的第二个看护者在控制台会话里以登录的用户启动本程序（rc/programs.h 的 UserAgentArgument），它连到每个
// 分享会话的链接上，只跑这两个模块。没人登录时没有它：能看能控制，剪贴板不同步、文件传不了。
// 链接的密钥系统服务每次运行现生成，经继承的管道交给这两个程序（rcsdk::helperKey），不落盘
namespace user_agent {

// 分享会话 access（rc/transport.h）的链接：命名管道的名字从密钥算，别的程序猜不到、占不了
std::string endpoint(const rcsdk::ConnectionKey &key, QLatin1StringView access);
// 认哪个助手：就是本程序，在同一个会话里。在 SDK 的线程上，要很快返回
std::unique_ptr<rcsdk::AgentGate> gate();
// 用户的助手（本程序带着 UserAgentArgument 启动时）：到看护者要它结束为止
int run();

} // namespace user_agent
