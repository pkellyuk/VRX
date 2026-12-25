// The luxury theatre (room_luxury.h, room_luxury_gpu.h) without a headset: checks its mesh, its
// light and its picture, and writes previews. Exit 0 = pass.
//   room_luxury_test.exe [--out DIR] [--view NAME] [--size WxH] [--room N] [--light N] [--no-warp]

#define NOMINMAX
#include <filesystem>
#include <fstream>
#include <iterator>
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <mutex>
#include <vector>
#include <wrl/client.h>
#include "screen_curve.h"
#include "ambilight.h"
#include "room.h"
#include "room_luxury.h"
#include "room_luxury_gpu.h"
#include "loading_panel.h"

using Microsoft::WRL::ComPtr;

static int failures = 0;
static void Check(bool ok, const char* what) { if (!ok) { printf("FAIL %s\n", what); failures++; } else printf("ok   %s\n", what); }
static void Log(const std::string& s) { printf("%s\n", s.c_str()); fflush(stdout); }

struct Gpu
{
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12CommandAllocator> alloc;
    ComPtr<ID3D12GraphicsCommandList> list;
    ComPtr<ID3D12Fence> fence;
    ComPtr<ID3D12InfoQueue> info;
    UINT64 value = 0;
    bool Init()
    {
        ComPtr<ID3D12Debug> debug;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) debug->EnableDebugLayer();
        ComPtr<IDXGIFactory6> f;
        ComPtr<IDXGIAdapter1> a;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))) return false;
        if (FAILED(f->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&a)))) return false;
        if (FAILED(D3D12CreateDevice(a.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)))) return false;
        device.As(&info);
        D3D12_COMMAND_QUEUE_DESC q{};
        return SUCCEEDED(device->CreateCommandQueue(&q, IID_PPV_ARGS(&queue))) && SUCCEEDED(device->CreateCommandAllocator(q.Type, IID_PPV_ARGS(&alloc))) &&
               SUCCEEDED(device->CreateCommandList(0, q.Type, alloc.Get(), nullptr, IID_PPV_ARGS(&list))) && SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
    }
    bool Run()
    {
        if (FAILED(list->Close())) return false;
        ID3D12CommandList* l[] = { list.Get() };
        queue->ExecuteCommandLists(1, l);
        queue->Signal(fence.Get(), ++value);
        const HANDLE h = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        fence->SetEventOnCompletion(value, h);
        const bool ok = WaitForSingleObject(h, 60000) == WAIT_OBJECT_0;
        CloseHandle(h);
        alloc->Reset(); list->Reset(alloc.Get(), nullptr);
        return ok && SUCCEEDED(device->GetDeviceRemovedReason());
    }
    int Messages()
    {
        if (!info) return 0;
        int bad = 0;
        for (UINT64 i = 0; i < info->GetNumStoredMessages(); i++)
        {
            SIZE_T n = 0;
            info->GetMessage(i, nullptr, &n);
            std::vector<char> b(n);
            D3D12_MESSAGE* m = (D3D12_MESSAGE*)b.data();
            info->GetMessage(i, m, &n);
            if (m->Severity <= D3D12_MESSAGE_SEVERITY_WARNING) { bad++; if (bad < 12) printf("D3D12: %s\n", m->pDescription); }
        }
        info->ClearStoredMessages();
        return bad;
    }
};

