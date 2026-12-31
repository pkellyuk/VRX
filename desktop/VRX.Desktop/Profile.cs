using System.Globalization;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;

namespace VRX.Desktop;
public sealed class Profile
{
    public int Version { get; set; } = 1;
    public string ExecutablePath { get; set; } = "";
    public string PreferredWindowTitle { get; set; } = "";
    public double Width { get; set; } = 5.7;
    public double Distance { get; set; } = 3;
    public double Height { get; set; }
    public double Horizontal { get; set; }
    public int NearDepth { get; set; } = 100;
    public int FarDepth { get; set; } = 100;
    // Depth map percentage placed on the screen. Missing/null means Auto (v23 sends -1).
    public double? Convergence { get; set; }
    public bool ShowConvergence { get; set; }
    public double Strength { get; set; } = 1;
    public bool Follow { get; set; }
    public bool Stereo { get; set; } = true;
    public bool ForegroundRefinement { get; set; } = true;
    // Game frame timing (frame_timing.h): latest frame (both false), delayed to depth
    // (DelayToDepth, v6 snapshot) or matched to depth (MatchFrameToDepth, which wins if
    // both are set). Profiles saved before DelayToDepth existed load as false.
    public bool MatchFrameToDepth { get; set; }
    public bool DelayToDepth { get; set; }
    // ZipDepth (default) or Depth Anything V2. Sent in the v4 control snapshot; applies live.
    // Profiles saved before this setting existed load as true.
    public bool FastDepthModel { get; set; } = true;
    // Which GPU runs depth (Gpus.cs): "same", "auto" or "name:<GPU name>#<n>".
    // Passed to the engine as --depth-gpu; takes effect at Attach / Play.
    public string DepthGpu { get; set; } = Gpus.Same;
    // Replaced by DepthGpu; read only so profiles from earlier xgpu builds migrate.
    public bool DepthOnSecondGpu { get; set; }
    // XMMODEL.md; sent in the v5 control snapshot, apply live. Steadying blends in the
    // previous depth moved by the GPU's motion estimator: on by default, including for
    // profiles saved before it existed. Fusion runs Depth Anything V2 alongside ZipDepth
    // (needs the fast model, best with a second GPU): off by default.
    public bool SteadyDepth { get; set; } = true;
    public bool FuseModels { get; set; }
    // Sub-pixel stereo warp (v7 snapshot, applies live). Whole-pixel shifts quantise
    // smoothly receding surfaces into ~25 depth bands, which look like ridges on
    // uniform texture ("ploughed field"); sub-pixel removes them at the cost of a
    // very slight softening. On by default, including for older profiles.
    public bool SubpixelWarp { get; set; } = true;
    // The picture's left and right edges are flattened to the screen plane over this
    // percent of its width on each side (v12 snapshot, applies live): 0 off .. 15. With
    // depth at an edge, one eye sees a wider edge than the other, which the eyes cannot
    // fuse. Off by default, including for older profiles: it helps on the desktop (a
    // full-screen window's edges) but flattens whatever a game has at its edges.
    public int EdgeFlatten { get; set; }
    // Depth edges that run across the picture (the top or bottom of anything nearer than
    // what is behind it), v13 snapshot, live. The warp moves the picture sideways only, so
    // such an edge either slants what is next to it (off) or is cut cleanly at the edge
    // (on: depth_edges.h). EdgeStepMin: only edges whose depth changes by at least this
    // percent of the range are cut, 5 .. 60. WidenNear: how far near objects are widened
    // up and down, percent of the model's own amount, 0 .. 300; with steps on it applies
    // only where no step was made. The cut is off by default: on a desktop it keeps icons
    // next to a window upright, but in games a cut that misses the real edge leaves a
    // fragment moving with the wrong side. Defaults for older profiles too.
    public bool EdgeSteps { get; set; }
    public int EdgeStepMin { get; set; } = 12;
    public int WidenNear { get; set; } = 100;
    // Thin upright parts (a spire, a mast, a post) take the depth of what they stand on
    // (v14 snapshot, live; thin_parts.h). The depth model often does not see them at all,
    // so they stay with the background while their foot is dragged along, and they bend
    // opposite ways in the two eyes. Off by default: tried on one scene so far.
    public bool ThinParts { get; set; }
    // Depth edges sharpened by the picture (v15 snapshot, live; depth_refine.h). The depth
    // map is much coarser than the picture and its edges are soft; each pixel of the
    // picture takes its depth from the samples around it that look like it, so an
    // object's depth ends where the object does. It replaces the widening of near objects
    // and the clean cut while on. Off by default: not yet judged in the headset.
    public bool SharpenEdges { get; set; }
    // The depth map shown in place of the picture, white near and black far (v16 snapshot,
    // live): a diagnostic for seeing what the settings above do to the depth.
    public bool ShowDepthMap { get; set; }
    // What a near object uncovers beside it, in one eye, shows a background layer made once
    // for both eyes instead of mirrored picture (v17 snapshot, live; back_layer.h). Off by
    // default: softer than the mirrored picture, and not yet judged in the headset.
    public bool BackLayer { get; set; }

