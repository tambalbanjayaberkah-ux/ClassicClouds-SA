#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cctype>
#include <algorithm>
#include <vector>

#pragma comment(lib, "user32.lib")

// ============================================================================
// ClassicClouds.asi - GTA San Andreas 1.0 US
// ============================================================================

// Memory and numeric helpers
template <typename T>
static inline T ReadMem(uintptr_t addr) {
    return *reinterpret_cast<const T*>(addr);
}
template <typename T>
static inline void WriteMem(uintptr_t addr, T val) {
    *reinterpret_cast<T*>(addr) = val;
}
static inline DWORD FloatBits(float v) {
    DWORD bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return bits;
}
static inline int RoundClampInt(float v, int lo, int hi) {
    int r = static_cast<int>(std::round(v));
    return (r < lo) ? lo : ((r > hi) ? hi : r);
}
static inline uint8_t RoundClampByte(float v) {
    return static_cast<uint8_t>(RoundClampInt(v, 0, 255));
}

// GTA San Andreas 1.0 US Engine Addresses
static constexpr uintptr_t ADDR_RENDER_SCENE_START       = 0x53DF40; // RenderScene() start
static constexpr uintptr_t ADDR_RENDER_SCENE_END         = 0x53E220; // RenderScene() end
static constexpr uintptr_t ADDR_CLOUDS_RENDER_FN         = 0x713950; // CClouds::Render (sky pass)
static constexpr uintptr_t ADDR_RENDER_ROADS_FN          = 0x553A10; // CRenderer::RenderRoads (first 3D world pass)

// Vanilla patch and callsite hook addresses (SA 1.0 US)
static constexpr uintptr_t ADDR_VANILLA_STARS_JUMP       = 0x713D2A; // CClouds::Render star branch (moon-visible and moon-hidden paths)
static constexpr uintptr_t ADDR_VANILLA_STARS_END        = 0x71401E; // Post-star target in CClouds::Render
static constexpr uintptr_t ADDR_LOW_CLOUDS_LOOP_START    = 0x714145; // Inside CClouds::Render: low-cloud sheet loop
static constexpr uintptr_t ADDR_LOW_CLOUDS_LOOP_END      = 0x71422A; // Jump target after low-cloud sheet loop
static constexpr uintptr_t ADDR_HORIZON_BOTTOM_CALL      = 0x53E121; // CClouds::RenderBottomFromHeight callsite (0x7154B0)
static constexpr uintptr_t ADDR_VOLUMETRIC_CLOUDS_CALL   = 0x53E1B4; // CClouds::VolumetricCloudsRender callsite (0x716380)
static constexpr uintptr_t ADDR_PLANE_TRAILS_CALL_REFL   = 0x53DC9D; // CPlaneTrails::Render callsite, reflection pass (0x7178F0)
static constexpr uintptr_t ADDR_PLANE_TRAILS_CALL_MAIN   = 0x53DF9B; // CPlaneTrails::Render callsite, RenderScene (0x7178F0)
static constexpr uintptr_t ADDR_PLANE_TRAILS_RENDER_FN   = 0x7178F0; // CPlaneTrails::Render thunk -> 0x7173A0
static constexpr uintptr_t ADDR_PLANE_TRAILS_UPDATE_CALL = 0x7185B0; // CPlaneTrails::Update callsite (0x7174F0)
static constexpr uintptr_t ADDR_PLANE_TRAILS_UPDATE_FN   = 0x7174F0; // CPlaneTrails::Update

static constexpr uintptr_t ADDR_RW_D3D9_DEVICE           = 0xC97C28; // _RwD3DDevice (IDirect3DDevice9*)
static constexpr uintptr_t ADDR_SPRITE_CALC_COORS        = 0x70CE30; // CSprite::CalcScreenCoors (read-only projection)
static constexpr uintptr_t ADDR_CAN_SEE_OUTSIDE          = 0x53C4A0; // CGame::CanSeeOutSideFromCurrArea
static constexpr uintptr_t ADDR_SET_HELP_MSG_FN          = 0x588BE0; // CHud::SetHelpMessage

static constexpr uintptr_t ADDR_RS_GLOBAL_WIDTH          = 0xC17044; // RsGlobal.maximumWidth
static constexpr uintptr_t ADDR_RS_GLOBAL_HEIGHT         = 0xC17048; // RsGlobal.maximumHeight
static constexpr uintptr_t ADDR_CAM_MATRIX_POS           = 0xB6F9CC; // TheCamera.m_mCameraMatrix.pos
static constexpr uintptr_t ADDR_CLOCK_DAY                = 0xB7014E; // CClock::CurrentDay (1..7, uint8)
static constexpr uintptr_t ADDR_CLOCK_SECONDS            = 0xB70150; // CClock::ms_nGameClockSeconds (uint16)
static constexpr uintptr_t ADDR_CLOCK_MINUTES            = 0xB70152; // CClock::ms_nGameClockMinutes (uint8)
static constexpr uintptr_t ADDR_CLOCK_HOURS              = 0xB70153; // CClock::ms_nGameClockHours (uint8)
static constexpr uintptr_t ADDR_CLOCK_DAYS               = 0xB70154; // CClock::ms_nGameClockDays (1..31, uint8)
static constexpr uintptr_t ADDR_CODE_PAUSE               = 0xB7CB48; // CTimer::m_CodePause
static constexpr uintptr_t ADDR_USER_PAUSE               = 0xB7CB49; // CTimer::m_UserPause
static constexpr uintptr_t ADDR_TIME_SCALE               = 0xB7CB64; // CTimer::ms_fTimeScale (float)
static constexpr uintptr_t ADDR_MENU_ACTIVE              = 0xBA67A4; // FrontEndMenuManager.m_bMenuActive

static constexpr uintptr_t ADDR_WEATHER_LIGHTNING_FLASH  = 0xC812CC; // CWeather::LightningFlash (uint8/bool)
static constexpr uintptr_t ADDR_WEATHER_WIND             = 0xC812F0; // CWeather::Wind (float)
static constexpr uintptr_t ADDR_WEATHER_FOGGYNESS        = 0xC81300; // CWeather::Foggyness (float)
static constexpr uintptr_t ADDR_WEATHER_CLOUD_COVERAGE   = 0xC81304; // CWeather::CloudCoverage (float)
static constexpr uintptr_t ADDR_WEATHER_EXTRA_SUNNY      = 0xC81308; // CWeather::ExtraSunnyness (float)
static constexpr uintptr_t ADDR_WEATHER_INTERP           = 0xC8130C; // CWeather::InterpolationValue (float)
static constexpr uintptr_t ADDR_WEATHER_NEW_TYPE         = 0xC8131C; // CWeather::NewWeatherType (int16)
static constexpr uintptr_t ADDR_WEATHER_OLD_TYPE         = 0xC81320; // CWeather::OldWeatherType (int16)
static constexpr uintptr_t ADDR_WEATHER_RAIN             = 0xC81324; // CWeather::Rain (float 0..1)

static constexpr uintptr_t ADDR_SUN_SCREEN_X             = 0xC3E028; // CCoronas::SunScreenX (float)
static constexpr uintptr_t ADDR_SUN_SCREEN_Y             = 0xC3E02C; // CCoronas::SunScreenY (float)
static constexpr uintptr_t ADDR_SUN_BLOCKED_BY_CLOUDS    = 0xC3E030; // CCoronas::SunBlockedByClouds (uint8)
static constexpr uintptr_t ADDR_MOON_SIZE                = 0x8D4B60; // CCoronas::MoonSize (uint32, default 3, range 0..7)
static constexpr uintptr_t ADDR_DRAW_FAR_CLIP_Z          = 0xC3EF9C; // CDraw::ms_fFarClipZ (float)

// CTimeCycle::m_CurrentColours (CColourSet)
static constexpr uintptr_t ADDR_TC_CURR_STORED_VAL       = 0xB79FD0; // CTimeCycle::m_CurrentStoredValue (uint32 0..15)
static constexpr uintptr_t ADDR_TC_CURR_COLOURS          = 0xB7C4A0;
static constexpr uintptr_t ADDR_TC_VECTOR_TO_SUN         = 0xB7CA50; // CTimeCycle::m_VectorToSun[16] (RwV3d)
static constexpr uintptr_t OFF_TC_SKY_TOP_R              = 0x24; // int16_t r, g, b
static constexpr uintptr_t OFF_TC_SKY_BOT_R              = 0x2A; // int16_t r, g, b
static constexpr uintptr_t OFF_TC_SUN_CORE_R             = 0x30; // int16_t r, g, b
static constexpr uintptr_t OFF_TC_SUN_CORONA_R           = 0x36; // int16_t r, g, b
static constexpr uintptr_t OFF_TC_FAR_CLIP               = 0x50; // float (FarClp)
static constexpr uintptr_t OFF_TC_FLUFFY_CLOUD_R         = 0x62; // int16_t r, g, b
static constexpr uintptr_t OFF_TC_CLOUD_ALPHA            = 0x98; // float (0..255 from timecyc)

static constexpr float PI                 = 3.14159265358979323846f;
static constexpr float DEG2RAD            = PI / 180.0f;
static constexpr float kDomeRadius        = 80.0f; // Kept inside 150m foggy far clip; drawn before world geometry
static constexpr int   kMaxFormations     = 64;
static constexpr int   kMaxPuffsPerFmt    = 10;
static constexpr int   kMaxTotalPuffs     = kMaxFormations * kMaxPuffsPerFmt;
static constexpr int   kMaxCloudTextures  = 32;    // cloudmasked + cloudmasked1..31
static constexpr int   kDeckGridHalf      = 7;     // 15x15 inner Z-tested cloud deck grid
static constexpr int   kOuterSeaGridHalf  = 9;     // 19x19 outer horizontal cloud sea grid
static constexpr int   kMidDeckGridHalf   = 8;     // 17x17 mid/far Z-tested deck grid
static constexpr int   kVolGridHalf       = 3;     // 7x7 crossed-plane volume grid
static constexpr int   kZenithGridHalf    = 2;     // 5x5 overhead zenith grid
static constexpr int   kCirrusGridHalf    = 6;     // 13x13 cirrus grid
static constexpr int   kMaxCirrusQuads    = 320;   // Max cirrus streaks
static constexpr int   kMaxContrails      = 3;     // Max jet contrails
static constexpr int   kMaxStars          = 160;   // Max background stars
static constexpr int   kMaxBandStars      = 1200;  // Max Milky Way band quad stars
static constexpr int   kMaxMwFineDust     = 11500; // Max fine Milky Way point stars (1.0px)
static constexpr int   kMaxMwMidDust      = 2500;  // Max mid Milky Way point stars (1.6px)
static constexpr int   kMwAlong           = 192;   // Milky Way ring segments
static constexpr int   kMwAcross          = 21;    // Milky Way cross-section vertices (odd for center line)
static constexpr int   kMaxMeteors        = 2;     // Max active meteors
static constexpr int   kMaxHorizClouds    = 32;    // Max horizon cloud quads
static constexpr int   kBoltSegments      = 9;     // Lightning bolt segments
static constexpr int   kStreamMaxQuads    = 256;   // Max quads per DrawPrimitiveUP batch
static constexpr int   kMaxCellCache      = (2 * kOuterSeaGridHalf + 1) * (2 * kOuterSeaGridHalf + 1); // 361 cells

// ============================================================================
// Basic Types & Helpers
// ============================================================================
struct RwV3d {
    float x, y, z;
};

struct CloudVertex3D {
    float    x, y, z;
    D3DCOLOR color;
    float    u, v;
};
static constexpr DWORD kCloud3DFvf = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;

struct MistVertex {
    float    x, y, z, rhw;
    D3DCOLOR color;
};
static constexpr DWORD kMistFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;

struct SkyGradVertex3D {
    float    x, y, z;
    D3DCOLOR color;
};
static constexpr DWORD kSkyGrad3DFvf = D3DFVF_XYZ | D3DFVF_DIFFUSE;

struct WorldVolMound {
    float    wx, wy, wz;
    float    rHoriz, halfH, rot;
    float    botR, botG, botB;
    float    topR, topG, topB;
    uint8_t  alpha;
    uint8_t  texH, texV0, texV1;
    uint8_t  flipU;
};

struct StarPoint {
    float   az;
    float   elevRad;
    float   sizePx;
    float   twinklePhase;
    float   twinkleSpeed;
    float   r, g, b;
    float   weight = 1.0f; // brightness weight (band stars)
};

// Great-circle arc streak
struct Meteor {
    bool  active;
    float sx, sy, sz;   // unit start direction
    float tx, ty, tz;   // unit tangent (direction of travel), perpendicular to start
    float speedRad;     // angular speed (rad/s)
    float pathRad;      // total arc length the head travels (rad)
    float tailRad;      // streak length (rad)
    float ageSec;
    float brightness;   // 0.5..1.3
    float widthMul;     // 1.0 normal, ~1.6 fireball
    float r, g, b;
};

struct LightningBolt {
    bool  active;
    float az[kBoltSegments + 1];
    float el[kBoltSegments + 1];
    // Secondary fork branch
    bool  hasFork;
    int   forkStartIdx;
    float forkAz[4];
    float forkEl[4];
};

struct JetContrail {
    bool  active;
    float startAz;
    float startElDeg;
    float dAz;
    float dElDeg;
    float ageSec;
    float lifeSec;
    float waitSec;
};

// Static 3D quad and cell caches
struct DomeQuadCache {
    CloudVertex3D q[4];
    uint8_t       texIdx;
    uint8_t       tier; // 0 = shadowed base, 1 = mid billow, 2 = sunlit crown
};

struct DeckCellCache {
    float    wx, wy, wzBase, wzTop, wzCap;
    float    topOffX, topOffY, capOffX, capOffY;
    float    rBase, rTop, rCap, rot;
    D3DCOLOR cBase, cTop, cCap;
    uint8_t  tex0, tex1, tex2;
    uint8_t  flags; // bit 0 = hasBase, bit 1 = hasMid, bit 2 = flipU, bit 3 = hasCap, bit 4 = dirLit
};

struct CirrusQuadCache {
    float    wx, wy, wz;
    float    halfW, halfH, rot;
    D3DCOLOR color;
    uint8_t  texIdx;
    uint8_t  flipU;
};

enum ExtraSunnyMood : uint8_t {
    ES_MOOD_DEFAULT     = 0, // Default ExtraSunny coverage + cirrus
    ES_MOOD_SMALL_ONLY  = 1, // Small cumulus/altocumulus only + cirrus
    ES_MOOD_CIRRUS_ONLY = 2, // Cirrus only
    ES_MOOD_CLEAR       = 3  // Clear sky
};

enum CloudArchetype : uint8_t {
    ARCH_HORIZON_BANK = 0, // Low horizon stratocumulus
    ARCH_CUMULUS      = 1, // Standard cumulus
    ARCH_CIRRUS_WISP  = 2, // High cirrus wisp
    ARCH_ALTOCUMULUS  = 3, // Altocumulus cluster
    ARCH_HERO_CUMULUS = 4, // Multi-puff cumulus tower
    ARCH_GIANT_BANK   = 5  // Large multi-tier bank
};

struct CloudPuff {
    float   azOffsetRad;   // Horizontal offset within formation
    float   elOffsetDeg;   // Vertical offset within formation
    float   sizeScale;     // Relative size of this puff
    float   aspectScale;   // Width/height ratio of this puff
    float   shadeBias;     // 0.0 = shadowed base puff, 1.0 = bright sunlit crown puff
    float   coreOcclusion; // 0.0 = outer edge/turret, 1.0 = dense lower-center interior core
    float   alphaScale;    // Relative opacity
    float   rotOffsetRad;  // Fixed tilt angle in dome tangent plane
    uint8_t texSlot;       // Random texture index (mapped modulo loaded texture count)
    bool    flipU;         // Horizontal UV mirror flag
};

struct CloudFormation {
    CloudArchetype archetype;
    float          azimuthRad;
    float          elevDeg;
    float          sizeMult;
    float          driftMult;
    float          alphaMult;
    float          weatherThreshold; // 0..1 smooth weather-driven appearance chance
    float          ageSec;           // Dynamic lifecycle age in seconds
    float          lifetimeSec;      // Total lifetime before smooth fade-out & respawn
    int            puffCount;        // 1..10 puffs
    CloudPuff      puffs[kMaxPuffsPerFmt];
};

template <typename T>
static T Clamp(T v, T lo, T hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }

static float Lerp(float a, float b, float t) { return a + (b - a) * t; }

static float SmoothStep(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static bool StrEqIgnoreCase(const char* a, const char* b) {
    while (*a && *b) {
        if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b)))
            return false;
        ++a;
        ++b;
    }
    return *a == *b;
}

// Matches "cloudmasked" (0) or "cloudmasked1".."cloudmasked31" (optional "_" or "-")
static bool IsCloudMaskedTexName(const char* name, int* outIdx = nullptr) {
    if (!name) return false;
    const char* prefix = "cloudmasked";
    for (int i = 0; prefix[i] != '\0'; ++i) {
        if (std::tolower(static_cast<unsigned char>(name[i])) != prefix[i])
            return false;
    }
    const char* tail = name + 11;
    if (*tail == '\0') {
        if (outIdx) *outIdx = 0;
        return true;
    }
    if (*tail == '_' || *tail == '-') ++tail;
    if (!std::isdigit(static_cast<unsigned char>(*tail))) return false;
    char* endPtr = nullptr;
    long idx = std::strtol(tail, &endPtr, 10);
    if (endPtr != tail && *endPtr == '\0' && idx >= 1 && idx <= 31) {
        if (outIdx) *outIdx = static_cast<int>(idx);
        return true;
    }
    return false;
}

// 2D grid cell hash
static uint32_t HashGridCell(int32_t gx, int32_t gy, uint32_t salt) {
    uint32_t h = static_cast<uint32_t>(gx) * 374761393u + static_cast<uint32_t>(gy) * 668265263u + salt * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static float Hash01(uint32_t h) {
    return static_cast<float>(h & 0x00FFFFFFu) / 16777216.0f;
}

// 2D macro undulation (-1..+1)
static float EvalDeckMacroWave(float wx, float wy) {
    float w1 = std::sin(wx * 0.0042f + wy * 0.0029f);
    float w2 = std::cos(wx * 0.0026f - wy * 0.0051f + 1.15f);
    float w3 = std::sin((wx + wy) * 0.0074f - 0.65f);
    return Clamp(w1 * 0.50f + w2 * 0.34f + w3 * 0.16f, -1.0f, 1.0f);
}

// ============================================================================
// Tuning constants and configuration
// ============================================================================
namespace Tune {
    // Daytime shading
    static constexpr float dayCrownCeiling           = 0.96f;
    static constexpr float dayUndersideContrast      = 1.05f;
    static constexpr float dayAlphaScale             = 1.00f;
    static constexpr float sunEdgeBloomStrength      = 0.15f;

    // Night sky and moon glow
    static constexpr float nightSkyBoost             = 1.12f;
    static constexpr float nightCloudShadow          = 0.84f;
    static constexpr float moonCloudGlowStrength     = 0.90f;
    static constexpr float moonCloudGlowRadiusDeg    = 34.0f;
    static constexpr float milkyWayMinNight          = 0.84f;
    static constexpr bool  enableMipmaps             = true;

    // Sky dome defaults
    static constexpr int   baseAlpha                 = 190;
    static constexpr bool  useTimecycCloudAlpha      = true;
    static constexpr bool  weatherDrivenCoverage     = true;
    static constexpr float extraSunnyCoverage        = 0.48f;
    static constexpr float extraSunnySmallOnlyChance = 0.30f;
    static constexpr float sunnyCoverage             = 0.78f;
    static constexpr float cloudyCoverage            = 1.00f;
    static constexpr float coverageTransitionSec     = 7.0f;
    static constexpr float cloudySizeBoost           = 1.15f;
    static constexpr float extraSunnyAlphaFactor     = 0.78f;
    static constexpr float minElevationDeg           = 8.5f;
    static constexpr float maxElevationDeg           = 72.0f;
    static constexpr float cloudWidthAspect          = 1.45f;
    static constexpr float topSunContrast            = 0.82f;
    static constexpr float undersideShadow           = 0.78f;
    static constexpr float sunSideTintStrength       = 0.35f;
    static constexpr float sunHighlightIntensity     = 0.90f;
    static constexpr float cloudCycleSeconds         = 240.0f;
    static constexpr float cloudFadeSeconds          = 18.0f;
    static constexpr float weatherShiftStrength      = 0.25f;
    static constexpr bool  enableAltitudeFade        = true;
    static constexpr float altitudeFadeStart         = 350.0f;
    static constexpr float altitudeFadeEnd           = 750.0f;
    static constexpr float highAltitudeUpperCloudMin = 0.42f;

    // Cloud deck and atmosphere defaults
    static constexpr bool  cloudDeckWeatherAware     = true;
    static constexpr int   cloudDeckOpacity          = 225;
    static constexpr float cloudDeckCellSize         = 125.0f;
    static constexpr float stormLightningStrength    = 1.0f;
    static constexpr float alpenglowStrength         = 0.75f;
    static constexpr float flyThroughMistOpacity     = 0.42f;
    static constexpr bool  enableZenithCanopy        = true;
    static constexpr float zenithCanopyOpacity       = 0.48f;
    static constexpr float volumetricPuffIntensity   = 1.0f;
    static constexpr float biomeSkyBiasStrength      = 0.85f;
    static constexpr float jetContrailOpacity        = 0.42f;
    static constexpr float lightningBoltIntensity    = 1.0f;
    static constexpr float horizonCloudOpacity       = 0.45f;

    // Cirrus defaults
    static constexpr float cirrusAltitude            = 1380.0f;
    static constexpr float cirrusCoverage            = 0.62f;
    static constexpr float cirrusStretch             = 3.4f;
    static constexpr float cirrusCellSize            = 860.0f;
    static constexpr float cirrusDriftSpeed          = 0.24f;
    static constexpr float cirrusMorphSpeed          = 1.0f;
    static constexpr int   cirrusTexIndices[9]       = { 11, 17, 18, 22, 23, 24, 25, 28, 29 };
    static constexpr int   cirrusTexIndexCount       = 9;

    // Deck shadow, moon rim, sidereal drift, core occlusion
    static constexpr bool  enableDeckSelfShadow      = true;
    static constexpr float moonlightRimStrength      = 0.22f;
    static constexpr bool  starSiderealDrift         = true;
    static constexpr float cumulusCoreOcclusion      = 0.18f;
}

struct Config {
    bool  enabled                        = true;

    // Vanilla overrides
    bool  disableVanillaStars            = true; // Skip vanilla stars and R constellation
    bool  disableVanillaLowClouds        = true; // Skip low-cloud sheet (0x714145 -> 0x71422A)
    bool  disableVanillaVolumetricClouds = true; // Skip volumetric clouds (0x53E1B4)
    bool  disableVanillaHorizonClouds    = true; // Skip horizon bottom clouds (0x53E121)
    bool  disableVanillaPlaneTrails      = true; // Skip plane trails (0x53DC9D, 0x53DF9B -> 0x7178F0)

    // Sky dome settings
    int   cloudCount                     = 42;
    float domeCloudIntensity             = 2.0f;  // CloudOpacity * 2.0
    float cloudSizeScale                 = 0.72f;
    float windSpeedMult                  = 0.85f;
    float nightAlphaMult                 = 0.34f;
    float extraSunnyClearChance          = 0.15f;
    float extraSunnyCirrusOnlyChance     = 0.25f;
    bool  weatherReactiveShapes          = true;
    bool  enableCloudWindShear           = true;
    bool  enablePostRainSunbreak         = true;
    bool  enableBiomeSkyBias             = true;
    bool  dynamicSkyEvolution            = true;
    bool  shiftOnWeatherOrClock          = true;
    bool  randomizePerLaunch             = true;

    // High clouds & flying cloud sea
    bool  enableCirrusCanopy             = true;
    float cirrusOpacity                  = 0.42f;
    bool  enableCloudDeck                = true;
    bool  enableOuterCloudSea            = true;
    bool  enableVolumetricPuffs          = true;
    float cloudDeckAltitude              = 220.0f;
    float cloudDeckFadeStart             = 190.0f;
    float cloudDeckFadeEnd               = 340.0f;
    float cloudDeckIntensity             = 1.0f;
    bool  enableFlyThroughMist           = true;
    bool  enableRainAltitudeCutoff       = true;

    // Sky effects
    bool  enableAlpenglow                = true;
    bool  enableSunEdgeBloom             = true;
    bool  enableStormLightning           = true;
    bool  enableLightningBolts           = true;
    bool  enableJetContrails             = true;
    bool  enableHorizonClouds            = true;

    // Night sky
    int   moonSize                       = 2;     // -1 = Vanilla, 0..7 = CCoronas::MoonSize
    bool  enableMoonlitClouds            = true;
    bool  enableStarfield                = true;
    float starfieldBrightness            = 0.85f;
    bool  enableMilkyWay                 = true;
    float milkyWayBrightness             = 0.85f;
    bool  enableShootingStars            = true;
    float shootingStarFrequency          = 1.0f;

    // Diagnostics
    bool  debugMode                      = false;
    bool  debugLog                       = false;
} g_Cfg;

static char g_IniPath[MAX_PATH]    = {};
static char g_LogPath[MAX_PATH]    = {};
static char g_ExeDir[MAX_PATH]     = {};
static char g_ModDir[MAX_PATH]     = {};
static LPTOP_LEVEL_EXCEPTION_FILTER g_PrevExFilter = nullptr;

// Static vertex and quad caches
static CloudVertex3D g_StreamBuf[kStreamMaxQuads * 6];     // ~36.9 KB
static DomeQuadCache g_DomeCache[kMaxTotalPuffs];          // ~48 KB
static DomeQuadCache g_HorizCache[kMaxHorizClouds];        // ~2.4 KB
static CloudVertex3D g_HilitVerts[kMaxFormations * 6];     // ~9.2 KB
static DeckCellCache   g_CellCache[kMaxCellCache];           // ~17.3 KB
static CirrusQuadCache g_CirrusCache[kMaxCirrusQuads];       // ~10.2 KB
static WorldVolMound g_VolMounds[(2 * kVolGridHalf + 1) * (2 * kVolGridHalf + 1)]; // ~2.9 KB
static MistVertex      g_StarVerts[(kMaxStars + kMaxBandStars) * 6]; // ~159 KB

// Smoothed copy of CTimeCycle::m_VectorToSun
static bool            g_SunSmoothInit = false;
static RwV3d           g_SmoothSunDir  = { 0.0f, -0.5f, 0.866f };

static bool          g_MoonSizeSaved = false;
static uint32_t      g_MoonOrigSize  = 3;

static void DbgLog(const char* fmt, ...);

struct JumpPatch {
    uintptr_t   at;
    uintptr_t   jumpTo;
    const char* label;
    bool        savedOrig     = false;
    bool        patchedByUs   = false;
    bool        externalPatch = false;
    uint8_t     origBytes[5]  = {};

    bool IsIntact() const {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(at);
        if (p[0] != 0xE9) return false;
        int32_t rel = *reinterpret_cast<const int32_t*>(p + 1);
        return static_cast<intptr_t>(rel) == static_cast<intptr_t>(jumpTo) - (static_cast<intptr_t>(at) + 5);
    }

    void Apply(bool wantDisable) {
        uint8_t* p = reinterpret_cast<uint8_t*>(at);
        if (!savedOrig) {
            savedOrig = true;
            if (p[0] == 0xE9) {
                externalPatch = true;
                DbgLog("%s at 0x%X already patched externally", label, static_cast<unsigned>(at));
                return;
            }
            std::memcpy(origBytes, p, 5);
        }
        if (externalPatch) return;

        if (wantDisable && !patchedByUs) {
            DWORD oldProt = 0;
            if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
                p[0] = 0xE9;
                *reinterpret_cast<int32_t*>(p + 1) = static_cast<int32_t>(jumpTo - (at + 5));
                FlushInstructionCache(GetCurrentProcess(), p, 5);
                VirtualProtect(p, 5, oldProt, &oldProt);
                patchedByUs = true;
                DbgLog("Disabled %s (0x%X -> 0x%X)", label, static_cast<unsigned>(at), static_cast<unsigned>(jumpTo));
            }
        } else if (!wantDisable && patchedByUs) {
            DWORD oldProt = 0;
            if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
                std::memcpy(p, origBytes, 5);
                FlushInstructionCache(GetCurrentProcess(), p, 5);
                VirtualProtect(p, 5, oldProt, &oldProt);
                patchedByUs = false;
                DbgLog("Restored %s at 0x%X", label, static_cast<unsigned>(at));
            }
        }
    }

    void RestoreIfOwned() {
        if (!patchedByUs || !IsIntact()) return;
        uint8_t* p = reinterpret_cast<uint8_t*>(at);
        DWORD oldProt = 0;
        if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
            std::memcpy(p, origBytes, 5);
            FlushInstructionCache(GetCurrentProcess(), p, 5);
            VirtualProtect(p, 5, oldProt, &oldProt);
            patchedByUs = false;
        }
    }

    void Watch(bool wantDisable, int& logBudget) {
        if (!patchedByUs || IsIntact()) return;
        patchedByUs = false;
        if (std::memcmp(reinterpret_cast<const void*>(at), origBytes, 5) == 0) {
            if (logBudget > 0) {
                --logBudget;
                DbgLog("WATCHDOG: %s patch was reverted externally; re-applying", label);
            }
            Apply(wantDisable);
        } else {
            externalPatch = true;
            if (logBudget > 0) {
                --logBudget;
                const uint8_t* p = reinterpret_cast<const uint8_t*>(at);
                DbgLog("WATCHDOG: %s patch overwritten by external code (%02X %02X %02X %02X %02X); skipping",
                       label, p[0], p[1], p[2], p[3], p[4]);
            }
        }
    }
};

static JumpPatch g_LowCloudPatch = { ADDR_LOW_CLOUDS_LOOP_START, ADDR_LOW_CLOUDS_LOOP_END, "vanilla low clouds" };
static JumpPatch g_StarsPatch    = { ADDR_VANILLA_STARS_JUMP,    ADDR_VANILLA_STARS_END,    "vanilla stars" };

static void DbgLog(const char* fmt, ...) {
    if (!g_Cfg.debugLog || g_LogPath[0] == '\0') return;
    FILE* f = std::fopen(g_LogPath, "a");
    if (!f) return;

    SYSTEMTIME st{};
    GetLocalTime(&st);
    std::fprintf(f, "[%02u:%02u:%02u.%03u] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

    va_list args;
    va_start(args, fmt);
    std::vfprintf(f, fmt, args);
    va_end(args);

    std::fprintf(f, "\n");
    std::fflush(f);
    std::fclose(f);
}

static LONG WINAPI CrashExceptionFilter(EXCEPTION_POINTERS* ep) {
    if (g_Cfg.debugLog && g_LogPath[0] != '\0' && ep && ep->ExceptionRecord) {
        FILE* f = std::fopen(g_LogPath, "a");
        if (f) {
            void* addr = ep->ExceptionRecord->ExceptionAddress;
            char modName[MAX_PATH] = "unknown";
            uintptr_t modOff = 0;
            HMODULE hCrashMod = nullptr;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   reinterpret_cast<LPCSTR>(addr), &hCrashMod) && hCrashMod) {
                GetModuleFileNameA(hCrashMod, modName, MAX_PATH);
                modOff = reinterpret_cast<uintptr_t>(addr) - reinterpret_cast<uintptr_t>(hCrashMod);
            }
            std::fprintf(f, "=== UNHANDLED EXCEPTION ===\nCode: 0x%08lX | Address: 0x%p (%s + 0x%X)\n",
                         ep->ExceptionRecord->ExceptionCode, addr, modName, static_cast<unsigned>(modOff));
            std::fflush(f);
            std::fclose(f);
        }
    }
    return g_PrevExFilter ? g_PrevExFilter(ep) : EXCEPTION_CONTINUE_SEARCH;
}

template <typename TVert>
static void DrawQuadsChunked(IDirect3DDevice9* dev, const TVert* verts, int totalVerts) {
    constexpr int kChunkVerts = kStreamMaxQuads * 6;
    for (int off = 0; off < totalVerts; off += kChunkVerts) {
        int cnt = totalVerts - off;
        if (cnt > kChunkVerts) cnt = kChunkVerts;
        if (cnt >= 3) {
            dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(cnt / 3), verts + off, sizeof(TVert));
        }
    }
}

static int IniInt(const char* sec, const char* key, int def) {
    return GetPrivateProfileIntA(sec, key, def, g_IniPath);
}
static float IniFloat(const char* sec, const char* key, float def) {
    char buf[64] = {};
    if (GetPrivateProfileStringA(sec, key, "", buf, sizeof(buf), g_IniPath) == 0) return def;
    char* end = nullptr;
    float v = std::strtof(buf, &end);
    return (end != buf && std::isfinite(v)) ? v : def;
}

static void ResolvePaths(HMODULE hMod) {
    GetModuleFileNameA(hMod, g_ModDir, MAX_PATH);
    char* slash = std::strrchr(g_ModDir, '\\');
    if (slash) *slash = '\0';
    std::snprintf(g_IniPath, MAX_PATH, "%s\\ClassicClouds.ini", g_ModDir);
    std::snprintf(g_LogPath, MAX_PATH, "%s\\ClassicClouds.log", g_ModDir);

    GetModuleFileNameA(nullptr, g_ExeDir, MAX_PATH);
    char* exeSlash = std::strrchr(g_ExeDir, '\\');
    if (exeSlash) *exeSlash = '\0';
}

static void ApplyVanillaLowCloudsPatch() {
    g_LowCloudPatch.Apply(g_Cfg.enabled && g_Cfg.disableVanillaLowClouds);
}

static void ApplyVanillaStarsPatch() {
    g_StarsPatch.Apply(g_Cfg.enabled && g_Cfg.disableVanillaStars);
}

static bool     g_TrailHookInstalled = false;
static uint32_t g_TrailHookCalls     = 0;
static bool     g_PatchDiagLogged    = false;

static void WatchVanillaPatches() {
    if (!g_Cfg.enabled) return;
    static int s_logBudget = 12;
    g_LowCloudPatch.Watch(g_Cfg.disableVanillaLowClouds, s_logBudget);
    g_StarsPatch.Watch(g_Cfg.disableVanillaStars, s_logBudget);

    if (!g_PatchDiagLogged && g_Cfg.debugLog) {
        static int s_ticks = 0;
        if (++s_ticks >= 3) {
            g_PatchDiagLogged = true;
            DbgLog("DIAG: plane-trail hook installed=%d, calls=%u; low-cloud ours=%d ext=%d; stars ours=%d ext=%d",
                   g_TrailHookInstalled ? 1 : 0, static_cast<unsigned>(g_TrailHookCalls),
                   g_LowCloudPatch.patchedByUs ? 1 : 0, g_LowCloudPatch.externalPatch ? 1 : 0,
                   g_StarsPatch.patchedByUs ? 1 : 0, g_StarsPatch.externalPatch ? 1 : 0);
            if (g_TrailHookInstalled && g_TrailHookCalls == 0) {
                DbgLog("DIAG WARNING: plane-trail hook installed but never called");
            }
        }
    }
}

static void ApplyMoonSize() {
    uint32_t* pMoon = reinterpret_cast<uint32_t*>(ADDR_MOON_SIZE);
    if (!g_MoonSizeSaved) {
        g_MoonOrigSize  = *pMoon;
        g_MoonSizeSaved = true;
    }
    if (g_Cfg.moonSize >= 0 && g_Cfg.moonSize <= 7) {
        *pMoon = static_cast<uint32_t>(g_Cfg.moonSize);
    } else {
        *pMoon = g_MoonOrigSize;
    }
}

