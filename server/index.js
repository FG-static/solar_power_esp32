const http = require("http");
const fs = require("fs");
const path = require("path");
const { URL } = require("url");

const PORT = 3000;
const HOST = "0.0.0.0";
const DATA_FILE = path.join(__dirname, "data", "records.json");

// 确保本地数据文件存在，当前后端先用 JSON 文件代替数据库。
function ensureDataFile() {
  if (!fs.existsSync(path.dirname(DATA_FILE))) {
    fs.mkdirSync(path.dirname(DATA_FILE), { recursive: true });
  }

  if (!fs.existsSync(DATA_FILE)) {
    fs.writeFileSync(DATA_FILE, "[]", "utf8");
  }
}

// 读取全部历史记录，文件损坏时返回空数组，避免服务直接崩溃。
function readRecords() {
  ensureDataFile();

  try {
    return JSON.parse(fs.readFileSync(DATA_FILE, "utf8"));
  } catch (error) {
    return [];
  }
}

// 将最新记录写回本地 JSON 文件。
function writeRecords(records) {
  fs.writeFileSync(DATA_FILE, JSON.stringify(records, null, 2), "utf8");
}

// 统一返回 JSON，并放开本地联调所需的跨域头。
function sendJson(res, statusCode, payload) {
  res.writeHead(statusCode, {
    "Content-Type": "application/json; charset=utf-8",
    "Access-Control-Allow-Origin": "*",
    "Access-Control-Allow-Methods": "GET,POST,OPTIONS",
    "Access-Control-Allow-Headers": "Content-Type"
  });
  res.end(JSON.stringify(payload));
}

// 收集 HTTP 请求体，POST 上传数据时使用。
function collectBody(req) {
  return new Promise((resolve, reject) => {
    let data = "";

    req.on("data", (chunk) => {
      data += chunk;
    });
    req.on("end", () => resolve(data));
    req.on("error", reject);
  });
}

// 兼容两种请求格式：
// 1. { deviceId, voltage, ... }
// 2. { deviceId, secret, data: { voltage, ... } }
function normalizeRecord(body) {
  const payload = body && typeof body === "object" ? body : {};
  const data = payload.data && typeof payload.data === "object" ? payload.data : payload;
  const timestamp = payload.timestamp || data.timestamp || new Date().toISOString().replace("T", " ").slice(0, 19);

  return {
    id: String(Date.now()),
    deviceId: payload.deviceId || data.deviceId || "solar_esp32_001",
    secret: payload.secret || "",
    voltage: data.voltage || "",
    current: data.current || "",
    power: data.power || "",
    energy: data.energy || "",
    temperature: data.temperature || "",
    raw: data.raw || "",
    timestamp,
    source: payload.source || "http_api"
  };
}

// 将不同来源的时间字段统一转成毫秒数，便于 latest/history 正确排序。
function getRecordTime(record) {
  if (!record) {
    return 0;
  }

  const idTime = Number(record.id);
  if (!Number.isNaN(idTime)) {
    return idTime;
  }

  const timestamp = record.timestamp;
  if (typeof timestamp === "number") {
    return timestamp;
  }

  if (typeof timestamp === "string" && timestamp.trim()) {
    const numeric = Number(timestamp);
    if (!Number.isNaN(numeric)) {
      return numeric;
    }

    const parsed = Date.parse(timestamp.replace(" ", "T"));
    if (!Number.isNaN(parsed)) {
      return parsed;
    }
  }

  return 0;
}

// 处理 ESP32 或调试工具发来的上传请求。
async function handleUpload(req, res) {
  let body = {};

  try {
    const bodyText = await collectBody(req);
    body = bodyText ? JSON.parse(bodyText) : {};
  } catch (error) {
    sendJson(res, 400, { ok: false, message: "Invalid JSON body" });
    return;
  }

  const record = normalizeRecord(body);
  const records = readRecords();
  records.push(record);
  writeRecords(records);

  sendJson(res, 200, {
    ok: true,
    message: "Record saved",
    record
  });
}

// 返回指定设备的最新一条数据，小程序首页面板会调用这个接口。
function handleLatest(url, res) {
  const deviceId = url.searchParams.get("deviceId") || "";
  const records = readRecords();
  const filtered = deviceId ? records.filter((item) => item.deviceId === deviceId) : records;
  const latest = filtered.sort((a, b) => getRecordTime(b) - getRecordTime(a))[0] || null;
  sendJson(res, 200, { ok: true, data: latest });
}

// 返回指定设备的历史数据列表，小程序历史页会调用这个接口。
function handleHistory(url, res) {
  const deviceId = url.searchParams.get("deviceId") || "";
  const limit = Number.parseInt(url.searchParams.get("limit") || "20", 10);
  const records = readRecords();
  const filtered = deviceId ? records.filter((item) => item.deviceId === deviceId) : records;
  const data = filtered
    .sort((a, b) => getRecordTime(b) - getRecordTime(a))
    .slice(0, Number.isNaN(limit) ? 20 : limit);

  sendJson(res, 200, { ok: true, data });
}

// 最小路由分发：
// /health 健康检查
// /uploadSolarData 上传
// /latestSolarData 最新记录
// /historySolarData 历史记录
const server = http.createServer((req, res) => {
  const url = new URL(req.url, `http://${req.headers.host}`);

  if (req.method === "OPTIONS") {
    sendJson(res, 200, { ok: true });
    return;
  }

  if (req.method === "GET" && url.pathname === "/health") {
    sendJson(res, 200, { ok: true, message: "Server running" });
    return;
  }

  if (req.method === "POST" && url.pathname === "/uploadSolarData") {
    handleUpload(req, res);
    return;
  }

  if (req.method === "GET" && url.pathname === "/latestSolarData") {
    handleLatest(url, res);
    return;
  }

  if (req.method === "GET" && url.pathname === "/historySolarData") {
    handleHistory(url, res);
    return;
  }

  sendJson(res, 404, { ok: false, message: "Not Found" });
});

// 监听 0.0.0.0，确保热点/校园网内的 ESP32 能访问这台电脑。
server.listen(PORT, HOST, () => {
  console.log(`HTTP server listening on http://172.20.10.2:${PORT}`);
});
