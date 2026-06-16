#ifndef UPLOADER_H
#define UPLOADER_H

#include "solar_data.h"

/*
 * 上传一条太阳能监测数据。
 *
 * 参数：
 * - data：已解析好的业务数据。
 *
 * 返回：
 * - 0：上传成功或当前占位实现执行完成。
 * - 非 0：参数错误、网络错误、HTTP 状态异常等。
 *
 * 真实实现建议使用 esp_http_client，POST JSON 到 APP_UPLOAD_URL。
 */
int uploader_send(const solar_data_t *data);

#endif