    // Curved screen: 0 flat (default) .. 100 fully wrapped. The wrap this stands for
    // lives in bench/native/openxr/screen_curve.h (kCurveMaxWrap).
    public int ScreenCurve { get; set; }

    // Ambilight: the picture's edge colours spread around the screen.
    public bool Ambilight { get; set; }

    // The glow's brightness next to the screen, percent.
    public int AmbilightStrength { get; set; } = 85;

    // The colour around the screen, #RRGGBB. Black shows nothing, as before.
    public string WorldColor { get; set; } = "#000000";

    // The room lit by the screen (room.h): 0 off, 1..100 how pale (reflective) its walls
    // are. Needs the fixed screen.
    public int Room { get; set; }

    // With the room (v11 snapshot, all live, all off by default): glass walls, 0 solid .. 100
    // clear; reflections in the glass and the floor, 0 off .. 100; a soft ceiling panel light,
    // 0 off .. 100, and its colour, #RRGGBB (3000 K by default). Glass or reflections above 0
    // also show the frames and the 1 m floor tiles.
    public const string DefaultRoomLightColor = "#FFB46B";
    // A fresh install's starting settings: VRX's defaults with a room already set up (the
    // author's own Helldivers tuning, 2026-09-21), so a new player sees the room straight
    // away. Only settings made from scratch start here: profiles and base settings saved
    // before these existed keep loading with the room off, because missing JSON fields
    // fall back to the property defaults, not to this.
    public const int NewInstallRoom = 20, NewInstallRoomGlass = 14, NewInstallRoomReflections = 15, NewInstallRoomLight = 15, NewInstallEnvironment = EnvironmentStudio;
    public static Profile NewInstallDefaults() => new Profile
    {
        Room = NewInstallRoom,
        RoomGlass = NewInstallRoomGlass,
        RoomReflections = NewInstallRoomReflections,
        RoomLight = LuxuryRoomLight,
        RoomEnvironment = NewInstallEnvironment,
        RoomLightColor = DefaultRoomLightColor,
    };
    public int RoomGlass { get; set; }
    public int RoomReflections { get; set; }
    public int RoomLight { get; set; }
    public string RoomLightColor { get; set; } = DefaultRoomLightColor;

