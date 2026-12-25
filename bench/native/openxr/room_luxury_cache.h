#pragma once

// Finished halls kept on disk (XHALLS.md, "The room cache"), so that a hall seen before - or
// another of its seats - comes back in a moment instead of being modelled and lit again. Two
// kinds of file: a hall's mesh with its light (one for each seat and screen size), and the
// pictures all of a room's halls share. Files name the engine that made them and are only read by
// the same one. Included by room_luxury_gpu.h; tested by room_luxury_test.cpp --cache.

#include <filesystem>
#include <fstream>

// A hall as it goes to the GPU.
struct LuxuryRaw
{
    lux::Hall hall;
    std::vector<lux::GpuVertex> vertices;
    std::vector<uint32_t> indices;              // the triangles, then those that only add light
    uint32_t indexCount = 0, lightCount = 0;
};

class LuxuryCache
{
public:
    static const uint64_t kCap = 1500ull << 20;             // the most the files may take
    static const uint64_t kKeepFree = 4096ull << 20;        // and what they leave of the disk

    // `version` names the engine; empty (or no folder): no cache.
    void Open(const std::filesystem::path& folder, const std::string& version)
    {
        std::error_code ec;
        folder_.clear();
        if (folder.empty() || version.empty()) return;
        std::filesystem::create_directories(folder, ec);
        if (!std::filesystem::is_directory(folder, ec)) return;
        folder_ = folder; version_ = version.substr(0, 16);
        Trim(0);
    }
    bool On() const { return !folder_.empty(); }

