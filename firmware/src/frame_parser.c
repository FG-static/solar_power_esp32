#include "frame_parser.h"

#include <string.h>

/*
 * 在一段字节流中查找指定字节序列。
 *
 * 返回：
 * - 找到：返回 needle 在 buffer 中第一次出现的位置。
 * - 未找到：返回 NULL。
 */
static const uint8_t *find_bytes(
    const uint8_t *buffer, 
    size_t buffer_len, 
    const uint8_t *needle, 
    size_t needle_len
) {

    if (buffer == NULL || needle == NULL || needle_len == 0 || buffer_len < needle_len)
        return NULL;

    for (size_t i = 0; i <= buffer_len - needle_len; ++ i) {

        if (memcmp(buffer + i, needle, needle_len) == 0)
            return buffer + i;
    }

    return NULL;
}

bool frame_parser_extract(
    const frame_parser_config_t *config,
    const uint8_t *buffer,
    size_t buffer_len,
    frame_view_t *out_frame
) {
    
    /* 基本参数保护，避免空指针和未配置协议导致异常。 */
    if (config == NULL || buffer == NULL || out_frame == NULL)
        return false;

    if (config->header_len == 0 || config->footer_len == 0)
        return false;

    /* 先找帧头，再从帧头后面继续找帧尾。 */
    const uint8_t *header = find_bytes(buffer, buffer_len, config->header, config->header_len);
    if (header == NULL) return false;

    const uint8_t *payload_start = header + config->header_len;
    size_t remaining_len = buffer_len - (size_t)(payload_start - buffer);
    const uint8_t *footer = find_bytes(payload_start, remaining_len, config->footer, config->footer_len);
    if (footer == NULL) return false;

    /* payload 不包含帧头和帧尾，只指向中间的数据区。 */
    out_frame->payload = payload_start;
    out_frame->payload_len = (size_t)(footer - payload_start);
    return true;
}
