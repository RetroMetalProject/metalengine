// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// Stand-in for ESP-IDF's esp_log.h: the machines' log lines go to stdout (the UART)
#ifndef RM_COMPAT_ESP_LOG_H
#define RM_COMPAT_ESP_LOG_H
#include <stdio.h>
#define ESP_LOGE(tag, fmt, ...) printf ("E %s: " fmt "\n", tag, ##__VA_ARGS__)
#define ESP_LOGW(tag, fmt, ...) printf ("W %s: " fmt "\n", tag, ##__VA_ARGS__)
#define ESP_LOGI(tag, fmt, ...) printf ("I %s: " fmt "\n", tag, ##__VA_ARGS__)
#define ESP_LOGD(tag, fmt, ...) do {} while (0)
#endif
