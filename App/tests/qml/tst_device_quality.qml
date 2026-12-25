import QtQuick
import QtTest
import "../../qml/common/device_quality.js" as Quality

TestCase {
    name: "DeviceQuality"

    readonly property var defaults: ({ resolution: 1920, frameRate: 60, bitrate: 0, codec: 0, clearText: false,
                                       lowLatency: false })

    function changed(fields) {
        return Object.assign({}, defaults, fields)
    }

    function test_newDeviceTakesTheDefaults() {
        compare(Quality.of("{}", "a", defaults), defaults)
    }

    function test_eachDeviceKeepsItsOwn() {
        let json = Quality.put("{}", "a", changed({ resolution: 3840, clearText: true }))
        json = Quality.put(json, "b", changed({ resolution: 1280 }))
        compare(Quality.of(json, "a", defaults).resolution, 3840)
        compare(Quality.of(json, "a", defaults).clearText, true)
        compare(Quality.of(json, "b", defaults).resolution, 1280)
        // 别的设备上改了，默认的跟着变，记着的不变
        compare(Quality.of(json, "b", changed({ resolution: 3840 })).resolution, 1280)
    }

    function test_missingFieldsTakeTheDefaults() {
        const json = Quality.put("{}", "a", { resolution: 0 })
        compare(Quality.of(json, "a", defaults), changed({ resolution: 0 }))
    }
}