    // The room's environment (v18 snapshot, live; room.h kRoomEnv*, XENV.md): 0 the room (as
    // before, the default, also for profiles saved before it existed), 1 a cinema, 2 the open
    // air (a barn), 3 a lounge. Glass and reflections are the room's own. Shown while the Room slider is above 0. The seatless cinema (1) is hidden
    // from the list - the cinema with seats (4) replaces it - and a profile saved with it
    // opens in the cinema with seats (Shown); the engine still draws it.
    // The gaming room and the lounge (3) are halls without rows: the Distance slider places you.
    // The halls (IsHall, XLUXURY.md) - the luxury theatre, Hell, the Future Room, Heaven, the
    // open air's barn, the moonbase, the dungeon, the neon and the xeno cinema, and the eight themed cinemas from 14 on - have three rows of their own.
    public const int EnvironmentRoom = 0, EnvironmentCinema = 1, EnvironmentOpenAir = 2, EnvironmentLounge = 3, EnvironmentTheatre = 4, EnvironmentDungeon = 5, EnvironmentHell = 6, EnvironmentCyberpunk = 7, EnvironmentStarship = 8, EnvironmentFuture = 9, EnvironmentLuxury = 10, EnvironmentHeaven = 11, EnvironmentMoon = 12, EnvironmentXeno = 13, EnvironmentWaifu = 14, EnvironmentDeco = 15, EnvironmentGothic = 16, EnvironmentTemplar = 17, EnvironmentPatriot = 18, EnvironmentLunar = 19, EnvironmentSamurai = 20, EnvironmentCrystal = 21, EnvironmentNone = 22, EnvironmentStudio = 23, EnvironmentCount = 24;
    // 22 is no room at all, just the screen: the engine is told the plain room at 0.
    // 23 is the gaming room a new install starts in: a hall with no rows, you sit where the
    // Distance slider puts you. (The engine's number for it is 22, which was taken here.)
    public static int EngineEnvironment(int environment) => environment switch { EnvironmentNone => EnvironmentRoom, EnvironmentStudio => 22, _ => environment };
    // In every other environment but the plain room, 0 only dims (RoomShown; xrapp5.cpp has the same rule).
    public static bool RoomShown(int environment, double room) => environment != EnvironmentNone && (environment != EnvironmentRoom || Math.Round(room) > 0);
    public static bool HasSeats(int environment) => environment is EnvironmentTheatre || IsHall(environment) && environment is not (EnvironmentStudio or EnvironmentLounge);
    // The halls: modelled in full, each with the luxury theatre's three rows (room.h RoomIsHall).
    public static bool IsHall(int environment) => environment is EnvironmentLuxury or EnvironmentLounge or EnvironmentStarship or EnvironmentHell or EnvironmentFuture or EnvironmentHeaven or EnvironmentOpenAir or EnvironmentMoon or EnvironmentDungeon or EnvironmentCyberpunk or EnvironmentXeno or EnvironmentStudio or (>= EnvironmentWaifu and <= EnvironmentCrystal);
    public int RoomEnvironment { get; set; }

    // The environment the list shows for a saved one: the hidden seatless cinema becomes the
    // cinema with seats; anything out of range the room.
    public static int ShownEnvironment(int environment) =>
        environment == EnvironmentCinema ? EnvironmentTheatre : environment is >= EnvironmentRoom and < EnvironmentCount ? environment : EnvironmentRoom;

    // The theatre (4, "Cinema with seats"; v19 snapshot, live): your seat, front, middle (the
    // default) or rear, which sets the screen's distance in place of the Distance slider - the
    // seat's in the hall (SeatDistance), whatever the screen's width, so the Width slider still
    // makes the screen look bigger or smaller.
    public const int SeatFront = 0, SeatMiddle = 1, SeatRear = 2, SeatCount = 3;
    public int RoomSeat { get; set; } = SeatMiddle;

    // Room life, v20: every subsystem is opt-in. Species bits follow LifeKind.
    public bool ListenAudio { get; set; }
    public bool MusicVisuals { get; set; }
    public bool Creatures { get; set; }
    public bool RoomParticles { get; set; }
    public bool DiscoLights { get; set; }
    public bool TracedShadows { get; set; }
    public int VisualPreset { get; set; } // Legacy single-preset migration.
    public int VisualLayers { get; set; } = -1;
    public int EffectiveVisualLayers => VisualLayers < 0 ? 1 << VisualPreset : VisualLayers;
    public int MusicReactivity { get; set; } = 100;
    public bool BeamReactions { get; set; } = true;
    public bool Vrex { get; set; }
    public int CreatureSpecies { get; set; } = 255;
    public int CreatureCount { get; set; } = 12;
    public int EffectsBrightness { get; set; } = 100;
    public int ParticleDensity { get; set; } = 40;
    public int LifeFlags => (ListenAudio ? 1 : 0) | (MusicVisuals ? 2 : 0) | (Creatures ? 4 : 0) |
        (RoomParticles ? 8 : 0) | (DiscoLights ? 16 : 0) | (TracedShadows ? 32 : 0);

    // room.h RoomTheatreLayout, in the same float arithmetic: the rows a metre apart (0.95 at
    // least, four at least) from 0.8 screen widths (2 m at least) to 2; front is the first
    // row, rear the last, middle the row nearest 1.3 widths. The screen's distance from the
    // seat, metres (0 for no width).
    // room.h kRoomHallWidth and RoomTheatreSeat: the hall's rows are laid out for a 5.7 m
    // screen (the default width) whatever the screen's own width; a seat's distance, metres.
    public const float HallWidth = 5.7f;
    public static float SeatDistance(int environment, int seat) => IsHall(environment)
        ? LuxuryFront + LuxuryPitch * (seat is < SeatFront or >= SeatCount ? SeatMiddle : seat)
        : TheatreDistance(HallWidth, seat);

