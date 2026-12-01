using System;
using System.IO;
using System.Linq;
using System.Text.Encodings.Web;
using System.Text.Json;

namespace PXelementa.Settings;

/// <summary>
/// Mirrors include/pf_config.h in the C editor. Both programs read and write
/// the same small JSON document, so every field name and default here must
/// stay in sync with src/config.c.
/// </summary>
public sealed class AppConfig
{
    public static readonly int[] CanvasSizes = { 16, 32, 64 };

    public int DefaultGrid { get; set; } = 32;
    public int DefaultBrush { get; set; } = 1;
    public int Zoom { get; set; } = 8;
    public bool ShowGrid { get; set; } = true;
    public string PaletteBook { get; set; } = "PICO-8";
    public string Language { get; set; } = "en";
    public string Hotkeys { get; set; } = HotkeyCatalog.Defaults;
    public string CustomPalettes { get; set; } = string.Empty;
    public string CheckerLight { get; set; } = "#3A3A40";
    public string CheckerDark { get; set; } = "#242429";
    public int WindowWidth { get; set; } = 1180;
    public int WindowHeight { get; set; } = 760;

    public static string ConfigDir
    {
        get
        {
            string? overridePath = Environment.GetEnvironmentVariable("PXELEMENTA_CONFIG");
            if (!string.IsNullOrWhiteSpace(overridePath))
            {
                string? parent = Path.GetDirectoryName(Path.GetFullPath(overridePath));
                return string.IsNullOrEmpty(parent) ? "." : parent;
            }

            string? xdg = Environment.GetEnvironmentVariable("XDG_CONFIG_HOME");
            if (!string.IsNullOrWhiteSpace(xdg))
                return Path.Combine(xdg, "pxelem");

            string home = Environment.GetEnvironmentVariable("HOME")
                          ?? Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
            if (!string.IsNullOrWhiteSpace(home))
                return Path.Combine(home, ".config", "pxelem");

            return Path.Combine(".", ".pxelem");
        }
    }

    public static string OutputDir
    {
        get
        {
            string? overridePath = Environment.GetEnvironmentVariable("PXELEMENTA_OUTPUT_DIR");
            if (!string.IsNullOrWhiteSpace(overridePath))
                return Path.GetFullPath(overridePath);
            if (!string.IsNullOrWhiteSpace(Environment.GetEnvironmentVariable("PXELEMENTA_CONFIG")))
            {
                // Sandbox/test runs keep their exports next to their config.
                string? parent = Path.GetDirectoryName(Path.GetFullPath(
                    Environment.GetEnvironmentVariable("PXELEMENTA_CONFIG")!));
                if (!string.IsNullOrEmpty(parent))
                    return Path.Combine(parent, "output");
            }
            string home = Environment.GetEnvironmentVariable("HOME")
                          ?? Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
            return Path.Combine(home, "Documents", "pxelem");
        }
    }

    public static string ConfigPath
    {
        get
        {
            string? overridePath = Environment.GetEnvironmentVariable("PXELEMENTA_CONFIG");
            if (!string.IsNullOrWhiteSpace(overridePath))
                return Path.GetFullPath(overridePath);
            return Path.Combine(ConfigDir, "settings.json");
        }
    }

