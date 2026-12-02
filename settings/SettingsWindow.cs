using System;
using System.Collections.Generic;
using System.IO;
using IOPath = System.IO.Path;
using System.Linq;
using Gdk;
using Gtk;

namespace PXelementa.Settings;

/// <summary>
/// The separate settings window. Every change is written to the same JSON
/// document the C editor reads, and the editor hot-reloads it while running.
/// </summary>
public sealed class SettingsWindow : Gtk.Window
{
    private readonly AppConfig _config;
    private readonly List<CustomPalette> _customPalettes;
    private readonly List<Label> _labels = new();
    private readonly Dictionary<string, Label> _labelByKey = new();
    private readonly List<Button> _buttons = new();
    private readonly Dictionary<string, Button> _buttonByKey = new();

    private ComboBoxText _language = null!;
    private ComboBoxText _paletteBook = null!;
    private DrawingArea _palettePreview = null!;
    private HeaderBar _header = null!;
    private ComboBoxText _customCombo = null!;
    private Entry _customName = null!;
    private FlowBox _customSwatches = null!;
    private ColorButton _customColor = null!;
    private Label _customStatus = null!;
    private DrawingArea _checkerPreview = null!;
    private CheckButton _gridCheck = null!;
    private List<string> _editingColors = new();
    private int _editingIndex = -1;
    private bool _languageLock;

    private Notebook _notebook = null!;
    private Label _tabGeneral = null!;
    private Label _tabPalettes = null!;
    private Label _tabShortcuts = null!;
    private readonly Dictionary<string, Button> _hotkeyButtons = new();
    private string? _capturingAction;
    private string _capturePrevious = "";
    private Label? _hotkeyStatus;

    public SettingsWindow(AppConfig config) : base(Gtk.WindowType.Toplevel)
    {
        _config = config;
        _customPalettes = CustomPaletteCodec.Parse(config.CustomPalettes);
        I18n.SetLanguage(config.Language);

        Title = "PXelementa Settings";
        SetDefaultSize(660, 760);
        Resizable = false;
        BorderWidth = 0;
        Icon = LoadWindowIcon();

        var header = new HeaderBar
        {
            Title = "PXelementa Settings",
            Subtitle = I18n.Tr("Shared with the editor"),
            ShowCloseButton = true,
        };
        Titlebar = header;
        _header = header;

        _notebook = new Notebook();
        _tabGeneral = new Label(I18n.Tr("General"));
        _tabPalettes = new Label(I18n.Tr("Palettes"));
        _tabShortcuts = new Label(I18n.Tr("Shortcuts"));
        _notebook.AppendPage(BuildGeneralPage(), _tabGeneral);
        _notebook.AppendPage(BuildPalettesPage(), _tabPalettes);
        _notebook.AppendPage(BuildShortcutsPage(), _tabShortcuts);

        var footer = new Box(Orientation.Horizontal, 8) { Margin = 12 };
        var restore = new Button(I18n.Tr("Restore defaults"));
        restore.Clicked += (_, _) => RestoreDefaults();
        RegisterButton("Restore defaults", restore);
        var cancel = new Button(I18n.Tr("Cancel"));
        cancel.Clicked += (_, _) => Close();
        RegisterButton("Cancel", cancel);
        var save = new Button(I18n.Tr("Save"));
        save.CanDefault = true;
        save.Clicked += (_, _) => SaveAndClose();
        RegisterButton("Save", save);
        footer.PackStart(restore, false, false, 0);
        footer.PackEnd(save, false, false, 0);
        footer.PackEnd(cancel, false, false, 0);

        var root = new Box(Orientation.Vertical, 0);
        root.PackStart(_notebook, true, true, 0);
        root.PackStart(new Separator(Orientation.Horizontal), false, false, 0);
        root.PackStart(footer, false, false, 0);
        Add(root);

        LoadCustomCombo();
        ShowAll();
        save.GrabDefault();
        KeyPressEvent += (_, args) =>
        {
            if (args.Event.Key == Gdk.Key.Escape)
            {
                Close();
                args.RetVal = true;
            }
            else if (args.Event.Key is Gdk.Key.s or Gdk.Key.S &&
                     (args.Event.State & Gdk.ModifierType.ControlMask) != 0)
            {
                SaveAndClose();
                args.RetVal = true;
            }
        };
        Destroyed += (_, _) => Application.Quit();
    }