static bool Compile(const char* name, const std::string& text, ComPtr<ID3DBlob>& out, const char* target)
{
    ComPtr<ID3DBlob> err;
    // Kept by its text, so that a run compiles only what has changed.
    uint64_t key = 1469598103934665603ull;
    for (const char c : text + target) key = (key ^ (uint8_t)c) * 1099511628211ull;
    char kept[64];
    snprintf(kept, sizeof(kept), "out/test-shaders/%016llx.cso", (unsigned long long)key);
    std::error_code none;
    std::filesystem::create_directories("out/test-shaders", none);
    if (std::ifstream f{ kept, std::ios::binary })
    {
        const std::string all((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (all.size() > 32 && SUCCEEDED(D3DCreateBlob(all.size(), &out))) { memcpy(out->GetBufferPointer(), all.data(), all.size()); return true; }
    }
    const HRESULT hr = D3DCompile(text.data(), text.size(), name, nullptr, nullptr, "main", target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &out, &err);
    if (SUCCEEDED(hr)) std::ofstream(kept, std::ios::binary).write((const char*)out->GetBufferPointer(), (std::streamsize)out->GetBufferSize());
    if (FAILED(hr)) printf("%s: %s\n", name, err ? (const char*)err->GetBufferPointer() : "?");
    return SUCCEEDED(hr);
}

// A stand-in film frame, linear: a grey stage with a figure in red.
static void Film(float u, float v, float c[3])
{
    const float stair = v > 0.55f ? 0.80f + 0.20f * (std::sin(v * 140.0f) > 0 ? 1.0f : 0.0f) : 1.0f;
    float g = (0.07f + 0.10f * std::exp(-8 * (u - 0.45f) * (u - 0.45f)) + (v > 0.55f ? 0.16f : 0.0f)) * stair;
    if (v < 0.55f && std::fabs(std::sin(u * 19.0f)) > 0.86f) g *= 1.9f;
    c[0] = g; c[1] = g * 1.0f; c[2] = g * 0.98f;
    const float dx = (u - 0.60f) * 1.78f, dy = v - 0.55f, w = 0.035f + 0.14f * std::fmax(dy + 0.05f, 0.0f);
    if (std::fabs(dx) < w && dy > -0.22f && dy < 0.36f) { c[0] = 0.55f; c[1] = 0.012f; c[2] = 0.02f; }
    if (dx * dx + (dy + 0.27f) * (dy + 0.27f) < 0.0022f) { c[0] = 0.55f; c[1] = 0.33f; c[2] = 0.24f; }
}

struct View { const char* name; float p[3]; float yaw, pitch, tanX; bool seat; };

struct Setup
{
    float W = 3.6f, H = 2.025f;
    int seat = kRoomSeatMiddle;
    int env = kRoomEnvLuxury;
    float curve = 0;
    Room room; Cylinder cyl; lux::Hall hall;
    float eye[3] = { 0, 0, 0 };
};
static bool Make(Setup& s)
{
    RoomTheatre t;
    if (!RoomTheatreSeat(s.env, s.seat, t)) return false;
    // (The studio has no rows: near, usual and far take their place.)
    s.eye[2] = !RoomSitsFree(s.env) ? t.distance : s.seat == kRoomSeatFront ? 1.6f : s.seat == kRoomSeatRear ? 8.0f : 4.3f;
    t.distance = s.eye[2];
    if (s.curve > 0 && !BuildCylinder(s.W, s.H, t.distance, s.curve, s.cyl)) return false;
    RoomInputs in;
    in.W = s.W; in.H = s.H; in.env = s.env; in.seat = s.seat; in.cyl = s.cyl;
    for (int k = 0; k < 3; k++) in.eye[k] = s.eye[k];
    return BuildRoom(in, s.room) && lux::MakeHall(s.room, s.W, s.H, s.cyl, s.hall);
}

// The eye pass's camera at p, turned by yaw (left positive) and pitch (up positive).
static CurveConstants Camera(const float p[3], float yaw, float pitch, float tanX, int w, int h)
{
    CurveConstants c;
    c.ew = (uint32_t)w; c.eh = (uint32_t)h;
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
    for (int e = 0; e < 2; e++)
    {
        CurveEye& v = c.eye[e];
        const float o = e == 0 ? -0.032f : 0.032f;
        v.origin[0] = p[0] + o * cy; v.origin[1] = p[1]; v.origin[2] = p[2] - o * sy;
        const float X[3] = { cy, 0, -sy }, Y[3] = { sy * sp, cp, cy * sp }, Z[3] = { sy * cp, -sp, cy * cp };
        float* row[3] = { v.row0, v.row1, v.row2 };
        for (int k = 0; k < 3; k++) { row[k][0] = X[k]; row[k][1] = Y[k]; row[k][2] = Z[k]; }
        v.tanL = -tanX; v.tanR = tanX; v.tanU = tanX * h / w; v.tanD = -v.tanU;
    }
    return c;
}

int main(int argc, char** argv)
{
    std::string out = ".", only, lookName = "luxury";
    int w = 1470, h = 981;
    float roomLevel = 0.6f, light = 0.6f, curve = 0, width = 3.6f;
    bool quick = false, hallsOnly = false;
    std::vector<std::array<float, 7>> looks;
    int env = kRoomEnvLuxury;
    float time = 7.3f;
    int rays = 64;
    uint32_t colour = 0xFFB46B;
    bool cacheOnly = false, loaderOnly = false;
    for (int i = 1; i < argc; i++)
    {
        const std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) out = argv[++i];
        else if (a == "--view" && i + 1 < argc) only = argv[++i];
        else if (a == "--size" && i + 1 < argc) { if (sscanf_s(argv[++i], "%dx%d", &w, &h) != 2) return 2; }
        else if (a == "--room" && i + 1 < argc) roomLevel = (float)atof(argv[++i]) / 100;
        else if (a == "--light" && i + 1 < argc) light = (float)atof(argv[++i]) / 100;
        else if (a == "--curve" && i + 1 < argc) curve = (float)atof(argv[++i]) / 100;
        else if (a == "--width" && i + 1 < argc) width = (float)atof(argv[++i]);
        else if (a == "--rays" && i + 1 < argc) rays = atoi(argv[++i]);
        else if (a == "--quick") quick = true;           // leaves the 81 halls out
        else if (a == "--halls") hallsOnly = true;       // the 81 halls alone
        else if (a == "--hell") env = kRoomEnvHell;
        else if (a == "--future") env = kRoomEnvFuture;
        else if (a == "--heaven") env = kRoomEnvHeaven;
        else if (a == "--barn") env = kRoomEnvOpenAir;
        else if (a == "--moon") env = kRoomEnvMoon;
        else if (a == "--dungeon") env = kRoomEnvDungeon;
        else if (a == "--neon") env = kRoomEnvCyberpunk;
        else if (a == "--xeno") env = kRoomEnvXeno;
        else if (a == "--waifu") env = kRoomEnvWaifu;
        else if (a == "--deco") env = kRoomEnvDeco;
        else if (a == "--gothic") env = kRoomEnvGothic;
        else if (a == "--templar") env = kRoomEnvTemplar;
        else if (a == "--patriot") env = kRoomEnvPatriot;
        else if (a == "--lunar") env = kRoomEnvLunar;
        else if (a == "--samurai") env = kRoomEnvSamurai;
        else if (a == "--crystal") env = kRoomEnvCrystal;
        else if (a == "--studio") env = kRoomEnvStudio;
        else if (a == "--lounge") env = kRoomEnvLounge;
        else if (a == "--starship") env = kRoomEnvStarship;
        else if (a == "--colour" && i + 1 < argc) colour = (uint32_t)strtoul(argv[++i], nullptr, 16);
        else if (a == "--look" && i + 7 < argc) { std::array<float, 7> v; for (float& x : v) x = (float)atof(argv[++i]); looks.push_back(v); }    // from x y z towards x y z, and how wide
        else if (a == "--loader") loaderOnly = true;     // the loader with its cache alone: a visit, the other seats ahead, coming back
        else if (a == "--cache") cacheOnly = true;       // the halls kept on disk alone
        else if (a == "--time" && i + 1 < argc) time = (float)atof(argv[++i]);
        else { printf("unknown argument %s\n", a.c_str()); return 2; }
    }
    // The panel that asks to wait, in Latin and in Japanese: words, a bar that grows, clear corners.
    {
        const wchar_t* words[2][2] = { { L"Preparing your theatre\u2026", L"Please wait a moment" }, { L"\u30b7\u30a2\u30bf\u30fc\u3092\u6e96\u5099\u3057\u3066\u3044\u307e\u3059\u2026", L"\u3057\u3070\u3089\u304f\u304a\u5f85\u3061\u304f\u3060\u3055\u3044" } };
        for (int l = 0; l < 2; l++)
        {
            LoadingPanel panel;
            const size_t pitch = LoadingPanel::W * 4;
            std::vector<uint8_t> px[3];
            bool ok = panel.Prepare(words[l][0], words[l][1]);
            const float bar[3] = { 0.1f, 0.6f, 0.6f }, fade[3] = { 1, 1, 0 };
            size_t gold[3] = {}, bright = 0;
            for (int k = 0; ok && k < 3; k++)
            {
                px[k].resize(pitch * LoadingPanel::H);
                panel.Compose(bar[k], 0.8, fade[k], px[k].data(), pitch);
                for (int x = 0; x < LoadingPanel::W; x++) gold[k] += px[k][pitch * 222 + 4 * x] > 150;
            }
            // It is drawn on the frame loop's thread, so it must be quick.
            const auto t0 = std::chrono::steady_clock::now();
            for (int k = 0; ok && k < 50; k++) panel.Compose(0.02f * k, 0.03 * k, 1, px[2].data(), pitch);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 50;
            printf("the waiting panel takes %.2f ms a frame\n", ms);
            Check(ms < 4, "the waiting panel is quick");
            for (int y = 40; ok && y < 200; y++) for (int x = 0; x < LoadingPanel::W; x++) bright += px[1][pitch * y + 4 * x + 2] > 140;
            ok = ok && px[1][3] == 0 && px[1][pitch * 140 + 4 * 60 + 3] == 238 && bright > 2000 && gold[1] > gold[0] + 300 && gold[2] == 0;
            Check(ok, l ? "the waiting panel, in Japanese" : "the waiting panel");
            if (ok)
            {
                FILE* file = nullptr;
                if (!fopen_s(&file, (out + (l ? "/loading-ja.ppm" : "/loading-en.ppm")).c_str(), "wb") && file)
                {
                    fprintf(file, "P6\n%d %d\n255\n", LoadingPanel::W, LoadingPanel::H);
                    for (size_t i = 0; i < px[1].size(); i += 4) fwrite(&px[1][i], 1, 3, file);
                    fclose(file);
                }
            }
        }
    }
    // Every seat, screen shape and curve gives a sound hall.
    if (!quick)
    {
        struct Case { int seat; float W, aspect, cv; };
        std::vector<Case> cases;
        for (int seat : { (int)kRoomSeatFront, (int)kRoomSeatMiddle, (int)kRoomSeatRear })
            for (float W : { 1.6f, 3.6f, 6.5f })
                for (float aspect : { 1.333f, 1.778f, 2.39f })
                    for (float cv : { 0.0f, 0.5f, 1.0f }) cases.push_back({ seat, W, aspect, cv });
        std::mutex talking;
        auto say = [&](bool ok, const char* what) { std::lock_guard<std::mutex> lock(talking); Check(ok, what); };
        lux::ParallelFor((int)cases.size(), 1, [&](int at)
        {
            const int seat = cases[at].seat;
            const float W = cases[at].W, aspect = cases[at].aspect, cv = cases[at].cv;
            Setup s; s.env = env; s.seat = seat; s.W = W; s.H = W / aspect; s.curve = cv;
            char what[320];
            snprintf(what, sizeof(what), "hall seat %d screen %.1f x %.2f curve %.1f", seat, W, W / aspect, cv);
            if (!Make(s)) { say(false, what); return; }
            lux::Mesh m;
            bool ok = lux::BuildMesh(s.hall, m) && !m.v.empty() && m.i.size() % 3 == 0;
            for (uint32_t i : m.i) ok = ok && i < m.v.size();
            for (const lux::Vertex& v : m.v)
            {
                if (lux::Outdoors(v.mat)) continue;
                const bool finite = std::isfinite(v.p.x + v.p.y + v.p.z + v.u + v.v), unit = std::fabs(lux::Len(v.n) - 1) < 0.01f;
                const bool within = std::fabs(v.p.x) < s.hall.hw + (s.hall.theme == lux::ThemeBarn ? 8.0f : s.hall.hell ? 2.0f : 1.5f) && v.p.y < s.hall.apex + 2.0f && v.p.z < s.hall.zB + (s.hall.theme == lux::ThemeBarn ? 8.0f : 1.5f);     // (the barn's fence runs on through the meadow)
                if (finite && unit && within) continue;
                if (ok) snprintf(what + strlen(what), sizeof(what) - strlen(what), ": material %d at %.2f %.2f %.2f, %s", (int)v.mat, v.p.x, v.p.y, v.p.z, !finite ? "not finite" : !unit ? "its normal is not one long" : "outside the hall");
                ok = false;
            }
            say(ok, what);
            if (!ok) return;
            // The viewer sees every corner and edge of the screen past the rows and the lamps.
            lux::Bvh b; b.Build(m);
            int hidden = 0;
            for (int iy = 0; iy <= 8; iy++) for (int ix = 0; ix <= 8; ix++)
            {
                const float x = (ix / 8.0f - 0.5f) * 0.98f * s.W, y = (iy / 8.0f - 0.5f) * 0.98f * s.H;
                lux::V3 q(x, y, 0);
                if (s.cyl.curved) q = lux::V3(s.cyl.radius * std::sin(x / s.cyl.radius), y, s.cyl.radius * (1 - std::cos(x / s.cyl.radius)));
                const lux::V3 o(s.eye[0], s.eye[1], s.eye[2]), d = q - o;
                const float l = lux::Len(d);
                lux::Bvh::Hit hit;
                if (b.Trace(o, d * (1 / l), l - 0.12f, hit, true)) hidden++;
            }
            if (hidden) { snprintf(what + strlen(what), sizeof(what) - strlen(what), ": %d of 81 points hidden", hidden); say(false, what); }
        });
    }

    if (hallsOnly) { printf("%s\n", failures ? "FAIL" : "PASS"); return failures ? 1 : 0; }

    Gpu gpu;
    if (!gpu.Init()) { printf("no Direct3D 12 GPU\n"); return 3; }
    lookName = env == kRoomEnvOpenAir ? "barn" : env == kRoomEnvFuture ? "future" : env == kRoomEnvMoon ? "moon" : env == kRoomEnvCyberpunk ? "neon" : kRoomEnvNames[env];
    Setup s; s.env = env; s.curve = curve; s.W = width; s.H = width * 9 / 16;
    if (!Make(s)) { Check(false, "the preview's hall"); return 1; }
    printf("hall: half width %.2f, z %.2f..%.2f, floor %.2f, rail %.2f, cornice %.2f, apex %.2f, %d bays\n", s.hall.hw, s.hall.zF, s.hall.zB, s.hall.floor, s.hall.rail, s.hall.cornice, s.hall.apex, s.hall.bays);
    if (loaderOnly)
    {
        const std::filesystem::path folder = std::filesystem::path(out) / ("room-loader-" + lookName);
        std::error_code ec;
        Check(!std::filesystem::exists(folder, ec), "the loader's test folder is new");
        if (failures) return 1;
        std::vector<lux::Hall> seats;
        for (int seat : { (int)kRoomSeatMiddle, (int)kRoomSeatFront, (int)kRoomSeatRear }) { Setup q; q.env = env; q.curve = curve; q.W = width; q.H = width * 9 / 16; q.seat = seat; Check(Make(q), "a seat's hall"); seats.push_back(q.hall); }
        LuxuryLoader loader; loader.Keep(folder, "0123456789abcdef");
        const auto now = []() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
        // Seconds until hall k is ready.
        const auto visit = [&](int k)
        {
            std::vector<lux::Hall> rest;
            for (int q = 0; q < 3; q++) if (q != k) rest.push_back(seats[q]);
            const double t0 = now();
            loader.Request(gpu.device.Get(), seats[k], Log, nullptr, rest);
            for (;;)
            {
                if (auto got = loader.Take()) { Check(SameHall(got->hall, seats[k]), "the hall asked for"); return now() - t0; }
                if (loader.Failed() || now() - t0 > 120) { Check(false, "a hall comes"); return 0.0; }
                Sleep(5);
            }
        };
        LuxuryCache look; look.Open(folder, "0123456789abcdef");
        const auto keptBy = [&](int k, double limit) { const double t0 = now(); while (look.Find(seats[k]).empty() && now() - t0 < limit) Sleep(50); return !look.Find(seats[k]).empty(); };
        printf("the first visit: %.2f s\n", visit(0));
        Check(keptBy(0, 10), "it is kept");
        Sleep(8000);                                    // another seat is being built ahead
        const double back = visit(0);
        printf("the same hall while another is built ahead: %.2f s\n", back);
        Check(back < 3, "a kept hall does not wait for one built ahead");
        const double t0 = now();
        const bool both = keptBy(1, 240) && keptBy(2, 240);
        printf("the other seats, ahead: %.1f s\n", now() - t0);
        Check(both, "the other seats are kept");
        const double front = visit(1), rear = visit(2);
        printf("changing seat: %.2f and %.2f s\n", front, rear);
        Check(front < 1.5 && rear < 1.5, "changing seat is quick");
        loader.Stop();
        std::filesystem::remove_all(folder, ec);
        printf("%s\n", failures ? "FAIL" : "PASS");
        return failures ? 1 : 0;
    }
    if (cacheOnly)
    {
        // A hall comes back from the disk as it was; a spoilt, foreign or different one does not.
        const std::filesystem::path folder = std::filesystem::path(out) / ("room-cache-" + lookName);
        std::error_code ec;
        Check(!std::filesystem::exists(folder, ec), "the cache's test folder is new");
        if (failures) return 1;
        LuxuryCache cache; cache.Open(folder, "0123456789abcdef0123");
        LuxuryRaw raw, back;
        lux::Workers() = 0;
        Check(cache.On() && BakeLuxuryHall(s.hall, 2, nullptr, Log, raw) && !cache.Load(s.hall, back) && cache.Save(raw), "a hall is kept");
        lux::Textures tex, again;
        Check(lux::DrawTextures(tex, s.hall.theme) && !cache.LoadTextures(s.hall.theme, again) && cache.SaveTextures(s.hall.theme, tex), "its pictures are kept");
        const auto t0 = std::chrono::steady_clock::now();
        const bool loaded = cache.Load(s.hall, back) && cache.LoadTextures(s.hall.theme, again);
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        auto shown = UploadLuxuryHall(gpu.device.Get(), back, nullptr, &cache, nullptr, Log);
        printf("back from the disk in %.2f s, on the GPU in %.2f s\n", took, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() - took);
        Check(loaded && back.vertices.size() == raw.vertices.size() && !memcmp(back.vertices.data(), raw.vertices.data(), raw.vertices.size() * sizeof(lux::GpuVertex)) && back.indices == raw.indices &&
              back.indexCount == raw.indexCount && back.lightCount == raw.lightCount, "the hall comes back the same");
        bool same = tex.vista == again.vista;
        for (int k = 0; k < lux::TexLayers; k++) same = same && tex.colour[k] == again.colour[k] && tex.normal[k] == again.normal[k];
        Check(same && shown && shown->colour && (shown->vista != nullptr) == lux::HasVista(s.hall.theme), "its pictures come back the same");
        Setup rear; rear.env = env; rear.curve = curve; rear.W = width; rear.H = width * 9 / 16; rear.seat = kRoomSeatRear;
        LuxuryCache other; other.Open(folder, "fedcba9876543210");
        Check(Make(rear) && !cache.Load(rear.hall, back) && !other.Load(s.hall, back) && !other.LoadTextures(s.hall.theme, again), "another seat and another engine find nothing");
        const std::filesystem::path file = cache.Find(s.hall);
        { std::fstream f(file, std::ios::in | std::ios::out | std::ios::binary); f.seekp(4096); f.put('!'); f.put('?'); }
        Check(!file.empty() && !cache.Load(s.hall, back), "a spoilt file is not used");
        std::filesystem::resize_file(file, 5000, ec);
        Check(!cache.Load(s.hall, back), "nor a short one");
        std::filesystem::remove_all(folder, ec);
        printf("%s\n", failures ? "FAIL" : "PASS");
        return failures ? 1 : 0;
    }
    lux::Mesh mesh; lux::Bvh bvh;
    auto scene = BuildLuxuryScene(gpu.device.Get(), s.hall, rays, nullptr, nullptr, Log, &mesh, &bvh);
    Check(scene != nullptr, "the scene builds");
    if (!scene) return 1;
    bool finite = true; float brightest = 0;
    for (const lux::Vertex& v : mesh.v)
        for (float f : { v.lamp.x, v.lamp.y, v.lamp.z, v.bounce.x, v.bounce.y, v.bounce.z, v.left, v.right, v.open })
        { finite = finite && std::isfinite(f) && f >= 0; brightest = std::fmax(brightest, f); }
    Check(finite && brightest > 0.001f, "the baked light is finite and lit");
    LuxuryRenderer r;
    Check(r.Init(gpu.device.Get(), Compile, Log) && r.EnsureTargets(w, h, Log), "the renderer starts");
    if (!r.Ready() || !r.colour) return 1;

    // The picture's emitters.
    const RoomEmitterLayout layout = RoomLayout(s.W, s.H, 128, 96);
    std::vector<float> emit((size_t)layout.total() * 24, 0.0f);
    for (int j = 0; j < layout.gridY; j++) for (int i = 0; i < layout.gridX; i++)
    {
        float* e = &emit[(size_t)(j * layout.gridX + i) * 24];
        const float dx = s.W / layout.gridX, dy = s.H / layout.gridY, x = -0.5f * s.W + i * dx, y = 0.5f * s.H - j * dy;
        const float cs[4][2] = { { x, y }, { x + dx, y }, { x + dx, y - dy }, { x, y - dy } };
        for (int k = 0; k < 4; k++) { e[k * 4] = cs[k][0]; e[k * 4 + 1] = cs[k][1]; }
        e[3] = dx * dy; e[18] = 1; e[19] = 1;
        for (int q = 0; q < 16; q++) { float c[3]; Film((i + (q % 4 + 0.5f) / 4) / layout.gridX, (j + (q / 4 + 0.5f) / 4) / layout.gridY, c); for (int k = 0; k < 3; k++) e[20 + k] += c[k] / 16; }
    }
    ComPtr<ID3D12Resource> emitBuf, up;
    D3D12_RESOURCE_DESC bd = lux::BufferDesc(emit.size() * 4);
    void* at = nullptr;
    lux::Committed(gpu.device.Get(), D3D12_HEAP_TYPE_UPLOAD, bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, up);
    bd.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    lux::Committed(gpu.device.Get(), D3D12_HEAP_TYPE_DEFAULT, bd, D3D12_RESOURCE_STATE_COMMON, nullptr, emitBuf);
    up->Map(0, nullptr, &at); memcpy(at, emit.data(), emit.size() * 4); up->Unmap(0, nullptr);
    gpu.list->CopyBufferRegion(emitBuf.Get(), 0, up.Get(), 0, emit.size() * 4);
    auto barrier = [&](ID3D12Resource* res, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b)
    { D3D12_RESOURCE_BARRIER x{}; x.Transition.pResource = res; x.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES; x.Transition.StateBefore = a; x.Transition.StateAfter = b; gpu.list->ResourceBarrier(1, &x); };
    barrier(emitBuf.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    gpu.Run();

    const lux::Hall& H = s.hall;
    const float headRear = H.t0 + 2 * H.riser + 1.15f;
    const View photo = H.theme == lux::ThemeWaifu || lux::Salon(H.theme) ? View{ "photo", { -1.55f, headRear + 0.50f, H.zB - 0.60f }, -0.34f, -0.05f, 0.90f, false } : H.theme == lux::ThemeXeno ? View{ "photo", { -1.35f, headRear + 0.46f, H.zB - 0.55f }, -0.16f, -0.02f, 0.92f, false } : H.theme == lux::ThemeNeon ? View{ "photo", { -1.55f, headRear + 0.52f, H.zB - 0.60f }, -0.40f, -0.06f, 0.88f, false } : H.theme == lux::ThemeMoon ? View{ "photo", { 1.55f, headRear + 0.50f, H.zB - 0.42f }, 0.46f, -0.05f, 0.90f, false } : H.theme == lux::ThemeDungeon ? View{ "photo", { 1.75f, headRear + 0.42f, H.zB - 0.40f }, 0.38f, 0.00f, 0.86f, false } : H.theme == lux::ThemeHeaven || H.theme == lux::ThemeBarn ? View{ "photo", { 2.0f, headRear + 0.55f, H.zB - 0.62f }, 0.50f, -0.06f, 0.86f, false } : H.next ? View{ "photo", { 1.9f, headRear + 0.62f, H.zB - 0.55f }, 0.62f, -0.075f, 0.86f, false } : H.hell ? View{ "photo", { 2.35f, headRear + 0.70f, H.zB - 0.75f }, 0.44f, -0.10f, 0.80f, false } : View{ "photo", { H.hw - 1.15f, headRear + 0.62f, H.zB - 0.35f }, 0.34f, -0.085f, 0.78f, false };
    std::vector<View> views = {
        photo,
        { "seat", { s.eye[0], s.eye[1], s.eye[2] }, 0, 0.0f, 1.0f, true },
        { "left", { s.eye[0], s.eye[1], s.eye[2] }, 0.95f, 0.05f, 1.0f, true },
        { "up", { s.eye[0], s.eye[1], s.eye[2] }, 0.2f, 0.75f, 1.0f, true },
        { "down", { s.eye[0], s.eye[1], s.eye[2] }, -0.55f, -0.70f, 1.0f, true },
        { "back", { 0.6f, H.floor + 1.7f, 1.6f }, 2.9f, 0.05f, 0.95f, false },
        { "seats", { -1.9f, H.t0 + 1.55f, H.z0 - 1.5f }, -2.55f, -0.33f, 0.62f, false },
        { "right", { s.eye[0], s.eye[1], s.eye[2] }, -0.95f, 0.05f, 1.0f, true },
        { "stage", { 0.9f, -0.1f, 3.4f }, 0.45f, 0.10f, 0.85f, false },
        { "bay", { 0.4f, 0.2f, H.zF + 1.9f * H.bay }, 1.5f, 0.06f, 0.75f, false } };
    static const char* const kLooks[] = { "look1", "look2", "look3", "look4", "look5", "look6" };
    if (!looks.empty()) views.clear();
    for (size_t k = 0; k < looks.size() && k < 6; k++) { const auto& v = looks[k]; const float dx = v[3] - v[0], dy = v[4] - v[1], dz = v[5] - v[2]; views.push_back({ kLooks[k], { v[0], v[1], v[2] }, std::atan2(-dx, -dz), std::atan2(dy, std::hypot(dx, dz)), v[6], false }); }
    if (!looks.empty()) printf("rows begin at the wall at z %.2f %.2f %.2f, on %.2f by %.2f\n", H.Edge(0, H.hw), H.Edge(1, H.hw), H.Edge(2, H.hw), H.t0, H.riser);
    ComPtr<ID3D12QueryHeap> times;
    D3D12_QUERY_HEAP_DESC qh{ D3D12_QUERY_HEAP_TYPE_TIMESTAMP, 2, 0 };
    gpu.device->CreateQueryHeap(&qh, IID_PPV_ARGS(&times));
    for (const View& view : views)
    {
        if (!only.empty() && only != view.name) continue;
        const CurveConstants cam = Camera(view.p, view.yaw, view.pitch, view.tanX, w, h);
        LuxuryFrame f;
        for (int e = 0; e < 2; e++) { LuxuryProjection(cam, e, f.m[e]); for (int k = 0; k < 3; k++) f.eye[e][k] = cam.eye[e].origin[k]; }
        f.w = w; f.h = h;
        const float dark[3] = { 0, 0, 0 };
        LuxuryLight(f, (int)std::lround(roomLevel * 100), (int)std::lround(light * 100), colour, dark);
        f.time = time;
        f.gridX = layout.gridX; f.gridY = layout.gridY; f.emitters = layout.gridX * layout.gridY;
        f.emitterBuffer = emitBuf.Get();
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT fc{}, fd{};
        UINT64 nc = 0, nd = 0;
        D3D12_RESOURCE_DESC cd = r.colour->GetDesc(), dd = r.distance->GetDesc();
        gpu.device->GetCopyableFootprints(&cd, 0, 1, 0, &fc, nullptr, nullptr, &nc);
        gpu.device->GetCopyableFootprints(&dd, 0, 1, 0, &fd, nullptr, nullptr, &nd);
        ComPtr<ID3D12Resource> rc, rd, rt;
        lux::Committed(gpu.device.Get(), D3D12_HEAP_TYPE_READBACK, lux::BufferDesc(nc), D3D12_RESOURCE_STATE_COPY_DEST, nullptr, rc);
        lux::Committed(gpu.device.Get(), D3D12_HEAP_TYPE_READBACK, lux::BufferDesc(nd), D3D12_RESOURCE_STATE_COPY_DEST, nullptr, rd);
        lux::Committed(gpu.device.Get(), D3D12_HEAP_TYPE_READBACK, lux::BufferDesc(16), D3D12_RESOURCE_STATE_COPY_DEST, nullptr, rt);
        // Timed over ten frames, after enough of them to bring an idle GPU up to speed.
        for (int warm = 0; warm < 40; warm++) r.Record(gpu.list.Get(), *scene, f);
        gpu.list->EndQuery(times.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0);
        for (int timed = 1; timed < 10; timed++) r.Record(gpu.list.Get(), *scene, f);
        const bool drawn = r.Record(gpu.list.Get(), *scene, f);
        gpu.list->EndQuery(times.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 1);
        gpu.list->ResolveQueryData(times.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, rt.Get(), 0);
        const D3D12_RESOURCE_STATES rest = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        barrier(r.colour.Get(), rest, D3D12_RESOURCE_STATE_COPY_SOURCE); barrier(r.distance.Get(), rest, D3D12_RESOURCE_STATE_COPY_SOURCE);
        auto copy = [&](ID3D12Resource* src, ID3D12Resource* dst, const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& fp)
        {
            D3D12_TEXTURE_COPY_LOCATION a{}, b{};
            a.pResource = dst; a.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; a.PlacedFootprint = fp;
            b.pResource = src; b.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            gpu.list->CopyTextureRegion(&a, 0, 0, 0, &b, nullptr);
        };
        copy(r.colour.Get(), rc.Get(), fc); copy(r.distance.Get(), rd.Get(), fd);
        barrier(r.colour.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, rest); barrier(r.distance.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, rest);
        Check(drawn && gpu.Run(), view.name);
        uint8_t* pc = nullptr; uint8_t* pd = nullptr; UINT64* pt = nullptr; UINT64 hz = 1;
        if (FAILED(rc->Map(0, nullptr, (void**)&pc)) || FAILED(rd->Map(0, nullptr, (void**)&pd)) || FAILED(rt->Map(0, nullptr, (void**)&pt))) return 1;
        gpu.queue->GetTimestampFrequency(&hz);
        printf("     %s: %.2f ms for both eyes at %d x %d\n", view.name, (pt[1] - pt[0]) * 100.0 / hz, w, h);
        // The raster agrees with rays through the same mesh.
        int tested = 0, off = 0, holes = 0;
        for (int y = 7; y < h; y += 23) for (int x = 5; x < w; x += 29)
        {
            float o[3], d[3];
            CurveRay(cam, 0, x + 0.375f, y + 0.125f, o, d);
            const float t = RoomHalfToFloat(((const uint16_t*)(pd + (size_t)y * fd.Footprint.RowPitch))[x]);
            lux::Bvh::Hit hit;
            const lux::V3 dir(d[0], d[1], d[2]); const float l = lux::Len(dir);
            if (!bvh.Trace({ o[0], o[1], o[2] }, dir * (1 / l), 1e5f, hit, false)) { holes++; continue; }
            tested++;
            if (std::fabs(hit.t / l - t) > 0.02f * t + 0.01f) off++;
        }
        printf("     %s: %d rays, %d off, %d through the shell\n", view.name, tested, off, holes);
        Check(off * 50 < tested && holes == 0, "raster and rays agree, and the hall is closed");
        // With the picture behind the hole.
        std::vector<uint8_t> rgb((size_t)w * h * 3);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
        {
            const uint8_t* q = pc + (size_t)y * fc.Footprint.RowPitch + (size_t)x * 4;
            float o[3], d[3], film[3] = { 0, 0, 0 };
            CurveRay(cam, 0, x + 0.5f, y + 0.5f, o, d);
            if (q[3] < 255 && d[2] < 0 && !s.cyl.curved)
            {
                const float t = -o[2] / d[2], u = (o[0] + t * d[0]) / s.W + 0.5f, v = 0.5f - (o[1] + t * d[1]) / s.H;
                if (u > 0 && u < 1 && v > 0 && v < 1) Film(u, v, film);
            }
            for (int k = 0; k < 3; k++)
            {
                const float e = q[k] / 255.0f, lin = (e <= 0.04045f ? e / 12.92f : std::pow((e + 0.055f) / 1.055f, 2.4f)) + film[k] * (1 - q[3] / 255.0f);
                rgb[((size_t)y * w + x) * 3 + k] = lux::ToByte(lux::EncodeSrgb(lin));
            }
        }
        FILE* file = nullptr;
        const std::string path = out + "/" + lookName + "-" + view.name + ".ppm";
        if (fopen_s(&file, path.c_str(), "wb") == 0 && file) { fprintf(file, "P6\n%d %d\n255\n", w, h); fwrite(rgb.data(), 1, rgb.size(), file); fclose(file); }
        else Check(false, path.c_str());
        rc->Unmap(0, nullptr); rd->Unmap(0, nullptr); rt->Unmap(0, nullptr);
    }
    Check(gpu.Messages() == 0, "no Direct3D 12 debug messages");
    printf(failures ? "%d FAILED\n" : "PASS\n", failures);
    return failures ? 1 : 0;
}
