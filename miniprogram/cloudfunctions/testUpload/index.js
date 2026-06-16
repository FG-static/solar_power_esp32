const cloud = require("wx-server-sdk"); // 加载SDK

cloud.init({ // 初始化SDK，DYNAMIC_CURRENT_ENV表示自动使用当前环境
  env: cloud.DYNAMIC_CURRENT_ENV 
});

const db = cloud.database();

exports.main = async (event) => { // async是异步关键字
  const now = new Date();
  const timestamp = now.toISOString().replace("T", " ").slice(0, 19);

  const record = {
    deviceId: event.deviceId || "solar_esp32_001", // 默认 solar_esp32_001
    voltage: event.voltage || "12.3",
    current: event.current || "0.45",
    power: event.power || "5.53",
    energy: event.energy || "100.0",
    temperature: event.temperature || "32.5",
    raw: event.raw || "12.3,0.45,5.53,100.0,32.5",
    timestamp,
    source: event.source || "cloud_function_test",
    createdAt: db.serverDate()
  };

  const res = await db.collection("solar_data").add({ // await表示等待异步完成，否则变为未完成Promise对象，后续调用出错
    data: record
  });

  return {
    ok: true,
    id: res._id,
    record
  };
};