    private static Grid NewPageGrid()
    {
        return new Grid
        {
            ColumnSpacing = 12,
            RowSpacing = 8,
            Margin = 16,
            Hexpand = true,
            Halign = Align.Fill,
        };
    }

    private static Widget WrapPage(Grid grid)
    {
        var scroll = new ScrolledWindow
        {
            HscrollbarPolicy = PolicyType.Never,
            VscrollbarPolicy = PolicyType.Automatic,
        };
        scroll.Add(grid);
        return scroll;
    }

    private Widget BuildGeneralPage()
    {
        var grid = NewPageGrid();
        int row = 0;

        AddLanguageRow(grid, ref row);
        AddSection(grid, ref row, "Canvas defaults");
        AddLabeledRow(grid, ref row, "Default canvas size", BuildGridCombo());
        AddLabeledRow(grid, ref row, "Default brush size (1-8)",
                      BuildSpin(1, 8, _config.DefaultBrush, v => _config.DefaultBrush = v));
        AddLabeledRow(grid, ref row, "Default zoom (1-32)",
                      BuildSpin(1, 32, _config.Zoom, v => _config.Zoom = v));
        _gridCheck = new CheckButton(I18n.Tr("Show pixel grid")) { Active = _config.ShowGrid };
        _gridCheck.Toggled += (_, _) => _config.ShowGrid = _gridCheck.Active;
        AddFullRow(grid, ref row, _gridCheck);

        AddSection(grid, ref row, "Transparency checkerboard");
        AddLabeledRow(grid, ref row, "Light square (#RRGGBB)",
                      BuildCheckerEntry(_config.CheckerLight, true));
        AddLabeledRow(grid, ref row, "Dark square (#RRGGBB)",
                      BuildCheckerEntry(_config.CheckerDark, false));
        _checkerPreview = new DrawingArea { HeightRequest = 28, Hexpand = true };
        _checkerPreview.Drawn += (_, args) => DrawCheckerPreview(args.Cr);
        AddFullRow(grid, ref row, _checkerPreview, register: false);

        AddSection(grid, ref row, "Window");
        AddLabeledRow(grid, ref row, "Default width",
                      BuildSpin(800, 3840, _config.WindowWidth, v => _config.WindowWidth = v));
        AddLabeledRow(grid, ref row, "Default height",
                      BuildSpin(560, 2160, _config.WindowHeight, v => _config.WindowHeight = v));

        AddSection(grid, ref row, "Output folder");
        var output = new Label(AppConfig.OutputDir)
        { Xalign = 0, Wrap = true, Selectable = true };
        AddFullRow(grid, ref row, output, register: false);
        AddFullRow(grid, ref row,
            MakeLabel("PNG and TGA projects are saved here by default.", true),
            register: false);

        var hint = MakeLabel(
            "Changes to palette, checkerboard, zoom and grid apply to the running editor when you save.",
            true);
        hint.MarginTop = 8;
        AddFullRow(grid, ref row, hint, register: false);
        return WrapPage(grid);
    }

