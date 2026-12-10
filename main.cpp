#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// ============================================================================
// ПРОЦЕДУРНЫЙ СИНТЕЗ ЗВУКА (WAVE В ОПЕРАТИВНОЙ ПАМЯТИ БЕЗ ВНЕШНИХ ФАЙЛОВ)
// ============================================================================
struct ProceduralAudio {
    Sound hitLight{};
    Sound hitHeavy{};
    Sound glassBreak{};
    Sound sparkShort{};
    Sound waterSplash{};
    Sound biosBeep{};
    Sound hddSeek{};
    Sound explosion{};
    Sound fanLoop{};
    bool initialized = false;

    static Sound MakeWaveSound(int sampleRate, float durationSec, auto&& sampleFn) {
        int totalSamples = std::max(1, static_cast<int>(sampleRate * durationSec));
        Wave w{};
        w.frameCount = static_cast<unsigned int>(totalSamples);
        w.sampleRate = static_cast<unsigned int>(sampleRate);
        w.sampleSize = 16;
        w.channels = 1;
        int16_t* data = static_cast<int16_t*>(std::malloc(static_cast<size_t>(totalSamples) * sizeof(int16_t)));
        for (int i = 0; i < totalSamples; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(sampleRate);
            float norm = static_cast<float>(i) / static_cast<float>(totalSamples);
            float s = std::clamp(sampleFn(t, norm, i), -1.0f, 1.0f);
            data[i] = static_cast<int16_t>(s * 32000.0f);
        }
        w.data = data;
        Sound snd = LoadSoundFromWave(w);
        UnloadWave(w);
        return snd;
    }

    void Init() {
        if (initialized) return;
        const int sr = 44100;
        uint32_t seed = 0x1337C0DEu;
        auto rng = [&]() -> float {
            seed = seed * 1664525u + 1013904223u;
            return (static_cast<float>(seed & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu)) * 2.0f - 1.0f;
        };

        hitLight = MakeWaveSound(sr, 0.11f, [&](float t, float n, int) {
            float env = std::exp(-n * 18.0f);
            return (std::sin(2.0f * PI * (240.0f - 120.0f * n) * t) * 0.65f + rng() * 0.45f) * env;
        });

        hitHeavy = MakeWaveSound(sr, 0.22f, [&](float t, float n, int) {
            float env = std::exp(-n * 11.0f);
            return (std::sin(2.0f * PI * (115.0f - 65.0f * n) * t) * 0.75f + rng() * 0.55f) * env;
        });

        glassBreak = MakeWaveSound(sr, 0.28f, [&](float t, float n, int) {
            float env = std::exp(-n * 12.0f);
            float shard = std::sin(2.0f * PI * (2650.0f + 950.0f * std::sin(t * 95.0f)) * t);
            return (shard * 0.45f + rng() * 0.65f) * env;
        });

        sparkShort = MakeWaveSound(sr, 0.14f, [&](float t, float n, int) {
            float env = std::exp(-n * 22.0f);
            float crackle = (rng() > 0.2f) ? rng() : std::sin(2.0f * PI * 1450.0f * t);
            return crackle * env * 0.85f;
        });

        waterSplash = MakeWaveSound(sr, 0.20f, [&](float t, float n, int) {
            float env = std::sin(n * PI) * std::exp(-n * 3.0f);
            float hiss = rng() * (0.6f + 0.4f * std::sin(2.0f * PI * 320.0f * t));
            return hiss * env * 0.6f;
        });

        biosBeep = MakeWaveSound(sr, 0.13f, [&](float t, float n, int) {
            float env = (n < 0.85f) ? 1.0f : (1.0f - n) / 0.15f;
            float sq = (std::sin(2.0f * PI * 920.0f * t) >= 0.0f) ? 0.55f : -0.55f;
            return sq * env;
        });

        hddSeek = MakeWaveSound(sr, 0.09f, [&](float t, float n, int) {
            float env = std::exp(-n * 26.0f);
            return (rng() * 0.5f + std::sin(2.0f * PI * (520.0f + 380.0f * n) * t) * 0.45f) * env;
        });

        explosion = MakeWaveSound(sr, 0.95f, [&](float t, float n, int) {
            float env = std::exp(-n * 4.2f);
            float boom = std::sin(2.0f * PI * (72.0f * std::exp(-n * 2.8f) + 18.0f) * t);
            return (boom * 0.85f + rng() * 0.75f) * env;
        });

        fanLoop = MakeWaveSound(sr, 0.50f, [&](float t, float, int) {
            float blade = std::sin(2.0f * PI * 68.0f * t) * 0.35f + std::sin(2.0f * PI * 136.0f * t) * 0.15f;
            return (blade + rng() * 0.08f) * 0.25f;
        });

        initialized = true;
    }

    void Shutdown() {
        if (!initialized) return;
        if (IsSoundPlaying(fanLoop)) StopSound(fanLoop);
        UnloadSound(hitLight);
        UnloadSound(hitHeavy);
        UnloadSound(glassBreak);
        UnloadSound(sparkShort);
        UnloadSound(waterSplash);
        UnloadSound(biosBeep);
        UnloadSound(hddSeek);
        UnloadSound(explosion);
        UnloadSound(fanLoop);
        initialized = false;
    }
};

// ============================================================================
// ПРОЦЕДУРНЫЕ ТЕКСТУРЫ ВЫСОКОГО РАЗРЕШЕНИЯ (IMAGE -> TEXTURE2D)
// ============================================================================
struct ProceduralTextures {
    Texture2D pcb{};
    Texture2D brushedMetal{};
    Texture2D heatsinkFins{};
    Texture2D oakWood{};
    Texture2D psuGrille{};
    bool ready = false;

    static Texture2D BuildPcbTexture() {
        const int w = 256, h = 256;
        Image img = GenImageColor(w, h, Color{ 20, 26, 35, 255 });
        for (int y = 8; y < h; y += 16) {
            for (int x = 0; x < w; ++x) {
                int yy = y + ((x / 48) % 2) * 4;
                ImageDrawPixel(&img, x, yy, Color{ 195, 130, 38, 95 });
                if (x % 32 == 0) {
                    ImageDrawCircle(&img, x, yy, 2, Color{ 235, 185, 70, 145 });
                }
            }
        }
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        return tex;
    }

    static Texture2D BuildBrushedMetalTexture() {
        const int w = 128, h = 128;
        Image img = GenImageColor(w, h, Color{ 62, 74, 94, 255 });
        uint32_t s = 0x55AA1122u;
        for (int y = 0; y < h; ++y) {
            s = s * 1664525u + 1013904223u;
            int delta = static_cast<int>((s & 0x1Fu)) - 15;
            uint8_t r = static_cast<uint8_t>(std::clamp(62 + delta, 25, 130));
            uint8_t g = static_cast<uint8_t>(std::clamp(74 + delta, 30, 145));
            uint8_t b = static_cast<uint8_t>(std::clamp(94 + delta, 40, 170));
            ImageDrawLine(&img, 0, y, w - 1, y, Color{ r, g, b, 255 });
        }
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        return tex;
    }

    static Texture2D BuildHeatsinkFinsTexture() {
        const int w = 128, h = 128;
        Image img = GenImageColor(w, h, Color{ 44, 52, 66, 255 });
        for (int x = 0; x < w; x += 4) {
            ImageDrawRectangle(&img, x, 0, 2, h, Color{ 130, 145, 168, 255 });
            ImageDrawRectangle(&img, x + 2, 0, 2, h, Color{ 18, 22, 30, 255 });
        }
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        return tex;
    }

    static Texture2D BuildOakWoodTexture() {
        const int w = 256, h = 256;
        Image img = GenImageColor(w, h, Color{ 98, 62, 34, 255 });
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                float wave = std::sin(x * 0.04f + std::sin(y * 0.08f) * 2.4f) * 14.0f;
                float grain = std::cos(y * 0.45f + wave * 0.1f) * 10.0f;
                int shade = static_cast<int>(wave + grain);
                uint8_t r = static_cast<uint8_t>(std::clamp(104 + shade, 45, 165));
                uint8_t g = static_cast<uint8_t>(std::clamp(66 + shade * 0.7f, 25, 115));
                uint8_t b = static_cast<uint8_t>(std::clamp(36 + shade * 0.45f, 12, 75));
                ImageDrawPixel(&img, x, y, Color{ r, g, b, 255 });
            }
        }
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        return tex;
    }

    static Texture2D BuildPsuGrilleTexture() {
        const int w = 128, h = 128;
        Image img = GenImageColor(w, h, Color{ 20, 24, 32, 255 });
        for (int y = 6; y < h; y += 8) {
            for (int x = 6; x < w; x += 8) {
                ImageDrawCircle(&img, x, y, 2, Color{ 8, 10, 14, 255 });
            }
        }
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        return tex;
    }

    void Init() {
        if (ready) return;
        pcb = BuildPcbTexture();
        brushedMetal = BuildBrushedMetalTexture();
        heatsinkFins = BuildHeatsinkFinsTexture();
        oakWood = BuildOakWoodTexture();
        psuGrille = BuildPsuGrilleTexture();
        ready = true;
    }

    void Shutdown() {
        if (!ready) return;
        UnloadTexture(pcb);
        UnloadTexture(brushedMetal);
        UnloadTexture(heatsinkFins);
        UnloadTexture(oakWood);
        UnloadTexture(psuGrille);
        ready = false;
    }
};

// ============================================================================
// КАТАЛОГ ИЗ 60 СМЕННЫХ ДЕТАЛЕЙ (ПО 10 CPU, GPU, ПЛАТ, ОЗУ, НАКОПИТЕЛЕЙ И БП)
// ============================================================================
enum class PartCategory {
    CPU,
    GPU,
    MOTHERBOARD,
    RAM,
    STORAGE,
    PSU
};

struct PartSpec {
    int id;
    PartCategory cat;
    const char* name;
    const char* info;
    int watts;
    int capWatts;
    bool hasIgpu;
    bool isHdd;
    bool isKcas;
};

