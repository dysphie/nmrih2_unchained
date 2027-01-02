// made of the game's own widgets. game thread only
#pragma once

namespace page {
using native::Do;
using native::N;

enum H : uint8_t { Fill, Left, Center, Right };

enum V : uint8_t { VFill, Top, Middle, Bottom };

enum Look : uint8_t { Shown, Collapsed, Hidden, NoHit, OnlyChildren };

struct Pad {
    float l = 0, t = 0, r = 0, b = 0;
};

struct Tab {
    uint64_t id;
    void* text[2];
    bool disabled;
    void* why[2];
    bool hidden;
    void *cls, *button, *widget;
};

static_assert(sizeof(Tab) == 0x50);  // FKTabHeaderInfo

struct Row {
    void *check = nullptr, *button = nullptr, *line = nullptr, *body = nullptr;
    std::wstring id;
    bool on = false;
    int lit = -1;
};

struct Option {
    void* w = nullptr;
    bool isBool = false, fresh = true;
    double shown = 0;
};  // fresh: the game resets a widget when it first appears, so set the value after that

static struct {
    void *home = nullptr, *header = nullptr, *switcher = nullptr, *tree = nullptr, *player = nullptr, *root = nullptr,
         *list = nullptr, *side = nullptr, *add = nullptr, *status = nullptr, *heading = nullptr,
         *panel = nullptr;
    bool failed = false, sure = false;
    std::vector<Row> rows, needs;
    std::vector<Option> options;
    std::map<void*, int> buttons;
    std::wstring listKey, sideKey, statusText;
    std::map<std::string, void*> parts;

    struct Late {
        void* text;
        const float* colour;
        std::wstring words;
    };

    std::vector<Late> tints;
} g;  // tints: colours and headings only stick after it first appeared

static std::vector<int> g_clicked;
static ULONGLONG g_polled;
static constexpr float kScript[] = {0.05f, 0.58f, 0.37f}, kCore[] = {0.81f, 0.37f, 0.04f},
                       kBad[] = {0.7f, 0.03f, 0.02f}, kDim[] = {0.3f, 0.3f, 0.29f},
                       kAlarm[] = {1.f, 0.3f, 0.22f};  // teal, amber and red

enum { Remove = -1, Visit = -2, Folder = -3 };

// the result ends up in the block, at the given place
struct Block {
    alignas(16) uint8_t b[0x100]{};

    template <class T>
    T get(int at) const {
        T v;
        memcpy(&v, b + at, sizeof v);
        return v;
    }

    template <class T>
    void put(int at, const T& v) {
        static_assert(std::is_trivially_copyable_v<T>);
        memcpy(b + at, &v, sizeof v);
    }
};

template <class... A>
static Block Ask(void* o, const char* f, const A&... a) {
    Block k;
    int at = 0;
    ((at = (at + int(alignof(A)) - 1) & -int(alignof(A)), k.put(at, a), at += int(sizeof(A))), ...);
    if (o) Do(o, f, k.b);
    return k;
}

// borrows the functions below for widgets outside the home screen
struct Lend {
    std::map<std::string, void*>& parts;
    void *home = g.home, *tree = g.tree, *player = g.player;

    Lend(std::map<std::string, void*>& to, void* itsTree, void* itsPlayer) : parts(to) {
        std::swap(g.parts, parts);
        g.home = g.player = itsPlayer;
        g.tree = itsTree;
    }

