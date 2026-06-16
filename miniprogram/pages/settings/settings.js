Page({
  data: {
    appid: "",
    cloudEnv: "",
    deviceId: "",
    uploadUrl: "",
    apiBaseUrl: ""
  },

  onLoad() {
    const app = getApp();
    const apiBaseUrl = app.globalData.apiBaseUrl || "";

    this.setData({
      cloudEnv: app.globalData.cloudEnv || "", // 云环境 ID
      deviceId: app.globalData.deviceId || "", // 设备 ID
      uploadUrl: apiBaseUrl ? `${apiBaseUrl}/uploadSolarData` : "", // 上传接口
      apiBaseUrl // API 基地址
    });
  }
});