    private Widget BuildPalettesPage()
    {
        var grid = NewPageGrid();
        int row = 0;

        AddSection(grid, ref row, "Colour book");
        var bookRow = new Box(Orientation.Horizontal, 8);
        _paletteBook = new ComboBoxText();
        FillPaletteBookCombo(_paletteBook, _config.PaletteBook);
        _paletteBook.Changed += (_, _) => OnPaletteBookChanged();
        bookRow.PackStart(_paletteBook, true, true, 0);
        AddLabeledRow(grid, ref row, "Palette book", bookRow);

        var previewLabel = MakeLabel("Palette preview");
        previewLabel.MarginTop = 4;
        grid.Attach(previewLabel, 0, row, 2, 1);
        row++;
        AddFullRow(grid, ref row, BuildPalettePreview());
        AddFullRow(grid, ref row, MakeLabel("All books use at most 30 shades.", true),
                   register: false);

        AddSection(grid, ref row, "Custom palettes");
        var customBox = new Box(Orientation.Vertical, 8) { MarginTop = 2 };
        _customCombo = new ComboBoxText();
        customBox.PackStart(_customCombo, false, false, 0);
        _customCombo.Changed += (_, _) => OnCustomComboChanged();

        var nameRow = new Box(Orientation.Horizontal, 8);
        nameRow.PackStart(MakeLabel("Name"), false, false, 0);
        _customName = new Entry { Hexpand = true, MaxLength = 31 };
        _customName.Activated += (_, _) => SaveCustomPalette();
        nameRow.PackStart(_customName, true, true, 0);
        customBox.PackStart(nameRow, false, false, 0);

        _customSwatches = new FlowBox
        {
            SelectionMode = SelectionMode.None,
            Homogeneous = true,
            MaxChildrenPerLine = 12,
        };
        customBox.PackStart(_customSwatches, false, false, 0);

        var colorsRow = new Box(Orientation.Horizontal, 8);
        _customColor = new ColorButton { UseAlpha = false, Title = I18n.Tr("Add colour") };
        _customColor.ColorSet += (_, _) => AddCustomColor();
        colorsRow.PackStart(_customColor, false, false, 0);
        colorsRow.PackStart(MakeLabel("Add colour"), false, false, 0);
        customBox.PackStart(colorsRow, false, false, 0);

        var paletteButtons = new Box(Orientation.Horizontal, 8);
        var newButton = new Button(I18n.Tr("New palette"));
        newButton.Clicked += (_, _) => NewCustomPalette();
        RegisterButton("New palette", newButton);
        var saveButton = new Button(I18n.Tr("Save custom palette"));
        saveButton.Clicked += (_, _) => SaveCustomPalette();
        RegisterButton("Save custom palette", saveButton);
        var deleteButton = new Button(I18n.Tr("Delete palette"));
        deleteButton.Clicked += (_, _) => DeleteCustomPalette();
        RegisterButton("Delete palette", deleteButton);
        paletteButtons.PackStart(newButton, true, true, 0);
        paletteButtons.PackStart(saveButton, true, true, 0);
        paletteButtons.PackStart(deleteButton, true, true, 0);
        customBox.PackStart(paletteButtons, false, false, 0);
        _customStatus = new Label(I18n.Tr("Edit an existing custom palette or create a new one."))
        { Xalign = 0, Wrap = true };
        customBox.PackStart(_customStatus, false, false, 0);
        AddFullRow(grid, ref row, customBox, register: false);

        var hint = MakeLabel(
            "Custom palettes are written to the shared settings file when you save.",
            true);
        hint.MarginTop = 8;
        AddFullRow(grid, ref row, hint, register: false);
        return WrapPage(grid);
    }

    private Widget BuildShortcutsPage()
    {
        var grid = NewPageGrid();
        int row = 0;

        AddSection(grid, ref row, "Application shortcuts");
        var parsed = HotkeyCatalog.Parse(_config.Hotkeys);
        foreach (HotkeyDef def in HotkeyCatalog.All)
        {
            string value = parsed.TryGetValue(def.Action, out string? saved) ? saved : def.DefaultAccel;
            var button = new Button(value)
            {
                Hexpand = true,
                Halign = Align.Fill,
            };
            button.Clicked += (_, _) => BeginHotkeyCapture(def, button);
            button.KeyPressEvent += OnHotkeyKeyPress;
            _hotkeyButtons[def.Action] = button;
            AddLabeledRow(grid, ref row, def.Label, button);
        }
        _hotkeyStatus = MakeLabel("Click a shortcut, then press the new key combination.", true);
        AddFullRow(grid, ref row, _hotkeyStatus, register: false);
        AddFullRow(grid, ref row,
            MakeLabel("Tool keys B/E/G/I/S and brush digits 1-8 are fixed.", true),
            register: false);
        return WrapPage(grid);
    }

    private void BeginHotkeyCapture(HotkeyDef def, Button button)
    {
        if (_capturingAction != null && _hotkeyButtons.TryGetValue(_capturingAction, out Button? old))
        {
            old.Label = _capturePrevious;
        }
        _capturingAction = def.Action;
        _capturePrevious = button.Label ?? def.DefaultAccel;
        button.Label = I18n.Tr("Press a key...");
        button.GrabFocus();
        if (_hotkeyStatus != null)
            _hotkeyStatus.Text = string.Format(I18n.Tr("Press a key combination for {0}. Esc cancels."), def.Label);
    }

