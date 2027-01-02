// UKAttributeSet_Global interception for server scripts: SetGlobalAttribute / GetGlobalAttributes.
// Discovers FGameplayAttributeData properties via UE reflection (no hardcoded field offsets),
// leaves BaseValue as pure vanilla so difficulty GameplayEffects never double-multiply,
// intercepts CurrentValue after vanilla PreAttributeChange (bypassing [0.01, 1.0] clamps),
// and restores all vanilla CurrentValues automatically when scripts reload or unload.
namespace global {
enum class Mode : uint8_t { Mul, Add, Set };

struct Rule {
    Mode mode = Mode::Mul;
    float value = 1.0f;
};

struct Attr {
    std::string name, lower;
    int offset = 0;  // FProperty::Offset_Internal (+8 BaseValue, +12 CurrentValue)
};

struct Live {
    Keep ref;
    std::vector<Attr> attrs;
    std::vector<float> vanillaBase, vanillaCurrent;
    bool applied = false;
};

using AttrFn = void (*)(void*, const void*, float*);
static AttrFn oCurrent, oBase;
static std::map<std::string, Rule> g_rules;  // lowercase attribute name -> rule
static std::map<void*, Live> g_sets;
static ULONGLONG g_nextScan = 0;

static float ReadFloat(const void* mem, int offset) {
    float v = 0.0f;
    memcpy(&v, static_cast<const char*>(mem) + offset, sizeof v);
    return v;
}

static void WriteFloat(void* mem, int offset, float v) {
    memcpy(static_cast<char*>(mem) + offset, &v, sizeof v);
}

static float Compute(const Rule& r, float vanilla) {
    const float raw = r.mode == Mode::Set ? r.value : r.mode == Mode::Add ? vanilla + r.value : vanilla * r.value;
    if (!std::isfinite(raw)) return vanilla;
    return std::clamp(raw, -1000.0f, 1000.0f);
}

static int FindOffset(const Live& live, int offset) {
    for (size_t i = 0; i < live.attrs.size(); ++i)
        if (live.attrs[i].offset == offset) return int(i);
    return -1;
}

static int EnsureAttr(Live& live, void* set, void* prop) {
    if (!prop) return -1;
    const int off = reflect::Place(prop);
    if (off <= 0 || off > 0x10000) return -1;
    if (const int idx = FindOffset(live, off); idx >= 0) return idx;
    const std::string name = reflect::Known(reflect::PropName(prop));
    if (name.empty()) return -1;
    live.attrs.push_back({name, Lower(name), off});
    live.vanillaBase.push_back(ReadFloat(set, off + 8));
    live.vanillaCurrent.push_back(ReadFloat(set, off + 12));
    return int(live.attrs.size()) - 1;
}

static bool IsAttrData(void* st) {
    for (void* c = st; c; c = reflect::Parent(c))
        if (reflect::Known(reflect::NameOf(c)) == "GameplayAttributeData") return true;
    return false;
}

static void Discover(void* cls, Live& live, void* set) {
    for (void* c = cls; c; c = reflect::Parent(c)) {
        for (void* p = reflect::First(c); p; p = reflect::Next(p)) {
            if (reflect::KindOf(p) != reflect::Struct) continue;
            void* st = reflect::Sub(p);
            if (!st || !IsAttrData(st)) continue;
            EnsureAttr(live, set, p);
        }
    }
}

static Live& Track(void* set) {
    auto [it, fresh] = g_sets.try_emplace(set);
    if (fresh || it->second.ref.get() != set) {
        it->second = {};
        it->second.ref = Keep(set);
        if (void* cls = At<void*>(set, off::ObjectClass)) Discover(cls, it->second, set);
    }
    return it->second;
}

static void ApplyAll(Live& live, void* set, int skipOffset = -1) {
    for (size_t i = 0; i < live.attrs.size(); ++i) {
        const int off = live.attrs[i].offset;
        if (off == skipOffset) continue;
        const auto it = g_rules.find(live.attrs[i].lower);
        const float target = it != g_rules.end() ? Compute(it->second, live.vanillaCurrent[i]) : live.vanillaCurrent[i];
        WriteFloat(set, off + 12, target);
    }
    live.applied = !g_rules.empty();
}

static void RestoreAll(Live& live, void* set) {
    for (size_t i = 0; i < live.attrs.size(); ++i) WriteFloat(set, live.attrs[i].offset + 12, live.vanillaCurrent[i]);
    live.applied = false;
}

static void Prune() {
    for (auto it = g_sets.begin(); it != g_sets.end();) {
        if (!it->second.ref.get())
            it = g_sets.erase(it);
        else
            ++it;
    }
}

static void Scan(bool force = false) {
    Prune();
    if (!g_host || g_api->joined()) {
        for (auto& [ptr, live] : g_sets)
            if (void* o = live.ref.get(); o && live.applied) RestoreAll(live, o);
        return;
    }
    const ULONGLONG now = GetTickCount64();
    if (!force && now < g_nextScan) return;
    g_nextScan = now + (g_sets.empty() ? 1000 : 5000);

    void* const vt = Base() + off::GlobalCurrent.vtable;
    const int n = At<int>(Base(), off::ObjectCount);
    for (int i = 0; i < n; ++i) {
        char* item = Item(i);
        void* o = item ? At<void*>(item, 0) : nullptr;
        if (!o || (At<int>(item, 8) & off::ObjectDead) || Template(o) || At<void*>(o, 0) != vt) continue;
        Live& live = Track(o);
        if (!g_rules.empty() && !live.applied) ApplyAll(live, o);
    }
}

static void Sync() {
    if (!g_rules.empty()) Scan(false);
}

static void Reset() {
    g_rules.clear();
    Prune();
    for (auto& [ptr, live] : g_sets)
        if (void* o = live.ref.get()) RestoreAll(live, o);
    g_nextScan = 0;
}

static void Forget() {
    g_rules.clear();
    g_sets.clear();
    g_nextScan = 0;
}

static void Handle(void* set, const void* attr, float* newValue, bool isBase) {
    if (!set || !attr || !newValue || Template(set)) return;
    void* prop = At<void*>(const_cast<void*>(attr), off::AttributeProperty);
    if (!prop) return;
    Live& live = Track(set);
    const int idx = EnsureAttr(live, set, prop);
    if (idx < 0) return;

    if (isBase) {
        live.vanillaBase[size_t(idx)] = *newValue;
        return;
    }
    const float incoming = *newValue;
    live.vanillaCurrent[size_t(idx)] = incoming;
    if (g_host && !g_api->joined() && !g_rules.empty()) {
        if (const auto it = g_rules.find(live.attrs[size_t(idx)].lower); it != g_rules.end())
            *newValue = Compute(it->second, incoming);
        if (!live.applied) ApplyAll(live, set, live.attrs[size_t(idx)].offset);
    }
}

static void hkCurrent(void* set, const void* attr, float* newValue) {
    oCurrent(set, attr, newValue);
    Handle(set, attr, newValue, false);
}

static void hkBase(void* set, const void* attr, float* newValue) {
    oBase(set, attr, newValue);
    Handle(set, attr, newValue, true);
}

static void Hooks() {
    auto hook = [](const off::Slot& s, void* f, void* o) {
        return g_api->hook(g_self, s.vtable, s.offset, s.expected, f, static_cast<void**>(o));
    };
    if (!hook(off::GlobalCurrent, (void*)hkCurrent, &oCurrent) || !hook(off::GlobalBase, (void*)hkBase, &oBase))
        g_api->log(g_self, "no global attribute hooks");
}

static script::Value Ask(int side, const std::string& op, const std::string& name,
                         const std::vector<script::Value>& a) {
    if (side || !g_host || g_api->joined())
        return reflect::Bad((op == "global_get" ? "GetGlobalAttributes" : "SetGlobalAttribute") +
                            std::string(": only the server can do this"));
    if (op == "global_get") {
        Scan(g_sets.empty());
        script::Value out;
        out.kind = script::Value::Table;
        for (auto& [ptr, live] : g_sets) {
            void* o = live.ref.get();
            if (!o) continue;
            for (size_t i = 0; i < live.attrs.size(); ++i) {
                script::Value row;
                row.kind = script::Value::Table;
                row.keys = {"base", "current", "vanilla"};
                row.list = {reflect::Num(ReadFloat(o, live.attrs[i].offset + 8)),
                            reflect::Num(ReadFloat(o, live.attrs[i].offset + 12)),
                            reflect::Num(live.vanillaCurrent[i])};
                out.keys.push_back(live.attrs[i].name);
                out.list.push_back(std::move(row));
            }
            break;
        }
        return out;
    }
    if (op == "global_set") {
        if (name.empty()) {
            Reset();
            return reflect::Yes(true);
        }
        const std::string key = Lower(name);
        if (a.empty() || a[0].kind == script::Value::Null) {
            g_rules.erase(key);
            Prune();
            for (auto& [ptr, live] : g_sets)
                if (void* o = live.ref.get()) {
                    if (g_rules.empty())
                        RestoreAll(live, o);
                    else
                        ApplyAll(live, o);
                }
            return reflect::Yes(true);
        }
        if (!a[0].Number() || !std::isfinite(a[0].n))
            return reflect::Bad("SetGlobalAttribute: value must be a finite number");
        Mode mode = Mode::Mul;
        if (a.size() >= 2 && a[1].kind != script::Value::Null) {
            if (a[1].kind != script::Value::Text)
                return reflect::Bad("SetGlobalAttribute: mode must be \"mul\", \"add\", or \"set\"");
            const std::string m = Lower(a[1].s);
            if (m == "mul")
                mode = Mode::Mul;
            else if (m == "add")
                mode = Mode::Add;
            else if (m == "set")
                mode = Mode::Set;
            else
                return reflect::Bad("SetGlobalAttribute: mode must be \"mul\", \"add\", or \"set\"");
        }
        g_rules[key] = {mode, float(a[0].n)};
        if (g_sets.empty()) Scan(true);
        Prune();
        for (auto& [ptr, live] : g_sets)
            if (void* o = live.ref.get()) ApplyAll(live, o);
        return reflect::Yes(true);
    }
    return reflect::Bad("cannot " + op);
}
}  // namespace global
