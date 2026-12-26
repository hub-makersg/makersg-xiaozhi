#pragma once

#include <cstdint>

#include "makersg_ui_config.h"
#include "sprites_index.h"

namespace makersg_ui {

// Một lớp hình: mặt nạ 16 mức, nén theo loạt (4 bit mức, 4 bit độ dài - 1). x, y tính từ góc trên
// trái của khung nhân vật, có thể âm.
struct Sprite {
    uint16_t w, h;
    int16_t x, y;
    uint32_t offset;
};

struct ActorSet {
    uint16_t w, h;
    const uint8_t* data;
    const Sprite* parts;
    const Sprite (*faces)[kFaceLayerCount];
};

#if MAKERSG_UI_LAND
namespace land {
extern const ActorSet kHexBig, kHexMid, kHexSmall, kEyesBig, kEyesMid, kEyesSmall;
}
#endif
#if MAKERSG_UI_PORT
namespace port {
extern const ActorSet kHexBig, kHexMid, kEyesBig, kEyesMid;
}
#endif

extern const uint8_t* const kIconData;
extern const Sprite kIcons20[];
extern const Sprite kIcons24[];
extern const Sprite kPreviews44[];  // MakerSG, Đôi mắt
extern const Sprite kPreviews68[];
extern const Sprite kLogo;

}  // namespace makersg_ui