static const std::array<PartSpec, 60> gCatalog60 = {{
    // 10 CPU (помечены iGPU / No iGPU)
    {  0, PartCategory::CPU, "Pentium 4 630",        "3.0GHz • iGPU",        84, 0, true,  false, false },
    {  1, PartCategory::CPU, "Core 2 Duo E8400",     "3.0GHz • iGPU",        65, 0, true,  false, false },
    {  2, PartCategory::CPU, "Core i5-2500K",        "3.7GHz • HD3000 iGPU", 95, 0, true,  false, false },
    {  3, PartCategory::CPU, "FX-8350 Black",        "4.0GHz • No iGPU",    125, 0, false, false, false },
    {  4, PartCategory::CPU, "Ryzen 5 5600",         "4.4GHz • No iGPU",     65, 0, false, false, false },
    {  5, PartCategory::CPU, "Ryzen 5 5600G",        "4.4GHz • Vega7 iGPU",  65, 0, true,  false, false },
    {  6, PartCategory::CPU, "Core i5-13400",        "4.6GHz • UHD730 iGPU", 85, 0, true,  false, false },
    {  7, PartCategory::CPU, "Core i5-13400F",       "4.6GHz • No iGPU",     85, 0, false, false, false },
    {  8, PartCategory::CPU, "Ryzen 7 7800X3D",      "5.0GHz • Radeon iGPU",120, 0, true,  false, false },
    {  9, PartCategory::CPU, "Core i9-14900KS",      "6.2GHz • UHD770 iGPU",253, 0, true,  false, false },

    // 10 GPU (2–2.5 слота)
    { 10, PartCategory::GPU, "GeForce 6600 GT",      "128MB • 2-slot",       45, 0, false, false, false },
    { 11, PartCategory::GPU, "GTX 750 Ti StormX",    "2GB • 2-slot",         60, 0, false, false, false },
    { 12, PartCategory::GPU, "Radeon RX 580 8GB",    "8GB • 2.2-slot",      185, 0, false, false, false },
    { 13, PartCategory::GPU, "GTX 1080 Ti FTW3",     "11GB • 2.5-slot",     250, 0, false, false, false },
    { 14, PartCategory::GPU, "RTX 3050 Dual",        "8GB • 2-slot",        130, 0, false, false, false },
    { 15, PartCategory::GPU, "RTX 3060 Ti Twin",     "8GB • 2.2-slot",      200, 0, false, false, false },
    { 16, PartCategory::GPU, "Radeon RX 6700 XT",    "12GB • 2.5-slot",     230, 0, false, false, false },
    { 17, PartCategory::GPU, "RTX 4070 Super",       "12GB • 2.2-slot",     220, 0, false, false, false },
    { 18, PartCategory::GPU, "Radeon RX 7900 XTX",   "24GB • 2.5-slot",     355, 0, false, false, false },
    { 19, PartCategory::GPU, "RTX 4090 Founders",    "24GB • 2.5-slot",     450, 0, false, false, false },

    // 10 Motherboards
    { 20, PartCategory::MOTHERBOARD, "ASRock P4VT8+ ATX",    "LGA775/AGP • ATX",  20, 0, false, false, false },
    { 21, PartCategory::MOTHERBOARD, "Gigabyte GA-EP45-DS3", "LGA775 • ATX",      24, 0, false, false, false },
    { 22, PartCategory::MOTHERBOARD, "ASUS P8Z68-V LX",      "LGA1155 • ATX",     26, 0, false, false, false },
    { 23, PartCategory::MOTHERBOARD, "ASUS M5A97 R2.0",      "AM3+ • ATX",        28, 0, false, false, false },
    { 24, PartCategory::MOTHERBOARD, "MSI B550 Tomahawk",    "AM4 • ATX VRM",     32, 0, false, false, false },
    { 25, PartCategory::MOTHERBOARD, "Gigabyte B760 Gaming", "LGA1700 • ATX",     35, 0, false, false, false },
    { 26, PartCategory::MOTHERBOARD, "ASRock Z790 Pro RS",   "LGA1700 • ATX",     42, 0, false, false, false },
    { 27, PartCategory::MOTHERBOARD, "MSI MAG X670E",        "AM5 • ATX VRM",     45, 0, false, false, false },
    { 28, PartCategory::MOTHERBOARD, "ASUS TUF Z790-PLUS",   "LGA1700 • ATX",     44, 0, false, false, false },
    { 29, PartCategory::MOTHERBOARD, "ROG Maximus Z790",     "LGA1700 • Flagship",  52, 0, false, false, false },

    // 10 RAM
    { 30, PartCategory::RAM, "1GB DDR1-400",          "CL3 • 2.5V",           4, 0, false, false, false },
    { 31, PartCategory::RAM, "4GB DDR2-800",          "CL5 • 1.8V",           4, 0, false, false, false },
    { 32, PartCategory::RAM, "8GB DDR3-1600",         "CL9 • 1.5V",           5, 0, false, false, false },
    { 33, PartCategory::RAM, "16GB DDR4-3200",        "2x8GB • 1.35V",        7, 0, false, false, false },
    { 34, PartCategory::RAM, "32GB DDR4-3600",        "2x16GB • 1.35V",       9, 0, false, false, false },
    { 35, PartCategory::RAM, "16GB DDR5-5200",        "1x16GB • 1.1V",        6, 0, false, false, false },
    { 36, PartCategory::RAM, "32GB DDR5-6000",        "2x16GB • 1.35V",      12, 0, false, false, false },
    { 37, PartCategory::RAM, "32GB DDR5-6800 RGB",    "2x16GB • XMP",        14, 0, false, false, false },
    { 38, PartCategory::RAM, "64GB DDR5-6400",        "2x32GB • 1.4V",       16, 0, false, false, false },
    { 39, PartCategory::RAM, "128GB DDR5-5600 ECC",   "4x32GB • ECC",        22, 0, false, false, false },

    // 10 Storage (SSD & HDD)
    { 40, PartCategory::STORAGE, "WD Caviar 320GB IDE/SATA", "3.5\" HDD 7200rpm", 7, 0, false, true,  false },
    { 41, PartCategory::STORAGE, "Seagate Barracuda 1TB",    "3.5\" HDD 7200rpm", 8, 0, false, true,  false },
    { 42, PartCategory::STORAGE, "WD Blue 2TB 5400rpm",      "3.5\" HDD SATA",    6, 0, false, true,  false },
    { 43, PartCategory::STORAGE, "Toshiba X300 4TB",         "3.5\" HDD 7200rpm",10, 0, false, true,  false },
    { 44, PartCategory::STORAGE, "Kingston A400 480GB",      "2.5\" SATA SSD",    2, 0, false, false, false },
    { 45, PartCategory::STORAGE, "Crucial MX500 1TB",        "2.5\" SATA SSD",    3, 0, false, false, false },
    { 46, PartCategory::STORAGE, "Samsung 870 EVO 2TB",      "2.5\" SATA SSD",    3, 0, false, false, false },
    { 47, PartCategory::STORAGE, "WD Blue SN580 1TB",        "M.2 NVMe Gen4",     4, 0, false, false, false },
    { 48, PartCategory::STORAGE, "Kingston KC3000 2TB",      "M.2 NVMe Gen4",     6, 0, false, false, false },
    { 49, PartCategory::STORAGE, "Samsung 990 PRO 4TB",      "M.2 NVMe Gen4",     7, 0, false, false, false },

    // 10 PSU (включая Aerocool KCAS 700W / 800W / 1000W)
    { 50, PartCategory::PSU, "Aerocool KCAS 700W",      "700W • Взрыв KCAS!", 0,  700, false, false, true  },
    { 51, PartCategory::PSU, "Aerocool KCAS 800W",      "800W • Взрыв KCAS!", 0,  800, false, false, true  },
    { 52, PartCategory::PSU, "Aerocool KCAS 1000W",     "1000W • Взрыв KCAS!",0, 1000, false, false, true  },
    { 53, PartCategory::PSU, "FSP Hydro K Pro 600W",    "600W • 80+ Bronze",  0,  600, false, false, false },
    { 54, PartCategory::PSU, "DeepCool PK650D",         "650W • 80+ Bronze",  0,  650, false, false, false },
    { 55, PartCategory::PSU, "be quiet! Pure 12M 750W", "750W • 80+ Gold",    0,  750, false, false, false },
    { 56, PartCategory::PSU, "Corsair RM850e",          "850W • 80+ Gold",    0,  850, false, false, false },
    { 57, PartCategory::PSU, "MSI MPG A850G",           "850W • ATX 3.0",     0,  850, false, false, false },
    { 58, PartCategory::PSU, "Seasonic Focus 1000W",    "1000W • 80+ Gold",   0, 1000, false, false, false },
    { 59, PartCategory::PSU, "ASUS ROG Thor 1200W",     "1200W • Platinum",   0, 1200, false, false, false }
}};

// ============================================================================
// ФИЗИКА РАЗРУШЕНИЙ: ОСКОЛКИ, КЕЙКАПЫ, ИСКРЫ, КАПЛИ/ЛУЖИ, ОГОНЬ И ДЫМ
// ============================================================================
enum class ParticleKind {
    SHARD,
    KEYCAP,
    SPARK,
    DROPLET,
    FLAME,
    SMOKE,
    SHOCKWAVE
};

struct Particle {
    ParticleKind kind;
    Vector2 pos;
    Vector2 vel;
    float rot;
    float vrot;
    float size;
    float life;
    float maxLife;
    Color color;
    char label[8];
};

struct Puddle {
    Vector2 pos;
    float radius;
    float life;
};

struct CrackLine {
    Vector2 a;
    Vector2 b;
};

struct Keycap {
    char label[8];
    Rectangle rect;
    bool popped;
};

// ============================================================================
// СОСТОЯНИЕ ИГРЫ, ЖЕЛЕЗА, ОС И BIOS
// ============================================================================
enum class ToolType {
    CURSOR,
    CABLE_DRAG,
    HAMMER,
    AXE,
    SCREWDRIVER,
    WATER,
    TORCH,
    REMOVE_COVER,
    PASTE_LIQUID_METAL,
    AIR_DUSTER,
    THERMAL_CAM
};

enum class OsEra {
    WIN_XP,
    WIN_7,
    WIN_10
};

enum class ScreenMode {
    WIN_DESKTOP,
    WIN_HWINFO,
    WIN_FURMARK,
    WIN_OCCT,
    WIN_VICTORIA,
    WIN_DEVMAN,
    BIOS_SETUP,
    BSOD
};

struct GameState {
    ToolType tool = ToolType::CURSOR;
    OsEra era = OsEra::WIN_10;
    ScreenMode mode = ScreenMode::WIN_DESKTOP;
    bool startMenuOpen = false;

    int equippedId[6] = { 6, 12, 25, 33, 44, 50 }; // CPU, GPU, MB, RAM, STORAGE, PSU
    bool breakerOn = true;
    bool powerTripped = false;
    bool kcasDetonated = false;
    bool ashRemains = false;

    // Физический кабель HDMI/DP между GPU и iGPU (задержка переключения 2 сек)
    bool cableToGpu = true;
    bool cableCut = false;
    bool draggingCable = false;
    float cableSwitchTimer = 0.0f;

    // BIOS разгон и защита 105°C
    bool limit105Enabled = true;
    int overclockPercent = 0;

    // Пыль, тепловизор, тряска, вспышка
    float dustPercent = 12.0f;
    bool thermalVision = false;
    float shake = 0.0f;
    float flashAlpha = 0.0f;
    float fanAngle = 0.0f;
    float elapsed = 0.0f;

    // Состояние системного блока
    float caseHp = 100.0f;
    float moboHp = 100.0f;
    float moboScorch = 0.0f;
    bool coolerCoverRemoved = false;
    bool liquidMetalApplied = false;
    float cpuHp = 100.0f;
    float cpuTemp = 44.0f;
    bool cpuBurned = false;

    float gpuHp = 100.0f;
    float gpuTemp = 48.0f;
    bool gpuShroudRemoved = false;
    bool gpuChipDetached = false;
    float gpuScorch = 0.0f;
    float gpuSag = 0.0f;

    float vrmTemp = 39.0f;
    float ramHp = 100.0f;
    bool ramPopped = false;
    float psuHp = 100.0f;
    float psuScorch = 0.0f;
    float ssdHp = 100.0f;
    int badSectors = 4;

    // Состояние монитора и периферии
    float lcdHp = 100.0f;
    float bezelHp = 100.0f;
    float standHp = 100.0f;
    float monTilt = 0.0f;
    std::vector<CrackLine> cracks;
    std::vector<Vector2> lcdHoles;

    float wmHp = 100.0f;
    bool wmCracked = false;
    bool wmShorted = false;

    float kbHp = 100.0f;
    std::vector<Keycap> keys;

    float mouseHp = 100.0f;
    float mouseOffsetX = 0.0f;

    float spkL_Hp = 100.0f;
    float spkR_Hp = 100.0f;
    bool spkL_Torn = false;
    bool spkR_Torn = false;

    // Victoria сканирование секторов
    bool vicScanning = false;
    float vicProgress = 0.0f;
    std::array<uint8_t, 120> vicMap{}; // 0=unscanned, 1=good, 2=slow, 3=bad

    // Каталог 60 деталей модальное окно
    bool catalogOpen = false;
    int catalogTab = 0; // 0..5 categories

    // Частицы и лужи
    std::vector<Particle> particles;
    std::vector<Puddle> puddles;
    std::vector<Vector2> deskScorches;
    std::vector<Vector2> deskScratches;
};

static const PartSpec& GetPart(const GameState& st, PartCategory cat) {
    return gCatalog60[static_cast<size_t>(st.equippedId[static_cast<int>(cat)])];
}

static bool IsPowerLive(const GameState& st) {
    const PartSpec& psu = GetPart(st, PartCategory::PSU);
    return st.breakerOn && !st.powerTripped && !st.kcasDetonated && !st.ashRemains && st.psuHp > 5.0f && !st.wmShorted && psu.capWatts > 0;
}

static bool IsMonitorPowered(const GameState& st) {
    return st.breakerOn && !st.powerTripped && st.bezelHp > 5.0f;
}

static bool IsGpuCode43(const GameState& st) {
    return st.cableToGpu && (st.gpuChipDetached || st.gpuScorch > 0.45f || st.gpuHp < 35.0f || st.gpuSag > 0.08f);
}

static bool HasVideoSignal(const GameState& st) {
    if (!IsPowerLive(st) || !IsMonitorPowered(st) || st.cableCut || st.cableSwitchTimer > 0.0f || st.moboHp < 10.0f || st.cpuBurned) {
        return false;
    }
    if (st.cableToGpu) {
        return st.gpuHp > 8.0f;
    }
    return GetPart(st, PartCategory::CPU).hasIgpu;
}

static int CalcWatts(const GameState& st) {
    if (!IsPowerLive(st)) return 0;
    const PartSpec& cpu = GetPart(st, PartCategory::CPU);
    const PartSpec& gpu = GetPart(st, PartCategory::GPU);
    const PartSpec& mb  = GetPart(st, PartCategory::MOTHERBOARD);
    const PartSpec& ram = GetPart(st, PartCategory::RAM);
    const PartSpec& stg = GetPart(st, PartCategory::STORAGE);

    float load = 0.25f;
    if (st.mode == ScreenMode::WIN_FURMARK) load = 0.96f;
    else if (st.mode == ScreenMode::WIN_OCCT) load = 0.90f;
    else if (st.mode == ScreenMode::WIN_VICTORIA) load = 0.45f;

    float oc = 1.0f + st.overclockPercent / 100.0f;
    int shortAdd = (st.moboScorch > 0.35f || st.gpuScorch > 0.35f) ? 185 : 0;
    return static_cast<int>(cpu.watts * (0.35f + load * 0.55f) * oc + gpu.watts * load * oc + mb.watts + ram.watts + stg.watts + shortAdd);
}

// ============================================================================
// МАКЕТ 1600×900 (ВЕРХНЯЯ СЦЕНА СТОЛА + НИЖНЯЯ ПАНЕЛЬ УПРАВЛЕНИЯ)
// ============================================================================
struct LayoutRects {
    Rectangle topStage{ 0, 0, 1600, 630 };
    Rectangle bottomDock{ 0, 630, 1600, 270 };

    // Левая колонка (150px): ваттметр и автомат 230V
    Rectangle wattmeter{ 18, 370, 132, 118 };
    Rectangle breakerBtn{ 18, 498, 132, 42 };

    // Центральная колонка: колонки, монитор, клавиатура, мышь
    Rectangle spkLeft{ 255, 360, 56, 114 };
    Rectangle spkRight{ 1030, 360, 56, 114 };
    Rectangle monFrame{ 330, 165, 680, 345 };
    Rectangle monScreen{ 344, 179, 652, 317 };
    Rectangle monNeck{ 630, 510, 80, 24 };
    Rectangle monBase{ 585, 534, 170, 14 };

    Rectangle keyboard{ 430, 558, 430, 58 };
    Rectangle mouse{ 882, 558, 66, 58 };

    // Правая колонка (360px): открытый системный блок Mid-Tower
    Rectangle pcCase{ 1220, 135, 360, 480 };
    Rectangle mobo{ 1242, 158, 224, 245 };
    Rectangle cpuBox{ 1300, 192, 68, 62 };
    Rectangle ramBox{ 1396, 180, 46, 92 };
    Rectangle gpuBox{ 1252, 326, 206, 36 };
    Rectangle ssdBox{ 1482, 340, 80, 46 };
    Rectangle psuBox{ 1240, 432, 320, 72 };
    Rectangle gpuPort{ 1212, 332, 16, 24 };
    Rectangle igpuPort{ 1212, 182, 16, 24 };
};