    ~Lend() {
        std::swap(g.parts, parts);
        g.home = home;
        g.tree = tree;
        g.player = player;
    }
};

// with a skill slot free the game jumps to CHARACTER after a while. there's always one free now, so for a moment it
// finds no tabs to jump to
static ULONGLONG g_stayHome;
static void (*g_selectTab)(void*, void*, void*);

static void hkSelectTab(void* header, void* frame, void* result) {
    int& count = At<int>(header, off::TabsRegistered + 8);
    const int had = count;
    if (GetTickCount64() < g_stayHome) count = 0;
    g_selectTab(header, frame, result);
    count = had;
}

static void StayHome() {
    g_stayHome = GetTickCount64() + 5000;
    if (g_selectTab) return;
    const uint64_t name = N("SelectTabByID"), cls = N("KTabHeaderWidget");
    void* const f = native::Each([&](void* o, char*) {
        return native::NameOf(o) == name && native::Outer(o) && native::NameOf(native::Outer(o)) == cls;
    });
    if (!f) return;
    g_selectTab = At<void (*)(void*, void*, void*)>(f, off::FunctionCode);
    At<void*>(f, off::FunctionCode) = reinterpret_cast<void*>(hkSelectTab);
}

static void Say(void* o, const char* f, const std::wstring& t) {
    const FTextValue v(t);
    Block k;
    memcpy(k.b, &v, 16);
    if (o) Do(o, f, k.b);
}

static void* Part(const char* n) {
    const auto i = g.parts.find(n);
    return i == g.parts.end() ? nullptr : i->second;
}

static bool Gather(const char* who, const std::vector<const char*>& needed) {
    static const char* const art[] = {"MI_UI_PopUp_NarratorBG", "MI_UI_PopUp_Background", "MI_UI_CharacterName_Backdrop",
                                      "MI_UI_Label_Bg", "T_UI_Lock_Icon"};
    std::map<uint64_t, const char*> want, pictures;
    for (auto* n : needed) want[N(n)] = n;
    for (auto* n : art) pictures[N(n)] = n;
    want[N("W_Button_MapSelection_C")] = "W_Button_MapSelection_C";  // no cards, no grid. cope
    const uint64_t cls = N("Class"), bp = N("WidgetBlueprintGeneratedClass"), bpc = N("BlueprintGeneratedClass"),
                   material = N("MaterialInstanceConstant"), texture = N("Texture2D");
    native::Each([&](void* o, char*) {
        const uint64_t n = native::NameOf(o), c = native::ClassOf(o);
        if (const auto i = pictures.find(n); i != pictures.end() && (c == material || c == texture))
            g.parts[i->second] = o;
        if (const auto i = want.find(n); i != want.end())
            if (c == cls || c == bp || c == bpc || !strncmp(i->second, "Default__", 9)) g.parts[i->second] = o;
        return false;
    });
    for (auto* n : needed)
        if (!Part(n)) {
            Log("%s: the game has no %s", who, n);
            return false;
        }
    return true;
}

static void* New(const char* cls) {
    return Ask(Part("Default__GameplayStatics"), "SpawnObject", Part(cls), g.tree).get<void*>(0x10);
}

static void* Make(const char* cls) {
    return Ask(Part("Default__WidgetBlueprintLibrary"), "Create", g.home, Part(cls), g.player).get<void*>(0x18);
}

static void* Put(void* panel, void* w, Pad p = {}, H h = Fill, V v = VFill, float fill = 0) {
    if (!panel || !w) return nullptr;
    void* slot = Ask(panel, "AddChild", w).get<void*>(8);
    if (!slot) return nullptr;
    Ask(slot, "SetPadding", p);
    Ask(slot, "SetHorizontalAlignment", uint8_t(h));
    Ask(slot, "SetVerticalAlignment", uint8_t(v));
    if (fill > 0) {
        struct {
            float n;
            uint8_t rule;
        } s{fill, 1};

        Ask(slot, "SetSize", s);
    }
    return slot;
}

static void* Place(void* canvas, void* w, float x, float y, float right, float bottom, double ax, double ay, double bx,
                   double by, double px = 0) {
    struct {
        float o[4];
        double a[4], p[2];
    } l{{x, y, right, bottom}, {ax, ay, bx, by}, {px, 0}};

    void* slot = Ask(canvas, "AddChild", w).get<void*>(8);
    Ask(slot, "SetLayout", l);
    return slot;
}

static void* Sized(void* w, float width, float height, H h = Fill, V v = VFill) {
    void* s = New("SizeBox");
    if (width > 0) Ask(s, "SetWidthOverride", width);
    if (height > 0) Ask(s, "SetHeightOverride", height);
    Put(s, w, {}, h, v);
    return s;
}

static void* Words(const std::wstring& t, const char* style, bool wrap = false) {
    void* w = New("CommonTextBlock");
    Ask(w, "SetStyle", Part(style));
    Say(w, "SetText", t);
    if (wrap) Ask(w, "SetAutoWrapText", true);
    return w;
}

static void* Heading(const std::wstring& t) {
    void* w = Make("WBP_Inventory_Divider_C");
    Say(w, "SetDividerText", t);
    return w;
}

static void* Push(const std::wstring& t, int id) {
    void* w = Make("W_Button_Primary_C");
    Say(w, "SetButtonText", t);
    g.buttons[w] = id;
    return w;
}

static void Enable(void* w, bool on) { Ask(w, "SetIsEnabled", on); }

static void Show(void* w, bool on, Look look = Shown) { Ask(w, "SetVisibility", uint8_t(on ? look : Collapsed)); }

static void Tip(void* w, const std::wstring& t) {
    void *tip = New("Overlay"), *box = New("SizeBox");
    Ask(box, "SetMaxDesiredWidth", 512.f);
    Put(box, Words(t, "CSS_BodyText_C", true), {16, 16, 16, 16});
    Put(tip, Make("W_Tooltip_Bg_C"));  // the game's whole tooltip comes with an arrow that points nowhere
    Put(tip, box);
    Ask(w, "SetToolTip", tip);
    Show(w, true);  // or the mouse goes right through it
}

static void* Checkbox(bool on, bool enabled, void** out) {
    void *w = *out = Make("W_Option_CheckBox_C"), *big = New("ScaleBox");
    Ask(w, "SetChecked", on);
    Enable(w, enabled);
    Put(big, w, {}, Center, Middle);
    return Sized(big, 34, 34);
}

static void Mark(void* plate, bool chosen) {
    Ask(plate, "SetRenderOpacity", chosen ? 1.f : 0.4f);
    if (Ask(plate, "GetSelected").get<bool>(0) != chosen) Ask(plate, "SetIsSelected", chosen, false);
}

static void* Import(const std::wstring& file);

static void* Texture(const std::wstring& id, const std::wstring& name, const std::wstring& thumb) {
    static std::map<std::wstring, uint64_t> made;
    const std::wstring dir = g_root + L"\\cache", file = dir + L"\\" + id + L".png";
    const uint64_t stamp = (thumb.empty() ? 0 : Stamp(thumb)) + 1;
    if (made[id] != stamp) {
        CreateDirectoryW(dir.c_str(), nullptr);
        if (!picture::Thumbnail(name, thumb, file, 112)) return nullptr;
        made[id] = stamp;
    }
    return Import(file);
}

static void* Shot(void* texture) {
    if (!texture) return nullptr;
    void* i = New("Image");
    Ask(i, "SetBrushFromTexture", texture, false);
    return i;
}

static void* Import(const std::wstring& file) {
    std::wstring path = file;
    Block k;
    k.put(0, g.home);
    k.put(8, FString{path.data(), int(path.size()) + 1, int(path.size()) + 1});
    Do(Part("Default__KismetRenderingLibrary"), "ImportFileAsTexture2D", k.b);
    return k.get<void*>(0x18);
}

static void* Property(void* type, const char* name) {
    const uint64_t n = N(name);
    for (void* c = type; c; c = At<void*>(c, off::StructSuper))
        for (void* q = At<void*>(c, off::StructProperties); q; q = At<void*>(q, off::PropertyNext))
            if (At<uint64_t>(q, off::PropertyName) == n) return q;
    return nullptr;
}

// 0 if it has none
static int Field(void* w, const char* name) {
    void* p = Property(At<void*>(w, off::ObjectClass), name);
    return p ? At<int>(p, off::PropertyOffset) : 0;
}

// whole numbers unless told how many digits its steps have
static void Digits(void* slider, double step) {
    int n = 0;
    for (double v = step; n < 3 && std::abs(v - std::round(v)) > 1e-6; ++n) v *= 10;
    if (const int at = Field(slider, "FractionDigits")) At<int>(slider, at) = n;
}

static double Above(double v, double step) {
    return v + step * 0.001;
}  // it rounds down to a step: 0.6 would become 0.5

static bool IsA(void* o, uint64_t cls) {
    int depth = 32;
    for (void* c = At<void*>(o, off::ObjectClass); c && depth--; c = At<void*>(c, off::StructSuper))
        if (native::NameOf(c) == cls) return true;
    return false;
}

// W_Option_Slider_C's inner USlider leaves MouseUsesStep=false, so mouse drags interpolate per pixel.
// Enable MouseUsesStep and sync the mapped StepSize to the live Slate SSlider so dragging steps natively.
static void EnableMouseStep(void* optionWidget, double min, double max, double step) {
    if (!optionWidget || step <= 0 || max <= min) return;
    const uint64_t sliderCls = N("Slider");
    void* slider = native::Each([&](void* o, char*) {
        return !(At<int>(o, off::ObjectFlags) & 0x10) && IsA(o, sliderCls) && native::Inside(o, optionWidget, 6);
    });
    if (!slider) return;
    const int minOff = Field(slider, "MinValue"), maxOff = Field(slider, "MaxValue");
    const int stepOff = Field(slider, "StepSize"), mouseOff = Field(slider, "MouseUsesStep");
    if (!minOff || !maxOff || !stepOff || !mouseOff) return;
    const float sMin = At<float>(slider, minOff), sMax = At<float>(slider, maxOff);
    const float mapped = (sMax > sMin) ? float(step * (double(sMax) - double(sMin)) / (max - min)) : float(step);
    if (mapped <= 0.f) return;
    At<uint8_t>(slider, mouseOff) = 1;
    At<float>(slider, stepOff) = mapped;
    At<void (*)(void*)>(At<void*>(slider, 0), off::VtSynchronizeProperties)(slider);
    Ask(slider, "SetStepSize", mapped);
}

constexpr float kFrom = 788, kRight = 84;  // from the list to the edge of the page

static float Room() {
    RECT r{0, 0, 1920, 1080};
    GetClientRect(g_window, &r);
    return std::clamp(std::max(1920.f, r.right * 1080.f / std::max(1L, r.bottom)) - kFrom - kRight, 400.f, 2400.f);
}  // the game fits 1920x1080 into any window and adds what's left over

static void* Drawn(const std::wstring& name, const std::wstring& shows,
                   const std::function<bool(const std::wstring&)>& draw) {
    static std::map<std::wstring, std::wstring> made;
    const std::wstring dir = g_root + L"\\cache", file = dir + L"\\" + name + L".png";
    if (const auto old = made.find(name); old == made.end() || old->second != shows) {
        CreateDirectoryW(dir.c_str(), nullptr);
        if (!draw(file)) return nullptr;
        made[name] = shows;
    }
    return Shot(Import(file));
}

static void Paint(void* image, float red, float green, float blue, float a) {
    struct {
        float c[4];
    } c{{red, green, blue, a}};

    Ask(image, "SetColorAndOpacity", c);
}

static void* Tint(float red, float green, float blue, float a, const char* material = nullptr) {
    void* i = New("Image");
    if (material && Part(material)) Ask(i, "SetBrushFromMaterial", Part(material));
    Paint(i, red, green, blue, a);
    return i;
}

static void* Paper(void* content, Pad pad) {
    void* all = New("Overlay");
    Put(all, Tint(0, 0, 0, 0.92f));
    Put(all, Tint(0.062f, 0.003f, 0, 1, "MI_UI_PopUp_NarratorBG"));
    Put(all, Tint(0, 0, 0, 0.5f, "MI_UI_PopUp_Background"));
    Put(all, content, pad);
    return all;
}

// an empty popup on the screen, to fill with whatever
static void* Blank(void*& tree) {
    void* made = Make("W_Header_Popup_C");
    const uint64_t cls = N("WidgetTree");
    tree = made ? native::Each([&](void* o, char*) { return native::ClassOf(o) == cls && native::Outer(o) == made; })
                : nullptr;
    g.tree = tree;
    return tree ? made : nullptr;
}

static void* Picture(const Mod& m) { return Shot(Texture(m.id, m.name, m.thumb)); }

// the game's button plate, with our stuff on top that lets clicks through
static void* Line(void* picture, const std::wstring& name, const std::wstring& below, const std::wstring& right, int id,
                  bool chosen, void** button, const float* tint = nullptr) {
    void *all = New("Overlay"), *plate = Make("W_ButtonBase_C"), *over = New("HorizontalBox"),
         *text = New("VerticalBox");
    Say(plate, "SetButtonText", L" ");
    Ask(plate, "SetIsSelectable", true);
    Ask(plate, "SetIsInteractableWhenSelected", true);
    Mark(plate, chosen);
    g.buttons[plate] = id;
    if (button) *button = plate;
    if (picture) Put(over, Sized(picture, 56, 56), {8, 0, 0, 0}, Left, Middle);
    Put(text, Words(name, "CSS_Inventory_Title_C"));
    if (!below.empty()) Put(text, Words(below, "CSS_BodyText_14_C"));
    Put(over, text, {16, 0, 8, 0}, Fill, Middle, 1);
    if (!right.empty()) {
        void* t = Words(right, "CSS_BodyText_14_C");
        if (tint) g.tints.push_back({t, tint});
        Put(over, t, {0, 0, 20, 0}, Right, Middle);
    }
    Show(over, true, NoHit);
    Put(all, plate);
    Put(all, over);
    return Sized(all, 0, 72);
}

static void* Grip() {
    void* all = New("VerticalBox");
    for (int i = 0; i < 3; ++i) Put(all, Sized(Tint(1, 1, 1, 0.3f), 14, 2), {0, 2, 0, 2});
    return all;
}

static const wchar_t* Kind(const Mod& m) {
    return m.native ? L"C++" : m.paks.empty() ? L"LUAU" : lang::T(L"mods.tag.pak", L"PAK");
}

static void FillList() {
    const auto& s = g_ui.s;
    Ask(g.list, "ClearChildren");
    g.rows.clear();
    g.tints.clear();
    std::erase_if(g.buttons, [](auto& b) { return b.second >= ui::Mod; });
    int n = 0;
    for (auto& m : g_mods) {
        if (m.hidden) break;  // they come last
        Row r;
        r.id = m.id;
        r.on = m.enabled;
        const std::wstring wrong = lang::Error(m.error.empty() ? needs::Lacks(m) : m.error);
        void* line = r.line = New("HorizontalBox");
        if (!g_session.on) Put(line, Grip(), {0, 0, 14, 0}, Left, Middle);
        void* check = Checkbox(r.on, !m.locked && (m.enabled || wrong.empty()), &r.check);
        Put(line, check, {0, 0, 16, 0}, Left, Middle);
        r.body = Line(Picture(m), m.Title(),
                      wrong.empty()
                          ? m.version + (m.locked ? std::wstring(L"   ") + lang::T(L"mods.tag.server", L"SERVER") : L"")
                          : wrong,
                      Kind(m), ui::Mod + n, s.mod == n, &r.button, m.Guarded() ? kCore : kScript);
        Put(line, r.body, {}, Fill, VFill, 1);
        Put(g.list, line, {0, 0, 12, 8});
        g.rows.push_back(r);
        ++n;
    }
}

namespace drag {
constexpr float kRow = 80;  // a line and the gap below it, on a page 1080 high

static struct {
    bool down = false, up = false, right = false, moved = false, looked = false;
    int x = 0, across = 0, from = 0, at = 0, row = -1, to = -1;
    float scroll = 0;
} g_now;

static ULONGLONG g_quiet;  // letting go of a row isn't a click on it

static void Mouse(UINT msg, WPARAM keys, LPARAM where) {
    const int y = short(HIWORD(where));
    if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK || msg == WM_RBUTTONDOWN) {
        g_now = {};
        (msg == WM_RBUTTONDOWN ? g_now.right : g_now.down) = true;
        g_now.x = g_now.across = short(LOWORD(where));
        g_now.from = g_now.at = y;
    } else if (g_now.down) {
        g_now.across = short(LOWORD(where));
        g_now.at = y;
        if (msg == WM_LBUTTONUP || !(keys & MK_LBUTTON)) {
            g_now.down = false;
            g_now.up = true;
        }
    }
}

static int Target(int row, float by, int rows) {
    return std::clamp(row + int(std::lround(by / kRow)), 0, std::max(0, rows - 1));
}

static void Shift(void* line, double y) {
    struct {
        double x, y;
    } v{0, y};

    Ask(line, "SetRenderTranslation", v);
}

// left, top, right, bottom on the screen
static std::array<double, 4> Box(void* w) {
    struct Shape {
        uint8_t b[56];
    };

    struct Point {
        double x, y;
    };

    void* lib = Part("Default__SlateBlueprintLibrary");
    const auto shape = Ask(w, "GetCachedGeometry").get<Shape>(0);
    const auto size = Ask(lib, "GetLocalSize", shape).get<Point>(56);
    const auto at = [&](Point p) { return Ask(lib, "LocalToViewport", g.home, shape, p).get<Point>(80); };
    const Point a = at({0, 0}), b = at(size);
    return {a.x, a.y, b.x, b.y};
}

static bool Over(void* w, int x, int y) {
    if (!w) return false;
    const auto b = Box(w);
    return x >= b[0] && x < b[2] && y >= b[1] && y < b[3];
}

// the new place when dropped, else -1
static int Step() {
    auto& d = g_now;
    const int n = int(g.rows.size());
    if (!std::exchange(d.looked, true)) {
        d.scroll = Ask(g.list, "GetScrollOffset").get<float>(0);
        for (int i = 0; i < n && Over(g.list, d.x, d.from); ++i)
            if (Over(g.rows[size_t(i)].line, d.x, d.from) && !Over(g.rows[size_t(i)].check, d.x, d.from)) d.row = i;
    }
    if (d.row < 0 || d.row >= n) {
        d = {};
        return -1;
    }
    RECT r{0, 0, 1920, 1080};
    GetClientRect(g_window, &r);
    const float unit = 1080.f / float(std::max(1L, r.bottom)), y = float(d.at) * unit;
    float scroll = Ask(g.list, "GetScrollOffset").get<float>(0);
    if (d.moved && d.down) {  // near an end the list moves along
        const float most = Ask(g.list, "GetScrollOffsetOfEnd").get<float>(0),
                    want = std::clamp(scroll + (y < 230   ? -10.f
                                                : y > 900 ? 10.f
                                                          : 0.f),
                                      0.f, std::max(0.f, most));
        if (want != scroll) Ask(g.list, "SetScrollOffset", scroll = want);
    }
    const float by = float(d.at - d.from) * unit + scroll - d.scroll;
    if (!d.moved && std::abs(by) >= 10) d.moved = true;
    if (!d.moved) {
        if (d.up) d = {};
        return -1;
    }
    const int to = Target(d.row, by, n), row = d.row;
    const bool drop = d.up;
    for (int i = 0; i < n; ++i) {
        void* line = g.rows[size_t(i)].line;
        if (i == row) {
            Shift(line, drop ? 0 : std::clamp(by, -kRow * float(row), kRow * float(n - 1 - row)));
            Ask(line, "SetRenderOpacity", drop ? 1.f : 0.7f);
        } else
            Shift(line, drop ? 0 : i > row && i <= to ? -kRow : i < row && i >= to ? kRow : 0);
    }
    if (!drop) return -1;
    g_quiet = GetTickCount64() + 200;
    const std::wstring id = g.rows[size_t(row)].id;
    d = {};
    if (to != row) MoveMod(id, to);
    return to;
}
}

