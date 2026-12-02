using System;
using System.Collections.Generic;
using System.Linq;

namespace PXelementa.Settings;

/// <summary>Mirrors include/pf_hotkeys.h.</summary>
public sealed record HotkeyDef(string Action, string Label, string DefaultAccel);

public static class HotkeyCatalog
{
    public static readonly HotkeyDef[] All =
    {
        new("new", "New project", "Ctrl+N"),
        new("open", "Open project", "Ctrl+O"),
        new("save", "Save", "Ctrl+S"),
        new("save-as", "Save as", "Ctrl+Shift+S"),
        new("export", "Export PNG", "Ctrl+E"),
        new("undo", "Undo", "Ctrl+Z"),
        new("redo", "Redo", "Ctrl+Shift+Z"),
        new("zoom-in", "Zoom in", "Ctrl+plus"),
        new("zoom-out", "Zoom out", "Ctrl+minus"),
        new("select-all", "Select all", "Ctrl+A"),
        new("select-none", "Cancel selection", "Ctrl+Shift+A"),
        new("fill-selection", "Fill selection", "Ctrl+BackSpace"),
        new("crop", "Crop to selection", "Ctrl+Shift+X"),
        new("noise", "Generate noise", "Ctrl+Shift+N"),
        new("settings", "Settings", "Ctrl+comma"),
        new("close-tab", "Close tab", "Ctrl+W"),
        new("quit", "Quit", "Ctrl+Q"),
    };

    private static readonly HashSet<string> Modifiers = new(StringComparer.OrdinalIgnoreCase)
    {
        "ctrl", "control", "primary", "shift", "alt", "super",
    };

    private static readonly HashSet<string> KeyNames = new(StringComparer.OrdinalIgnoreCase)
    {
        "backspace", "delete", "insert", "home", "end", "page_up", "page_down",
        "up", "down", "left", "right", "space", "return", "escape", "tab",
        "plus", "minus", "equal", "comma", "period", "slash", "backslash",
        "bracketleft", "bracketright", "apostrophe", "grave", "semicolon",
        "f1", "f2", "f3", "f4", "f5", "f6", "f7", "f8", "f9", "f10", "f11", "f12",
    };

    public static string Defaults => string.Join(";", All.Select(d => $"{d.Action}={d.DefaultAccel}"));

    public static Dictionary<string, string> Parse(string encoded)
    {
        var result = new Dictionary<string, string>(StringComparer.Ordinal);
        foreach (string entry in (encoded ?? "").Split(';', StringSplitOptions.RemoveEmptyEntries))
        {
            int eq = entry.IndexOf('=');
            if (eq <= 0) continue;
            string key = entry[..eq].Trim();
            string value = entry[(eq + 1)..].Trim();
            if (key.Length > 0 && !result.ContainsKey(key))
                result[key] = value;
        }
        return result;
    }

    public static string Encode(IEnumerable<KeyValuePair<string, string>> values) =>
        string.Join(";", values.Where(p => !string.IsNullOrEmpty(p.Value))
                               .Select(p => $"{p.Key}={p.Value.Trim()}"));

    public static bool IsValid(string accel)
    {
        if (string.IsNullOrWhiteSpace(accel))
            return false;
        string[] tokens = accel.Split('+', StringSplitOptions.None);
        bool hasModifier = false;
        bool hasKey = false;
        foreach (string raw in tokens)
        {
            string token = raw.Trim();
            if (token.Length == 0)
                return false;
            if (Modifiers.Contains(token))
            {
                hasModifier = true;
                continue;
            }
            if (hasKey)
                return false; // only one non-modifier key
            if (token.Length == 1)
            {
                if (!char.IsLetterOrDigit(token[0]))
                    return false;
            }
            else if (!KeyNames.Contains(token))
            {
                return false;
            }
            hasKey = true;
        }
        return hasModifier && hasKey;
    }
}
