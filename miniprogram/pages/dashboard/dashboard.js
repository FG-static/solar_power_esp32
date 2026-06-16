const api = require("../../utils/api");

Page({
  data: {
    // 页面状态：loading 控制刷新态，latest 保存数据库最新一条记录。
    loading: false,
    deviceId: "",
    latest: null,
    fields: []
  },

  /**
   * 页面加载入口。
   *
   * 从 app.js 读取默认设备 ID，并立即刷新实时面板数据。
   */
  onLoad() {
    const app = getApp();
    this.setData({ deviceId: app.globalData.deviceId || "" });
    this.refresh();
  },

  /**
   * 下拉刷新入口。
   *
   * 用户下拉页面时重新读取云数据库最新数据。
   */
  onPullDownRefresh() {
    this.refresh().finally(() => wx.stopPullDownRefresh());
  },

  /**
   * 刷新实时面板。
   *
   * 调用 utils/api.js 的 getLatestData 接口；
   * 读取完成后，把数据库字段转换成页面卡片 fields。
   *
   * @returns {Promise<void>} 刷新完成的 Promise。
   */
  refresh() {
    this.setData({ loading: true });
    return api.getLatestData(this.data.deviceId)
      .then((latest) => {
        this.setData({
          latest,
          fields: buildFields(latest)
        });
      })
      .finally(() => {
        this.setData({ loading: false });
      });
  }
});

/**
 * 将数据库记录转换成面板卡片数组。
 *
 * @param {Object|null} latest 云数据库中的最新数据记录。
 * @returns {Array} 可直接用于 WXML 渲染的指标数组。
 */
function buildFields(latest) {
  const data = latest || {};
  return [
    { label: "电压", value: data.voltage || "--", unit: "V" },
    { label: "电流", value: data.current || "--", unit: "A" },
    { label: "功率", value: data.power || "--", unit: "W" },
    { label: "电量", value: data.energy || "--", unit: "Wh" },
    { label: "温度", value: data.temperature || "--", unit: "℃" }
  ];
}