static Mod* Chosen() {
    const int n = g_ui.s.mod;
    return n >= 0 && n < int(g_mods.size()) ? &*std::next(g_mods.begin(), n) : nullptr;
}

static void* Big(const std::wstring& t, float size, bool capitals) {
    struct Font {
        uint8_t b[96];
    };

    void *w = New("TextBlock"), *like = Words(L"", "CSS_Inventory_Title_C");
    if (const int at = Field(like, "Font")) {
        Font f = At<Font>(like, at);
        memcpy(f.b + off::FontSize, &size, sizeof size);
        Ask(w, "SetFont", f);
    }
    if (capitals) Ask(w, "SetTextTransformPolicy", uint8_t(2));
    Say(w, "SetText", t);
    return w;
}

static void* Section(const std::wstring& t) {
    void* w = Heading(t);
    if (const int at = Field(w, "Txt_Divider"))
        if (void* text = At<void*>(w, at)) g.tints.push_back({text, kBad, t});
    return w;
}

static void Tag(void* to, const std::wstring& word, const float* colour) {
    void *all = New("Overlay"), *text = Words(word, "CSS_BodyText_C");
    Put(all, Tint(colour[0], colour[1], colour[2], 1, "MI_UI_Label_Bg"));
    static const float white[4]{1, 1, 1, 1};
    g.tints.push_back({text, white});
    Put(all, text, {14, 4, 14, 4}, Center, Middle);
    Put(to, all, {0, 0, 8, 0});
}