static void InitKeycaps(GameState& st, const LayoutRects& r) {
    st.keys.clear();
    const char* rows[4][12] = {
        { "ESC","1","2","3","4","5","6","7","8","9","0","BKSP" },
        { "TAB","Q","W","E","R","T","Y","U","I","O","P","ENT" },
        { "CAP","A","S","D","F","G","H","J","K","L",";","SHF" },
        { "CTL","WIN","ALT","SP","SP","SP","SP","SP","ALT","FN","M","CTL" }
    };
    float padX = 10.0f, padY = 8.0f;
    float cellW = (r.keyboard.width - padX * 2.0f) / 12.0f;
    float cellH = (r.keyboard.height - padY * 2.0f) / 4.0f;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 12; ++col) {
            Keycap kc{};
            std::snprintf(kc.label, sizeof(kc.label), "%s", rows[row][col]);
            kc.rect = Rectangle{
                r.keyboard.x + padX + col * cellW + 1.5f,
                r.keyboard.y + padY + row * cellH + 1.5f,
                cellW - 3.0f,
                cellH - 3.0f
            };
            kc.popped = false;
            st.keys.push_back(kc);
        }
    }
}

static void ResetVictoria(GameState& st) {
    st.vicScanning = false;
    st.vicProgress = 0.0f;
    for (size_t i = 0; i < st.vicMap.size(); ++i) {
        int r = std::rand() % 100;
        uint8_t s = 1;
        if (st.ssdHp < 45.0f && r < 34) s = 3;
        else if (r < static_cast<int>(6.0f + (100.0f - st.ssdHp) * 0.25f)) s = 2;
        st.vicMap[i] = s;
    }
}

static void RebuildPc(GameState& st, const LayoutRects& layout) {
    st.breakerOn = true;
    st.powerTripped = false;
    st.kcasDetonated = false;
    st.ashRemains = false;
    st.cableToGpu = true;
    st.cableCut = false;
    st.draggingCable = false;
    st.cableSwitchTimer = 0.0f;
    st.limit105Enabled = true;
    st.overclockPercent = 0;
    st.shake = 0.0f;
    st.flashAlpha = 0.0f;
    st.mode = ScreenMode::WIN_DESKTOP;
    st.startMenuOpen = false;

    st.caseHp = 100.0f;
    st.moboHp = 100.0f;
    st.moboScorch = 0.0f;
    st.coolerCoverRemoved = false;
    st.liquidMetalApplied = false;
    st.cpuHp = 100.0f;
    st.cpuTemp = 44.0f;
    st.cpuBurned = false;

    st.gpuHp = 100.0f;
    st.gpuTemp = 48.0f;
    st.gpuShroudRemoved = false;
    st.gpuChipDetached = false;
    st.gpuScorch = 0.0f;
    st.gpuSag = 0.0f;

    st.vrmTemp = 39.0f;
    st.ramHp = 100.0f;
    st.ramPopped = false;
    st.psuHp = 100.0f;
    st.psuScorch = 0.0f;
    st.ssdHp = 100.0f;
    st.badSectors = 4;

    st.lcdHp = 100.0f;
    st.bezelHp = 100.0f;
    st.standHp = 100.0f;
    st.monTilt = 0.0f;
    st.cracks.clear();
    st.lcdHoles.clear();

    st.wmHp = 100.0f;
    st.wmCracked = false;
    st.wmShorted = false;

    st.kbHp = 100.0f;
    InitKeycaps(st, layout);

    st.mouseHp = 100.0f;
    st.mouseOffsetX = 0.0f;

    st.spkL_Hp = 100.0f;
    st.spkR_Hp = 100.0f;
    st.spkL_Torn = false;
    st.spkR_Torn = false;

    st.particles.clear();
    st.puddles.clear();
    st.deskScorches.clear();
    st.deskScratches.clear();
    ResetVictoria(st);
}

// ============================================================================
// ВЗРЫВ AEROCOOL KCAS (УДАРНАЯ ВОЛНА, ТРЯСКА, РАЗЛЁТ ДЕТАЛЕЙ, ПЕПЕЛ И ПОРОХ)
// ============================================================================
static void DetonateKcas(GameState& st, const LayoutRects& r, ProceduralAudio& audio) {
    if (st.kcasDetonated) return;
    st.kcasDetonated = true;
    st.powerTripped = true;
    st.breakerOn = false;
    st.ashRemains = true;
    st.psuHp = 0.0f;
    st.psuScorch = 1.0f;
    st.moboHp = 5.0f;
    st.moboScorch = 1.0f;
    st.gpuHp = 5.0f;
    st.gpuScorch = 1.0f;
    st.shake = 32.0f;
    st.flashAlpha = 1.0f;
    st.mode = ScreenMode::BSOD;
    PlaySound(audio.explosion);

    Vector2 center{ r.psuBox.x + r.psuBox.width * 0.5f, r.psuBox.y + r.psuBox.height * 0.5f };
    st.particles.push_back(Particle{ ParticleKind::SHOCKWAVE, center, { 0, 0 }, 0, 0, 12.0f, 0.65f, 0.65f, GOLD, "" });

    for (int i = 0; i < 120; ++i) {
        float ang = ((std::rand() % 360) * DEG2RAD);
        float spd = 90.0f + static_cast<float>(std::rand() % 540);
        ParticleKind k = (i % 3 == 0) ? ParticleKind::SPARK : ((i % 3 == 1) ? ParticleKind::FLAME : ParticleKind::SMOKE);
        Color col = (k == ParticleKind::SPARK) ? YELLOW : ((k == ParticleKind::FLAME) ? ORANGE : Color{ 38, 38, 42, 235 });
        Particle p{};
        p.kind = k;
        p.pos = center;
        p.vel = { std::cos(ang) * spd, std::sin(ang) * spd - 140.0f };
        p.size = 4.0f + static_cast<float>(std::rand() % 7);
        p.life = 0.5f + (std::rand() % 80) * 0.01f;
        p.maxLife = p.life;
        p.color = col;
        st.particles.push_back(p);
    }

    const char* debrisNames[] = { "KCAS", "GPU", "RAM", "VRM", "CAP", "SSD", "PCB", "FAN" };
    for (int i = 0; i < 16; ++i) {
        Particle p{};
        p.kind = ParticleKind::SHARD;
        p.pos = center;
        p.vel = { static_cast<float>((std::rand() % 760) - 380), -220.0f - static_cast<float>(std::rand() % 320) };
        p.rot = static_cast<float>(std::rand() % 360);
        p.vrot = static_cast<float>((std::rand() % 720) - 360);
        p.size = 12.0f + static_cast<float>(std::rand() % 10);
        p.life = 2.4f;
        p.maxLife = 2.4f;
        p.color = (i % 2 == 0) ? Color{ 45, 42, 38, 255 } : Color{ 180, 95, 25, 255 };
        std::snprintf(p.label, sizeof(p.label), "%s", debrisNames[i % 8]);
        st.particles.push_back(p);
    }
}

static void SpawnSparks(GameState& st, Vector2 pos, int count, Color col) {
    for (int i = 0; i < count; ++i) {
        float ang = ((std::rand() % 360) * DEG2RAD);
        float spd = 70.0f + static_cast<float>(std::rand() % 280);
        Particle p{};
        p.kind = ParticleKind::SPARK;
        p.pos = pos;
        p.vel = { std::cos(ang) * spd, std::sin(ang) * spd - 80.0f };
        p.size = 3.0f + static_cast<float>(std::rand() % 3);
        p.life = 0.25f + (std::rand() % 35) * 0.01f;
        p.maxLife = p.life;
        p.color = col;
        st.particles.push_back(p);
    }
}

static void SpawnTorchFlameAndSmoke(GameState& st, Vector2 pos) {
    for (int i = 0; i < 6; ++i) {
        Particle f{};
        f.kind = ParticleKind::FLAME;
        f.pos = { pos.x + static_cast<float>((std::rand() % 18) - 9), pos.y + static_cast<float>((std::rand() % 12) - 6) };
        f.vel = { static_cast<float>((std::rand() % 70) - 35), -85.0f - static_cast<float>(std::rand() % 90) };
        f.size = 5.0f + static_cast<float>(std::rand() % 6);
        f.life = 0.28f + (std::rand() % 20) * 0.01f;
        f.maxLife = f.life;
        f.color = (i % 2 == 0) ? Color{ 255, 145, 25, 240 } : Color{ 235, 65, 25, 230 };
        st.particles.push_back(f);
    }
    for (int i = 0; i < 4; ++i) {
        Particle s{};
        s.kind = ParticleKind::SMOKE;
        s.pos = { pos.x + static_cast<float>((std::rand() % 16) - 8), pos.y - 8.0f };
        s.vel = { static_cast<float>((std::rand() % 40) - 20), -45.0f - static_cast<float>(std::rand() % 45) };
        s.size = 7.0f + static_cast<float>(std::rand() % 6);
        s.life = 0.7f + (std::rand() % 50) * 0.01f;
        s.maxLife = s.life;
        s.color = Color{ 55, 60, 68, 190 };
        st.particles.push_back(s);
    }
}

static void SpawnGlassShards(GameState& st, Vector2 pos, int count) {
    for (int i = 0; i < count; ++i) {
        Particle sh{};
        sh.kind = ParticleKind::SHARD;
        sh.pos = pos;
        sh.vel = { static_cast<float>((std::rand() % 340) - 170), -110.0f - static_cast<float>(std::rand() % 180) };
        sh.rot = static_cast<float>(std::rand() % 360);
        sh.vrot = static_cast<float>((std::rand() % 540) - 270);
        sh.size = 7.0f + static_cast<float>(std::rand() % 7);
        sh.life = 1.6f;
        sh.maxLife = 1.6f;
        sh.color = Color{ 195, 232, 255, 225 };
        st.particles.push_back(sh);
    }
}

