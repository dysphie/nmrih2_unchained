// server\ while hosting, client\ always, shared\ while hosting and on servers with the same mod
#include <set>
#include <windows.h>
#include <shlwapi.h>
#include <map>
#include <utility>
#include <cmath>
#include <unordered_map>
#include "script.h"
#include "../../sdk/unchained.h"
#include "../../sdk/game.h"
#include "../../sdk/menu.h"
#include "../bridge.h"
#include "../models/rig.h"
#include "../models/texture.h"

extern char* Unchained_Image;  // the game, or the stand-in of the tests

namespace feature_scripting {

static const UnchainedApi* g_api;
static void* g_self;
static script::Engine g_engine, g_client;
static std::filesystem::path g_dir;
static bool g_on, g_host, g_fresh, g_stale = true;
static std::string g_change;
static menu::Menu g_menu;
static const void* g_menuOwner;
static int g_menuId;
static bool g_menuServer;

static std::wstring W(const std::string& s) {
    std::wstring w(s.size() + 1, 0);
    w.resize(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size()))));
    return w;
}

static std::string U(const wchar_t* w) {
    const int n = int(wcslen(w));
    std::string s(size_t(n) * 3 + 1, 0);
    s.resize(size_t(WideCharToMultiByte(CP_UTF8, 0, w, n, s.data(), int(s.size()), nullptr, nullptr)));
    return s;
}

struct Found {
    int id;
    void* character = nullptr;
};

static bool Listed(int id) {
    Found f{id};
    g_api->clients(g_self, &f, [](void* p, const UnchainedClient* c) {
        auto& x = *static_cast<Found*>(p);
        if (c->id == x.id) x.character = p;
    });
    return f.character != nullptr;
}  // the core lists the host a moment after they spawn

#include "game.inl"
#include "items.inl"
#include "extra.inl"
#include "reflect.inl"
#include "global.inl"
#include "../models/models.inl"

static void AfterMove(void* m, float dt) { models::Frame(m, dt); }

static bool IsHost() {
    void *c, *m;
    if (g_api->joined()) return false;
    if (g_api->player(&c, &m)) return At<uint8_t>(c, off::LocalRole) == 3 && Listed(1);
    return g_api->world();  // a server that nobody plays on
}

static std::vector<std::pair<std::string, std::string>> MapList() {
    std::vector<std::pair<std::string, std::string>> r;
    std::ifstream f(g_dir / "maps.txt");
    std::string l;
    auto trim = [](std::string x) {
        while (!x.empty() && isspace(uint8_t(x.back()))) x.pop_back();
        x.erase(0, x.find_first_not_of(" \t"));
        return x;
    };
    while (std::getline(f, l)) {
        const size_t e = l.find('=');
        if (e == std::string::npos || l[0] == '#') continue;
        const std::string n = trim(l.substr(0, e)), p = trim(l.substr(e + 1));
        if (!n.empty() && p.starts_with("/Game/") && p.find_first_of("? ") == p.npos) r.push_back({n, p});
    }
    return r;
}

// a name from the list, or a /Game path
static std::string MapPath(const std::string& name) {
    std::string path = name;
    if (!name.starts_with("/Game/")) {
        path.clear();
        for (auto& [n, p] : MapList())
            if (!_stricmp(n.c_str(), name.c_str())) path = p;
    }
    return path.find('?') == path.npos ? path : "";
}

// next tick, a script must not lose its level while it runs
static bool Map(const std::string& name) {
    const std::string path = MapPath(name);
    if (path.empty()) return false;
    g_change = path;
    return true;
}

static std::string MapName() {
    const std::string p = g_api->current_map();
    for (auto& [n, q] : MapList())
        if (q == p) return n;
    return p;
}

static std::vector<script::Engine::Source> Sources(const wchar_t* side, bool shared) {
    struct X {
        std::vector<script::Engine::Source> r;
        const wchar_t* side;
        bool shared, joined;
    } x{{}, side, shared, g_api->joined()};

    g_api->mods(g_self, &x, [](void* p, const wchar_t* id, const wchar_t* dir, bool both) {
        auto& x = *static_cast<X*>(p);
        const std::filesystem::path d = dir;
        x.r.push_back({U(id), d / x.side, d / L"data"});
        if (x.shared && (both || !x.joined)) x.r.push_back({U(id), d / L"shared", d / L"data"});
    });
    return x.r;
}

