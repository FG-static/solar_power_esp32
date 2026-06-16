function request(options) {
  return new Promise((resolve, reject) => {
    wx.request({
      ...options,
      success: (res) => resolve(res.data),
      fail: reject
    });
  });
}

// 从全局配置里读取后端基地址，便于统一切换局域网 IP。
function getApiBaseUrl() {
  const app = getApp();
  return (app && app.globalData && app.globalData.apiBaseUrl) || "";
}

// 读取指定 deviceId 的最新一条数据，用于首页面板展示。
function getLatestData(deviceId) {
  const baseUrl = getApiBaseUrl();
  if (!baseUrl) {
    return Promise.resolve(null);
  }

  const url = deviceId
    ? `${baseUrl}/latestSolarData?deviceId=${encodeURIComponent(deviceId)}`
    : `${baseUrl}/latestSolarData`;

  return request({ url }).then((res) => res.data || null);
}

// 读取历史记录，用于历史页面展示。
function getHistory(deviceId, limit = 20) {
  const baseUrl = getApiBaseUrl();
  if (!baseUrl) {
    return Promise.resolve([]);
  }

  let url = `${baseUrl}/historySolarData?limit=${encodeURIComponent(String(limit))}`;
  if (deviceId) {
    url += `&deviceId=${encodeURIComponent(deviceId)}`;
  }

  return request({ url }).then((res) => res.data || []);
}

module.exports = {
  getLatestData,
  getHistory
};
