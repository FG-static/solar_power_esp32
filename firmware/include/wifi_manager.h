#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

/*
 * 连接校园网。
 *
 * 返回：
 * - 0：流程执行成功或当前占位实现跳过连接。
 * - 非 0：后续真实实现中表示连接失败/认证失败。
 *
 * 后续根据校园网类型实现：
 * 普通 Wi-Fi、Web Portal 登录、或 802.1X 企业认证。
 */
int wifi_manager_connect(void);

#endif
