App({
  globalData: {
    cloudEnv: "",
    deviceId: "solar_esp32_001",
    // 当前默认指向电脑本机在热点/局域网中的 HTTP 服务地址。
    apiBaseUrl: "http://172.20.10.2:3000"
  },

  onLaunch() {
    // 目前主链路走 HTTP 接口；云开发仅保留为可选入口。
    if (wx.cloud && this.globalData.cloudEnv) {
      wx.cloud.init({
        env: this.globalData.cloudEnv,
        traceUser: true
      });
    }
  }
});
