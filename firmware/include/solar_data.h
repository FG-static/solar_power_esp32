#ifndef SOLAR_DATA_H
#define SOLAR_DATA_H

#include <stddef.h>
#include <stdint.h>

/*
 * 上传到后端/小程序展示的数据模型。
 *
 * 当前字段先用字符串保存，方便在协议未确定时容纳 ASCII、整数、小数等格式。
 * 后续如果数据格式固定，可以改成 float/int，并在上传时统一格式化为 JSON。
 */
typedef struct {
    char device_id[32];
    char voltage[16];
    char current[16];
    char power[16];
    char energy[16];
    char temperature[16];
    char raw[128];
} solar_data_t;

/*
 * 将帧有效载荷转换为业务数据。
 *
 * 参数：
 * - payload/payload_len：frame_parser_extract 提取出的数据区。
 * - out_data：输出结构体。
 *
 * 当前实现只保存 raw 原始数据，并写入 device_id；
 * 等你提供数据区格式后，在 solar_data.c 中补充电压、电流、功率等字段解析。
 */
void solar_data_from_payload(const uint8_t *payload, size_t payload_len, solar_data_t *out_data);

#endif