// x: nullptr when it isn't here
static void* Slot(Mod* x, const std::wstring& name, const std::wstring& wrong, bool check) {
    void *all = New("Overlay"), *plate = Make("W_ButtonBase_C"), *over = New("HorizontalBox"),
         *text = New("VerticalBox");
    Say(plate, "SetButtonText", L" ");
    Show(plate, true, NoHit);
    if (void* i = x ? Picture(*x) : nullptr) Put(over, Sized(i, 84, 84), {14, 0, 0, 0}, Left, Middle);
    Put(text, Words(name, "CSS_Inventory_Title_C"));
    void* below = Words(!wrong.empty() ? wrong : x ? Kind(*x) : L"LUAU", "CSS_BodyText_14_C");
    g.tints.push_back({below, !wrong.empty() ? kAlarm : x && x->Guarded() ? kCore : kScript});
    Put(text, below, {0, 2, 0, 0});
    Put(over, text, {20, 0, 8, 0}, Fill, Middle, 1);
    Put(all, plate);
    if (x && check) {
        Row r;
        r.id = x->id;
        r.on = x->enabled;
        Put(over,
            Checkbox(r.on, !x->locked && (x->enabled || (x->error.empty() && needs::Lacks(*x).empty())), &r.check),
            {0, 0, 24, 0}, Right, Middle);
        g.needs.push_back(r);
    }
    Put(all, over);
    return Sized(all, 0, 108);
}

