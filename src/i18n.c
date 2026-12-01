#include "pf_i18n.h"

#include <string.h>

typedef struct {
    const char *english;
    const char *text[PF_LANGUAGE_COUNT];
} PFTranslation;

static const char *const k_language_codes[PF_LANGUAGE_COUNT] = {"en", "es", "zh", "hi", "ar", "pt", "ru", "ja", "fr", "de"};
static const char *const k_language_names[PF_LANGUAGE_COUNT] = {"English", "Español", "中文", "हिन्दी", "العربية", "Português", "Русский", "日本語", "Français", "Deutsch"};

static const PFTranslation k_translations[] = {
    {"New", {"New", "Nuevo", "新建", "नया", "جديد", "Novo", "Новый", "新規", "Nouveau", "Neu"}},
    {"Open", {"Open", "Abrir", "打开", "खोलें", "فتح", "Abrir", "Открыть", "開く", "Ouvrir", "Öffnen"}},
    {"Save", {"Save", "Guardar", "保存", "सहेजें", "حفظ", "Salvar", "Сохранить", "保存", "Enregistrer", "Speichern"}},
    {"Export PNG", {"Export PNG", "Exportar PNG", "导出 PNG", "PNG निर्यात करें", "تصدير PNG", "Exportar PNG", "Экспорт PNG", "PNGを書き出す", "Exporter PNG", "PNG exportieren"}},
    {"Settings", {"Settings", "Ajustes", "设置", "सेटिंग्स", "الإعدادات", "Configurações", "Настройки", "設定", "Paramètres", "Einstellungen"}},
    {"Undo", {"Undo", "Deshacer", "撤销", "पूर्ववत करें", "تراجع", "Desfazer", "Отменить", "元に戻す", "Annuler", "Rückgängig"}},
    {"Redo", {"Redo", "Rehacer", "重做", "फिर से करें", "إعادة", "Refazer", "Повторить", "やり直す", "Rétablir", "Wiederholen"}},
    {"Menu", {"Menu", "Menú", "菜单", "मेन्यू", "قائمة", "Menu", "Меню", "メニュー", "Menu", "Menü"}},
    {"TOOLS", {"TOOLS", "HERRAMIENTAS", "工具", "उपकरण", "الأدوات", "FERRAMENTAS", "ИНСТРУМЕНТЫ", "ツール", "OUTILS", "WERKZEUGE"}},
    {"Brush size", {"Brush size", "Tamaño del pincel", "笔刷大小", "ब्रश आकार", "حجم الفرشاة", "Tamanho do pincel", "Размер кисти", "ブラシサイズ", "Taille du pinceau", "Pinselgröße"}},
    {"COLOUR", {"COLOUR", "COLOR", "颜色", "रंग", "اللون", "COR", "ЦВЕТ", "色", "COULEUR", "FARBE"}},
    {"PALETTE BOOK", {"PALETTE BOOK", "LIBRO DE PALETAS", "调色板", "पैलेट बुक", "كتاب الألوان", "LIVRO DE PALETAS", "ПАЛИТРА", "パレット", "LIVRE DE PALETTES", "PALETTENBUCH"}},
    {"SHORTCUTS", {"SHORTCUTS", "ATAJOS", "快捷键", "शॉर्टकट", "اختصارات", "ATALHOS", "ГОРЯЧИЕ КЛАВИШИ", "ショートカット", "RACCOURCIS", "TASTENKÜRZEL"}},
    {"Pencil", {"Pencil", "Lápiz", "铅笔", "पेंसिल", "قلم رصاص", "Lápis", "Карандаш", "鉛筆", "Crayon", "Stift"}},
    {"Eraser", {"Eraser", "Borrador", "橡皮", "इरेज़र", "ممحاة", "Borracha", "Ластик", "消しゴム", "Gomme", "Radierer"}},
    {"Fill", {"Fill", "Relleno", "填充", "भरें", "تعبئة", "Preencher", "Заливка", "塗りつぶし", "Remplir", "Füllen"}},
    {"Picker", {"Picker", "Cuentagotas", "取色器", "पिकर", "منتقي الألوان", "Conta-gotas", "Пипетка", "スポイト", "Pipette", "Pipette"}},
    {"Select", {"Select", "Seleccionar", "选择", "चयन", "تحديد", "Selecionar", "Выделение", "選択", "Sélection", "Auswahl"}},
    {"small canvases, limited palettes, honest pixels", {"small canvases, limited palettes, honest pixels", "pequeños lienzos, paletas limitadas, píxeles honestos", "小画布，限制调色板，诚实的像素", "छोटे कैनवास, सीमित पैलेट, ईमानदार पिक्सेल", "لوحات صغيرة، لوحات ألوان محدودة، بكسلات صادقة", "telas pequenas, paletas limitadas, pixels honestos", "маленькие холсты, ограниченные палитры, честные пиксели", "小さなキャンバス、限られたパレット、正直なピクセル", "petites toiles, palettes limitées, pixels honnêtes", "kleine Leinwände, begrenzte Paletten, ehrliche Pixel"}},
    {"Create a new canvas", {"Create a new canvas", "Crear un lienzo nuevo", "创建新画布", "नया कैनवास बनाएँ", "إنشاء لوحة جديدة", "Criar uma tela nova", "Создать новый холст", "新しいキャンバスを作成", "Créer une nouvelle toile", "Neue Leinwand erstellen"}},
    {"or open an existing .tga project", {"or open an existing .tga project", "o abrir un proyecto .tga existente", "或打开现有的 .tga 项目", "या मौजूदा .tga प्रोजेक्ट खोलें", "أو افتح مشروع .tga موجود", "ou abrir um projeto .tga existente", "или открыть существующий проект .tga", "既存の .tga プロジェクトを開く", "ou ouvrir un projet .tga existant", "oder ein vorhandenes .tga-Projekt öffnen"}},
    {"Open project...", {"Open project...", "Abrir proyecto...", "打开项目...", "प्रोजेक्ट खोलें...", "فتح مشروع...", "Abrir projeto...", "Открыть проект...", "プロジェクトを開く...", "Ouvrir un projet...", "Projekt öffnen..."}},
    {"New Canvas", {"New Canvas", "Lienzo nuevo", "新建画布", "नया कैनवास", "لوحة جديدة", "Nova tela", "Новый холст", "新しいキャンバス", "Nouvelle toile", "Neue Leinwand"}},
    {"16 x 16   tiny icon", {"16 x 16   tiny icon", "16 x 16   icono pequeño", "16 x 16   小图标", "16 x 16   छोटा आइकन", "16 x 16   أيقونة صغيرة", "16 x 16   ícone pequeno", "16 x 16   маленькая иконка", "16 x 16   小さなアイコン", "16 x 16   petite icône", "16 x 16   kleines Symbol"}},
    {"32 x 32   small sprite", {"32 x 32   small sprite", "32 x 32   sprite pequeño", "32 x 32   小精灵", "32 x 32   छोटा स्प्राइट", "32 x 32   شخصية صغيرة", "32 x 32   sprite pequeno", "32 x 32   маленький спрайт", "32 x 32   小さなスプライト", "32 x 32   petit sprite", "32 x 32   kleiner Sprite"}},
    {"64 x 64   classic canvas", {"64 x 64   classic canvas", "64 x 64   lienzo clásico", "64 x 64   经典画布", "64 x 64   क्लासिक कैनवास", "64 x 64   لوحة كلاسيكية", "64 x 64   tela clássica", "64 x 64   классический холст", "64 x 64   クラシックキャンバス", "64 x 64   toile classique", "64 x 64   klassische Leinwand"}},
    {"Create", {"Create", "Crear", "创建", "बनाएँ", "إنشاء", "Criar", "Создать", "作成", "Créer", "Erstellen"}},
    {"Cancel", {"Cancel", "Cancelar", "取消", "रद्द करें", "إلغاء", "Cancelar", "Отмена", "キャンセル", "Annuler", "Abbrechen"}},
    {"Save changes to \"%s\"?", {"Save changes to \"%s\"?", "¿Guardar cambios en \"%s\"?", "保存对 \"%s\" 的更改？", "\"%s\" में बदलाव सहेजें?", "حفظ التغييرات في \"%s\"؟", "Salvar alterações em \"%s\"?", "Сохранить изменения в \"%s\"?", "\"%s\" の変更を保存しますか？", "Enregistrer les modifications de \"%s\" ?", "Änderungen an \"%s\" speichern?"}},
    {"Your changes will be lost if you close the tab without saving.", {"Your changes will be lost if you close the tab without saving.", "Los cambios se perderán si cierras la pestaña sin guardar.", "如果不保存就关闭标签页，更改将丢失。", "बिना सहेजे टैब बंद करने पर बदलाव खो जाएँगे।", "ستفقد التغييرات إذا أغلقت التبويب دون حفظ.", "As alterações serão perdidas se você fechar a aba sem salvar.", "Изменения будут потеряны, если закрыть вкладку без сохранения.", "保存せずにタブを閉じると変更は失われます。", "Vos modifications seront perdues si vous fermez l'onglet sans enregistrer.", "Änderungen gehen verloren, wenn die Registerkarte ohne Speichern geschlossen wird."}},
    {"Discard", {"Discard", "Descartar", "放弃", "छोड़ें", "تجاهل", "Descartar", "Отбросить", "破棄", "Abandonner", "Verwerfen"}},
    {"Brush size: %d px", {"Brush size: %d px", "Tamaño del pincel: %d px", "笔刷大小：%d 像素", "ब्रश आकार: %d px", "حجم الفرشاة: %d بكسل", "Tamanho do pincel: %d px", "Размер кисти: %d px", "ブラシサイズ: %d px", "Taille du pinceau : %d px", "Pinselgröße: %d px"}},
    {"Palette: %s (%d shades)", {"Palette: %s (%d shades)", "Paleta: %s (%d tonos)", "调色板：%s（%d 色）", "पैलेट: %s (%d शेड)", "لوحة الألوان: %s (%d ظل)", "Paleta: %s (%d tons)", "Палитра: %s (%d оттенков)", "パレット: %s (%d 色)", "Palette : %s (%d teintes)", "Palette: %s (%d Farben)"}},
    {"Zoom: %d%%", {"Zoom: %d%%", "Zoom: %d%%", "缩放：%d%%", "ज़ूम: %d%%", "تكبير: %d%%", "Zoom: %d%%", "Масштаб: %d%%", "ズーム: %d%%", "Zoom : %d%%", "Zoom: %d%%"}},
    {"Opened %s", {"Opened %s", "Abierto %s", "已打开 %s", "%s खोला गया", "تم فتح %s", "Aberto %s", "Открыт %s", "%s を開きました", "Ouvert : %s", "Geöffnet: %s"}},
    {"Project saved", {"Project saved", "Proyecto guardado", "项目已保存", "प्रोजेक्ट सहेजा गया", "تم حفظ المشروع", "Projeto salvo", "Проект сохранён", "プロジェクトを保存しました", "Projet enregistré", "Projekt gespeichert"}},
    {"Exported %s", {"Exported %s", "Exportado %s", "已导出 %s", "%s निर्यात किया गया", "تم تصدير %s", "Exportado %s", "Экспортирован %s", "%s を書き出しました", "Exporté : %s", "Exportiert: %s"}},
    {"New %d x %d canvas", {"New %d x %d canvas", "Nuevo lienzo de %d x %d", "新建 %d x %d 画布", "नया %d x %d कैनवास", "لوحة جديدة %d x %d", "Nova tela %d x %d", "Новый холст %d x %d", "新しい %d x %d キャンバス", "Nouvelle toile %d x %d", "Neue Leinwand %d x %d"}},
    {"Ready. Create a canvas with Ctrl+N or open a .tga file.", {"Ready. Create a canvas with Ctrl+N or open a .tga file.", "Listo. Crea un lienzo con Ctrl+N o abre un archivo .tga.", "就绪。用 Ctrl+N 创建画布，或打开 .tga 文件。", "तैयार। Ctrl+N से कैनवास बनाएँ या .tga फ़ाइल खोलें।", "جاهز. أنشئ لوحة بـ Ctrl+N أو افتح ملف .tga.", "Pronto. Crie uma tela com Ctrl+N ou abra um arquivo .tga.", "Готово. Создайте холст через Ctrl+N или откройте файл .tga.", "準備完了。Ctrl+N でキャンバスを作成するか、.tga ファイルを開いてください。", "Prêt. Créez une toile avec Ctrl+N ou ouvrez un fichier .tga.", "Bereit. Erstelle eine Leinwand mit Strg+N oder öffne eine .tga-Datei."}},
    {"Editing %s — %d x %d px — unsaved changes — not saved yet", {"Editing %s — %d x %d px — unsaved changes — not saved yet", "Editando %s — %d x %d px — cambios sin guardar — aún no guardado", "正在编辑 %s — %d x %d 像素 — 未保存的更改 — 尚未保存", "संपादन %s — %d x %d px — असहेजे बदलाव — अभी सहेजा नहीं", "تحرير %s — %d x %d بكسل — تغييرات غير محفوظة — لم يُحفظ بعد", "Editando %s — %d x %d px — alterações não salvas — ainda não salvo", "Редактирование %s — %d x %d px — несохранённые изменения — ещё не сохранено", "編集 %s — %d x %d px — 未保存の変更 — まだ保存されていません", "Modification de %s — %d x %d px — modifications non enregistrées — pas encore sauvegardé", "Bearbeite %s — %d x %d px — ungespeicherte Änderungen — noch nicht gespeichert"}},
    {"Settings window opened - changes are applied live", {"Settings window opened - changes are applied live", "Ventana de ajustes abierta: los cambios se aplican en vivo", "设置窗口已打开 - 更改实时生效", "सेटिंग्स विंडो खुली - बदलाव तुरंत लागू", "نافذة الإعدادات مفتوحة - تُطبق التغييرات فورًا", "Janela de ajustes aberta - alterações aplicadas ao vivo", "Окно настроек открыто — изменения применяются сразу", "設定ウィンドウを開きました - 変更はすぐに反映されます", "Fenêtre de paramètres ouverte - les changements s'appliquent en direct", "Einstellungsfenster geöffnet – Änderungen werden sofort übernommen"}},
    {"Settings window closed", {"Settings window closed", "Ventana de ajustes cerrada", "设置窗口已关闭", "सेटिंग्स विंडो बंद", "تم إغلاق نافذة الإعدادات", "Janela de ajustes fechada", "Окно настроек закрыто", "設定ウィンドウを閉じました", "Fenêtre de paramètres fermée", "Einstellungsfenster geschlossen"}},
    {"Settings reloaded from the settings window", {"Settings reloaded from the settings window", "Ajustes recargados desde la ventana de ajustes", "已从设置窗口重新加载设置", "सेटिंग्स विंडो से सेटिंग्स पुनः लोड", "تمت إعادة تحميل الإعدادات من نافذة الإعدادات", "Configurações recarregadas da janela de ajustes", "Настройки перезагружены из окна настроек", "設定ウィンドウから設定を再読み込みしました", "Paramètres rechargés depuis la fenêtre de paramètres", "Einstellungen aus dem Einstellungsfenster neu geladen"}},
    {"%s tool selected", {"%s tool selected", "Herramienta %s seleccionada", "已选择 %s 工具", "%s उपकरण चुना गया", "تم اختيار أداة %s", "Ferramenta %s selecionada", "Инструмент «%s» выбран", "%s ツールを選択", "Outil %s sélectionné", "Werkzeug %s ausgewählt"}},
    {"Selection: %d x %d px", {"Selection: %d x %d px", "Selección: %d x %d px", "选区：%d x %d 像素", "चयन: %d x %d px", "تحديد: %d x %d بكسل", "Seleção: %d x %d px", "Выделение: %d x %d px", "選択範囲: %d x %d px", "Sélection : %d x %d px", "Auswahl: %d x %d px"}},
    {"Selection cleared", {"Selection cleared", "Selección borrada", "选区已清除", "चयन साफ़ किया गया", "تم مسح التحديد", "Seleção limpa", "Выделение снято", "選択範囲を解除", "Sélection effacée", "Auswahl aufgehoben"}},
    {"Filled selection", {"Filled selection", "Selección rellenada", "已填充选区", "चयन भरा गया", "تم تعبئة التحديد", "Seleção preenchida", "Выделение залито", "選択範囲を塗りつぶしました", "Sélection remplie", "Auswahl gefüllt"}},
    {"Generated noise", {"Generated noise", "Ruido generado", "已生成噪点", "शोर उत्पन्न", "تم توليد الضوضاء", "Ruído gerado", "Шум создан", "ノイズを生成しました", "Bruit généré", "Rauschen erzeugt"}},
    {"Generate Noise", {"Generate Noise", "Generar ruido", "生成噪点", "शोर उत्पन्न करें", "توليد ضوضاء", "Gerar ruído", "Создать шум", "ノイズ生成", "Générer du bruit", "Rauschen erzeugen"}},
    {"Density", {"Density", "Densidad", "密度", "घनत्व", "الكثافة", "Densidade", "Плотность", "密度", "Densité", "Dichte"}},
    {"Apply to", {"Apply to", "Aplicar a", "应用于", "इस पर लागू करें", "تطبيق على", "Aplicar a", "Применить к", "適用先", "Appliquer à", "Anwenden auf"}},
    {"Whole canvas", {"Whole canvas", "Lienzo completo", "整个画布", "पूरा कैनवास", "اللوحة كاملة", "Tela inteira", "Весь холст", "キャンバス全体", "Toile entière", "Ganze Leinwand"}},
    {"Active selection", {"Active selection", "Selección activa", "活动选区", "सक्रिय चयन", "التحديد النشط", "Seleção ativa", "Активное выделение", "アクティブな選択範囲", "Sélection active", "Aktive Auswahl"}},
    {"Apply", {"Apply", "Aplicar", "应用", "लागू करें", "تطبيق", "Aplicar", "Применить", "適用", "Appliquer", "Anwenden"}},
    {"Select All", {"Select All", "Seleccionar todo", "全选", "सभी चुनें", "تحديد الكل", "Selecionar tudo", "Выделить всё", "すべて選択", "Tout sélectionner", "Alles auswählen"}},
    {"Clear Selection", {"Clear Selection", "Borrar selección", "清除选区", "चयन साफ़ करें", "مسح التحديد", "Limpar seleção", "Снять выделение", "選択解除", "Effacer la sélection", "Auswahl aufheben"}},
    {"Fill Selection", {"Fill Selection", "Rellenar selección", "填充选区", "चयन भरें", "تعبئة التحديد", "Preencher seleção", "Залить выделение", "選択範囲を塗る", "Remplir la sélection", "Auswahl füllen"}},
    {"Generate Noise...", {"Generate Noise...", "Generar ruido...", "生成噪点...", "शोर उत्पन्न करें...", "توليد ضوضاء...", "Gerar ruído...", "Создать шум...", "ノイズ生成...", "Générer du bruit...", "Rauschen erzeugen..."}},
    {"Shortcuts", {"Shortcuts", "Atajos", "快捷键", "शॉर्टकट", "اختصارات", "Atalhos", "Горячие клавиши", "ショートカット", "Raccourcis", "Tastenkürzel"}},
    {"About PXelementa", {"About PXelementa", "Acerca de PXelementa", "关于 PXelementa", "PXelementa के बारे में", "حول PXelementa", "Sobre PXelementa", "О PXelementa", "PXelementa について", "À propos de PXelementa", "Über PXelementa"}},
    {"Quit", {"Quit", "Salir", "退出", "बंद करें", "خروج", "Sair", "Выход", "終了", "Quitter", "Beenden"}},
    {"Language", {"Language", "Idioma", "语言", "भाषा", "اللغة", "Idioma", "Язык", "言語", "Langue", "Sprache"}},
    {"Open project", {"Open project", "Abrir proyecto", "打开项目", "प्रोजेक्ट खोलें", "فتح مشروع", "Abrir projeto", "Открыть проект", "プロジェクトを開く", "Ouvrir un projet", "Projekt öffnen"}},
    {"Save project as", {"Save project as", "Guardar proyecto como", "项目另存为", "प्रोजेक्ट इस रूप में सहेजें", "حفظ المشروع باسم", "Salvar projeto como", "Сохранить проект как", "プロジェクトを名前を付けて保存", "Enregistrer le projet sous", "Projekt speichern unter"}},
    {"Could not save project", {"Could not save project", "No se pudo guardar el proyecto", "无法保存项目", "प्रोजेक्ट सहेजा नहीं जा सका", "تعذر حفظ المشروع", "Não foi possível salvar o projeto", "Не удалось сохранить проект", "プロジェクトを保存できませんでした", "Impossible d'enregistrer le projet", "Projekt konnte nicht gespeichert werden"}},
    {"Could not export PNG", {"Could not export PNG", "No se pudo exportar PNG", "无法导出 PNG", "PNG निर्यात नहीं हो सका", "تعذر تصدير PNG", "Não foi possível exportar PNG", "Не удалось экспортировать PNG", "PNG を書き出せませんでした", "Impossible d'exporter le PNG", "PNG konnte nicht exportiert werden"}},
    {"Could not open project", {"Could not open project", "No se pudo abrir el proyecto", "无法打开项目", "प्रोजेक्ट खोला नहीं जा सका", "تعذر فتح المشروع", "Não foi possível abrir o projeto", "Не удалось открыть проект", "プロジェクトを開けませんでした", "Impossible d'ouvrir le projet", "Projekt konnte nicht geöffnet werden"}},
    {"All files", {"All files", "Todos los archivos", "所有文件", "सभी फ़ाइलें", "كل الملفات", "Todos os arquivos", "Все файлы", "すべてのファイル", "Tous les fichiers", "Alle Dateien"}},
    {"TGA projects (*.tga)", {"TGA projects (*.tga)", "Proyectos TGA (*.tga)", "TGA 项目 (*.tga)", "TGA प्रोजेक्ट (*.tga)", "مشاريع TGA (*.tga)", "Projetos TGA (*.tga)", "Проекты TGA (*.tga)", "TGA プロジェクト (*.tga)", "Projets TGA (*.tga)", "TGA-Projekte (*.tga)"}},
    {"PNG images (*.png)", {"PNG images (*.png)", "Imágenes PNG (*.png)", "PNG 图像 (*.png)", "PNG छवियाँ (*.png)", "صور PNG (*.png)", "Imagens PNG (*.png)", "Изображения PNG (*.png)", "PNG 画像 (*.png)", "Images PNG (*.png)", "PNG-Bilder (*.png)"}},
    {"Untitled", {"Untitled", "Sin título", "未命名", "अनाम", "بلا عنوان", "Sem título", "Без названия", "無題", "Sans titre", "Unbenannt"}},
};

