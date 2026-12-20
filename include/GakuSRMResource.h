#pragma once
#include "GakuPlugin.h"
// Reconstructed from ResourceGetRootDir / ResourceReadFile in this project.
#define GAKU_SRM_RESOURCE_ABI_VERSION 1u
#define GAKU_SRM_RESOURCE_SERVICE "gakusrm.resource/v1"
struct GakuSrmResourceServiceV1 {
    uint32_t version, size;
    void* context;
    GakuStatus (*getRootDir)(void*,uint32_t,wchar_t*,uint32_t*);
    GakuStatus (*readFile)(void*,const char*,uint32_t,uint8_t*,uint32_t*);
};
