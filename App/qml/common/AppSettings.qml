pragma Singleton
import QtQuick
import QtCore
import "device_quality.js" as DeviceQuality

// 本地持久化的偏好设置
Settings {
    id: root

    // 收到的文件存到哪个文件夹；空的时候是系统的"下载"
    property url downloadFolder

    // 会话窗口里上次的选择：侧边面板开着没有、剪贴板同步、远程声音
    property bool sessionPanelOpen: false
    // 设备列表右边详情拖到的宽（DevicesPage）
    property int deviceDetailWidth: 460
    property bool clipboardSync: true
    property bool remoteAudio: true

    // 会话里选的分辨率（长边的像素，0 是原始分辨率）、帧率（0 是对方显示器的刷新率）、码率（Mbit/s，0 是自动）、
    // 编码格式（0 是自动），不超过对方那一台的上限（view_quality.h）。这里是最近一次在会话里选的，第一次连的设备用它；
    // 连过的各记各的（deviceQuality）
    property int sessionResolution: 1920
    property int sessionFrameRate: 60
    property int sessionBitrate: 0
    property int sessionCodec: 0
    // 文字更清楚（4:4:4，两边都做得了才用）、低延迟模式
    property bool sessionClearText: false
    property bool sessionLowLatency: false
    // 每台设备（设备列表里的 key）的画质，device_quality.js 的 JSON
    property string deviceQuality: "{}"
    // 会话里显示不显示对方的指针
    property bool remoteCursor: true
    // Windows 上控制 Mac 时 Ctrl 当 Command 用、Win 键当 Control（RemoteView.controlAsCommand）
    property bool controlAsCommand: true

    // macOS 第一次打开时的授权引导走完了（完成、以后再说），之后不再出现
    property bool permissionGuideDone: false

    // 手机：第一次打开时选了"以后再说"，不再先进登录页
    property bool mobileLoginSkipped: false
    // 手机：手指怎么操作电脑。touchpad（手指移光标，点一下是点击）| direct（点哪就是哪）；空的时候手机触摸板、平板直接点
    property string fingerMode
    // 手机：连着电脑时屏幕不自己熄灭
    property bool keepScreenOn: true

    // 被控时连接请求卡片上次拖到的位置（窗口左上角，逻辑像素）；-1 表示还没拖过
    property int requestX: -1
    property int requestY: -1

    function lastQuality() {
        return { resolution: sessionResolution, frameRate: sessionFrameRate, bitrate: sessionBitrate, codec: sessionCodec,
                 clearText: sessionClearText, lowLatency: sessionLowLatency }
    }

    // 刚打开的会话用设备 key 上次的画质；第一次连的从此也记着，别的设备上改了不影响它
    function useQuality(session, key) {
        const quality = DeviceQuality.of(deviceQuality, key, lastQuality())
        deviceQuality = DeviceQuality.put(deviceQuality, key, quality)
        session.resolutionChoice = quality.resolution
        session.frameRateChoice = quality.frameRate
        session.bitrateChoice = quality.bitrate
        session.codecChoice = quality.codec
        session.clearText = quality.clearText
        session.lowLatency = quality.lowLatency
    }

    // 会话里给设备 key 选了别的：记下，之后第一次连的设备也用它
    function chooseQuality(key, name, value) {
        const quality = DeviceQuality.of(deviceQuality, key, lastQuality())
        quality[name] = value
        deviceQuality = DeviceQuality.put(deviceQuality, key, quality)
        root["session" + name[0].toUpperCase() + name.slice(1)] = value
    }
}