// ============================================================================
// ОБРАБОТКА ВВОДА И ИНСТРУМЕНТОВ
// ============================================================================
static void HandleSceneClick(GameState& st, const LayoutRects& r, ProceduralAudio& audio, Vector2 mp) {
    bool leftClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    bool torchHeld = (st.tool == ToolType::TORCH && IsMouseButtonDown(MOUSE_LEFT_BUTTON));
    bool waterHeld = (st.tool == ToolType::WATER && IsMouseButtonDown(MOUSE_LEFT_BUTTON));

    if (!leftClicked && !torchHeld && !waterHeld) return;

    // Переключатель автомата 230V работает в любом инструменте
    if (leftClicked && CheckCollisionPointRec(mp, r.breakerBtn)) {
        st.breakerOn = !st.breakerOn;
        if (st.breakerOn && !st.kcasDetonated) {
            st.powerTripped = false;
            st.wmShorted = false;
        }
        PlaySound(audio.biosBeep);
        return;
    }

    // Режим перетаскивания видеокабеля
    if (leftClicked && (st.tool == ToolType::CABLE_DRAG || st.tool == ToolType::CURSOR)) {
        Vector2 pcPortPos = st.cableToGpu
            ? Vector2{ r.gpuPort.x + r.gpuPort.width * 0.5f, r.gpuPort.y + r.gpuPort.height * 0.5f }
            : Vector2{ r.igpuPort.x + r.igpuPort.width * 0.5f, r.igpuPort.y + r.igpuPort.height * 0.5f };
        if (!st.cableCut && CheckCollisionPointCircle(mp, pcPortPos, 18.0f)) {
            st.draggingCable = true;
            return;
        }
    }

    // Интерактивный монитор в режиме КУРСОР (ОС / BIOS / Пуск / Программы)
    if (leftClicked && st.tool == ToolType::CURSOR && CheckCollisionPointRec(mp, r.monScreen) && HasVideoSignal(st)) {
        if (st.mode == ScreenMode::BSOD) {
            if (!st.cpuBurned && !st.kcasDetonated) {
                st.mode = ScreenMode::WIN_DESKTOP;
                PlaySound(audio.biosBeep);
            }
            return;
        }
        if (st.mode == ScreenMode::BIOS_SETUP) {
            // Кнопки внутри BIOS
            Rectangle btnLim{ r.monScreen.x + 24, r.monScreen.y + 235, 175, 28 };
            Rectangle btnOc{ r.monScreen.x + 210, r.monScreen.y + 235, 155, 28 };
            Rectangle btnBoot{ r.monScreen.x + 376, r.monScreen.y + 235, 165, 28 };
            if (CheckCollisionPointRec(mp, btnLim)) {
                st.limit105Enabled = !st.limit105Enabled;
                PlaySound(audio.biosBeep);
            } else if (CheckCollisionPointRec(mp, btnOc)) {
                st.overclockPercent = (st.overclockPercent == 0) ? 18 : 0;
                PlaySound(audio.biosBeep);
            } else if (CheckCollisionPointRec(mp, btnBoot)) {
                st.mode = ScreenMode::WIN_DESKTOP;
                PlaySound(audio.biosBeep);
            }
            return;
        }

        // Панель задач и меню Пуск
        Rectangle taskbar{ r.monScreen.x, r.monScreen.y + r.monScreen.height - 26, r.monScreen.width, 26 };
        Rectangle startBtn{ r.monScreen.x + 4, r.monScreen.y + r.monScreen.height - 23, 58, 20 };
        if (CheckCollisionPointRec(mp, startBtn)) {
            st.startMenuOpen = !st.startMenuOpen;
            return;
        }
        if (st.startMenuOpen) {
            const ScreenMode menuModes[7] = {
                ScreenMode::WIN_DESKTOP, ScreenMode::WIN_HWINFO, ScreenMode::WIN_FURMARK,
                ScreenMode::WIN_OCCT, ScreenMode::WIN_VICTORIA, ScreenMode::WIN_DEVMAN, ScreenMode::BIOS_SETUP
            };
            for (int i = 0; i < 7; ++i) {
                Rectangle item{ r.monScreen.x + 6, r.monScreen.y + r.monScreen.height - 216 + i * 26.0f, 165, 24 };
                if (CheckCollisionPointRec(mp, item)) {
                    st.mode = menuModes[i];
                    if (st.mode == ScreenMode::WIN_VICTORIA) ResetVictoria(st);
                    if (st.mode == ScreenMode::BIOS_SETUP) PlaySound(audio.biosBeep);
                    st.startMenuOpen = false;
                    return;
                }
            }
            st.startMenuOpen = false;
        }
        if (CheckCollisionPointRec(mp, taskbar)) return;

        // Иконки на рабочем столе
        const ScreenMode iconModes[5] = {
            ScreenMode::WIN_HWINFO, ScreenMode::WIN_FURMARK, ScreenMode::WIN_OCCT,
            ScreenMode::WIN_VICTORIA, ScreenMode::WIN_DEVMAN
        };
        for (int i = 0; i < 5; ++i) {
            Rectangle ic{ r.monScreen.x + 12, r.monScreen.y + 14 + i * 48.0f, 96, 38 };
            if (CheckCollisionPointRec(mp, ic)) {
                st.mode = iconModes[i];
                if (st.mode == ScreenMode::WIN_VICTORIA) ResetVictoria(st);
                return;
            }
        }

        // Кнопка Scan в Victoria
        if (st.mode == ScreenMode::WIN_VICTORIA) {
            Rectangle scanBtn{ r.monScreen.x + 134, r.monScreen.y + 44, 72, 22 };
            if (CheckCollisionPointRec(mp, scanBtn)) {
                st.vicScanning = !st.vicScanning;
                if (st.vicScanning) {
                    st.vicProgress = 0.0f;
                    st.vicMap.fill(0);
                }
            }
        }
        return;
    }

    if (st.tool == ToolType::CURSOR) return;

    // Сжатый воздух: очистка пыли
    if (st.tool == ToolType::AIR_DUSTER && leftClicked) {
        st.dustPercent = std::max(0.0f, st.dustPercent - 25.0f);
        PlaySound(audio.waterSplash);
        return;
    }

    // Термопаста / Жидкий металл
    if (st.tool == ToolType::PASTE_LIQUID_METAL && leftClicked) {
        if (CheckCollisionPointRec(mp, r.cpuBox)) {
            st.liquidMetalApplied = !st.liquidMetalApplied;
            PlaySound(audio.biosBeep);
        }
        return;
    }

    // Снятие крышек на работающем ПК
    if (st.tool == ToolType::REMOVE_COVER && leftClicked) {
        if (CheckCollisionPointRec(mp, r.cpuBox)) {
            st.coolerCoverRemoved = !st.coolerCoverRemoved;
            PlaySound(audio.hitLight);
            if (IsPowerLive(st)) SpawnSparks(st, mp, 6, SKYBLUE);
        } else if (CheckCollisionPointRec(mp, r.gpuBox)) {
            st.gpuShroudRemoved = !st.gpuShroudRemoved;
            PlaySound(audio.hitLight);
        }
        return;
    }

    // Вода: капли и лужи
    if (st.tool == ToolType::WATER && waterHeld) {
        if (leftClicked) PlaySound(audio.waterSplash);
        for (int i = 0; i < 3; ++i) {
            Particle d{};
            d.kind = ParticleKind::DROPLET;
            d.pos = { mp.x + static_cast<float>((std::rand() % 18) - 9), mp.y - 6.0f };
            d.vel = { static_cast<float>((std::rand() % 60) - 30), 65.0f + static_cast<float>(std::rand() % 90) };
            d.size = 3.5f;
            d.life = 0.55f;
            d.maxLife = 0.55f;
            d.color = Color{ 80, 195, 255, 220 };
            st.particles.push_back(d);
        }
        if (mp.y >= r.topStage.height * 0.65f && st.puddles.size() < 24) {
            st.puddles.push_back(Puddle{ mp, 16.0f + static_cast<float>(std::rand() % 12), 18.0f });
        }
        if (IsPowerLive(st) && (CheckCollisionPointRec(mp, r.pcCase) || CheckCollisionPointRec(mp, r.wattmeter))) {
            if (GetPart(st, PartCategory::PSU).isKcas && (std::rand() % 100) < 12) {
                DetonateKcas(st, r, audio);
                return;
            }
            if ((std::rand() % 100) < 15) {
                PlaySound(audio.sparkShort);
                SpawnSparks(st, mp, 14, SKYBLUE);
                st.breakerOn = false;
                st.powerTripped = true;
            }
        }
        return;
    }

    // Газовая горелка: огонь, дым, обугливание
    if (st.tool == ToolType::TORCH && torchHeld) {
        SpawnTorchFlameAndSmoke(st, mp);
        if (leftClicked) PlaySound(audio.sparkShort);

        if (CheckCollisionPointRec(mp, r.psuBox)) {
            st.psuScorch = std::min(1.0f, st.psuScorch + 0.018f);
            st.psuHp = std::max(0.0f, st.psuHp - 0.6f);
            if (GetPart(st, PartCategory::PSU).isKcas && st.psuScorch > 0.42f) {
                DetonateKcas(st, r, audio);
                return;
            }
        } else if (CheckCollisionPointRec(mp, r.gpuBox)) {
            st.gpuScorch = std::min(1.0f, st.gpuScorch + 0.015f);
            st.gpuHp = std::max(0.0f, st.gpuHp - 0.5f);
        } else if (CheckCollisionPointRec(mp, r.mobo)) {
            st.moboScorch = std::min(1.0f, st.moboScorch + 0.015f);
            st.moboHp = std::max(0.0f, st.moboHp - 0.5f);
        } else if (CheckCollisionPointRec(mp, r.monFrame)) {
            st.bezelHp = std::max(0.0f, st.bezelHp - 0.5f);
        } else if (mp.y >= r.topStage.height * 0.65f && st.deskScorches.size() < 30) {
            st.deskScorches.push_back(mp);
        }
        return;
    }

    // Удары молотком / топором / отвёрткой (КЗ)
    if (!leftClicked) return;
    bool heavy = (st.tool == ToolType::HAMMER || st.tool == ToolType::AXE);
    float dmg = (st.tool == ToolType::AXE) ? 26.0f : (heavy ? 20.0f : 15.0f);

    if (st.tool == ToolType::SCREWDRIVER && IsPowerLive(st) && (CheckCollisionPointRec(mp, r.mobo) || CheckCollisionPointRec(mp, r.gpuBox) || CheckCollisionPointRec(mp, r.wattmeter))) {
        PlaySound(audio.sparkShort);
        SpawnSparks(st, mp, 18, YELLOW);
        st.shake = std::max(st.shake, 9.0f);
        if (GetPart(st, PartCategory::PSU).isKcas && (std::rand() % 100) < 42) {
            DetonateKcas(st, r, audio);
            return;
        }
        if ((std::rand() % 100) < 35) {
            st.breakerOn = false;
            st.powerTripped = true;
        }
    }

    // Монитор: стекло, рамка, ножка
    if (CheckCollisionPointRec(mp, r.monScreen)) {
        PlaySound(audio.glassBreak);
        st.shake = std::max(st.shake, heavy ? 11.0f : 6.0f);
        st.lcdHp = std::max(0.0f, st.lcdHp - dmg);
        SpawnGlassShards(st, mp, heavy ? 14 : 7);
        for (int i = 0; i < 5; ++i) {
            float a = ((std::rand() % 360) * DEG2RAD);
            float len = 28.0f + static_cast<float>(std::rand() % 75);
            st.cracks.push_back(CrackLine{ mp, { mp.x + std::cos(a) * len, mp.y + std::sin(a) * len } });
        }
        if (heavy && st.lcdHp < 55.0f && st.lcdHoles.size() < 12) {
            st.lcdHoles.push_back(mp);
        }
        if (st.lcdHp < 25.0f) st.mode = ScreenMode::BSOD;
        return;
    }

    if (CheckCollisionPointRec(mp, r.monFrame) || CheckCollisionPointRec(mp, r.monNeck) || CheckCollisionPointRec(mp, r.monBase)) {
        PlaySound(audio.hitHeavy);
        st.shake = std::max(st.shake, 8.0f);
        st.bezelHp = std::max(0.0f, st.bezelHp - dmg * 0.8f);
        st.standHp = std::max(0.0f, st.standHp - dmg);
        st.monTilt = std::clamp(st.monTilt + (((std::rand() % 2) == 0) ? 6.0f : -6.0f), -22.0f, 22.0f);
        return;
    }

    // Клавиатура и вылет кейкапов
    if (CheckCollisionPointRec(mp, r.keyboard)) {
        PlaySound(audio.hitLight);
        st.kbHp = std::max(0.0f, st.kbHp - dmg * 0.8f);
        for (Keycap& k : st.keys) {
            if (!k.popped && CheckCollisionPointCircle(mp, { k.rect.x + k.rect.width * 0.5f, k.rect.y + k.rect.height * 0.5f }, 34.0f)) {
                k.popped = true;
                Particle kp{};
                kp.kind = ParticleKind::KEYCAP;
                kp.pos = { k.rect.x + k.rect.width * 0.5f, k.rect.y + k.rect.height * 0.5f };
                kp.vel = { static_cast<float>((std::rand() % 240) - 120), -180.0f - static_cast<float>(std::rand() % 140) };
                kp.rot = static_cast<float>(std::rand() % 360);
                kp.vrot = static_cast<float>((std::rand() % 640) - 320);
                kp.size = k.rect.width;
                kp.life = 2.2f;
                kp.maxLife = 2.2f;
                kp.color = Color{ 55, 68, 92, 255 };
                std::snprintf(kp.label, sizeof(kp.label), "%s", k.label);
                st.particles.push_back(kp);
            }
        }
        return;
    }

    // Мышь
    if (CheckCollisionPointRec(mp, r.mouse)) {
        PlaySound(audio.hitLight);
        st.mouseHp = std::max(0.0f, st.mouseHp - dmg);
        st.mouseOffsetX = std::clamp(st.mouseOffsetX + (((std::rand() % 2) == 0) ? 14.0f : -14.0f), -42.0f, 42.0f);
        return;
    }

    // Колонки
    if (CheckCollisionPointRec(mp, r.spkLeft)) {
        PlaySound(audio.hitLight);
        st.spkL_Hp = std::max(0.0f, st.spkL_Hp - dmg);
        if (st.spkL_Hp < 55.0f) st.spkL_Torn = true;
        return;
    }
    if (CheckCollisionPointRec(mp, r.spkRight)) {
        PlaySound(audio.hitLight);
        st.spkR_Hp = std::max(0.0f, st.spkR_Hp - dmg);
        if (st.spkR_Hp < 55.0f) st.spkR_Torn = true;
        return;
    }

    // Ваттметр
    if (CheckCollisionPointRec(mp, r.wattmeter)) {
        PlaySound(heavy ? audio.glassBreak : audio.sparkShort);
        st.wmHp = std::max(0.0f, st.wmHp - dmg);
        st.wmCracked = true;
        return;
    }

    // Системный блок и детали внутри
    if (CheckCollisionPointRec(mp, r.pcCase)) {
        PlaySound(audio.hitHeavy);
        st.shake = std::max(st.shake, 9.0f);
        if (CheckCollisionPointRec(mp, r.gpuBox)) {
            st.gpuHp = std::max(0.0f, st.gpuHp - dmg);
            if (heavy) st.gpuSag = std::min(0.15f, st.gpuSag + 0.04f);
            if (st.gpuHp < 35.0f) st.gpuChipDetached = true;
            SpawnSparks(st, mp, 10, ORANGE);
            if (IsGpuCode43(st) && st.mode == ScreenMode::WIN_DESKTOP) st.mode = ScreenMode::BSOD;
        } else if (CheckCollisionPointRec(mp, r.ssdBox)) {
            st.ssdHp = std::max(0.0f, st.ssdHp - dmg);
            st.badSectors += static_cast<int>(dmg * 0.8f);
            PlaySound(audio.hddSeek);
            ResetVictoria(st);
        } else if (CheckCollisionPointRec(mp, r.ramBox)) {
            st.ramHp = std::max(0.0f, st.ramHp - dmg);
            if (heavy) st.ramPopped = true;
        } else if (CheckCollisionPointRec(mp, r.psuBox)) {
            st.psuHp = std::max(0.0f, st.psuHp - dmg);
            if (GetPart(st, PartCategory::PSU).isKcas && st.psuHp < 55.0f) {
                DetonateKcas(st, r, audio);
            }
        } else {
            st.moboHp = std::max(0.0f, st.moboHp - dmg * 0.7f);
            st.caseHp = std::max(0.0f, st.caseHp - dmg * 0.6f);
        }
        return;
    }

    // Обрыв видеокабеля топором
    if (st.tool == ToolType::AXE && !st.cableCut) {
        Vector2 midCable{ (r.gpuPort.x + r.monFrame.x + r.monFrame.width * 0.5f) * 0.5f, 445.0f };
        if (CheckCollisionPointCircle(mp, midCable, 48.0f)) {
            st.cableCut = true;
            PlaySound(audio.sparkShort);
            SpawnSparks(st, mp, 16, YELLOW);
            return;
        }
    }

    // Стол
    if (mp.y >= r.topStage.height * 0.65f) {
        PlaySound(audio.hitHeavy);
        if (st.tool == ToolType::AXE && st.deskScratches.size() < 40) {
            st.deskScratches.push_back(mp);
        } else if (st.deskScorches.size() < 40) {
            st.deskScorches.push_back(mp);
        }
    }
}