static void Slots(void* to, const wchar_t* title, const std::vector<void*>& slots) {
    if (slots.empty()) return;
    Put(to, Section(title), {0, 8, 12, 14});
    for (size_t i = 0; i < slots.size(); i += 2) {
        void* row = New("HorizontalBox");
        Put(row, slots[i], {0, 0, 9, 0}, Fill, VFill, 1);
        Put(row, i + 1 < slots.size() ? slots[i + 1] : New("SizeBox"), {9, 0, 12, 0}, Fill, VFill, 1);
        Put(to, row, {0, 0, 0, 14});
    }
}

// plain web addresses only, the mod wrote them
static bool Address(const std::wstring& url) {
    if (!url.starts_with(L"https://") && !url.starts_with(L"http://")) return false;
    return url.size() < 500 &&
           std::all_of(
               url.begin(), url.end(), [](wchar_t c) { return c > L' ' && c < 127 && !wcschr(L"\"'<>\\^`{|}", c); });
}

static void Title(void* to, const std::wstring& name, float room) {
    float units = 0;
    for (wchar_t c : name) units += c >= 0x2e80 ? 1.05f : 0.62f;
    const float most = units < 4.9f ? 62.f : 44.f, size = std::clamp(room * 0.75f / std::max(0.62f, units), 18.f, most);
    void* all = New("Overlay");
    if (Part("MI_UI_CharacterName_Backdrop"))
        Put(all, Sized(Tint(1, 1, 1, 1, "MI_UI_CharacterName_Backdrop"), 0, size * 1.5f), {-20, 0, -20, 0});
    Put(all, Big(name, size, true));
    Put(to, all, {}, Left);
}

