.pragma library

// 每台设备上次选的画质（AppSettings.deviceQuality 里的 JSON）：{ 设备 key: { resolution, frameRate, bitrate, codec,
// clearText, lowLatency } }。没连过的用 defaults（最近一次在哪台上选的）。
// 不改传进来的，返回新的 JSON

function read(json) {
    try {
        return JSON.parse(json)
    } catch (e) {
        return {}
    }
}

// key 的画质；记着的里面缺的（以后加的项）用 defaults 的
function of(json, key, defaults) {
    return Object.assign({}, defaults, read(json)[key])
}

function put(json, key, quality) {
    const all = read(json)
    all[key] = quality
    return JSON.stringify(all)
}
