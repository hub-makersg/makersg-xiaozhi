// Sinh bằng scripts/makersg_ui/build_assets.py. Đừng sửa tay.
#pragma once

namespace makersg_ui {

enum PartHex {
    kHexFill,
    kHexRing,
    kHexOpen,
    kHexEcho,
    kHexSpin0,
    kHexSpin1,
    kHexSpin2,
    kHexSpin3,
    kHexSpin4,
    kHexSpin5,
    kHexSpin6,
    kHexSpin7,
    kHexSpin8,
    kHexSpin9,
    kHexSpin10,
    kHexSpin11,
};
enum PartEyes {
    kEyesListen,
    kEyesListenBlink,
};
enum FaceLayer {
    kFaceEyes,
    kFaceBlink,
    kFaceMouth,
    kFaceTalk,
    kFaceRed,
    kFaceBlue,
    kFaceLayerCount,
};
enum Icon {
    kIconWifi,
    kIconNowifi,
    kIconMic,
    kIconTalk,
    kIconDots,
    kIconVolume,
    kIconMute,
    kIconSun,
    kIconSliders,
    kIconMoon,
    kIconRotate,
    kIconBack,
    kIconBolt,
};

constexpr int kSpinFrames = 12;
constexpr int kEmotionCount = 21;
constexpr const char* kEmotions[kEmotionCount] = {
    "neutral",
    "happy",
    "laughing",
    "funny",
    "sad",
    "angry",
    "crying",
    "loving",
    "embarrassed",
    "surprised",
    "shocked",
    "thinking",
    "winking",
    "cool",
    "relaxed",
    "delicious",
    "kissy",
    "confident",
    "sleepy",
    "silly",
    "confused",
};

}  // namespace makersg_ui