    // The file of this hall, to a millimetre; empty when there is none.
    std::filesystem::path Find(const lux::Hall& hall) const
    {
        if (!On()) return {};
        std::error_code ec;
        const std::wstring start = Wide(version_ + "-" + std::to_string(hall.theme) + "-");
        for (std::filesystem::directory_iterator it(folder_, ec), end; !ec && it != end; it.increment(ec))
        {
            if (it->path().extension() != L".vrxhall" || it->path().filename().wstring().compare(0, start.size(), start) != 0) continue;
            std::ifstream in(it->path(), std::ios::binary);
            Header h{};
            if (in.read((char*)&h, sizeof(h)) && Known(h, 1) && Same(h, Key(hall))) return it->path();
        }
        return {};
    }
    bool Load(const lux::Hall& hall, LuxuryRaw& out) const
    {
        const std::filesystem::path path = Find(hall);
        Header h{};
        std::ifstream in;
        if (path.empty() || !Begin(path, 1, h, in)) return false;
        if (h.count[0] > (1u << 26) || h.count[1] > (1u << 28) || h.bytes != h.count[0] * sizeof(lux::GpuVertex) + h.count[1] * 4ull || (uint64_t)h.count[2] + h.count[3] != h.count[1]) return false;
        out.hall = hall;
        out.vertices.resize(h.count[0]); out.indices.resize(h.count[1]); out.indexCount = h.count[2]; out.lightCount = h.count[3];
        uint64_t sum = kSeed;
        if (!Read(in, out.vertices.data(), out.vertices.size() * sizeof(lux::GpuVertex), sum) || !Read(in, out.indices.data(), out.indices.size() * 4, sum) || sum != h.sum) return false;
        for (uint32_t i : out.indices) if (i >= h.count[0]) return false;
        Touch(path);
        return true;
    }
    bool Save(const LuxuryRaw& raw)
    {
        if (!On() || !Find(raw.hall).empty()) return On();
        Header h = Make(1, raw.hall.theme);
        const Values key = Key(raw.hall);
        memcpy(h.key, key.data(), sizeof(h.key));
        h.count[0] = (uint32_t)raw.vertices.size(); h.count[1] = (uint32_t)raw.indices.size(); h.count[2] = raw.indexCount; h.count[3] = raw.lightCount;
        const std::vector<Part> parts{ { raw.vertices.data(), raw.vertices.size() * sizeof(lux::GpuVertex) }, { raw.indices.data(), raw.indices.size() * 4 } };
        uint64_t name = kSeed;
        Sum(name, key.data(), sizeof(h.key));
        char tail[32];
        snprintf(tail, sizeof(tail), "-%016llx.vrxhall", (unsigned long long)name);
        return Write(folder_ / (version_ + "-" + std::to_string(raw.hall.theme) + tail), h, parts);
    }
    bool HasTextures(int theme) const { std::error_code ec; return On() && std::filesystem::exists(Pictures(theme), ec); }
    bool LoadTextures(int theme, lux::Textures& out) const
    {
        Header h{};
        std::ifstream in;
        if (!On() || !Begin(Pictures(theme), 2, h, in)) return false;
        const bool vista = lux::HasVista(theme);
        uint64_t sum = kSeed, bytes = 0;
        auto level = [&](std::vector<uint8_t>& v, size_t size) { bytes += size; if (bytes > h.bytes) return false; v.resize(size); return Read(in, v.data(), size, sum); };
        for (int k = 0; k < 2 * lux::TexLayers; k++)
        {
            auto& levels = k < lux::TexLayers ? out.colour[k] : out.normal[k - lux::TexLayers];
            levels.clear();
            for (int n = lux::kTexSize; n > 0; n /= 2) { levels.emplace_back(); if (!level(levels.back(), (size_t)n * n * 4)) return false; }
        }
        out.vista.clear();
        if (vista) for (int m = 0; m < lux::kVistaMips; m++) { out.vista.emplace_back(); if (!level(out.vista.back(), (size_t)(lux::kVistaW >> m) * (lux::kVistaH >> m) * 4)) return false; }
        if (bytes != h.bytes || sum != h.sum) return false;
        Touch(Pictures(theme));
        return true;
    }
    bool SaveTextures(int theme, const lux::Textures& t)
    {
        if (!On() || HasTextures(theme)) return On();
        std::vector<Part> parts;
        for (int k = 0; k < 2 * lux::TexLayers; k++) for (const auto& v : k < lux::TexLayers ? t.colour[k] : t.normal[k - lux::TexLayers]) parts.push_back({ v.data(), v.size() });
        for (const auto& v : t.vista) parts.push_back({ v.data(), v.size() });
        return Write(Pictures(theme), Make(2, theme), parts);
    }
private:
    static const int kKeys = 18;
    using Values = std::array<float, kKeys>;
    struct Part { const void* data; size_t bytes; };
    struct Header { char magic[8]; char version[16]; uint32_t kind, theme; float key[kKeys]; uint32_t count[4]; uint64_t bytes, sum; };
    static const uint64_t kSeed = 0x9E3779B97F4A7C15ull;