    private void OnHotkeyKeyPress(object? sender, KeyPressEventArgs args)
    {
        if (_capturingAction == null)
            return;
        uint key = (uint)args.Event.Key;
        Gdk.ModifierType state = args.Event.State;
        bool ctrl = (state & Gdk.ModifierType.ControlMask) != 0;
        bool shift = (state & Gdk.ModifierType.ShiftMask) != 0;
        bool alt = (state & Gdk.ModifierType.Mod1Mask) != 0;
        bool super = (state & Gdk.ModifierType.SuperMask) != 0;

        if (key == 0xff1b && !ctrl && !shift && !alt && !super)
        {
            if (_hotkeyButtons.TryGetValue(_capturingAction, out Button? current))
                current.Label = _capturePrevious;
            _capturingAction = null;
            if (_hotkeyStatus != null)
                _hotkeyStatus.Text = I18n.Tr("Shortcut capture cancelled.");
            args.RetVal = true;
            return;
        }

        // Ignore bare modifier keys.
        if (key >= 0xffe1 && key <= 0xffee)
        {
            args.RetVal = true;
            return;
        }

        if (!ctrl && !shift && !alt && !super)
        {
            if (_hotkeyStatus != null)
                _hotkeyStatus.Text = I18n.Tr("Hold Ctrl, Shift or Alt and press a key.");
            args.RetVal = true;
            return;
        }

        string? token = HotkeyKeyToken(key);
        if (token == null)
        {
            if (_hotkeyStatus != null)
                _hotkeyStatus.Text = I18n.Tr("That key is not supported for shortcuts.");
            args.RetVal = true;
            return;
        }

        var parts = new List<string>();
        if (ctrl) parts.Add("Ctrl");
        if (shift) parts.Add("Shift");
        if (alt) parts.Add("Alt");
        if (super) parts.Add("Super");
        parts.Add(token.Length == 1 ? token.ToUpperInvariant() : token);
        string accel = string.Join("+", parts);
        if (!HotkeyCatalog.IsValid(accel))
        {
            if (_hotkeyStatus != null)
                _hotkeyStatus.Text = string.Format(I18n.Tr("Invalid shortcut: {0}"), accel);
            args.RetVal = true;
            return;
        }
        if (_hotkeyButtons.TryGetValue(_capturingAction, out Button? button))
            button.Label = accel;
        if (_hotkeyStatus != null)
            _hotkeyStatus.Text = string.Format(I18n.Tr("Shortcut set: {0}"), accel);
        _capturingAction = null;
        args.RetVal = true;
    }

    private static string? HotkeyKeyToken(uint key)
    {
        if (key >= 'a' && key <= 'z') return ((char)key).ToString();
        if (key >= 'A' && key <= 'Z') return ((char)char.ToLowerInvariant((char)key)).ToString();
        if (key >= '0' && key <= '9') return ((char)key).ToString();
        return key switch
        {
            0xff08 => "BackSpace",
            0xffff => "Delete",
            0xff50 => "Home",
            0xff57 => "End",
            0xff55 => "Page_Up",
            0xff56 => "Page_Down",
            0xff52 => "Up",
            0xff54 => "Down",
            0xff51 => "Left",
            0xff53 => "Right",
            0xff0d => "Return",
            0xff09 => "Tab",
            0x020 => "space",
            0x02b => "plus",
            0x02d => "minus",
            0x03d => "equal",
            0x02c => "comma",
            0x02e => "period",
            0x02f => "slash",
            0x05c => "backslash",
            0x05b => "bracketleft",
            0x05d => "bracketright",
            0x027 => "apostrophe",
            0x060 => "grave",
            0x03b => "semicolon",
            0xffbe => "f1", 0xffbf => "f2", 0xffc0 => "f3", 0xffc1 => "f4",
            0xffc2 => "f5", 0xffc3 => "f6", 0xffc4 => "f7", 0xffc5 => "f8",
            0xffc6 => "f9", 0xffc7 => "f10", 0xffc8 => "f11", 0xffc9 => "f12",
            _ => null,
        };
    }