static void LoadIni() {
    // General and vanilla overrides (fallback: HideVanillaClouds)
    g_Cfg.enabled = IniInt("ClassicClouds", "Enabled", 1) != 0;
    int hideVanilla = IniInt("ClassicClouds", "HideVanillaClouds", 1) != 0 ? 1 : 0;
    g_Cfg.disableVanillaStars            = IniInt("ClassicClouds", "HideVanillaStars",            hideVanilla) != 0;
    g_Cfg.disableVanillaLowClouds        = IniInt("ClassicClouds", "HideVanillaLowClouds",        hideVanilla) != 0;
    g_Cfg.disableVanillaVolumetricClouds = IniInt("ClassicClouds", "HideVanillaVolumetricClouds", hideVanilla) != 0;
    g_Cfg.disableVanillaHorizonClouds    = IniInt("ClassicClouds", "HideVanillaHorizonClouds",    hideVanilla) != 0;
    g_Cfg.disableVanillaPlaneTrails      = IniInt("ClassicClouds", "HideVanillaPlaneTrails",      hideVanilla) != 0;

    // 2. Sky Clouds
    g_Cfg.cloudCount                 = Clamp(IniInt("ClassicClouds", "CloudCount", 42), 12, kMaxFormations);
    g_Cfg.domeCloudIntensity         = Clamp(IniFloat("ClassicClouds", "CloudOpacity", 1.0f), 0.0f, 2.0f) * 2.0f;
    g_Cfg.cloudSizeScale             = Clamp(IniFloat("ClassicClouds", "CloudSize", 0.72f), 0.35f, 1.50f);
    g_Cfg.windSpeedMult              = Clamp(IniFloat("ClassicClouds", "WindSpeed", 0.85f), 0.0f, 5.0f);
    g_Cfg.nightAlphaMult             = Clamp(IniFloat("ClassicClouds", "NightCloudVisibility", 0.34f), 0.0f, 1.0f);
    g_Cfg.extraSunnyClearChance      = Clamp(IniFloat("ClassicClouds", "ClearSkyChance", 0.15f), 0.0f, 1.0f);
    g_Cfg.extraSunnyCirrusOnlyChance = Clamp(IniFloat("ClassicClouds", "HighCloudsOnlyChance", 0.25f), 0.0f, 1.0f);

    bool dynWeather = IniInt("ClassicClouds", "DynamicWeatherShapes", 1) != 0;
    g_Cfg.weatherReactiveShapes      = dynWeather;
    g_Cfg.enableCloudWindShear       = dynWeather;
    g_Cfg.enablePostRainSunbreak     = dynWeather;

    g_Cfg.enableBiomeSkyBias         = IniInt("ClassicClouds", "RegionalSkies", 1) != 0;
    bool dynSky = IniInt("ClassicClouds", "DynamicSky", 1) != 0;
    g_Cfg.dynamicSkyEvolution        = dynSky;
    g_Cfg.shiftOnWeatherOrClock      = dynSky;
    g_Cfg.randomizePerLaunch         = IniInt("ClassicClouds", "RandomSkyOnLaunch", 1) != 0;

    // 3. High Clouds & Flying
    g_Cfg.enableCirrusCanopy         = IniInt("ClassicClouds", "HighWispyClouds", 1) != 0;
    g_Cfg.cirrusOpacity              = Clamp(IniFloat("ClassicClouds", "HighWispyOpacity", 0.42f), 0.0f, 1.5f);

    bool flyingSea = IniInt("ClassicClouds", "FlyingCloudSea", 1) != 0;
    g_Cfg.enableCloudDeck            = flyingSea;
    g_Cfg.enableOuterCloudSea        = flyingSea;
    g_Cfg.enableVolumetricPuffs      = flyingSea;
    g_Cfg.cloudDeckAltitude          = Clamp(IniFloat("ClassicClouds", "FlyingCloudHeight", 220.0f), 80.0f, 800.0f);
    g_Cfg.cloudDeckFadeStart         = Clamp(g_Cfg.cloudDeckAltitude - 30.0f, 60.0f, 770.0f);
    g_Cfg.cloudDeckFadeEnd           = Clamp(g_Cfg.cloudDeckAltitude + 120.0f, g_Cfg.cloudDeckFadeStart + 30.0f, 1200.0f);
    g_Cfg.cloudDeckIntensity         = Clamp(IniFloat("ClassicClouds", "FlyingCloudThickness", 1.0f), 0.0f, 2.0f);
    g_Cfg.enableFlyThroughMist       = IniInt("ClassicClouds", "FlyingCloudMist", 1) != 0;
    g_Cfg.enableRainAltitudeCutoff   = IniInt("ClassicClouds", "StopRainAboveClouds", 1) != 0;

    // 4. Sky Effects
    g_Cfg.enableAlpenglow            = IniInt("ClassicClouds", "SunsetGlow", 1) != 0;
    g_Cfg.enableSunEdgeBloom         = IniInt("ClassicClouds", "SunRimGlow", 1) != 0;
    bool stormFx = IniInt("ClassicClouds", "StormLightning", 1) != 0;
    g_Cfg.enableStormLightning       = stormFx;
    g_Cfg.enableLightningBolts       = stormFx;
    g_Cfg.enableJetContrails         = IniInt("ClassicClouds", "JetTrails", 1) != 0;
    g_Cfg.enableHorizonClouds        = IniInt("ClassicClouds", "DistantHorizonClouds", 1) != 0;

    // 5. Night Sky
    g_Cfg.moonSize                   = Clamp(IniInt("ClassicClouds", "MoonSize", 2), -1, 7);
    g_Cfg.enableMoonlitClouds        = IniInt("ClassicClouds", "MoonlitClouds", 1) != 0;
    g_Cfg.enableStarfield            = IniInt("ClassicClouds", "Stars", 1) != 0;
    g_Cfg.starfieldBrightness        = Clamp(IniFloat("ClassicClouds", "StarBrightness", 0.85f), 0.0f, 1.5f);
    g_Cfg.enableMilkyWay             = IniInt("ClassicClouds", "MilkyWay", 1) != 0;
    g_Cfg.milkyWayBrightness         = Clamp(IniFloat("ClassicClouds", "MilkyWayBrightness", 0.85f), 0.0f, 1.5f);
    g_Cfg.enableShootingStars        = IniInt("ClassicClouds", "ShootingStars", 1) != 0;
    g_Cfg.shootingStarFrequency      = Clamp(IniFloat("ClassicClouds", "ShootingStarFrequency", 1.0f), 0.0f, 3.0f);

    // 6. Diagnostics
    g_Cfg.debugMode                  = IniInt("ClassicClouds", "DebugMode", 0) != 0;
    g_Cfg.debugLog                   = IniInt("ClassicClouds", "DebugLog", 0) != 0;
}

// ============================================================================
// Engine wrappers and weather helpers
// ============================================================================
static IDirect3DDevice9* GetD3D9Device() {
    return *reinterpret_cast<IDirect3DDevice9**>(ADDR_RW_D3D9_DEVICE);
}
static bool SpriteCalcScreenCoors(const RwV3d& world, RwV3d* outScreen, float* outW, float* outH) {
    return reinterpret_cast<bool(__cdecl*)(const RwV3d&, RwV3d*, float*, float*, bool, bool)>(ADDR_SPRITE_CALC_COORS)(
        world, outScreen, outW, outH, false, false);
}
static bool CanSeeOutside() {
    return reinterpret_cast<bool(__cdecl*)()>(ADDR_CAN_SEE_OUTSIDE)();
}
static void ShowHelp(const char* text) {
    reinterpret_cast<void(__cdecl*)(const char*, bool, bool, bool)>(ADDR_SET_HELP_MSG_FN)(text, true, false, false);
}


// Active far clip (max of timecycle and CDraw::ms_fFarClipZ)
static float GetActiveFarClip() {
    float tcFar   = *reinterpret_cast<float*>(ADDR_TC_CURR_COLOURS + OFF_TC_FAR_CLIP);
    float drawFar = *reinterpret_cast<float*>(ADDR_DRAW_FAR_CLIP_Z);
    float f = (tcFar > drawFar) ? tcFar : drawFar;
    if (!std::isfinite(f) || f < 200.0f) f = 800.0f;
    return Clamp(f, 200.0f, 12000.0f);
}

// Grazing-angle fade for horizontal quads
static float ComputeGrazingFade(float camZ, float wz, float distH) {
    float dz     = std::fabs(camZ - wz);
    float dist3D = std::sqrt(distH * distH + dz * dz + 1e-4f);
    float sinAng = dz / dist3D;
    return SmoothStep((sinAng - 0.04f) / 0.24f);
}

static float GetNightFactor() {
    float h = static_cast<float>(*reinterpret_cast<uint8_t*>(ADDR_CLOCK_HOURS)) +
              static_cast<float>(*reinterpret_cast<uint8_t*>(ADDR_CLOCK_MINUTES)) / 60.0f;
    if (h >= 21.0f || h < 5.0f) return 1.0f;
    if (h >= 7.0f && h < 18.5f) return 0.0f;
    if (h >= 5.0f && h < 7.0f)  return 1.0f - SmoothStep((h - 5.0f) / 2.0f);
    return SmoothStep((h - 18.5f) / 2.5f);
}

static float GoldenHourBell(float dawnLo, float dawnHi, float dawnPeak, float dawnSpan,
                            float duskLo, float duskHi, float duskPeak, float duskSpan) {
    float h = static_cast<float>(ReadMem<uint8_t>(ADDR_CLOCK_HOURS)) +
              static_cast<float>(ReadMem<uint8_t>(ADDR_CLOCK_MINUTES)) / 60.0f;
    float dawn = (h >= dawnLo && h <= dawnHi) ? (1.0f - SmoothStep(std::fabs(h - dawnPeak) / dawnSpan)) : 0.0f;
    float dusk = (h >= duskLo && h <= duskHi) ? (1.0f - SmoothStep(std::fabs(h - duskPeak) / duskSpan)) : 0.0f;
    return (dawn > dusk) ? dawn : dusk;
}

static float GetGoldenHourFactor() {
    return GoldenHourBell(5.0f, 8.0f, 6.35f, 1.45f, 17.5f, 21.0f, 19.25f, 1.65f);
}

// Vanilla moon visibility window (0x7139B4..0x713A05):
// 00:00 (0 min) -> peak 03:40 (220 min) -> 07:20 (440 min)
static float GetVanillaMoonWindowAlpha() {
    float h = static_cast<float>(*reinterpret_cast<const uint8_t*>(ADDR_CLOCK_HOURS));
    float m = static_cast<float>(*reinterpret_cast<const uint8_t*>(ADDR_CLOCK_MINUTES));
    float s = static_cast<float>(*reinterpret_cast<const uint16_t*>(ADDR_CLOCK_SECONDS));
    float totalMin = h * 60.0f + m + s * (1.0f / 60.0f);
    float dist = std::fabs(totalMin - 220.0f);
    return (dist < 220.0f) ? Clamp(1.0f - dist / 220.0f, 0.0f, 1.0f) : 0.0f;
}

// Vanilla moon phase (0x713AD0..0x713C46):
// ms_nGameClockDays (1..31): day 15-16 = new, day 1/31 = full
static float GetVanillaMoonPhase01() {
    float f = static_cast<float>(Clamp<int>(*reinterpret_cast<const uint8_t*>(ADDR_CLOCK_DAYS), 1, 31)) / 31.0f;
    float dx = (f - 0.5f) * 5.4f;
    float dy = 0.7f;
    float dist = std::sqrt(dx * dx + dy * dy);
    return SmoothStep((dist - 0.70f) / 1.95f);
}

// Vanilla moon direction relative to camera (0x713A58..0x713AB5):
// normalized (0, -100, +15)
static RwV3d GetVanillaMoonDir3D() {
    return { 0.0f, -0.98893635f, 0.14834045f };
}

static float GetCirrusGoldenHourFactor() {
    return GoldenHourBell(4.55f, 8.20f, 6.25f, 1.75f, 17.35f, 21.55f, 19.35f, 1.95f);
}

// Urban light pollution factor (0 = rural, 1 = downtown)
static float ComputeUrbanLightPollution(const RwV3d& camPos) {
    auto cityGlow = [&](float cx, float cy, float innerR, float outerR, float weight) -> float {
        float dx = camPos.x - cx;
        float dy = camPos.y - cy;
        float d  = std::sqrt(dx * dx + dy * dy);
        return (1.0f - SmoothStep((d - innerR) / (outerR - innerR))) * weight;
    };
    float ls = cityGlow( 1520.0f, -1520.0f, 450.0f, 1180.0f, 1.00f); // Los Santos
    float sf = cityGlow(-1920.0f,   520.0f, 380.0f,  980.0f, 0.92f); // San Fierro
    float lv = cityGlow( 2150.0f,  1680.0f, 450.0f, 1180.0f, 1.00f); // Las Venturas
    float m  = ls;
    if (sf > m) m = sf;
    if (lv > m) m = lv;
    return Clamp(m, 0.0f, 1.0f);
}

// Region dark-sky factor for Milky Way (0 = metro, 1 = rural)
static float ComputeMilkyWayDarkSky(const RwV3d& camPos) {
    auto metroDome = [&](float cx, float cy, float innerR, float outerR) -> float {
        float dx = camPos.x - cx;
        float dy = camPos.y - cy;
        float d  = std::sqrt(dx * dx + dy * dy);
        return 1.0f - SmoothStep((d - innerR) / (outerR - innerR));
    };
    float ls = metroDome( 1550.0f, -1650.0f, 1350.0f, 2150.0f); // Los Santos
    float sf = metroDome(-2100.0f,   450.0f, 1150.0f, 1900.0f); // San Fierro
    float lv = metroDome( 2100.0f,  1750.0f, 1250.0f, 2050.0f); // Las Venturas
    float dome = ls;
    if (sf > dome) dome = sf;
    if (lv > dome) dome = lv;
    return Clamp(1.0f - dome, 0.0f, 1.0f);
}

// Read CTimeCycle::m_VectorToSun
static RwV3d ReadVanillaSunDir3D() {
    uint32_t idx = (*reinterpret_cast<uint32_t*>(ADDR_TC_CURR_STORED_VAL)) & 15u;
    RwV3d v = reinterpret_cast<const RwV3d*>(ADDR_TC_VECTOR_TO_SUN)[idx];
    float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.01f && std::isfinite(len)) {
        return { v.x / len, v.y / len, v.z / len };
    }
    return { 0.0f, -0.5f, 0.866f };
}

static RwV3d ComputeSunDir3D() {
    return g_SunSmoothInit ? g_SmoothSunDir : ReadVanillaSunDir3D();
}

static bool IsExtraSunnyWeather(int16_t weatherId) {
    return (weatherId == 0 || weatherId == 2 || weatherId == 6 ||
            weatherId == 11 || weatherId == 13 || weatherId == 17);
}

static void ClassifyWeatherCoverage(int16_t weatherId, ExtraSunnyMood esMood, float& outCov, float& outCloudyAmt) {
    switch (weatherId) {
        // EXTRASUNNY
        case 0: case 2: case 6: case 11: case 13: case 17:
            if (esMood == ES_MOOD_CLEAR || esMood == ES_MOOD_CIRRUS_ONLY) {
                outCov = 0.0f;
            } else if (esMood == ES_MOOD_SMALL_ONLY) {
                outCov = Clamp(Tune::extraSunnyCoverage * 0.62f, 0.14f, 0.36f);
            } else {
                outCov = Tune::extraSunnyCoverage;
            }
            outCloudyAmt = 0.0f;
            break;
        // CLOUDY / RAINY / OVERCAST
        case 4: case 7: case 8: case 12: case 15: case 16:
            outCov       = Tune::cloudyCoverage;
            outCloudyAmt = 1.0f;
            break;
        // FOGGY / SANDSTORM
        case 9: case 19:
            outCov       = Lerp(Tune::sunnyCoverage, Tune::cloudyCoverage, 0.5f);
            outCloudyAmt = 0.6f;
            break;
        // SUNNY / SMOG / DEFAULT
        default:
            outCov       = Tune::sunnyCoverage;
            outCloudyAmt = 0.25f;
            break;
    }
}

static void ComputeTargetWeatherCoverage(ExtraSunnyMood esMood, float& outCov, float& outCloudyAmt, float& outEsWeight) {
    int16_t oldW = *reinterpret_cast<int16_t*>(ADDR_WEATHER_OLD_TYPE);
    int16_t newW = *reinterpret_cast<int16_t*>(ADDR_WEATHER_NEW_TYPE);
    float   t    = Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_INTERP), 0.0f, 1.0f);

    float covOld = 0.78f, clOld = 0.25f;
    float covNew = 0.78f, clNew = 0.25f;
    ClassifyWeatherCoverage(oldW, esMood, covOld, clOld);
    ClassifyWeatherCoverage(newW, esMood, covNew, clNew);

    outCov       = Lerp(covOld, covNew, t);
    outCloudyAmt = Lerp(clOld, clNew, t);
    outEsWeight  = Lerp(IsExtraSunnyWeather(oldW) ? 1.0f : 0.0f,
                        IsExtraSunnyWeather(newW) ? 1.0f : 0.0f, t);
}

// Regional sky coverage bias by world coordinates
static void ComputeBiomeSkyBias(const RwV3d& camPos, float& outCovBias, float& outCloudyBias, const char*& outTag) {
    outCovBias    = 0.0f;
    outCloudyBias = 0.0f;
    outTag        = "LS";
    if (!g_Cfg.enableBiomeSkyBias || Tune::biomeSkyBiasStrength <= 0.01f) return;

    // West coast (SF / Whetstone)
    float sfX = 1.0f - SmoothStep((camPos.x - (-1550.0f)) / 500.0f);
    float sfY = SmoothStep((camPos.y - (-1650.0f)) / 500.0f);
    float sfW = sfX * sfY;

    // North-east desert (LV / Bone County)
    float lvX = SmoothStep((camPos.x - (-1150.0f)) / 500.0f);
    float lvY = SmoothStep((camPos.y - 500.0f) / 500.0f);
    float lvW = lvX * lvY;

    float s = Tune::biomeSkyBiasStrength;
    outCovBias    = (sfW * 0.16f - lvW * 0.20f) * s;
    outCloudyBias = (sfW * 0.18f - lvW * 0.16f) * s;

    if (sfW > 0.45f)      outTag = "SF";
    else if (lvW > 0.45f) outTag = "LV";
}

// Azimuthal marine/desert coverage bias
static float ComputeSpatialMarineFactor(float wx, float wy) {
    if (!g_Cfg.enableBiomeSkyBias || Tune::biomeSkyBiasStrength <= 0.01f) return 0.0f;

    float sfX = 1.0f - SmoothStep((wx - (-1850.0f)) / 650.0f);
    float sfY = SmoothStep((wy - (-2200.0f)) / 600.0f);
    float marineW = sfX * sfY;

    float lvX = SmoothStep((wx - (-900.0f)) / 650.0f);
    float lvY = SmoothStep((wy - 650.0f) / 600.0f);
    float desertW = lvX * lvY;

    return (marineW * 0.24f - desertW * 0.22f) * Tune::biomeSkyBiasStrength;
}

// ============================================================================
// D3D9 TXD loader and modloader search
// ============================================================================
static bool FindFileRecursive(const char* dir, const char* targetFile, char* outPath, size_t outCap, int maxDepth) {
    if (maxDepth < 0 || !dir || dir[0] == '\0') return false;

    char pattern[MAX_PATH] = {};
    std::snprintf(pattern, sizeof(pattern), "%s\\*", dir);

    WIN32_FIND_DATAA fd{};
    HANDLE hFind = FindFirstFileA(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE) return false;

    bool found = false;
    do {
        if (fd.cFileName[0] == '.' && (fd.cFileName[1] == '\0' || (fd.cFileName[1] == '.' && fd.cFileName[2] == '\0')))
            continue;

        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (maxDepth > 0) {
                char subDir[MAX_PATH] = {};
                std::snprintf(subDir, sizeof(subDir), "%s\\%s", dir, fd.cFileName);
                if (FindFileRecursive(subDir, targetFile, outPath, outCap, maxDepth - 1)) {
                    found = true;
                    break;
                }
            }
        } else if (StrEqIgnoreCase(fd.cFileName, targetFile)) {
            std::snprintf(outPath, outCap, "%s\\%s", dir, fd.cFileName);
            found = true;
            break;
        }
    } while (FindNextFileA(hFind, &fd));

    FindClose(hFind);
    return found;
}

static IDirect3DTexture9* CreateD3D9TexFromNativeChunk(IDirect3DDevice9* dev, const uint8_t* data, size_t size,
                                                       char* outName, size_t outNameCap, uint32_t* outUploadedMips = nullptr) {
    if (!dev || size < 92) return nullptr;
    uint32_t platformId = *reinterpret_cast<const uint32_t*>(data);
    if (platformId != 9u) return nullptr; // PC D3D9 native texture chunk

    char nameBuf[33] = {};
    std::memcpy(nameBuf, data + 8, 32);
    nameBuf[32] = '\0';
    if (outName && outNameCap > 0) {
        std::snprintf(outName, outNameCap, "%s", nameBuf);
    }

    uint32_t d3dFmtVal = *reinterpret_cast<const uint32_t*>(data + 76);
    uint16_t width     = *reinterpret_cast<const uint16_t*>(data + 80);
    uint16_t height    = *reinterpret_cast<const uint16_t*>(data + 82);
    uint8_t  bpp       = data[84];
    uint8_t  numLevels = data[85];

    if (width < 4 || height < 4 || width > 2048 || height > 2048) return nullptr;

    D3DFORMAT fmt = static_cast<D3DFORMAT>(d3dFmtVal);
    bool isDxt = (fmt == D3DFMT_DXT1 || fmt == D3DFMT_DXT3 || fmt == D3DFMT_DXT5);
    bool is32  = (!isDxt && bpp == 32 && (fmt == D3DFMT_A8R8G8B8 || fmt == D3DFMT_X8R8G8B8 || d3dFmtVal == 21));
    if (!isDxt && !is32) return nullptr;
    if (is32) fmt = D3DFMT_A8R8G8B8;

    uint32_t maxPossibleLevels = 1;
    for (uint32_t tw = width, th = height; (tw > 1u || th > 1u) && maxPossibleLevels < 12u; ) {
        tw = (tw > 1u) ? (tw >> 1) : 1u;
        th = (th > 1u) ? (th >> 1) : 1u;
        ++maxPossibleLevels;
    }
    uint32_t wantLevels = Tune::enableMipmaps ? static_cast<uint32_t>(numLevels) : 1u;
    if (wantLevels < 1u) wantLevels = 1u;
    if (wantLevels > maxPossibleLevels) wantLevels = maxPossibleLevels;

    uint32_t blockBytes = (fmt == D3DFMT_DXT1) ? 8u : 16u;
    uint32_t validLevels = 0;
    size_t scanPos = 88u;
    uint32_t lw = width, lh = height;
    while (validLevels < wantLevels && scanPos + 4u <= size) {
        uint32_t lvlSize  = *reinterpret_cast<const uint32_t*>(data + scanPos);
        uint32_t rowBytes = isDxt ? (((lw + 3u) / 4u) * blockBytes) : (lw * 4u);
        uint32_t rows     = isDxt ? ((lh + 3u) / 4u) : lh;
        if (lvlSize == 0u || scanPos + 4u + lvlSize > size || rowBytes * rows > lvlSize) break;
        scanPos += 4u + lvlSize;
        lw = (lw > 1u) ? (lw >> 1) : 1u;
        lh = (lh > 1u) ? (lh >> 1) : 1u;
        ++validLevels;
    }
    if (validLevels == 0u) return nullptr;

    IDirect3DTexture9* tex = nullptr;
    if (FAILED(dev->CreateTexture(width, height, validLevels, 0, fmt, D3DPOOL_MANAGED, &tex, nullptr)) || !tex) {
        return nullptr;
    }

    bool allOk = true;
    size_t copyPos = 88u;
    lw = width;
    lh = height;
    for (uint32_t lvl = 0; lvl < validLevels; ++lvl) {
        uint32_t lvlSize      = *reinterpret_cast<const uint32_t*>(data + copyPos);
        const uint8_t* pixels = data + copyPos + 4u;
        uint32_t rowBytes     = isDxt ? (((lw + 3u) / 4u) * blockBytes) : (lw * 4u);
        uint32_t rows         = isDxt ? ((lh + 3u) / 4u) : lh;

        D3DLOCKED_RECT lr{};
        if (SUCCEEDED(tex->LockRect(lvl, &lr, nullptr, 0))) {
            uint8_t* dst = reinterpret_cast<uint8_t*>(lr.pBits);
            for (uint32_t row = 0; row < rows; ++row) {
                std::memcpy(dst + row * static_cast<uint32_t>(lr.Pitch), pixels + row * rowBytes, rowBytes);
            }
            tex->UnlockRect(lvl);
        } else {
            allOk = false;
            break;
        }
        copyPos += 4u + lvlSize;
        lw = (lw > 1u) ? (lw >> 1) : 1u;
        lh = (lh > 1u) ? (lh >> 1) : 1u;
    }

    if (allOk) {
        if (outUploadedMips) *outUploadedMips = validLevels;
        return tex;
    }

    tex->Release();
    return nullptr;
}

static bool LoadTexturesFromTxdFile(IDirect3DDevice9* dev, const char* path,
                                    IDirect3DTexture9** outCloudTexs, int* outCloudTexNums, int& outCloudTexCount,
                                    IDirect3DTexture9*& outHilit) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;

    std::fseek(f, 0, SEEK_END);
    long fsize = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (fsize < 32 || fsize > 32 * 1024 * 1024) {
        std::fclose(f);
        return false;
    }

    std::vector<uint8_t> buf(static_cast<size_t>(fsize));
    size_t readLen = std::fread(buf.data(), 1, buf.size(), f);
    std::fclose(f);

    if (readLen < 24) return false;

    uint32_t rootType = *reinterpret_cast<const uint32_t*>(buf.data() + 0);
    uint32_t rootSize = *reinterpret_cast<const uint32_t*>(buf.data() + 4);
    if (rootType != 0x16u || 12u + rootSize > readLen) return false;

    size_t pos = 12;
    size_t end = 12 + rootSize;
    while (pos + 12 <= end) {
        uint32_t ctype = *reinterpret_cast<const uint32_t*>(buf.data() + pos + 0);
        uint32_t csize = *reinterpret_cast<const uint32_t*>(buf.data() + pos + 4);
        if (pos + 12 + csize > end) break;

        if (ctype == 0x15u && csize >= 12) {
            size_t innerPos = pos + 12;
            uint32_t stType = *reinterpret_cast<const uint32_t*>(buf.data() + innerPos + 0);
            uint32_t stSize = *reinterpret_cast<const uint32_t*>(buf.data() + innerPos + 4);
            if (stType == 0x01u && innerPos + 12 + stSize <= pos + 12 + csize) {
                char texName[36] = {};
                uint32_t mips = 0;
                IDirect3DTexture9* tex = CreateD3D9TexFromNativeChunk(dev, buf.data() + innerPos + 12, stSize, texName, sizeof(texName), &mips);
                if (tex) {
                    if (!outHilit && StrEqIgnoreCase(texName, "cloudhilit")) {
                        outHilit = tex;
                        DbgLog("  [TXD] Loaded highlight texture \"%s\" (%u mip%s)", texName, mips, mips == 1u ? "" : "s");
                    } else {
                        int parsedNum = -1;
                        if (IsCloudMaskedTexName(texName, &parsedNum) && outCloudTexCount < kMaxCloudTextures) {
                            outCloudTexs[outCloudTexCount] = tex;
                            if (outCloudTexNums) outCloudTexNums[outCloudTexCount] = parsedNum;
                            ++outCloudTexCount;
                            DbgLog("  [TXD] Loaded cloud texture #%d: \"%s\" (idx=%d, %u mip%s)",
                                   outCloudTexCount, texName, parsedNum, mips, mips == 1u ? "" : "s");
                        } else {
                            tex->Release();
                        }
                    }
                }
            }
        }
        pos += 12 + csize;
    }

    return (outCloudTexCount > 0);
}

// Manual D3D9 state save/restore
struct SavedD3DState {
    IDirect3DVertexShader9*      vs       = nullptr;
    IDirect3DPixelShader9*       ps       = nullptr;
    IDirect3DVertexDeclaration9* vdecl    = nullptr;
    IDirect3DVertexBuffer9*      vb0      = nullptr;
    IDirect3DIndexBuffer9*       ib       = nullptr;
    IDirect3DBaseTexture9*       tex0     = nullptr;
    IDirect3DBaseTexture9*       tex1     = nullptr;
    UINT                         vbOffset = 0;
    UINT                         vbStride = 0;
    DWORD                        fvf      = 0;
    bool                         hasVdecl = false;
    bool                         hasFvf   = false;
    bool                         hasWorld = false;
    bool                         hasProj  = false;
    D3DMATRIX                    world{};
    D3DMATRIX                    proj{};

    static constexpr int kNumRS    = 17;
    static constexpr int kNumSamp0 = 5;
    static constexpr int kNumTss0  = 6;
    DWORD rsVal[kNumRS]       = {};
    DWORD samp0Val[kNumSamp0] = {};
    DWORD tss0Val[kNumTss0]   = {};
    DWORD tss1ColorOp         = 0;
    DWORD tss1AlphaOp         = 0;

    static const D3DRENDERSTATETYPE* RSList() {
        static const D3DRENDERSTATETYPE list[kNumRS] = {
            D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_ZFUNC, D3DRS_LIGHTING,
            D3DRS_CULLMODE, D3DRS_FOGENABLE, D3DRS_ALPHATESTENABLE, D3DRS_SCISSORTESTENABLE,
            D3DRS_ALPHABLENDENABLE, D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_TEXTUREFACTOR,
            D3DRS_POINTSPRITEENABLE, D3DRS_POINTSCALEENABLE,
            D3DRS_POINTSIZE_MIN, D3DRS_POINTSIZE_MAX, D3DRS_POINTSIZE
        };
        return list;
    }
    static const D3DSAMPLERSTATETYPE* Samp0List() {
        static const D3DSAMPLERSTATETYPE list[kNumSamp0] = {
            D3DSAMP_MINFILTER, D3DSAMP_MAGFILTER, D3DSAMP_MIPFILTER,
            D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV
        };
        return list;
    }
    static const D3DTEXTURESTAGESTATETYPE* Tss0List() {
        static const D3DTEXTURESTAGESTATETYPE list[kNumTss0] = {
            D3DTSS_COLOROP, D3DTSS_COLORARG1, D3DTSS_COLORARG2,
            D3DTSS_ALPHAOP, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2
        };
        return list;
    }

    void Save(IDirect3DDevice9* dev, bool saveProj) {
        const D3DRENDERSTATETYPE*       kRS    = RSList();
        const D3DSAMPLERSTATETYPE*      kSamp0 = Samp0List();
        const D3DTEXTURESTAGESTATETYPE* kTss0  = Tss0List();
        dev->GetVertexShader(&vs);
        dev->GetPixelShader(&ps);
        hasVdecl = SUCCEEDED(dev->GetVertexDeclaration(&vdecl)) && (vdecl != nullptr);
        hasFvf   = SUCCEEDED(dev->GetFVF(&fvf));
        dev->GetStreamSource(0, &vb0, &vbOffset, &vbStride);
        dev->GetIndices(&ib);
        dev->GetTexture(0, &tex0);
        dev->GetTexture(1, &tex1);
        hasWorld = SUCCEEDED(dev->GetTransform(D3DTS_WORLD, &world));
        if (saveProj) {
            hasProj = SUCCEEDED(dev->GetTransform(D3DTS_PROJECTION, &proj));
        }
        for (int i = 0; i < kNumRS; ++i)    dev->GetRenderState(kRS[i], &rsVal[i]);
        for (int i = 0; i < kNumSamp0; ++i) dev->GetSamplerState(0, kSamp0[i], &samp0Val[i]);
        for (int i = 0; i < kNumTss0; ++i)  dev->GetTextureStageState(0, kTss0[i], &tss0Val[i]);
        dev->GetTextureStageState(1, D3DTSS_COLOROP, &tss1ColorOp);
        dev->GetTextureStageState(1, D3DTSS_ALPHAOP, &tss1AlphaOp);
    }

    void Restore(IDirect3DDevice9* dev) {
        const D3DRENDERSTATETYPE*       kRS    = RSList();
        const D3DSAMPLERSTATETYPE*      kSamp0 = Samp0List();
        const D3DTEXTURESTAGESTATETYPE* kTss0  = Tss0List();
        for (int i = 0; i < kNumRS; ++i)    dev->SetRenderState(kRS[i], rsVal[i]);
        for (int i = 0; i < kNumSamp0; ++i) dev->SetSamplerState(0, kSamp0[i], samp0Val[i]);
        for (int i = 0; i < kNumTss0; ++i)  dev->SetTextureStageState(0, kTss0[i], tss0Val[i]);
        dev->SetTextureStageState(1, D3DTSS_COLOROP, tss1ColorOp);
        dev->SetTextureStageState(1, D3DTSS_ALPHAOP, tss1AlphaOp);

        if (hasWorld) dev->SetTransform(D3DTS_WORLD, &world);
        if (hasProj)  dev->SetTransform(D3DTS_PROJECTION, &proj);

        dev->SetTexture(0, tex0);
        dev->SetTexture(1, tex1);
        dev->SetStreamSource(0, vb0, vbOffset, vbStride);
        dev->SetIndices(ib);
        if (hasVdecl)    dev->SetVertexDeclaration(vdecl);
        else if (hasFvf) dev->SetFVF(fvf);
        dev->SetVertexShader(vs);
        dev->SetPixelShader(ps);

        if (vs)    { vs->Release();    vs    = nullptr; }
        if (ps)    { ps->Release();    ps    = nullptr; }
        if (vdecl) { vdecl->Release(); vdecl = nullptr; }
        if (vb0)   { vb0->Release();   vb0   = nullptr; }
        if (ib)    { ib->Release();    ib    = nullptr; }
        if (tex0)  { tex0->Release();  tex0  = nullptr; }
        if (tex1)  { tex1->Release();  tex1  = nullptr; }
    }
};

// ============================================================================
// Quad and mesh emitters
// ============================================================================
static uint32_t NextRng(uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return s;
}
static float Rand01(uint32_t& s) {
    return static_cast<float>((NextRng(s) >> 8) & 0x00FFFFFFu) / 16777216.0f;
}
static float RandRange(uint32_t& s, float lo, float hi) {
    return lo + Rand01(s) * (hi - lo);
}

static D3DCOLOR MakeColorRGB(uint8_t a, float r, float g, float b) {
    return D3DCOLOR_ARGB(a,
                         static_cast<uint8_t>(Clamp(r, 0.0f, 255.0f)),
                         static_cast<uint8_t>(Clamp(g, 0.0f, 255.0f)),
                         static_cast<uint8_t>(Clamp(b, 0.0f, 255.0f)));
}

// Dome tangent quad
static bool EmitDomeTangentQuad3D(CloudVertex3D* outVerts, int& vCount, int maxVerts,
                                  const RwV3d& camPos, float az, float elevRad,
                                  float hw3d, float hh3d, float localRotRad, bool flipU,
                                  uint8_t alpha,
                                  float topR, float topG, float topB,
                                  float botR, float botG, float botB,
                                  const RwV3d& lightDir3D, float sunSideAmt,
                                  float sunTintR, float sunTintG, float sunTintB) {
    if (vCount + 6 > maxVerts) return false;

    float cosA = std::cos(az),      sinA = std::sin(az);
    float cosE = std::cos(elevRad), sinE = std::sin(elevRad);

    RwV3d center = {
        camPos.x + cosA * cosE * kDomeRadius,
        camPos.y + sinA * cosE * kDomeRadius,
        camPos.z + sinE * kDomeRadius
    };

    RwV3d tanR = { -sinA, cosA, 0.0f };
    RwV3d tanU = { -cosA * sinE, -sinA * sinE, cosE };

    float cR = std::cos(localRotRad), sR = std::sin(localRotRad);
    RwV3d axisR = {
        (tanR.x * cR + tanU.x * sR) * hw3d,
        (tanR.y * cR + tanU.y * sR) * hw3d,
        (tanR.z * cR + tanU.z * sR) * hw3d
    };
    RwV3d axisU = {
        (tanU.x * cR - tanR.x * sR) * hh3d,
        (tanU.y * cR - tanR.y * sR) * hh3d,
        (tanU.z * cR - tanR.z * sR) * hh3d
    };

    const float sxSign[4] = { -1.0f, -1.0f,  1.0f,  1.0f };
    const float sySign[4] = {  1.0f, -1.0f, -1.0f,  1.0f };
    const float u0        = flipU ? 1.0f : 0.0f;
    const float u1        = flipU ? 0.0f : 1.0f;
    const float u[4]      = { u0, u0, u1, u1 };
    const float v[4]      = { 0.0f, 1.0f, 1.0f, 0.0f };

    CloudVertex3D q[4];
    for (int k = 0; k < 4; ++k) {
        float ox = axisR.x * sxSign[k] + axisU.x * sySign[k];
        float oy = axisR.y * sxSign[k] + axisU.y * sySign[k];
        float oz = axisR.z * sxSign[k] + axisU.z * sySign[k];

        bool isTop = (sySign[k] > 0.0f);
        float cr = isTop ? topR : botR;
        float cg = isTop ? topG : botG;
        float cb = isTop ? topB : botB;

        if (sunSideAmt > 0.005f) {
            float invL   = 1.0f / std::sqrt(ox * ox + oy * oy + oz * oz + 1e-4f);
            float dotSun = (ox * lightDir3D.x + oy * lightDir3D.y + oz * lightDir3D.z) * invL;
            if (dotSun > 0.0f) {
                float w = Clamp(dotSun * sunSideAmt, 0.0f, 0.65f);
                cr = Lerp(cr, sunTintR, w);
                cg = Lerp(cg, sunTintG, w);
                cb = Lerp(cb, sunTintB, w);
            }
        }

        q[k] = { center.x + ox, center.y + oy, center.z + oz, MakeColorRGB(alpha, cr, cg, cb), u[k], v[k] };
    }

    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    for (int k = 0; k < 6; ++k) {
        outVerts[vCount++] = q[idx[k]];
    }
    return true;
}

static bool CacheDomeTangentQuad3D(DomeQuadCache* cache, int& qCount, int maxQuads, uint8_t texIdx,
                                   const RwV3d& camPos, float az, float elevRad,
                                   float hw3d, float hh3d, float localRotRad, bool flipU,
                                   uint8_t alpha,
                                   float topR, float topG, float topB,
                                   float botR, float botG, float botB,
                                   const RwV3d& lightDir3D, float sunSideAmt,
                                   float sunTintR, float sunTintG, float sunTintB,
                                   uint8_t tier = 1u) {
    if (qCount >= maxQuads) return false;
    CloudVertex3D tmp[6];
    int tv = 0;
    if (!EmitDomeTangentQuad3D(tmp, tv, 6, camPos, az, elevRad, hw3d, hh3d, localRotRad, flipU,
                               alpha, topR, topG, topB, botR, botG, botB,
                               lightDir3D, sunSideAmt, sunTintR, sunTintG, sunTintB)) {
        return false;
    }
    DomeQuadCache& dst = cache[qCount++];
    dst.q[0]   = tmp[0];
    dst.q[1]   = tmp[1];
    dst.q[2]   = tmp[2];
    dst.q[3]   = tmp[5];
    dst.texIdx = texIdx;
    dst.tier   = tier;
    return true;
}

