// Shared settings for both ESP32 boards. Secrets come from secrets.h (see secrets.example.h).
#pragma once

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

#define SENTINEL_LINK_BAUD 115200

// mDNS names: open http://sentinel.local (hub) and http://sentinel-cam.local (camera)
#define SENTINEL_HUB_HOSTNAME "sentinel"
#define SENTINEL_CAM_HOSTNAME "sentinel-cam"