    private bool ValidateAndApplyHotkeys()
    {
        var values = new List<KeyValuePair<string, string>>();
        var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (HotkeyDef def in HotkeyCatalog.All)
        {
            if (!_hotkeyButtons.TryGetValue(def.Action, out Button? button))
                continue;
            string text = (button.Label ?? "").Trim();
            if (text.Length == 0)
                continue;
            if (!HotkeyCatalog.IsValid(text))
            {
                ShowError(string.Format(I18n.Tr("Invalid shortcut: {0}"), text));
                return false;
            }
            if (!seen.Add(text))
            {
                ShowError(string.Format(I18n.Tr("Shortcut is used more than once: {0}"), text));
                return false;
            }
            values.Add(new KeyValuePair<string, string>(def.Action, text));
        }
        _config.Hotkeys = HotkeyCatalog.Encode(values);
        return true;
    }

    private void ShowError(string message)
    {
        var dialog = new MessageDialog(this, DialogFlags.Modal, MessageType.Error,
            ButtonsType.Close, message);
        dialog.Title = "PXelementa Settings";
        dialog.Run();
        dialog.Destroy();
    }

    private static Pixbuf? LoadWindowIcon()
    {
        string? overrideDir = Environment.GetEnvironmentVariable("PXELEMENTA_ICONS");
        string[] candidates =
        {
            overrideDir ?? "",
            IOPath.Combine(AppContext.BaseDirectory, "icons"),
            IOPath.Combine(AppContext.BaseDirectory, "..", "icons"),
            "icons",
        };
        foreach (string dir in candidates)
        {
            if (string.IsNullOrWhiteSpace(dir))
                continue;
            string path = IOPath.Combine(dir, "pxelementa-app.png");
            if (System.IO.File.Exists(path))
            {
                try { return new Pixbuf(path); }
                catch { /* keep looking */ }
            }
        }
        return null;
    }

    private Label MakeLabel(string key, bool wrap = false)
    {
        var label = new Label(I18n.Tr(key)) { Xalign = 0, Wrap = wrap };
        _labels.Add(label);
        _labelByKey[key] = label;
        return label;
    }

    private static void SetButtonText(Button button, string text)
    {
        if (button.Child is Label label)
            label.Text = text;
        else
            button.Label = text;
    }

    private void RegisterButton(string key, Button button)
    {
        _buttonByKey[key] = button;
        _buttons.Add(button);
    }

    private void AddLanguageRow(Grid grid, ref int row)
    {
        _language = new ComboBoxText();
        foreach (string name in I18n.Names)
            _language.AppendText(name);
        _language.Active = Array.IndexOf(I18n.Codes, _config.Language) is int index && index >= 0 ? index : 0;
        _language.Changed += (_, _) =>
        {
            if (_languageLock)
                return;
            int index = _language.Active < 0 ? 0 : _language.Active;
            _config.Language = I18n.Codes[index];
            I18n.SetLanguage(_config.Language);
            ApplyLanguage();
        };
        AddLabeledRow(grid, ref row, "Language", _language);
    }

    private void AddSection(Grid grid, ref int row, string key)
    {
        var label = new Label(I18n.Tr(key)) { Xalign = 0, MarginTop = 10 };
        label.StyleContext.AddClass("settings-section");
        _labels.Add(label);
        _labelByKey[key] = label;
        grid.Attach(label, 0, row, 2, 1);
        row++;
    }

    private void AddLabeledRow(Grid grid, ref int row, string key, Widget widget)
    {
        var label = new Label(I18n.Tr(key)) { Xalign = 0 };
        _labels.Add(label);
        _labelByKey[key] = label;
        grid.Attach(label, 0, row, 1, 1);
        grid.Attach(widget, 1, row, 1, 1);
        row++;
    }

    private void AddFullRow(Grid grid, ref int row, Widget widget, bool register = true)
    {
        if (widget.Hexpand == false && widget is not Label)
            widget.Hexpand = true;
        grid.Attach(widget, 0, row, 2, 1);
        row++;
    }

    private ComboBoxText BuildGridCombo()
    {
        var combo = new ComboBoxText();
        for (int i = 0; i < AppConfig.CanvasSizes.Length; i++)
        {
            string label = AppConfig.CanvasSizes[i] + " x " + AppConfig.CanvasSizes[i];
            combo.AppendText(label);
            if (AppConfig.CanvasSizes[i] == _config.DefaultGrid)
                combo.Active = i;
        }
        combo.Changed += (_, _) =>
        {
            int index = combo.Active < 0 ? 1 : combo.Active;
            _config.DefaultGrid = AppConfig.CanvasSizes[index];
        };
        return combo;
    }

