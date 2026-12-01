using System;
using Gtk;

namespace PXelementa.Settings;

public static class Program
{
    private const string ThemeCss =
        "window, window.background { background-color: #17171c; color: #e6e6ec; }\n" +
        "headerbar { background-image: none; background-color: #212128;" +
        " border-bottom: 1px solid #0d0d11; box-shadow: none; min-height: 46px; }\n" +
        "headerbar button { background-image: none; background-color: transparent;" +
        " border: 1px solid transparent; box-shadow: none; color: #d5d5e0; padding: 4px 9px; }\n" +
        "headerbar button:hover { background-color: #2f2f3a; border-color: #3c3c4a; }\n" +
        "label { color: #d8d8e2; }\n" +
        "separator { background-color: #2c2c36; min-height: 1px; }\n" +
        "entry, spinbutton { background-color: #26262f; color: #e8e8ef;" +
        " border: 1px solid #33333f; }\n" +
        "button { background-image: none; background-color: #26262f;" +
        " border: 1px solid #3a3a48; color: #e8e8ef; box-shadow: none;" +
        " text-shadow: none; padding: 5px 12px; border-radius: 4px; }\n" +
        "button:hover { background-color: #33333f; }\n" +
        "combobox button { background-color: #26262f; border: 1px solid #33333f;" +
        " color: #e8e8ef; }\n" +
        "checkbutton { color: #d8d8e2; }\n" +
        "notebook { background-color: #17171c; }\n" +
        "notebook > header { background-color: #1b1b21; border: none; }\n" +
        "notebook > header > tabs > tab { background-color: #1b1b21;" +
        " color: #b9b9c9; padding: 7px 20px; border-radius: 0; border: none;" +
        " box-shadow: none; }\n" +
        "notebook > header > tabs > tab:hover { background-color: #26262f; color: #f0f0f6; }\n" +
        "notebook > header > tabs > tab:checked { background-color: #17171c;" +
        " color: #f2d28a; box-shadow: inset 0 -2px #c69a3d; }\n" +
        "notebook > stack { background-color: #17171c; }\n";

    private static void ApplyTheme()
    {
        var provider = new CssProvider();
        provider.LoadFromData(ThemeCss);
        StyleContext.AddProviderForScreen(Gdk.Screen.Default, provider, 800);
    }

    public static int Main(string[] args)
    {
        Application.Init();
        ApplyTheme();

        AppConfig config;
        try
        {
            config = AppConfig.Load();
        }
        catch (Exception exception)
        {
            using var dialog = new MessageDialog(
                null,
                DialogFlags.Modal,
                MessageType.Error,
                ButtonsType.Ok,
                "Could not load settings:\n" + exception.Message);
            dialog.Run();
            return 1;
        }

        var window = new SettingsWindow(config);
        window.ShowAll();
        Application.Run();
        return 0;
    }
}