    // room.h kRoomLuxuryFront and kRoomLuxuryPitch: the luxury theatre's first row and the space
    // between its rows, metres. Its room light starts at LuxuryRoomLight when it is picked and
    // the light is still a fresh install's (or off): its lamps are the room.
    public const float LuxuryFront = 4.6f, LuxuryPitch = 1.9f;
    public const int LuxuryRoomLight = 60;

    public static float TheatreDistance(float width, int seat)
    {
        if (!(width > 0) || !float.IsFinite(width)) return 0;
        int s = seat is < SeatFront or >= SeatCount ? SeatMiddle : seat;
        float front = MathF.Max(0.8f * width, 2.0f);
        float rear = MathF.Max(2.0f * width, front + 3 * 0.95f);
        int rows = Math.Max(4, (int)MathF.Round((rear - front) / 1.0f, MidpointRounding.AwayFromZero) + 1);
        if ((rear - front) / (rows - 1) < 0.95f) rows = (int)MathF.Floor((rear - front) / 0.95f + 1e-4f) + 1;
        float pitch = (rear - front) / (rows - 1);
        int row = s == SeatFront ? 0 : s == SeatRear ? rows - 1 : Math.Clamp((int)MathF.Round((1.3f * width - front) / pitch, MidpointRounding.AwayFromZero), 1, rows - 2);
        return front + row * pitch;
    }

    // "#RRGGBB" or "RRGGBB" (any case) -> 0xRRGGBB.
    public static bool TryParseColor(string? text, out int rgb)
    {
        rgb = 0;
        if (string.IsNullOrWhiteSpace(text)) return false;
        string hex = text.Trim();
        if (hex.StartsWith('#')) hex = hex[1..];
        if (hex.Length != 6) return false;
        return int.TryParse(hex, NumberStyles.AllowHexSpecifier, CultureInfo.InvariantCulture, out rgb);
    }

    public static string FormatColor(int rgb) => "#" + (rgb & 0xFFFFFF).ToString("X6", CultureInfo.InvariantCulture);
    public bool AutoDismiss { get; set; } = true;
    // While the game is not the window in front (Ctrl+Esc, Alt+Tab...), VR shows the display it
    // is on (engine --desktop-when-away). Applies at Attach / Play; on for profiles saved before it.
    public bool DesktopWhenAway { get; set; } = true;
    public int RecenterKey { get; set; } = 0xBB;
    public int MenuKey { get; set; } = 0x77;

    public bool Valid() => Version == 1 && Range(Width, 1, 10) && Range(Distance, 1, 8) &&
        Range(Height, -2, 2) && Range(Horizontal, -3, 3) && Range(Strength, 0, 2) &&
        Range(NearDepth, 0, 200) && Range(FarDepth, 0, 200) &&
        (Convergence == null || Range(Convergence.Value, 0, 100)) &&
        ScreenCurve is >= 0 and <= 100 && EdgeFlatten is >= 0 and <= 15 && EdgeStepMin is >= 5 and <= 60 && WidenNear is >= 0 and <= 300 && AmbilightStrength is >= 0 and <= 100 && TryParseColor(WorldColor, out _) && Room is >= 0 and <= 100 &&
        RoomGlass is >= 0 and <= 100 && RoomReflections is >= 0 and <= 100 && RoomLight is >= 0 and <= 100 && TryParseColor(RoomLightColor, out _) &&
        VisualPreset is >= 0 and < 12 && VisualLayers is >= -1 and <= 4095 && MusicReactivity is >= 0 and <= 300 && CreatureSpecies is >= 0 and <= 255 && CreatureCount is >= 0 and <= 24 &&
        EffectsBrightness is >= 0 and <= 200 && ParticleDensity is >= 0 and <= 100 && RoomEnvironment is >= 0 and < EnvironmentCount && RoomSeat is >= SeatFront and < SeatCount &&
        RecenterKey is > 0 and < 255 && MenuKey is > 0 and < 255 && RecenterKey != MenuKey && Gpus.ValidId(DepthGpu);
    private static bool Range(double value, double min, double max) => double.IsFinite(value) && value >= min && value <= max;
    public string Control(uint recenter, uint menu, bool stop) => FormattableString.Invariant(
        $"VRX 23 {Width:F3} {Distance:F3} {Height:F3} {Horizontal:F3} {Strength:F3} {(Follow ? 1 : 0)} {(Stereo ? 1 : 0)} {(AutoDismiss ? 1 : 0)} {RecenterKey} {MenuKey} {recenter} {menu} {(stop ? 1 : 0)} {(ForegroundRefinement ? 1 : 0)} {(MatchFrameToDepth ? 1 : 0)} {(FastDepthModel ? 1 : 0)} {(SteadyDepth ? 1 : 0)} {(FuseModels ? 1 : 0)} {(DelayToDepth && !MatchFrameToDepth ? 1 : 0)} {(SubpixelWarp ? 1 : 0)} {ScreenCurve} {(Ambilight ? 1 : 0)} {AmbilightStrength} {(TryParseColor(WorldColor, out int world) ? world : 0)} {(RoomEnvironment == EnvironmentNone ? 0 : Room)} {RoomGlass} {RoomReflections} {RoomLight} {(TryParseColor(RoomLightColor, out int light) ? light : 0xFFB46B)} {EdgeFlatten} {(EdgeSteps ? 1 : 0)} {EdgeStepMin} {WidenNear} {(ThinParts ? 1 : 0)} {(SharpenEdges ? 1 : 0)} {(ShowDepthMap ? 1 : 0)} {(BackLayer ? 1 : 0)} {EngineEnvironment(RoomEnvironment)} {RoomSeat} {LifeFlags} {VisualPreset} {CreatureSpecies} {CreatureCount} {EffectsBrightness} {ParticleDensity} {EffectiveVisualLayers} {MusicReactivity} {(BeamReactions ? 1 : 0)} {(Vrex ? 1 : 0)} {NearDepth} {FarDepth} {Convergence ?? -1:0.#} {(ShowConvergence ? 1 : 0)}\n");
}