// ============================================================================
// РЕНДЕР СЦЕНЫ СТОЛА, СИСТЕМНОГО БЛОКА И ИНТЕРФЕЙСА (1600×900)
// ============================================================================
static Color HeatColor(float tempC) {
    float t = std::clamp((tempC - 30.0f) / 120.0f, 0.0f, 1.0f);
    uint8_t r = static_cast<uint8_t>(std::clamp(t * 255.0f * 1.4f, 20.0f, 255.0f));
    uint8_t g = static_cast<uint8_t>(std::clamp((1.0f - std::abs(t - 0.45f) * 2.2f) * 210.0f, 15.0f, 220.0f));
    uint8_t b = static_cast<uint8_t>(std::clamp((1.0f - t) * 255.0f, 20.0f, 255.0f));
    return Color{ r, g, b, 210 };
}

static void DrawScene(const GameState& st, const LayoutRects& r, const ProceduralTextures& tex) {
    ClearBackground(Color{ 11, 14, 20, 255 });

    // 1. Фон комнаты и дубовый стол (нижние 35% сцены)
    DrawRectangleGradientV(0, 0, 1600, static_cast<int>(r.topStage.height * 0.65f), Color{ 16, 20, 28, 255 }, Color{ 28, 35, 48, 255 });
    Rectangle woodSrc{ 0, 0, 1600, 220 };
    Rectangle woodDst{ 0, r.topStage.height * 0.65f, 1600, r.topStage.height * 0.35f };
    DrawTexturePro(tex.oakWood, woodSrc, woodDst, { 0, 0 }, 0.0f, WHITE);
    DrawLineEx({ 0, r.topStage.height * 0.65f }, { 1600, r.topStage.height * 0.65f }, 3.0f, Color{ 130, 88, 52, 255 });

    // Лужи и следы на столе
    for (const Puddle& pd : st.puddles) {
        DrawEllipse(static_cast<int>(pd.pos.x), static_cast<int>(pd.pos.y), pd.radius * 1.5f, pd.radius * 0.55f, Color{ 70, 185, 255, 115 });
    }
    for (const Vector2& sc : st.deskScorches) {
        DrawCircle(static_cast<int>(sc.x), static_cast<int>(sc.y), 14.0f, Color{ 15, 10, 8, 175 });
    }
    for (const Vector2& sr : st.deskScratches) {
        DrawLineEx({ sr.x - 18.0f, sr.y - 6.0f }, { sr.x + 18.0f, sr.y + 8.0f }, 2.5f, Color{ 245, 222, 188, 190 });
    }

    // 2. Физический кабель HDMI/DP позади монитора
    Vector2 monAnchor{ r.monFrame.x + r.monFrame.width * 0.5f, r.monFrame.y + r.monFrame.height * 0.62f };
    Vector2 pcPortAnchor = st.cableToGpu
        ? Vector2{ r.gpuPort.x + r.gpuPort.width * 0.5f, r.gpuPort.y + r.gpuPort.height * 0.5f }
        : Vector2{ r.igpuPort.x + r.igpuPort.width * 0.5f, r.igpuPort.y + r.igpuPort.height * 0.5f };
    if (st.draggingCable) {
        pcPortAnchor = GetMousePosition();
    }
    Color cableCol = st.cableToGpu ? Color{ 37, 99, 235, 255 } : Color{ 16, 185, 129, 255 };
    if (!st.cableCut) {
        DrawSplineBezierCubic(monAnchor, { monAnchor.x + 110.0f, monAnchor.y + 80.0f }, { pcPortAnchor.x - 110.0f, pcPortAnchor.y + 50.0f }, pcPortAnchor, 6.0f, cableCol);
        DrawCircleV(pcPortAnchor, 7.0f, GOLD);
    } else {
        Vector2 mid{ (monAnchor.x + pcPortAnchor.x) * 0.5f, (monAnchor.y + pcPortAnchor.y) * 0.5f + 25.0f };
        DrawLineEx(monAnchor, { mid.x - 12.0f, mid.y }, 6.0f, cableCol);
        DrawLineEx({ mid.x + 12.0f, mid.y + 4.0f }, pcPortAnchor, 6.0f, cableCol);
    }

    // 3. Левая колонка: цифровой ваттметр и автомат 230V
    DrawRectangleRounded(r.wattmeter, 0.12f, 8, Color{ 32, 40, 54, 255 });
    DrawRectangleRoundedLines(r.wattmeter, 0.12f, 8, Color{ 95, 112, 140, 255 });
    Rectangle lcd{ r.wattmeter.x + 10, r.wattmeter.y + 10, r.wattmeter.width - 20, 74 };
    DrawRectangleRec(lcd, st.wmCracked ? Color{ 45, 47, 52, 255 } : Color{ 14, 38, 24, 255 });
    int wNow = CalcWatts(st);
    const PartSpec& psuSpec = GetPart(st, PartCategory::PSU);
    bool live = IsPowerLive(st);
    float v12 = live ? (psuSpec.isKcas ? (11.2f + std::sin(st.elapsed * 12.0f) * 0.35f) : 12.02f) : 0.0f;
    char wBuf[32], vBuf[48];
    if (st.wmCracked) {
        std::snprintf(wBuf, sizeof(wBuf), "88# W");
        std::snprintf(vBuf, sizeof(vBuf), "1_.0V _.0V");
    } else {
        std::snprintf(wBuf, sizeof(wBuf), "%d W", wNow);
        std::snprintf(vBuf, sizeof(vBuf), "%.1fV 5.0V 3.3V", v12);
    }
    DrawText(wBuf, static_cast<int>(lcd.x + 8), static_cast<int>(lcd.y + 10), 22, st.wmCracked ? LIGHTGRAY : Color{ 74, 222, 128, 255 });
    DrawText(vBuf, static_cast<int>(lcd.x + 8), static_cast<int>(lcd.y + 44), 12, st.wmCracked ? GRAY : Color{ 134, 239, 172, 255 });
    DrawText("WATTMETER 230V", static_cast<int>(r.wattmeter.x + 14), static_cast<int>(r.wattmeter.y + 92), 11, LIGHTGRAY);

    DrawRectangleRounded(r.breakerBtn, 0.18f, 6, st.breakerOn ? Color{ 30, 46, 72, 255 } : Color{ 110, 28, 28, 255 });
    DrawRectangleRoundedLines(r.breakerBtn, 0.18f, 6, st.breakerOn ? SKYBLUE : RED);
    DrawText(st.breakerOn ? "АВТ 230V: ВКЛ" : "АВТ 230V: ВЫКЛ", static_cast<int>(r.breakerBtn.x + 12), static_cast<int>(r.breakerBtn.y + 13), 13, WHITE);

    // 4. Колонки слева и справа от монитора
    auto drawSpeaker = [&](Rectangle box, float tilt, bool torn) {
        Vector2 piv{ box.x + box.width * 0.5f, box.y + box.height };
        DrawRectanglePro(Rectangle{ piv.x, piv.y, box.width, box.height }, { box.width * 0.5f, box.height }, tilt, Color{ 32, 40, 54, 255 });
        DrawCircle(static_cast<int>(piv.x), static_cast<int>(box.y + 28.0f), 11.0f, BLACK);
        DrawCircleLines(static_cast<int>(piv.x), static_cast<int>(box.y + 28.0f), 11.0f, LIGHTGRAY);
        DrawCircle(static_cast<int>(piv.x), static_cast<int>(box.y + 74.0f), 19.0f, Color{ 12, 16, 24, 255 });
        DrawCircleLines(static_cast<int>(piv.x), static_cast<int>(box.y + 74.0f), 19.0f, GRAY);
        if (torn) {
            DrawLineEx({ piv.x - 10, box.y + 64 }, { piv.x + 10, box.y + 84 }, 2.5f, RED);
            DrawLineEx({ piv.x + 10, box.y + 64 }, { piv.x - 10, box.y + 84 }, 2.5f, RED);
        }
    };
    drawSpeaker(r.spkLeft, -st.monTilt * 0.4f, st.spkL_Torn);
    drawSpeaker(r.spkRight, st.monTilt * 0.4f, st.spkR_Torn);

    // 5. Монитор: ножка, рамка, ОС / BIOS / BSOD и трещины/дыры/полосы матрицы
    DrawRectangleRec(r.monNeck, Color{ 54, 66, 88, 255 });
    DrawRectangleRounded(r.monBase, 0.3f, 6, Color{ 70, 84, 110, 255 });
    DrawRectangleRounded(r.monFrame, 0.04f, 8, Color{ 28, 35, 48, 255 });
    DrawRectangleRoundedLines(r.monFrame, 0.04f, 8, Color{ 82, 98, 128, 255 });
    DrawRectangleRec(r.monScreen, Color{ 4, 8, 16, 255 });

    if (!IsMonitorPowered(st)) {
        DrawText("[ НЕТ ПИТАНИЯ МОНИТОРА ]", static_cast<int>(r.monScreen.x + 210), static_cast<int>(r.monScreen.y + 148), 18, DARKGRAY);
    } else if (!HasVideoSignal(st)) {
        const char* noSig = st.cableSwitchTimer > 0.0f ? "ПЕРЕКЛЮЧЕНИЕ КАБЕЛЯ (2с)..." : "NO SIGNAL — ПРОВЕРЬТЕ КАБЕЛЬ / GPU / iGPU";
        DrawText(noSig, static_cast<int>(r.monScreen.x + 110), static_cast<int>(r.monScreen.y + 148), 18, ORANGE);
    } else if (st.mode == ScreenMode::BSOD) {
        DrawRectangleRec(r.monScreen, Color{ 16, 62, 148, 255 });
        DrawText(":(", static_cast<int>(r.monScreen.x + 36), static_cast<int>(r.monScreen.y + 28), 46, WHITE);
        const char* errCode = st.cpuBurned ? "STOP: CPU_THERMAL_BURN_150C" : (IsGpuCode43(st) ? "STOP: VIDEO_TDR_FAILURE (Код 43)" : "STOP: HARDWARE_FAULT");
        DrawText(errCode, static_cast<int>(r.monScreen.x + 36), static_cast<int>(r.monScreen.y + 92), 18, WHITE);
        DrawText("Кликните по экрану для перезагрузки или нажмите Del/F2 для BIOS", static_cast<int>(r.monScreen.x + 36), static_cast<int>(r.monScreen.y + 130), 14, YELLOW);
    } else if (st.mode == ScreenMode::BIOS_SETUP) {
        DrawRectangleRec(r.monScreen, Color{ 10, 26, 64, 255 });
        DrawRectangleRec({ r.monScreen.x, r.monScreen.y, r.monScreen.width, 28 }, BLUE);
        DrawText("UEFI BIOS SETUP — РАЗГОН И ТЕПЛОВАЯ ЗАЩИТА 105°C", static_cast<int>(r.monScreen.x + 14), static_cast<int>(r.monScreen.y + 7), 15, WHITE);
        char b1[128], b2[128];
        std::snprintf(b1, sizeof(b1), "CPU: %s | Temp: %.0f C | Overclock: +%d%%", GetPart(st, PartCategory::CPU).name, st.cpuTemp, st.overclockPercent);
        std::snprintf(b2, sizeof(b2), "Thermal Protection 105C: %s", st.limit105Enabled ? "ENABLED (105C)" : "DISABLED (UP TO 150C BURNOUT!)");
        DrawText(b1, static_cast<int>(r.monScreen.x + 24), static_cast<int>(r.monScreen.y + 52), 16, WHITE);
        DrawText(b2, static_cast<int>(r.monScreen.x + 24), static_cast<int>(r.monScreen.y + 84), 16, st.limit105Enabled ? GREEN : RED);

        DrawRectangle(static_cast<int>(r.monScreen.x + 24), static_cast<int>(r.monScreen.y + 235), 175, 28, DARKGRAY);
        DrawText("Лимит 105C ВКЛ/ВЫКЛ", static_cast<int>(r.monScreen.x + 32), static_cast<int>(r.monScreen.y + 242), 13, WHITE);
        DrawRectangle(static_cast<int>(r.monScreen.x + 210), static_cast<int>(r.monScreen.y + 235), 155, 28, DARKGRAY);
        DrawText("Разгон +18% / 0%", static_cast<int>(r.monScreen.x + 220), static_cast<int>(r.monScreen.y + 242), 13, WHITE);
        DrawRectangle(static_cast<int>(r.monScreen.x + 376), static_cast<int>(r.monScreen.y + 235), 165, 28, DARKGREEN);
        DrawText("Загрузить Windows", static_cast<int>(r.monScreen.x + 390), static_cast<int>(r.monScreen.y + 242), 13, WHITE);
    } else {
        Color bgTop = (st.era == OsEra::WIN_XP) ? Color{ 32, 102, 208, 255 } : ((st.era == OsEra::WIN_7) ? Color{ 18, 62, 138, 255 } : Color{ 12, 46, 92, 255 });
        DrawRectangleGradientV(static_cast<int>(r.monScreen.x), static_cast<int>(r.monScreen.y), static_cast<int>(r.monScreen.width), static_cast<int>(r.monScreen.height), bgTop, Color{ 16, 18, 44, 255 });

        const char* icons[5] = { "HWiNFO64", "FurMark", "OCCT", "Victoria", "Устройства" };
        for (int i = 0; i < 5; ++i) {
            Rectangle ic{ r.monScreen.x + 12, r.monScreen.y + 14 + i * 48.0f, 96, 38 };
            DrawRectangleRounded(ic, 0.15f, 4, Color{ 15, 23, 42, 185 });
            DrawText(icons[i], static_cast<int>(ic.x + 8), static_cast<int>(ic.y + 12), 13, WHITE);
        }

        Rectangle winBox{ r.monScreen.x + 124, r.monScreen.y + 14, r.monScreen.width - 138, r.monScreen.height - 48 };
        DrawRectangleRec(winBox, Color{ 15, 23, 42, 235 });
        DrawRectangleLinesEx(winBox, 1.5f, GRAY);
        DrawRectangle(static_cast<int>(winBox.x), static_cast<int>(winBox.y), static_cast<int>(winBox.width), 24, Color{ 30, 41, 59, 255 });

        if (st.mode == ScreenMode::WIN_FURMARK) {
            DrawText("FurMark — Волосатый бублик (нагрев GPU/VRM)", static_cast<int>(winBox.x + 10), static_cast<int>(winBox.y + 5), 13, ORANGE);
            Vector2 donut{ winBox.x + winBox.width * 0.72f, winBox.y + winBox.height * 0.56f };
            for (int a = 0; a < 24; ++a) {
                float rad = (a * 15.0f + st.elapsed * 180.0f) * DEG2RAD;
                DrawLineEx(
                    { donut.x + std::cos(rad) * 24.0f, donut.y + std::sin(rad) * 24.0f },
                    { donut.x + std::cos(rad) * 52.0f, donut.y + std::sin(rad) * 52.0f },
                    4.0f, (a % 2 == 0) ? ORANGE : RED
                );
            }
            char fInfo[128];
            std::snprintf(fInfo, sizeof(fInfo), "GPU: %.0f C | VRM: %.0f C | Пыль: %.0f%%", st.gpuTemp, st.vrmTemp, st.dustPercent);
            DrawText(fInfo, static_cast<int>(winBox.x + 14), static_cast<int>(winBox.y + 42), 15, WHITE);
        } else if (st.mode == ScreenMode::WIN_VICTORIA) {
            DrawText("Victoria — Сканирование секторов SSD/HDD", static_cast<int>(winBox.x + 10), static_cast<int>(winBox.y + 5), 13, SKYBLUE);
            DrawRectangle(static_cast<int>(winBox.x + 10), static_cast<int>(winBox.y + 30), 72, 22, BLUE);
            DrawText(st.vicScanning ? "Стоп" : "Scan", static_cast<int>(winBox.x + 28), static_cast<int>(winBox.y + 35), 13, WHITE);
            char vStat[96];
            std::snprintf(vStat, sizeof(vStat), "Диск: %s | BAD: %d", GetPart(st, PartCategory::STORAGE).name, st.badSectors);
            DrawText(vStat, static_cast<int>(winBox.x + 92), static_cast<int>(winBox.y + 35), 13, LIGHTGRAY);
            for (size_t i = 0; i < st.vicMap.size(); ++i) {
                int col = static_cast<int>(i) % 20;
                int row = static_cast<int>(i) / 20;
                uint8_t s = (!st.vicMap[i] && !st.vicScanning) ? 1 : st.vicMap[i];
                Color c = (s == 3) ? RED : ((s == 2) ? GOLD : GREEN);
                DrawRectangle(static_cast<int>(winBox.x + 12 + col * 24), static_cast<int>(winBox.y + 62 + row * 18), 20, 14, c);
            }
        } else if (st.mode == ScreenMode::WIN_DEVMAN) {
            DrawText("Диспетчер устройств", static_cast<int>(winBox.x + 10), static_cast<int>(winBox.y + 5), 13, SKYBLUE);
            char dLine[128];
            std::snprintf(dLine, sizeof(dLine), "Видеоадаптер: %s", st.cableToGpu ? GetPart(st, PartCategory::GPU).name : "Встроенная графика (iGPU)");
            DrawText(dLine, static_cast<int>(winBox.x + 14), static_cast<int>(winBox.y + 42), 15, WHITE);
            if (IsGpuCode43(st)) {
                DrawText("ОШИБКА: Код 43 (отвал чипа / перегрев / провис)", static_cast<int>(winBox.x + 14), static_cast<int>(winBox.y + 72), 15, RED);
            } else {
                DrawText("Состояние: Устройство работает нормально", static_cast<int>(winBox.x + 14), static_cast<int>(winBox.y + 72), 15, GREEN);
            }
        } else {
            const char* title = (st.mode == ScreenMode::WIN_HWINFO) ? "HWiNFO64 — Датчики" : ((st.mode == ScreenMode::WIN_OCCT) ? "OCCT — Стресс-тест CPU" : "Рабочий стол ОС");
            DrawText(title, static_cast<int>(winBox.x + 10), static_cast<int>(winBox.y + 5), 13, SKYBLUE);
            char l1[128], l2[128], l3[128];
            std::snprintf(l1, sizeof(l1), "CPU: %s (%.0f C) | Лимит: %s", GetPart(st, PartCategory::CPU).name, st.cpuTemp, st.limit105Enabled ? "105C" : "150C OFF");
            std::snprintf(l2, sizeof(l2), "GPU: %s (%.0f C) | VRM: %.0f C", GetPart(st, PartCategory::GPU).name, st.gpuTemp, st.vrmTemp);
            std::snprintf(l3, sizeof(l3), "БП: %s (%d W) | Термоинтерфейс: %s", psuSpec.name, wNow, st.liquidMetalApplied ? "Жидкий металл" : "Термопаста");
            DrawText(l1, static_cast<int>(winBox.x + 14), static_cast<int>(winBox.y + 42), 14, WHITE);
            DrawText(l2, static_cast<int>(winBox.x + 14), static_cast<int>(winBox.y + 68), 14, WHITE);
            DrawText(l3, static_cast<int>(winBox.x + 14), static_cast<int>(winBox.y + 94), 14, LIGHTGRAY);
        }

        // Панель задач и меню Пуск
        DrawRectangle(static_cast<int>(r.monScreen.x), static_cast<int>(r.monScreen.y + r.monScreen.height - 26), static_cast<int>(r.monScreen.width), 26, Color{ 10, 15, 24, 245 });
        DrawRectangle(static_cast<int>(r.monScreen.x + 4), static_cast<int>(r.monScreen.y + r.monScreen.height - 23), 58, 20, BLUE);
        DrawText("Пуск", static_cast<int>(r.monScreen.x + 16), static_cast<int>(r.monScreen.y + r.monScreen.height - 20), 13, WHITE);

        if (st.startMenuOpen) {
            const char* mItems[7] = { "Рабочий стол", "HWiNFO64", "FurMark", "OCCT", "Victoria", "Устройства", "BIOS Setup" };
            DrawRectangle(static_cast<int>(r.monScreen.x + 4), static_cast<int>(r.monScreen.y + r.monScreen.height - 220), 170, 192, Color{ 15, 23, 42, 250 });
            for (int i = 0; i < 7; ++i) {
                DrawText(mItems[i], static_cast<int>(r.monScreen.x + 12), static_cast<int>(r.monScreen.y + r.monScreen.height - 212 + i * 26.0f), 13, WHITE);
            }
        }
    }

    // Полосы матрицы и артефакты
    if (IsMonitorPowered(st) && HasVideoSignal(st) && (IsGpuCode43(st) || st.gpuHp < 75.0f || st.lcdHp < 75.0f)) {
        int bands = IsGpuCode43(st) ? 14 : 5;
        for (int i = 0; i < bands; ++i) {
            float by = r.monScreen.y + static_cast<float>((std::rand() % static_cast<int>(r.monScreen.height - 8)));
            float bx = r.monScreen.x + static_cast<float>((std::rand() % static_cast<int>(r.monScreen.width - 80)));
            DrawRectangle(static_cast<int>(bx), static_cast<int>(by), 45 + (std::rand() % 90), 4, (i % 2 == 0) ? Color{ 239, 68, 68, 175 } : Color{ 34, 211, 238, 175 });
        }
    }
    // Дыры и паутина трещин на стекле монитора
    for (const Vector2& hl : st.lcdHoles) {
        DrawCircle(static_cast<int>(hl.x), static_cast<int>(hl.y), 11.0f, BLACK);
    }
    for (const CrackLine& cr : st.cracks) {
        DrawLineEx(cr.a, cr.b, 1.5f, Color{ 255, 255, 255, 215 });
    }

    // 6. Клавиатура (с вылетевшими кейкапами) и мышь
    DrawRectangleRounded(r.keyboard, 0.12f, 6, Color{ 28, 35, 48, 255 });
    DrawRectangleRoundedLines(r.keyboard, 0.12f, 6, Color{ 82, 98, 128, 255 });
    for (const Keycap& kc : st.keys) {
        if (kc.popped) {
            DrawRectangleRec(kc.rect, Color{ 10, 14, 22, 255 });
            DrawRectangle(static_cast<int>(kc.rect.x + 6), static_cast<int>(kc.rect.y + 4), 4, 4, RED);
        } else {
            DrawRectangleRounded(kc.rect, 0.2f, 4, Color{ 52, 64, 86, 255 });
            DrawText(kc.label, static_cast<int>(kc.rect.x + 3), static_cast<int>(kc.rect.y + 2), 9, WHITE);
        }
    }

    Rectangle ms{ r.mouse.x + st.mouseOffsetX, r.mouse.y, r.mouse.width, r.mouse.height };
    DrawRectangleRounded(ms, 0.45f, 8, Color{ 38, 46, 62, 255 });
    DrawRectangleRoundedLines(ms, 0.45f, 8, LIGHTGRAY);
    DrawRectangle(static_cast<int>(ms.x + ms.width * 0.5f - 3), static_cast<int>(ms.y + 10), 6, 14, SKYBLUE);

    // 7. Правая колонка (360px): открытый системный блок Mid-Tower
    if (st.ashRemains) {
        DrawRectangleRounded(r.pcCase, 0.04f, 8, Color{ 18, 15, 13, 255 });
        DrawRectangleRoundedLines(r.pcCase, 0.04f, 8, GRAY);
        for (int i = 0; i < 180; ++i) {
            float ax = r.pcCase.x + 14.0f + static_cast<float>((i * 43) % 330);
            float ay = r.pcCase.y + 18.0f + static_cast<float>((i * 61) % 440);
            DrawRectangle(static_cast<int>(ax), static_cast<int>(ay), 5, 4, (i % 2 == 0) ? Color{ 36, 36, 40, 255 } : Color{ 82, 82, 90, 255 });
        }
        DrawText("ОБУГЛЕННЫЙ ПЕПЕЛ И ПОРОХ (KCAS)", static_cast<int>(r.pcCase.x + 24), static_cast<int>(r.pcCase.y + 220), 15, Color{ 252, 165, 165, 255 });
    } else {
        DrawRectangleRounded(r.pcCase, 0.04f, 8, Color{ 24, 30, 42, 255 });
        DrawRectangleRoundedLines(r.pcCase, 0.04f, 8, Color{ 85, 102, 132, 255 });
        DrawRectangle(static_cast<int>(r.pcCase.x + 12), static_cast<int>(r.pcCase.y + 12), static_cast<int>(r.pcCase.width - 24), static_cast<int>(r.pcCase.height - 24), Color{ 9, 13, 20, 255 });

        // Разъёмы iGPU и GPU на задней стенке
        DrawRectangleRec(r.igpuPort, st.cableToGpu ? DARKGRAY : GREEN);
        DrawText("iGPU", static_cast<int>(r.igpuPort.x + 1), static_cast<int>(r.igpuPort.y + 8), 7, WHITE);
        DrawRectangleRec(r.gpuPort, st.cableToGpu ? BLUE : DARKGRAY);
        DrawText("GPU", static_cast<int>(r.gpuPort.x + 1), static_cast<int>(r.gpuPort.y + 8), 7, WHITE);

        // Материнская плата ATX с медными дорожками, VRM, конденсаторами, CR2032 и POST-индикатором
        DrawTexturePro(tex.pcb, { 0, 0, r.mobo.width, r.mobo.height }, r.mobo, { 0, 0 }, 0.0f, WHITE);
        DrawRectangleLinesEx(r.mobo, 1.5f, GRAY);
        DrawTexturePro(tex.heatsinkFins, { 0, 0, 100, 14 }, { r.mobo.x + 68, r.mobo.y + 12, 100, 14 }, { 0, 0 }, 0.0f, WHITE);
        for (int c = 0; c < 5; ++c) {
            DrawCircle(static_cast<int>(r.mobo.x + 16 + c * 12), static_cast<int>(r.mobo.y + r.mobo.height - 14), 4.5f, LIGHTGRAY);
        }
        // Батарейка CR2032
        DrawCircle(static_cast<int>(r.mobo.x + 138), static_cast<int>(r.mobo.y + 158), 9.0f, Color{ 226, 232, 240, 255 });
        // Индикатор POST-кодов
        DrawRectangle(static_cast<int>(r.mobo.x + r.mobo.width - 42), static_cast<int>(r.mobo.y + r.mobo.height - 26), 34, 18, BLACK);
        DrawText(IsGpuCode43(st) ? "0x43" : (live ? "0xAA" : "0x00"), static_cast<int>(r.mobo.x + r.mobo.width - 38), static_cast<int>(r.mobo.y + r.mobo.height - 23), 11, IsGpuCode43(st) ? RED : SKYBLUE);

        // Сокет CPU / крышка / термопаста или жидкий металл / кулер
        if (st.coolerCoverRemoved) {
            DrawRectangleRec(r.cpuBox, st.cpuBurned ? Color{ 28, 25, 23, 255 } : Color{ 205, 214, 226, 255 });
            Color pasteCol = st.liquidMetalApplied ? Color{ 125, 211, 252, 255 } : Color{ 156, 163, 175, 255 };
            DrawCircle(static_cast<int>(r.cpuBox.x + r.cpuBox.width * 0.5f), static_cast<int>(r.cpuBox.y + r.cpuBox.height * 0.5f), 14.0f, pasteCol);
        } else {
            Vector2 cCenter{ r.cpuBox.x + r.cpuBox.width * 0.5f, r.cpuBox.y + r.cpuBox.height * 0.5f };
            DrawCircleV(cCenter, 26.0f, Color{ 30, 41, 59, 255 });
            DrawCircleLines(static_cast<int>(cCenter.x), static_cast<int>(cCenter.y), 26.0f, LIGHTGRAY);
            for (int b = 0; b < 5; ++b) {
                float a = st.fanAngle + b * (PI * 2.0f / 5.0f);
                DrawLineEx(cCenter, { cCenter.x + std::cos(a) * 22.0f, cCenter.y + std::sin(a) * 22.0f }, 3.0f, WHITE);
            }
        }

        // 4 слота ОЗУ
        for (int s = 0; s < 4; ++s) {
            float sx = r.ramBox.x + s * 11.0f;
            DrawRectangle(static_cast<int>(sx), static_cast<int>(r.ramBox.y), 8, static_cast<int>(r.ramBox.height), BLACK);
            if (!st.ramPopped && (s == 1 || s == 3)) {
                DrawRectangle(static_cast<int>(sx + 1), static_cast<int>(r.ramBox.y + 5), 6, static_cast<int>(r.ramBox.height - 12), SKYBLUE);
            }
        }

        if (st.moboScorch > 0.05f) {
            DrawRectangleRec(r.mobo, Color{ 14, 10, 8, static_cast<uint8_t>(std::min(215.0f, st.moboScorch * 220.0f)) });
        }

        // Видеокарта (2–2.5 слота) с бэкплейтом, медными трубками, 8-pin и кулерами
        Rectangle gBox = r.gpuBox;
        gBox.y += st.gpuSag * 90.0f;
        DrawTexturePro(tex.brushedMetal, { 0, 0, gBox.width, gBox.height }, gBox, { 0, 0 }, 0.0f, st.gpuShroudRemoved ? DARKGRAY : WHITE);
        DrawRectangleLinesEx(gBox, 1.5f, IsGpuCode43(st) ? ORANGE : LIGHTGRAY);
        DrawLineEx({ gBox.x + 10, gBox.y + 5 }, { gBox.x + gBox.width - 28, gBox.y + 5 }, 3.0f, Color{ 217, 119, 6, 255 });
        DrawRectangle(static_cast<int>(gBox.x + gBox.width - 24), static_cast<int>(gBox.y + 3), 16, 10, BLACK);
        DrawText(GetPart(st, PartCategory::GPU).name, static_cast<int>(gBox.x + 10), static_cast<int>(gBox.y + 16), 11, WHITE);
        if (st.gpuScorch > 0.05f) {
            DrawRectangleRec(gBox, Color{ 14, 10, 8, static_cast<uint8_t>(std::min(215.0f, st.gpuScorch * 220.0f)) });
        }

        // SSD / HDD на стенке корпуса с SATA-шлейфом
        DrawRectangleRounded(r.ssdBox, 0.12f, 4, Color{ 38, 48, 66, 255 });
        DrawRectangleRoundedLines(r.ssdBox, 0.12f, 4, LIGHTGRAY);
        DrawText(GetPart(st, PartCategory::STORAGE).isHdd ? "3.5\" HDD" : "2.5\" SSD", static_cast<int>(r.ssdBox.x + 8), static_cast<int>(r.ssdBox.y + 8), 11, SKYBLUE);
        char sHp[24];
        std::snprintf(sHp, sizeof(sHp), "HP %.0f%%", st.ssdHp);
        DrawText(sHp, static_cast<int>(r.ssdBox.x + 8), static_cast<int>(r.ssdBox.y + 24), 11, LIGHTGRAY);

        // Компактный БП внизу (включая Aerocool KCAS) с решёткой и проводами
        DrawRectangleRounded(r.psuBox, 0.08f, 6, psuSpec.isKcas ? Color{ 56, 34, 18, 255 } : Color{ 30, 38, 52, 255 });
        DrawRectangleRoundedLines(r.psuBox, 0.08f, 6, psuSpec.isKcas ? ORANGE : GRAY);
        DrawTexturePro(tex.psuGrille, { 0, 0, 52, 52 }, { r.psuBox.x + 10, r.psuBox.y + 10, 52, 52 }, { 0, 0 }, 0.0f, WHITE);
        DrawText(psuSpec.name, static_cast<int>(r.psuBox.x + 72), static_cast<int>(r.psuBox.y + 14), 14, psuSpec.isKcas ? GOLD : WHITE);
        char pCap[48];
        std::snprintf(pCap, sizeof(pCap), "Нагрузка: %d W / %d W", wNow, psuSpec.capWatts);
        DrawText(pCap, static_cast<int>(r.psuBox.x + 72), static_cast<int>(r.psuBox.y + 38), 12, LIGHTGRAY);

        // Пучки проводов питания и SATA
        DrawLineEx({ r.psuBox.x + 245, r.psuBox.y }, { r.ramBox.x + 20, r.ramBox.y + r.ramBox.height }, 4.5f, Color{ 55, 65, 81, 255 });
        DrawLineEx({ r.psuBox.x + 215, r.psuBox.y }, { gBox.x + gBox.width - 16, gBox.y + gBox.height }, 3.5f, Color{ 55, 65, 81, 255 });
        DrawLineEx({ r.psuBox.x + 280, r.psuBox.y }, { r.ssdBox.x + r.ssdBox.width * 0.5f, r.ssdBox.y + r.ssdBox.height }, 2.5f, RED);

        // Пыль и тепловизор
        if (st.dustPercent > 0.0f) {
            uint8_t da = static_cast<uint8_t>(std::min(95.0f, st.dustPercent * 0.85f));
            DrawRectangle(static_cast<int>(r.pcCase.x + 12), static_cast<int>(r.pcCase.y + 12), static_cast<int>(r.pcCase.width - 24), static_cast<int>(r.pcCase.height - 24), Color{ 195, 178, 148, da });
        }
        if (st.thermalVision) {
            DrawRectangleRec(r.cpuBox, HeatColor(st.cpuTemp));
            DrawRectangleRec(gBox, HeatColor(st.gpuTemp));
            DrawRectangle(static_cast<int>(r.mobo.x + 68), static_cast<int>(r.mobo.y + 12), 100, 14, HeatColor(st.vrmTemp));
        }
    }

    // 8. Частицы: осколки, кейкапы, искры, капли, огонь, дым, ударная волна
    for (const Particle& p : st.particles) {
        float alpha = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        if (p.kind == ParticleKind::SHOCKWAVE) {
            DrawCircleLines(static_cast<int>(p.pos.x), static_cast<int>(p.pos.y), p.size, ColorAlpha(p.color, alpha));
        } else if (p.kind == ParticleKind::SMOKE) {
            DrawCircle(static_cast<int>(p.pos.x), static_cast<int>(p.pos.y), p.size * (1.6f - alpha * 0.6f), ColorAlpha(p.color, alpha * 0.65f));
        } else if (p.kind == ParticleKind::SHARD || p.kind == ParticleKind::KEYCAP) {
            DrawRectanglePro({ p.pos.x, p.pos.y, p.size, p.size * 0.75f }, { p.size * 0.5f, p.size * 0.375f }, p.rot, ColorAlpha(p.color, alpha));
            if (p.label[0] != '\0') {
                DrawText(p.label, static_cast<int>(p.pos.x - 10), static_cast<int>(p.pos.y - 4), 8, WHITE);
            }
        } else {
            DrawCircle(static_cast<int>(p.pos.x), static_cast<int>(p.pos.y), p.size, ColorAlpha(p.color, alpha));
        }
    }

    if (st.flashAlpha > 0.01f) {
        DrawRectangle(0, 0, 1600, 900, Color{ 255, 245, 210, static_cast<uint8_t>(std::clamp(st.flashAlpha * 255.0f, 0.0f, 255.0f)) });
    }

    // 9. Нижняя панель управления (3 карточки телеметрии + инструменты/эпоха/тесты/пыль/каталог 60)
    DrawRectangleRec(r.bottomDock, Color{ 18, 23, 34, 255 });
    DrawLineEx({ 0, r.bottomDock.y }, { 1600, r.bottomDock.y }, 2.0f, Color{ 54, 69, 98, 255 });

    Rectangle c1{ 18, 642, 510, 74 };
    Rectangle c2{ 544, 642, 510, 74 };
    Rectangle c3{ 1070, 642, 512, 74 };
    for (Rectangle c : { c1, c2, c3 }) {
        DrawRectangleRounded(c, 0.12f, 6, Color{ 25, 33, 48, 255 });
        DrawRectangleRoundedLines(c, 0.12f, 6, Color{ 54, 69, 98, 255 });
    }

    char t1a[128], t1b[128], t2a[128], t2b[128], t3a[128], t3b[128];
    std::snprintf(t1a, sizeof(t1a), "Ваттметр: %d W | Линии: %.2fV / 5.01V / 3.32V", wNow, v12);
    std::snprintf(t1b, sizeof(t1b), "БП: %s | Кабель: %s", psuSpec.name, st.cableCut ? "ОБРЫВ" : (st.cableToGpu ? "GPU" : "iGPU"));
    std::snprintf(t2a, sizeof(t2a), "Температуры: CPU %.0f C / GPU %.0f C / VRM %.0f C", st.cpuTemp, st.gpuTemp, st.vrmTemp);
    std::snprintf(t2b, sizeof(t2b), "Защита 105C: %s | Разгон: +%d%% | Пыль: %.0f%%", st.limit105Enabled ? "ВКЛ" : "ВЫКЛ", st.overclockPercent, st.dustPercent);
    float avgDmg = ((100.0f - st.lcdHp) + (100.0f - st.moboHp) + (100.0f - st.gpuHp) + (100.0f - st.psuHp) + (100.0f - st.kbHp)) / 5.0f;
    std::snprintf(t3a, sizeof(t3a), "Разрушения: %.0f%% | BAD секторов: %d", std::min(100.0f, avgDmg + (st.kcasDetonated ? 35.0f : 0.0f)), st.badSectors);
    std::snprintf(t3b, sizeof(t3b), "Клавиши 1-9/0: Инструмент | Tab: Тепловизор | Del/F2: BIOS");

    DrawText(t1a, static_cast<int>(c1.x + 12), static_cast<int>(c1.y + 12), 15, WHITE);
    DrawText(t1b, static_cast<int>(c1.x + 12), static_cast<int>(c1.y + 42), 13, LIGHTGRAY);
    DrawText(t2a, static_cast<int>(c2.x + 12), static_cast<int>(c2.y + 12), 15, WHITE);
    DrawText(t2b, static_cast<int>(c2.x + 12), static_cast<int>(c2.y + 42), 13, LIGHTGRAY);
    DrawText(t3a, static_cast<int>(c3.x + 12), static_cast<int>(c3.y + 12), 15, WHITE);
    DrawText(t3b, static_cast<int>(c3.x + 12), static_cast<int>(c3.y + 42), 13, SKYBLUE);

    // Строка выбора инструментов (клавиши 1..9, 0)
    const char* toolNames[11] = {
        "1:Курсор", "2:Кабель", "3:Молоток", "4:Топор", "5:Отвёртка(КЗ)",
        "6:Вода", "7:Горелка", "8:Крышки", "9:Паста/ЖМ", "0:Воздух", "Tab:Тепло"
    };
    for (int i = 0; i < 11; ++i) {
        Rectangle tb{ 18.0f + i * 116.0f, 730.0f, 110.0f, 34.0f };
        bool active = (i < 10 && static_cast<int>(st.tool) == i) || (i == 10 && st.thermalVision);
        DrawRectangleRounded(tb, 0.16f, 6, active ? Color{ 37, 99, 235, 255 } : Color{ 26, 35, 50, 255 });
        DrawRectangleRoundedLines(tb, 0.16f, 6, active ? SKYBLUE : GRAY);
        DrawText(toolNames[i], static_cast<int>(tb.x + 7), static_cast<int>(tb.y + 10), 11, WHITE);
    }

    // Эпоха ОС, тесты, кнопки «Каталог 60 деталей» и «Собрать заново»
    Rectangle eraBtn{ 18, 778, 190, 42 };
    Rectangle testBtn{ 220, 778, 220, 42 };
    Rectangle catBtn{ 1180, 778, 195, 42 };
    Rectangle rebBtn{ 1387, 778, 195, 42 };

    const char* eraLbl = (st.era == OsEra::WIN_XP) ? "Эпоха: Windows XP" : ((st.era == OsEra::WIN_7) ? "Эпоха: Windows 7" : "Эпоха: Windows 10");
    DrawRectangleRounded(eraBtn, 0.16f, 6, Color{ 30, 42, 62, 255 });
    DrawText(eraLbl, static_cast<int>(eraBtn.x + 14), static_cast<int>(eraBtn.y + 13), 14, WHITE);

    DrawRectangleRounded(testBtn, 0.16f, 6, Color{ 30, 42, 62, 255 });
    DrawText("Тест: FurMark / OCCT / Vic", static_cast<int>(testBtn.x + 12), static_cast<int>(testBtn.y + 13), 13, GOLD);

    DrawRectangleRounded(catBtn, 0.16f, 6, Color{ 37, 99, 235, 255 });
    DrawText("Каталог 60 деталей", static_cast<int>(catBtn.x + 22), static_cast<int>(catBtn.y + 13), 14, WHITE);

    DrawRectangleRounded(rebBtn, 0.16f, 6, Color{ 16, 145, 102, 255 });
    DrawText("Собрать заново", static_cast<int>(rebBtn.x + 36), static_cast<int>(rebBtn.y + 13), 14, WHITE);

    // Модальное окно каталога из 60 деталей
    if (st.catalogOpen) {
        DrawRectangle(0, 0, 1600, 900, Color{ 6, 9, 14, 225 });
        Rectangle modal{ 120, 70, 1360, 760 };
        DrawRectangleRounded(modal, 0.03f, 8, Color{ 18, 24, 36, 255 });
        DrawRectangleRoundedLines(modal, 0.03f, 8, SKYBLUE);
        DrawText("КАТАЛОГ 60 КОМПЛЕКТУЮЩИХ (КЛИКНИТЕ ПО ДЕТАЛИ ДЛЯ УСТАНОВКИ • ESC ДЛЯ ЗАКРЫТИЯ)", static_cast<int>(modal.x + 24), static_cast<int>(modal.y + 18), 16, WHITE);

        const char* tabNames[6] = { "CPU (10)", "GPU (10)", "Платы (10)", "ОЗУ (10)", "SSD/HDD (10)", "БП/KCAS (10)" };
        for (int t = 0; t < 6; ++t) {
            Rectangle tab{ modal.x + 24.0f + t * 185.0f, modal.y + 52.0f, 175.0f, 32.0f };
            DrawRectangleRounded(tab, 0.15f, 6, (st.catalogTab == t) ? BLUE : Color{ 30, 40, 58, 255 });
            DrawText(tabNames[t], static_cast<int>(tab.x + 28), static_cast<int>(tab.y + 9), 14, WHITE);
        }

        PartCategory curCat = static_cast<PartCategory>(st.catalogTab);
        int slotIdx = 0;
        for (const PartSpec& ps : gCatalog60) {
            if (ps.cat != curCat) continue;
            int col = slotIdx % 2;
            int row = slotIdx / 2;
            Rectangle card{ modal.x + 24.0f + col * 660.0f, modal.y + 100.0f + row * 124.0f, 642.0f, 110.0f };
            bool eq = (st.equippedId[st.catalogTab] == ps.id);
            DrawRectangleRounded(card, 0.1f, 6, eq ? Color{ 20, 68, 52, 255 } : Color{ 28, 37, 54, 255 });
            DrawRectangleRoundedLines(card, 0.1f, 6, eq ? GREEN : GRAY);

            char line1[160], line2[160];
            std::snprintf(line1, sizeof(line1), "#%d  %s  (%d W)", ps.id + 1, ps.name, ps.watts);
            std::snprintf(line2, sizeof(line2), "%s  %s", ps.info, eq ? "[УСТАНОВЛЕНО]" : "[Кликните для установки]");
            DrawText(line1, static_cast<int>(card.x + 16), static_cast<int>(card.y + 20), 18, WHITE);
            DrawText(line2, static_cast<int>(card.x + 16), static_cast<int>(card.y + 56), 14, eq ? GREEN : LIGHTGRAY);
            ++slotIdx;
        }
    }
}