// Draw tier-major (base, mid, crown), then by texture
static void StreamDrawDomeCache3D(IDirect3DDevice9* dev, IDirect3DTexture9* const* texs, int texCount,
                                  const DomeQuadCache* cache, int qCount) {
    if (qCount <= 0 || texCount <= 0) return;
    constexpr int kMaxVerts = kStreamMaxQuads * 6;
    static const int qIdx[6] = { 0, 1, 2, 0, 2, 3 };

    for (uint8_t tier = 0; tier < 3u; ++tier) {
        for (int t = 0; t < texCount; ++t) {
            if (!texs[t]) continue;
            int vCount = 0;
            bool texBound = false;

            for (int q = 0; q < qCount; ++q) {
                if (cache[q].tier != tier || cache[q].texIdx != static_cast<uint8_t>(t)) continue;
                if (vCount + 6 > kMaxVerts) {
                    if (!texBound) { dev->SetTexture(0, texs[t]); texBound = true; }
                    dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(vCount / 3), g_StreamBuf, sizeof(CloudVertex3D));
                    vCount = 0;
                }
                for (int k = 0; k < 6; ++k) {
                    g_StreamBuf[vCount++] = cache[q].q[qIdx[k]];
                }
            }
            if (vCount >= 3) {
                if (!texBound) dev->SetTexture(0, texs[t]);
                dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(vCount / 3), g_StreamBuf, sizeof(CloudVertex3D));
            }
        }
    }
}

static void EmitHorizontalDeckQuad3D(CloudVertex3D* outVerts, int& vCount, int maxVerts,
                                     float wx, float wy, float wz,
                                     float halfW, float halfH, float rotRad, bool flipU,
                                     D3DCOLOR color,
                                     float sunDirX = 0.0f, float sunDirY = 0.0f, float dirShadeAmt = 0.0f) {
    if (vCount + 6 > maxVerts) return;
    float c = std::cos(rotRad), s = std::sin(rotRad);

    const float lx[4] = { -1.0f, -1.0f,  1.0f,  1.0f };
    const float ly[4] = { -1.0f,  1.0f,  1.0f, -1.0f };
    const float u0    = flipU ? 1.0f : 0.0f;
    const float u1    = flipU ? 0.0f : 1.0f;
    const float u[4]  = { u0, u0, u1, u1 };
    const float v[4]  = { 0.0f, 1.0f, 1.0f, 0.0f };

    uint8_t baseA = static_cast<uint8_t>((color >> 24) & 0xFFu);
    float   baseR = static_cast<float>((color >> 16) & 0xFFu);
    float   baseG = static_cast<float>((color >>  8) & 0xFFu);
    float   baseB = static_cast<float>( color        & 0xFFu);

    CloudVertex3D q[4];
    for (int k = 0; k < 4; ++k) {
        float ax = lx[k] * halfW;
        float ay = ly[k] * halfH;
        float rx = ax * c - ay * s;
        float ry = ax * s + ay * c;

        D3DCOLOR vc = color;
        if (dirShadeAmt > 0.005f) {
            float invLen = 1.0f / std::sqrt(rx * rx + ry * ry + 1e-4f);
            float dotSun = (rx * sunDirX + ry * sunDirY) * invLen; // -1 (lee) .. +1 (sun-facing)
            float mulR = 1.0f + dotSun * dirShadeAmt * 0.24f;
            float mulG = 1.0f + dotSun * dirShadeAmt * 0.21f;
            float mulB = 1.0f + dotSun * dirShadeAmt * 0.14f;
            vc = MakeColorRGB(baseA, baseR * mulR, baseG * mulG, baseB * mulB);
        }
        q[k] = { wx + rx, wy + ry, wz, vc, u[k], v[k] };
    }

    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    for (int k = 0; k < 6; ++k) {
        outVerts[vCount++] = q[idx[k]];
    }
}

// Draw deck cells tier-major with directional sun shading
static void StreamDrawCellCache(IDirect3DDevice9* dev, IDirect3DTexture9* const* texs, int texCount,
                                const DeckCellCache* cells, int cellCount,
                                float sunDirX = 0.0f, float sunDirY = 0.0f, float dirShadeAmt = 0.0f) {
    if (cellCount <= 0 || texCount <= 0) return;
    constexpr int kMaxVerts = kStreamMaxQuads * 6;

    for (int pass = 0; pass < 3; ++pass) {
        const uint8_t reqFlag = (pass == 0) ? 1u : ((pass == 1) ? 2u : 8u);
        for (int t = 0; t < texCount; ++t) {
            if (!texs[t]) continue;
            int vCount = 0;
            bool texBound = false;

            auto flush = [&]() {
                if (vCount >= 3) {
                    if (!texBound) {
                        dev->SetTexture(0, texs[t]);
                        texBound = true;
                    }
                    dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(vCount / 3), g_StreamBuf, sizeof(CloudVertex3D));
                    vCount = 0;
                }
            };

            for (int i = 0; i < cellCount; ++i) {
                const DeckCellCache& c = cells[i];
                if ((c.flags & reqFlag) == 0) continue;
                bool flipU = (c.flags & 4u) != 0;
                float dAmt = ((c.flags & 16u) != 0) ? dirShadeAmt : 0.0f;

                if (pass == 0 && c.tex0 == static_cast<uint8_t>(t)) {
                    if (vCount + 6 > kMaxVerts) flush();
                    EmitHorizontalDeckQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                             c.wx, c.wy, c.wzBase,
                                             c.rBase, c.rBase * 0.92f, c.rot, flipU, c.cBase,
                                             sunDirX, sunDirY, dAmt * 0.55f);
                } else if (pass == 1 && c.tex1 == static_cast<uint8_t>(t)) {
                    if (vCount + 6 > kMaxVerts) flush();
                    EmitHorizontalDeckQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                             c.wx + c.topOffX, c.wy + c.topOffY, c.wzTop,
                                             c.rTop, c.rTop * 0.87f, c.rot + 0.7f, !flipU, c.cTop,
                                             sunDirX, sunDirY, dAmt);
                } else if (pass == 2 && c.tex2 == static_cast<uint8_t>(t)) {
                    if (vCount + 6 > kMaxVerts) flush();
                    EmitHorizontalDeckQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                             c.wx + c.capOffX, c.wy + c.capOffY, c.wzCap,
                                             c.rCap, c.rCap * 0.84f, c.rot + 1.45f, flipU, c.cCap,
                                             sunDirX, sunDirY, dAmt * 1.15f);
                }
            }
            flush();
        }
    }
}

// Draw cirrus quads grouped by texture
static void StreamDrawCirrusCache(IDirect3DDevice9* dev, IDirect3DTexture9* const* texs, int texCount,
                                  const CirrusQuadCache* quads, int qCount,
                                  float dirX = 0.0f, float dirY = 0.0f, float dirShadeAmt = 0.0f) {
    if (qCount <= 0 || texCount <= 0) return;
    constexpr int kMaxVerts = kStreamMaxQuads * 6;

    for (int t = 0; t < texCount; ++t) {
        if (!texs[t]) continue;
        int vCount = 0;
        bool texBound = false;

        auto flush = [&]() {
            if (vCount >= 3) {
                if (!texBound) {
                    dev->SetTexture(0, texs[t]);
                    texBound = true;
                }
                dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(vCount / 3), g_StreamBuf, sizeof(CloudVertex3D));
                vCount = 0;
            }
        };

        for (int i = 0; i < qCount; ++i) {
            const CirrusQuadCache& cq = quads[i];
            if (cq.texIdx != static_cast<uint8_t>(t)) continue;
            if (vCount + 6 > kMaxVerts) flush();
            EmitHorizontalDeckQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                     cq.wx, cq.wy, cq.wz,
                                     cq.halfW, cq.halfH, cq.rot, cq.flipU != 0, cq.color,
                                     dirX, dirY, dirShadeAmt);
        }
        flush();
    }
}

// World-locked vertical quad
static void EmitVerticalWorldQuad3D(CloudVertex3D* outVerts, int& vCount, int maxVerts,
                                    float wx, float wy, float wz,
                                    float halfW, float halfH, float yawRad, bool flipU,
                                    D3DCOLOR colTop, D3DCOLOR colBot) {
    if (vCount + 6 > maxVerts) return;
    float cx = std::cos(yawRad) * halfW;
    float sy = std::sin(yawRad) * halfW;
    float u0 = flipU ? 1.0f : 0.0f;
    float u1 = flipU ? 0.0f : 1.0f;

    CloudVertex3D q[4] = {
        { wx - cx, wy - sy, wz + halfH, colTop, u0, 0.0f },
        { wx - cx, wy - sy, wz - halfH, colBot, u0, 1.0f },
        { wx + cx, wy + sy, wz - halfH, colBot, u1, 1.0f },
        { wx + cx, wy + sy, wz + halfH, colTop, u1, 0.0f }
    };
    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    for (int k = 0; k < 6; ++k) {
        outVerts[vCount++] = q[idx[k]];
    }
}

// Draw crossed-plane cloud volumes
static void StreamDrawWorldVolumes(IDirect3DDevice9* dev, IDirect3DTexture9* const* texs, int texCount,
                                   const WorldVolMound* mounds, int moundCount, const RwV3d& camPos) {
    if (moundCount <= 0 || texCount <= 0) return;
    constexpr int kMaxVerts = kStreamMaxQuads * 6;

    for (int t = 0; t < texCount; ++t) {
        if (!texs[t]) continue;
        int vCount = 0;
        bool texBound = false;

        auto flush = [&]() {
            if (vCount >= 3) {
                if (!texBound) {
                    dev->SetTexture(0, texs[t]);
                    texBound = true;
                }
                dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(vCount / 3), g_StreamBuf, sizeof(CloudVertex3D));
                vCount = 0;
            }
        };

        for (int i = 0; i < moundCount; ++i) {
            const WorldVolMound& m = mounds[i];
            float vx = m.wx - camPos.x;
            float vy = m.wy - camPos.y;
            float vz = m.wz - camPos.z;
            float invLen = 1.0f / std::sqrt(vx * vx + vy * vy + vz * vz + 1e-4f);
            vx *= invLen; vy *= invLen; vz *= invLen;

            // Horizontal base and crown planes
            if (m.texH == static_cast<uint8_t>(t)) {
                float hGrazing = SmoothStep((std::fabs(vz) - 0.12f) / 0.42f);
                if (hGrazing > 0.02f) {
                    uint8_t aBase = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(static_cast<float>(m.alpha) * hGrazing * 0.78f)), 0, 175));
                    uint8_t aTop  = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(static_cast<float>(m.alpha) * hGrazing * 0.82f)), 0, 185));
                    if (aBase > 2) {
                        if (vCount + 6 > kMaxVerts) flush();
                        EmitHorizontalDeckQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                                 m.wx, m.wy, m.wz - m.halfH * 0.35f,
                                                 m.rHoriz, m.rHoriz * 0.92f, m.rot, m.flipU != 0,
                                                 MakeColorRGB(aBase, m.botR, m.botG, m.botB));
                    }
                    if (aTop > 2) {
                        if (vCount + 6 > kMaxVerts) flush();
                        EmitHorizontalDeckQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                                 m.wx, m.wy, m.wz + m.halfH * 0.35f,
                                                 m.rHoriz * 0.80f, m.rHoriz * 0.74f, m.rot + 0.9f, m.flipU == 0,
                                                 MakeColorRGB(aTop, m.topR, m.topG, m.topB));
                    }
                }
            }

            // Vertical plane A
            if (m.texV0 == static_cast<uint8_t>(t)) {
                float dotN = std::fabs(-std::sin(m.rot) * vx + std::cos(m.rot) * vy);
                float vGrazing = SmoothStep((dotN - 0.18f) / 0.56f);
                if (vGrazing > 0.02f) {
                    uint8_t av = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(static_cast<float>(m.alpha) * vGrazing * 0.80f)), 0, 180));
                    if (av > 2) {
                        if (vCount + 6 > kMaxVerts) flush();
                        EmitVerticalWorldQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                                m.wx, m.wy, m.wz, m.rHoriz * 0.88f, m.halfH, m.rot, m.flipU != 0,
                                                MakeColorRGB(av, m.topR, m.topG, m.topB),
                                                MakeColorRGB(av, m.botR, m.botG, m.botB));
                    }
                }
            }

            // Vertical plane B (orthogonal)
            if (m.texV1 == static_cast<uint8_t>(t)) {
                float rotB = m.rot + PI * 0.5f;
                float dotN = std::fabs(-std::sin(rotB) * vx + std::cos(rotB) * vy);
                float vGrazing = SmoothStep((dotN - 0.18f) / 0.56f);
                if (vGrazing > 0.02f) {
                    uint8_t av = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(static_cast<float>(m.alpha) * vGrazing * 0.80f)), 0, 180));
                    if (av > 2) {
                        if (vCount + 6 > kMaxVerts) flush();
                        EmitVerticalWorldQuad3D(g_StreamBuf, vCount, kMaxVerts,
                                                m.wx, m.wy, m.wz, m.rHoriz * 0.82f, m.halfH * 0.96f, rotB, m.flipU == 0,
                                                MakeColorRGB(av, m.topR, m.topG, m.topB),
                                                MakeColorRGB(av, m.botR, m.botG, m.botB));
                    }
                }
            }
        }
        flush();
    }
}

// Screen-space tapered ribbon segment
static void EmitRibbonSegment2D(MistVertex* outVerts, int& vCount, int maxVerts,
                                float x0, float y0, float w0, D3DCOLOR c0,
                                float x1, float y1, float w1, D3DCOLOR c1) {
    if (vCount + 6 > maxVerts) return;
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float nx = -dy / len;
    float ny =  dx / len;

    MistVertex aL = { x0 - nx * w0 - 0.5f, y0 - ny * w0 - 0.5f, 0.0f, 1.0f, c0 };
    MistVertex aR = { x0 + nx * w0 - 0.5f, y0 + ny * w0 - 0.5f, 0.0f, 1.0f, c0 };
    MistVertex bL = { x1 - nx * w1 - 0.5f, y1 - ny * w1 - 0.5f, 0.0f, 1.0f, c1 };
    MistVertex bR = { x1 + nx * w1 - 0.5f, y1 + ny * w1 - 0.5f, 0.0f, 1.0f, c1 };

    outVerts[vCount++] = aL; outVerts[vCount++] = bL; outVerts[vCount++] = bR;
    outVerts[vCount++] = aL; outVerts[vCount++] = bR; outVerts[vCount++] = aR;
}

// ============================================================================
// Procedural Milky Way
// ============================================================================
struct MwSample {
    float centerOff; // radians the band centre line wanders off the perfect great circle
    float sigma;     // radians, Gaussian width of the band at this longitude
    float bright;    // 0..~1.9 relative surface brightness
    float core;      // 0..1 closeness to the brighter, warmer, wider galactic core
    float dust;      // 0..1 dark-lane strength
    float riftOff;   // radians the dust lane sits off the band centre line
};

// Static Milky Way buffers (rotated via D3DTS_WORLD, faded via TFACTOR)
static SkyGradVertex3D g_MwHaloVerts[kMwAlong * kMwAcross];     // Layer 1: wide halo (additive)
static SkyGradVertex3D g_MwKnotVerts[kMwAlong * kMwAcross];     // Layer 2: core knots (additive)
static SkyGradVertex3D g_MwRiftVerts[kMwAlong * kMwAcross];     // Layer 3: dust rift (alpha-blended)
static uint16_t        g_MwIdx[kMwAlong * (kMwAcross - 1) * 6]; // Shared index buffer (upper hemisphere)
static int             g_MwIdxCount    = 0;
static SkyGradVertex3D g_MwFineVerts[kMaxMwFineDust];           // 1.0px point stars
static SkyGradVertex3D g_MwMidVerts[kMaxMwMidDust];             // 1.6px point stars
static int             g_MwFineCount   = 0;
static int             g_MwMidCount    = 0;
static bool            g_MwBuilt       = false;

static constexpr float kMwPoleAzRad = 0.90f;                  // azimuth of the band's pole in the local frame
static constexpr float kMwPoleElRad = 32.0f * (PI / 180.0f);  // band peaks at 90 - 32 = 58 degrees elevation
static constexpr float kMwCoreTheta = 1.15f;                  // longitude of the bright core (always on the upper half)
static constexpr float kMwXMax      = 4.4f;                   // cross-section half extent in sigmas

// Periodic 1D value noise
static float MwNoise1D(float x, int period, uint32_t salt) {
    float fx = std::floor(x);
    float t  = x - fx;
    int   i0 = (static_cast<int>(fx) % period + period) % period;
    int   i1 = (i0 + 1) % period;
    float a  = Hash01(HashGridCell(i0, 7, salt));
    float b  = Hash01(HashGridCell(i1, 7, salt));
    return Lerp(a, b, SmoothStep(t));
}

// 2D value noise (periodic in x)
static float MwNoise2D(float x, float y, int periodX, uint32_t salt) {
    float fy = std::floor(y);
    float ty = SmoothStep(y - fy);
    int   iy = static_cast<int>(fy);
    float fx = std::floor(x);
    float tx = SmoothStep(x - fx);
    int   x0 = (static_cast<int>(fx) % periodX + periodX) % periodX;
    int   x1 = (x0 + 1) % periodX;
    float a  = Hash01(HashGridCell(x0, iy,     salt));
    float b  = Hash01(HashGridCell(x1, iy,     salt));
    float c  = Hash01(HashGridCell(x0, iy + 1, salt));
    float d  = Hash01(HashGridCell(x1, iy + 1, salt));
    return Lerp(Lerp(a, b, tx), Lerp(c, d, tx), ty);
}

static MwSample MwEvalAlong(float th) {
    const float twoPi = 2.0f * PI;
    float u = th / twoPi;
    MwSample s{};
    s.centerOff = 0.055f * std::sin(2.0f * th + 1.3f) + 0.030f * std::sin(5.0f * th + 0.4f) + 0.012f * std::sin(11.0f * th);

    float dCore = std::fabs(std::fmod(th - kMwCoreTheta + 3.0f * PI, twoPi) - PI);
    s.core      = std::exp(-0.5f * (dCore / 0.50f) * (dCore / 0.50f));
    float dAnti = PI - dCore;
    float anti  = std::exp(-0.5f * (dAnti / 0.80f) * (dAnti / 0.80f));

    float n1 = MwNoise1D(u * 9.0f,  9,  11u);
    float n2 = MwNoise1D(u * 23.0f, 23, 29u);
    s.bright = (0.42f + 0.38f * n1 + 0.20f * n2) * (1.0f + 0.95f * s.core) * (1.0f - 0.30f * anti);
    s.sigma  = 0.115f * (0.78f + 0.44f * MwNoise1D(u * 6.0f, 6, 53u)) * (1.0f + 0.40f * s.core);

    float dn = 0.55f * MwNoise1D(u * 14.0f, 14, 71u) + 0.45f * MwNoise1D(u * 31.0f, 31, 97u);
    s.dust    = Clamp(SmoothStep((dn - 0.42f) / 0.35f) * (0.65f + 0.55f * s.core), 0.0f, 1.0f);
    s.riftOff = (MwNoise1D(u * 5.0f, 5, 131u) - 0.5f) * 0.70f * s.sigma;
    return s;
}

// Unit direction for band longitude th and latitude phi
static void MwDir(float th, float phi, float& ox, float& oy, float& oz) {
    float cEl = std::cos(kMwPoleElRad), sEl = std::sin(kMwPoleElRad);
    float cAz = std::cos(kMwPoleAzRad), sAz = std::sin(kMwPoleAzRad);
    float nx = cEl * cAz, ny = cEl * sAz, nz = sEl;                 // band pole
    float ux = sAz, uy = -cAz, uz = 0.0f;                           // horizontal axis (horizon crossing)
    float vx = -sEl * cAz, vy = -sEl * sAz, vz = cEl;               // upward axis (arch peak)
    float ct = std::cos(th), st = std::sin(th);
    float px = ct * ux + st * vx, py = ct * uy + st * vy, pz = ct * uz + st * vz;
    float cp = std::cos(phi), sp = std::sin(phi);
    float x = cp * px + sp * nx, y = cp * py + sp * ny, z = cp * pz + sp * nz;
    float len = std::sqrt(x * x + y * y + z * z);
    if (len < 1e-6f) len = 1.0f;
    ox = x / len; oy = y / len; oz = z / len;
}

// Horizon extinction fade
static float MwHorizonFade(float dz) {
    float elDeg = std::asin(Clamp(dz, -1.0f, 1.0f)) * (180.0f / PI);
    return SmoothStep((elDeg - 2.5f) / 14.0f);
}

static void BuildMilkyWayMesh() {
    if (g_MwBuilt) return;
    const float twoPi = 2.0f * PI;
    const float R     = kDomeRadius * 0.99f;
    float maxVis[kMwAlong * kMwAcross];

    for (int i = 0; i < kMwAlong; ++i) {
        float th = (static_cast<float>(i) / static_cast<float>(kMwAlong)) * twoPi;
        float u  = th / twoPi;
        MwSample ms = MwEvalAlong(th);
        for (int k = 0; k < kMwAcross; ++k) {
            float t    = (static_cast<float>(k) / static_cast<float>(kMwAcross - 1)) * 2.0f - 1.0f;
            float sgn  = (t < 0.0f) ? -1.0f : 1.0f;
            float x    = sgn * kMwXMax * std::pow(std::fabs(t), 1.55f); // dense near centre line & rift
            float phi  = x * ms.sigma;

            float dx, dy, dz;
            MwDir(th, phi + ms.centerOff, dx, dy, dz);
            float hf = MwHorizonFade(dz);

            float rx   = (phi - ms.riftOff) / (0.30f * ms.sigma);
            float riftG = std::exp(-0.5f * rx * rx);
            float rift  = ms.dust * 0.80f * riftG;

            // Layer 1: wide halo
            float haloCore = std::exp(-0.5f * (x / 1.35f) * (x / 1.35f));
            float haloWide = 0.28f * std::exp(-0.5f * (x / 2.65f) * (x / 2.65f));
            float haloEdge = 0.28f * std::exp(-0.5f * (kMwXMax / 2.65f) * (kMwXMax / 2.65f));
            float haloProf = (haloCore * (1.0f - 0.55f * rift) + haloWide * (1.0f - 0.25f * rift) - haloEdge) / (1.0f + 0.28f - haloEdge);
            if (haloProf < 0.0f) haloProf = 0.0f;
            float haloPatch = Clamp(0.62f + 0.45f * MwNoise2D(u * 13.0f, x * 0.7f + 5.0f, 13, 211u), 0.35f, 1.15f);
            float haloA = Clamp(ms.bright * haloProf * haloPatch * hf * 38.0f, 0.0f, 62.0f);

            // Layer 2: core knots
            float knotCore  = std::exp(-0.5f * (x / 0.82f) * (x / 0.82f));
            float knotNoise = MwNoise2D(u * 29.0f, x * 1.9f + 3.0f, 29, 307u) * 0.62f
                            + MwNoise2D(u * 59.0f, x * 3.4f + 9.0f, 59, 419u) * 0.38f;
            float knotClump = SmoothStep((knotNoise - 0.32f) / 0.46f);
            float knotProf  = knotCore * (1.0f - 0.88f * rift) * knotClump;
            float knotA     = Clamp(ms.bright * (0.75f + 0.85f * ms.core) * knotProf * hf * 54.0f, 0.0f, 88.0f);

            // Layer 3: dust rift
            float riftNoise = MwNoise2D(u * 23.0f, x * 2.4f + 1.5f, 23, 521u) * 0.65f
                            + MwNoise2D(u * 47.0f, x * 4.0f + 6.0f, 47, 613u) * 0.35f;
            float riftClump = SmoothStep((riftNoise - 0.26f) / 0.50f);
            float riftA     = Clamp(ms.dust * riftG * (0.45f + 0.55f * riftClump) * (0.65f + 0.50f * ms.core) * hf * 138.0f, 0.0f, 148.0f);

            float warmHalo = Clamp(ms.core * 0.65f, 0.0f, 1.0f);
            float warmKnot = Clamp(ms.core * 0.95f, 0.0f, 1.0f);

            int idx = i * kMwAcross + k;
            maxVis[idx] = (haloA > knotA) ? haloA : knotA;
            if (riftA > maxVis[idx]) maxVis[idx] = riftA;

            g_MwHaloVerts[idx] = {
                R * dx, R * dy, R * dz,
                D3DCOLOR_ARGB(static_cast<uint8_t>(haloA),
                              static_cast<uint8_t>(Lerp(172.0f, 238.0f, warmHalo)),
                              static_cast<uint8_t>(Lerp(196.0f, 224.0f, warmHalo)),
                              static_cast<uint8_t>(Lerp(255.0f, 206.0f, warmHalo)))
            };
            g_MwKnotVerts[idx] = {
                R * dx, R * dy, R * dz,
                D3DCOLOR_ARGB(static_cast<uint8_t>(knotA),
                              static_cast<uint8_t>(Lerp(206.0f, 255.0f, warmKnot)),
                              static_cast<uint8_t>(Lerp(218.0f, 234.0f, warmKnot)),
                              static_cast<uint8_t>(Lerp(255.0f, 192.0f, warmKnot)))
            };
            g_MwRiftVerts[idx] = {
                (R * 0.992f) * dx, (R * 0.992f) * dy, (R * 0.992f) * dz,
                D3DCOLOR_ARGB(static_cast<uint8_t>(riftA), 7, 10, 18)
            };
        }
    }

    // Index upper-hemisphere quads only
    g_MwIdxCount = 0;
    for (int i = 0; i < kMwAlong; ++i) {
        int i2 = (i + 1) % kMwAlong;
        for (int k = 0; k < kMwAcross - 1; ++k) {
            int v00 = i * kMwAcross + k,  v01 = i * kMwAcross + k + 1;
            int v10 = i2 * kMwAcross + k, v11 = i2 * kMwAcross + k + 1;
            if (maxVis[v00] < 0.5f && maxVis[v01] < 0.5f && maxVis[v10] < 0.5f && maxVis[v11] < 0.5f) continue;
            g_MwIdx[g_MwIdxCount++] = static_cast<uint16_t>(v00);
            g_MwIdx[g_MwIdxCount++] = static_cast<uint16_t>(v10);
            g_MwIdx[g_MwIdxCount++] = static_cast<uint16_t>(v11);
            g_MwIdx[g_MwIdxCount++] = static_cast<uint16_t>(v00);
            g_MwIdx[g_MwIdxCount++] = static_cast<uint16_t>(v11);
            g_MwIdx[g_MwIdxCount++] = static_cast<uint16_t>(v01);
        }
    }
    g_MwBuilt = true;
}

// Point stars (fine + mid)
static void BuildMilkyWayDustStars() {
    if (g_MwFineCount > 0) return;
    const float R = kDomeRadius * 0.985f;
    uint32_t dRng = 0x91E5A73Du;

    auto fillTier = [&](SkyGradVertex3D* outVerts, int maxPts, bool isMidTier) -> int {
        int made = 0;
        int maxTries = maxPts * 14;
        for (int tries = 0; tries < maxTries && made < maxPts; ++tries) {
            float th = RandRange(dRng, 0.0f, 2.0f * PI);
            MwSample ms = MwEvalAlong(th);
            if (Rand01(dRng) > Clamp(ms.bright / 1.32f, 0.10f, 1.0f)) continue;

            bool isCore = (Rand01(dRng) < (isMidTier ? 0.56f : 0.64f));
            float g1 = Clamp(Rand01(dRng), 1e-4f, 1.0f);
            float g2 = Rand01(dRng);
            float gz = std::sqrt(-2.0f * std::log(g1)) * std::cos(2.0f * PI * g2);
            float spread = isCore ? (ms.sigma * 0.72f) : (ms.sigma * 2.05f);
            float phi = gz * spread;
            if (std::fabs(phi) > ms.sigma * 4.8f) continue;

            // Reduce star density inside dust rift
            float rx   = (phi - ms.riftOff) / (0.28f * ms.sigma);
            float rift = ms.dust * 0.70f * std::exp(-0.5f * rx * rx);
            if (Rand01(dRng) < rift) continue;

            float dx, dy, dz;
            MwDir(th, phi + ms.centerOff, dx, dy, dz);
            float hf = MwHorizonFade(dz);
            if (hf < 0.02f) continue;

            float radialFall = 1.0f - 0.34f * Clamp(std::fabs(gz) / 3.5f, 0.0f, 1.0f);
            float spark      = isMidTier ? RandRange(dRng, 0.72f, 1.25f) : RandRange(dRng, 0.38f, 1.05f);
            float a          = hf * radialFall * spark * (isCore ? 1.12f : 0.88f) * (1.0f + 0.28f * ms.core) * 215.0f;
            uint8_t ab       = static_cast<uint8_t>(Clamp(a, 12.0f, 255.0f));

            float warm     = Clamp(ms.core * (isCore ? 0.85f : 0.45f), 0.0f, 1.0f);
            float tintPick = Rand01(dRng);
            uint8_t cr, cg, cb;
            if (tintPick < 0.25f) {
                cr = 185; cg = 216; cb = 255; // Blue-white
            } else if (tintPick < 0.36f) {
                cr = 255; cg = 224; cb = 176; // Warm
            } else {
                cr = static_cast<uint8_t>(Lerp(222.0f, 255.0f, warm));
                cg = static_cast<uint8_t>(Lerp(230.0f, 242.0f, warm));
                cb = static_cast<uint8_t>(Lerp(255.0f, 210.0f, warm));
            }
            outVerts[made++] = { R * dx, R * dy, R * dz, D3DCOLOR_ARGB(ab, cr, cg, cb) };
        }
        return made;
    };

    g_MwFineCount = fillTier(g_MwFineVerts, kMaxMwFineDust, false);
    g_MwMidCount  = fillTier(g_MwMidVerts,  kMaxMwMidDust,  true);
}

// Band quad stars
static int GenerateBandStars(StarPoint* out, int maxStars) {
    uint32_t bRng = 0x2C1B3C6Du;
    int made = 0;
    for (int tries = 0; tries < 32000 && made < maxStars; ++tries) {
        float th = RandRange(bRng, 0.0f, 2.0f * PI);
        MwSample ms = MwEvalAlong(th);
        if (Rand01(bRng) > Clamp(ms.bright / 1.38f, 0.10f, 1.0f)) continue;

        bool isCoreStar = (Rand01(bRng) < 0.58f);
        float g1 = Clamp(Rand01(bRng), 1e-4f, 1.0f);
        float g2 = Rand01(bRng);
        float gz = std::sqrt(-2.0f * std::log(g1)) * std::cos(2.0f * PI * g2);
        float spread = isCoreStar ? (ms.sigma * 0.68f) : (ms.sigma * 1.75f);
        float phi = gz * spread;
        if (std::fabs(phi) > ms.sigma * 4.4f) continue;

        float rx   = (phi - ms.riftOff) / (0.28f * ms.sigma);
        float rift = ms.dust * 0.72f * std::exp(-0.5f * rx * rx);
        if (Rand01(bRng) < rift) continue;

        float dx, dy, dz;
        MwDir(th, phi + ms.centerOff, dx, dy, dz);
        float elev = std::asin(Clamp(dz, -1.0f, 1.0f));
        if (elev < 4.0f * DEG2RAD) continue; // Below horizon

        StarPoint& st = out[made++];
        st.az           = std::atan2(dy, dx);
        st.elevRad      = elev;
        float sizePick  = Rand01(bRng);
        if (sizePick < 0.22f)      st.sizePx = RandRange(bRng, 1.45f, 2.15f); // Bright
        else if (sizePick < 0.64f) st.sizePx = RandRange(bRng, 1.12f, 1.50f); // Medium
        else                       st.sizePx = RandRange(bRng, 0.90f, 1.18f); // Standard
        st.twinklePhase = RandRange(bRng, 0.0f, 2.0f * PI);
        st.twinkleSpeed = RandRange(bRng, 1.1f, 3.4f);
        float radialFall = 1.0f - 0.26f * Clamp(std::fabs(gz) / 3.4f, 0.0f, 1.0f);
        float baseW      = isCoreStar ? RandRange(bRng, 0.72f, 1.22f) : RandRange(bRng, 0.55f, 1.08f);
        st.weight        = baseW * radialFall * (1.0f + 0.26f * ms.core);
        float warm       = Clamp(ms.core * (isCoreStar ? 0.85f : 0.45f), 0.0f, 1.0f);
        float tintPick   = Rand01(bRng);
        if (tintPick < 0.24f) {
            st.r = 188.0f; st.g = 216.0f; st.b = 255.0f; // Blue-white
        } else if (tintPick < 0.34f) {
            st.r = 255.0f; st.g = 224.0f; st.b = 178.0f; // Warm
        } else {
            st.r = Lerp(224.0f, 255.0f, warm);
            st.g = Lerp(232.0f, 242.0f, warm);
            st.b = Lerp(255.0f, 210.0f, warm);
        }
    }
    return made;
}

// ============================================================================
// Sky dome and cloud sea renderer
// ============================================================================
struct CloudState {
    bool               txdAttempted       = false;
    bool               txdLoaded          = false;
    IDirect3DDevice9*  boundDevice        = nullptr;
    IDirect3DTexture9* cloudTexs[kMaxCloudTextures]      = {};
    int                cloudTexNums[kMaxCloudTextures]   = {};
    int                cloudTexCount                     = 0;
    uint8_t            cirrusTexSlots[kMaxCloudTextures] = {};
    int                cirrusTexCount                    = 0;
    IDirect3DTexture9* texCloudHilit                     = nullptr;

    CloudFormation     formations[kMaxFormations] = {};
    int                activeCount        = 0;
    uint32_t           rngState           = 0x5A17C10Du;
    uint32_t           reshuffleCounter   = 1;

    // QPC frame timer
    bool               qpcInit            = false;
    LARGE_INTEGER      qpcFreq            = {};
    LARGE_INTEGER      lastQpc            = {};

    double             cloudRotation      = 0.0;
    float              deckWindOffsetX    = 0.0f;
    float              deckWindOffsetY    = 0.0f;
    float              cirrusJetAngle     = 0.42f;
    float              cirrusWindOffsetX  = 0.0f;
    float              cirrusWindOffsetY  = 0.0f;
    double             cirrusMorphPhase   = 0.0;
    float              smoothCoverage     = 0.78f;
    float              smoothCloudyAmt    = 0.25f;
    ExtraSunnyMood     extraSunnyMood        = ES_MOOD_DEFAULT;
    float              smoothBigFmtFade      = 1.0f;
    float              smoothLowerSkyFade    = 1.0f;
    float              smoothCirrusSkyFade   = 1.0f;
    float              smoothCirrusOnlyBoost = 1.0f;
    bool               weatherTrackerInit = false;
    int16_t            lastOldWeather     = -1;
    int16_t            lastNewWeather     = -1;
    int                lastClockTotalMin  = -1;
    uint8_t            lastClockDay       = 0;
    uint32_t           lastClockTickMs    = 0;

    // Sheet lightning and fly-through mist
    bool               prevLightningFlash = false;
    float              lightningIntensity = 0.0f;
    float              lightningAzRad     = 0.0f;
    float              lightningDeckOffX  = 0.0f;
    float              lightningDeckOffY  = 0.0f;
    float              smoothMistAlpha    = 0.0f;

    // Contrails and diagnostics
    JetContrail        contrails[kMaxContrails] = {};
    bool               contrailsInit      = false;
    const char*        lastBiomeTag       = "LS";

    // Starfield and lightning bolt
    StarPoint          stars[kMaxStars]           = {};
    bool               starsInit                  = false;
    float              clockSubMinFrac            = 0.0f;
    float              clockMinAccumSec           = 0.0f;
    float              measuredMinDurSec          = 1.0f;
    int                lastStarClockMin           = -1;
    LightningBolt      activeBolt                 = {};
    float              totalRealSec               = 0.0f;

    // Milky Way band stars and meteors
    StarPoint          bandStars[kMaxBandStars]   = {};
    int                bandStarCount              = 0;
    bool               bandStarsInit              = false;
    Meteor             meteors[kMaxMeteors]       = {};
    bool               meteorsInit                = false;
    float              meteorWaitSec              = 40.0f;
    float              meteorVis                  = 0.0f;
    float              watchdogTimerSec           = 0.0f;
    float              lastWrittenRain            = -1.0f;

    // Rain altitude cutoff and post-rain state
    float              savedEngineRain            = 0.0f;
    bool               rainOverrideActive         = false;
    float              peakRecentRain             = 0.0f;
    float              sunbreakTimer              = 0.0f;
    float              sunbreakStrength           = 0.0f;

    int                lastVisibleCount   = 0;
    int                moonDebugMode      = 0; // 0 = Off, 1 = On, 2 = Boost

    bool               prevF5             = false;
    bool               prevF7             = false;
    bool               prevF8             = false;
    bool               prevF9             = false;

