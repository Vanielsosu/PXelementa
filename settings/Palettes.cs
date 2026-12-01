/*
 * PXelementa Settings - built-in palette data (generated from src/palette.c).
 */
using System.Collections.Generic;

namespace PXelementa.Settings;

public sealed record PaletteInfo(string Name, string[] Colors);

public static class Palettes
{
    public static readonly PaletteInfo[] Builtin =
    {
        new("PICO-8", new[]
        {
            "#000000", "#1D2B53", "#7E2553", "#008751",
            "#AB5236", "#5F574F", "#C2C3C7", "#FFF1E8",
            "#FF004D", "#FFA300", "#FFEC27", "#00E436",
            "#29ADFF", "#83769C", "#FF77A8", "#FFCCAA",
        }),
        new("Sweetie 16", new[]
        {
            "#1A1C2C", "#5D275D", "#B13E53", "#EF7D57",
            "#FFCD75", "#A7F070", "#38B764", "#257179",
            "#29366F", "#3B5DC9", "#41A6F6", "#73EFF7",
            "#F4F4F4", "#94B0C2", "#566C86", "#333C57",
        }),
        new("DawnBringer 24", new[]
        {
            "#000000", "#222034", "#45283C", "#663931",
            "#8F563B", "#DF7126", "#D9A066", "#EEC39A",
            "#FBF236", "#99E550", "#6ABE30", "#37946E",
            "#4B692F", "#524B24", "#323C39", "#3F3F74",
            "#306082", "#5B6EE1", "#639BFF", "#5FCDE4",
            "#CBDBFC", "#FFFFFF", "#9BADB7", "#847E87",
        }),
        new("DawnBringer 16", new[]
        {
            "#140C1C", "#442434", "#30346D", "#4E4A4E",
            "#854C30", "#346524", "#D04648", "#757161",
            "#597DCE", "#D27D2C", "#8595A1", "#6DAA2C",
            "#D2AA99", "#6DC2CA", "#DAD45E", "#DEEED6",
        }),
        new("Endesga 16", new[]
        {
            "#E4A672", "#B86F50", "#743F39", "#3F2832",
            "#9E2835", "#E53B44", "#FB922B", "#FFE762",
            "#63C64D", "#327345", "#193D3F", "#4F6781",
            "#AFBFD2", "#FFFFFF", "#2CE8F4", "#0484D1",
        }),
        new("AAP-16", new[]
        {
            "#070708", "#332222", "#774433", "#CC8855",
            "#993311", "#DD7711", "#FFDD55", "#FFFF33",
            "#55AA44", "#115522", "#44EEBB", "#3388DD",
            "#5544AA", "#555577", "#AABBBB", "#FFFFFF",
        }),
        new("Vinik24", new[]
        {
            "#000000", "#6F6776", "#9A9A97", "#C5CCB8",
            "#8B5580", "#C38890", "#A593A5", "#666092",
            "#9A4F50", "#C28D75", "#7CA1C0", "#416AA3",
            "#8D6268", "#BE955C", "#68ACA9", "#387080",
            "#6E6962", "#93A167", "#6EAA78", "#557064",
            "#9D9F7F", "#7E9E99", "#5D6872", "#433455",
        }),
        new("Nyx8", new[]
        {
            "#08141E", "#0F2A3F", "#20394F", "#F6D6BD",
            "#C3A38A", "#997577", "#816271", "#4E495F",
        }),
        new("SLSO8", new[]
        {
            "#0D2B45", "#203C56", "#544E68", "#8D697A",
            "#D08159", "#FFAA5E", "#FFD4A3", "#FFECD6",
        }),
        new("Arne 16", new[]
        {
            "#000000", "#493C2B", "#BE2633", "#E06F8B",
            "#9D9D9D", "#A46422", "#EB8931", "#F7E26B",
            "#FFFFFF", "#1B2632", "#2F484E", "#44891A",
            "#A3CE27", "#005784", "#31A2F2", "#B2DCEF",
        }),
        new("Steam Lords", new[]
        {
            "#213B25", "#3A604A", "#4F7754", "#A19F7C",
            "#77744F", "#775C4F", "#603B3A", "#3B2137",
            "#170E19", "#2F213B", "#433A60", "#4F5277",
            "#65738C", "#7C94A1", "#A0B9BA", "#C0D1CC",
        }),
        new("Nanner 16", new[]
        {
            "#7ACCCC", "#627DB3", "#554080", "#592858",
            "#804055", "#B37D62", "#CCC97A", "#70B362",
            "#40806A", "#274457", "#CCCCCC", "#999491",
            "#665C5F", "#332B33", "#804E46", "#4D2A2A",
        }),
        new("Borkfest", new[]
        {
            "#DFD785", "#EBC275", "#F39949", "#FF7831",
            "#CA5A2E", "#963C3C", "#3A2802", "#202215",
        }),
        new("PXelementa 30", new[]
        {
            "#0B0B10", "#171720", "#262633", "#3B3B4D",
            "#5C5C73", "#8B8BA3", "#C7C7D6", "#F2F2F8",
            "#7A1F28", "#C33C3C", "#FF6B4A", "#FFB347",
            "#FFD23F", "#FFE98A", "#1F6F3F", "#3FA34D",
            "#7BD389", "#B8F2B0", "#155E63", "#2A9D8F",
            "#5EC9C3", "#1D3557", "#2F5D9E", "#4F8FF7",
            "#9BC4FF", "#3A1F5C", "#7B3FA0", "#C77DFF",
            "#D94F8A", "#FF9EC4",
        }),
        new("Sunset 20", new[]
        {
            "#2B1B3D", "#3D2454", "#5C2A5E", "#8C2F5E",
            "#C1335C", "#E64A53", "#F26A4B", "#F78C3E",
            "#FBB13C", "#FFD65A", "#FFE9A8", "#FFF4D6",
            "#7A3B4B", "#5A2E42", "#3E2233", "#A85A3C",
            "#D98B5A", "#8C6A4A", "#5C4A38", "#2E2A2A",
        }),
        new("Ocean 20", new[]
        {
            "#04121F", "#062338", "#0A3550", "#0E4A6B",
            "#136187", "#1B7FA6", "#2AA3C4", "#47C4D9",
            "#7BE3E8", "#B8F5EF", "#062A2A", "#0B4040",
            "#135C52", "#1E7A63", "#3AA07A", "#6FC79A",
            "#A9E5BE", "#0D1B2A", "#14283D", "#203A4E",
        }),
        new("Forest 24", new[]
        {
            "#0B1A0F", "#132A17", "#1D3D20", "#2A522A",
            "#3A6B34", "#4F8A3F", "#6FAA4B", "#98C95B",
            "#C2E36B", "#E8F5A3", "#2B1D10", "#3D2A18",
            "#543A22", "#6E4C2C", "#8A6238", "#A87C48",
            "#C49A5E", "#5A4630", "#3E3022", "#241A12",
            "#0F241D", "#174036", "#215A48", "#2E7A5E",
        }),
    };

    public static PaletteInfo? Find(string name) =>
        System.Array.Find(Builtin, p => p.Name == name);
}