static int g_language = 0;

const char *pf_ui_language_code(int index) {
    if (index < 0 || index >= PF_LANGUAGE_COUNT) {
        return "en";
    }
    return k_language_codes[index];
}

const char *pf_ui_language_native_name(int index) {
    if (index < 0 || index >= PF_LANGUAGE_COUNT) {
        return "English";
    }
    return k_language_names[index];
}

int pf_language_index(const char *code) {
    if (!code) {
        return 0;
    }
    for (int i = 0; i < PF_LANGUAGE_COUNT; i++) {
        if (strcmp(code, k_language_codes[i]) == 0) {
            return i;
        }
    }
    return -1;
}

bool pf_language_valid(const char *code) {
    return pf_language_index(code) >= 0;
}

void pf_i18n_set_language(const char *code) {
    int index = pf_language_index(code);
    g_language = index < 0 ? 0 : index;
}

const char *pf_i18n_language(void) {
    return k_language_codes[g_language];
}

const char *pf_tr(const char *english) {
    if (!english || g_language == 0) {
        return english ? english : "";
    }
    for (size_t i = 0; i < sizeof(k_translations) / sizeof(k_translations[0]); i++) {
        if (strcmp(k_translations[i].english, english) == 0) {
            return k_translations[i].text[g_language];
        }
    }
    return english;
}