static void FillSide() {
    Ask(g.side, "ClearChildren");
    g.options.clear();
    g.needs.clear();
    std::erase_if(g.buttons, [](auto& b) {
        return b.second == ui::ModReset || b.second == Remove || b.second == Visit || b.second == Folder;
    });
    const float room = Room();
    Show(g.panel, Chosen() != nullptr, OnlyChildren);
    Mod* m = Chosen();
    if (!m) return;
    {
        constexpr float square = 168;
        void *head = New("HorizontalBox"), *text = New("VerticalBox"), *by = New("HorizontalBox"),
             *tags = New("HorizontalBox");
        void* picture = Drawn(m->id + L"-large", m->name + L"|" + m->thumb + L"|" + std::to_wstring(Stamp(m->thumb)),
                              [&](auto& to) { return picture::Thumbnail(m->name, m->thumb, to, 336); });
        if (picture) Put(head, Sized(picture, square, square), {0, 0, 28, 0}, Left, Middle);
        Title(text, m->Title(), room - square - 28);
        for (auto& t : {m->version, m->author})
            if (!t.empty()) {
                void* w = Words(t, "CSS_Inventory_Title_C");
                g.tints.push_back({w, kDim});
                Put(by, w, {0, 0, 24, 0});
            }
        Put(text, by, {0, 4, 0, 12});
        static constexpr float teal[] = {0.01f, 0.13f, 0.085f}, amber[] = {0.27f, 0.07f, 0.005f},
                               grey[] = {0.06f, 0.06f, 0.057f};
        Tag(tags, Kind(*m), m->Guarded() ? amber : teal);
        if (m->native && !m->paks.empty()) Tag(tags, lang::T(L"mods.tag.pak", L"PAK"), amber);
        if (m->side != Mod::Client) Tag(tags, lang::T(L"mods.tag.server", L"SERVER"), grey);
        if (m->side != Mod::Host) Tag(tags, lang::T(L"mods.tag.client", L"CLIENT"), grey);
        Put(text, tags);
        Put(head, text, {}, Fill, Middle, 1);
        Put(g.side, head, {0, 0, 0, 24});
    }
    if (!m->about.empty())
        Put(g.side, Sized(Words(m->In(L"mod.description", m->about), "CSS_BodyText_C", true), std::min(room, 760.f), 0),
            {0, 0, 0, 22}, Left);
    void* scroll = New("ScrollBox");
    Put(g.side, scroll, {}, Fill, VFill, 1);
    {
        std::vector<void*> needed, against;
        for (auto& n : m->needs) {
            Mod* x = needs::Find(n.id);
            const bool fits = needs::Fits(n, x);
            needed.push_back(Slot(x, (x ? x->Title() : n.id) + (n.least.empty() ? L"" : L" " + n.least + L"+"),
                                  !x      ? lang::T(L"mods.not_installed", L"Not installed")
                                  : !fits ? x->version
                                          : L"",
                                  true));
        }
        for (auto& n : m->conflicts)
            if (Mod* x = needs::Find(n.id)) against.push_back(Slot(x, x->Title(), L"", true));
        Slots(scroll, lang::T(L"mods.requires", L"REQUIRES"), needed);
        Slots(scroll, lang::T(L"mods.conflicts", L"CONFLICTS"), against);
    }
    if (!m->settings.empty()) {
        Put(scroll, Section(lang::T(L"mods.settings", L"SETTINGS")), {0, 8, 12, 6});
        const size_t columns = room > 900 && m->settings.size() > 4 ? 2 : 1,
                     each = (m->settings.size() + columns - 1) / columns;
        const float width = (room - 12) / float(columns) - (columns > 1 ? 24.f : 0.f);
        void* both = New("HorizontalBox");
        std::vector<void*> column;
        for (size_t i = 0; i < columns; ++i) {
            column.push_back(New("VerticalBox"));
            Put(both, column.back(), {i ? 24.f : 0.f, 0, i + 1 < columns ? 24.f : 12.f, 0}, Fill, Top, 1);
        }
        for (size_t i = 0; i < m->settings.size(); ++i) {
            auto& t = m->settings[i];
            Option o;
            o.isBool = t.isBool;
            o.shown = t.value;
            void* line = New("HorizontalBox");
            void* name = Words(m->In(L"setting." + t.key + L".label", t.label), "CSS_BodyText_C");
            if (!t.help.empty()) Tip(name, m->In(L"setting." + t.key + L".help", t.help));
            Put(line, name, {0, 0, 8, 0}, Fill, Middle, 1);
            if (t.isBool) {
                void* check = Checkbox(t.value != 0, !Fixed(*m), &o.w);
                Put(line, check, {}, Right, Middle);
            } else {
                o.w = Make("W_Option_Slider_C");
                Put(line, Sized(o.w, std::round(std::max(230.f, width * 0.5f)), 0), {}, Right, Middle);
            }
            Enable(o.w, !Fixed(*m));
            Put(column[i / each], Sized(line, 0, 46), {0, 0, 0, 2});
            g.options.push_back(o);
        }
        Put(scroll, both);
    }
    void* row = New("HorizontalBox");
    if (Address(m->url)) {
        void* w = Push(lang::T(L"mods.website", L"WEBSITE"), Visit);
        Tip(w, m->url);
        Put(row, w, {0, 0, 16, 0});
    }
    if (!m->settings.empty() && !Fixed(*m))
        Put(row, Push(lang::T(L"mods.reset", L"RESET"), ui::ModReset), {0, 0, 16, 0});
    if (!m->removed) Put(row, Push(lang::T(L"mods.open_folder", L"OPEN FOLDER"), Folder), {0, 0, 16, 0});
    if (!addon::BuiltIn(m->id) && !m->removed)
        Put(row, Push(g.sure ? lang::T(L"mods.confirm", L"CONFIRM") : lang::T(L"mods.remove", L"REMOVE"), Remove),
            {0, 0, 16, 0});
    Put(g.side, row, {0, 16, 0, 8}, Left);
}

// the launcher's pick goes into the game's own option, or that one would win. once, so changing it in game still counts
static void TakeLanguage(void* library) {
    std::wstring want = Ini(MainIni(), L"Launcher", L"Language");
    if (want.empty()) return;
    void* user = native::Each([](void* o, char*) { return native::Made(o, N("KPersistentUser")); });
    void* games = native::Each([](void* o, char*) { return native::NameOf(o) == N("Default__GameplayStatics"); });
    void* options = user ? Property(At<void*>(user, off::ObjectClass), "Interface") : nullptr;
    void* language = options ? Property(At<void*>(options, off::PropertyStruct), "Language") : nullptr;
    if (!language) return;
    SetF(&At<FString>(user, At<int>(options, off::PropertyOffset) + At<int>(language, off::PropertyOffset)), want);
    std::wstring slot = L"SaveGame";
    auto text = [](std::wstring& t) { return FString{t.data(), int(t.size()) + 1, int(t.size()) + 1}; };
    Ask(library, "SetCurrentLanguageAndLocale", text(want), true);
    Ask(games, "SaveGameToSlot", user, text(slot), 0);
    WritePrivateProfileStringW(L"Launcher", L"Language", nullptr, MainIni().c_str());
    g_mainStamp = Stamp(MainIni());
    Log("language: %s", Narrow(want).c_str());
}

// true when the game has switched to another language. it goes by its options, on a first start by windows
static bool NewLanguage() {
    static void* const library = native::Each(
        [](void* o, char*) { return native::NameOf(o) == N("Default__KismetInternationalizationLibrary"); });
    TakeLanguage(library);
    const auto r = Ask(library, "GetCurrentLanguage").get<FString>(0);
    const std::wstring now = FromF(&r);
    Game<void (*)(void*)>(off::Free)(r.data);
    if (now == lang::g_code) return false;
    lang::Load(g_root, now);
    for (Mod& m : g_mods) m.words = lang::Read(m.dir);
    return true;
}

