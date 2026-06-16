const api = require("../../utils/api");

Page({
  data: {
    deviceId: "",
    records: []
  },

  /**
   * 页面加载入口。
   *
   * 从 app.js 读取默认设备 ID，并拉取最近 30 条历史记录。
   */
  onLoad() {
    const app = getApp();
    this.setData({ deviceId: app.globalData.deviceId || "" });
    this.refresh();
  },

  /**
   * 下拉刷新历史记录。
   */
  onPullDownRefresh() {
    this.refresh().finally(() => wx.stopPullDownRefresh());
  },

  /**
   * 从云数据库读取历史数据。
   *
   * 当前固定读取 30 条；后续可以改成分页或按日期筛选。
   *
   * @returns {Promise<void>} 刷新完成的 Promise。
   */
  refresh() {
    return api.getHistory(this.data.deviceId, 30).then((records) => {
      this.setData({ records });
    });
  }
});

