#ifndef FRAME_PARSER_H
#define FRAME_PARSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * 帧解析器配置。
 *
 * header/footer 指向帧头和帧尾字节数组；
 * header_len/footer_len 是实际匹配长度。
 * 本项目按需求只检查帧头帧尾，不做 CRC/校验和。
 */
typedef struct {
    const uint8_t *header;
    size_t header_len;
    const uint8_t *footer;
    size_t footer_len;
} frame_parser_config_t;

/*
 * 解析结果视图。
 *
 * payload 指向原始接收缓冲区中的有效数据区，不会额外复制内存；
 * 调用者必须在原始 buffer 仍然有效时使用它。
 */
typedef struct {
    const uint8_t *payload;
    size_t payload_len;
} frame_view_t;

/*
 * 从 buffer 中查找第一组完整数据帧。
 *
 * 参数：
 * - config：帧头帧尾配置。
 * - buffer/buffer_len：本次接收到的原始字节。
 * - out_frame：输出有效载荷的位置和长度。
 *
 * 返回：
 * - true：找到完整帧，out_frame 可用。
 * - false：参数无效、未配置帧头帧尾，或未找到完整帧。
 *
 * 注意：
 * 当前版本只在单个 buffer 内查找完整帧；如果后续遇到半包/粘包，
 * 需要增加环形缓冲区或流式解析状态机。
 */
bool frame_parser_extract(
    const frame_parser_config_t *config,
    const uint8_t *buffer,
    size_t buffer_len,
    frame_view_t *out_frame
);

#endif