static bool Build(void* (*servers)()) {
    static const std::vector<const char*> needed{"CanvasPanel", "VerticalBox", "HorizontalBox", "Overlay", "SizeBox",
                                                 "ScrollBox", "ScaleBox", "Image", "EditableText", "BackgroundBlur",
                                                 "W_Header_Popup_C", "W_Tooltip_Bg_C", "TextBlock", "CommonTextBlock",
                                                 "W_Option_CheckBox_C", "W_Option_Slider_C", "W_ButtonBase_C",
                                                 "W_Button_Primary_C", "WBP_Inventory_Divider_C",
                                                 "CSS_Inventory_Title_C", "CSS_BodyText_C", "CSS_BodyText_14_C",
                                                 "Default__GameplayStatics", "Default__WidgetBlueprintLibrary",
                                                 "Default__KismetRenderingLibrary",
                                                 "Default__SlateBlueprintLibrary"};
    const uint64_t header = N("W_MainMenu_TabHeader"), tabs = N("TabSwitcher");
    native::Each([&](void* o, char*) {
        const uint64_t n = native::NameOf(o);
        if ((n == header || n == tabs) && native::Inside(o, g.home, 2)) (n == header ? g.header : g.switcher) = o;
        return false;
    });
    if (!g.header || !g.switcher) return false;
    if (!Gather("mods tab", needed)) {
        g.failed = true;
        return false;
    }
    const Tab* have = At<Tab*>(g.header, off::TabsRegistered);
    const int count = At<int>(g.header, off::TabsRegistered + 8);
    if (!count) return false;
    bool home = false;
    if (have && count > 0 && count < 9)
        for (int i = 0; i < count; ++i) home |= have[i].id == N("Home") && have[i].cls && have[i].widget;
    if (!home) {
        Log("mods tab: the tabs are not as expected");
        g.failed = true;
        return false;
    }
    g.tree = native::Outer(g.header);
    g.player = Ask(g.home, "GetOwningPlayer").get<void*>(0);
    g.root = New("CanvasPanel");
    if (!g.root) {
        g.failed = true;
        return false;
    }
    void* shade = Tint(0, 0, 0, 0.55f);
    Show(shade, true, NoHit);
    Place(g.root, shade, 0, 0, 0, 0, 0, 0, 1, 1);
    void *left = New("VerticalBox"), *below = New("HorizontalBox");
    g.panel = New("CanvasPanel");
    g.side = New("VerticalBox");
    if (void* dusk = Drawn(L"dusk", L"", picture::Dusk)) {
        Show(dusk, true, NoHit);
        Place(g.panel, dusk, kFrom - 88, 0, 0, 0, 0, 0, 1, 1);
    }
    Place(g.panel, g.side, kFrom, 60, kRight, 78, 0, 0, 1, 1);
    Place(g.root, g.panel, 0, 0, 0, 0, 0, 0, 1, 1);
    Place(g.root, left, 80, 48, 640, 90, 0, 0, 0, 1);
    Show(g.panel, false);
    g.heading = Heading(L"");
    Put(left, g.heading, {0, 0, 0, 16});
    g.list = New("ScrollBox");
    Put(left, g.list, {}, Fill, VFill, 1);
    g.add = Push(lang::T(L"mods.add", L"ADD MOD"), ui::ModAdd);
    Put(below, g.add, {8, 8, 8, 8});
    g.status = Words(L"", "CSS_BodyText_C");
    Put(below, g.status, {16, 0, 0, 0}, Left, Middle, 1);
    Put(left, below);
    void* const other = servers();
    const FTextValue &name = *new FTextValue(lang::T(L"tab.mods", L"Mods")),
                     &name2 = *new FTextValue(lang::T(L"tab.servers", L"Servers"));  // the tabs hold on to them
    std::vector<Tab> all(have, have + count);
    std::erase_if(all, [](auto& t) {  // ours, in the language before
        const bool old = t.id == N("UnchainedServers") || t.id == N("UnchainedMods");
        if (old) Ask(t.widget, "RemoveFromParent");
        return old;
    });
    for (auto& t : all) t.button = nullptr;
    auto add = [&](const char* id, const FTextValue& text, void* root) {
        Ask(g.switcher, "AddChild", root);
        Tab t = all[0];
        t.id = N(id);
        memcpy(t.text, &text, 16);
        t.disabled = t.hidden = false;
        t.widget = root;
        all.push_back(t);
    };
    add("UnchainedServers", name2, other);
    add("UnchainedMods", name, g.root);

    struct {
        Tab* p;
        int n, m;
    } list{all.data(), int(all.size()), int(all.size())};

    Ask(g.header, "SetTabs", list);
    Ask(g.header, "SelectTabByID", N("Home"));
    StayHome();
    // the line under the tabs stopped at three quarters, where the account was
    native::Each([&](void* o, char*) {
        if (native::NameOf(o) != N("Img_HeaderTab_Line") || !native::Inside(o, g.home, 2)) return false;
        Ask(o, "SetRenderTransformPivot", 0.0, 0.5);
        Ask(o, "SetRenderScale", 4.0 / 3, 1.0);
        return true;
    });
    native::Each([&](void* o, char*) {
        if (native::NameOf(o) != N("TXT_Version") || !native::Inside(o, g.home)) return false;
        const auto shown = Ask(o, "GetText");
        const std::wstring now = FromF(Game<const FString* (*)(const void*)>(off::TextToString)(shown.b));
        if (now.find(L"Unchained") == std::wstring::npos)
            Say(o, "SetText", now + L" - Unchained " + needs::kUnchained);
        return true;
    });
    // the game fetched its news before it had a language
    native::Each([&](void* o, char*) {
        const uint64_t n = native::NameOf(o);
        const bool title = n == N("Txt_Title") || n == N("Txt_Title_Backdrop");
        if ((!title && n != N("MessageBody")) || !native::Inside(o, g.home)) return false;
        void* box = native::Outer(native::Outer(o));
        if (title) box = native::Outer(native::Outer(box));
        if (native::NameOf(box) == N("W_MessageOfTheDay"))
            Say(o, "SetText",
                title ? lang::T(L"home.title", L"Welcome to NMRiH2: Unchained")
                      : lang::T(L"home.text", L"Host or join community servers and play with mods."));
        return false;
    });
    Log("server and mods tabs ready");
    return true;
}