    private SpinButton BuildSpin(int min, int max, int value, Action<int> onChanged)
    {
        var spin = new SpinButton(min, max, 1);
        spin.Value = value;
        spin.ValueChanged += (_, _) =>
        {
            if (spin.Value > max)
                spin.Value = max;
            if (spin.Value < min)
                spin.Value = min;
            onChanged((int)spin.Value);
        };
        return spin;
    }

    private Entry BuildCheckerEntry(string value, bool light)
    {
        var entry = new Entry { Text = value, MaxLength = 7 };
        entry.Changed += (_, _) =>
        {
            if (CustomPaletteCodec.IsHex(entry.Text))
            {
                if (light) _config.CheckerLight = entry.Text.ToUpperInvariant();
                else _config.CheckerDark = entry.Text.ToUpperInvariant();
                _checkerPreview.QueueDraw();
            }
        };
        return entry;
    }

    private void FillPaletteBookCombo(ComboBoxText combo, string selected)
    {
        combo.RemoveAll();
        foreach (PaletteInfo palette in Palettes.Builtin)
            combo.AppendText(palette.Name);
        foreach (CustomPalette palette in _customPalettes)
            combo.AppendText(palette.Name + "  (custom)");
        int index = 0;
        int total = Palettes.Builtin.Length + _customPalettes.Count;
        for (int i = 0; i < total; i++)
        {
            string name = i < Palettes.Builtin.Length
                ? Palettes.Builtin[i].Name
                : _customPalettes[i - Palettes.Builtin.Length].Name;
            if (name == selected)
            {
                index = i;
                break;
            }
        }
        combo.Active = index;
    }

    private Widget BuildPalettePreview()
    {
        _palettePreview = new DrawingArea { HeightRequest = 76, Hexpand = true };
        _palettePreview.Drawn += (_, args) => DrawPalettePreview(args.Cr);
        return _palettePreview;
    }

    private void OnPaletteBookChanged()
    {
        string? name = SelectedPaletteName();
        if (name is null)
            return;
        _config.PaletteBook = name;
        _palettePreview.QueueDraw();
    }

    private string? SelectedPaletteName()
    {
        int index = _paletteBook.Active;
        if (index < 0)
            return null;
        if (index < Palettes.Builtin.Length)
            return Palettes.Builtin[index].Name;
        int custom = index - Palettes.Builtin.Length;
        return custom < _customPalettes.Count ? _customPalettes[custom].Name : null;
    }

    private string[] SelectedPaletteColors()
    {
        string? name = SelectedPaletteName();
        if (name is null)
            return Array.Empty<string>();
        PaletteInfo? builtin = Palettes.Find(name);
        if (builtin is not null)
            return builtin.Colors;
        CustomPalette? custom = _customPalettes.FirstOrDefault(p => p.Name == name);
        return custom?.Colors.ToArray() ?? Array.Empty<string>();
    }

    private void DrawPalettePreview(Cairo.Context cr)
    {
        int width = _palettePreview.AllocatedWidth;
        cr.SetSourceRGB(0.10, 0.10, 0.13);
        cr.Paint();
        string[] colors = SelectedPaletteColors();
        const int cell = 22;
        const int gap = 3;
        if (colors.Length == 0)
            return;
        for (int i = 0; i < colors.Length; i++)
        {
            int col = i % 10;
            int row = i / 10;
            if (col * (cell + gap) + cell > width)
                break;
            ParseHex(colors[i], out double r, out double g, out double b);
            cr.SetSourceRGB(r, g, b);
            cr.Rectangle(6 + col * (cell + gap), 4 + row * (cell + gap), cell, cell);
            cr.Fill();
        }
    }

    private void DrawCheckerPreview(Cairo.Context cr)
    {
        int width = _palettePreview.AllocatedWidth;
        ParseHex(_config.CheckerLight, out double lr, out double lg, out double lb);
        ParseHex(_config.CheckerDark, out double dr, out double dg, out double db);
        const int tile = 14;
        for (int y = 0; y < 28; y += tile)
        {
            for (int x = 0; x < width; x += tile)
            {
                bool light = ((x / tile) + (y / tile)) % 2 == 0;
                if (light) cr.SetSourceRGB(lr, lg, lb);
                else cr.SetSourceRGB(dr, dg, db);
                cr.Rectangle(x, y, tile, tile);
                cr.Fill();
            }
        }
    }