    void BuildSingleFormation(int idx, int totalCount, bool staggerAge) {
        CloudFormation& fm = formations[idx];
        uint32_t& rng = rngState;

        float pick = Rand01(rng);
        if (pick < 0.20f)      fm.archetype = ARCH_HORIZON_BANK;
        else if (pick < 0.50f) fm.archetype = ARCH_CUMULUS;
        else if (pick < 0.66f) fm.archetype = ARCH_CIRRUS_WISP;
        else if (pick < 0.80f) fm.archetype = ARCH_ALTOCUMULUS;
        else if (pick < 0.91f) fm.archetype = ARCH_HERO_CUMULUS;
        else                   fm.archetype = ARCH_GIANT_BANK;

        float elLo = Tune::minElevationDeg;
        float elHi = Tune::maxElevationDeg;
        float span = elHi - elLo;
        float bandLo = elLo, bandHi = elHi;

        if (fm.archetype == ARCH_HORIZON_BANK) {
            bandLo = elLo;
            bandHi = elLo + span * 0.24f;
        } else if (fm.archetype == ARCH_CUMULUS) {
            bandLo = elLo + span * 0.14f;
            bandHi = elLo + span * 0.72f;
        } else if (fm.archetype == ARCH_CIRRUS_WISP) {
            bandLo = elLo + span * 0.54f;
            bandHi = Clamp(elHi + 10.0f, bandLo + 8.0f, 84.0f);
        } else if (fm.archetype == ARCH_ALTOCUMULUS) {
            bandLo = elLo + span * 0.38f;
            bandHi = Clamp(elHi + 6.0f, bandLo + 8.0f, 82.0f);
        } else if (fm.archetype == ARCH_HERO_CUMULUS) {
            bandLo = elLo + span * 0.15f;
            bandHi = elLo + span * 0.58f;
        } else {
            // ARCH_GIANT_BANK
            bandLo = elLo + span * 0.11f;
            bandHi = elLo + span * 0.46f;
        }

        // Area-weighted elevation sampling
        float sinLo = std::sin(bandLo * DEG2RAD);
        float sinHi = std::sin(bandHi * DEG2RAD);
        auto sampleBandEl = [&]() -> float {
            float s = Lerp(sinLo, sinHi, Rand01(rng));
            return std::asin(Clamp(s, -0.999f, 0.999f)) / DEG2RAD;
        };

        float bestAz = RandRange(rng, 0.0f, 2.0f * PI);
        float bestEl = sampleBandEl();
        float bestScore = -1.0f;

        for (int attempt = 0; attempt < 5; ++attempt) {
            float az = RandRange(rng, 0.0f, 2.0f * PI);
            float el = sampleBandEl();
            float cosMid = std::cos(el * DEG2RAD);
            float minDist = 999.0f;
            for (int j = 0; j < totalCount; ++j) {
                if (j == idx) continue;
                float dAz = std::fabs(az - formations[j].azimuthRad);
                if (dAz > PI) dAz = 2.0f * PI - dAz;
                float dAzArc = dAz * (0.35f + 0.65f * cosMid);
                float dEl    = (el - formations[j].elevDeg) * DEG2RAD * 1.35f;
                float d      = std::sqrt(dAzArc * dAzArc + dEl * dEl);
                if (d < minDist) minDist = d;
            }
            if (minDist > bestScore) {
                bestScore = minDist;
                bestAz = az;
                bestEl = el;
            }
        }

        fm.azimuthRad       = bestAz;
        fm.elevDeg          = bestEl;
        int denom           = (activeCount > 0) ? activeCount : ((totalCount > 0) ? totalCount : 1);
        fm.weatherThreshold = Clamp((static_cast<float>(idx) + Rand01(rng)) / static_cast<float>(denom), 0.0f, 1.0f);
        float minLife       = Tune::cloudFadeSeconds * 2.4f;
        float life          = Tune::cloudCycleSeconds * RandRange(rng, 0.75f, 1.30f);
        fm.lifetimeSec      = (life > minLife) ? life : minLife;
        float margin        = Tune::cloudFadeSeconds;
        fm.ageSec           = staggerAge ? RandRange(rng, margin, fm.lifetimeSec - margin) : 0.0f;

        float elFrac = Clamp((bestEl - elLo) / (span + 0.01f), 0.0f, 1.0f);
        float horizonScale  = Lerp(0.74f, 1.04f, SmoothStep(elFrac));
        float horizonAspect = Lerp(1.26f, 0.94f, SmoothStep(elFrac));
        // Azimuth compensation at high elevation
        float cosElSafe     = Clamp(std::cos(bestEl * DEG2RAD), 0.28f, 1.0f);

        if (fm.archetype == ARCH_HORIZON_BANK) {
            fm.sizeMult  = RandRange(rng, 0.85f, 1.32f) * horizonScale;
            fm.driftMult = RandRange(rng, 0.60f, 0.85f);
            fm.alphaMult = RandRange(rng, 0.80f, 0.96f);
            fm.puffCount = (Rand01(rng) < 0.45f) ? 5 : 6;
        } else if (fm.archetype == ARCH_CUMULUS) {
            fm.sizeMult  = RandRange(rng, 0.68f, 1.24f) * horizonScale;
            fm.driftMult = RandRange(rng, 0.85f, 1.15f);
            fm.alphaMult = RandRange(rng, 0.88f, 1.00f);
            fm.puffCount = (Rand01(rng) < 0.45f) ? 5 : 6;
        } else if (fm.archetype == ARCH_CIRRUS_WISP) {
            fm.sizeMult  = RandRange(rng, 0.50f, 0.90f);
            fm.driftMult = RandRange(rng, 1.25f, 1.55f);
            fm.alphaMult = RandRange(rng, 0.50f, 0.72f);
            fm.puffCount = (Rand01(rng) < 0.50f) ? 2 : 3;
        } else if (fm.archetype == ARCH_ALTOCUMULUS) {
            fm.sizeMult  = RandRange(rng, 0.52f, 0.84f);
            fm.driftMult = RandRange(rng, 1.05f, 1.32f);
            fm.alphaMult = RandRange(rng, 0.68f, 0.88f);
            fm.puffCount = 4 + static_cast<int>(NextRng(rng) % 3u);
        } else if (fm.archetype == ARCH_HERO_CUMULUS) {
            fm.sizeMult  = RandRange(rng, 1.32f, 1.82f) * horizonScale;
            fm.driftMult = RandRange(rng, 0.78f, 1.02f);
            fm.alphaMult = RandRange(rng, 0.92f, 1.00f);
            fm.puffCount = (Rand01(rng) < 0.45f) ? 7 : 8;
        } else {
            // ARCH_GIANT_BANK
            fm.sizeMult  = RandRange(rng, 1.68f, 2.25f) * horizonScale;
            fm.driftMult = RandRange(rng, 0.68f, 0.90f);
            fm.alphaMult = RandRange(rng, 0.92f, 1.00f);
            fm.puffCount = 8 + static_cast<int>(NextRng(rng) % 3u);
        }
        fm.puffCount = Clamp(fm.puffCount, 1, kMaxPuffsPerFmt);

        float spreadAz = (0.044f + 0.034f * fm.sizeMult) / cosElSafe;
        float spreadEl = (1.55f  + 1.75f  * fm.sizeMult) * Lerp(0.68f, 1.12f, elFrac);

        if (fm.archetype == ARCH_CIRRUS_WISP) {
            for (int p = 0; p < fm.puffCount; ++p) {
                CloudPuff& pf = fm.puffs[p];
                pf.azOffsetRad  = (p == 0) ? 0.0f : RandRange(rng, -1.0f, 1.0f) * spreadAz * 1.6f;
                pf.elOffsetDeg  = (p == 0) ? 0.0f : RandRange(rng, -0.7f, 0.9f);
                pf.sizeScale    = (p == 0) ? 0.98f : RandRange(rng, 0.55f, 0.85f);
                pf.aspectScale  = Tune::cloudWidthAspect * RandRange(rng, 1.75f, 2.40f);
                pf.shadeBias     = 0.92f;
                pf.coreOcclusion = 0.0f;
                pf.alphaScale    = RandRange(rng, 0.72f, 0.96f);
                pf.rotOffsetRad = RandRange(rng, -0.14f, 0.14f);
                pf.texSlot      = static_cast<uint8_t>(NextRng(rng) % 251u);
                pf.flipU        = (Rand01(rng) > 0.5f);
            }
        } else if (fm.archetype == ARCH_ALTOCUMULUS) {
            // Altocumulus cluster
            for (int p = 0; p < fm.puffCount; ++p) {
                CloudPuff& pf = fm.puffs[p];
                float ang       = (static_cast<float>(p) / static_cast<float>(fm.puffCount)) * 2.0f * PI + RandRange(rng, -0.35f, 0.35f);
                float rad       = (p == 0) ? 0.0f : RandRange(rng, 0.55f, 1.55f);
                pf.azOffsetRad  = std::cos(ang) * spreadAz * rad * 1.35f;
                pf.elOffsetDeg  = std::sin(ang) * spreadEl * rad * 0.65f;
                pf.sizeScale    = RandRange(rng, 0.52f, 0.80f);
                pf.aspectScale  = Tune::cloudWidthAspect * RandRange(rng, 1.15f, 1.52f);
                pf.shadeBias     = RandRange(rng, 0.35f, 0.88f);
                pf.coreOcclusion = 0.0f;
                pf.alphaScale    = RandRange(rng, 0.66f, 0.92f);
                pf.rotOffsetRad = RandRange(rng, -0.18f, 0.18f);
                pf.texSlot      = static_cast<uint8_t>(NextRng(rng) % 251u);
                pf.flipU        = (Rand01(rng) > 0.5f);
            }
        } else {
            // 3-tier cumulus/bank formation (base, mid, crown)
            float bankStretch = (fm.archetype == ARCH_HORIZON_BANK || fm.archetype == ARCH_GIANT_BANK) ? 1.36f : 1.0f;
            float heightGain  = (fm.archetype == ARCH_HORIZON_BANK) ? 0.62f :
                                ((fm.archetype == ARCH_HERO_CUMULUS) ? 1.18f : 1.0f);

            int nBase  = (fm.puffCount >= 8) ? 3 : 2;
            int nCrown = (fm.puffCount >= 7) ? 3 : 2;
            int nMid   = fm.puffCount - nBase - nCrown;
            if (nMid < 1) { nMid = 1; nCrown = fm.puffCount - nBase - nMid; }

            int pIdx = 0;

            // Base tier
            for (int b = 0; b < nBase && pIdx < fm.puffCount; ++b, ++pIdx) {
                CloudPuff& pf = fm.puffs[pIdx];
                float frac = (nBase == 1) ? 0.0f : (static_cast<float>(b) / static_cast<float>(nBase - 1) * 2.0f - 1.0f);
                pf.azOffsetRad  = (frac * 0.72f + RandRange(rng, -0.18f, 0.18f)) * spreadAz * bankStretch;
                pf.elOffsetDeg  = -spreadEl * heightGain * RandRange(rng, 0.18f, 0.34f);
                pf.sizeScale    = (b == 0) ? RandRange(rng, 0.96f, 1.10f) : RandRange(rng, 0.76f, 0.96f);
                pf.aspectScale  = Tune::cloudWidthAspect * horizonAspect * bankStretch * RandRange(rng, 1.18f, 1.42f);
                pf.shadeBias    = RandRange(rng, 0.10f, 0.24f);
                pf.alphaScale   = RandRange(rng, 0.90f, 0.98f);
                pf.rotOffsetRad = RandRange(rng, -0.06f, 0.06f);
                pf.texSlot      = static_cast<uint8_t>(NextRng(rng) % 251u);
                pf.flipU        = (Rand01(rng) > 0.5f);
            }

            // Mid tier
            for (int m = 0; m < nMid && pIdx < fm.puffCount; ++m, ++pIdx) {
                CloudPuff& pf = fm.puffs[pIdx];
                float frac = (nMid == 1) ? 0.0f : (static_cast<float>(m) / static_cast<float>(nMid - 1) * 2.0f - 1.0f);
                pf.azOffsetRad  = (frac * 0.88f + RandRange(rng, -0.24f, 0.24f)) * spreadAz * bankStretch;
                pf.elOffsetDeg  = spreadEl * heightGain * RandRange(rng, 0.06f, 0.44f);
                pf.sizeScale    = RandRange(rng, 0.72f, 0.94f);
                pf.aspectScale  = Tune::cloudWidthAspect * horizonAspect * bankStretch * RandRange(rng, 0.92f, 1.15f);
                pf.shadeBias    = RandRange(rng, 0.30f, 0.56f);
                pf.alphaScale   = RandRange(rng, 0.88f, 0.96f);
                pf.rotOffsetRad = RandRange(rng, -0.14f, 0.14f);
                pf.texSlot      = static_cast<uint8_t>(NextRng(rng) % 251u);
                pf.flipU        = (Rand01(rng) > 0.5f);
            }

            // Crown tier
            for (int c = 0; c < nCrown && pIdx < fm.puffCount; ++c, ++pIdx) {
                CloudPuff& pf = fm.puffs[pIdx];
                float frac = (nCrown == 1) ? 0.0f : (static_cast<float>(c) / static_cast<float>(nCrown - 1) * 2.0f - 1.0f);
                bool isMainPeak = (c == nCrown - 1);
                pf.azOffsetRad  = isMainPeak ? RandRange(rng, -0.32f, 0.32f) * spreadAz
                                             : (frac * 0.62f + RandRange(rng, -0.16f, 0.16f)) * spreadAz * bankStretch;
                pf.elOffsetDeg  = spreadEl * heightGain * (isMainPeak ? RandRange(rng, 0.74f, 1.16f) : RandRange(rng, 0.46f, 0.82f));
                pf.sizeScale    = isMainPeak ? RandRange(rng, 0.56f, 0.74f) : RandRange(rng, 0.62f, 0.82f);
                pf.aspectScale  = Tune::cloudWidthAspect * horizonAspect * RandRange(rng, 0.78f, 0.96f);
                pf.shadeBias    = isMainPeak ? 1.00f : RandRange(rng, 0.86f, 0.98f);
                pf.alphaScale   = RandRange(rng, 0.90f, 0.98f);
                pf.rotOffsetRad = RandRange(rng, -0.16f, 0.16f);
                pf.texSlot      = static_cast<uint8_t>(NextRng(rng) % 251u);
                pf.flipU        = (Rand01(rng) > 0.5f);
            }

            // Core ambient occlusion
            float maxSpanAz = spreadAz * bankStretch + 1e-4f;
            float maxSpanEl = spreadEl * heightGain  + 1e-4f;
            float archBoost = (fm.archetype == ARCH_HERO_CUMULUS || fm.archetype == ARCH_GIANT_BANK) ? 1.18f : 0.92f;
            for (int p = 0; p < fm.puffCount; ++p) {
                CloudPuff& pf = fm.puffs[p];
                float normR  = std::fabs(pf.azOffsetRad) / maxSpanAz;
                float normEl = pf.elOffsetDeg / maxSpanEl;
                float radCore = 1.0f - SmoothStep(normR / 0.78f);
                float elCore  = 1.0f - SmoothStep((normEl + 0.34f) / 0.92f);
                pf.coreOcclusion = Clamp(radCore * elCore * archBoost, 0.0f, 1.0f);
            }
        }
    }

    void TriggerGradualSkyShift(float scale, const char* reason) {
        float effFrac = Clamp(Tune::weatherShiftStrength * scale, 0.0f, 1.0f);
        if (activeCount <= 0 || effFrac <= 0.005f) return;
        int shifted = 0;
        float minRem = Tune::cloudFadeSeconds * 0.90f;
        float maxRem = Tune::cloudFadeSeconds * 1.45f;
        for (int i = 0; i < activeCount; ++i) {
            if (Rand01(rngState) <= effFrac) {
                float remain = formations[i].lifetimeSec - formations[i].ageSec;
                float targetRemain = RandRange(rngState, minRem, maxRem);
                if (remain > targetRemain) {
                    formations[i].ageSec = formations[i].lifetimeSec - targetRemain;
                    ++shifted;
                }
            }
        }
        cirrusMorphPhase += 1.15 * static_cast<double>(effFrac);
        DbgLog("Triggered gradual sky shift (%s): %d/%d formations cycling over %.0f..%.0fs",
               reason, shifted, activeCount, minRem, maxRem);
    }

    const char* GetExtraSunnyMoodTag() const {
        if (extraSunnyMood == ES_MOOD_CLEAR)       return "CLEAR";
        if (extraSunnyMood == ES_MOOD_CIRRUS_ONLY) return "CIRRUS";
        if (extraSunnyMood == ES_MOOD_SMALL_ONLY)  return "SMALL";
        return "DEF";
    }

    void RollExtraSunnyMood(const char* reason) {
        float clearW  = Clamp(g_Cfg.extraSunnyClearChance, 0.0f, 1.0f);
        float cirrusW = g_Cfg.enableCirrusCanopy ? Clamp(g_Cfg.extraSunnyCirrusOnlyChance, 0.0f, 1.0f) : 0.0f;
        float smallW  = Clamp(Tune::extraSunnySmallOnlyChance, 0.0f, 1.0f);
        float sumW    = clearW + cirrusW + smallW;
        if (sumW > 1.0f) {
            clearW  /= sumW;
            cirrusW /= sumW;
            smallW  /= sumW;
        }
        float r = Rand01(rngState);
        if (r < clearW)                         extraSunnyMood = ES_MOOD_CLEAR;
        else if (r < clearW + cirrusW)          extraSunnyMood = ES_MOOD_CIRRUS_ONLY;
        else if (r < clearW + cirrusW + smallW) extraSunnyMood = ES_MOOD_SMALL_ONLY;
        else                                    extraSunnyMood = ES_MOOD_DEFAULT;
        DbgLog("Rolled ExtraSunny mood (%s): %s (r=%.2f, clear=%.2f, cirrus=%.2f, small=%.2f)",
               reason, GetExtraSunnyMoodTag(), r, clearW, cirrusW, smallW);
    }

    void RebuildCirrusTexSlots() {
        cirrusTexCount = 0;
        if (cloudTexCount <= 0) return;

        for (int r = 0; r < Tune::cirrusTexIndexCount && cirrusTexCount < kMaxCloudTextures; ++r) {
            int wantNum = Tune::cirrusTexIndices[r];
            for (int j = 0; j < cloudTexCount; ++j) {
                if (cloudTexNums[j] == wantNum) {
                    bool dup = false;
                    for (int k = 0; k < cirrusTexCount; ++k) {
                        if (cirrusTexSlots[k] == static_cast<uint8_t>(j)) { dup = true; break; }
                    }
                    if (!dup) {
                        cirrusTexSlots[cirrusTexCount++] = static_cast<uint8_t>(j);
                    }
                    break;
                }
            }
        }
        // Fallback to all loaded cloud textures
        if (cirrusTexCount == 0) {
            for (int j = 0; j < cloudTexCount; ++j) {
                cirrusTexSlots[cirrusTexCount++] = static_cast<uint8_t>(j);
            }
        }
        DbgLog("Mapped %d Cirrus texture slot(s) from %d loaded TXD cloud texture(s)", cirrusTexCount, cloudTexCount);
    }

    void GenerateCloudScatter(uint32_t seed) {
        activeCount = Clamp(g_Cfg.cloudCount, 12, kMaxFormations);
        rngState    = (seed != 0) ? seed : 0x5A17C10Du;
        cirrusJetAngle   = RandRange(rngState, 0.0f, PI);
        cirrusMorphPhase = static_cast<double>(RandRange(rngState, 0.0f, 2.0f * PI));
        for (int i = 0; i < activeCount; ++i) {
            formations[i].azimuthRad = 0.0f;
            formations[i].elevDeg    = 0.0f;
        }
        for (int i = 0; i < activeCount; ++i) {
            BuildSingleFormation(i, i, true);
        }
        RollExtraSunnyMood("Scatter");
        DbgLog("Generated %d ClassicClouds formations (seed=0x%08X, jetAngle=%.2f rad)", activeCount, seed, cirrusJetAngle);
    }

    void TryLoadTextures() {
        IDirect3DDevice9* dev = GetD3D9Device();
        if (!dev) return;
        if (txdAttempted) {
            // Reload textures on device change
            if (boundDevice != nullptr && boundDevice != dev) {
                DbgLog("D3D9 device changed (%p -> %p); reloading ClassicClouds.txd", boundDevice, dev);
                Shutdown();
                txdAttempted = false;
            } else {
                return;
            }
        }
        txdAttempted = true;
        boundDevice  = dev;

        char foundPath[MAX_PATH]     = {};
        char modloaderDir[MAX_PATH]  = {};
        char exeModelsPath[MAX_PATH] = {};
        char modFolderPath[MAX_PATH] = {};

        std::snprintf(modloaderDir,  sizeof(modloaderDir),  "%s\\modloader", g_ExeDir);
        std::snprintf(exeModelsPath, sizeof(exeModelsPath), "%s\\models\\ClassicClouds.txd", g_ExeDir);
        std::snprintf(modFolderPath, sizeof(modFolderPath), "%s\\ClassicClouds.txd", g_ModDir);

        // Search modloader recursively
        if (FindFileRecursive(modloaderDir, "ClassicClouds.txd", foundPath, sizeof(foundPath), 4)) {
            if (LoadTexturesFromTxdFile(dev, foundPath, cloudTexs, cloudTexNums, cloudTexCount, texCloudHilit)) {
                txdLoaded = (cloudTexCount > 0);
                RebuildCirrusTexSlots();
                DbgLog("Loaded %d cloudmasked texture(s) + hilit=%p from Modloader: \"%s\"",
                       cloudTexCount, texCloudHilit, foundPath);
                return;
            }
        }

        // Fallback paths
        const char* fallbacks[3] = {
            exeModelsPath,
            modFolderPath,
            "models\\ClassicClouds.txd"
        };
        for (int i = 0; i < 3; ++i) {
            if (fallbacks[i][0] != '\0' &&
                LoadTexturesFromTxdFile(dev, fallbacks[i], cloudTexs, cloudTexNums, cloudTexCount, texCloudHilit)) {
                txdLoaded = (cloudTexCount > 0);
                RebuildCirrusTexSlots();
                DbgLog("Loaded %d cloudmasked texture(s) + hilit=%p from \"%s\"",
                       cloudTexCount, texCloudHilit, fallbacks[i]);
                return;
            }
        }

        DbgLog("ERROR: Could not find or parse ClassicClouds.txd (searched modloader\\, %s, %s)",
               exeModelsPath, modFolderPath);
    }

    void Shutdown() {
        if (rainOverrideActive) {
            WriteMem<float>(ADDR_WEATHER_RAIN, savedEngineRain);
            rainOverrideActive = false;
            lastWrittenRain    = -1.0f;
        }
        for (int i = 0; i < cloudTexCount; ++i) {
            if (cloudTexs[i]) { cloudTexs[i]->Release(); cloudTexs[i] = nullptr; }
        }
        cloudTexCount  = 0;
        cirrusTexCount = 0;
        if (texCloudHilit) { texCloudHilit->Release(); texCloudHilit = nullptr; }
        boundDevice = nullptr;
        txdLoaded = false;
    }

    void Update() {
        // Advance QPC timer before pause check
        LARGE_INTEGER nowQpc{};
        QueryPerformanceCounter(&nowQpc);
        float realDt = 0.0f;
        if (!qpcInit) {
            QueryPerformanceFrequency(&qpcFreq);
            lastQpc = nowQpc;
            qpcInit = true;
        } else if (qpcFreq.QuadPart > 0) {
            realDt = static_cast<float>(nowQpc.QuadPart - lastQpc.QuadPart) / static_cast<float>(qpcFreq.QuadPart);
            realDt = Clamp(realDt, 0.0f, 0.05f);
            lastQpc = nowQpc;
        }

        if (!g_Cfg.enabled) return;
        TryLoadTextures();
        if (!txdLoaded) return;

        bool paused = (*reinterpret_cast<uint8_t*>(ADDR_USER_PAUSE) != 0) ||
                      (*reinterpret_cast<uint8_t*>(ADDR_CODE_PAUSE) != 0) ||
                      (*reinterpret_cast<uint8_t*>(ADDR_MENU_ACTIVE) != 0);
        if (paused) return;

        float timeScale = Clamp(*reinterpret_cast<float*>(ADDR_TIME_SCALE), 0.0f, 4.0f);
        float dtSec     = realDt * timeScale;
        float wind      = *reinterpret_cast<float*>(ADDR_WEATHER_WIND) * g_Cfg.windSpeedMult;

        int16_t curOldW = *reinterpret_cast<int16_t*>(ADDR_WEATHER_OLD_TYPE);
        int16_t curNewW = *reinterpret_cast<int16_t*>(ADDR_WEATHER_NEW_TYPE);
        int     curMin  = static_cast<int>(*reinterpret_cast<uint8_t*>(ADDR_CLOCK_HOURS)) * 60 +
                          static_cast<int>(*reinterpret_cast<uint8_t*>(ADDR_CLOCK_MINUTES));
        uint8_t curDay  = *reinterpret_cast<uint8_t*>(ADDR_CLOCK_DAY);
        uint32_t nowMs  = static_cast<uint32_t>(GetTickCount64());

        if (weatherTrackerInit && (curNewW != lastNewWeather || curOldW != lastOldWeather)) {
            // Re-roll ExtraSunny mood on weather transition
            if (!IsExtraSunnyWeather(lastNewWeather) && IsExtraSunnyWeather(curNewW)) {
                RollExtraSunnyMood("EnteredExtraSunny");
            }
            if (g_Cfg.shiftOnWeatherOrClock) {
                TriggerGradualSkyShift(1.0f, "WeatherChanged");
            }
            lastOldWeather = curOldW;
            lastNewWeather = curNewW;
        }

        float targetCov = 0.78f, targetCloudy = 0.25f, esWeight = 0.0f;
        ComputeTargetWeatherCoverage(extraSunnyMood, targetCov, targetCloudy, esWeight);

        bool  isClearLower          = (extraSunnyMood == ES_MOOD_CLEAR || extraSunnyMood == ES_MOOD_CIRRUS_ONLY);
        float targetLowerSkyFade    = isClearLower ? (1.0f - esWeight) : 1.0f;
        float targetCirrusSkyFade   = (extraSunnyMood == ES_MOOD_CLEAR) ? (1.0f - esWeight) : 1.0f;
        float targetCirrusOnlyBoost = (extraSunnyMood == ES_MOOD_CIRRUS_ONLY) ? (1.0f + 0.16f * esWeight) : 1.0f;
        float targetBigFmtFade      = (extraSunnyMood == ES_MOOD_SMALL_ONLY || isClearLower)
                                      ? (1.0f - esWeight) : 1.0f;

        {
            RwV3d cam = *reinterpret_cast<RwV3d*>(ADDR_CAM_MATRIX_POS);
            float bCov = 0.0f, bCld = 0.0f;
            ComputeBiomeSkyBias(cam, bCov, bCld, lastBiomeTag);
            // Keep clear/cirrus-only moods clear regardless of biome bias
            float biomeScale = isClearLower ? (1.0f - esWeight) : 1.0f;
            targetCov    = Clamp(targetCov + bCov * biomeScale, (isClearLower && esWeight > 0.5f) ? 0.0f : 0.10f, 1.0f);
            targetCloudy = Clamp(targetCloudy + bCld * biomeScale, 0.0f, 1.0f);
        }

        bool snappedSun = false;
        if (!weatherTrackerInit) {
            weatherTrackerInit    = true;
            lastOldWeather        = curOldW;
            lastNewWeather        = curNewW;
            lastClockTotalMin     = curMin;
            lastClockDay          = curDay;
            lastClockTickMs       = nowMs;
            smoothCoverage        = targetCov;
            smoothCloudyAmt       = targetCloudy;
            smoothBigFmtFade      = targetBigFmtFade;
            smoothLowerSkyFade    = targetLowerSkyFade;
            smoothCirrusSkyFade   = targetCirrusSkyFade;
            smoothCirrusOnlyBoost = targetCirrusOnlyBoost;
            snappedSun            = true;
        } else {
            float rate = (Tune::coverageTransitionSec > 0.1f) ? Clamp(dtSec / Tune::coverageTransitionSec, 0.0f, 1.0f) : 1.0f;
            smoothCoverage        += (targetCov             - smoothCoverage)        * rate * 2.5f;
            smoothCloudyAmt       += (targetCloudy          - smoothCloudyAmt)       * rate * 2.5f;
            smoothBigFmtFade      += (targetBigFmtFade      - smoothBigFmtFade)      * rate * 2.5f;
            smoothLowerSkyFade    += (targetLowerSkyFade    - smoothLowerSkyFade)    * rate * 2.5f;
            smoothCirrusSkyFade   += (targetCirrusSkyFade   - smoothCirrusSkyFade)   * rate * 2.5f;
            smoothCirrusOnlyBoost += (targetCirrusOnlyBoost - smoothCirrusOnlyBoost) * rate * 2.5f;

            int dMin = curMin - lastClockTotalMin;
            if (curDay != lastClockDay && dMin < 0) dMin += 1440;
            if (dMin != 0) {
                int absMin = (dMin < 0) ? -dMin : dMin;
                uint32_t tickGapMs = nowMs - lastClockTickMs;
                // Clock-jump drift only on large jumps (ignores 24m/48m ticks and small rollbacks)
                bool isFastForward = (absMin >= 2) || (dMin > 0 && tickGapMs < 380u);
                if (isFastForward) {
                    snappedSun = true;
                    if (g_Cfg.shiftOnWeatherOrClock) {
                        if (absMin <= 720) {
                            cloudRotation     += static_cast<float>(dMin) * 0.0022f * g_Cfg.windSpeedMult;
                            deckWindOffsetX   += static_cast<float>(dMin) * 0.85f   * g_Cfg.windSpeedMult;
                            float cJump        = static_cast<float>(dMin) * 0.55f   * g_Cfg.windSpeedMult * Tune::cirrusDriftSpeed;
                            cirrusWindOffsetX += std::cos(cirrusJetAngle) * cJump;
                            cirrusWindOffsetY += std::sin(cirrusJetAngle) * cJump;
                        }
                        if (absMin >= 30) {
                            float shiftScale = (absMin >= 180) ? 1.4f : 0.8f;
                            TriggerGradualSkyShift(shiftScale, "ClockJump");
                        }
                    }
                }
                lastClockTotalMin = curMin;
                lastClockDay      = curDay;
                lastClockTickMs   = nowMs;
            }
        }

        // Exponential smoothing of CTimeCycle::m_VectorToSun
        {
            RwV3d targetSun = ReadVanillaSunDir3D();
            if (!g_SunSmoothInit || snappedSun) {
                g_SmoothSunDir  = targetSun;
                g_SunSmoothInit = true;
            } else {
                float sRate = 1.0f - std::exp(-realDt * 9.0f);
                RwV3d bl = {
                    Lerp(g_SmoothSunDir.x, targetSun.x, sRate),
                    Lerp(g_SmoothSunDir.y, targetSun.y, sRate),
                    Lerp(g_SmoothSunDir.z, targetSun.z, sRate)
                };
                float bLen = std::sqrt(bl.x * bl.x + bl.y * bl.y + bl.z * bl.z);
                if (bLen > 0.001f) {
                    g_SmoothSunDir = { bl.x / bLen, bl.y / bLen, bl.z / bLen };
                }
            }
        }

        // Unwrapped double wind drift accumulators
        cloudRotation   += static_cast<double>(wind * 0.036f + 0.0066f * g_Cfg.windSpeedMult) * static_cast<double>(dtSec);
        deckWindOffsetX += (wind * 5.0f   + 1.8f    * g_Cfg.windSpeedMult) * dtSec;
        deckWindOffsetY += (wind * 1.6f   + 0.6f    * g_Cfg.windSpeedMult) * dtSec;
        float cirrusStep = (wind * 4.5f + 2.2f * g_Cfg.windSpeedMult) * Tune::cirrusDriftSpeed * dtSec;
        cirrusWindOffsetX += std::cos(cirrusJetAngle) * cirrusStep;
        cirrusWindOffsetY += std::sin(cirrusJetAngle) * cirrusStep;

        if (g_Cfg.dynamicSkyEvolution && dtSec > 0.0f) {
            for (int i = 0; i < activeCount; ++i) {
                formations[i].ageSec += dtSec;
                if (formations[i].ageSec >= formations[i].lifetimeSec) {
                    BuildSingleFormation(i, activeCount, false);
                }
            }
            if (Tune::cirrusMorphSpeed > 0.001f) {
                double cyclePeriod = (Tune::cloudCycleSeconds > 30.0f) ? (static_cast<double>(Tune::cloudCycleSeconds) * 1.15) : 240.0;
                cirrusMorphPhase += static_cast<double>(dtSec) * (2.0 * static_cast<double>(PI) / cyclePeriod) * static_cast<double>(Tune::cirrusMorphSpeed);
            }
        }

        totalRealSec += realDt;

        // Periodic patch integrity check
        watchdogTimerSec += realDt;
        if (watchdogTimerSec >= 2.0f) {
            watchdogTimerSec = 0.0f;
            WatchVanillaPatches();
        }

        // Sub-minute accumulator for sidereal rotation
        if (curMin != lastStarClockMin) {
            if (lastStarClockMin >= 0 && clockMinAccumSec >= 0.20f && clockMinAccumSec <= 10.0f) {
                measuredMinDurSec = Lerp(measuredMinDurSec, clockMinAccumSec, 0.35f);
            }
            lastStarClockMin = curMin;
            clockMinAccumSec = 0.0f;
            clockSubMinFrac  = 0.0f;
        } else if (dtSec > 0.0f) {
            clockMinAccumSec += dtSec;
            clockSubMinFrac   = Clamp(clockMinAccumSec / (measuredMinDurSec > 0.1f ? measuredMinDurSec : 1.0f), 0.0f, 0.99f);
        }

        // Starfield initialization
        if (!starsInit) {
            starsInit = true;
            uint32_t sRng = 0x7719B3E5u;
            for (int i = 0; i < kMaxStars; ++i) {
                StarPoint& st = stars[i];
                st.az           = RandRange(sRng, 0.0f, 2.0f * PI);
                // Area-weighted upper hemisphere (14..85 deg)
                float u         = RandRange(sRng, 0.24f, 0.995f);
                st.elevRad      = std::asin(u);
                st.sizePx       = (Rand01(sRng) < 0.16f) ? RandRange(sRng, 1.35f, 2.05f) : RandRange(sRng, 0.80f, 1.25f);
                st.twinklePhase = RandRange(sRng, 0.0f, 2.0f * PI);
                st.twinkleSpeed = RandRange(sRng, 1.6f, 4.8f);
                float tintPick  = Rand01(sRng);
                if (tintPick < 0.28f)      { st.r = 185.0f; st.g = 212.0f; st.b = 255.0f; } // Blue-white
                else if (tintPick < 0.78f) { st.r = 240.0f; st.g = 244.0f; st.b = 255.0f; } // White
                else if (tintPick < 0.93f) { st.r = 255.0f; st.g = 236.0f; st.b = 200.0f; } // Cream
                else                       { st.r = 255.0f; st.g = 205.0f; st.b = 165.0f; } // Amber
            }
        }

        // Milky Way initialization (when enabled)
        if (!bandStarsInit && g_Cfg.enableMilkyWay && g_Cfg.milkyWayBrightness > 0.01f) {
            bandStarsInit = true;
            BuildMilkyWayMesh();
            BuildMilkyWayDustStars();
            bandStarCount = GenerateBandStars(bandStars, kMaxBandStars);
            DbgLog("Milky Way: %d idx, %d fine + %d mid points, %d band stars", g_MwIdxCount, g_MwFineCount, g_MwMidCount, bandStarCount);
        }

        // Rain altitude cutoff
        {
            RwV3d cam = *reinterpret_cast<RwV3d*>(ADDR_CAM_MATRIX_POS);
            float* pRain = reinterpret_cast<float*>(ADDR_WEATHER_RAIN);
            float curRain = Clamp(*pRain, 0.0f, 1.0f);

            if (g_Cfg.enableRainAltitudeCutoff && g_Cfg.enableCloudDeck) {
                float cutLo = g_Cfg.cloudDeckAltitude + 15.0f;
                float cutHi = g_Cfg.cloudDeckAltitude + 60.0f;
                if (cam.z > cutLo) {
                    if (!rainOverrideActive) {
                        savedEngineRain    = curRain;
                        rainOverrideActive = true;
                    } else if (lastWrittenRain < 0.0f || std::fabs(curRain - lastWrittenRain) > 1e-4f) {
                        // Engine modified Rain externally; track updated value
                        savedEngineRain = curRain;
                    }
                    float cutT = SmoothStep((cam.z - cutLo) / (cutHi - cutLo));
                    *pRain = savedEngineRain * (1.0f - cutT);
                    lastWrittenRain = Clamp(*pRain, 0.0f, 1.0f);
                } else if (rainOverrideActive) {
                    *pRain = savedEngineRain;
                    rainOverrideActive = false;
                    lastWrittenRain    = -1.0f;
                }
            } else if (rainOverrideActive) {
                *pRain = savedEngineRain;
                rainOverrideActive = false;
                lastWrittenRain    = -1.0f;
            }
        }

        // Post-rain sunbreak decay
        if (g_Cfg.enablePostRainSunbreak && dtSec > 0.0f) {
            float trueRain = rainOverrideActive ? savedEngineRain : Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_RAIN), 0.0f, 1.0f);
            if (trueRain > peakRecentRain) {
                peakRecentRain = trueRain;
            } else if (trueRain > 0.15f) {
                peakRecentRain = Lerp(peakRecentRain, trueRain, Clamp(dtSec * 0.015f, 0.0f, 1.0f));
            } else {
                if (peakRecentRain >= 0.48f && sunbreakTimer <= 0.5f) {
                    sunbreakTimer  = 48.0f;
                    peakRecentRain = 0.0f;
                    if (g_Cfg.shiftOnWeatherOrClock) {
                        TriggerGradualSkyShift(0.65f, "PostRainSunbreak");
                    }
                }
                peakRecentRain *= std::exp(-dtSec * 0.012f);
            }