public sealed class ProfileStore(string root)
{
    public string Root { get; } = root;
    // Settings a game with no profile starts from ("Make base settings"). The game's
    // own path and window are never part of it.
    public string BaseFile => Path.Combine(Root, "base-settings.json");
    public bool HasBase => File.Exists(BaseFile);
    public void SaveBase(Profile profile)
    {
        if (!profile.Valid()) throw new InvalidDataException(Loc.Get("ErrorSettingsInvalid"));
        var copy = JsonSerializer.Deserialize<Profile>(JsonSerializer.Serialize(profile))!;
        copy.ExecutablePath = "";
        copy.PreferredWindowTitle = "";
        AtomicWrite(BaseFile, JsonSerializer.Serialize(copy, new JsonSerializerOptions { WriteIndented = true }));
    }
    // The saved base, or VRX's own defaults if there is none (or it is unreadable).
    public Profile BaseSettings()
    {
        try
        {
            if (File.Exists(BaseFile))
            {
                var saved = JsonSerializer.Deserialize<Profile>(File.ReadAllText(BaseFile));
                if (saved != null)
                {
                    saved.ExecutablePath = "";
                    saved.PreferredWindowTitle = "";
                    saved.DepthGpu ??= Gpus.Same;
                    saved.WorldColor ??= "#000000";
                    saved.RoomLightColor ??= Profile.DefaultRoomLightColor;
                    if (saved.Valid()) return saved;
                }
            }
        }
        catch (Exception ex) when (ex is IOException or JsonException) { }
        return Profile.NewInstallDefaults();
    }
    // App-wide settings (auto-attach), not per game.
    public string AppSettingsFile => Path.Combine(Root, "app-settings.json");