static void ShowMenu() { menu::Show(g_api, g_self, g_menu, g_menu.title); }

static const void* g_gridOwner;
static int g_gridId;
static bool g_gridServer;
static void ShowGrid(const void* owner, int id, const std::vector<std::string>& l, bool server);

static void DropMenu() {
    if (g_gridOwner) {
        g_gridOwner = nullptr;
        g_api->grid(g_self, nullptr, 0);
    }
    if (g_menu.open) {
        g_menu.open = false;
        ShowMenu();
    }
}

static std::set<std::string> g_natives;  // c++ mods can call these too

static const char* CallScript(const char* name, const char* text) {
    static std::string r;
    const auto v = g_host ? g_engine.Native(name, text) : std::nullopt;
    if (!v) return nullptr;
    r = *v;
    return r.c_str();
}

static std::set<std::string> g_given[2];  // of server scripts, of client scripts. gone when they stop

static void Clear(int side) {
    std::erase_if(reflect::g_taps, [&](auto& t) { return t.side == side; });
    for (auto& n : std::exchange(g_given[side], {})) g_api->share(g_self, n.c_str(), nullptr);
    if (!side) {
        for (auto& n : std::exchange(g_natives, {})) g_api->add_native(g_self, n.c_str(), nullptr);
        Thaw();
        global::Reset();
    }
    g_moves[side] = {};
    Undress(side);
    if (!side) ItemsBack();
    if (side) models::Reset();
    g_api->hud(g_self, side ? L"c:*" : L"s:*", nullptr, 0, 0, 0, 0);
}

static void ShowGrid(const void* owner, int id, const std::vector<std::string>& l, bool server) {
    if (l.empty()) {
        if (g_gridOwner == owner) {
            g_gridOwner = nullptr;
            g_api->grid(g_self, nullptr, 0);
        }
        return;
    }
    if (g_gridOwner && g_gridOwner != owner) {
        const void* old = std::exchange(g_gridOwner, nullptr);
        (g_gridServer ? g_engine : g_client).Gridded(old, g_gridId, -1);
    }

    struct Group {
        std::wstring title;
        int slots;
        std::vector<std::wstring> text;
        std::vector<void*> icon;
        std::vector<UnchainedCell> cells;
    };

    std::vector<Group> groups;
    std::vector<UnchainedCells> out;
    for (auto& s : l) {
        if (s[0] == '#') {
            char* rest;
            const int n = int(strtol(s.c_str() + 1, &rest, 10));
            groups.push_back({W(*rest ? rest + 1 : ""), n});
            continue;
        }
        if (groups.empty()) return;
        const size_t cut = s.find('\t');
        const std::string named = s.substr(0, cut);
        void* d = DescOf(named);
        groups.back().text.push_back(W(cut == s.npos ? Text(0, "named " + named) : s.substr(cut + 1)));
        groups.back().icon.push_back(d ? At<void*>(d, off::DescIcon) : nullptr);
    }
    for (auto& g : groups) {
        for (size_t i = 0; i < g.text.size(); ++i) g.cells.push_back({g.text[i].c_str(), g.icon[i]});
        out.push_back({g.title.c_str(), g.cells.data(), int(g.cells.size()), g.slots});
    }
    g_gridOwner = owner;
    g_gridId = id;
    g_gridServer = server;
    g_api->grid(g_self, out.data(), int(out.size()));
}

static void Load() {
    if (g_menuServer) DropMenu();
    Clear(0);
    Mail(0, std::string(1, kOwn) + "[\"reset\"]");
    g_engine.Load(Sources(L"server", true));
    g_engine.Fire("map_start", 0, MapName());
    for (int id : std::set<int>(g_ready))
        if (Listed(id)) g_engine.Fire("player_ready", id);
}

static void LoadClient() {
    if (!g_menuServer) DropMenu();
    Clear(1);
    g_client.Load(Sources(L"client", g_api->joined()));
}

// every line can make every script work, so 4 a second, 12 at once
static std::map<int, std::pair<double, ULONGLONG>> g_lines;

static bool ChatAllowed(int id) {
    const ULONGLONG now = GetTickCount64();
    auto& [left, at] = g_lines.try_emplace(id, 12.0, now).first->second;
    left = std::min(12.0, left + double(now - at) / 250);
    at = now;
    if (left < 1) return false;
    left -= 1;
    return true;
}

static bool g_reload = false;