            if (sunbreakTimer > 0.0f) {
                sunbreakTimer = (sunbreakTimer > dtSec) ? (sunbreakTimer - dtSec) : 0.0f;
                float rampIn  = SmoothStep((48.0f - sunbreakTimer) / 6.0f);
                float rampOut = SmoothStep(sunbreakTimer / 14.0f);
                sunbreakStrength = rampIn * rampOut;
            } else {
                sunbreakStrength = 0.0f;
            }
        } else {
            sunbreakTimer    = 0.0f;
            sunbreakStrength = 0.0f;
        }

        // Sheet lightning and bolts
        if (g_Cfg.enableStormLightning && Tune::stormLightningStrength > 0.01f) {
            bool curFlash = (*reinterpret_cast<uint8_t*>(ADDR_WEATHER_LIGHTNING_FLASH) != 0);
            if (curFlash && !prevLightningFlash) {
                lightningIntensity = 1.0f;
                lightningAzRad     = RandRange(rngState, 0.0f, 2.0f * PI);
                lightningDeckOffX  = RandRange(rngState, -220.0f, 220.0f);
                lightningDeckOffY  = RandRange(rngState, -220.0f, 220.0f);

                // Descending jagged bolt polyline
                if (g_Cfg.enableLightningBolts && Tune::lightningBoltIntensity > 0.01f) {
                    activeBolt.active = true;
                    float topEl = RandRange(rngState, 17.0f, 28.0f) * DEG2RAD;
                    float botEl = RandRange(rngState, -1.5f,  2.5f) * DEG2RAD;
                    float curAz = lightningAzRad + RandRange(rngState, -0.06f, 0.06f);
                    for (int s = 0; s <= kBoltSegments; ++s) {
                        float t = static_cast<float>(s) / static_cast<float>(kBoltSegments);
                        activeBolt.el[s] = Lerp(topEl, botEl, t);
                        if (s > 0 && s < kBoltSegments) {
                            curAz += RandRange(rngState, -0.026f, 0.026f);
                        }
                        activeBolt.az[s] = curAz;
                    }
                    activeBolt.hasFork = (Rand01(rngState) < 0.72f);
                    if (activeBolt.hasFork) {
                        int fi = 2 + static_cast<int>(NextRng(rngState) % 4u);
                        activeBolt.forkStartIdx = fi;
                        float fAz = activeBolt.az[fi];
                        float fEl = activeBolt.el[fi];
                        float fDir = (Rand01(rngState) < 0.5f) ? -1.0f : 1.0f;
                        for (int k = 0; k < 4; ++k) {
                            activeBolt.forkAz[k] = fAz;
                            activeBolt.forkEl[k] = fEl;
                            fAz += fDir * RandRange(rngState, 0.012f, 0.032f);
                            fEl -= RandRange(rngState, 0.030f, 0.055f);
                        }
                    }
                } else {
                    activeBolt.active = false;
                }
            } else if (curFlash) {
                if (lightningIntensity < 0.85f) lightningIntensity = 0.85f;
            } else if (lightningIntensity > 0.002f && realDt > 0.0f) {
                lightningIntensity *= std::exp(-realDt * 7.5f);
                if (lightningIntensity < 0.005f) {
                    lightningIntensity = 0.0f;
                    activeBolt.active  = false;
                }
            }
            prevLightningFlash = curFlash;
        } else {
            lightningIntensity = 0.0f;
            prevLightningFlash = false;
            activeBolt.active  = false;
        }

        // Jet contrails
        if (!contrailsInit) {
            contrailsInit = true;
            for (int i = 0; i < kMaxContrails; ++i) {
                contrails[i].active  = false;
                contrails[i].waitSec = RandRange(rngState, 4.0f, 38.0f) + static_cast<float>(i) * 14.0f;
            }
        }
        if (g_Cfg.enableJetContrails && Tune::jetContrailOpacity > 0.01f && dtSec > 0.0f) {
            for (int i = 0; i < kMaxContrails; ++i) {
                JetContrail& ct = contrails[i];
                if (ct.active) {
                    ct.ageSec += dtSec;
                    if (ct.ageSec >= ct.lifeSec) {
                        ct.active  = false;
                        ct.waitSec = RandRange(rngState, 22.0f, 65.0f);
                    }
                } else {
                    ct.waitSec -= dtSec;
                    if (ct.waitSec <= 0.0f && smoothCloudyAmt < 0.68f) {
                        ct.active     = true;
                        ct.startAz    = RandRange(rngState, 0.0f, 2.0f * PI);
                        ct.startElDeg = RandRange(rngState, 40.0f, 68.0f);
                        float dirSign = (Rand01(rngState) > 0.5f) ? 1.0f : -1.0f;
                        ct.dAz        = dirSign * RandRange(rngState, 0.55f, 1.15f);
                        ct.dElDeg     = RandRange(rngState, -12.0f, 14.0f);
                        ct.ageSec     = 0.0f;
                        ct.lifeSec    = RandRange(rngState, 45.0f, 80.0f);
                    }
                }
            }
        }

        UpdateMeteors(dtSec);
    }

    // Shooting stars
    void UpdateMeteors(float dtSec) {
        if (!g_Cfg.enableShootingStars || g_Cfg.shootingStarFrequency < 0.01f) {
            meteorVis = 0.0f;
            for (int i = 0; i < kMaxMeteors; ++i) meteors[i].active = false;
            return;
        }
        if (!meteorsInit) {
            meteorsInit   = true;
            meteorWaitSec = RandRange(rngState, 18.0f, 55.0f);
        }

        float nightFm = GetNightFactor();
        meteorVis = 0.0f;
        if (nightFm > 0.70f) {
            RwV3d camM  = *reinterpret_cast<RwV3d*>(ADDR_CAM_MATRIX_POS);
            float fogM  = Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_FOGGYNESS), 0.0f, 1.0f);
            float rainM = rainOverrideActive ? savedEngineRain : Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_RAIN), 0.0f, 1.0f);
            float clearM = (1.0f - fogM) * (1.0f - rainM * 0.90f) * Clamp(1.0f - smoothCloudyAmt * 0.72f, 0.12f, 1.0f);
            float urbM  = ComputeUrbanLightPollution(camM);
            meteorVis   = SmoothStep((nightFm - 0.70f) / 0.25f) * clearM * Lerp(1.0f, 0.18f, urbM);
        }

        // Advance active meteors
        for (int i = 0; i < kMaxMeteors; ++i) {
            Meteor& m = meteors[i];
            if (!m.active) continue;
            m.ageSec += dtSec;
            if (m.speedRad * m.ageSec - m.tailRad >= m.pathRad) m.active = false;
        }

        if (meteorVis > 0.25f) {
            meteorWaitSec -= dtSec * meteorVis;
            if (meteorWaitSec <= 0.0f) {
                meteorWaitSec = RandRange(rngState, 28.0f, 85.0f) / g_Cfg.shootingStarFrequency;
                for (int i = 0; i < kMaxMeteors; ++i) {
                    Meteor& m = meteors[i];
                    if (m.active) continue;
                    float az  = RandRange(rngState, 0.0f, 2.0f * PI);
                    float el  = RandRange(rngState, 26.0f, 66.0f) * DEG2RAD;
                    float ce = std::cos(el), se = std::sin(el), ca = std::cos(az), sa = std::sin(az);
                    m.sx = ce * ca; m.sy = ce * sa; m.sz = se;
                    // Tangent basis at start point
                    float psi = -RandRange(rngState, 35.0f, 145.0f) * DEG2RAD;
                    float cp = std::cos(psi), sp = std::sin(psi);
                    float eAzX = -sa,        eAzY = ca,         eAzZ = 0.0f;
                    float eUpX = -se * ca,   eUpY = -se * sa,   eUpZ = ce;
                    m.tx = cp * eAzX + sp * eUpX;
                    m.ty = cp * eAzY + sp * eUpY;
                    m.tz = cp * eAzZ + sp * eUpZ;
                    bool fireball = (Rand01(rngState) < 0.06f);
                    m.speedRad   = RandRange(rngState, 42.0f, 78.0f) * DEG2RAD;
                    m.pathRad    = (fireball ? RandRange(rngState, 20.0f, 34.0f) : RandRange(rngState, 11.0f, 26.0f)) * DEG2RAD;
                    m.tailRad    = (fireball ? RandRange(rngState, 10.0f, 14.0f) : RandRange(rngState, 5.5f, 9.0f)) * DEG2RAD;
                    m.brightness = fireball ? 1.25f : RandRange(rngState, 0.55f, 1.0f);
                    m.widthMul   = fireball ? 1.6f : 1.0f;
                    float tint = Rand01(rngState);
                    if (tint < 0.80f)      { m.r = 240.0f; m.g = 246.0f; m.b = 255.0f; } // white
                    else if (tint < 0.92f) { m.r = 175.0f; m.g = 255.0f; m.b = 212.0f; } // green-tinted
                    else                   { m.r = 255.0f; m.g = 214.0f; m.b = 168.0f; } // warm
                    m.ageSec = 0.0f;
                    m.active = true;
                    break;
                }
            }
        }
    }

    const char* GetMoonDebugTag() const {
        if (moonDebugMode == 1) return "ON";
        if (moonDebugMode == 2) return "BOOST";
        return "OFF";
    }

    void UpdateDebugHotkeys() {
        if (!g_Cfg.debugMode) return;
        if (*reinterpret_cast<uint8_t*>(ADDR_MENU_ACTIVE) != 0) return;

        // Ignore hotkeys when unfocused
        HWND fg = GetForegroundWindow();
        if (fg) {
            DWORD fgPid = 0;
            GetWindowThreadProcessId(fg, &fgPid);
            if (fgPid != GetCurrentProcessId()) return;
        }

        bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        bool f5   = ctrl && ((GetAsyncKeyState(VK_F5) & 0x8000) != 0);
        bool f7   = ctrl && ((GetAsyncKeyState(VK_F7) & 0x8000) != 0);
        bool f8   = ctrl && ((GetAsyncKeyState(VK_F8) & 0x8000) != 0);
        bool f9   = ctrl && ((GetAsyncKeyState(VK_F9) & 0x8000) != 0);

        if (f5 && !prevF5) {
            RwV3d cam = *reinterpret_cast<RwV3d*>(ADDR_CAM_MATRIX_POS);
            float urban = ComputeUrbanLightPollution(cam);
            float mwDark = ComputeMilkyWayDarkSky(cam);
            char buf[256];
            std::snprintf(buf, sizeof(buf),
                "~y~[ClassicClouds]~w~ %s | ES:%s | Vis:%d/%d | Urban:%.0f%% | MW:%.0f%% | Moon:%.0f%%x%.0f%% | Z:%.0fm",
                lastBiomeTag, GetExtraSunnyMoodTag(), lastVisibleCount, activeCount,
                urban * 100.0f, mwDark * 100.0f,
                GetVanillaMoonWindowAlpha() * 100.0f, GetVanillaMoonPhase01() * 100.0f, cam.z);
            ShowHelp(buf);
            DbgLog("Ctrl+F5: %s", buf);
        }
        if (f7 && !prevF7) {
            ++reshuffleCounter;
            GenerateCloudScatter(static_cast<uint32_t>(GetTickCount64()) ^ (reshuffleCounter * 0x9E3779B9u));
            ShowHelp("~y~[ClassicClouds]~w~ Re-scattered sky, jet-stream cirrus & ExtraSunny mood.");
        }
        if (f8 && !prevF8) {
            int oldCount = g_Cfg.cloudCount;
            LoadIni();
            RebuildCirrusTexSlots();
            ApplyVanillaStarsPatch();
            ApplyVanillaLowCloudsPatch();
            ApplyMoonSize();
            if (g_Cfg.cloudCount != oldCount) {
                ++reshuffleCounter;
                GenerateCloudScatter(static_cast<uint32_t>(GetTickCount64()) ^ (reshuffleCounter * 0x9E3779B9u));
            }
            ShowHelp("~y~[ClassicClouds]~w~ Reloaded ~g~ClassicClouds.ini~w~.");
            DbgLog("Ctrl+F8: Reloaded INI (Deck=%d Intensity=%.2f Stars=%d Low=%d Vol=%d Hor=%d Trails=%d)",
                   g_Cfg.enableCloudDeck ? 1 : 0, g_Cfg.cloudDeckIntensity,
                   g_Cfg.disableVanillaStars ? 1 : 0, g_Cfg.disableVanillaLowClouds ? 1 : 0,
                   g_Cfg.disableVanillaVolumetricClouds ? 1 : 0, g_Cfg.disableVanillaHorizonClouds ? 1 : 0,
                   g_Cfg.disableVanillaPlaneTrails ? 1 : 0);
        }
        if (f9 && !prevF9) {
            moonDebugMode = (moonDebugMode + 1) % 3;
            char buf[192];
            std::snprintf(buf, sizeof(buf),
                "~y~[ClassicClouds]~w~ Moon Rim Debugger: ~b~%s~w~ (Phase=%.0f%%)",
                GetMoonDebugTag(), GetVanillaMoonPhase01() * 100.0f);
            ShowHelp(buf);
            DbgLog("Ctrl+F9: Moon Rim Debugger -> %s", GetMoonDebugTag());
        }

        prevF5 = f5;
        prevF7 = f7;
        prevF8 = f8;
        prevF9 = f9;
    }

    // Per-frame TimeCycle cloud palette
    struct FrameCloudPalette {
        bool  valid = false;
        float skyTopR = 0.0f, skyTopG = 0.0f, skyTopB = 0.0f;
        float skyBotR = 0.0f, skyBotG = 0.0f, skyBotB = 0.0f;
        float dayBotR = 0.0f, dayBotG = 0.0f, dayBotB = 0.0f;
        float dayTopR = 0.0f, dayTopG = 0.0f, dayTopB = 0.0f;
        float sunTintR = 255.0f, sunTintG = 210.0f, sunTintB = 180.0f;
        float overcastSoft = 1.0f;
        float nightF = 0.0f;
    };
    mutable FrameCloudPalette framePal{};

    void BuildFrameCloudPalette(float nightF) const {
        const int16_t* tcSkyTop  = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_SKY_TOP_R);
        const int16_t* tcSkyBot  = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_SKY_BOT_R);
        const int16_t* tcSunCore = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_SUN_CORE_R);
        const int16_t* tcSunCor  = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_SUN_CORONA_R);
        const int16_t* tcFluffy  = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_FLUFFY_CLOUD_R);

        float skyTopR = static_cast<float>(Clamp<int>(tcSkyTop[0], 0, 255));
        float skyTopG = static_cast<float>(Clamp<int>(tcSkyTop[1], 0, 255));
        float skyTopB = static_cast<float>(Clamp<int>(tcSkyTop[2], 0, 255));

        float skyBotR = static_cast<float>(Clamp<int>(tcSkyBot[0], 0, 255));
        float skyBotG = static_cast<float>(Clamp<int>(tcSkyBot[1], 0, 255));
        float skyBotB = static_cast<float>(Clamp<int>(tcSkyBot[2], 0, 255));

        float rawBotR = static_cast<float>(Clamp<int>(tcFluffy[0], 0, 255));
        float rawBotG = static_cast<float>(Clamp<int>(tcFluffy[1], 0, 255));
        float rawBotB = static_cast<float>(Clamp<int>(tcFluffy[2], 0, 255));

        float sunWarmR = Lerp(255.0f, static_cast<float>(Clamp<int>(tcSunCore[0], 140, 255)), 0.35f);
        float sunWarmG = Lerp(252.0f, static_cast<float>(Clamp<int>(tcSunCore[1], 110, 255)), 0.35f);
        float sunWarmB = Lerp(248.0f, static_cast<float>(Clamp<int>(tcSunCore[2],  95, 255)), 0.35f);

        float sunLuma = (static_cast<float>(Clamp<int>(tcSunCore[0], 0, 255)) +
                         static_cast<float>(Clamp<int>(tcSunCore[1], 0, 255)) +
                         static_cast<float>(Clamp<int>(tcSunCore[2], 0, 255))) / 765.0f;
        float overcastSoft = Lerp(0.55f, 1.0f, Clamp(sunLuma * 1.4f, 0.0f, 1.0f));

        bool hasBotCol = (rawBotR + rawBotG + rawBotB) > 25.0f;
        float baseMidR = hasBotCol ? rawBotR : (skyBotR * 0.78f + 35.0f);
        float baseMidG = hasBotCol ? rawBotG : (skyBotG * 0.78f + 35.0f);
        float baseMidB = hasBotCol ? rawBotB : (skyBotB * 0.78f + 38.0f);

        float rainAmt        = Clamp(ReadMem<float>(ADDR_WEATHER_RAIN), 0.0f, 1.0f);
        float overcastFactor = SmoothStep((smoothCloudyAmt - 0.48f) / 0.52f);
        float stormFactor    = Clamp(rainAmt * 0.90f + overcastFactor * 0.60f, 0.0f, 1.0f);
        float stormShade     = g_Cfg.weatherReactiveShapes ? Lerp(1.0f, 0.72f, stormFactor) : 1.0f;
        float fairWeather    = (1.0f - stormFactor) * (1.0f - nightF);
        float crownCeil      = Lerp(255.0f, 255.0f * Tune::dayCrownCeiling, 1.0f - nightF * 0.5f);
        float underBase      = Lerp(Tune::undersideShadow, Clamp(Tune::undersideShadow - 0.14f * Tune::dayUndersideContrast + 0.04f, 0.42f, 0.88f), fairWeather);
        float effUnder       = underBase * stormShade;

        float goldenNow   = GetGoldenHourFactor();
        float middayBoost = fairWeather * (1.0f - goldenNow) * overcastSoft;
        float skyBounceR  = Lerp(Lerp(skyTopR, skyBotR, 0.50f), 178.0f, 0.35f);
        float skyBounceG  = Lerp(Lerp(skyTopG, skyBotG, 0.50f), 192.0f, 0.35f);
        float skyBounceB  = Lerp(Lerp(skyTopB, skyBotB, 0.50f), 218.0f, 0.40f);

        float fairLift  = fairWeather * (1.0f - goldenNow) * 0.12f;
        float liftMidR  = Lerp(baseMidR, Clamp(baseMidR * 0.58f + 100.0f, baseMidR, crownCeil), fairLift);
        float liftMidG  = Lerp(baseMidG, Clamp(baseMidG * 0.58f + 100.0f, baseMidG, crownCeil), fairLift);
        float liftMidB  = Lerp(baseMidB, Clamp(baseMidB * 0.58f + 106.0f, baseMidB, crownCeil + 6.0f), fairLift);

        float rawUnderR = liftMidR * effUnder;
        float rawUnderG = liftMidG * effUnder;
        float rawUnderB = liftMidB * Lerp(effUnder, 1.0f, 0.12f) + 6.0f;

        float botCeilR  = Lerp(168.0f, 178.0f * Tune::dayCrownCeiling, fairWeather);
        float botCeilG  = Lerp(174.0f, 186.0f * Tune::dayCrownCeiling, fairWeather);
        float botCeilB  = Lerp(186.0f, 206.0f * Tune::dayCrownCeiling, fairWeather);

        float dayBotR = Clamp(Lerp(rawUnderR, skyBounceR, middayBoost * 0.28f), 18.0f, botCeilR);
        float dayBotG = Clamp(Lerp(rawUnderG, skyBounceG, middayBoost * 0.26f), 20.0f, botCeilG);
        float dayBotB = Clamp(Lerp(rawUnderB, skyBounceB, middayBoost * 0.24f), 26.0f, botCeilB);

        float crownMix = Clamp(Tune::topSunContrast * overcastSoft + sunbreakStrength * 0.16f, 0.0f, 1.0f);
        float dayTopR = Clamp(Lerp(baseMidR, sunWarmR, crownMix), 45.0f, crownCeil);
        float dayTopG = Clamp(Lerp(baseMidG, sunWarmG, crownMix), 48.0f, crownCeil);
        float dayTopB = Clamp(Lerp(baseMidB, sunWarmB, crownMix), 52.0f, Clamp(crownCeil + 4.0f, 52.0f, 255.0f));

        if (sunbreakStrength > 0.01f && nightF < 0.75f) {
            float sbLift = sunbreakStrength * (1.0f - nightF) * 0.24f;
            dayTopR = Clamp(Lerp(dayTopR, 255.0f, sbLift), 45.0f, 255.0f);
            dayTopG = Clamp(Lerp(dayTopG, 254.0f, sbLift), 48.0f, 255.0f);
            dayTopB = Clamp(Lerp(dayTopB, 255.0f, sbLift * 0.92f), 52.0f, 255.0f);
        }

        if (g_Cfg.enableAlpenglow && Tune::alpenglowStrength > 0.01f) {
            float goldenF = goldenNow * overcastSoft;
            float glowMix = Clamp(goldenF * Tune::alpenglowStrength * 0.58f, 0.0f, 0.72f);
            if (glowMix > 0.01f) {
                float sunZ    = Clamp(ComputeSunDir3D().z, 0.0f, 1.0f);
                float lowSunT = 1.0f - SmoothStep((sunZ - 0.03f) / 0.25f);
                float tcR     = static_cast<float>(Clamp<int>(tcSunCor[0] > 160 ? tcSunCor[0] : 255, 0, 255));
                float tcG     = static_cast<float>(Clamp<int>(tcSunCor[1] > 90  ? tcSunCor[1] : 155, 0, 255));
                float tcB     = static_cast<float>(Clamp<int>(tcSunCor[2] > 60  ? tcSunCor[2] : 105, 0, 255));
                float shiftR  = 255.0f;
                float shiftG  = Lerp(184.0f, 114.0f, lowSunT);
                float shiftB  = Lerp( 98.0f, 140.0f, lowSunT);
                float alpenR  = Lerp(tcR, shiftR, 0.48f);
                float alpenG  = Lerp(tcG, shiftG, 0.48f);
                float alpenB  = Lerp(tcB, shiftB, 0.48f);

                dayBotR = Clamp(Lerp(dayBotR, alpenR, glowMix), 22.0f, 255.0f);
                dayBotG = Clamp(Lerp(dayBotG, alpenG, glowMix), 24.0f, 245.0f);
                dayBotB = Clamp(Lerp(dayBotB, alpenB, glowMix * 0.82f), 26.0f, 235.0f);

                float coolMix = glowMix * 0.35f;
                dayTopR = Lerp(dayTopR, Lerp(skyTopR, dayTopR, 0.55f), coolMix);
                dayTopG = Lerp(dayTopG, Lerp(skyTopG, dayTopG, 0.55f), coolMix);
                dayTopB = Lerp(dayTopB, Lerp(skyTopB + 14.0f, dayTopB, 0.55f), coolMix);
            }
        }

        framePal.valid        = true;
        framePal.skyTopR      = skyTopR;
        framePal.skyTopG      = skyTopG;
        framePal.skyTopB      = skyTopB;
        framePal.skyBotR      = skyBotR;
        framePal.skyBotG      = skyBotG;
        framePal.skyBotB      = skyBotB;
        framePal.dayBotR      = dayBotR;
        framePal.dayBotG      = dayBotG;
        framePal.dayBotB      = dayBotB;
        framePal.dayTopR      = dayTopR;
        framePal.dayTopG      = dayTopG;
        framePal.dayTopB      = dayTopB;
        framePal.sunTintR     = static_cast<float>(Clamp<int>(tcSunCor[0] > 180 ? tcSunCor[0] : 255, 0, 255));
        framePal.sunTintG     = static_cast<float>(Clamp<int>(tcSunCor[1] > 140 ? tcSunCor[1] : 210, 0, 255));
        framePal.sunTintB     = static_cast<float>(Clamp<int>(tcSunCor[2] > 120 ? tcSunCor[2] : 180, 0, 255));
        framePal.overcastSoft = overcastSoft;
        framePal.nightF       = nightF;
    }

    void ComputeCloudPalette(float nightF, float elFrac,
                             float& outBotR, float& outBotG, float& outBotB,
                             float& outTopR, float& outTopG, float& outTopB,
                             float& outSunTintR, float& outSunTintG, float& outSunTintB,
                             float& outOvercastSoft,
                             float& outSkyBotR, float& outSkyBotG, float& outSkyBotB) const {
        if (!framePal.valid || framePal.nightF != nightF) {
            BuildFrameCloudPalette(nightF);
        }
        outSkyBotR      = framePal.skyBotR;
        outSkyBotG      = framePal.skyBotG;
        outSkyBotB      = framePal.skyBotB;
        outSunTintR     = framePal.sunTintR;
        outSunTintG     = framePal.sunTintG;
        outSunTintB     = framePal.sunTintB;
        outOvercastSoft = framePal.overcastSoft;

        float localSkyR = Lerp(framePal.skyBotR, framePal.skyTopR, elFrac);
        float localSkyG = Lerp(framePal.skyBotG, framePal.skyTopG, elFrac);
        float localSkyB = Lerp(framePal.skyBotB, framePal.skyTopB, elFrac);

        float nightBotR = Clamp(localSkyR * Tune::nightCloudShadow, 2.0f, 130.0f);
        float nightBotG = Clamp(localSkyG * Tune::nightCloudShadow, 3.0f, 132.0f);
        float nightBotB = Clamp(localSkyB * Lerp(Tune::nightCloudShadow, 1.0f, 0.12f) + 1.0f, 4.0f, 148.0f);

        float nightTopR = Clamp(localSkyR * Tune::nightSkyBoost + 2.0f, 6.0f, 155.0f);
        float nightTopG = Clamp(localSkyG * Tune::nightSkyBoost + 2.5f, 7.0f, 158.0f);
        float nightTopB = Clamp(localSkyB * Tune::nightSkyBoost + 4.0f, 10.0f, 174.0f);

        outBotR = Lerp(framePal.dayBotR, nightBotR, nightF);
        outBotG = Lerp(framePal.dayBotG, nightBotG, nightF);
        outBotB = Lerp(framePal.dayBotB, nightBotB, nightF);

        outTopR = Lerp(framePal.dayTopR, nightTopR, nightF);
        outTopG = Lerp(framePal.dayTopG, nightTopG, nightF);
        outTopB = Lerp(framePal.dayTopB, nightTopB, nightF);
    }

    // Cloud deck/sea scatter parameters
    void ComputeDeckScatterParams(float camZ, float nightF,
                                  float& outAltT, float& outEffCoverage,
                                  float& outEffBlanketFill, float& outMasterAlpha) const {
        outAltT = 0.0f;
        outEffCoverage = 0.0f;
        outEffBlanketFill = 0.0f;
        outMasterAlpha = 0.0f;

        if (!g_Cfg.enableCloudDeck || g_Cfg.cloudDeckIntensity <= 0.005f) return;
        if (camZ <= g_Cfg.cloudDeckFadeStart) return;

        float altT = SmoothStep((camZ - g_Cfg.cloudDeckFadeStart) / (g_Cfg.cloudDeckFadeEnd - g_Cfg.cloudDeckFadeStart));
        if (altT <= 0.005f) return;

        float baseCoverage = 1.0f;
        float baseFill     = 0.92f;
        if (Tune::cloudDeckWeatherAware) {
            baseCoverage = Clamp(Lerp(0.74f, 1.00f, smoothCoverage), 0.68f, 1.0f);
            baseFill     = Clamp(Lerp(0.56f, 0.96f, smoothCloudyAmt), 0.50f, 0.98f);
        }

        float intensityCovBoost = Lerp(0.65f, 1.15f, Clamp(g_Cfg.cloudDeckIntensity * 0.5f, 0.0f, 1.0f));

        float scatterT    = SmoothStep(altT * 1.15f);
        outAltT           = altT;
        outEffCoverage    = Clamp(baseCoverage * intensityCovBoost * Lerp(0.10f, 1.0f, scatterT), 0.0f, 1.0f);
        outEffBlanketFill = Clamp(baseFill * g_Cfg.cloudDeckIntensity * (altT * altT), 0.0f, 1.0f);

        float lowerDeckVis = Tune::cloudDeckWeatherAware ? smoothLowerSkyFade : 1.0f;
        float nightDeckVis = Lerp(1.0f, Clamp(g_Cfg.nightAlphaMult * 1.45f, 0.25f, 0.75f), nightF);
        outMasterAlpha     = Clamp(static_cast<float>(Tune::cloudDeckOpacity) * g_Cfg.cloudDeckIntensity * SmoothStep(altT * 1.35f) * nightDeckVis * lowerDeckVis, 0.0f, 255.0f);
    }

    // Moon rim direction, window, and phase
    void ComputeMoonRimLighting(float nightF, float overcastSoft, RwV3d& outMoonDir, float& outRimAmt) const {
        outMoonDir = GetVanillaMoonDir3D();
        outRimAmt  = 0.0f;
        if (!g_Cfg.enableMoonlitClouds && moonDebugMode == 0) return;

        float effNight = nightF;
        if (moonDebugMode > 0) {
            effNight = (moonDebugMode == 2) ? 1.0f : Clamp(nightF + 0.78f, 0.78f, 1.0f);
        }
        if (effNight <= 0.25f) return;

        float clearGate = (moonDebugMode > 0) ? 1.0f : (1.0f - SmoothStep((smoothCloudyAmt - 0.58f) / 0.32f));
        if (clearGate <= 0.01f) return;

        float moonWin = (moonDebugMode > 0) ? 1.0f : GetVanillaMoonWindowAlpha();
        if (moonWin <= 0.01f) return;

        float moonPhase = (moonDebugMode == 2) ? 1.0f : GetVanillaMoonPhase01();
        float phaseScale = 0.15f + 0.85f * moonPhase;

        if (moonDebugMode > 0) {
            // Debug moon position
            const float* camMat = reinterpret_cast<const float*>(0xB6F99C);
            float fwdX = camMat[4];
            float fwdY = camMat[5];
            float camAz = (std::fabs(fwdX) + std::fabs(fwdY) > 0.001f) ? std::atan2(fwdY, fwdX) : 0.0f;
            float mAz   = camAz + 0.72f;
            float mEl   = 34.0f * DEG2RAD;
            outMoonDir  = { std::cos(mAz) * std::cos(mEl), std::sin(mAz) * std::cos(mEl), std::sin(mEl) };
        } else {
            outMoonDir = GetVanillaMoonDir3D();
        }

        float nightT   = SmoothStep((effNight - 0.25f) / 0.45f);
        float dbgMult  = (moonDebugMode == 2) ? 2.6f : ((moonDebugMode == 1) ? 1.45f : 1.0f);
        float str      = (Tune::moonlightRimStrength > 0.01f) ? Tune::moonlightRimStrength : ((moonDebugMode > 0) ? 0.22f : 0.0f);
        outRimAmt      = Clamp(nightT * moonWin * phaseScale * clearGate * str * dbgMult * Lerp(0.65f, 1.0f, overcastSoft), 0.0f, 0.72f);
    }

    // Pass A: Sky dome, cirrus, outer sea, night sky
    void RenderSkyDome() {
        if (!g_Cfg.enabled || !txdLoaded || cloudTexCount <= 0) return;
        if (!CanSeeOutside()) return;

        IDirect3DDevice9* dev = GetD3D9Device();
        if (!dev || dev != boundDevice || dev->TestCooperativeLevel() != D3D_OK) return;

        float foggy      = Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_FOGGYNESS), 0.0f, 1.0f);
        float extraSunny = Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_EXTRA_SUNNY), 0.0f, 1.0f);
        float cloudCov   = Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_CLOUD_COVERAGE), 0.0f, 1.0f);
        float nightF     = GetNightFactor();
        BuildFrameCloudPalette(nightF);

        float tcCloudA = Clamp(*reinterpret_cast<float*>(ADDR_TC_CURR_COLOURS + OFF_TC_CLOUD_ALPHA), 0.0f, 255.0f);
        float activeCoverage   = Tune::weatherDrivenCoverage ? Clamp(smoothCoverage, 0.05f, 1.0f) : 1.0f;
        float weatherSizeBoost = Lerp(1.0f, Tune::cloudySizeBoost, Clamp(smoothCloudyAmt, 0.0f, 1.0f));

        float sunnyFactor = 1.0f - extraSunny * (1.0f - Tune::extraSunnyAlphaFactor);
        float fogFactor   = 1.0f - foggy;
        float weatherVis  = (sunnyFactor < fogFactor) ? sunnyFactor : fogFactor;

        if (Tune::useTimecycCloudAlpha) {
            float tcFactor = Clamp(0.55f + 0.55f * (tcCloudA / 140.0f), 0.55f, 1.10f);
            weatherVis *= tcFactor;
        }

        float nightVis = Lerp(1.0f, g_Cfg.nightAlphaMult, nightF);
        float dayAScale = Lerp(Tune::dayAlphaScale, 1.0f, nightF);
        float alphaF   = static_cast<float>(Tune::baseAlpha) * g_Cfg.domeCloudIntensity * dayAScale * Clamp(weatherVis, 0.0f, 1.15f) * nightVis * smoothLowerSkyFade;

        RwV3d camPos = *reinterpret_cast<RwV3d*>(ADDR_CAM_MATRIX_POS);
        float altFade = 1.0f;
        if (Tune::enableAltitudeFade && camPos.z > Tune::altitudeFadeStart) {
            float fadeT = (camPos.z - Tune::altitudeFadeStart) / (Tune::altitudeFadeEnd - Tune::altitudeFadeStart);
            altFade = 1.0f - SmoothStep(fadeT);
        }

        int fluffyAlpha = Clamp(static_cast<int>(std::round(alphaF)), 0, 255);

        int32_t swI = *reinterpret_cast<int32_t*>(ADDR_RS_GLOBAL_WIDTH);
        int32_t shI = *reinterpret_cast<int32_t*>(ADDR_RS_GLOBAL_HEIGHT);
        float sw = static_cast<float>(swI > 0 ? swI : 1280);
        float sh = static_cast<float>(shI > 0 ? shI : 720);

        float sunX = *reinterpret_cast<float*>(ADDR_SUN_SCREEN_X);
        float sunY = *reinterpret_cast<float*>(ADDR_SUN_SCREEN_Y);
        *reinterpret_cast<uint8_t*>(ADDR_SUN_BLOCKED_BY_CLOUDS) = 0;

        int domeQCount  = 0;
        int outerCCount = 0;
        int hilitVCount = 0;
        int visCount    = 0;

        // 1. Upper sky dome formations
        if (fluffyAlpha > 2) {
            float distLimit   = 0.38f * sw;
            float blockDist   = 0.08f * sw;
            float baseRadius  = 14.5f * g_Cfg.cloudSizeScale * weatherSizeBoost;
            float hilitRadius = 9.0f  * g_Cfg.cloudSizeScale * weatherSizeBoost;
            float sunFade     = (1.0f - nightF) * Tune::sunHighlightIntensity;

            // Weather-reactive width/height scaling
            float rainAmt    = Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_RAIN), 0.0f, 1.0f);
            float stormShape = g_Cfg.weatherReactiveShapes
                               ? Clamp((smoothCloudyAmt * 0.65f > rainAmt) ? (smoothCloudyAmt * 0.65f) : rainAmt, 0.0f, 1.0f)
                               : 0.0f;
            float stormWidthMult  = Lerp(1.0f, 1.24f, stormShape);
            float stormHeightMult = Lerp(1.0f, 0.88f, stormShape);

            // Sun direction and wind shear inputs
            RwV3d sunDir3D   = ComputeSunDir3D();
            float windRaw    = Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_WIND), 0.0f, 2.5f);
            float biomeScale = (extraSunnyMood == ES_MOOD_CLEAR || extraSunnyMood == ES_MOOD_CIRRUS_ONLY)
                               ? (1.0f - SmoothStep((extraSunny - 0.1f) / 0.6f)) : 1.0f;

            for (int i = 0; i < activeCount; ++i) {
                const CloudFormation& fm = formations[i];

                float fmtRot = static_cast<float>(std::fmod(cloudRotation * static_cast<double>(fm.driftMult), 2.0 * static_cast<double>(PI)));
                float baseAz = fm.azimuthRad + fmtRot;

                float covFade = 1.0f;
                if (Tune::weatherDrivenCoverage) {
                    // Per-formation biome bias
                    float lookWx  = camPos.x + std::cos(baseAz) * 680.0f;
                    float lookWy  = camPos.y + std::sin(baseAz) * 680.0f;
                    float spBias  = ComputeSpatialMarineFactor(lookWx, lookWy) * 0.68f * biomeScale;
                    float locCov  = Clamp(activeCoverage + spBias, 0.0f, 1.0f);

                    covFade = SmoothStep((locCov - fm.weatherThreshold + 0.14f) / 0.22f);
                    if (fm.archetype == ARCH_HERO_CUMULUS || fm.archetype == ARCH_GIANT_BANK || fm.archetype == ARCH_HORIZON_BANK) {
                        covFade *= smoothBigFmtFade;
                    }
                    if (covFade <= 0.01f) continue;
                }
                float moodSizeScale = Lerp(0.76f, 1.0f, smoothBigFmtFade);

                float lifeFade = 1.0f;
                float fadeDur  = Tune::cloudFadeSeconds;
                if (g_Cfg.dynamicSkyEvolution && fm.lifetimeSec > fadeDur * 2.0f) {
                    float fadeIn  = SmoothStep(fm.ageSec / fadeDur);
                    float fadeOut = SmoothStep((fm.lifetimeSec - fm.ageSec) / fadeDur);
                    lifeFade = (fadeIn < fadeOut) ? fadeIn : fadeOut;
                    if (lifeFade <= 0.01f) continue;
                }

                bool fmtVisible = false;

                // High-altitude dome fade
                float fmtAltFade = altFade;
                if (altFade < 0.999f && Tune::highAltitudeUpperCloudMin > 0.01f && fm.archetype != ARCH_HORIZON_BANK) {
                    float upperBlend = SmoothStep((fm.elevDeg - 22.0f) / 24.0f);
                    float typeBoost  = (fm.archetype == ARCH_CIRRUS_WISP || fm.archetype == ARCH_ALTOCUMULUS) ? 1.25f : 0.85f;
                    float highFloor  = Clamp(Tune::highAltitudeUpperCloudMin * upperBlend * typeBoost, 0.0f, 0.85f);
                    fmtAltFade       = Lerp(highFloor, 1.0f, altFade);
                }
                if (fmtAltFade <= 0.01f) continue;

                float elFrac    = Clamp((fm.elevDeg - Tune::minElevationDeg) / (Tune::maxElevationDeg - Tune::minElevationDeg + 0.01f), 0.0f, 1.0f);
                float horizSoft = Lerp(0.84f, 1.0f, SmoothStep(elFrac * 2.5f));

                float colBotR, colBotG, colBotB, colTopR, colTopG, colTopB;
                float sunTintR, sunTintG, sunTintB, overcastSoft;
                float skyBotR, skyBotG, skyBotB;
                ComputeCloudPalette(nightF, elFrac,
                                    colBotR, colBotG, colBotB, colTopR, colTopG, colTopB,
                                    sunTintR, sunTintG, sunTintB, overcastSoft,
                                    skyBotR, skyBotG, skyBotB);
                float sunSideBase = (1.0f - nightF) * overcastSoft * Tune::sunSideTintStrength;

                // Per-formation moon rim
                RwV3d moonDir3D{};
                float moonRimAmt = 0.0f;
                ComputeMoonRimLighting(nightF, overcastSoft, moonDir3D, moonRimAmt);

                bool canShear = g_Cfg.enableCloudWindShear &&
                                (fm.archetype != ARCH_CIRRUS_WISP && fm.archetype != ARCH_ALTOCUMULUS);

                for (int p = 0; p < fm.puffCount; ++p) {
                    const CloudPuff& pf = fm.puffs[p];

                    // Wind shear and anvil spread
                    float shearAz      = 0.0f;
                    float anvilStretch = 1.0f;
                    float anvilFlatten = 1.0f;
                    if (canShear && pf.shadeBias > 0.30f) {
                        float crownT = SmoothStep((pf.shadeBias - 0.30f) / 0.70f);
                        shearAz = windRaw * 0.024f * crownT * Lerp(0.65f, 1.35f, stormShape);
                        if (stormShape > 0.25f && pf.shadeBias > 0.72f) {
                            float anvilT = stormShape * SmoothStep((pf.shadeBias - 0.72f) / 0.28f);
                            anvilStretch = 1.0f + anvilT * 0.56f;
                            anvilFlatten = 1.0f - anvilT * 0.20f;
                            shearAz     *= (1.0f + anvilT * 0.35f);
                        }
                    }

                    float az      = baseAz + pf.azOffsetRad + shearAz;
                    float elevDeg = Clamp(fm.elevDeg + pf.elOffsetDeg, 5.0f, 84.0f);
                    float elevRad = elevDeg * DEG2RAD;
                    float cosE    = std::cos(elevRad);
                    float sinE    = std::sin(elevRad);

                    RwV3d puffDir3D = { std::cos(az) * cosE, std::sin(az) * cosE, sinE };
                    RwV3d worldPos = {
                        camPos.x + puffDir3D.x * kDomeRadius,
                        camPos.y + puffDir3D.y * kDomeRadius,
                        camPos.z + puffDir3D.z * kDomeRadius
                    };

                    RwV3d spCenter{};
                    float szx = 0.0f, szy = 0.0f;
                    bool centerOnScreen = SpriteCalcScreenCoors(worldPos, &spCenter, &szx, &szy) && (spCenter.z > 1.0f);

                    // Top/bottom vertex shading weights
                    float topMix   = Clamp(pf.shadeBias * 0.80f + 0.34f, 0.0f, 1.0f);
                    float botMix   = Clamp(pf.shadeBias * 0.28f + 0.04f, 0.0f, 0.46f);

                    float puffTopR = Lerp(colBotR, colTopR, topMix);
                    float puffTopG = Lerp(colBotG, colTopG, topMix);
                    float puffTopB = Lerp(colBotB, colTopB, topMix);

                    float puffBotR = Lerp(colBotR, colTopR, botMix);
                    float puffBotG = Lerp(colBotG, colTopG, botMix);
                    float puffBotB = Lerp(colBotB, colTopB, botMix);

                    // Core ambient occlusion
                    float coreAlphaGain = 1.0f;
                    if (Tune::cumulusCoreOcclusion > 0.005f && pf.coreOcclusion > 0.005f) {
                        float occStrength = pf.coreOcclusion * Tune::cumulusCoreOcclusion * Lerp(1.0f, 0.35f, nightF);
                        float occMul      = Clamp(1.0f - occStrength, 0.55f, 1.0f);
                        float occMulBlue  = Lerp(1.0f, occMul, 0.85f);
                        puffTopR *= occMul;      puffTopG *= occMul;      puffTopB *= occMulBlue;
                        puffBotR *= occMul;      puffBotG *= occMul;      puffBotB *= occMulBlue;
                        coreAlphaGain = 1.0f + occStrength * 0.85f;
                    }

                    float sunDist = 1e6f;
                    if (centerOnScreen) {
                        float toSunX = sunX - spCenter.x;
                        float toSunY = sunY - spCenter.y;
                        sunDist = std::sqrt(toSunX * toSunX + toSunY * toSunY);
                    }

                    float hi = 0.0f;
                    if (centerOnScreen && sunFade > 0.01f && sunDist < distLimit) {
                        float clearSky = 1.0f - ((foggy > cloudCov) ? foggy : cloudCov);
                        hi = Clamp(clearSky * (1.0f - sunDist / distLimit) * sunFade, 0.0f, 1.0f);

                        puffTopR = Lerp(puffTopR, sunTintR, hi * 0.68f);
                        puffTopG = Lerp(puffTopG, sunTintG, hi * 0.68f);
                        puffTopB = Lerp(puffTopB, sunTintB, hi * 0.68f);
                        puffBotR = Lerp(puffBotR, sunTintR, hi * 0.16f);
                        puffBotG = Lerp(puffBotG, sunTintG, hi * 0.16f);
                        puffBotB = Lerp(puffBotB, sunTintB, hi * 0.16f);

                        if (sunDist < blockDist) {
                            *reinterpret_cast<uint8_t*>(ADDR_SUN_BLOCKED_BY_CLOUDS) = 1;
                        }
                    }

                    RwV3d activeLightDir   = sunDir3D;
                    float activeSideAmt    = sunSideBase;
                    float activeTintR      = sunTintR;
                    float activeTintG      = sunTintG;
                    float activeTintB      = sunTintB;

                    // Near-sun vertex rim tint
                    if (nightF < 0.92f) {
                        float sunAlign = puffDir3D.x * sunDir3D.x + puffDir3D.y * sunDir3D.y + puffDir3D.z * sunDir3D.z;
                        if (sunAlign > 0.72f) {
                            float nearSunRim = SmoothStep((sunAlign - 0.72f) / 0.26f) * (1.0f - nightF) * (1.0f - foggy * 0.85f) * overcastSoft;
                            float bloomGain  = g_Cfg.enableSunEdgeBloom ? Lerp(0.8f, 1.35f, Clamp(Tune::sunEdgeBloomStrength * 0.55f, 0.0f, 1.0f)) : 0.8f;
                            activeSideAmt    = Clamp(activeSideAmt + nearSunRim * 0.36f * bloomGain, 0.0f, 0.88f);
                            activeTintR      = Lerp(activeTintR, 255.0f, nearSunRim * 0.45f);
                            activeTintG      = Lerp(activeTintG, 252.0f, nearSunRim * 0.42f);
                            activeTintB      = Lerp(activeTintB, 244.0f, nearSunRim * 0.36f);
                        }
                    }

                    // Moonlight rim and localized halo
                    float moonHaloBoost = 0.0f;
                    if (moonRimAmt > activeSideAmt) {
                        activeLightDir = moonDir3D;
                        activeSideAmt  = moonRimAmt;
                        activeTintR    = 182.0f;
                        activeTintG    = 204.0f;
                        activeTintB    = 238.0f;
                    }
                    if ((g_Cfg.enableMoonlitClouds || moonDebugMode > 0) && Tune::moonCloudGlowStrength > 0.01f && (nightF > 0.25f || moonDebugMode > 0)) {
                        float mWin   = (moonDebugMode > 0) ? 1.0f : GetVanillaMoonWindowAlpha();
                        float mPhase = (moonDebugMode == 2) ? 1.0f : GetVanillaMoonPhase01();
                        float mClear = (moonDebugMode > 0) ? 1.0f : (1.0f - foggy * 0.85f);
                        if (mWin > 0.01f && mClear > 0.01f) {
                            float cosR = std::cos(Tune::moonCloudGlowRadiusDeg * DEG2RAD);
                            float dotM = puffDir3D.x * moonDir3D.x + puffDir3D.y * moonDir3D.y + puffDir3D.z * moonDir3D.z;
                            if (dotM > cosR) {
                                float haloT = SmoothStep((dotM - cosR) / (1.0f - cosR + 1e-4f));
                                float effNightM = (moonDebugMode > 0) ? 1.0f : SmoothStep((nightF - 0.25f) / 0.45f);
                                float phaseGain = 0.10f + 0.90f * mPhase;
                                float dbgGlow   = (moonDebugMode == 2) ? 1.8f : ((moonDebugMode == 1) ? 1.25f : 1.0f);
                                moonHaloBoost   = Clamp(haloT * haloT * effNightM * mWin * phaseGain * mClear * Tune::moonCloudGlowStrength * dbgGlow, 0.0f, 1.35f);
                                float tintMix   = Clamp(moonHaloBoost * 0.62f, 0.0f, 0.82f);
                                puffTopR = Lerp(puffTopR, 210.0f, tintMix);
                                puffTopG = Lerp(puffTopG, 224.0f, tintMix);
                                puffTopB = Lerp(puffTopB, 248.0f, tintMix);
                                puffBotR = Lerp(puffBotR, 148.0f, tintMix * 0.68f);
                                puffBotG = Lerp(puffBotG, 166.0f, tintMix * 0.68f);
                                puffBotB = Lerp(puffBotB, 202.0f, tintMix * 0.68f);
                                activeLightDir = moonDir3D;
                                activeSideAmt  = (activeSideAmt > haloT * 0.65f) ? activeSideAmt : Clamp(haloT * 0.65f * mWin * phaseGain, 0.0f, 0.72f);
                                activeTintR    = 212.0f;
                                activeTintG    = 226.0f;
                                activeTintB    = 250.0f;
                            }
                        }
                    }

                    // Sheet lightning flash
                    float flashBoost = 0.0f;
                    if (lightningIntensity > 0.01f && g_Cfg.enableStormLightning) {
                        float dAz = std::fabs(std::fmod(az - lightningAzRad + 3.0f * PI, 2.0f * PI) - PI);
                        float angFalloff = 1.0f - SmoothStep(dAz / 1.15f);
                        if (angFalloff > 0.01f) {
                            flashBoost = Clamp(lightningIntensity * angFalloff * Tune::stormLightningStrength * 0.92f, 0.0f, 0.95f);
                            puffTopR = Lerp(puffTopR, 220.0f, flashBoost);
                            puffTopG = Lerp(puffTopG, 236.0f, flashBoost);
                            puffTopB = Lerp(puffTopB, 255.0f, flashBoost);
                            puffBotR = Lerp(puffBotR, 185.0f, flashBoost * 0.85f);
                            puffBotG = Lerp(puffBotG, 208.0f, flashBoost * 0.85f);
                            puffBotB = Lerp(puffBotB, 245.0f, flashBoost * 0.90f);
                        }
                    }

                    float alphaBoost = (1.0f + flashBoost * 0.55f + moonHaloBoost * 0.42f) * coreAlphaGain;
                    uint8_t cAlpha = static_cast<uint8_t>(Clamp<int>(
                        static_cast<int>(std::round(static_cast<float>(fluffyAlpha) * fmtAltFade * fm.alphaMult * pf.alphaScale * horizSoft * covFade * lifeFade * alphaBoost)),
                        0, 255));
                    if (cAlpha <= 1) continue;

                    float r3d  = baseRadius * fm.sizeMult * pf.sizeScale * moodSizeScale;
                    float hw3d = r3d * pf.aspectScale * stormWidthMult * anvilStretch;
                    float hh3d = r3d * stormHeightMult * anvilFlatten;
                    uint8_t texIdx = static_cast<uint8_t>(static_cast<int>(pf.texSlot) % cloudTexCount);

                    uint8_t puffTier = (pf.shadeBias < 0.30f) ? 0u : ((pf.shadeBias < 0.70f) ? 1u : 2u);
                    if (CacheDomeTangentQuad3D(g_DomeCache, domeQCount, kMaxTotalPuffs, texIdx,
                                               camPos, az, elevRad, hw3d, hh3d, pf.rotOffsetRad, pf.flipU,
                                               cAlpha,
                                               puffTopR, puffTopG, puffTopB,
                                               puffBotR, puffBotG, puffBotB,
                                               activeLightDir, activeSideAmt,
                                               activeTintR, activeTintG, activeTintB,
                                               puffTier)) {
                        if (centerOnScreen) fmtVisible = true;

                        if (texCloudHilit && hi > 0.03f && (p == fm.puffCount - 1)) {
                            // Sun-edge highlight bloom
                            float edgeBloom = 0.0f;
                            if (g_Cfg.enableSunEdgeBloom && Tune::sunEdgeBloomStrength > 0.01f && sunFade > 0.01f) {
                                float normDist = sunDist / (sw + 1.0f);
                                float rimPeak = 1.0f - SmoothStep(std::fabs(normDist - 0.09f) / 0.14f);
                                edgeBloom = rimPeak * (1.0f - nightF) * (1.0f - foggy) * Tune::sunEdgeBloomStrength;
                            }
                            float hiScaled = Clamp((hi * 0.72f + edgeBloom * 0.48f) * Tune::dayCrownCeiling * (static_cast<float>(cAlpha) / 165.0f), 0.0f, 0.85f);
                            float hr = Clamp(Lerp(185.0f, sunTintR, Clamp(edgeBloom, 0.0f, 0.85f)) * hiScaled, 0.0f, 255.0f);
                            float hg = Clamp(Lerp(135.0f, sunTintG, Clamp(edgeBloom, 0.0f, 0.85f)) * hiScaled, 0.0f, 255.0f);
                            float hb = Clamp(Lerp(85.0f,  sunTintB, Clamp(edgeBloom, 0.0f, 0.85f)) * hiScaled, 0.0f, 255.0f);
                            float bloomScale = 1.0f + edgeBloom * 0.22f;
                            float hr3d = hilitRadius * fm.sizeMult * pf.sizeScale * bloomScale;
                            EmitDomeTangentQuad3D(g_HilitVerts, hilitVCount, kMaxFormations * 6,
                                                  camPos, az, elevRad, hr3d * pf.aspectScale * stormWidthMult, hr3d * stormHeightMult,
                                                  pf.rotOffsetRad, pf.flipU,
                                                  255, hr, hg, hb, hr, hg, hb,
                                                  sunDir3D, 0.0f, 255.0f, 255.0f, 255.0f);
                        }
                    }
                }
                if (fmtVisible) ++visCount;
            }
        }
        lastVisibleCount = visCount;

        // 2. Outer horizontal cloud sea
        float deckAltT = 0.0f, deckEffCov = 0.0f, deckEffFill = 0.0f, deckMasterA = 0.0f;
        ComputeDeckScatterParams(camPos.z, nightF, deckAltT, deckEffCov, deckEffFill, deckMasterA);

        if (g_Cfg.enableOuterCloudSea && deckMasterA > 2.0f && deckEffCov > 0.01f) {
            float farClip     = GetActiveFarClip();
            float maxSafeDrop = Clamp(farClip * 0.42f, 110.0f, 520.0f);
            float deckZ       = g_Cfg.cloudDeckAltitude;
            if (camPos.z - deckZ > maxSafeDrop) {
                deckZ = camPos.z - maxSafeDrop;
            }

            float colBotR, colBotG, colBotB, colTopR, colTopG, colTopB;
            float sunTintR, sunTintG, sunTintB, overcastSoft;
            float skyBotR, skyBotG, skyBotB;
            ComputeCloudPalette(nightF, 0.18f,
                                colBotR, colBotG, colBotB, colTopR, colTopG, colTopB,
                                sunTintR, sunTintG, sunTintB, overcastSoft,
                                skyBotR, skyBotG, skyBotB);

            float outerBotR = Lerp(colBotR, Clamp(skyBotR * 1.04f, 0.0f, 255.0f), nightF * 0.85f);
            float outerBotG = Lerp(colBotG, Clamp(skyBotG * 1.04f, 0.0f, 255.0f), nightF * 0.85f);
            float outerBotB = Lerp(colBotB, Clamp(skyBotB * 1.06f, 0.0f, 255.0f), nightF * 0.85f);
            float outerTopR = Lerp(colTopR, Clamp(skyBotR * 1.15f + 2.0f, 0.0f, 255.0f), nightF * 0.85f);
            float outerTopG = Lerp(colTopG, Clamp(skyBotG * 1.15f + 2.0f, 0.0f, 255.0f), nightF * 0.85f);
            float outerTopB = Lerp(colTopB, Clamp(skyBotB * 1.18f + 2.0f, 0.0f, 255.0f), nightF * 0.85f);

            float outerCellSize  = Clamp(Tune::cloudDeckCellSize * 5.2f, 520.0f, 820.0f);
            float outerMaxRad    = outerCellSize * (static_cast<float>(kOuterSeaGridHalf) + 0.5f);
            float descentScale   = Lerp(0.75f, 1.0f, deckAltT);
            float nightAlphaSoft = Lerp(1.0f, 0.65f, nightF);

            float shiftedX = camPos.x - deckWindOffsetX;
            float shiftedY = camPos.y - deckWindOffsetY;
            int32_t centerGx = static_cast<int32_t>(std::floor(shiftedX / outerCellSize));
            int32_t centerGy = static_cast<int32_t>(std::floor(shiftedY / outerCellSize));

            for (int32_t dy = -kOuterSeaGridHalf; dy <= kOuterSeaGridHalf && outerCCount < kMaxCellCache; ++dy) {
                for (int32_t dx = -kOuterSeaGridHalf; dx <= kOuterSeaGridHalf && outerCCount < kMaxCellCache; ++dx) {
                    int32_t gx = centerGx + dx;
                    int32_t gy = centerGy + dy;

                    uint32_t h0 = HashGridCell(gx, gy, 11u);
                    uint32_t h1 = HashGridCell(gx, gy, 17u);
                    uint32_t h2 = HashGridCell(gx, gy, 23u);

                    float jitterX = (Hash01(h1) - 0.5f) * outerCellSize * 0.45f;
                    float jitterY = (Hash01(h2) - 0.5f) * outerCellSize * 0.45f;
                    float wx = (static_cast<float>(gx) + 0.5f) * outerCellSize + jitterX + deckWindOffsetX;
                    float wy = (static_cast<float>(gy) + 0.5f) * outerCellSize + jitterY + deckWindOffsetY;

                    float distX = wx - camPos.x;
                    float distY = wy - camPos.y;
                    float distH = std::sqrt(distX * distX + distY * distY);
                    if (distH > outerMaxRad) continue;

                    float wave        = EvalDeckMacroWave(wx - deckWindOffsetX, wy - deckWindOffsetY);
                    float wave01      = 0.5f + 0.5f * wave;
                    float cellThresh  = Lerp(Hash01(h0), 1.0f - wave01, 0.65f);
                    float spCov       = Tune::cloudDeckWeatherAware
                                        ? Clamp(deckEffCov + ComputeSpatialMarineFactor(wx, wy) * smoothLowerSkyFade, 0.0f, 1.0f)
                                        : deckEffCov;
                    float covFade     = SmoothStep((spCov - cellThresh + 0.22f) / 0.30f);
                    if (covFade <= 0.01f) continue;

                    float waveH       = wave * 32.0f + (Hash01(h0 >> 3) - 0.5f) * 14.0f;
                    float wzTop       = deckZ + waveH;
                    float grazingFade = ComputeGrazingFade(camPos.z, wzTop, distH);
                    if (grazingFade <= 0.01f) continue;

                    float farHandoff = SmoothStep((distH - farClip * 0.65f) / (farClip * 0.40f + 1.0f));
                    float colorHaze  = SmoothStep((distH - farClip * 0.40f) / (outerMaxRad * 0.52f));
                    float edgeFade   = 1.0f - SmoothStep((distH - outerMaxRad * 0.46f) / (outerMaxRad * 0.54f));
                    float finalFade  = farHandoff * edgeFade * grazingFade * nightAlphaSoft;
                    if (finalFade <= 0.01f) continue;

                    float sizeVar = Lerp(0.92f, 1.38f, Hash01(h2 >> 4)) * descentScale;
                    DeckCellCache cell{};
                    cell.wx      = wx;
                    cell.wy      = wy;
                    cell.wzBase  = deckZ - 26.0f + waveH * 0.45f;
                    cell.wzTop   = wzTop;
                    cell.topOffX = (Hash01(h0 >> 6) - 0.5f) * 85.0f;
                    cell.topOffY = (Hash01(h1 >> 6) - 0.5f) * 85.0f;
                    cell.rBase   = outerCellSize * 1.46f * sizeVar;
                    cell.rTop    = outerCellSize * 1.12f * sizeVar;
                    cell.rot     = Hash01(h1 >> 4) * 2.0f * PI;
                    cell.tex0    = static_cast<uint8_t>(h1 % static_cast<uint32_t>(cloudTexCount));
                    cell.tex1    = static_cast<uint8_t>(h2 % static_cast<uint32_t>(cloudTexCount));
                    cell.flags   = (((h0 & 1u) != 0) ? 4u : 0u) | 16u;

                    if (deckEffFill > 0.04f) {
                        uint8_t baseA = static_cast<uint8_t>(Clamp<int>(
                            static_cast<int>(std::round(deckMasterA * 0.86f * deckEffFill * finalFade * covFade)), 0, 235));
                        if (baseA > 1) {
                            float br = Lerp(outerBotR * 0.84f, skyBotR, colorHaze);
                            float bg = Lerp(outerBotG * 0.85f, skyBotG, colorHaze);
                            float bb = Lerp(outerBotB * 0.88f, skyBotB, colorHaze);
                            cell.cBase  = MakeColorRGB(baseA, br, bg, bb);
                            cell.flags |= 1u;
                        }
                    }

                    uint8_t topA = static_cast<uint8_t>(Clamp<int>(
                        static_cast<int>(std::round(deckMasterA * 0.82f * finalFade * covFade)), 0, 230));
                    if (topA > 1) {
                        float crownShade = Lerp(0.28f, 0.88f, wave01 * 0.72f + Hash01(h2 >> 8) * 0.28f);
                        float tr = Lerp(Lerp(outerBotR, outerTopR, crownShade), skyBotR, colorHaze);
                        float tg = Lerp(Lerp(outerBotG, outerTopG, crownShade), skyBotG, colorHaze);
                        float tb = Lerp(Lerp(outerBotB, outerTopB, crownShade), skyBotB, colorHaze);
                        cell.cTop   = MakeColorRGB(topA, tr, tg, tb);
                        cell.flags |= 2u;
                    }

                    if ((cell.flags & 3u) != 0) {
                        g_CellCache[outerCCount++] = cell;
                    }
                }
            }
        }


        // 3. Cirrus canopy
        int cirrusQCount = 0;
        if (g_Cfg.enableCirrusCanopy && g_Cfg.cirrusOpacity > 0.01f && cirrusTexCount > 0 && smoothCirrusSkyFade > 0.01f) {
            float rainNow      = rainOverrideActive ? savedEngineRain : Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_RAIN), 0.0f, 1.0f);
            float cirrusAtmVis = (1.0f - foggy * 0.88f) * (1.0f - rainNow * 0.65f) * Lerp(1.0f, 0.42f, SmoothStep((smoothCloudyAmt - 0.55f) / 0.45f));
            float cirrusNight  = Lerp(1.0f, Clamp(g_Cfg.nightAlphaMult * 0.68f, 0.12f, 0.40f), nightF);
            float cirrusBaseA  = 168.0f * g_Cfg.cirrusOpacity * cirrusAtmVis * cirrusNight * smoothCirrusSkyFade * smoothCirrusOnlyBoost;

            if (cirrusBaseA > 2.0f) {
                float cBotR, cBotG, cBotB, cTopR, cTopG, cTopB;
                float cSunR, cSunG, cSunB, cOverSoft, cSkyBotR, cSkyBotG, cSkyBotB;
                ComputeCloudPalette(nightF, 0.88f,
                                    cBotR, cBotG, cBotB, cTopR, cTopG, cTopB,
                                    cSunR, cSunG, cSunB, cOverSoft,
                                    cSkyBotR, cSkyBotG, cSkyBotB);

                // Cirrus lighting
                float dayIceR = Lerp(cTopR, 255.0f, 0.46f * cOverSoft);
                float dayIceG = Lerp(cTopG, 254.0f, 0.44f * cOverSoft);
                float dayIceB = Lerp(cTopB, 255.0f, 0.40f * cOverSoft);

                const int16_t* tcSkyTopCir = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_SKY_TOP_R);
                float cSkyTopR = static_cast<float>(Clamp<int>(tcSkyTopCir[0], 0, 255));
                float cSkyTopG = static_cast<float>(Clamp<int>(tcSkyTopCir[1], 0, 255));
                float cSkyTopB = static_cast<float>(Clamp<int>(tcSkyTopCir[2], 0, 255));

                RwV3d cSunDir3D = ComputeSunDir3D();
                if (g_Cfg.enableAlpenglow && Tune::alpenglowStrength > 0.01f) {
                    float goldenF = GetCirrusGoldenHourFactor() * cOverSoft;
                    float glowW   = Clamp(goldenF * Tune::alpenglowStrength * 0.76f, 0.0f, 0.85f);
                    if (glowW > 0.01f) {
                        float lowSunT = 1.0f - SmoothStep((Clamp(cSunDir3D.z, 0.0f, 1.0f) - 0.03f) / 0.26f);
                        float alpR    = Lerp(Clamp(cSunR * 1.06f, 210.0f, 255.0f), 255.0f, lowSunT * 0.55f);
                        float alpG    = Lerp(Clamp(cSunG * 0.92f, 145.0f, 240.0f), 118.0f, lowSunT * 0.60f);
                        float alpB    = Lerp(Clamp(cSunB * 0.82f, 105.0f, 225.0f), 146.0f, lowSunT * 0.60f);
                        dayIceR = Lerp(dayIceR, alpR, glowW);
                        dayIceG = Lerp(dayIceG, alpG, glowW);
                        dayIceB = Lerp(dayIceB, alpB, glowW);
                    }
                }

                float iceR = Lerp(dayIceR, Clamp(cTopR * 0.95f + 12.0f, 16.0f, 195.0f), nightF);
                float iceG = Lerp(dayIceG, Clamp(cTopG * 0.98f + 16.0f, 18.0f, 205.0f), nightF);
                float iceB = Lerp(dayIceB, Clamp(cTopB * 1.08f + 22.0f, 26.0f, 225.0f), nightF);

                float cCell   = Tune::cirrusCellSize;
                float cMaxRad = cCell * (static_cast<float>(kCirrusGridHalf) + 0.45f);
                // Keep cirrus above camera altitude
                float cAltZ   = (camPos.z + 260.0f > Tune::cirrusAltitude) ? (camPos.z + 260.0f) : Tune::cirrusAltitude;

                float jetCos  = std::cos(cirrusJetAngle);
                float jetSin  = std::sin(cirrusJetAngle);
                float perpCos = -jetSin;
                float perpSin =  jetCos;

                float cShiftX = camPos.x - cirrusWindOffsetX;
                float cShiftY = camPos.y - cirrusWindOffsetY;
                int32_t cCenterGx = static_cast<int32_t>(std::floor(cShiftX / cCell));
                int32_t cCenterGy = static_cast<int32_t>(std::floor(cShiftY / cCell));

                for (int32_t dy = -kCirrusGridHalf; dy <= kCirrusGridHalf && cirrusQCount < kMaxCirrusQuads; ++dy) {
                    for (int32_t dx = -kCirrusGridHalf; dx <= kCirrusGridHalf && cirrusQCount < kMaxCirrusQuads; ++dx) {
                        int32_t gx = cCenterGx + dx;
                        int32_t gy = cCenterGy + dy;

                        uint32_t h0 = HashGridCell(gx, gy, 211u);
                        uint32_t h1 = HashGridCell(gx, gy, 223u);
                        uint32_t h2 = HashGridCell(gx, gy, 227u);

                        float wx = (static_cast<float>(gx) + 0.5f) * cCell + (Hash01(h1) - 0.5f) * cCell * 0.62f + cirrusWindOffsetX;
                        float wy = (static_cast<float>(gy) + 0.5f) * cCell + (Hash01(h2) - 0.5f) * cCell * 0.62f + cirrusWindOffsetY;

                        float distX = wx - camPos.x;
                        float distY = wy - camPos.y;
                        float distH = std::sqrt(distX * distX + distY * distY);
                        if (distH > cMaxRad) continue;

                        // Jet-stream banding and wave morphing
                        float bx = wx - cirrusWindOffsetX;
                        float by = wy - cirrusWindOffsetY;
                        float alongJet   = bx * jetCos  + by * jetSin;
                        float crossJet   = bx * perpCos + by * perpSin;
                        double cellPhase = static_cast<double>(Hash01(h0 >> 11)) * 2.0 * static_cast<double>(PI);
                        float  cellMorph = 0.5f + 0.5f * static_cast<float>(std::sin(cirrusMorphPhase + cellPhase));
                        float  bandWave  = 0.5f + 0.5f * static_cast<float>(std::sin(
                                                                  static_cast<double>(crossJet) * 0.0019 +
                                                                  std::sin(static_cast<double>(alongJet) * 0.00055 + cirrusMorphPhase * 0.65) * 1.45 +
                                                                  cirrusMorphPhase * 0.35));
                        float morphBias  = (cellMorph - 0.5f) * 0.26f;
                        float cellScore  = Clamp(Lerp(Hash01(h0), 1.0f - bandWave, 0.58f) + morphBias, 0.0f, 1.0f);
                        float covFade    = SmoothStep((Tune::cirrusCoverage - cellScore + 0.18f) / 0.28f);
                        if (covFade <= 0.02f) continue;

                        // Horizon curvature drop
                        float curveDrop = (distH * distH) * 0.000026f;
                        float wz        = cAltZ - curveDrop + (Hash01(h0 >> 4) - 0.5f) * 90.0f;
                        if (wz < camPos.z + 70.0f) wz = camPos.z + 70.0f;

                        float dz      = wz - camPos.z;
                        float sinAng  = dz / std::sqrt(distH * distH + dz * dz + 1e-4f);
                        float grazF   = SmoothStep((sinAng - 0.03f) / 0.16f);
                        float edgeF   = 1.0f - SmoothStep((distH - cMaxRad * 0.44f) / (cMaxRad * 0.56f));
                        float finalF  = grazF * edgeF * covFade;
                        if (finalF <= 0.02f) continue;

                        // Forward scattering and anti-solar tint
                        float invD3    = 1.0f / std::sqrt(distH * distH + dz * dz + 1e-4f);
                        float sunDot   = (distX * cSunDir3D.x + distY * cSunDir3D.y + dz * cSunDir3D.z) * invD3;
                        float fwdScat  = SmoothStep((sunDot - 0.55f) / 0.45f) * (1.0f - nightF) * cOverSoft;
                        float antiScat = SmoothStep((-sunDot - 0.15f) / 0.85f) * (1.0f - nightF) * 0.22f;

                        float scIceR = Lerp(iceR, cSkyTopR, antiScat);
                        float scIceG = Lerp(iceG, cSkyTopG, antiScat);
                        float scIceB = Lerp(iceB, cSkyTopB, antiScat);
                        if (fwdScat > 0.005f) {
                            scIceR = Lerp(scIceR, Clamp(cSunR * 1.08f, 220.0f, 255.0f), fwdScat * 0.44f);
                            scIceG = Lerp(scIceG, Clamp(cSunG * 1.04f, 212.0f, 255.0f), fwdScat * 0.42f);
                            scIceB = Lerp(scIceB, Clamp(cSunB * 0.98f, 195.0f, 252.0f), fwdScat * 0.36f);
                        }

                        // Horizon sky blend
                        float hazeMix = SmoothStep((distH - cMaxRad * 0.35f) / (cMaxRad * 0.65f)) * 0.48f;
                        float cr = Lerp(scIceR, cSkyBotR, hazeMix);
                        float cg = Lerp(scIceG, cSkyBotG, hazeMix);
                        float cb = Lerp(scIceB, cSkyBotB, hazeMix);

                        float shearStretch = Lerp(0.88f, 1.16f, cellMorph);
                        float stretch = Tune::cirrusStretch * Lerp(0.80f, 1.25f, Hash01(h1 >> 6)) * shearStretch;
                        float halfH   = cCell * Lerp(0.28f, 0.46f, Hash01(h2 >> 5)) * Lerp(1.06f, 0.94f, cellMorph);
                        float halfW   = halfH * stretch;
                        float rot     = cirrusJetAngle + (Hash01(h0 >> 8) - 0.5f) * 0.38f + static_cast<float>(std::sin(cirrusMorphPhase * 0.5 + cellPhase)) * 0.05f;

                        float scatterAlphaBoost = 1.0f + fwdScat * 0.24f;
                        uint8_t ca = static_cast<uint8_t>(Clamp<int>(
                            static_cast<int>(std::round(cirrusBaseA * finalF * scatterAlphaBoost * Lerp(0.62f, 1.0f, Hash01(h2 >> 8)))), 0, 195));
                        if (ca > 2) {
                            CirrusQuadCache cq{};
                            cq.wx     = wx;
                            cq.wy     = wy;
                            cq.wz     = wz;
                            cq.halfW  = halfW;
                            cq.halfH  = halfH;
                            cq.rot    = rot;
                            cq.color  = MakeColorRGB(ca, cr, cg, cb);
                            cq.texIdx = cirrusTexSlots[h1 % static_cast<uint32_t>(cirrusTexCount)];
                            cq.flipU  = static_cast<uint8_t>(h0 & 1u);
                            g_CirrusCache[cirrusQCount++] = cq;
                        }

                        // Secondary overlapping wisp
                        if (((h2 & 1u) != 0) && cirrusQCount < kMaxCirrusQuads) {
                            uint8_t ca2 = static_cast<uint8_t>(Clamp<int>(
                                static_cast<int>(std::round(cirrusBaseA * finalF * 0.56f)), 0, 130));
                            if (ca2 > 2) {
                                float shearDrift = static_cast<float>(std::sin(cirrusMorphPhase + static_cast<double>(Hash01(h1 >> 14)) * 2.0 * static_cast<double>(PI))) * cCell * 0.24f;
                                float shiftAlong = (Hash01(h1 >> 10) - 0.5f) * cCell * 0.70f + shearDrift;
                                float shiftCross = (Hash01(h2 >> 10) - 0.5f) * cCell * 0.32f;
                                CirrusQuadCache cq2{};
                                cq2.wx     = wx + jetCos * shiftAlong + perpCos * shiftCross;
                                cq2.wy     = wy + jetSin * shiftAlong + perpSin * shiftCross;
                                cq2.wz     = wz + 45.0f;
                                cq2.halfW  = halfW * 0.84f;
                                cq2.halfH  = halfH * 0.78f;
                                cq2.rot    = rot + (Hash01(h2 >> 12) - 0.5f) * 0.22f;
                                cq2.color  = MakeColorRGB(ca2, cr, cg, cb);
                                cq2.texIdx = cirrusTexSlots[h2 % static_cast<uint32_t>(cirrusTexCount)];
                                cq2.flipU  = static_cast<uint8_t>((h0 & 1u) == 0);
                                g_CirrusCache[cirrusQCount++] = cq2;
                            }
                        }
                    }
                }
            }
        }

        // 4. Overhead zenith canopy
        DeckCellCache zenithCells[(2 * kZenithGridHalf + 1) * (2 * kZenithGridHalf + 1)];
        int zenithCCount = 0;
        if (Tune::enableZenithCanopy && Tune::zenithCanopyOpacity > 0.01f && fluffyAlpha > 4) {
            float colBotR, colBotG, colBotB, colTopR, colTopG, colTopB;
            float sunTintR, sunTintG, sunTintB, overcastSoft;
            float skyBotR, skyBotG, skyBotB;
            ComputeCloudPalette(nightF, 0.92f,
                                colBotR, colBotG, colBotB, colTopR, colTopG, colTopB,
                                sunTintR, sunTintG, sunTintB, overcastSoft,
                                skyBotR, skyBotG, skyBotB);

            const float zHeight  = 64.0f;
            const float zCell    = 58.0f;
            const float zMaxRad  = zCell * (static_cast<float>(kZenithGridHalf) + 0.35f);
            float zDriftX        = deckWindOffsetX * 0.45f;
            float zDriftY        = deckWindOffsetY * 0.45f;
            int32_t zCenterGx    = static_cast<int32_t>(std::floor((camPos.x - zDriftX) / zCell));
            int32_t zCenterGy    = static_cast<int32_t>(std::floor((camPos.y - zDriftY) / zCell));
            float zenithAltFade  = Lerp(Clamp(Tune::highAltitudeUpperCloudMin * 0.85f, 0.0f, 0.75f), 1.0f, altFade);
            float zenithMasterA  = static_cast<float>(fluffyAlpha) * zenithAltFade * Tune::zenithCanopyOpacity * 0.85f;

            for (int32_t dy = -kZenithGridHalf; dy <= kZenithGridHalf; ++dy) {
                for (int32_t dx = -kZenithGridHalf; dx <= kZenithGridHalf; ++dx) {
                    int32_t gx = zCenterGx + dx;
                    int32_t gy = zCenterGy + dy;

                    uint32_t h0 = HashGridCell(gx, gy, 53u);
                    uint32_t h1 = HashGridCell(gx, gy, 59u);
                    uint32_t h2 = HashGridCell(gx, gy, 61u);

                    float covFade = SmoothStep((activeCoverage - Hash01(h0) + 0.12f) / 0.26f);
                    if (covFade <= 0.02f) continue;

                    float wx = (static_cast<float>(gx) + 0.5f) * zCell + (Hash01(h1) - 0.5f) * zCell * 0.55f + zDriftX;
                    float wy = (static_cast<float>(gy) + 0.5f) * zCell + (Hash01(h2) - 0.5f) * zCell * 0.55f + zDriftY;
                    float dH = std::sqrt((wx - camPos.x) * (wx - camPos.x) + (wy - camPos.y) * (wy - camPos.y));
                    if (dH > zMaxRad) continue;

                    float radialFade = 1.0f - SmoothStep((dH - zMaxRad * 0.20f) / (zMaxRad * 0.80f));
                    if (radialFade <= 0.02f) continue;

                    float flashB = 0.0f;
                    if (lightningIntensity > 0.01f && g_Cfg.enableStormLightning) {
                        flashB = Clamp(lightningIntensity * Tune::stormLightningStrength * 0.55f, 0.0f, 0.70f);
                    }

                    uint8_t za = static_cast<uint8_t>(Clamp<int>(
                        static_cast<int>(std::round(zenithMasterA * covFade * radialFade * (1.0f + flashB * 0.4f))), 0, 235));
                    if (za <= 2) continue;

                    float shade = Lerp(0.55f, 0.95f, Hash01(h2 >> 5));
                    float cr = Lerp(Lerp(colBotR, colTopR, shade), 220.0f, flashB);
                    float cg = Lerp(Lerp(colBotG, colTopG, shade), 236.0f, flashB);
                    float cb = Lerp(Lerp(colBotB, colTopB, shade), 255.0f, flashB);

                    float sz = zCell * Lerp(0.62f, 0.98f, Hash01(h1 >> 4)) * weatherSizeBoost;
                    DeckCellCache cell{};
                    cell.wx     = wx;
                    cell.wy     = wy;
                    cell.wzBase = camPos.z + zHeight + (Hash01(h0 >> 3) - 0.5f) * 8.0f;
                    cell.rBase  = sz;
                    cell.rot    = Hash01(h0 >> 6) * 2.0f * PI;
                    cell.cBase  = MakeColorRGB(za, cr, cg, cb);
                    cell.tex0   = static_cast<uint8_t>(h1 % static_cast<uint32_t>(cloudTexCount));
                    cell.flags  = 1u | (((h0 & 1u) != 0) ? 4u : 0u);
                    zenithCells[zenithCCount++] = cell;
                }
            }
        }

        // 5. Jet contrails
        MistVertex contrailVerts[kMaxContrails * 12];
        int contrailVCount = 0;
        if (g_Cfg.enableJetContrails && Tune::jetContrailOpacity > 0.01f && foggy < 0.50f && smoothCloudyAmt < 0.72f) {
            float colBotR, colBotG, colBotB, colTopR, colTopG, colTopB;
            float sunTintR, sunTintG, sunTintB, overcastSoft;
            float skyBotR, skyBotG, skyBotB;
            ComputeCloudPalette(nightF, 0.85f,
                                colBotR, colBotG, colBotB, colTopR, colTopG, colTopB,
                                sunTintR, sunTintG, sunTintB, overcastSoft,
                                skyBotR, skyBotG, skyBotB);
            float ctNightVis = Lerp(1.0f, 0.25f, nightF);

            for (int i = 0; i < kMaxContrails; ++i) {
                const JetContrail& ct = contrails[i];
                if (!ct.active || ct.lifeSec <= 1.0f) continue;

                float prog    = Clamp(ct.ageSec / ct.lifeSec, 0.0f, 1.0f);
                float fadeIn  = SmoothStep(prog / 0.12f);
                float fadeOut = SmoothStep((1.0f - prog) / 0.25f);
                float vis     = fadeIn * fadeOut * (1.0f - foggy * 1.8f) * Tune::jetContrailOpacity * ctNightVis;
                if (vis <= 0.02f) continue;

                float tailProg = Clamp(prog - 0.36f, 0.0f, 1.0f);
                float midProg  = 0.5f * (prog + tailProg);

                auto projSkyPt = [&](float p, RwV3d& outSp) -> bool {
                    float az = ct.startAz + ct.dAz * p;
                    float el = Clamp(ct.startElDeg + ct.dElDeg * p, 24.0f, 82.0f) * DEG2RAD;
                    RwV3d wp = {
                        camPos.x + std::cos(az) * std::cos(el) * kDomeRadius,
                        camPos.y + std::sin(az) * std::cos(el) * kDomeRadius,
                        camPos.z + std::sin(el) * kDomeRadius
                    };
                    float dw = 0.0f, dh = 0.0f;
                    return SpriteCalcScreenCoors(wp, &outSp, &dw, &dh) && outSp.z > 1.0f;
                };

                RwV3d pTail{}, pMid{}, pHead{};
                if (!projSkyPt(tailProg, pTail) || !projSkyPt(midProg, pMid) || !projSkyPt(prog, pHead)) continue;

                float dx = pHead.x - pTail.x;
                float dy = pHead.y - pTail.y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len < 6.0f || len > sw * 1.8f) continue;

                float nx = -dy / len;
                float ny =  dx / len;
                float wHead = Clamp(sh * 0.0022f, 1.2f, 3.0f);
                float wMid  = wHead * 1.65f;
                float wTail = wHead * 2.4f;

                D3DCOLOR cHead = MakeColorRGB(static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(vis * 215.0f)), 0, 220)), colTopR, colTopG, colTopB);
                D3DCOLOR cMid  = MakeColorRGB(static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(vis * 135.0f)), 0, 170)), colTopR, colTopG, colTopB);
                D3DCOLOR cTail = MakeColorRGB(0, colTopR, colTopG, colTopB);

                MistVertex hL = { pHead.x - nx * wHead - 0.5f, pHead.y - ny * wHead - 0.5f, 0.0f, 1.0f, cHead };
                MistVertex hR = { pHead.x + nx * wHead - 0.5f, pHead.y + ny * wHead - 0.5f, 0.0f, 1.0f, cHead };
                MistVertex mL = { pMid.x  - nx * wMid  - 0.5f, pMid.y  - ny * wMid  - 0.5f, 0.0f, 1.0f, cMid  };
                MistVertex mR = { pMid.x  + nx * wMid  - 0.5f, pMid.y  + ny * wMid  - 0.5f, 0.0f, 1.0f, cMid  };
                MistVertex tL = { pTail.x - nx * wTail - 0.5f, pTail.y - ny * wTail - 0.5f, 0.0f, 1.0f, cTail };
                MistVertex tR = { pTail.x + nx * wTail - 0.5f, pTail.y + ny * wTail - 0.5f, 0.0f, 1.0f, cTail };

                contrailVerts[contrailVCount++] = tL; contrailVerts[contrailVCount++] = mL; contrailVerts[contrailVCount++] = mR;
                contrailVerts[contrailVCount++] = tL; contrailVerts[contrailVCount++] = mR; contrailVerts[contrailVCount++] = tR;
                contrailVerts[contrailVCount++] = mL; contrailVerts[contrailVCount++] = hL; contrailVerts[contrailVCount++] = hR;
                contrailVerts[contrailVCount++] = mL; contrailVerts[contrailVCount++] = hR; contrailVerts[contrailVCount++] = mR;
            }
        }

        // 5c. Distant horizon clouds
        int horizQCount = 0;
        float horizEnvFade = altFade * smoothLowerSkyFade;
        if (g_Cfg.enableHorizonClouds && Tune::horizonCloudOpacity > 0.01f && foggy < 0.85f && horizEnvFade > 0.01f) {
            float hColBotR, hColBotG, hColBotB, hColTopR, hColTopG, hColTopB;
            float hSunR, hSunG, hSunB, hOverSoft, hSkyBotR, hSkyBotG, hSkyBotB;
            ComputeCloudPalette(nightF, 0.12f,
                                hColBotR, hColBotG, hColBotB, hColTopR, hColTopG, hColTopB,
                                hSunR, hSunG, hSunB, hOverSoft,
                                hSkyBotR, hSkyBotG, hSkyBotB);
            RwV3d sunD3 = ComputeSunDir3D();
            float hzTopR = Lerp(hColTopR, hSkyBotR, 0.18f);
            float hzTopG = Lerp(hColTopG, hSkyBotG, 0.18f);
            float hzTopB = Lerp(hColTopB, hSkyBotB, 0.18f);
            float hzBotR = Lerp(hColBotR, hSkyBotR, 0.26f);
            float hzBotG = Lerp(hColBotG, hSkyBotG, 0.26f);
            float hzBotB = Lerp(hColBotB, hSkyBotB, 0.26f);
            float hzBaseA = static_cast<float>(Tune::baseAlpha) * 0.42f * Tune::horizonCloudOpacity * horizEnvFade * (1.0f - foggy * 0.85f) * Lerp(1.0f, g_Cfg.nightAlphaMult, nightF);

            for (int i = 0; i < kMaxHorizClouds; ++i) {
                uint32_t hh = HashGridCell(i, 19, 131u);
                float hzRot = static_cast<float>(std::fmod(cloudRotation * 0.35, 2.0 * static_cast<double>(PI)));
                float az    = (static_cast<float>(i) / static_cast<float>(kMaxHorizClouds)) * 2.0f * PI +
                              (Hash01(hh >> 3) - 0.5f) * 0.16f + hzRot;
                float hzWx  = camPos.x + std::cos(az) * 1150.0f;
                float hzWy  = camPos.y + std::sin(az) * 1150.0f;
                float hzCov = Clamp(activeCoverage + 0.08f + ComputeSpatialMarineFactor(hzWx, hzWy) * 0.75f, 0.15f, 1.0f);
                float hCov  = SmoothStep((hzCov - Hash01(hh) + 0.14f) / 0.28f);
                if (hCov <= 0.02f) continue;
                float elDeg = Lerp(3.8f, 10.5f, Hash01(hh >> 6));
                float el    = elDeg * DEG2RAD;
                float elSoft = SmoothStep((elDeg - 2.5f) / 4.5f);
                uint8_t ha = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(hzBaseA * hCov * elSoft * Lerp(0.62f, 1.0f, Hash01(hh >> 9)))), 0, 96));
                if (ha <= 2) continue;

                float r3d = Lerp(6.4f, 11.2f, Hash01(hh >> 12)) * g_Cfg.cloudSizeScale;
                uint8_t ti = static_cast<uint8_t>(hh % static_cast<uint32_t>(cloudTexCount));
                CacheDomeTangentQuad3D(g_HorizCache, horizQCount, kMaxHorizClouds, ti,
                                       camPos, az, el, r3d * 2.25f, r3d * 0.72f,
                                       (Hash01(hh >> 15) - 0.5f) * 0.08f, (hh & 1u) != 0,
                                       ha, hzTopR, hzTopG, hzTopB, hzBotR, hzBotG, hzBotB,
                                       sunD3, (1.0f - nightF) * 0.16f, hSunR, hSunG, hSunB);
            }
        }

        // 6. Night sky context
        float nsSkyClr = 0.0f, nsUrbanLP = 0.0f, nsRuralGain = 0.0f, siderealAz = 0.0f;
        if (nightF > 0.12f) {
            float rain  = rainOverrideActive ? savedEngineRain : Clamp(*reinterpret_cast<float*>(ADDR_WEATHER_RAIN), 0.0f, 1.0f);
            nsSkyClr    = (1.0f - foggy) * (1.0f - rain * 0.90f) * Clamp(1.0f - smoothCloudyAmt * 0.72f, 0.12f, 1.0f);
            nsUrbanLP   = ComputeUrbanLightPollution(camPos);
            nsRuralGain = Lerp(1.32f, 0.28f, nsUrbanLP);
            if (Tune::starSiderealDrift) {
                float clockMin = static_cast<float>(*reinterpret_cast<uint8_t*>(ADDR_CLOCK_HOURS)) * 60.0f +
                                 static_cast<float>(*reinterpret_cast<uint8_t*>(ADDR_CLOCK_MINUTES)) + clockSubMinFrac;
                float starRot = static_cast<float>(std::fmod(cloudRotation * 0.12, 2.0 * static_cast<double>(PI)));
                siderealAz = (clockMin / 1440.0f) * 2.0f * PI + starRot;
            }
        }

        // 6a. Milky Way
        int mwDrawIdxCount = 0;
        float mwGain = 0.0f;
        if (g_Cfg.enableMilkyWay && g_Cfg.milkyWayBrightness > 0.01f && nightF > Tune::milkyWayMinNight && g_MwBuilt && g_MwIdxCount >= 3) {
            const int16_t* tcMwTop = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_SKY_TOP_R);
            const int16_t* tcMwBot = reinterpret_cast<const int16_t*>(ADDR_TC_CURR_COLOURS + OFF_TC_SKY_BOT_R);
            float topL = (0.299f * Clamp<int>(tcMwTop[0], 0, 255) + 0.587f * Clamp<int>(tcMwTop[1], 0, 255) + 0.114f * Clamp<int>(tcMwTop[2], 0, 255)) / 255.0f;
            float botL = (0.299f * Clamp<int>(tcMwBot[0], 0, 255) + 0.587f * Clamp<int>(tcMwBot[1], 0, 255) + 0.114f * Clamp<int>(tcMwBot[2], 0, 255)) / 255.0f;
            float skyLuma   = Lerp(topL, botL, 0.35f);
            float mwSkyDark = 1.0f - SmoothStep((skyLuma - 0.14f) / 0.18f);

            float span        = (1.0f - Tune::milkyWayMinNight > 0.02f) ? (1.0f - Tune::milkyWayMinNight) : 0.02f;
            float mwDeepNight = SmoothStep((nightF - Tune::milkyWayMinNight) / span);
            float mwDarkSky   = ComputeMilkyWayDarkSky(camPos);
            float mwClear     = nsSkyClr * nsSkyClr;
            mwGain = mwDeepNight * mwSkyDark * mwDarkSky * mwClear * g_Cfg.milkyWayBrightness;
            if (mwGain > 0.02f) {
                mwDrawIdxCount = g_MwIdxCount;
            }
        }

        // 6b. Starfield and band stars
        int starVCount = 0;
        constexpr int kMaxStarVerts = (kMaxStars + kMaxBandStars) * 6;
        if (g_Cfg.enableStarfield && g_Cfg.starfieldBrightness > 0.01f && nightF > 0.12f && starsInit) {
            float skyClr    = nsSkyClr;
            float urbanLP   = nsUrbanLP;
            float starVis   = nightF * skyClr * g_Cfg.starfieldBrightness * nsRuralGain;

            if (starVis > 0.02f) {
                for (int i = 0; i < kMaxStars && starVCount + 6 <= kMaxStarVerts; ++i) {
                    const StarPoint& st = stars[i];
                    float az = st.az + siderealAz;
                    RwV3d wp = {
                        camPos.x + std::cos(az) * std::cos(st.elevRad) * kDomeRadius,
                        camPos.y + std::sin(az) * std::cos(st.elevRad) * kDomeRadius,
                        camPos.z + std::sin(st.elevRad) * kDomeRadius
                    };
                    RwV3d sp{};
                    float dw = 0.0f, dh = 0.0f;
                    if (!SpriteCalcScreenCoors(wp, &sp, &dw, &dh) || sp.z <= 1.0f) continue;
                    if (sp.x < -4.0f || sp.x > sw + 4.0f || sp.y < -4.0f || sp.y > sh + 4.0f) continue;

                    float tw = 0.62f + 0.38f * std::sin(totalRealSec * st.twinkleSpeed + st.twinklePhase);
                    float magThresh = static_cast<float>(i % 10) * 0.085f * urbanLP;
                    float magVis    = Clamp(1.0f - magThresh, 0.18f, 1.0f);
                    uint8_t sa = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(starVis * tw * magVis * 225.0f)), 0, 250));
                    if (sa <= 3) continue;

                    float hs = st.sizePx * 0.5f;
                    D3DCOLOR sc = MakeColorRGB(sa, st.r, st.g, st.b);
                    MistVertex q0 = { sp.x - hs - 0.5f, sp.y - hs - 0.5f, 0.0f, 1.0f, sc };
                    MistVertex q1 = { sp.x - hs - 0.5f, sp.y + hs - 0.5f, 0.0f, 1.0f, sc };
                    MistVertex q2 = { sp.x + hs - 0.5f, sp.y + hs - 0.5f, 0.0f, 1.0f, sc };
                    MistVertex q3 = { sp.x + hs - 0.5f, sp.y - hs - 0.5f, 0.0f, 1.0f, sc };
                    g_StarVerts[starVCount++] = q0; g_StarVerts[starVCount++] = q1; g_StarVerts[starVCount++] = q2;
                    g_StarVerts[starVCount++] = q0; g_StarVerts[starVCount++] = q2; g_StarVerts[starVCount++] = q3;
                }
            }
        }

        // 6b. Milky Way band stars
        if (mwGain > 0.02f && bandStarCount > 0 && starsInit) {
            for (int i = 0; i < bandStarCount && starVCount + 6 <= kMaxStarVerts; ++i) {
                const StarPoint& st = bandStars[i];
                float az = st.az + siderealAz;
                RwV3d wp = {
                    camPos.x + std::cos(az) * std::cos(st.elevRad) * kDomeRadius,
                    camPos.y + std::sin(az) * std::cos(st.elevRad) * kDomeRadius,
                    camPos.z + std::sin(st.elevRad) * kDomeRadius
                };
                RwV3d sp{};
                float dw = 0.0f, dh = 0.0f;
                if (!SpriteCalcScreenCoors(wp, &sp, &dw, &dh) || sp.z <= 1.0f) continue;
                if (sp.x < -4.0f || sp.x > sw + 4.0f || sp.y < -4.0f || sp.y > sh + 4.0f) continue;

                float tw = 0.76f + 0.24f * std::sin(totalRealSec * st.twinkleSpeed + st.twinklePhase);
                float hfade = SmoothStep((st.elevRad * (180.0f / PI) - 4.0f) / 14.0f);
                uint8_t sa = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(mwGain * st.weight * tw * hfade * 242.0f)), 0, 255));
                if (sa <= 3) continue;

                float hs = st.sizePx * 0.5f;
                D3DCOLOR sc = MakeColorRGB(sa, st.r, st.g, st.b);
                MistVertex q0 = { sp.x - hs - 0.5f, sp.y - hs - 0.5f, 0.0f, 1.0f, sc };
                MistVertex q1 = { sp.x - hs - 0.5f, sp.y + hs - 0.5f, 0.0f, 1.0f, sc };
                MistVertex q2 = { sp.x + hs - 0.5f, sp.y + hs - 0.5f, 0.0f, 1.0f, sc };
                MistVertex q3 = { sp.x + hs - 0.5f, sp.y - hs - 0.5f, 0.0f, 1.0f, sc };
                g_StarVerts[starVCount++] = q0; g_StarVerts[starVCount++] = q1; g_StarVerts[starVCount++] = q2;
                g_StarVerts[starVCount++] = q0; g_StarVerts[starVCount++] = q2; g_StarVerts[starVCount++] = q3;
            }
        }

        // 6c. Shooting stars
        MistVertex meteorVerts[kMaxMeteors * 30];
        int meteorVCount = 0;
        if (g_Cfg.enableShootingStars && meteorVis > 0.02f) {
            auto projDir = [&](float dx, float dy, float dz, RwV3d& outSp) -> bool {
                RwV3d wp = { camPos.x + dx * kDomeRadius, camPos.y + dy * kDomeRadius, camPos.z + dz * kDomeRadius };
                float dw = 0.0f, dh = 0.0f;
                return SpriteCalcScreenCoors(wp, &outSp, &dw, &dh) && outSp.z > 1.0f &&
                       outSp.x > -64.0f && outSp.x < sw + 64.0f && outSp.y > -64.0f && outSp.y < sh + 64.0f;
            };
            for (int mi = 0; mi < kMaxMeteors; ++mi) {
                const Meteor& m = meteors[mi];
                if (!m.active) continue;
                float travelled = m.speedRad * m.ageSec;
                float aH  = Clamp(travelled, 0.0f, m.pathRad);
                float aT  = Clamp(travelled - m.tailRad, 0.0f, m.pathRad);
                float len = aH - aT;
                if (len < 0.002f) continue;

                float prog    = aH / m.pathRad;
                float lenFade = Clamp(len / m.tailRad, 0.0f, 1.0f);
                float headA   = Clamp(m.brightness * meteorVis * (1.0f - 0.55f * prog) * std::sqrt(lenFade), 0.0f, 1.3f);
                if (headA < 0.03f) continue;

                const float arcA[4] = { aT, aT + len * 0.40f, aT + len * 0.75f, aH };
                const float alpM[4] = { 0.0f, 0.22f, 0.52f, 1.0f };
                const float widM[4] = { 0.18f, 0.45f, 0.75f, 1.0f };
                RwV3d mp[4]{};
                bool  allOk = true;
                for (int k = 0; k < 4 && allOk; ++k) {
                    float ca = std::cos(arcA[k]), sa = std::sin(arcA[k]);
                    allOk = projDir(m.sx * ca + m.tx * sa, m.sy * ca + m.ty * sa, m.sz * ca + m.tz * sa, mp[k]);
                }
                if (!allOk) continue;

                float wBase = Clamp(sh * 0.00095f, 0.6f, 1.5f) * m.widthMul;
                D3DCOLOR mc[4];
                for (int k = 0; k < 4; ++k) {
                    mc[k] = MakeColorRGB(static_cast<uint8_t>(Clamp(headA * alpM[k] * 235.0f, 0.0f, 255.0f)), m.r, m.g, m.b);
                }
                for (int k = 0; k < 3; ++k) {
                    EmitRibbonSegment2D(meteorVerts, meteorVCount, kMaxMeteors * 30,
                                        mp[k].x, mp[k].y, wBase * widM[k], mc[k],
                                        mp[k + 1].x, mp[k + 1].y, wBase * widM[k + 1], mc[k + 1]);
                }
                // Head glow
                if (meteorVCount + 6 <= kMaxMeteors * 30) {
                    float hs = 1.5f * m.widthMul + 0.5f;
                    D3DCOLOR hc = MakeColorRGB(static_cast<uint8_t>(Clamp(headA * 200.0f, 0.0f, 255.0f)), m.r, m.g, m.b);
                    MistVertex h0 = { mp[3].x - hs - 0.5f, mp[3].y - hs - 0.5f, 0.0f, 1.0f, hc };
                    MistVertex h1 = { mp[3].x - hs - 0.5f, mp[3].y + hs - 0.5f, 0.0f, 1.0f, hc };
                    MistVertex h2 = { mp[3].x + hs - 0.5f, mp[3].y + hs - 0.5f, 0.0f, 1.0f, hc };
                    MistVertex h3 = { mp[3].x + hs - 0.5f, mp[3].y - hs - 0.5f, 0.0f, 1.0f, hc };
                    meteorVerts[meteorVCount++] = h0; meteorVerts[meteorVCount++] = h1; meteorVerts[meteorVCount++] = h2;
                    meteorVerts[meteorVCount++] = h0; meteorVerts[meteorVCount++] = h2; meteorVerts[meteorVCount++] = h3;
                }
            }
        }

        // 7. Lightning bolts
        MistVertex fxAddVerts[256];
        int fxAddVCount = 0;

        if (g_Cfg.enableLightningBolts && activeBolt.active && lightningIntensity > 0.04f) {
            float blink = 0.60f + 0.40f * std::fabs(std::sin(totalRealSec * 44.0f));
            float bStr  = Clamp(lightningIntensity * blink * Tune::lightningBoltIntensity, 0.0f, 1.25f);
            auto projBoltPt = [&](float az, float el, RwV3d& outSp) -> bool {
                RwV3d wp = {
                    camPos.x + std::cos(az) * std::cos(el) * kDomeRadius,
                    camPos.y + std::sin(az) * std::cos(el) * kDomeRadius,
                    camPos.z + std::sin(el) * kDomeRadius
                };
                float dw = 0.0f, dh = 0.0f;
                return SpriteCalcScreenCoors(wp, &outSp, &dw, &dh) && outSp.z > 1.0f;
            };

            D3DCOLOR cLine = MakeColorRGB(255, Clamp(235.0f * bStr, 0.0f, 255.0f), Clamp(244.0f * bStr, 0.0f, 255.0f), Clamp(255.0f * bStr, 0.0f, 255.0f));
            float wLineBase = Clamp(sh * 0.0017f, 0.95f, 2.0f);

            RwV3d bPts[kBoltSegments + 1]{};
            bool  bOk[kBoltSegments + 1]{};
            for (int s = 0; s <= kBoltSegments; ++s) {
                bOk[s] = projBoltPt(activeBolt.az[s], activeBolt.el[s], bPts[s]);
            }
            for (int s = 0; s < kBoltSegments; ++s) {
                if (!bOk[s] || !bOk[s + 1]) continue;
                float taper0 = Lerp(1.0f, 0.40f, static_cast<float>(s)     / static_cast<float>(kBoltSegments));
                float taper1 = Lerp(1.0f, 0.40f, static_cast<float>(s + 1) / static_cast<float>(kBoltSegments));
                EmitRibbonSegment2D(fxAddVerts, fxAddVCount, 256, bPts[s].x, bPts[s].y, wLineBase * taper0, cLine, bPts[s + 1].x, bPts[s + 1].y, wLineBase * taper1, cLine);
            }
            if (activeBolt.hasFork) {
                RwV3d fPts[4]{};
                bool  fOk[4]{};
                for (int k = 0; k < 4; ++k) fOk[k] = projBoltPt(activeBolt.forkAz[k], activeBolt.forkEl[k], fPts[k]);
                for (int k = 0; k < 3; ++k) {
                    if (!fOk[k] || !fOk[k + 1]) continue;
                    float t0 = Lerp(0.60f, 0.20f, static_cast<float>(k)     / 3.0f);
                    float t1 = Lerp(0.60f, 0.20f, static_cast<float>(k + 1) / 3.0f);
                    EmitRibbonSegment2D(fxAddVerts, fxAddVCount, 256, fPts[k].x, fPts[k].y, wLineBase * t0, cLine, fPts[k + 1].x, fPts[k + 1].y, wLineBase * t1, cLine);
                }
            }
        }

        if (domeQCount == 0 && outerCCount == 0 && cirrusQCount == 0 && zenithCCount == 0 &&
            contrailVCount == 0 && starVCount == 0 && fxAddVCount == 0 &&
            horizQCount == 0 && mwDrawIdxCount == 0 && meteorVCount == 0) return;

        SavedD3DState savedState;
        savedState.Save(dev, true);

        dev->SetVertexShader(nullptr);
        dev->SetPixelShader(nullptr);
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
        dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, Tune::enableMipmaps ? D3DTEXF_LINEAR : D3DTEXF_NONE);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        dev->SetTexture(1, nullptr);

        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

        static const D3DMATRIX kIdentitySky = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };

        // Draw A00a: Milky Way
        if (mwDrawIdxCount >= 3 && mwGain > 0.02f) {
            float mwCos = std::cos(siderealAz);
            float mwSin = std::sin(siderealAz);
            D3DMATRIX mwWorld = {
                 mwCos,  mwSin, 0.0f, 0.0f,
                -mwSin,  mwCos, 0.0f, 0.0f,
                  0.0f,   0.0f, 1.0f, 0.0f,
                 camPos.x, camPos.y, camPos.z, 1.0f
            };
            dev->SetTransform(D3DTS_WORLD, &mwWorld);
            dev->SetTexture(0, nullptr);
            dev->SetFVF(kSkyGrad3DFvf);

            uint8_t tfAlpha = static_cast<uint8_t>(Clamp(mwGain * 255.0f, 0.0f, 255.0f));
            dev->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB(tfAlpha, 255, 255, 255));
            dev->SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG2);
            dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

            // Halo and knots (additive)
            dev->SetRenderState(D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA);
            dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, static_cast<UINT>(kMwAlong * kMwAcross),
                                        static_cast<UINT>(mwDrawIdxCount / 3), g_MwIdx, D3DFMT_INDEX16,
                                        g_MwHaloVerts, sizeof(SkyGradVertex3D));
            dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, static_cast<UINT>(kMwAlong * kMwAcross),
                                        static_cast<UINT>(mwDrawIdxCount / 3), g_MwIdx, D3DFMT_INDEX16,
                                        g_MwKnotVerts, sizeof(SkyGradVertex3D));

            // Point stars (alpha-blended)
            dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            dev->SetRenderState(D3DRS_POINTSPRITEENABLE, FALSE);
            dev->SetRenderState(D3DRS_POINTSCALEENABLE, FALSE);
            dev->SetRenderState(D3DRS_POINTSIZE_MIN, FloatBits(1.0f));
            dev->SetRenderState(D3DRS_POINTSIZE_MAX, FloatBits(64.0f));
            if (g_MwFineCount > 0) {
                dev->SetRenderState(D3DRS_POINTSIZE, FloatBits(1.0f));
                dev->DrawPrimitiveUP(D3DPT_POINTLIST, static_cast<UINT>(g_MwFineCount), g_MwFineVerts, sizeof(SkyGradVertex3D));
            }
            if (g_MwMidCount > 0) {
                dev->SetRenderState(D3DRS_POINTSIZE, FloatBits(1.6f));
                dev->DrawPrimitiveUP(D3DPT_POINTLIST, static_cast<UINT>(g_MwMidCount), g_MwMidVerts, sizeof(SkyGradVertex3D));
            }

            // Dust rift occlusion
            dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, static_cast<UINT>(kMwAlong * kMwAcross),
                                        static_cast<UINT>(mwDrawIdxCount / 3), g_MwIdx, D3DFMT_INDEX16,
                                        g_MwRiftVerts, sizeof(SkyGradVertex3D));

            dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            dev->SetTransform(D3DTS_WORLD, &kIdentitySky);
        }

        // Draw A00b: Starfield
        if (starVCount >= 3) {
            dev->SetTexture(0, nullptr);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
            dev->SetFVF(kMistFvf);
            DrawQuadsChunked(dev, g_StarVerts, starVCount);
        }

        // Draw A00c: Shooting stars
        if (meteorVCount >= 3) {
            dev->SetTexture(0, nullptr);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
            dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            dev->SetFVF(kMistFvf);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(meteorVCount / 3), meteorVerts, sizeof(MistVertex));
            dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        }

        // Draw A0b: Jet contrails
        if (contrailVCount >= 3) {
            dev->SetTexture(0, nullptr);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
            dev->SetFVF(kMistFvf);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(contrailVCount / 3), contrailVerts, sizeof(MistVertex));
        }

        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);

        // Draw A1: Extended far-plane pass (16,000m)
        if (outerCCount > 0 || cirrusQCount > 0) {
            D3DMATRIX origProj{};
            if (SUCCEEDED(dev->GetTransform(D3DTS_PROJECTION, &origProj)) &&
                std::fabs(origProj._11) > 0.01f && std::fabs(origProj._22) > 0.01f &&
                std::fabs(origProj._34) > 0.5f) {
                D3DMATRIX extProj = origProj;
                const float zn = 1.0f;
                const float zf = 16000.0f;
                float sign = (origProj._34 >= 0.0f) ? 1.0f : -1.0f;
                extProj._33 = sign * (zf / (zf - zn));
                extProj._43 = (-zn * zf) / (zf - zn);

                dev->SetTransform(D3DTS_WORLD, &kIdentitySky);
                dev->SetTransform(D3DTS_PROJECTION, &extProj);
                dev->SetFVF(kCloud3DFvf);

                // A1a: Cirrus canopy
                if (cirrusQCount > 0) {
                    RwV3d cRimDir = ComputeSunDir3D();
                    float cRimAmt = (1.0f - nightF) * 0.45f;
                    RwV3d mDir{};
                    float mAmt = 0.0f;
                    ComputeMoonRimLighting(nightF, 1.0f, mDir, mAmt);
                    if (mAmt > cRimAmt) {
                        cRimDir = mDir;
                        cRimAmt = mAmt * 0.85f;
                    }
                    float cLen = std::sqrt(cRimDir.x * cRimDir.x + cRimDir.y * cRimDir.y + 1e-4f);
                    StreamDrawCirrusCache(dev, cloudTexs, cloudTexCount, g_CirrusCache, cirrusQCount,
                                          cRimDir.x / cLen, cRimDir.y / cLen, cRimAmt);
                }

                // A1b: Outer cloud sea
                if (outerCCount > 0) {
                    RwV3d oSun = ComputeSunDir3D();
                    float oSunLen = std::sqrt(oSun.x * oSun.x + oSun.y * oSun.y + 1e-4f);
                    StreamDrawCellCache(dev, cloudTexs, cloudTexCount, g_CellCache, outerCCount,
                                        oSun.x / oSunLen, oSun.y / oSunLen, (1.0f - nightF) * 0.85f);
                }
                dev->SetTransform(D3DTS_PROJECTION, &origProj);
            }
        }

        // Draw A1b: Zenith canopy
        if (zenithCCount > 0) {
            dev->SetTransform(D3DTS_WORLD, &kIdentitySky);
            dev->SetFVF(kCloud3DFvf);
            StreamDrawCellCache(dev, cloudTexs, cloudTexCount, zenithCells, zenithCCount);
        }

        // Draw A2: Horizon clouds and sky dome
        if (horizQCount > 0 || domeQCount > 0) {
            dev->SetTransform(D3DTS_WORLD, &kIdentitySky);
            dev->SetFVF(kCloud3DFvf);

            if (horizQCount > 0) {
                StreamDrawDomeCache3D(dev, cloudTexs, cloudTexCount, g_HorizCache, horizQCount);
            }
            if (domeQCount > 0) {
                StreamDrawDomeCache3D(dev, cloudTexs, cloudTexCount, g_DomeCache, domeQCount);
            }

            if (hilitVCount > 0 && texCloudHilit) {
                dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
                dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
                dev->SetTexture(0, texCloudHilit);
                DrawQuadsChunked(dev, g_HilitVerts, hilitVCount);
            }
        }

        // Draw A3: Lightning bolts
        if (fxAddVCount >= 3) {
            dev->SetTexture(0, nullptr);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
            dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
            dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            dev->SetFVF(kMistFvf);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(fxAddVCount / 3), fxAddVerts, sizeof(MistVertex));
        }

        dev->SetTexture(0, nullptr);
        savedState.Restore(dev);
    }

    // Pass B: Z-tested cloud deck (0x53E1B4)
    void RenderCloudDeck() {
        if (!g_Cfg.enabled || !txdLoaded || cloudTexCount <= 0) return;
        if (!CanSeeOutside()) return;

        RwV3d camPos = *reinterpret_cast<RwV3d*>(ADDR_CAM_MATRIX_POS);
        float nightF = GetNightFactor();
        BuildFrameCloudPalette(nightF);

        float altT = 0.0f, effCoverage = 0.0f, effBlanketFill = 0.0f, masterAlpha = 0.0f;
        ComputeDeckScatterParams(camPos.z, nightF, altT, effCoverage, effBlanketFill, masterAlpha);

        // Volumetric flight-band envelope
        float volBandAlpha = 0.0f;
        if (g_Cfg.enableVolumetricPuffs && Tune::volumetricPuffIntensity > 0.01f) {
            float volStart = g_Cfg.cloudDeckFadeStart - 60.0f;
            float volPeak  = g_Cfg.cloudDeckAltitude + 25.0f;
            float volEnd   = g_Cfg.cloudDeckFadeEnd + 95.0f;
            if (camPos.z > volStart && camPos.z < volEnd) {
                float climbIn  = SmoothStep((camPos.z - volStart) / (volPeak - volStart + 1.0f));
                float climbOut = 1.0f - SmoothStep((camPos.z - (volPeak + 35.0f)) / (volEnd - (volPeak + 35.0f) + 1.0f));
                float nightVol = Lerp(1.0f, Clamp(g_Cfg.nightAlphaMult * 1.45f, 0.25f, 0.75f), nightF);
                float lowerVolVis = Tune::cloudDeckWeatherAware ? smoothLowerSkyFade : 1.0f;
                volBandAlpha   = climbIn * climbOut * Tune::volumetricPuffIntensity * nightVol * lowerVolVis;
            }
        }

        bool drawDeck = (masterAlpha > 2.0f && effCoverage > 0.01f);
        bool drawVol  = (volBandAlpha > 0.02f);
        if (!drawDeck && !drawVol) {
            smoothMistAlpha = 0.0f;
            return;
        }

        IDirect3DDevice9* dev = GetD3D9Device();
        if (!dev || dev != boundDevice || dev->TestCooperativeLevel() != D3D_OK) return;

        float farClip = GetActiveFarClip();

        // Clamp deck drop within far clip
        float maxSafeDrop = Clamp(farClip * 0.42f, 110.0f, 520.0f);
        float deckZ       = g_Cfg.cloudDeckAltitude;
        if (camPos.z - deckZ > maxSafeDrop) {
            deckZ = camPos.z - maxSafeDrop;
        }

        float colBotR, colBotG, colBotB, colTopR, colTopG, colTopB;
        float sunTintR, sunTintG, sunTintB, overcastSoft;
        float skyBotR, skyBotG, skyBotB;
        ComputeCloudPalette(nightF, 0.25f,
                            colBotR, colBotG, colBotB, colTopR, colTopG, colTopB,
                            sunTintR, sunTintG, sunTintB, overcastSoft,
                            skyBotR, skyBotG, skyBotB);

        float cellSize     = Tune::cloudDeckCellSize;
        float deckRadius   = Clamp(farClip * 0.96f, 220.0f, cellSize * (static_cast<float>(kDeckGridHalf) + 0.5f));
        float descentScale = Lerp(0.72f, 1.0f, altT);

        // Sheet lightning anchor
        float deckFlashX = camPos.x + lightningDeckOffX;
        float deckFlashY = camPos.y + lightningDeckOffY;
        float localCloudDensity = 0.0f;

        float shiftedX = camPos.x - deckWindOffsetX;
        float shiftedY = camPos.y - deckWindOffsetY;
        int32_t centerGx = static_cast<int32_t>(std::floor(shiftedX / cellSize));
        int32_t centerGy = static_cast<int32_t>(std::floor(shiftedY / cellSize));

        // 2D sun direction for deck shading
        RwV3d deckSunD  = ComputeSunDir3D();
        float deckSunXY = std::sqrt(deckSunD.x * deckSunD.x + deckSunD.y * deckSunD.y + 1e-4f);
        float deckSunX  = deckSunD.x / deckSunXY;
        float deckSunY  = deckSunD.y / deckSunXY;
        float deckDirAmt = (1.0f - nightF) * overcastSoft * 0.95f;

        SavedD3DState savedState;
        savedState.Save(dev, true);

        static const D3DMATRIX kIdentity = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };
        dev->SetTransform(D3DTS_WORLD, &kIdentity);

        dev->SetVertexShader(nullptr);
        dev->SetPixelShader(nullptr);
        dev->SetFVF(kCloud3DFvf);
        dev->SetRenderState(D3DRS_ZENABLE, TRUE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
        dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, Tune::enableMipmaps ? D3DTEXF_LINEAR : D3DTEXF_NONE);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        dev->SetTexture(1, nullptr);

        // Pass B1: Mid/far Z-tested cloud sea ring
        if (drawDeck && farClip > deckRadius * 1.05f) {
            int midCCount = 0;
            float midMaxRad   = Clamp(farClip * 0.97f, deckRadius + 150.0f, 6500.0f);
            float midCellSize = Clamp(midMaxRad / (static_cast<float>(kMidDeckGridHalf) + 0.4f), cellSize * 2.2f, 760.0f);
            float innerFadeLo = deckRadius * 0.55f;
            float innerFadeHi = deckRadius * 0.92f;

            int32_t midCenterGx = static_cast<int32_t>(std::floor(shiftedX / midCellSize));
            int32_t midCenterGy = static_cast<int32_t>(std::floor(shiftedY / midCellSize));

            for (int32_t dy = -kMidDeckGridHalf; dy <= kMidDeckGridHalf && midCCount < kMaxCellCache; ++dy) {
                for (int32_t dx = -kMidDeckGridHalf; dx <= kMidDeckGridHalf && midCCount < kMaxCellCache; ++dx) {
                    int32_t gx = midCenterGx + dx;
                    int32_t gy = midCenterGy + dy;

                    uint32_t h0 = HashGridCell(gx, gy, 31u);
                    uint32_t h1 = HashGridCell(gx, gy, 37u);
                    uint32_t h2 = HashGridCell(gx, gy, 41u);

                    float jitterX = (Hash01(h1) - 0.5f) * midCellSize * 0.45f;
                    float jitterY = (Hash01(h2) - 0.5f) * midCellSize * 0.45f;
                    float wx = (static_cast<float>(gx) + 0.5f) * midCellSize + jitterX + deckWindOffsetX;
                    float wy = (static_cast<float>(gy) + 0.5f) * midCellSize + jitterY + deckWindOffsetY;

                    float distX = wx - camPos.x;
                    float distY = wy - camPos.y;
                    float distH = std::sqrt(distX * distX + distY * distY);
                    if (distH < innerFadeLo || distH > midMaxRad) continue;

                    float innerBlend = SmoothStep((distH - innerFadeLo) / (innerFadeHi - innerFadeLo + 1.0f));
                    float outerBlend = 1.0f - SmoothStep((distH - midMaxRad * 0.72f) / (midMaxRad * 0.28f));
                    float ringFade   = innerBlend * outerBlend;
                    if (ringFade <= 0.01f) continue;

                    float wave       = EvalDeckMacroWave(wx - deckWindOffsetX, wy - deckWindOffsetY);
                    float wave01     = 0.5f + 0.5f * wave;
                    float cellThresh = Lerp(Hash01(h0), 1.0f - wave01, 0.65f);
                    float midCov     = Tune::cloudDeckWeatherAware
                                       ? Clamp(effCoverage + ComputeSpatialMarineFactor(wx, wy) * smoothLowerSkyFade, 0.0f, 1.0f)
                                       : effCoverage;
                    float covFade    = SmoothStep((midCov - cellThresh + 0.22f) / 0.30f);
                    if (covFade <= 0.01f) continue;

                    float hazeT    = SmoothStep((distH - deckRadius) / (midMaxRad * 0.85f));
                    float sizeVar  = Lerp(0.90f, 1.38f, Hash01(h2 >> 4)) * descentScale;
                    float waveH    = wave * 34.0f + (Hash01(h0 >> 3) - 0.5f) * 14.0f;

                    DeckCellCache cell{};
                    cell.wx      = wx;
                    cell.wy      = wy;
                    cell.wzBase  = deckZ - 26.0f + waveH * 0.45f;
                    cell.wzTop   = deckZ + waveH;
                    cell.topOffX = (Hash01(h0 >> 6) - 0.5f) * 55.0f;
                    cell.topOffY = (Hash01(h1 >> 6) - 0.5f) * 55.0f;
                    cell.rBase   = midCellSize * 1.46f * sizeVar;
                    cell.rTop    = midCellSize * 1.12f * sizeVar;
                    cell.rot     = Hash01(h1 >> 4) * 2.0f * PI;
                    cell.tex0    = static_cast<uint8_t>(h1 % static_cast<uint32_t>(cloudTexCount));
                    cell.tex1    = static_cast<uint8_t>(h2 % static_cast<uint32_t>(cloudTexCount));
                    cell.flags   = (((h0 & 1u) != 0) ? 4u : 0u) | 16u;

                    if (effBlanketFill > 0.04f) {
                        uint8_t baseA = static_cast<uint8_t>(Clamp<int>(
                            static_cast<int>(std::round(masterAlpha * 0.88f * effBlanketFill * ringFade * covFade)), 0, 235));
                        if (baseA > 1) {
                            float br = Lerp(colBotR * 0.84f, skyBotR, hazeT * 0.35f);
                            float bg = Lerp(colBotG * 0.85f, skyBotG, hazeT * 0.35f);
                            float bb = Lerp(colBotB * 0.88f, skyBotB, hazeT * 0.35f);
                            cell.cBase  = MakeColorRGB(baseA, br, bg, bb);
                            cell.flags |= 1u;
                        }
                    }

                    uint8_t topA = static_cast<uint8_t>(Clamp<int>(
                        static_cast<int>(std::round(masterAlpha * 0.84f * ringFade * covFade)), 0, 228));
                    if (topA > 1) {
                        float crownShade = Lerp(0.28f, 0.88f, wave01 * 0.72f + Hash01(h2 >> 8) * 0.28f);
                        float tr = Lerp(Lerp(colBotR, colTopR, crownShade), skyBotR, hazeT * 0.32f);
                        float tg = Lerp(Lerp(colBotG, colTopG, crownShade), skyBotG, hazeT * 0.32f);
                        float tb = Lerp(Lerp(colBotB, colTopB, crownShade), skyBotB, hazeT * 0.32f);
                        cell.cTop   = MakeColorRGB(topA, tr, tg, tb);
                        cell.flags |= 2u;
                    }

                    if ((cell.flags & 11u) != 0) {
                        g_CellCache[midCCount++] = cell;
                    }
                }
            }
            StreamDrawCellCache(dev, cloudTexs, cloudTexCount, g_CellCache, midCCount, deckSunX, deckSunY, deckDirAmt);
        }

        // Pass B2: Inner Z-tested cloud deck
        int innerCCount = 0;
        if (drawDeck)
        for (int32_t dy = -kDeckGridHalf; dy <= kDeckGridHalf && innerCCount < kMaxCellCache; ++dy) {
            for (int32_t dx = -kDeckGridHalf; dx <= kDeckGridHalf && innerCCount < kMaxCellCache; ++dx) {
                int32_t gx = centerGx + dx;
                int32_t gy = centerGy + dy;

                uint32_t h0 = HashGridCell(gx, gy, 1u);
                uint32_t h1 = HashGridCell(gx, gy, 2u);
                uint32_t h2 = HashGridCell(gx, gy, 3u);

                float jitterX = (Hash01(h1) - 0.5f) * cellSize * 0.45f;
                float jitterY = (Hash01(h2) - 0.5f) * cellSize * 0.45f;
                float wx = (static_cast<float>(gx) + 0.5f) * cellSize + jitterX + deckWindOffsetX;
                float wy = (static_cast<float>(gy) + 0.5f) * cellSize + jitterY + deckWindOffsetY;

                float distX = wx - camPos.x;
                float distY = wy - camPos.y;
                float distH = std::sqrt(distX * distX + distY * distY);
                if (distH > deckRadius) continue;

                float edgeFade = 1.0f - SmoothStep((distH - deckRadius * 0.78f) / (deckRadius * 0.22f));
                if (edgeFade <= 0.01f) continue;

                // 3-tier macro-wave cloud sea
                float wave       = EvalDeckMacroWave(wx - deckWindOffsetX, wy - deckWindOffsetY);
                float wave01     = 0.5f + 0.5f * wave;
                float cellThresh = Lerp(Hash01(h0), 1.0f - wave01, 0.65f);
                float inCov      = Tune::cloudDeckWeatherAware
                                   ? Clamp(effCoverage + ComputeSpatialMarineFactor(wx, wy) * smoothLowerSkyFade, 0.0f, 1.0f)
                                   : effCoverage;
                float covFade    = SmoothStep((inCov - cellThresh + 0.22f) / 0.30f);
                if (covFade <= 0.01f) continue;
                float waveH    = wave * 35.0f + (Hash01(h0 >> 3) - 0.5f) * 14.0f;
                float wzMid    = deckZ + waveH;
                float dist3D   = std::sqrt(distH * distH + (wzMid - camPos.z) * (wzMid - camPos.z));
                float nearFade = SmoothStep((dist3D - 18.0f) / 36.0f);
                float sizeVar  = Lerp(0.84f, 1.34f, Hash01(h2 >> 4)) * descentScale;

                // Trough drop-shadow and crest self-shadowing
                float baseShiftX = Tune::enableDeckSelfShadow ? (-deckSunX * 18.0f * (1.0f - nightF)) : 0.0f;
                float baseShiftY = Tune::enableDeckSelfShadow ? (-deckSunY * 18.0f * (1.0f - nightF)) : 0.0f;
                float selfShadowMul = 1.0f;
                if (Tune::enableDeckSelfShadow && nightF < 0.85f && deckSunD.z < 0.48f) {
                    float upWave = EvalDeckMacroWave((wx - deckWindOffsetX) + deckSunX * cellSize,
                                                     (wy - deckWindOffsetY) + deckSunY * cellSize);
                    if (upWave > wave + 0.18f) {
                        float hDiff  = Clamp((upWave - wave - 0.18f) / 0.55f, 0.0f, 1.0f);
                        float lowSun = 1.0f - SmoothStep(deckSunD.z / 0.48f);
                        selfShadowMul = 1.0f - (hDiff * lowSun * (1.0f - nightF) * 0.22f);
                    }
                }

                DeckCellCache cell{};
                cell.wx      = wx + baseShiftX;
                cell.wy      = wy + baseShiftY;
                cell.wzBase  = deckZ - 26.0f + waveH * 0.45f;
                cell.wzTop   = wzMid;
                cell.wzCap   = wzMid + 18.0f + Hash01(h1 >> 8) * 8.0f;
                cell.topOffX = (Hash01(h0 >> 6) - 0.5f) * 28.0f - baseShiftX;
                cell.topOffY = (Hash01(h1 >> 6) - 0.5f) * 28.0f - baseShiftY;
                cell.capOffX = cell.topOffX + deckSunX * 14.0f + (Hash01(h2 >> 6) - 0.5f) * 18.0f;
                cell.capOffY = cell.topOffY + deckSunY * 14.0f + (Hash01(h0 >> 9) - 0.5f) * 18.0f;
                cell.rBase   = cellSize * 1.48f * sizeVar;
                cell.rTop    = cellSize * 1.08f * sizeVar;
                cell.rCap    = cellSize * 0.72f * sizeVar;
                cell.rot     = Hash01(h1 >> 4) * 2.0f * PI;
                cell.tex0    = static_cast<uint8_t>(h1 % static_cast<uint32_t>(cloudTexCount));
                cell.tex1    = static_cast<uint8_t>(h2 % static_cast<uint32_t>(cloudTexCount));
                cell.tex2    = static_cast<uint8_t>((h0 ^ h2) % static_cast<uint32_t>(cloudTexCount));
                cell.flags   = (((h0 & 1u) != 0) ? 4u : 0u) | 16u;

                if (distH < cellSize * 0.95f) {
                    float horizProx = 1.0f - SmoothStep(distH / (cellSize * 0.95f));
                    float candDens  = horizProx * covFade;
                    if (candDens > localCloudDensity) localCloudDensity = candDens;
                }

                // Sheet lightning flash
                float cellFlash = 0.0f;
                if (lightningIntensity > 0.01f && g_Cfg.enableStormLightning) {
                    float fdx = wx - deckFlashX;
                    float fdy = wy - deckFlashY;
                    float fDist = std::sqrt(fdx * fdx + fdy * fdy);
                    if (fDist < 340.0f) {
                        cellFlash = Clamp(lightningIntensity * (1.0f - SmoothStep(fDist / 340.0f)) * Tune::stormLightningStrength * 0.88f, 0.0f, 0.90f);
                    }
                }

                // Tier 1: trough base
                if (effBlanketFill > 0.04f) {
                    uint8_t baseA = static_cast<uint8_t>(Clamp<int>(
                        static_cast<int>(std::round(masterAlpha * 0.88f * effBlanketFill * edgeFade * nearFade * covFade)),
                        0, 232));
                    if (baseA > 1) {
                        float troughMul = Lerp(0.76f, 0.92f, wave01);
                        float br = Lerp(colBotR * troughMul, 205.0f, cellFlash);
                        float bg = Lerp(colBotG * (troughMul + 0.01f), 225.0f, cellFlash);
                        float bb = Lerp(colBotB * (troughMul + 0.04f), 255.0f, cellFlash);
                        cell.cBase = MakeColorRGB(baseA, br, bg, bb);
                        cell.flags |= 1u;
                    }
                }

                // Tier 2: mid billows
                uint8_t midA = static_cast<uint8_t>(Clamp<int>(
                    static_cast<int>(std::round(masterAlpha * 0.82f * edgeFade * nearFade * covFade)),
                    0, 224));
                if (midA > 1) {
                    float midShade = Lerp(0.24f, 0.80f, wave01 * 0.75f + Hash01(h2 >> 8) * 0.25f);
                    float tr = Lerp(Lerp(colBotR, colTopR, midShade) * selfShadowMul, 225.0f, cellFlash);
                    float tg = Lerp(Lerp(colBotG, colTopG, midShade) * selfShadowMul, 238.0f, cellFlash);
                    float tb = Lerp(Lerp(colBotB, colTopB, midShade) * Lerp(1.0f, selfShadowMul, 0.78f), 255.0f, cellFlash);
                    cell.cTop = MakeColorRGB(midA, tr, tg, tb);
                    cell.flags |= 2u;
                }

                // Tier 3: ridge caps
                if (wave01 > 0.60f && ((h2 & 3u) != 0)) {
                    float crestT = SmoothStep((wave01 - 0.60f) / 0.28f);
                    uint8_t capA = static_cast<uint8_t>(Clamp<int>(
                        static_cast<int>(std::round(masterAlpha * 0.86f * crestT * edgeFade * nearFade * covFade)),
                        0, 235));
                    if (capA > 2) {
                        float capShade = Lerp(0.84f, 1.00f, crestT);
                        float cr = Lerp(Lerp(colBotR, colTopR, capShade), 235.0f, cellFlash);
                        float cg = Lerp(Lerp(colBotG, colTopG, capShade), 244.0f, cellFlash);
                        float cb = Lerp(Lerp(colBotB, colTopB, capShade), 255.0f, cellFlash);
                        cell.cCap = MakeColorRGB(capA, cr, cg, cb);
                        cell.flags |= 8u;
                    }
                }

                if ((cell.flags & 11u) != 0) {
                    g_CellCache[innerCCount++] = cell;
                }
            }
        }
        if (drawDeck) {
            StreamDrawCellCache(dev, cloudTexs, cloudTexCount, g_CellCache, innerCCount, deckSunX, deckSunY, deckDirAmt);
        }

        // Pass B3: Crossed-plane cloud volumes
        if (drawVol) {
            float volCell   = Clamp(Tune::cloudDeckCellSize * 0.95f, 80.0f, 175.0f);
            float volMaxRad = volCell * (static_cast<float>(kVolGridHalf) + 0.45f);
            float volCov    = Tune::cloudDeckWeatherAware ? Clamp(Lerp(0.32f, 0.88f, smoothCoverage), 0.25f, 0.92f) : 0.78f;

            int32_t vCenterGx = static_cast<int32_t>(std::floor(shiftedX / volCell));
            int32_t vCenterGy = static_cast<int32_t>(std::floor(shiftedY / volCell));
            int volCount = 0;
            constexpr int kMaxVolMounds = (2 * kVolGridHalf + 1) * (2 * kVolGridHalf + 1);

            for (int32_t dy = -kVolGridHalf; dy <= kVolGridHalf && volCount < kMaxVolMounds; ++dy) {
                for (int32_t dx = -kVolGridHalf; dx <= kVolGridHalf && volCount < kMaxVolMounds; ++dx) {
                    int32_t gx = vCenterGx + dx;
                    int32_t gy = vCenterGy + dy;

                    uint32_t h0 = HashGridCell(gx, gy, 97u);
                    uint32_t h1 = HashGridCell(gx, gy, 101u);
                    uint32_t h2 = HashGridCell(gx, gy, 103u);

                    float covFade = SmoothStep((volCov - Hash01(h0) + 0.14f) / 0.24f);
                    if (covFade <= 0.02f) continue;

                    float wx = (static_cast<float>(gx) + 0.5f) * volCell + (Hash01(h1) - 0.5f) * volCell * 0.58f + deckWindOffsetX;
                    float wy = (static_cast<float>(gy) + 0.5f) * volCell + (Hash01(h2) - 0.5f) * volCell * 0.58f + deckWindOffsetY;
                    float dX = wx - camPos.x;
                    float dY = wy - camPos.y;
                    float dH = std::sqrt(dX * dX + dY * dY);
                    if (dH > volMaxRad) continue;

                    float edgeFade = 1.0f - SmoothStep((dH - volMaxRad * 0.55f) / (volMaxRad * 0.45f));
                    if (edgeFade <= 0.02f) continue;

                    float waveV    = EvalDeckMacroWave(wx - deckWindOffsetX, wy - deckWindOffsetY);
                    float moundZ   = g_Cfg.cloudDeckAltitude + waveV * 28.0f + (Hash01(h0 >> 3) - 0.5f) * 14.0f;
                    float dist3D   = std::sqrt(dH * dH + (moundZ - camPos.z) * (moundZ - camPos.z));

                    if (dH < volCell * 0.92f) {
                        float prox = (1.0f - SmoothStep(dH / (volCell * 0.92f))) * covFade;
                        if (prox > localCloudDensity) localCloudDensity = prox;
                    }

                    // Near-distance fade (35..95m)
                    float nearFade = SmoothStep((dist3D - 35.0f) / 60.0f);
                    if (nearFade <= 0.02f) continue;

                    float pFlash = 0.0f;
                    if (lightningIntensity > 0.01f && g_Cfg.enableStormLightning) {
                        float fDist = std::sqrt((wx - deckFlashX) * (wx - deckFlashX) + (wy - deckFlashY) * (wy - deckFlashY));
                        if (fDist < 320.0f) {
                            pFlash = Clamp(lightningIntensity * (1.0f - SmoothStep(fDist / 320.0f)) * Tune::stormLightningStrength * 0.85f, 0.0f, 0.90f);
                        }
                    }

                    float moundScale = Lerp(0.90f, 1.36f, Hash01(h2 >> 4));
                    uint8_t ma = static_cast<uint8_t>(Clamp<int>(
                        static_cast<int>(std::round(static_cast<float>(Tune::cloudDeckOpacity) * 0.54f * volBandAlpha * covFade * edgeFade * nearFade)),
                        0, 150));
                    if (ma <= 2) continue;

                    WorldVolMound vm{};
                    vm.wx     = wx;
                    vm.wy     = wy;
                    vm.wz     = moundZ + 8.0f;
                    vm.rHoriz = volCell * 0.58f * moundScale;
                    vm.halfH  = volCell * 0.24f * moundScale;
                    vm.rot    = Hash01(h1 >> 4) * PI;
                    vm.botR   = Lerp(Lerp(colBotR, colTopR, 0.22f), 205.0f, pFlash);
                    vm.botG   = Lerp(Lerp(colBotG, colTopG, 0.22f), 225.0f, pFlash);
                    vm.botB   = Lerp(Lerp(colBotB, colTopB, 0.22f), 255.0f, pFlash);
                    vm.topR   = Lerp(Lerp(colBotR, colTopR, 0.92f), 225.0f, pFlash);
                    vm.topG   = Lerp(Lerp(colBotG, colTopG, 0.92f), 238.0f, pFlash);
                    vm.topB   = Lerp(Lerp(colBotB, colTopB, 0.92f), 255.0f, pFlash);
                    vm.alpha  = ma;
                    vm.texH   = static_cast<uint8_t>(h0 % static_cast<uint32_t>(cloudTexCount));
                    vm.texV0  = static_cast<uint8_t>(h1 % static_cast<uint32_t>(cloudTexCount));
                    vm.texV1  = static_cast<uint8_t>(h2 % static_cast<uint32_t>(cloudTexCount));
                    vm.flipU  = static_cast<uint8_t>(h0 & 1u);
                    g_VolMounds[volCount++] = vm;
                }
            }
            StreamDrawWorldVolumes(dev, cloudTexs, cloudTexCount, g_VolMounds, volCount, camPos);
        }


        // Fly-through mist
        float targetMist = 0.0f;
        if (g_Cfg.enableFlyThroughMist && Tune::flyThroughMistOpacity > 0.01f) {
            float vertDist = std::fabs(camPos.z - deckZ);
            if (vertDist < 48.0f) {
                float vertBand = 1.0f - SmoothStep(vertDist / 48.0f);
                float cellCov  = Clamp(localCloudDensity * 1.15f + effBlanketFill * 0.45f, 0.0f, 1.0f);
                float mistEnv  = (altT > volBandAlpha) ? SmoothStep(altT * 1.4f) : SmoothStep(volBandAlpha * 1.4f);
                targetMist     = vertBand * cellCov * Tune::flyThroughMistOpacity * mistEnv;
            }
        }
        smoothMistAlpha += (targetMist - smoothMistAlpha) * 0.14f;
        if (smoothMistAlpha < 0.004f) smoothMistAlpha = 0.0f;

        if (smoothMistAlpha > 0.005f) {
            int32_t swI = *reinterpret_cast<int32_t*>(ADDR_RS_GLOBAL_WIDTH);
            int32_t shI = *reinterpret_cast<int32_t*>(ADDR_RS_GLOBAL_HEIGHT);
            float sw = static_cast<float>(swI > 0 ? swI : 1280);
            float sh = static_cast<float>(shI > 0 ? shI : 720);

            uint8_t mistA = static_cast<uint8_t>(Clamp<int>(static_cast<int>(std::round(smoothMistAlpha * 255.0f)), 0, 210));
            float mR = Lerp(colBotR, colTopR, 0.55f);
            float mG = Lerp(colBotG, colTopG, 0.55f);
            float mB = Lerp(colBotB, colTopB, 0.55f);
            D3DCOLOR mistCol = MakeColorRGB(mistA, mR, mG, mB);

            MistVertex mq[4] = {
                { -0.5f,      -0.5f,      0.0f, 1.0f, mistCol },
                { sw - 0.5f,  -0.5f,      0.0f, 1.0f, mistCol },
                { -0.5f,      sh - 0.5f,  0.0f, 1.0f, mistCol },
                { sw - 0.5f,  sh - 0.5f,  0.0f, 1.0f, mistCol }
            };

            dev->SetTexture(0, nullptr);
            dev->SetRenderState(D3DRS_ZENABLE, FALSE);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
            dev->SetFVF(kMistFvf);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, mq, sizeof(MistVertex));
        }

        dev->SetTexture(0, nullptr);
        savedState.Restore(dev);
    }

} g_Clouds;

