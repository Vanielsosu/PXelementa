using System;
using System.Collections.Generic;
using System.Linq;

namespace PXelementa.Settings;

public sealed class CustomPalette
{
    public string Name { get; set; } = "";
    public List<string> Colors { get; } = new();

    public CustomPalette Copy()
    {
        var copy = new CustomPalette { Name = Name };
        copy.Colors.AddRange(Colors);
        return copy;
    }
}

/// <summary>
/// Flat encoding shared with the editor: Name=#RRGGBB,#RRGGBB;Name2=...
/// </summary>
public static class CustomPaletteCodec
{
    public const int MaxPalettes = 6;
    public const int MaxEncodedLength = 2048;

    public static List<CustomPalette> Parse(string? encoded)
    {
        var result = new List<CustomPalette>();
        if (string.IsNullOrWhiteSpace(encoded))
            return result;

        foreach (string chunk in encoded.Split(';', StringSplitOptions.RemoveEmptyEntries))
        {
            int equals = chunk.IndexOf('=');
            if (equals <= 0 || equals == chunk.Length - 1)
                continue;
            string name = chunk[..equals].Trim();
            if (!IsValidName(name))
                continue;
            var palette = new CustomPalette { Name = name };
            foreach (string color in chunk[(equals + 1)..].Split(',', StringSplitOptions.RemoveEmptyEntries))
            {
                string value = color.Trim();
                if (IsHex(value))
                    palette.Colors.Add(value.ToUpperInvariant());
            }
            if (palette.Colors.Count >= 2 && palette.Colors.Count <= 30)
                result.Add(palette);
        }
        return result;
    }

    public static string Encode(IEnumerable<CustomPalette> palettes)
    {
        var chunks = new List<string>();
        foreach (CustomPalette palette in palettes)
        {
            if (!IsValidName(palette.Name) || palette.Colors.Count < 2 ||
                palette.Colors.Count > 30)
                continue;
            chunks.Add(palette.Name + "=" + string.Join(",", palette.Colors));
        }
        return string.Join(";", chunks);
    }

    public static bool IsValidName(string name)
    {
        if (string.IsNullOrWhiteSpace(name) || name.Length > 31)
            return false;
        foreach (char c in name)
        {
            if (c is '=' or ',' or ';' or '"' or '\\')
                return false;
        }
        return true;
    }

    public static bool IsHex(string? value)
    {
        if (string.IsNullOrEmpty(value) || value.Length != 7 || value[0] != '#')
            return false;
        return Enumerable.Range(1, 6).All(i => Uri.IsHexDigit(value[i]));
    }
}