    // The saved app settings, or the defaults when the file is missing or unreadable.
    // Out-of-range seconds are clamped.
    // A mode that is missing (a file from before the modes, or no file) is resolved here:
    // Expert for anyone who has used VRX before, Easy for a new install.
    public AppSettings LoadAppSettings()
    {
        AppSettings loaded;
        try
        {
            loaded = File.Exists(AppSettingsFile) ? JsonSerializer.Deserialize<AppSettings>(File.ReadAllText(AppSettingsFile)) ?? new AppSettings() : new AppSettings();
            loaded.UiLanguage = Loc.ValidLanguage(loaded.UiLanguage);
            loaded.BrowserAudioOutput = FloatingBrowserRuntime.ParseAudioBackend(loaded.BrowserAudioOutput).ToString();
            loaded.UbuntuAudioOutput = FloatingBrowserRuntime.ParseAudioBackend(loaded.UbuntuAudioOutput).ToString();
            loaded.BrowserVolume = Math.Clamp(loaded.BrowserVolume, 0, 100);
            loaded.UbuntuVolume = Math.Clamp(loaded.UbuntuVolume, 0, 100);
            loaded.FloatingTheme = Math.Clamp(loaded.FloatingTheme, 0, Appearance.Themes.Length - 1);
            loaded.DesktopTheme = Math.Clamp(loaded.DesktopTheme, 0, Appearance.Themes.Length - 1);
            loaded.FloatingOpacity = Math.Clamp(loaded.FloatingOpacity, 0, 100);
            loaded.AutoAttachSeconds = AppSettings.ClampSeconds(loaded.AutoAttachSeconds);
            loaded.ExpertWindow = AppSettings.ValidBounds(loaded.ExpertWindow);
            loaded.EasyWindow = AppSettings.ValidPosition(loaded.EasyWindow);
            loaded.ChooserWindow = AppSettings.ValidSize(loaded.ChooserWindow);
        }
        catch (Exception ex) when (ex is IOException or JsonException or UnauthorizedAccessException or NotSupportedException)
        {
            System.Diagnostics.Debug.WriteLine($"[AppSettings] could not read {AppSettingsFile}: {ex.Message}; using defaults");
            loaded = new AppSettings();
        }
        if (!AppSettings.ValidMode(loaded.Mode))
        {
            bool existing = ExistingUser();
            System.Diagnostics.Debug.WriteLine($"[AppSettings] mode '{loaded.Mode}' not set; existing user {existing}");
            loaded.Mode = existing ? AppSettings.ExpertMode : AppSettings.EasyMode;
        }
        return loaded;
    }

    // True when VRX has been used here before: app settings, a saved game, base settings
    // or a last-used game already exist. Such users start in Expert, so nothing they are
    // used to disappears.
    public bool ExistingUser()
    {
        try
        {
            return File.Exists(AppSettingsFile) || SavedProfileFiles().Count > 0 || HasBase || File.Exists(Path.Combine(Root, "last-game.txt"));
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            System.Diagnostics.Debug.WriteLine($"[AppSettings] could not check for earlier use: {ex.Message}; assuming an existing user");
            return true;
        }
    }

    public void SaveAppSettings(AppSettings settings)
    {
        ArgumentNullException.ThrowIfNull(settings);
        var copy = new AppSettings
        {
            AutoAttach = settings.AutoAttach,
            MotionControllers = settings.MotionControllers,
            BrowserSpatialAudio = settings.BrowserSpatialAudio,
            BrowserAudioOutput = FloatingBrowserRuntime.ParseAudioBackend(settings.BrowserAudioOutput).ToString(),
            BrowserVolume = Math.Clamp(settings.BrowserVolume, 0, 100),
            UbuntuSpatialAudio = settings.UbuntuSpatialAudio,
            UbuntuAudioOutput = FloatingBrowserRuntime.ParseAudioBackend(settings.UbuntuAudioOutput).ToString(),
            UbuntuVolume = Math.Clamp(settings.UbuntuVolume, 0, 100),
            UiLanguage = Loc.ValidLanguage(settings.UiLanguage),
            FloatingTheme = Math.Clamp(settings.FloatingTheme, 0, Appearance.Themes.Length - 1),
            DesktopTheme = Math.Clamp(settings.DesktopTheme, 0, Appearance.Themes.Length - 1),
            FloatingOpacity = Math.Clamp(settings.FloatingOpacity, 0, 100),
            FloatingAntialiasing = settings.FloatingAntialiasing,
            AutoAttachSeconds = AppSettings.ClampSeconds(settings.AutoAttachSeconds),
            Mode = AppSettings.ValidMode(settings.Mode) ? settings.Mode : null,
            Sections = settings.Sections == null ? null : new Dictionary<string, bool>(settings.Sections, StringComparer.Ordinal),
            ExpertWindow = AppSettings.ValidBounds(settings.ExpertWindow),
            EasyWindow = AppSettings.ValidPosition(settings.EasyWindow),
            ChooserWindow = AppSettings.ValidSize(settings.ChooserWindow),
        };
        AtomicWrite(AppSettingsFile, JsonSerializer.Serialize(copy, new JsonSerializerOptions { WriteIndented = true }));
    }

    // True when this executable has its own saved settings (the game has been set up).
    public bool HasProfile(string executable)
    {
        if (string.IsNullOrWhiteSpace(executable)) return false;
        return File.Exists(FileFor(executable));
    }