    static std::wstring Wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
    static Values Key(const lux::Hall& a)
    {
        return { a.W, a.H, a.sag, a.cyl.radius, a.hw, a.zF, a.zB, a.floor, a.t0, a.riser, a.pitch, a.z0, a.cx, a.cornice, a.apex, a.cyl.curved ? 1.0f : 0.0f, a.cyl.halfWrap, a.bay };
    }
    static bool Same(const Header& h, const Values& k) { for (int i = 0; i < kKeys; i++) if (!(std::fabs(h.key[i] - k[i]) <= 1e-3f)) return false; return true; }
    static void Sum(uint64_t& s, const void* data, size_t bytes)
    {
        const uint8_t* p = (const uint8_t*)data;
        uint64_t w;
        for (; bytes >= 8; bytes -= 8, p += 8) { memcpy(&w, p, 8); s = (s ^ w) * 0xD6E8FEB86659FD93ull; s ^= s >> 32; }
        w = 0; memcpy(&w, p, bytes); s = (s ^ w ^ bytes) * 0xD6E8FEB86659FD93ull; s ^= s >> 32;
    }
    Header Make(uint32_t kind, int theme) const { Header h{}; memcpy(h.magic, "VRXROOM1", 8); memcpy(h.version, version_.data(), std::min<size_t>(16, version_.size())); h.kind = kind; h.theme = (uint32_t)theme; return h; }
    bool Known(const Header& h, uint32_t kind) const { const Header w = Make(kind, (int)h.theme); return !memcmp(h.magic, w.magic, 8) && !memcmp(h.version, w.version, 16) && h.kind == kind; }
    std::filesystem::path Pictures(int theme) const { return folder_ / (version_ + "-" + std::to_string(theme) + ".vrxtex"); }
    bool Begin(const std::filesystem::path& path, uint32_t kind, Header& h, std::ifstream& in) const
    {
        std::error_code ec;
        const uint64_t size = std::filesystem::file_size(path, ec);
        if (ec) return false;
        in.open(path, std::ios::binary);
        return in.read((char*)&h, sizeof(h)) && Known(h, kind) && size == sizeof(h) + h.bytes;
    }
    static bool Read(std::ifstream& in, void* to, size_t bytes, uint64_t& sum) { if (!in.read((char*)to, (std::streamsize)bytes)) return false; Sum(sum, to, bytes); return true; }
    // (A file's time says when it was last used.)
    static void Touch(const std::filesystem::path& path) { std::error_code ec; std::filesystem::last_write_time(path, std::filesystem::file_time_type::clock::now(), ec); }

    // Written beside its place and moved there whole, so that a file is never half a hall.
    bool Write(const std::filesystem::path& path, Header h, const std::vector<Part>& parts)
    {
        h.bytes = 0; h.sum = kSeed;
        for (const Part& p : parts) { h.bytes += p.bytes; Sum(h.sum, p.data, p.bytes); }
        std::error_code ec;
        const auto space = std::filesystem::space(folder_, ec);
        if (ec || space.available < kKeepFree + h.bytes) return false;
        Trim(h.bytes);
        std::filesystem::path part = path;
        part += L"." + std::to_wstring(GetCurrentProcessId()) + L".part";
        bool ok;
        {
            std::ofstream out(part, std::ios::binary | std::ios::trunc);
            out.write((const char*)&h, sizeof(h));
            for (const Part& p : parts) out.write((const char*)p.data, (std::streamsize)p.bytes);
            out.close();
            ok = !out.fail();
        }
        if (ok) { std::filesystem::rename(part, path, ec); ok = !ec; }
        if (!ok) std::filesystem::remove(part, ec);
        return ok;
    }
    // Lets go of the files used longest ago until `more` fits, and of another engine's after a
    // day. Only files of the cache's own kinds are ever touched.
    void Trim(uint64_t more)
    {
        struct File { std::filesystem::path path; std::filesystem::file_time_type used; uint64_t bytes; };
        std::vector<File> files;
        std::error_code ec;
        uint64_t total = more;
        const auto now = std::filesystem::file_time_type::clock::now();
        for (std::filesystem::directory_iterator it(folder_, ec), end; !ec && it != end; it.increment(ec))
        {
            const auto kind = it->path().extension();
            if (kind != L".vrxhall" && kind != L".vrxtex" && !(kind == L".part" && it->path().wstring().find(L".vrx") != std::wstring::npos)) continue;
            std::error_code e;
            const File f{ it->path(), it->last_write_time(e), it->file_size(e) };
            if (e) continue;
            const bool ours = f.path.filename().wstring().compare(0, version_.size(), Wide(version_)) == 0;
            if ((!ours || kind == L".part") && now - f.used > std::chrono::hours(24)) { std::filesystem::remove(f.path, e); continue; }
            files.push_back(f); total += f.bytes;
        }
        std::sort(files.begin(), files.end(), [](const File& a, const File& b) { return a.used < b.used; });
        for (const File& f : files) { if (total <= kCap) break; std::error_code e; if (std::filesystem::remove(f.path, e)) total -= f.bytes; }
    }
    std::filesystem::path folder_;
    std::string version_;
};