// ============================================================================
// ГЛАВНЫЙ ЦИКЛ (1600×900, 60+ FPS)
// ============================================================================
int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1600, 900, "SmashPC — Hardware & OS Destruction Lab (C++17 + Raylib)");
    SetTargetFPS(60);
    InitAudioDevice();

    ProceduralAudio audio;
    audio.Init();

    ProceduralTextures textures;
    textures.Init();

    LayoutRects layout;
    GameState st;
    std::srand(20261210u);
    RebuildPc(st, layout);

    while (!WindowShouldClose()) {
        float dt = std::min(GetFrameTime(), 0.05f);
        st.elapsed += dt;
        st.flashAlpha = std::max(0.0f, st.flashAlpha - dt * 2.4f);
        st.shake = std::max(0.0f, st.shake - dt * 45.0f);

        if (st.cableSwitchTimer > 0.0f) {
            st.cableSwitchTimer = std::max(0.0f, st.cableSwitchTimer - dt);
        }

        // Горячие клавиши инструментов и BIOS
        if (IsKeyPressed(KEY_ONE))   st.tool = ToolType::CURSOR;
        if (IsKeyPressed(KEY_TWO))   st.tool = ToolType::CABLE_DRAG;
        if (IsKeyPressed(KEY_THREE)) st.tool = ToolType::HAMMER;
        if (IsKeyPressed(KEY_FOUR))  st.tool = ToolType::AXE;
        if (IsKeyPressed(KEY_FIVE))  st.tool = ToolType::SCREWDRIVER;
        if (IsKeyPressed(KEY_SIX))   st.tool = ToolType::WATER;
        if (IsKeyPressed(KEY_SEVEN)) st.tool = ToolType::TORCH;
        if (IsKeyPressed(KEY_EIGHT)) st.tool = ToolType::REMOVE_COVER;
        if (IsKeyPressed(KEY_NINE))  st.tool = ToolType::PASTE_LIQUID_METAL;
        if (IsKeyPressed(KEY_ZERO))  st.tool = ToolType::AIR_DUSTER;
        if (IsKeyPressed(KEY_TAB))   st.thermalVision = !st.thermalVision;
        if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_F2)) {
            st.mode = ScreenMode::BIOS_SETUP;
            PlaySound(audio.biosBeep);
        }
        if (IsKeyPressed(KEY_ESCAPE) && st.catalogOpen) {
            st.catalogOpen = false;
        }

        Vector2 mp = GetMousePosition();
        if (st.draggingCable && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            st.draggingCable = false;
            float dGpu = Vector2Distance(mp, { layout.gpuPort.x + 8.0f, layout.gpuPort.y + 12.0f });
            float dIgpu = Vector2Distance(mp, { layout.igpuPort.x + 8.0f, layout.igpuPort.y + 12.0f });
            bool newGpu = (dGpu <= dIgpu);
            if (newGpu != st.cableToGpu) {
                st.cableToGpu = newGpu;
                st.cableSwitchTimer = 2.0f; // 2 секунды задержки при переключении кабеля
                PlaySound(audio.biosBeep);
            }
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (st.catalogOpen) {
                Rectangle modal{ 120, 70, 1360, 760 };
                for (int t = 0; t < 6; ++t) {
                    Rectangle tab{ modal.x + 24.0f + t * 185.0f, modal.y + 52.0f, 175.0f, 32.0f };
                    if (CheckCollisionPointRec(mp, tab)) {
                        st.catalogTab = t;
                        goto frame_done_input;
                    }
                }
                PartCategory curCat = static_cast<PartCategory>(st.catalogTab);
                int slotIdx = 0;
                for (const PartSpec& ps : gCatalog60) {
                    if (ps.cat != curCat) continue;
                    int col = slotIdx % 2;
                    int row = slotIdx / 2;
                    Rectangle card{ modal.x + 24.0f + col * 660.0f, modal.y + 100.0f + row * 124.0f, 642.0f, 110.0f };
                    if (CheckCollisionPointRec(mp, card)) {
                        st.equippedId[st.catalogTab] = ps.id;
                        if (ps.cat == PartCategory::PSU && !ps.isKcas) {
                            st.kcasDetonated = false;
                            st.powerTripped = false;
                            st.ashRemains = false;
                            st.psuScorch = 0.0f;
                            st.psuHp = 100.0f;
                        }
                        if (ps.cat == PartCategory::GPU) {
                            st.gpuChipDetached = false;
                            st.gpuScorch = 0.0f;
                            st.gpuSag = 0.0f;
                            st.gpuHp = 100.0f;
                        }
                        if (ps.cat == PartCategory::STORAGE) {
                            st.ssdHp = 100.0f;
                            st.badSectors = ps.isHdd ? 16 : 4;
                            ResetVictoria(st);
                        }
                        PlaySound(audio.biosBeep);
                        break;
                    }
                    ++slotIdx;
                }
            } else {
                Rectangle eraBtn{ 18, 778, 190, 42 };
                Rectangle testBtn{ 220, 778, 220, 42 };
                Rectangle catBtn{ 1180, 778, 195, 42 };
                Rectangle rebBtn{ 1387, 778, 195, 42 };

                if (CheckCollisionPointRec(mp, eraBtn)) {
                    if (st.era == OsEra::WIN_XP) st.era = OsEra::WIN_7;
                    else if (st.era == OsEra::WIN_7) st.era = OsEra::WIN_10;
                    else st.era = OsEra::WIN_XP;
                } else if (CheckCollisionPointRec(mp, testBtn)) {
                    if (st.mode == ScreenMode::WIN_FURMARK) st.mode = ScreenMode::WIN_OCCT;
                    else if (st.mode == ScreenMode::WIN_OCCT) { st.mode = ScreenMode::WIN_VICTORIA; ResetVictoria(st); }
                    else st.mode = ScreenMode::WIN_FURMARK;
                } else if (CheckCollisionPointRec(mp, catBtn)) {
                    st.catalogOpen = true;
                } else if (CheckCollisionPointRec(mp, rebBtn)) {
                    RebuildPc(st, layout);
                    PlaySound(audio.biosBeep);
                } else {
                    HandleSceneClick(st, layout, audio, mp);
                }
            }
        } else if (!st.catalogOpen) {
            HandleSceneClick(st, layout, audio, mp);
        }

    frame_done_input:
        // Симуляция температур, кулеров, перегрузки KCAS и выгорания CPU до 150°C
        bool live = IsPowerLive(st);
        int wNow = CalcWatts(st);
        const PartSpec& psuSpec = GetPart(st, PartCategory::PSU);

        if (live && psuSpec.isKcas && wNow > static_cast<int>(psuSpec.capWatts * 0.85f)) {
            DetonateKcas(st, layout, audio);
        }

        if (live && !st.coolerCoverRemoved) {
            st.fanAngle = std::fmod(st.fanAngle + dt * (8.0f + st.overclockPercent * 0.15f), PI * 2.0f);
            if (!IsSoundPlaying(audio.fanLoop)) {
                SetSoundVolume(audio.fanLoop, 0.22f);
                PlaySound(audio.fanLoop);
            }
        } else if (IsSoundPlaying(audio.fanLoop)) {
            StopSound(audio.fanLoop);
        }

        float stress = (st.mode == ScreenMode::WIN_FURMARK) ? 35.0f : ((st.mode == ScreenMode::WIN_OCCT) ? 42.0f : ((st.mode == ScreenMode::WIN_VICTORIA) ? 10.0f : 0.0f));
        float ocHeat = st.overclockPercent * 0.9f;
        float coverLoss = st.coolerCoverRemoved ? 46.0f : (st.dustPercent * 0.18f);
        float lmBonus = st.liquidMetalApplied ? -5.0f : 0.0f;

        float targetCpu = live ? (42.0f + stress + ocHeat + coverLoss + lmBonus) : 25.0f;
        float targetGpu = live ? (46.0f + ((st.mode == ScreenMode::WIN_FURMARK) ? 44.0f : stress * 0.5f) + ocHeat + st.dustPercent * 0.14f) : 25.0f;
        float targetVrm = live ? (38.0f + stress * 0.72f + ocHeat * 0.7f + st.dustPercent * 0.12f) : 25.0f;

        st.cpuTemp += (targetCpu - st.cpuTemp) * dt * 2.2f;
        st.gpuTemp += (targetGpu - st.gpuTemp) * dt * 2.2f;
        st.vrmTemp += (targetVrm - st.vrmTemp) * dt * 2.2f;

        if (st.limit105Enabled && st.cpuTemp > 105.0f && st.mode != ScreenMode::BIOS_SETUP && st.mode != ScreenMode::BSOD) {
            st.mode = ScreenMode::BSOD;
        }
        if (!st.limit105Enabled && st.cpuTemp >= 150.0f && !st.cpuBurned) {
            st.cpuBurned = true;
            st.cpuHp = 0.0f;
            st.moboScorch = std::min(1.0f, st.moboScorch + 0.6f);
            st.mode = ScreenMode::BSOD;
            st.shake = 22.0f;
            PlaySound(audio.explosion);
            SpawnSparks(st, { layout.cpuBox.x + 34.0f, layout.cpuBox.y + 31.0f }, 36, RED);
        }

        if (st.vicScanning) {
            st.vicProgress += dt * 0.25f;
            int idx = std::min(static_cast<int>(st.vicMap.size()), static_cast<int>(st.vicProgress * st.vicMap.size()));
            for (int i = 0; i < idx; ++i) {
                if (st.vicMap[i] == 0) st.vicMap[i] = 1;
            }
            if (GetPart(st, PartCategory::STORAGE).isHdd && (std::rand() % 100) < 8) {
                PlaySound(audio.hddSeek);
            }
            if (st.vicProgress >= 1.0f) st.vicScanning = false;
        }

        // Обновление частиц и луж
        for (size_t i = 0; i < st.particles.size(); ) {
            Particle& p = st.particles[i];
            p.life -= dt;
            if (p.life <= 0.0f) {
                st.particles.erase(st.particles.begin() + static_cast<long>(i));
                continue;
            }
            if (p.kind == ParticleKind::SHOCKWAVE) {
                p.size += dt * 420.0f;
            } else if (p.kind == ParticleKind::SMOKE || p.kind == ParticleKind::FLAME) {
                p.pos.x += p.vel.x * dt;
                p.pos.y += p.vel.y * dt;
            } else {
                p.vel.y += 560.0f * dt;
                p.pos.x += p.vel.x * dt;
                p.pos.y += p.vel.y * dt;
                p.rot += p.vrot * dt;
                float floorY = layout.topStage.height * 0.65f + 160.0f;
                if (p.pos.y > floorY) {
                    p.pos.y = floorY;
                    p.vel.y = -p.vel.y * 0.35f;
                    p.vel.x *= 0.72f;
                }
            }
            ++i;
        }

        for (size_t i = 0; i < st.puddles.size(); ) {
            st.puddles[i].life -= dt;
            st.puddles[i].radius += dt * 2.5f;
            if (st.puddles[i].life <= 0.0f) st.puddles.erase(st.puddles.begin() + static_cast<long>(i));
            else ++i;
        }

        BeginDrawing();
        if (st.shake > 0.2f) {
            Camera2D cam{};
            cam.target = { 800.0f, 450.0f };
            cam.offset = { 800.0f + static_cast<float>((std::rand() % 100) - 50) * 0.02f * st.shake, 450.0f + static_cast<float>((std::rand() % 100) - 50) * 0.02f * st.shake };
            cam.rotation = 0.0f;
            cam.zoom = 1.0f;
            BeginMode2D(cam);
            DrawScene(st, layout, textures);
            EndMode2D();
        } else {
            DrawScene(st, layout, textures);
        }
        EndDrawing();
    }

    textures.Shutdown();
    audio.Shutdown();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