    // Every game that has its own saved settings.
    public IReadOnlyList<string> SavedProfileFiles()
    {
        string folder = Path.Combine(Root, "profiles");
        return Directory.Exists(folder) ? Directory.GetFiles(folder, "*.json") : [];
    }

    // "Apply to all": every saved game takes these settings, keeping its own path and
    // window. A file that cannot be read, or does not belong to the game it names, is
    // left exactly as it was and counted in `skipped`; one that cannot be written
    // (read-only, locked by another program) is counted in `failed`, and the rest
    // still go ahead. Games not set up yet are not touched: they still start from the
    // base settings.
    public int ApplyToAll(Profile settings, out int skipped, out int failed)
    {
        ArgumentNullException.ThrowIfNull(settings);
        skipped = 0;
        failed = 0;
        if (!settings.Valid()) throw new InvalidDataException(Loc.Get("ErrorSettingsInvalid"));

        int applied = 0;
        foreach (string file in SavedProfileFiles())
        {
            Profile? saved;
            try
            {
                saved = JsonSerializer.Deserialize<Profile>(File.ReadAllText(file));
                if (saved == null || string.IsNullOrWhiteSpace(saved.ExecutablePath) ||
                    !string.Equals(Path.GetFullPath(FileFor(saved.ExecutablePath)), Path.GetFullPath(file), StringComparison.OrdinalIgnoreCase))
                {
                    skipped++;
                    continue;
                }
            }
            catch (Exception ex) when (ex is IOException or JsonException or UnauthorizedAccessException or ArgumentException or NotSupportedException)
            {
                skipped++;
                continue;
            }
            try
            {
                var copy = JsonSerializer.Deserialize<Profile>(JsonSerializer.Serialize(settings))!;
                copy.ExecutablePath = saved.ExecutablePath;
                copy.PreferredWindowTitle = saved.PreferredWindowTitle;
                Save(copy);
                applied++;
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException) { failed++; }
        }
        return applied;
    }

    public string FileFor(string executable) => Path.Combine(Root, "profiles",
        Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(Path.GetFullPath(executable).ToUpperInvariant()))) + ".json");
    public Profile Load(string executable)
    {
        string file = FileFor(executable);
        if (!File.Exists(file))
        {
            var start = BaseSettings();
            start.ExecutablePath = executable;
            return start;
        }
        var profile = JsonSerializer.Deserialize<Profile>(File.ReadAllText(file));
        if (profile != null)
        {
            profile.DepthGpu ??= Gpus.Same;
            profile.WorldColor ??= "#000000";
            profile.RoomLightColor ??= Profile.DefaultRoomLightColor;
            // Earlier xgpu builds stored a checkbox; it meant "any other GPU".
            if (profile.DepthOnSecondGpu && profile.DepthGpu == Gpus.Same) profile.DepthGpu = Gpus.Auto;
            profile.DepthOnSecondGpu = false;
        }
        if (profile == null || !profile.Valid() || !string.Equals(profile.ExecutablePath, executable, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException(Loc.Get("ErrorProfileInvalid"));
        return profile;
    }
    public void Save(Profile profile)
    {
        if (!profile.Valid()) throw new InvalidDataException(Loc.Get("ErrorSettingsInvalid"));
        AtomicWrite(FileFor(profile.ExecutablePath), JsonSerializer.Serialize(profile, new JsonSerializerOptions { WriteIndented = true }));
    }
    public static void AtomicWrite(string path, string text)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        string temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            File.WriteAllText(temp, text, new UTF8Encoding(false));
            ReplaceWithRetry(temp, path);
        }
        finally { if (File.Exists(temp)) File.Delete(temp); }
    }

    // Replacing a file that was written a moment ago can fail briefly while another program
    // (a virus scanner, the search indexer) still has it open: try a few times. A read-only
    // file fails at once - that is not going to change.
    private static void ReplaceWithRetry(string temp, string path)
    {
        const int attempts = 5;
        for (int attempt = 1; ; attempt++)
        {
            try
            {
                File.Move(temp, path, true);
                return;
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                bool readOnly = File.Exists(path) && File.GetAttributes(path).HasFlag(FileAttributes.ReadOnly);
                if (readOnly || attempt >= attempts) throw;
                System.Diagnostics.Debug.WriteLine($"[ProfileStore] replacing {path} failed ({ex.Message}); retry {attempt}");
                Thread.Sleep(25 * attempt);
            }
        }
    }
}