    private static void ParseHex(string hex, out double r, out double g, out double b)
    {
        r = g = b = 0;
        if (!CustomPaletteCodec.IsHex(hex))
            return;
        r = Convert.ToInt32(hex.Substring(1, 2), 16) / 255.0;
        g = Convert.ToInt32(hex.Substring(3, 2), 16) / 255.0;
        b = Convert.ToInt32(hex.Substring(5, 2), 16) / 255.0;
    }

    private void LoadCustomCombo()
    {
        int keep = Math.Clamp(_editingIndex, -1, _customPalettes.Count - 1);
        _customCombo.RemoveAll();
        foreach (CustomPalette palette in _customPalettes)
            _customCombo.AppendText(palette.Name);
        if (_customPalettes.Count == 0)
        {
            _customCombo.Active = -1;
            _editingIndex = -1;
        }
        else
        {
            _editingIndex = keep < 0 ? 0 : keep;
            _customCombo.Active = _editingIndex;
        }
        LoadEditorFromSelection();
    }

    private void OnCustomComboChanged()
    {
        int index = _customCombo.Active;
        if (index < 0 || index >= _customPalettes.Count)
        {
            NewCustomPalette();
            return;
        }
        _editingIndex = index;
        LoadEditorFromSelection();
    }

    private void LoadEditorFromSelection()
    {
        _editingColors = new List<string>();
        if (_editingIndex >= 0 && _editingIndex < _customPalettes.Count)
        {
            CustomPalette palette = _customPalettes[_editingIndex];
            _customName.Text = palette.Name;
            _editingColors.AddRange(palette.Colors);
        }
        else
        {
            _customName.Text = "";
        }
        RebuildSwatches();
    }

    private void RebuildSwatches()
    {
        foreach (Widget child in _customSwatches.Children)
            _customSwatches.Remove(child);
        for (int i = 0; i < _editingColors.Count; i++)
        {
            int index = i;
            var swatch = new DrawingArea { WidthRequest = 24, HeightRequest = 24 };
            ParseHex(_editingColors[i], out double r, out double g, out double b);
            swatch.Drawn += (_, args) =>
            {
                args.Cr.SetSourceRGB(r, g, b);
                args.Cr.Rectangle(0, 0, 24, 24);
                args.Cr.Fill();
                args.Cr.SetSourceRGB(0.09, 0.09, 0.11);
                args.Cr.Rectangle(0.5, 0.5, 23, 23);
                args.Cr.LineWidth = 1;
                args.Cr.Stroke();
            };
            var button = new Button { Relief = ReliefStyle.None };
            button.Add(swatch);
            button.TooltipText = I18n.Tr("Remove colour");
            button.Clicked += (_, _) =>
            {
                if (index < _editingColors.Count)
                {
                    _editingColors.RemoveAt(index);
                    RebuildSwatches();
                    _customStatus.Text = I18n.Tr("Remove colour");
                }
            };
            _customSwatches.Add(button);
        }
        _customSwatches.ShowAll();
    }

    private void AddCustomColor()
    {
        if (_editingColors.Count >= 30)
        {
            _customStatus.Text = I18n.Tr("A custom palette needs a name and 2-30 colours.");
            return;
        }
        Gdk.RGBA color = _customColor.Rgba;
        string hex = string.Format("#{0:X2}{1:X2}{2:X2}",
            (int)Math.Round(color.Red * 255),
            (int)Math.Round(color.Green * 255),
            (int)Math.Round(color.Blue * 255));
        if (!_editingColors.Contains(hex))
            _editingColors.Add(hex);
        _customStatus.Text = hex;
        RebuildSwatches();
    }

    private void NewCustomPalette()
    {
        _editingIndex = -1;
        _customCombo.Active = -1;
        _customName.Text = "";
        _editingColors = new List<string> { "#000000", "#FFFFFF" };
        RebuildSwatches();
        _customStatus.Text = I18n.Tr("Edit an existing custom palette or create a new one.");
    }