// for scripts too, so !reload is none of these
static bool ScriptCommand(const std::string& s) { return (g_host && g_engine.Command(1, s)) || g_client.Command(1, s); }

static bool Chat(const wchar_t* t) {
    const std::string s = U(t);
    if (s == "!reload" || s == "/reload") {
        g_reload = true;  // on the next tick, when no script runs
        return true;
    }
    return ScriptCommand(s);
}

static void Reload() {
    if (!std::exchange(g_reload, false)) return;
    LoadClient();
    if (g_host) Load();
    g_api->print(g_self, (std::to_wstring(g_engine.Count() + g_client.Count()) + L" scripts running").c_str());
}

static bool Digit(int vk) {
    const int d = menu::Digit(vk);
    if (d < 0 || !g_menu.open) return false;
    const int r = g_menu.Press(d);
    if (r == menu::Menu::Closed) return false;
    const bool exit = r == menu::Menu::Exit;
    if (r >= 0) g_menu.open = false;
    ShowMenu();
    if (exit || r >= 0)
        (g_menuServer ? g_engine : g_client).Picked(g_menuOwner, g_menuId, exit ? -1 : g_menu.items[size_t(r)].id);
    return true;
}

bool Load(const UnchainedApi* api, void* self) {
    g_api = api;
    g_self = self;
    g_dir = api->folder(self);
    script::Host h{[](const std::string& s) { g_api->log(g_self, s.c_str()); },
                   [] {
                       std::vector<script::Client> r;
                       g_api->clients(g_self, &r, [](void* p, const UnchainedClient* c) {
                           static_cast<std::vector<script::Client>*>(p)->push_back(
                               {c->id, U(c->name), c->steam, c->host, c->admin});
                       });
                       return r;
                   },
                   [](int id, const std::string& s) { g_api->tell(g_self, id, W(s).c_str()); },
                   [](int id, const std::string& why) { return g_api->kick(g_self, id, W(why).c_str(), false); },
                   Map,
                   [](const std::string& s) {
                       const std::string line = s.starts_with('!') || s.starts_with('/') ? s : "!" + s;
                       return g_api->command(g_self, W(line).c_str()) || ScriptCommand(line);
                   },
                   MapName,
                   [](const std::string& n, double* d) {
                       struct Q {
                           std::wstring n;
                           double* d;
                           bool ok;
                       } q{W(n), d, false};
                       g_api->cvars(g_self, &q, [](void* p, const UnchainedCvar* c) {
                           auto& x = *static_cast<Q*>(p);
                           if (!_wcsicmp(c->key, x.n.c_str())) {
                               *x.d = c->value;
                               x.ok = true;
                           }
                       });
                       return q.ok;
                   },
                   [](const std::string& n, double d) { return g_api->set_cvar(g_self, W(n).c_str(), d); },
                   [] {
                       static const ULONGLONG start = GetTickCount64();
                       return (GetTickCount64() - start) / 1000.0;
                   },
                   Act,
                   [] {
                       std::vector<std::string> r = Items();
                       for (auto& i : r) i = Plain(i);
                       return r;
                   },
                   [] {
                       std::vector<std::string> r;
                       for (auto& m : MapList()) r.push_back(m.first);
                       return r;
                   },
                   [](const std::string& n, const std::string& help) {
                       if (bridge::addCommand) bridge::addCommand(W(n), W(help));
                   },
                   [](const std::string& l) { return bridge::cheat && bridge::cheat(W(l)); },
                   [](const void* owner, int id, const std::string& title, const std::vector<std::string>& items) {
                       if (title.empty()) {
                           if (g_menuOwner == owner) DropMenu();
                           return;
                       }
                       const bool taken = g_menu.open && g_menuOwner != owner;
                       const void* const before = g_menuOwner;
                       const int beforeId = g_menuId;
                       g_menu = {};
                       g_menu.open = true;
                       g_menu.title = W(title);
                       for (size_t i = 0; i < items.size(); ++i) g_menu.items.push_back({W(items[i]), true, int(i)});
                       g_menuOwner = owner;
                       g_menuId = id;
                       g_menuServer = false;
                       ShowMenu();
                       if (taken) {
                           g_engine.Picked(before, beforeId, -1);
                           g_client.Picked(before, beforeId, -1);
                       }
                   }};
    h.shared = [](const std::string& n) { return g_api->shared(n.c_str()); };
    h.grid = [](const void* o, int id, const std::vector<std::string>& l) { ShowGrid(o, id, l, false); };
    g_client.host = h;
    g_client.host.client = true;
    g_client.host.answer = Answer;
    g_client.builtin = script::kScreen;
    g_client.host.clients = [] {
        std::vector<script::Client> r;
        g_api->clients(g_self, &r, [](void* p, const UnchainedClient* c) {
            if (c->host)
                static_cast<std::vector<script::Client>*>(p)->push_back({c->id, U(c->name), c->steam, true, true});
        });
        if (r.empty()) r.push_back({1, "", "", false, false});
        return r;
    };
    g_client.host.tell = [](int, const std::string& s) { g_api->print(g_self, W(s).c_str()); };
    g_engine.host = h;
    g_engine.builtin = script::kVotes;
    g_engine.host.nextMap = [](const std::string& n) {
        const std::string path = MapPath(n);
        return !path.empty() && g_api->next_map(g_self, path.c_str());
    };
    g_engine.host.menu = [show = h.menu](const void* owner, int id, const std::string& title,
                                         const std::vector<std::string>& items) {
        show(owner, id, title, items);
        if (!title.empty()) g_menuServer = true;
    };
    g_engine.host.grid = [](const void* o, int id, const std::vector<std::string>& l) { ShowGrid(o, id, l, true); };
    for (int side : {0, 1}) {
        auto& to = (side ? g_client : g_engine).host;
        to.want = [side](const std::string& n) {
            if (n == "frame") {
                g_wantFrame = true;
                return;
            }
            if (n == "player_move")
                g_moves[side].move = true;
            else if (n == "player_jump")
                g_moves[side].jump = true;
            else
                return;
            MoveHooks();
        };
        to.share = [side](const std::string& n, const std::string* t) {
            if (t)
                g_given[side].insert(n);
            else
                g_given[side].erase(n);
            g_api->share(g_self, n.c_str(), t ? t->c_str() : nullptr);
        };
        to.hasNative = [side](const std::string& n) {
            return side ? g_client.HasNative(n) : g_api->has_native(g_self, n.c_str());
        };
        to.callNative = [side](const std::string& n, const std::string& t) -> std::optional<std::string> {
            if (side) return g_client.Native(n, t);
            const char* r = g_api->call_native(g_self, n.c_str(), t.c_str());
            return r ? std::optional<std::string>(r) : std::nullopt;
        };
        to.forward = [side](const std::string& n, const std::string& t) {
            (side ? g_client : g_engine).Forward(n, t);
            if (!side) g_api->forward(g_self, n.c_str(), t.c_str());
        };
        to.physics = [side](const std::string& n, double d) {
            if (n == "gravity")
                g_moves[side].gravity = std::clamp(d, 0.0, 1e5);
            else
                g_moves[side].hop = d != 0;
            MoveHooks();
        };
        to.define = [side](const std::string& item, const std::string& name, const std::string& text,
                           const std::string& icon, const std::string& model, const std::string& hold,
                           double kg) { Define(side, item, name, text, icon, model, hold, kg); };
        to.hud = [side](const std::string& n, const std::string& t, double x, double y, double size, int rgb) {
            g_api->hud(g_self, W((side ? "c:" : "s:") + n).c_str(), t.empty() ? nullptr : W(t).c_str(), float(x),
                       float(y), float(size), uint32_t(rgb));
        };
    }
    g_client.host.setCvar = [set = h.setCvar](const std::string& n, double d) {
        return !g_api->joined() && set(n, d);
    };  // a server doesn't get to change the player's own settings
    for (int side : {0, 1})
        (side ? g_client : g_engine).host.engine = [side](const std::string& what, int id, const std::string& name,
                                                          const std::vector<script::Value>& a) {
            if (what == "global_set" || what == "global_get") return global::Ask(side, what, name, a);
            return side || g_host ? reflect::Ask(side, what, id, name, a) : script::Value{};
        };
    g_engine.host.text = g_client.host.text = Text;
    g_client.host.say = [](const std::string& s) {
        return g_host ? ScriptCommand(s) : g_api->say(g_self, W(s).c_str());
    };
    g_engine.host.mail = Mail;
    g_engine.host.addNative = [](const std::string& n) {
        if (g_engine.HasNative(n) || !g_api->add_native(g_self, n.c_str(), CallScript)) return false;
        g_natives.insert(n);
        return true;
    };
    g_client.host.addNative = [](const std::string& n) { return !g_client.HasNative(n); };
    g_engine.host.say = ScriptCommand;
    g_client.host.models = [](const std::filesystem::path& mod) {
        std::vector<std::string> r;
        for (auto& m : models::List(mod)) r.push_back(m.first);
        return r;
    };
    g_client.host.model = models::Show;
    g_client.host.camera = models::Camera;
    bridge::runScript = [](const std::wstring& l) {
        const std::string s = U(l.c_str());
        return (g_host && g_engine.Command(1, s, true)) || g_client.Command(1, s, true);
    };
    bridge::runLua = [](const std::wstring& code) {
        if (!g_host) return false;
        g_engine.Do(
            U(code.c_str()), [](const std::string& s) { bridge::print(W(s)); }, g_dir / "data");
        return true;
    };
    Hooks();
    ItemHooks();
    ExtraHooks();
    global::Hooks();
    return true;
}

