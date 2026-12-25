#pragma once

// The salons, one row each: what a room gives and room_luxury.h asks for (XHALLS.md).

namespace lux
{
struct SalonRoom
{
    Look (*look)();
    void (*layout)(Hall&);
    void (*build)(Builder&, const Hall&);
    void (*seat)(const SeatKit&);
    std::vector<Glow> (*glows)(const Hall&);
    Mirrors (*mirrors)(const Hall&);
    Tray (*tray)(const Hall&);
    Texel (*carpet)(float, float);
    Texel (*art)(float, float);
};
inline const SalonRoom& RoomOf(int theme)
{
    static const SalonRoom rooms[Themes - ThemeDeco] = {
        { DecoLook, DecoLayout, BuildDeco, DecoSeat, DecoGlows, DecoMirrors, DecoTray, DecoCarpetTexel, DecoCarpetTexel },
        { GothicLook, GothicLayout, BuildGothic, GothicSeat, GothicGlows, VaultMirrors, NoTray, GothicCarpetTexel, GothicCarpetTexel },
        { TemplarLook, TemplarLayout, BuildTemplar, TemplarSeat, TemplarGlows, VaultMirrors, NoTray, FlagTexel, FlagTexel },
        { PatriotLook, PatriotLayout, BuildPatriot, PatriotSeat, PatriotGlows, PatriotMirrors, PatriotTray, PatriotCarpetTexel, ParchmentTexel },
        { LunarLook, LunarLayout, BuildLunar, LunarSeat, LunarGlows, LunarMirrors, LunarTray, LunarCarpetTexel, PagodaTexel },
        { SamuraiLook, SamuraiLayout, BuildSamurai, SamuraiSeat, SamuraiGlows, SamuraiMirrors, SamuraiTray, SamuraiCarpetTexel, BambooTexel },
        { CrystalLook, CrystalLayout, BuildCrystal, CrystalSeat, CrystalGlows, CrystalMirrors, NoTray, DecoCarpetTexel, DecoCarpetTexel },
        { StudioLook, StudioLayout, BuildStudio, StudioSeat, StudioGlows, StudioMirrors, NoTray, PlainTexel, PlainTexel },
        { LoungeLook, LoungeLayout, BuildLounge, LoungeSeat, LoungeGlows, LoungeMirrors, LoungeTray, PlainTexel, PlainTexel },
        { StarshipLook, StarshipLayout, BuildStarship, StarshipSeat, StarshipGlows, StarshipMirrors, NoTray, StarshipCarpetTexel, StarshipCarpetTexel } };
    return rooms[theme - ThemeDeco];
}
inline const Look& LookOf(int theme)
{
    static const std::array<Look, Themes - ThemeDeco> looks = []() { std::array<Look, Themes - ThemeDeco> l; for (int k = ThemeDeco; k < Themes; k++) l[(size_t)(k - ThemeDeco)] = RoomOf(k).look(); return l; }();
    return looks[(size_t)(theme - ThemeDeco)];
}
inline V3 PaintAlbedo(int paint, int theme)
{
    const Look& l = LookOf(theme); const Paint& p = l.paints[std::min((size_t)paint, l.paints.size() - 1)];
    // (The studio's bake keeps two lights apart in lamp.x and lamp.z: it bounces them as grey.)
    if (theme == ThemeStudio) { const float g = 0.3f * p.c.x + 0.55f * p.c.y + 0.15f * p.c.z + 0.4f * p.metal.x; return V3(g, g, g); }
    // (A layer's colour is multiplied in: what it is on the whole.)
    const V3 c = p.layer == 0 ? V3(.10f, .035f, .025f) : p.c;
    return p.finish == Veined ? p.c * 1.3f : c + p.metal * 0.45f;
}
inline V3 SalonAlbedo(int mat, int theme) { return mat == Art ? V3(.24f, .18f, .13f) : PaintAlbedo(LookOf(theme).is[(size_t)mat], theme); }
inline Tray TrayOf(const Hall& h) { return RoomOf(h.theme).tray(h); }
inline void SalonRoomLayout(Hall& h) { RoomOf(h.theme).layout(h); }
inline std::vector<Glow> SalonGlows(const Hall& h) { return RoomOf(h.theme).glows(h); }
inline V3 SalonEdge(int theme) { return LookOf(theme).edge; }
inline Mirrors MirrorsOf(const Hall& h) { return RoomOf(h.theme).mirrors(h); }
inline void BuildSalon(Builder& b, const Hall& h) { RoomOf(h.theme).build(b, h); }
inline void BuildSalonSeat(Builder& b, int theme, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back) { RoomOf(theme).seat(SeatKit{ b, row, col, place, back }); }
// Layers: 0 the carpet, 1 stone laid in courses, 2 a coarse weave, 3 leather, 4 the room's pictures.
static const float kSalonTile[TexLayers] = { 1.0f, 1.0f, 0.40f, 0.36f, 1.0f }, kSalonRelief[TexLayers] = { 0.0035f, 0.0100f, 0.0050f, 0.00034f, 0.0f };
inline void SalonTextures(int theme, Texel (*&carpet)(float, float), Texel (*&art)(float, float), const float*& tile, const float*& relief) { carpet = RoomOf(theme).carpet; art = RoomOf(theme).art; tile = kSalonTile; relief = kSalonRelief; }
} // namespace lux