// ============================================================================
// Callsite hooks
// ============================================================================
using VoidFn = void(__cdecl*)();

static VoidFn oCloudsRender           = nullptr;
static VoidFn oRenderRoads            = nullptr;
static VoidFn oHorizonBottomRender    = nullptr;
static VoidFn oVolumetricCloudsRender = nullptr;
static VoidFn oPlaneTrailsRefl        = nullptr;
static VoidFn oPlaneTrailsMain        = nullptr;
static VoidFn oPlaneTrailsUpdate      = nullptr;

struct CallSiteRecord {
    uintptr_t addr   = 0;
    VoidFn    hookFn = nullptr;
    VoidFn    origFn = nullptr;
};
static CallSiteRecord g_CallHooks[8] = {};
static int            g_CallHookCount = 0;

static void RecordCallHook(uintptr_t addr, VoidFn hookFn, VoidFn origFn) {
    if (g_CallHookCount < 8) {
        g_CallHooks[g_CallHookCount++] = { addr, hookFn, origFn };
    }
}

static uint32_t g_SehFaultCount = 0;

static void SafeUpdate() {
    __try {
        g_Clouds.Update();
        g_Clouds.UpdateDebugHotkeys();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (++g_SehFaultCount <= 5) {
            DbgLog("SEH CAUGHT in Update (code=0x%08lX)", GetExceptionCode());
        }
    }
}

