#pragma once
#include <stdint.h>
// Matches GakuLTM SrmAssetApiV1. Only call on the Unity thread.
#define GAKU_SRM_ASSET_API_VERSION 1u
#define GAKU_SRM_ASSET_SERVICE "gakusrm.assets/v1"
struct GakuSrmAssetApiV1 {
    uint32_t version, size;
    void* (*loadShader)(const char*,const char*);
    void (*releaseBundle)(const char*);
};
