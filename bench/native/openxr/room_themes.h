#pragma once

// Adapters that let one scalar material program (room_future.h) serve as both the CPU reference
// and HLSL. Fine detail uses the analytic pixel-footprint filters, including at grazing angles.
inline float ThemeMin(float a,float b) { return std::fmin(a,b); }
inline float ThemeMax(float a,float b) { return std::fmax(a,b); }
inline float ThemeSat(float a) { return ThemeMin(ThemeMax(a,0.0f),1.0f); }
inline float ThemeAbs(float a) { return std::fabs(a); }
inline float ThemeSqrt(float a) { return std::sqrt(a); }
inline float ThemeFloor(float a) { return std::floor(a); }
inline float ThemeSin(float a) { return std::sin(a); }
inline float ThemeExp(float a) { return std::exp(a); }
inline float ThemeAtan2(float a,float b) { return std::atan2(a,b); }
inline float ThemePulse(float a,float b,float c,float d) { return RoomPulse(a,b,c,d); }
inline float ThemeBar(float a,float b,float c,float d) { return RoomBar(a,b,c,d); }
inline float ThemeFolds(float a,float b,float c) { return RoomFolds(a,b,c); }
inline float ThemeHash(int a,int b) { return float(RoomHash(a,b))/65535.0f; }

inline std::string RoomThemeHlsl()
{
    return std::string(
        "#define ThemeSat saturate\n#define ThemeMin min\n#define ThemeMax max\n#define ThemeAbs abs\n#define ThemeSqrt sqrt\n"
        "#define ThemeFloor floor\n#define ThemeSin sin\n#define ThemeExp exp\n#define ThemeAtan2 atan2\n"
        "#define ThemePulse PulseH\n#define ThemeBar BarH\n#define ThemeFolds FoldsH\n#define ThemeRef(name) inout float name\n"
        "float ThemeHash(int a,int b) { return (float)HashH(a,b)/65535.0; }\n");
}
