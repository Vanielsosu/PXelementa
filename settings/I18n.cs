/*
 * PXelementa Settings - UI translations.
 * Generated from src/i18n.c plus settings-window strings.
 */
using System.Collections.Generic;

namespace PXelementa.Settings;

public static class I18n
{
    public static readonly string[] Codes = {"en", "es", "zh", "hi", "ar", "pt", "ru", "ja", "fr", "de"};
    public static readonly string[] Names = {"English", "Español", "中文", "हिन्दी", "العربية", "Português", "Русский", "日本語", "Français", "Deutsch"};

    private static int _language;

    public static void SetLanguage(string? code)
    {
        int index = System.Array.IndexOf(Codes, code ?? "en");
        _language = index < 0 ? 0 : index;
    }

    public static string LanguageCode => Codes[_language];

    public static string Tr(string key)
    {
        if (Table.TryGetValue(key, out string[]? values) && values.Length > _language)
            return values[_language];
        return key;
    }

    private static readonly Dictionary<string, string[]> Table = new()
    {

        ["New"] = new[] {
            "New", "Nuevo", "新建", "नया", "جديد", "Novo", "Новый", "新規", "Nouveau", "Neu",
        },
        ["Open"] = new[] {
            "Open", "Abrir", "打开", "खोलें", "فتح", "Abrir", "Открыть", "開く", "Ouvrir", "Öffnen",
        },
        ["Save"] = new[] {
            "Save", "Guardar", "保存", "सहेजें", "حفظ", "Salvar", "Сохранить", "保存", "Enregistrer", "Speichern",
        },
        ["Export PNG"] = new[] {
            "Export PNG", "Exportar PNG", "导出 PNG", "PNG निर्यात करें", "تصدير PNG", "Exportar PNG", "Экспорт PNG", "PNGを書き出す", "Exporter PNG", "PNG exportieren",
        },
        ["Settings"] = new[] {
            "Settings", "Ajustes", "设置", "सेटिंग्स", "الإعدادات", "Configurações", "Настройки", "設定", "Paramètres", "Einstellungen",
        },
        ["Undo"] = new[] {
            "Undo", "Deshacer", "撤销", "पूर्ववत करें", "تراجع", "Desfazer", "Отменить", "元に戻す", "Annuler", "Rückgängig",
        },
        ["Redo"] = new[] {
            "Redo", "Rehacer", "重做", "फिर से करें", "إعادة", "Refazer", "Повторить", "やり直す", "Rétablir", "Wiederholen",
        },
        ["Menu"] = new[] {
            "Menu", "Menú", "菜单", "मेन्यू", "قائمة", "Menu", "Меню", "メニュー", "Menu", "Menü",
        },
        ["TOOLS"] = new[] {
            "TOOLS", "HERRAMIENTAS", "工具", "उपकरण", "الأدوات", "FERRAMENTAS", "ИНСТРУМЕНТЫ", "ツール", "OUTILS", "WERKZEUGE",
        },
        ["Brush size"] = new[] {
            "Brush size", "Tamaño del pincel", "笔刷大小", "ब्रश आकार", "حجم الفرشاة", "Tamanho do pincel", "Размер кисти", "ブラシサイズ", "Taille du pinceau", "Pinselgröße",
        },
        ["COLOUR"] = new[] {
            "COLOUR", "COLOR", "颜色", "रंग", "اللون", "COR", "ЦВЕТ", "色", "COULEUR", "FARBE",
        },
        ["PALETTE BOOK"] = new[] {
            "PALETTE BOOK", "LIBRO DE PALETAS", "调色板", "पैलेट बुक", "كتاب الألوان", "LIVRO DE PALETAS", "ПАЛИТРА", "パレット", "LIVRE DE PALETTES", "PALETTENBUCH",
        },
        ["SHORTCUTS"] = new[] {
            "SHORTCUTS", "ATAJOS", "快捷键", "शॉर्टकट", "اختصارات", "ATALHOS", "ГОРЯЧИЕ КЛАВИШИ", "ショートカット", "RACCOURCIS", "TASTENKÜRZEL",
        },
        ["Pencil"] = new[] {
            "Pencil", "Lápiz", "铅笔", "पेंसिल", "قلم رصاص", "Lápis", "Карандаш", "鉛筆", "Crayon", "Stift",
        },
        ["Eraser"] = new[] {
            "Eraser", "Borrador", "橡皮", "इरेज़र", "ممحاة", "Borracha", "Ластик", "消しゴム", "Gomme", "Radierer",
        },
        ["Fill"] = new[] {
            "Fill", "Relleno", "填充", "भरें", "تعبئة", "Preencher", "Заливка", "塗りつぶし", "Remplir", "Füllen",
        },
        ["Picker"] = new[] {
            "Picker", "Cuentagotas", "取色器", "पिकर", "منتقي الألوان", "Conta-gotas", "Пипетка", "スポイト", "Pipette", "Pipette",
        },
        ["Select"] = new[] {
            "Select", "Seleccionar", "选择", "चयन", "تحديد", "Selecionar", "Выделение", "選択", "Sélection", "Auswahl",
        },
        ["small canvases, limited palettes, honest pixels"] = new[] {
            "small canvases, limited palettes, honest pixels", "pequeños lienzos, paletas limitadas, píxeles honestos", "小画布，限制调色板，诚实的像素", "छोटे कैनवास, सीमित पैलेट, ईमानदार पिक्सेल", "لوحات صغيرة، لوحات ألوان محدودة، بكسلات صادقة", "telas pequenas, paletas limitadas, pixels honestos", "маленькие холсты, ограниченные палитры, честные пиксели", "小さなキャンバス、限られたパレット、正直なピクセル", "petites toiles, palettes limitées, pixels honnêtes", "kleine Leinwände, begrenzte Paletten, ehrliche Pixel",
        },
        ["Create a new canvas"] = new[] {
            "Create a new canvas", "Crear un lienzo nuevo", "创建新画布", "नया कैनवास बनाएँ", "إنشاء لوحة جديدة", "Criar uma tela nova", "Создать новый холст", "新しいキャンバスを作成", "Créer une nouvelle toile", "Neue Leinwand erstellen",
        },
        ["or open an existing .tga project"] = new[] {
            "or open an existing .tga project", "o abrir un proyecto .tga existente", "或打开现有的 .tga 项目", "या मौजूदा .tga प्रोजेक्ट खोलें", "أو افتح مشروع .tga موجود", "ou abrir um projeto .tga existente", "или открыть существующий проект .tga", "既存の .tga プロジェクトを開く", "ou ouvrir un projet .tga existant", "oder ein vorhandenes .tga-Projekt öffnen",
        },
        ["Open project..."] = new[] {
            "Open project...", "Abrir proyecto...", "打开项目...", "प्रोजेक्ट खोलें...", "فتح مشروع...", "Abrir projeto...", "Открыть проект...", "プロジェクトを開く...", "Ouvrir un projet...", "Projekt öffnen...",
        },
        ["New Canvas"] = new[] {
            "New Canvas", "Lienzo nuevo", "新建画布", "नया कैनवास", "لوحة جديدة", "Nova tela", "Новый холст", "新しいキャンバス", "Nouvelle toile", "Neue Leinwand",
        },
        ["16 x 16   tiny icon"] = new[] {
            "16 x 16   tiny icon", "16 x 16   icono pequeño", "16 x 16   小图标", "16 x 16   छोटा आइकन", "16 x 16   أيقونة صغيرة", "16 x 16   ícone pequeno", "16 x 16   маленькая иконка", "16 x 16   小さなアイコン", "16 x 16   petite icône", "16 x 16   kleines Symbol",
        },
        ["32 x 32   small sprite"] = new[] {
            "32 x 32   small sprite", "32 x 32   sprite pequeño", "32 x 32   小精灵", "32 x 32   छोटा स्प्राइट", "32 x 32   شخصية صغيرة", "32 x 32   sprite pequeno", "32 x 32   маленький спрайт", "32 x 32   小さなスプライト", "32 x 32   petit sprite", "32 x 32   kleiner Sprite",
        },
        ["64 x 64   classic canvas"] = new[] {
            "64 x 64   classic canvas", "64 x 64   lienzo clásico", "64 x 64   经典画布", "64 x 64   क्लासिक कैनवास", "64 x 64   لوحة كلاسيكية", "64 x 64   tela clássica", "64 x 64   классический холст", "64 x 64   クラシックキャンバス", "64 x 64   toile classique", "64 x 64   klassische Leinwand",
        },
        ["Create"] = new[] {
            "Create", "Crear", "创建", "बनाएँ", "إنشاء", "Criar", "Создать", "作成", "Créer", "Erstellen",
        },
        ["Cancel"] = new[] {
            "Cancel", "Cancelar", "取消", "रद्द करें", "إلغاء", "Cancelar", "Отмена", "キャンセル", "Annuler", "Abbrechen",
        },
        ["Save changes to \"%s\"?"] = new[] {
            "Save changes to \"%s\"?", "¿Guardar cambios en \"%s\"?", "保存对 \"%s\" 的更改？", "\"%s\" में बदलाव सहेजें?", "حفظ التغييرات في \"%s\"؟", "Salvar alterações em \"%s\"?", "Сохранить изменения в \"%s\"?", "\"%s\" の変更を保存しますか？", "Enregistrer les modifications de \"%s\" ?", "Änderungen an \"%s\" speichern?",
        },
        ["Your changes will be lost if you close the tab without saving."] = new[] {
            "Your changes will be lost if you close the tab without saving.", "Los cambios se perderán si cierras la pestaña sin guardar.", "如果不保存就关闭标签页，更改将丢失。", "बिना सहेजे टैब बंद करने पर बदलाव खो जाएँगे।", "ستفقد التغييرات إذا أغلقت التبويب دون حفظ.", "As alterações serão perdidas se você fechar a aba sem salvar.", "Изменения будут потеряны, если закрыть вкладку без сохранения.", "保存せずにタブを閉じると変更は失われます。", "Vos modifications seront perdues si vous fermez l'onglet sans enregistrer.", "Änderungen gehen verloren, wenn die Registerkarte ohne Speichern geschlossen wird.",
        },
        ["Discard"] = new[] {
            "Discard", "Descartar", "放弃", "छोड़ें", "تجاهل", "Descartar", "Отбросить", "破棄", "Abandonner", "Verwerfen",
        },
        ["Brush size: %d px"] = new[] {
            "Brush size: %d px", "Tamaño del pincel: %d px", "笔刷大小：%d 像素", "ब्रश आकार: %d px", "حجم الفرشاة: %d بكسل", "Tamanho do pincel: %d px", "Размер кисти: %d px", "ブラシサイズ: %d px", "Taille du pinceau : %d px", "Pinselgröße: %d px",
        },
        ["Palette: %s (%d shades)"] = new[] {
            "Palette: %s (%d shades)", "Paleta: %s (%d tonos)", "调色板：%s（%d 色）", "पैलेट: %s (%d शेड)", "لوحة الألوان: %s (%d ظل)", "Paleta: %s (%d tons)", "Палитра: %s (%d оттенков)", "パレット: %s (%d 色)", "Palette : %s (%d teintes)", "Palette: %s (%d Farben)",
        },
        ["Zoom: %d%%"] = new[] {
            "Zoom: %d%%", "Zoom: %d%%", "缩放：%d%%", "ज़ूम: %d%%", "تكبير: %d%%", "Zoom: %d%%", "Масштаб: %d%%", "ズーム: %d%%", "Zoom : %d%%", "Zoom: %d%%",
        },
        ["Opened %s"] = new[] {
            "Opened %s", "Abierto %s", "已打开 %s", "%s खोला गया", "تم فتح %s", "Aberto %s", "Открыт %s", "%s を開きました", "Ouvert : %s", "Geöffnet: %s",
        },
        ["Project saved"] = new[] {
            "Project saved", "Proyecto guardado", "项目已保存", "प्रोजेक्ट सहेजा गया", "تم حفظ المشروع", "Projeto salvo", "Проект сохранён", "プロジェクトを保存しました", "Projet enregistré", "Projekt gespeichert",
        },
        ["Exported %s"] = new[] {
            "Exported %s", "Exportado %s", "已导出 %s", "%s निर्यात किया गया", "تم تصدير %s", "Exportado %s", "Экспортирован %s", "%s を書き出しました", "Exporté : %s", "Exportiert: %s",
        },
        ["New %d x %d canvas"] = new[] {
            "New %d x %d canvas", "Nuevo lienzo de %d x %d", "新建 %d x %d 画布", "नया %d x %d कैनवास", "لوحة جديدة %d x %d", "Nova tela %d x %d", "Новый холст %d x %d", "新しい %d x %d キャンバス", "Nouvelle toile %d x %d", "Neue Leinwand %d x %d",
        },
        ["Ready. Create a canvas with Ctrl+N or open a .tga file."] = new[] {
            "Ready. Create a canvas with Ctrl+N or open a .tga file.", "Listo. Crea un lienzo con Ctrl+N o abre un archivo .tga.", "就绪。用 Ctrl+N 创建画布，或打开 .tga 文件。", "तैयार। Ctrl+N से कैनवास बनाएँ या .tga फ़ाइल खोलें।", "جاهز. أنشئ لوحة بـ Ctrl+N أو افتح ملف .tga.", "Pronto. Crie uma tela com Ctrl+N ou abra um arquivo .tga.", "Готово. Создайте холст через Ctrl+N или откройте файл .tga.", "準備完了。Ctrl+N でキャンバスを作成するか、.tga ファイルを開いてください。", "Prêt. Créez une toile avec Ctrl+N ou ouvrez un fichier .tga.", "Bereit. Erstelle eine Leinwand mit Strg+N oder öffne eine .tga-Datei.",
        },
        ["Editing %s — %d x %d px — unsaved changes — not saved yet"] = new[] {
            "Editing %s — %d x %d px — unsaved changes — not saved yet", "Editando %s — %d x %d px — cambios sin guardar — aún no guardado", "正在编辑 %s — %d x %d 像素 — 未保存的更改 — 尚未保存", "संपादन %s — %d x %d px — असहेजे बदलाव — अभी सहेजा नहीं", "تحرير %s — %d x %d بكسل — تغييرات غير محفوظة — لم يُحفظ بعد", "Editando %s — %d x %d px — alterações não salvas — ainda não salvo", "Редактирование %s — %d x %d px — несохранённые изменения — ещё не сохранено", "編集 %s — %d x %d px — 未保存の変更 — まだ保存されていません", "Modification de %s — %d x %d px — modifications non enregistrées — pas encore sauvegardé", "Bearbeite %s — %d x %d px — ungespeicherte Änderungen — noch nicht gespeichert",
        },
        ["Settings window opened - changes are applied live"] = new[] {
            "Settings window opened - changes are applied live", "Ventana de ajustes abierta: los cambios se aplican en vivo", "设置窗口已打开 - 更改实时生效", "सेटिंग्स विंडो खुली - बदलाव तुरंत लागू", "نافذة الإعدادات مفتوحة - تُطبق التغييرات فورًا", "Janela de ajustes aberta - alterações aplicadas ao vivo", "Окно настроек открыто — изменения применяются сразу", "設定ウィンドウを開きました - 変更はすぐに反映されます", "Fenêtre de paramètres ouverte - les changements s'appliquent en direct", "Einstellungsfenster geöffnet – Änderungen werden sofort übernommen",
        },
        ["Settings window closed"] = new[] {
            "Settings window closed", "Ventana de ajustes cerrada", "设置窗口已关闭", "सेटिंग्स विंडो बंद", "تم إغلاق نافذة الإعدادات", "Janela de ajustes fechada", "Окно настроек закрыто", "設定ウィンドウを閉じました", "Fenêtre de paramètres fermée", "Einstellungsfenster geschlossen",
        },
        ["Settings reloaded from the settings window"] = new[] {
            "Settings reloaded from the settings window", "Ajustes recargados desde la ventana de ajustes", "已从设置窗口重新加载设置", "सेटिंग्स विंडो से सेटिंग्स पुनः लोड", "تمت إعادة تحميل الإعدادات من نافذة الإعدادات", "Configurações recarregadas da janela de ajustes", "Настройки перезагружены из окна настроек", "設定ウィンドウから設定を再読み込みしました", "Paramètres rechargés depuis la fenêtre de paramètres", "Einstellungen aus dem Einstellungsfenster neu geladen",
        },
        ["%s tool selected"] = new[] {
            "%s tool selected", "Herramienta %s seleccionada", "已选择 %s 工具", "%s उपकरण चुना गया", "تم اختيار أداة %s", "Ferramenta %s selecionada", "Инструмент «%s» выбран", "%s ツールを選択", "Outil %s sélectionné", "Werkzeug %s ausgewählt",
        },
        ["Selection: %d x %d px"] = new[] {
            "Selection: %d x %d px", "Selección: %d x %d px", "选区：%d x %d 像素", "चयन: %d x %d px", "تحديد: %d x %d بكسل", "Seleção: %d x %d px", "Выделение: %d x %d px", "選択範囲: %d x %d px", "Sélection : %d x %d px", "Auswahl: %d x %d px",
        },
        ["Selection cleared"] = new[] {
            "Selection cleared", "Selección borrada", "选区已清除", "चयन साफ़ किया गया", "تم مسح التحديد", "Seleção limpa", "Выделение снято", "選択範囲を解除", "Sélection effacée", "Auswahl aufgehoben",
        },
        ["Filled selection"] = new[] {
            "Filled selection", "Selección rellenada", "已填充选区", "चयन भरा गया", "تم تعبئة التحديد", "Seleção preenchida", "Выделение залито", "選択範囲を塗りつぶしました", "Sélection remplie", "Auswahl gefüllt",
        },
        ["Generated noise"] = new[] {
            "Generated noise", "Ruido generado", "已生成噪点", "शोर उत्पन्न", "تم توليد الضوضاء", "Ruído gerado", "Шум создан", "ノイズを生成しました", "Bruit généré", "Rauschen erzeugt",
        },
        ["Generate Noise"] = new[] {
            "Generate Noise", "Generar ruido", "生成噪点", "शोर उत्पन्न करें", "توليد ضوضاء", "Gerar ruído", "Создать шум", "ノイズ生成", "Générer du bruit", "Rauschen erzeugen",
        },
        ["Density"] = new[] {
            "Density", "Densidad", "密度", "घनत्व", "الكثافة", "Densidade", "Плотность", "密度", "Densité", "Dichte",
        },
        ["Apply to"] = new[] {
            "Apply to", "Aplicar a", "应用于", "इस पर लागू करें", "تطبيق على", "Aplicar a", "Применить к", "適用先", "Appliquer à", "Anwenden auf",
        },
        ["Whole canvas"] = new[] {
            "Whole canvas", "Lienzo completo", "整个画布", "पूरा कैनवास", "اللوحة كاملة", "Tela inteira", "Весь холст", "キャンバス全体", "Toile entière", "Ganze Leinwand",
        },
        ["Active selection"] = new[] {
            "Active selection", "Selección activa", "活动选区", "सक्रिय चयन", "التحديد النشط", "Seleção ativa", "Активное выделение", "アクティブな選択範囲", "Sélection active", "Aktive Auswahl",
        },
        ["Apply"] = new[] {
            "Apply", "Aplicar", "应用", "लागू करें", "تطبيق", "Aplicar", "Применить", "適用", "Appliquer", "Anwenden",
        },
        ["Select All"] = new[] {
            "Select All", "Seleccionar todo", "全选", "सभी चुनें", "تحديد الكل", "Selecionar tudo", "Выделить всё", "すべて選択", "Tout sélectionner", "Alles auswählen",
        },
        ["Clear Selection"] = new[] {
            "Clear Selection", "Borrar selección", "清除选区", "चयन साफ़ करें", "مسح التحديد", "Limpar seleção", "Снять выделение", "選択解除", "Effacer la sélection", "Auswahl aufheben",
        },
        ["Fill Selection"] = new[] {
            "Fill Selection", "Rellenar selección", "填充选区", "चयन भरें", "تعبئة التحديد", "Preencher seleção", "Залить выделение", "選択範囲を塗る", "Remplir la sélection", "Auswahl füllen",
        },
        ["Generate Noise..."] = new[] {
            "Generate Noise...", "Generar ruido...", "生成噪点...", "शोर उत्पन्न करें...", "توليد ضوضاء...", "Gerar ruído...", "Создать шум...", "ノイズ生成...", "Générer du bruit...", "Rauschen erzeugen...",
        },
        ["Shortcuts"] = new[] {
            "Shortcuts", "Atajos", "快捷键", "शॉर्टकट", "اختصارات", "Atalhos", "Горячие клавиши", "ショートカット", "Raccourcis", "Tastenkürzel",
        },
        ["About PXelementa"] = new[] {
            "About PXelementa", "Acerca de PXelementa", "关于 PXelementa", "PXelementa के बारे में", "حول PXelementa", "Sobre PXelementa", "О PXelementa", "PXelementa について", "À propos de PXelementa", "Über PXelementa",
        },
        ["Quit"] = new[] {
            "Quit", "Salir", "退出", "बंद करें", "خروج", "Sair", "Выход", "終了", "Quitter", "Beenden",
        },
        ["Language"] = new[] {
            "Language", "Idioma", "语言", "भाषा", "اللغة", "Idioma", "Язык", "言語", "Langue", "Sprache",
        },
        ["Open project"] = new[] {
            "Open project", "Abrir proyecto", "打开项目", "प्रोजेक्ट खोलें", "فتح مشروع", "Abrir projeto", "Открыть проект", "プロジェクトを開く", "Ouvrir un projet", "Projekt öffnen",
        },
        ["Save project as"] = new[] {
            "Save project as", "Guardar proyecto como", "项目另存为", "प्रोजेक्ट इस रूप में सहेजें", "حفظ المشروع باسم", "Salvar projeto como", "Сохранить проект как", "プロジェクトを名前を付けて保存", "Enregistrer le projet sous", "Projekt speichern unter",
        },
        ["Could not save project"] = new[] {
            "Could not save project", "No se pudo guardar el proyecto", "无法保存项目", "प्रोजेक्ट सहेजा नहीं जा सका", "تعذر حفظ المشروع", "Não foi possível salvar o projeto", "Не удалось сохранить проект", "プロジェクトを保存できませんでした", "Impossible d'enregistrer le projet", "Projekt konnte nicht gespeichert werden",
        },
        ["Could not export PNG"] = new[] {
            "Could not export PNG", "No se pudo exportar PNG", "无法导出 PNG", "PNG निर्यात नहीं हो सका", "تعذر تصدير PNG", "Não foi possível exportar PNG", "Не удалось экспортировать PNG", "PNG を書き出せませんでした", "Impossible d'exporter le PNG", "PNG konnte nicht exportiert werden",
        },
        ["Could not open project"] = new[] {
            "Could not open project", "No se pudo abrir el proyecto", "无法打开项目", "प्रोजेक्ट खोला नहीं जा सका", "تعذر فتح المشروع", "Não foi possível abrir o projeto", "Не удалось открыть проект", "プロジェクトを開けませんでした", "Impossible d'ouvrir le projet", "Projekt konnte nicht geöffnet werden",
        },
        ["All files"] = new[] {
            "All files", "Todos los archivos", "所有文件", "सभी फ़ाइलें", "كل الملفات", "Todos os arquivos", "Все файлы", "すべてのファイル", "Tous les fichiers", "Alle Dateien",
        },
        ["TGA projects (*.tga)"] = new[] {
            "TGA projects (*.tga)", "Proyectos TGA (*.tga)", "TGA 项目 (*.tga)", "TGA प्रोजेक्ट (*.tga)", "مشاريع TGA (*.tga)", "Projetos TGA (*.tga)", "Проекты TGA (*.tga)", "TGA プロジェクト (*.tga)", "Projets TGA (*.tga)", "TGA-Projekte (*.tga)",
        },
        ["PNG images (*.png)"] = new[] {
            "PNG images (*.png)", "Imágenes PNG (*.png)", "PNG 图像 (*.png)", "PNG छवियाँ (*.png)", "صور PNG (*.png)", "Imagens PNG (*.png)", "Изображения PNG (*.png)", "PNG 画像 (*.png)", "Images PNG (*.png)", "PNG-Bilder (*.png)",
        },
        ["Untitled"] = new[] {
            "Untitled", "Sin título", "未命名", "अनाम", "بلا عنوان", "Sem título", "Без названия", "無題", "Sans titre", "Unbenannt",
        },
        ["Shared with the editor"] = new[] {
            "Shared with the editor", "Compartido con el editor", "与编辑器共享", "संपादक के साथ साझा", "مشترك مع المحرر", "Compartilhado com o editor", "Общие с редактором", "エディターと共有", "Partagé avec l'éditeur", "Mit dem Editor geteilt",
        },
        ["Canvas defaults"] = new[] {
            "Canvas defaults", "Valores del lienzo", "画布默认值", "कैनवास डिफ़ॉल्ट", "إعدادات اللوحة الافتراضية", "Padrões da tela", "Параметры холста", "キャンバスの既定値", "Valeurs par défaut de la toile", "Leinwand-Standards",
        },
        ["Default canvas size"] = new[] {
            "Default canvas size", "Tamaño de lienzo predeterminado", "默认画布大小", "डिफ़ॉल्ट कैनवास आकार", "حجم اللوحة الافتراضي", "Tamanho padrão da tela", "Размер холста по умолчанию", "既定のキャンバスサイズ", "Taille de toile par défaut", "Standard-Leinwandgröße",
        },
        ["Default brush size (1-8)"] = new[] {
            "Default brush size (1-8)", "Tamaño de pincel predeterminado (1-8)", "默认笔刷大小 (1-8)", "डिफ़ॉल्ट ब्रश आकार (1-8)", "حجم الفرشاة الافتراضي (1-8)", "Tamanho padrão do pincel (1-8)", "Размер кисти по умолчанию (1-8)", "既定のブラシサイズ (1-8)", "Taille de pinceau par défaut (1-8)", "Standard-Pinselgröße (1-8)",
        },
        ["Default zoom (1-32)"] = new[] {
            "Default zoom (1-32)", "Zoom predeterminado (1-32)", "默认缩放 (1-32)", "डिफ़ॉल्ट ज़ूम (1-32)", "التكبير الافتراضي (1-32)", "Zoom padrão (1-32)", "Масштаб по умолчанию (1-32)", "既定のズーム (1-32)", "Zoom par défaut (1-32)", "Standard-Zoom (1-32)",
        },
        ["Show pixel grid"] = new[] {
            "Show pixel grid", "Mostrar cuadrícula de píxeles", "显示像素网格", "पिक्सेल ग्रिड दिखाएँ", "إظهار شبكة البكسل", "Mostrar grade de pixels", "Показывать пиксельную сетку", "ピクセルグリッドを表示", "Afficher la grille de pixels", "Pixelraster anzeigen",
        },
        ["Colour book"] = new[] {
            "Colour book", "Libro de colores", "色本", "रंग पुस्तक", "كتاب الألوان", "Livro de cores", "Книга цветов", "カラーブック", "Livre de couleurs", "Farbbuch",
        },
        ["Palette book"] = new[] {
            "Palette book", "Libro de paletas", "调色板书", "पैलेट बुक", "كتاب لوحات الألوان", "Livro de paletas", "Книга палитр", "パレットブック", "Livre de palettes", "Palettenbuch",
        },
        ["All books use at most 30 shades."] = new[] {
            "All books use at most 30 shades.", "Todos los libros usan como máximo 30 tonos.", "所有色本最多使用 30 种色调。", "सभी पुस्तकों में अधिकतम 30 शेड हैं।", "كل الكتب تستخدم 30 ظلًا كحد أقصى.", "Todos os livros usam no máximo 30 tons.", "Во всех книгах не более 30 оттенков.", "すべてのブックは最大30色です。", "Tous les livres utilisent au plus 30 teintes.", "Alle Bücher nutzen höchstens 30 Farbtöne.",
        },
        ["All books contain 20-30 shades or fewer."] = new[] {
            "All books contain 20-30 shades or fewer.", "Todos los libros contienen 20-30 tonos o menos.", "所有色本最多包含 20-30 种色调。", "सभी पुस्तकों में 20-30 शेड या कम हैं।", "كل الكتب تحتوي على 20-30 ظلًا أو أقل.", "Todos os livros contêm 20-30 tons ou menos.", "Во всех книгах не более 20–30 оттенков.", "すべてのブックは20〜30色以下です。", "Tous les livres contiennent 20 à 30 teintes maximum.", "Alle Bücher enthalten höchstens 20–30 Farbtöne.",
        },
        ["Palette preview"] = new[] {
            "Palette preview", "Vista previa de la paleta", "调色板预览", "पैलेट पूर्वावलोकन", "معاينة لوحة الألوان", "Prévia da paleta", "Предпросмотр палитры", "パレットのプレビュー", "Aperçu de la palette", "Palettenvorschau",
        },
        ["Transparency checkerboard"] = new[] {
            "Transparency checkerboard", "Damero de transparencia", "透明棋盘", "पारदर्शिता चेकरबोर्ड", "رقعة الشفافية", "Xadrez de transparência", "Шахматка прозрачности", "透過チェッカー", "Damier de transparence", "Transparenz-Schachbrett",
        },
        ["Light square (#RRGGBB)"] = new[] {
            "Light square (#RRGGBB)", "Cuadro claro (#RRGGBB)", "浅色方块 (#RRGGBB)", "हल्का वर्ग (#RRGGBB)", "مربع فاتح (#RRGGBB)", "Quadrado claro (#RRGGBB)", "Светлый квадрат (#RRGGBB)", "明るいマス (#RRGGBB)", "Case claire (#RRGGBB)", "Helles Feld (#RRGGBB)",
        },
        ["Dark square (#RRGGBB)"] = new[] {
            "Dark square (#RRGGBB)", "Cuadro oscuro (#RRGGBB)", "深色方块 (#RRGGBB)", "गहरा वर्ग (#RRGGBB)", "مربع داكن (#RRGGBB)", "Quadrado escuro (#RRGGBB)", "Тёмный квадрат (#RRGGBB)", "暗いマス (#RRGGBB)", "Case sombre (#RRGGBB)", "Dunkles Feld (#RRGGBB)",
        },
        ["Window"] = new[] {
            "Window", "Ventana", "窗口", "विंडो", "النافذة", "Janela", "Окно", "ウィンドウ", "Fenêtre", "Fenster",
        },
        ["Default width"] = new[] {
            "Default width", "Ancho predeterminado", "默认宽度", "डिफ़ॉल्ट चौड़ाई", "العرض الافتراضي", "Largura padrão", "Ширина по умолчанию", "既定の幅", "Largeur par défaut", "Standardbreite",
        },
        ["Default height"] = new[] {
            "Default height", "Alto predeterminado", "默认高度", "डिफ़ॉल्ट ऊँचाई", "الارتفاع الافتراضي", "Altura padrão", "Высота по умолчанию", "既定の高さ", "Hauteur par défaut", "Standardhöhe",
        },
        ["Changes to palette, checkerboard, zoom and grid apply to the running editor when you save."] = new[] {
            "Changes to palette, checkerboard, zoom and grid apply to the running editor when you save.", "Los cambios de paleta, damero, zoom y cuadrícula se aplican al editor al guardar.", "保存时，调色板、棋盘、缩放和网格的更改会应用到正在运行的编辑器。", "सहेजने पर पैलेट, चेकरबोर्ड, ज़ूम और ग्रिड के बदलाव चालू संपादक में लागू होते हैं।", "تُطبق تغييرات لوحة الألوان والرقعة والتكبير والشبكة على المحرر عند الحفظ.", "Alterações de paleta, xadrez, zoom e grade são aplicadas ao editor ao salvar.", "Изменения палитры, шахматки, масштаба и сетки применяются к редактору при сохранении.", "保存すると、パレット・チェッカー・ズーム・グリッドの変更が実行中のエディターに反映されます。", "Les changements de palette, damier, zoom et grille s'appliquent à l'éditeur à l'enregistrement.", "Änderungen an Palette, Schachbrett, Zoom und Raster werden beim Speichern im Editor übernommen.",
        },
        ["Custom palettes"] = new[] {
            "Custom palettes", "Paletas personalizadas", "自定义调色板", "कस्टम पैलेट", "لوحات ألوان مخصصة", "Paletas personalizadas", "Пользовательские палитры", "カスタムパレット", "Palettes personnalisées", "Eigene Paletten",
        },
        ["Name"] = new[] {
            "Name", "Nombre", "名称", "नाम", "الاسم", "Nome", "Название", "名前", "Nom", "Name",
        },
        ["New palette"] = new[] {
            "New palette", "Paleta nueva", "新建调色板", "नया पैलेट", "لوحة ألوان جديدة", "Nova paleta", "Новая палитра", "新しいパレット", "Nouvelle palette", "Neue Palette",
        },
        ["Delete palette"] = new[] {
            "Delete palette", "Eliminar paleta", "删除调色板", "पैलेट हटाएँ", "حذف لوحة الألوان", "Excluir paleta", "Удалить палитру", "パレットを削除", "Supprimer la palette", "Palette löschen",
        },
        ["Add colour"] = new[] {
            "Add colour", "Añadir color", "添加颜色", "रंग जोड़ें", "إضافة لون", "Adicionar cor", "Добавить цвет", "色を追加", "Ajouter une couleur", "Farbe hinzufügen",
        },
        ["Remove colour"] = new[] {
            "Remove colour", "Quitar color", "移除颜色", "रंग हटाएँ", "إزالة اللون", "Remover cor", "Удалить цвет", "色を削除", "Retirer la couleur", "Farbe entfernen",
        },
        ["Save custom palette"] = new[] {
            "Save custom palette", "Guardar paleta personalizada", "保存自定义调色板", "कस्टम पैलेट सहेजें", "حفظ لوحة الألوان المخصصة", "Salvar paleta personalizada", "Сохранить палитру", "カスタムパレットを保存", "Enregistrer la palette", "Eigene Palette speichern",
        },
        ["No custom palette selected."] = new[] {
            "No custom palette selected.", "Ninguna paleta personalizada seleccionada.", "未选择自定义调色板。", "कोई कस्टम पैलेट चयनित नहीं।", "لم يتم تحديد لوحة ألوان مخصصة.", "Nenhuma paleta personalizada selecionada.", "Пользовательская палитра не выбрана.", "カスタムパレットが選択されていません。", "Aucune palette personnalisée sélectionnée.", "Keine eigene Palette ausgewählt.",
        },
        ["A custom palette needs a name and 2-30 colours."] = new[] {
            "A custom palette needs a name and 2-30 colours.", "Una paleta personalizada necesita un nombre y 2-30 colores.", "自定义调色板需要名称和 2-30 种颜色。", "कस्टम पैलेट के लिए नाम और 2-30 रंग चाहिए।", "تحتاج لوحة الألوان المخصصة إلى اسم و2-30 لونًا.", "Uma paleta personalizada precisa de nome e 2-30 cores.", "Пользовательской палитре нужно имя и 2–30 цветов.", "カスタムパレットには名前と2〜30色が必要です。", "Une palette personnalisée nécessite un nom et 2 à 30 couleurs.", "Eine eigene Palette braucht einen Namen und 2–30 Farben.",
        },
        ["That palette name is already used."] = new[] {
            "That palette name is already used.", "Ese nombre de paleta ya está en uso.", "该调色板名称已被使用。", "वह पैलेट नाम पहले से उपयोग में है।", "اسم لوحة الألوان مستخدم بالفعل.", "Esse nome de paleta já está em uso.", "Это имя палитры уже используется.", "そのパレット名はすでに使われています。", "Ce nom de palette est déjà utilisé.", "Dieser Palettenname wird bereits verwendet.",
        },
        ["Output folder"] = new[] {
            "Output folder", "Carpeta de salida", "输出文件夹", "आउटपुट फ़ोल्डर", "مجلد الإخراج", "Pasta de saída", "Папка вывода", "出力フォルダー", "Dossier de sortie", "Ausgabeordner",
        },
        ["PNG and TGA projects are saved here by default."] = new[] {
            "PNG and TGA projects are saved here by default.", "Los PNG y proyectos TGA se guardan aquí por defecto.", "PNG 和 TGA 项目默认保存在此处。", "PNG और TGA प्रोजेक्ट डिफ़ॉल्ट रूप से यहाँ सहेजे जाते हैं।", "تُحفظ مشاريع PNG وTGA هنا افتراضيًا.", "PNG e projetos TGA são salvos aqui por padrão.", "PNG и проекты TGA по умолчанию сохраняются здесь.", "PNG と TGA プロジェクトは既定でここに保存されます。", "Les PNG et projets TGA sont enregistrés ici par défaut.", "PNG- und TGA-Projekte werden standardmäßig hier gespeichert.",
        },
        ["Edit an existing custom palette or create a new one."] = new[] {
            "Edit an existing custom palette or create a new one.", "Edita una paleta personalizada existente o crea una nueva.", "编辑现有的自定义调色板或新建一个。", "मौजूदा कस्टम पैलेट संपादित करें या नया बनाएँ।", "حرّر لوحة ألوان مخصصة موجودة أو أنشئ واحدة جديدة.", "Edite uma paleta personalizada existente ou crie uma nova.", "Измените существующую палитру или создайте новую.", "既存のカスタムパレットを編集するか、新規作成します。", "Modifiez une palette personnalisée ou créez-en une nouvelle.", "Bearbeite eine eigene Palette oder erstelle eine neue.",
        },
        ["Restore defaults"] = new[] {
            "Restore defaults", "Restaurar valores", "恢复默认值", "डिफ़ॉल्ट पुनर्स्थापित करें", "استعادة الافتراضي", "Restaurar padrões", "Сбросить настройки", "既定値に戻す", "Rétablir les valeurs", "Standard wiederherstellen",
        },
    };
}