static void SafeRenderSkyDome() {
    SafeUpdate();
    __try {
        g_Clouds.RenderSkyDome();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (++g_SehFaultCount <= 5) {
            DbgLog("SEH CAUGHT in RenderSkyDome (code=0x%08lX)", GetExceptionCode());
        }
    }
}

static void SafeRenderCloudDeck() {
    __try {
        g_Clouds.RenderCloudDeck();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (++g_SehFaultCount <= 5) {
            DbgLog("SEH CAUGHT in RenderCloudDeck (code=0x%08lX)", GetExceptionCode());
        }
    }
}

static void __cdecl HookAfterCloudsRender() {
    if (oCloudsRender)
        oCloudsRender();
    SafeRenderSkyDome();
}

static void __cdecl HookBeforeRenderRoads() {
    SafeRenderSkyDome();
    if (oRenderRoads)
        oRenderRoads();
}

static void __cdecl HookHorizonBottomRender() {
    if ((!g_Cfg.enabled || !g_Cfg.disableVanillaHorizonClouds) && oHorizonBottomRender) {
        oHorizonBottomRender();
    }
}

static void __cdecl HookVolumetricCloudsRender() {
    if ((!g_Cfg.enabled || !g_Cfg.disableVanillaVolumetricClouds) && oVolumetricCloudsRender) {
        oVolumetricCloudsRender();
    }
    SafeRenderCloudDeck();
}