    public static AppConfig Load()
    {
        var config = new AppConfig();
        string path = ConfigPath;
        if (!File.Exists(path))
        {
            config.Clamp();
            return config;
        }

        try
        {
            using JsonDocument doc = JsonDocument.Parse(File.ReadAllText(path));
            if (doc.RootElement.ValueKind != JsonValueKind.Object)
            {
                config.Clamp();
                return config;
            }

            foreach (JsonProperty property in doc.RootElement.EnumerateObject())
            {
                JsonElement value = property.Value;
                switch (property.Name)
                {
                    case "default_grid":
                        if (value.TryGetInt32(out int grid)) config.DefaultGrid = grid;
                        break;
                    case "default_brush":
                        if (value.TryGetInt32(out int brush)) config.DefaultBrush = brush;
                        break;
                    case "zoom":
                        if (value.TryGetInt32(out int zoom)) config.Zoom = zoom;
                        break;
                    case "show_grid":
                        if (value.ValueKind == JsonValueKind.True) config.ShowGrid = true;
                        else if (value.ValueKind == JsonValueKind.False) config.ShowGrid = false;
                        break;
                    case "palette_book":
                        if (value.ValueKind == JsonValueKind.String)
                            config.PaletteBook = value.GetString() ?? config.PaletteBook;
                        break;
                    case "checker_light":
                        if (value.ValueKind == JsonValueKind.String)
                            config.CheckerLight = value.GetString() ?? config.CheckerLight;
                        break;
                    case "checker_dark":
                        if (value.ValueKind == JsonValueKind.String)
                            config.CheckerDark = value.GetString() ?? config.CheckerDark;
                        break;
                    case "window_width":
                        if (value.TryGetInt32(out int width)) config.WindowWidth = width;
                        break;
                    case "window_height":
                        if (value.TryGetInt32(out int height)) config.WindowHeight = height;
                        break;
                    case "language":
                        if (value.ValueKind == JsonValueKind.String)
                            config.Language = value.GetString() ?? config.Language;
                        break;
                    case "custom_palettes":
                        if (value.ValueKind == JsonValueKind.String)
                            config.CustomPalettes = value.GetString() ?? config.CustomPalettes;
                        break;
                    case "hotkeys":
                        if (value.ValueKind == JsonValueKind.String)
                            config.Hotkeys = value.GetString() ?? config.Hotkeys;
                        break;
                }
            }
        }
        catch (Exception)
        {
            // A damaged settings file must never stop the settings window.
            // The editor behaves the same way: keep the defaults.
        }

        config.Clamp();
        return config;
    }

    public void Save()
    {
        Clamp();
        Directory.CreateDirectory(ConfigDir);

        string path = ConfigPath;
        string temp = path + ".tmp";
        string json = JsonSerializer.Serialize(new
        {
            default_grid = DefaultGrid,
            default_brush = DefaultBrush,
            zoom = Zoom,
            show_grid = ShowGrid,
            palette_book = PaletteBook,
            checker_light = CheckerLight,
            checker_dark = CheckerDark,
            window_width = WindowWidth,
            window_height = WindowHeight,
            language = Language,
            custom_palettes = CustomPalettes,
            hotkeys = Hotkeys,
        }, new JsonSerializerOptions
        {
            WriteIndented = true,
            Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping,
        });

        File.WriteAllText(temp, json + "\n");
        File.Move(temp, path, true);
    }

    public void Clamp()
    {
        DefaultGrid = NormaliseGrid(DefaultGrid);
        DefaultBrush = Math.Clamp(DefaultBrush, 1, 8);
        Zoom = Math.Clamp(Zoom, 1, 32);
        if (Palettes.Find(PaletteBook) is null &&
            !CustomPaletteCodec.Parse(CustomPalettes).Exists(p => p.Name == PaletteBook))
            PaletteBook = Palettes.Builtin[0].Name;
        if (Array.IndexOf(I18n.Codes, Language) < 0)
            Language = "en";
        if (CustomPalettes.Length > 2047)
            CustomPalettes = CustomPalettes[..2047];
        if (Hotkeys.Length > 1023)
            Hotkeys = Hotkeys[..1023];
        CheckerLight = IsHexColour(CheckerLight) ? CheckerLight.ToUpperInvariant() : "#3A3A40";
        CheckerDark = IsHexColour(CheckerDark) ? CheckerDark.ToUpperInvariant() : "#242429";
        WindowWidth = Math.Clamp(WindowWidth, 800, 3840);
        WindowHeight = Math.Clamp(WindowHeight, 560, 2160);
    }

    public static bool IsHexColour(string? value)
    {
        if (string.IsNullOrEmpty(value) || value.Length != 7 || value[0] != '#')
            return false;
        for (int i = 1; i < 7; i++)
        {
            if (!Uri.IsHexDigit(value[i]))
                return false;
        }
        return true;
    }

    private static int NormaliseGrid(int value)
    {
        int best = CanvasSizes[0];
        int bestDistance = Math.Abs(value - best);
        foreach (int size in CanvasSizes)
        {
            int distance = Math.Abs(value - size);
            if (distance < bestDistance)
            {
                best = size;
                bestDistance = distance;
            }
        }
        return best;
    }
}