bool Event(int event, intptr_t arg) {
    if (event == UC_ENABLE) {
        g_on = true;
        g_host = false;
        return false;
    }
    if (!g_on) return false;
    switch (event) {
        case UC_LEVEL:
            reflect::Refuse();
            DropMenu();
            reflect::DropHeld();
            g_engine.Unload();
            g_client.Unload();
            g_stale = true;
            g_host = false;
            ItemsGone();
            Clear(0);
            Clear(1);
            models::Forget();
            g_jumpHeld = g_fell = nullptr;
            g_boxes.clear();
            reflect::Forget();
            global::Forget();
            g_later.clear();
            g_shots.clear();
            g_mail.clear();
            g_answers.clear();
            g_ready.clear();
            g_walks.clear();
            g_undead.clear();
            g_change.clear();
            break;  // scripts start afresh on every map
        case UC_MODS:
            g_stale = true;
            break;
        case UC_FORWARD: {
            const auto& f = *reinterpret_cast<const UnchainedForward*>(arg);
            if (g_host) g_engine.Forward(f.name, f.text);
            g_client.Forward(f.name, f.text);
            break;
        }
        case UC_SETTINGS:
            g_client.Fire("settings_changed");
            if (g_host) g_engine.Fire("settings_changed");
            break;
        case UC_TICK: {
            const bool now = !g_host && IsHost();
            if (now) {
                g_host = g_fresh = true;
                FindWorld();
            }
            if (g_stale) LoadClient();
            if (g_host && (now || g_stale)) {
                Load();
                if (now && Listed(1)) g_engine.Fire("player_connect", 1);
            }
            g_stale = false;
            Reload();
            Frame();
            if (g_host) global::Sync();
            if (!g_change.empty()) {
                const std::string m = g_change;
                g_change.clear();
                if (g_host) g_api->open_map(g_self, m.c_str());
            }
            break;
        }
        case UC_FRAME:
            models::Menu(*reinterpret_cast<const float*>(arg));
            break;
        case UC_KEY:
            return Digit(int(arg));
        case UC_PANEL_LOST:
            if (g_menu.open) {
                g_menu.open = false;
                (g_menuServer ? g_engine : g_client).Picked(g_menuOwner, g_menuId, -1);
            }
            break;
        case UC_GRID:
            if (g_gridOwner) {
                const void* o = g_gridOwner;
                if (arg < 0) g_gridOwner = nullptr;
                (g_gridServer ? g_engine : g_client).Gridded(o, g_gridId, int(arg));
            }
            break;
        case UC_JOIN:
            if (g_host && arg != 1) g_engine.Fire("player_connect", int(arg));
            break;
        case UC_LEAVE:
            if (g_host) g_engine.Fire("player_disconnect", int(arg));
            g_ready.erase(int(arg));
            g_lines.erase(int(arg));
            break;
        case UC_CHAT:
            return Chat(reinterpret_cast<const wchar_t*>(arg));
        case UC_SAY: {
            if (!g_host) return false;
            const auto& say = *reinterpret_cast<const UnchainedSay*>(arg);
            const std::string t = U(say.text);
            if (t.starts_with(kMail)) {
                if (t.size() > kMail.size()) Answered(say.client, t.substr(kMail.size()));
                return true;
            }
            if (say.client != 1 && !ChatAllowed(say.client)) return true;
            if (say.client != 1 && g_engine.Command(say.client, t) && t[0] == '/') return true;  // "!rtv" is shown
            return g_engine.Fire("player_say", say.client, t);
        }
    }
    return false;
}
}