static void __cdecl HookPlaneTrailsRefl() {
    ++g_TrailHookCalls;
    if ((!g_Cfg.enabled || !g_Cfg.disableVanillaPlaneTrails) && oPlaneTrailsRefl) {
        oPlaneTrailsRefl();
    }
}

static void __cdecl HookPlaneTrailsMain() {
    ++g_TrailHookCalls;
    if ((!g_Cfg.enabled || !g_Cfg.disableVanillaPlaneTrails) && oPlaneTrailsMain) {
        oPlaneTrailsMain();
    }
}

static void __cdecl HookPlaneTrailsUpdate() {
    if ((!g_Cfg.enabled || !g_Cfg.disableVanillaPlaneTrails) && oPlaneTrailsUpdate) {
        oPlaneTrailsUpdate();
    }
}

static bool ChainDirectCallSite(uintptr_t addr, VoidFn hookFn, VoidFn& outOrig, const char* label) {
    uint8_t* p = reinterpret_cast<uint8_t*>(addr);
    if (p[0] != 0xE8) {
        DbgLog("NOTE: Callsite %s at 0x%X is 0x%02X (not E8)", label, static_cast<unsigned>(addr), p[0]);
        return false;
    }
    DWORD oldProt = 0;
    if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
        int32_t rel = *reinterpret_cast<int32_t*>(p + 1);
        outOrig = reinterpret_cast<VoidFn>(static_cast<intptr_t>(addr) + 5 + static_cast<intptr_t>(rel));
        int32_t newRel = static_cast<int32_t>(reinterpret_cast<intptr_t>(hookFn) - (static_cast<intptr_t>(addr) + 5));
        *reinterpret_cast<int32_t*>(p + 1) = newRel;
        FlushInstructionCache(GetCurrentProcess(), p, 5);
        VirtualProtect(p, 5, oldProt, &oldProt);
        RecordCallHook(addr, hookFn, outOrig);
        DbgLog("Hooked %s at 0x%X (chained to 0x%X)", label,
               static_cast<unsigned>(addr),
               static_cast<unsigned>(reinterpret_cast<uintptr_t>(outOrig)));
        return true;
    }
    return false;
}

static bool PatchCallInRange(uintptr_t start, uintptr_t end, uintptr_t targetFn, VoidFn hookFn, VoidFn& outOrig, const char* label) {
    int count = 0;
    for (uintptr_t addr = start; addr + 5 <= end; ++addr) {
        uint8_t* p = reinterpret_cast<uint8_t*>(addr);
        if (p[0] == 0xE8) {
            int32_t rel = *reinterpret_cast<int32_t*>(p + 1);
            if (static_cast<intptr_t>(addr) + 5 + static_cast<intptr_t>(rel) == static_cast<intptr_t>(targetFn)) {
                DWORD oldProt = 0;
                if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
                    outOrig = reinterpret_cast<VoidFn>(targetFn);
                    int32_t newRel = static_cast<int32_t>(reinterpret_cast<intptr_t>(hookFn) - (static_cast<intptr_t>(addr) + 5));
                    *reinterpret_cast<int32_t*>(p + 1) = newRel;
                    FlushInstructionCache(GetCurrentProcess(), p, 5);
                    VirtualProtect(p, 5, oldProt, &oldProt);
                    RecordCallHook(addr, hookFn, outOrig);
                    ++count;
                    DbgLog("Hooked %s at 0x%X", label, static_cast<unsigned>(addr));
                }
            }
        }
    }
    return count > 0;
}

static bool IsReadableMemory(uintptr_t addr, size_t len) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<const void*>(addr), &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
    if (mbi.State != MEM_COMMIT) return false;
    constexpr DWORD kReadable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                                PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if ((mbi.Protect & kReadable) == 0 || (mbi.Protect & PAGE_GUARD) != 0) return false;
    uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    return addr + len <= regionEnd;
}

static bool IsGameVersion10US() {
    if (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) != 0x400000u) return false;
    if (!IsReadableMemory(0x82457Cu, 4)) return false;
    if (ReadMem<uint32_t>(0x82457Cu) == 0x94BFu) return true;
    return IsReadableMemory(ADDR_HORIZON_BOTTOM_CALL, 1) &&
           IsReadableMemory(ADDR_VOLUMETRIC_CLOUDS_CALL, 1) &&
           ReadMem<uint8_t>(ADDR_HORIZON_BOTTOM_CALL) == 0xE8 &&
           ReadMem<uint8_t>(ADDR_VOLUMETRIC_CLOUDS_CALL) == 0xE8;
}

// Redirect CPlaneTrails::Render (0x7178F0 -> 0x7173A0) at 0x53DC9D and 0x53DF9B
static bool InstallPlaneTrailsHook() {
    int hooked = 0;
    const uintptr_t sites[2]  = { ADDR_PLANE_TRAILS_CALL_REFL, ADDR_PLANE_TRAILS_CALL_MAIN };
    const VoidFn    hooks[2]  = { &HookPlaneTrailsRefl, &HookPlaneTrailsMain };
    VoidFn*         origs[2]  = { &oPlaneTrailsRefl, &oPlaneTrailsMain };
    const char*     labels[2] = { "CPlaneTrails::Render (reflection)", "CPlaneTrails::Render (main)" };

    for (int i = 0; i < 2; ++i) {
        uintptr_t site = sites[i];
        const uint8_t* cs = reinterpret_cast<const uint8_t*>(site);
        if (cs[0] != 0xE8) {
            DbgLog("NOTE: byte at 0x%X is 0x%02X (not an E8 call)", static_cast<unsigned>(site), cs[0]);
            continue;
        }
        int32_t   rel    = *reinterpret_cast<const int32_t*>(cs + 1);
        uintptr_t target = static_cast<uintptr_t>(static_cast<intptr_t>(site) + 5 + static_cast<intptr_t>(rel));
        if (target == ADDR_PLANE_TRAILS_RENDER_FN || target < 0x401000u || target > 0x858000u) {
            if (ChainDirectCallSite(site, hooks[i], *origs[i], labels[i])) {
                ++hooked;
            }
        } else {
            DbgLog("NOTE: call at 0x%X goes to in-exe 0x%X (not CPlaneTrails::Render 0x%X); skipping",
                   static_cast<unsigned>(site), static_cast<unsigned>(target), static_cast<unsigned>(ADDR_PLANE_TRAILS_RENDER_FN));
        }
    }

    const uint8_t* updCs = reinterpret_cast<const uint8_t*>(ADDR_PLANE_TRAILS_UPDATE_CALL);
    if (updCs[0] == 0xE8) {
        int32_t   updRel    = *reinterpret_cast<const int32_t*>(updCs + 1);
        uintptr_t updTarget = static_cast<uintptr_t>(static_cast<intptr_t>(ADDR_PLANE_TRAILS_UPDATE_CALL) + 5 + static_cast<intptr_t>(updRel));
        if (updTarget == ADDR_PLANE_TRAILS_UPDATE_FN || updTarget < 0x401000u || updTarget > 0x858000u) {
            if (ChainDirectCallSite(ADDR_PLANE_TRAILS_UPDATE_CALL, &HookPlaneTrailsUpdate, oPlaneTrailsUpdate, "CPlaneTrails::Update")) {
                ++hooked;
            }
        }
    }

    if (hooked == 0) {
        if (PatchCallInRange(0x53DC00u, ADDR_RENDER_SCENE_END, ADDR_PLANE_TRAILS_RENDER_FN, &HookPlaneTrailsMain, oPlaneTrailsMain, "CPlaneTrails::Render (range scan)")) {
            ++hooked;
        }
    }
    return hooked > 0;
}

static void RestoreAllHooksAndPatches() {
    for (int i = g_CallHookCount - 1; i >= 0; --i) {
        const CallSiteRecord& rec = g_CallHooks[i];
        uint8_t* p = reinterpret_cast<uint8_t*>(rec.addr);
        if (p[0] != 0xE8) continue;
        int32_t curRel = *reinterpret_cast<const int32_t*>(p + 1);
        uintptr_t curTarget = static_cast<uintptr_t>(static_cast<intptr_t>(rec.addr) + 5 + static_cast<intptr_t>(curRel));
        if (curTarget != reinterpret_cast<uintptr_t>(rec.hookFn)) continue;
        DWORD oldProt = 0;
        if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
            int32_t origRel = static_cast<int32_t>(reinterpret_cast<intptr_t>(rec.origFn) - (static_cast<intptr_t>(rec.addr) + 5));
            *reinterpret_cast<int32_t*>(p + 1) = origRel;
            FlushInstructionCache(GetCurrentProcess(), p, 5);
            VirtualProtect(p, 5, oldProt, &oldProt);
        }
    }
    g_CallHookCount = 0;

    g_StarsPatch.RestoreIfOwned();
    g_LowCloudPatch.RestoreIfOwned();
    if (g_MoonSizeSaved) {
        WriteMem<uint32_t>(ADDR_MOON_SIZE, g_MoonOrigSize);
        g_MoonSizeSaved = false;
    }
    if (g_PrevExFilter) {
        SetUnhandledExceptionFilter(g_PrevExFilter);
        g_PrevExFilter = nullptr;
    }
}

static void InstallHooks() {
    if (!IsGameVersion10US()) {
        DbgLog("ERROR: Unsupported GTA SA executable (requires GTA SA 1.0 US). Skipping all hooks.");
        return;
    }
    if (!g_Cfg.enabled) {
        DbgLog("ClassicClouds is disabled in INI (Enabled=0); installing passthrough hooks only.");
    }

    ChainDirectCallSite(ADDR_HORIZON_BOTTOM_CALL, &HookHorizonBottomRender, oHorizonBottomRender, "CClouds::RenderBottomFromHeight");
    ChainDirectCallSite(ADDR_VOLUMETRIC_CLOUDS_CALL, &HookVolumetricCloudsRender, oVolumetricCloudsRender, "CClouds::VolumetricCloudsRender");

    g_TrailHookInstalled = InstallPlaneTrailsHook();
    if (!g_TrailHookInstalled) {
        DbgLog("WARNING: could not find any CPlaneTrails::Render callsite; vanilla plane trails cannot be suppressed");
    }

    ApplyVanillaStarsPatch();
    ApplyVanillaLowCloudsPatch();
    ApplyMoonSize();

    if (!PatchCallInRange(ADDR_RENDER_SCENE_START, ADDR_RENDER_SCENE_END, ADDR_CLOUDS_RENDER_FN, &HookAfterCloudsRender, oCloudsRender, "CClouds::Render") &&
        !PatchCallInRange(ADDR_RENDER_SCENE_START, ADDR_RENDER_SCENE_END, ADDR_RENDER_ROADS_FN, &HookBeforeRenderRoads, oRenderRoads, "CRenderer::RenderRoads")) {
        DbgLog("ERROR: Could not find CClouds::Render or CRenderer::RenderRoads in RenderScene!");
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        ResolvePaths(hModule);
        LoadIni();
        if (g_Cfg.debugLog) {
            FILE* f = std::fopen(g_LogPath, "w");
            if (f) {
                std::fprintf(f, "=== ClassicClouds.asi Log Started ===\n");
                std::fclose(f);
            }
            g_PrevExFilter = SetUnhandledExceptionFilter(CrashExceptionFilter);
            DbgLog("INI: %s", g_IniPath);
            DbgLog("Config: Enabled=%d Count=%d Deck=%d (Alt=%.0fm Intensity=%.2f) | DisStars=%d DisLow=%d DisVol=%d DisHor=%d DisTrails=%d",
                   g_Cfg.enabled ? 1 : 0,
                   g_Cfg.cloudCount, g_Cfg.enableCloudDeck ? 1 : 0, g_Cfg.cloudDeckAltitude,
                   g_Cfg.cloudDeckIntensity,
                   g_Cfg.disableVanillaStars ? 1 : 0,
                   g_Cfg.disableVanillaLowClouds ? 1 : 0,
                   g_Cfg.disableVanillaVolumetricClouds ? 1 : 0,
                   g_Cfg.disableVanillaHorizonClouds ? 1 : 0,
                   g_Cfg.disableVanillaPlaneTrails ? 1 : 0);
        }
        g_Clouds.GenerateCloudScatter(g_Cfg.randomizePerLaunch ? static_cast<uint32_t>(GetTickCount64()) : 0x5A17C10Du);
        InstallHooks();
    } else if (reason == DLL_PROCESS_DETACH && lpReserved == nullptr) {
        RestoreAllHooksAndPatches();
        g_Clouds.Shutdown();
    }
    return TRUE;
}