static bool Ready() { return g.root && !g.failed && native::Alive() && native::g_menu.home == g.home; }

static void Colour() {
    for (auto& [text, t, words] : std::exchange(g.tints, {})) {
        struct {
            float c[4];
            uint8_t rule, pad[3];
        } c{{t[0], t[1], t[2], 1}, 0, {}};

        Ask(text, "SetColorAndOpacity", c);
        if (!words.empty()) Say(text, "SetText", words);
    }
}

static void TickMods() {
    Colour();
    auto& s = g_ui.s;
    for (int id : std::exchange(g_clicked, {})) {
        if (id == Remove) {
            if (!std::exchange(g.sure, !g.sure)) continue;
            Click(ui::ModRemove);
            Click(ui::Yes);
            continue;
        }
        if (id == Visit) {
            if (Mod* m = Chosen(); m && Address(m->url))
                ShellExecuteW(nullptr, L"open", m->url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            continue;
        }
        g.sure = false;
        if (id == Folder) {
            if (Mod* m = Chosen())
                ShellExecuteW(nullptr, L"explore", (m->dir + L"\\").c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            continue;
        }
        Click(id);
    }
    for (auto* list : {&g.rows, &g.needs})
        for (auto& r : *list) {
            const auto m = std::find_if(g_mods.begin(), g_mods.end(), [&](auto& x) { return x.id == r.id; });
            if (m == g_mods.end()) continue;
            const bool now_on = Ask(r.check, "IsChecked").get<bool>(0);
            if (now_on != r.on && now_on != m->enabled) Click(ui::ModCheck + int(std::distance(g_mods.begin(), m)));
            if (now_on != m->enabled) Ask(r.check, "SetChecked", m->enabled);
            r.on = m->enabled;
        }
    if (Mod* m = Chosen())
        for (size_t i = 0; i < g.options.size() && i < m->settings.size(); ++i) {
            auto& o = g.options[i];
            auto& t = m->settings[i];
            if (!o.w) continue;
            if (o.fresh) {
                o.fresh = false;
                if (!o.isBool) {
                    Ask(o.w, "SetMinValue", t.min);
                    Ask(o.w, "SetMaxValue", t.max);
                    Ask(o.w, "SetStep", t.step);
                    Digits(o.w, t.step);
                    Say(o.w, "SetSuffix", L"");
                    Ask(o.w, "SetValue", Above(t.value, t.step));
                    EnableMouseStep(o.w, t.min, t.max, t.step);
                }
                o.shown = o.isBool ? t.value : Ask(o.w, "GetValue").get<double>(0);
                continue;
            }
            const double v =
                o.isBool ? double(Ask(o.w, "IsChecked").get<bool>(0)) : Ask(o.w, "GetValue").get<double>(0);
            if (std::abs(v - o.shown) > t.step * 0.01) {
                const double to = o.isBool || t.step <= 0
                                      ? v
                                      : std::clamp(t.min + std::round((v - t.min) / t.step) * t.step, t.min, t.max);
                o.shown = v;
                if (std::abs(to - t.value) > t.step * 0.01) {
                    WriteSetting(*m, t, to);
                    if (g_host.running) UpdateInfo();
                }
            } else if (std::abs(t.value - v) > t.step * 0.51) {
                if (o.isBool)
                    Ask(o.w, "SetChecked", t.value != 0);
                else
                    Ask(o.w, "SetValue", Above(t.value, t.step));
                o.shown = o.isBool ? t.value : Ask(o.w, "GetValue").get<double>(0);
            }
        }
    std::wstring key = L"mods";
    for (auto& m : g_mods)
        key += L"|" + m.id + m.version + m.error + needs::Lacks(m) + (m.locked ? L"*" : L"") + (m.allowed ? L"+" : L"");
    const bool refill = key != g.listKey;
    if (refill) {
        g.listKey = key;
        FillList();
        Show(g.add, !g_session.on);
    }
    bool lights = refill;
    int on = 0;
    for (size_t i = 0; i < g.rows.size(); ++i) {
        auto& r = g.rows[i];
        on += r.on;
        const int lit = r.on ? 2 : int(i) == s.mod;
        if (std::exchange(r.lit, lit) == lit) continue;
        lights = true;
        Ask(r.body, "SetRenderOpacity", lit ? 1.f : 0.45f);
    }
    if (lights)
        Say(g.heading, "SetDividerText",
            lang::T(L"mods.heading", L"MODS") + std::wstring(L"  ") + std::to_wstring(on) + L"/" +
                std::to_wstring(g.rows.size()));
    if (!refill)
        for (auto& [w, id] : g.buttons)
            if (id >= ui::Mod) Mark(w, id == ui::Mod + s.mod);
    Mod* m = Chosen();
    key = m ? std::to_wstring(int(Room())) + m->id + m->version + m->about + needs::Lacks(*m) +
          [&] {
              std::wstring t;
              for (auto& n : m->needs)
                  if (Mod* x = needs::Find(n.id)) t += x->error + needs::Lacks(*x);
              for (auto& n : m->conflicts)
                  if (Mod* x = needs::Find(n.id); x && x->enabled) t += L"^" + n.id;
              return t;
          }() +
          (m->allowed ? L"+" : L"") + m->error + (m->locked ? L"*" : L"") + (m->removed ? L"-" : L"") +
          (g.sure ? L"!" : L"")
          : L"";
    if (refill || key != g.sideKey) {
        g.sideKey = key;
        FillSide();
    }
    if (s.modStatus != g.statusText) {
        g.statusText = s.modStatus;
        Say(g.status, "SetText", g.statusText);
    }
}
}