    private void SaveCustomPalette()
    {
        string name = _customName.Text.Trim();
        if (!CustomPaletteCodec.IsValidName(name) || _editingColors.Count < 2)
        {
            _customStatus.Text = I18n.Tr("A custom palette needs a name and 2-30 colours.");
            return;
        }
        if (_editingColors.Count > 30)
        {
            _customStatus.Text = I18n.Tr("A custom palette needs a name and 2-30 colours.");
            return;
        }
        for (int i = 0; i < _customPalettes.Count; i++)
        {
            if (i != _editingIndex && string.Equals(_customPalettes[i].Name, name,
                    StringComparison.OrdinalIgnoreCase))
            {
                _customStatus.Text = I18n.Tr("That palette name is already used.");
                return;
            }
        }
        if (Palettes.Find(name) is not null)
        {
            _customStatus.Text = I18n.Tr("That palette name is already used.");
            return;
        }
        var palette = new CustomPalette { Name = name };
        palette.Colors.AddRange(_editingColors);
        if (_editingIndex >= 0 && _editingIndex < _customPalettes.Count)
            _customPalettes[_editingIndex] = palette;
        else
        {
            if (_customPalettes.Count >= CustomPaletteCodec.MaxPalettes)
            {
                _customStatus.Text = I18n.Tr("Custom palettes") + " (max " +
                                     CustomPaletteCodec.MaxPalettes + ")";
                return;
            }
            _customPalettes.Add(palette);
            _editingIndex = _customPalettes.Count - 1;
        }
        _config.CustomPalettes = CustomPaletteCodec.Encode(_customPalettes);
        _config.PaletteBook = name;
        int index = _editingIndex;
        FillPaletteBookCombo(_paletteBook, name);
        LoadCustomCombo();
        _customCombo.Active = index;
        _customStatus.Text = name;
        _palettePreview.QueueDraw();
    }

    private void DeleteCustomPalette()
    {
        if (_editingIndex < 0 || _editingIndex >= _customPalettes.Count)
            return;
        _customPalettes.RemoveAt(_editingIndex);
        _config.CustomPalettes = CustomPaletteCodec.Encode(_customPalettes);
        FillPaletteBookCombo(_paletteBook, _config.PaletteBook);
        LoadCustomCombo();
        _palettePreview.QueueDraw();
    }

    private void RestoreDefaults()
    {
        var defaults = new AppConfig();
        I18n.SetLanguage(_config.Language);
        _config.DefaultGrid = defaults.DefaultGrid;
        _config.DefaultBrush = defaults.DefaultBrush;
        _config.Zoom = defaults.Zoom;
        _config.ShowGrid = defaults.ShowGrid;
        _config.PaletteBook = defaults.PaletteBook;
        _config.CheckerLight = defaults.CheckerLight;
        _config.CheckerDark = defaults.CheckerDark;
        _config.WindowWidth = defaults.WindowWidth;
        _config.WindowHeight = defaults.WindowHeight;
        _config.Hotkeys = HotkeyCatalog.Defaults;
        foreach (HotkeyDef def in HotkeyCatalog.All)
            if (_hotkeyButtons.TryGetValue(def.Action, out Button? button))
                button.Label = def.DefaultAccel;
        FillPaletteBookCombo(_paletteBook, _config.PaletteBook);
        _palettePreview.QueueDraw();
        _checkerPreview.QueueDraw();
        _customStatus.Text = I18n.Tr("Edit an existing custom palette or create a new one.");
    }

    private void ApplyLanguage()
    {
        _languageLock = true;
        _language.Active = Array.IndexOf(I18n.Codes, _config.Language);
        _languageLock = false;
        foreach (var (key, label) in _labelByKey)
            label.Text = I18n.Tr(key);
        foreach (var (key, button) in _buttonByKey)
            SetButtonText(button, I18n.Tr(key));
        if (_gridCheck.Child is Label gridLabel)
            gridLabel.Text = I18n.Tr("Show pixel grid");
        _customColor.Title = I18n.Tr("Add colour");
        _header.Title = "PXelementa Settings";
        _header.Subtitle = I18n.Tr("Shared with the editor");
        _customStatus.Text = I18n.Tr("Edit an existing custom palette or create a new one.");
        _tabGeneral.Text = I18n.Tr("General");
        _tabPalettes.Text = I18n.Tr("Palettes");
        _tabShortcuts.Text = I18n.Tr("Shortcuts");
        RebuildSwatches();
    }

    private void SaveAndClose()
    {
        if (!ValidateAndApplyHotkeys())
            return;
        _config.CustomPalettes = CustomPaletteCodec.Encode(_customPalettes);
        _config.Save();
        Close();
    }

}
