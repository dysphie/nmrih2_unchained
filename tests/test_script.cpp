#include <map>
#include "../engine/scripting/script.h"
using namespace script;
static int fails;

static void Check(bool ok, const char* w) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", w);
    fails += !ok;
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    namespace fs = std::filesystem;
    const fs::path dir = argv[1];
    fs::remove_all(dir);
    fs::create_directories(dir);
    std::vector<std::string> log, said;
    std::vector<Client> who{{1, "Alice", "76561190000000001", true, true},
                            {2, "Bob \"%s\"", "76561190000000002", false, false}};
    double clock = 0;
    std::string kicked, map = "Pottsville";
    double cvar = 10, at[3] = {1, 2, 3};
    std::vector<std::string> did, added, cheats, items;
    const void* owner = nullptr;
    int menuId = 0;
    std::string title;
    std::vector<double> zombies;
    bool again = false;
    Engine e;
    e.host = {[&](const std::string& s) {
                  log.push_back(s);
                  if (argc > 3) printf("     log: %s\n", s.c_str());
              },
              [&] { return who; },
              [&](int id, const std::string& s) { said.push_back(std::to_string(id) + "|" + s); },
              [&](int id, const std::string& r) {
                  kicked = std::to_string(id) + r;
                  return true;
              },
              [&](const std::string& m) {
                  map = m;
                  return true;
              },
              [&](const std::string&) { return true; },
              [&] { return map; },
              [&](const std::string& n, double* d) {
                  *d = cvar;
                  return n == "sv_x";
              },
              [&](const std::string& n, double d) {
                  cvar = d;
                  return n == "sv_x";
              },
              [&] { return clock; },
              [&](int id, const std::string& what, const double* v, const std::string& text) -> std::vector<double> {
                  did.push_back(std::to_string(id) + " " + what + " " + std::to_string(int(v[0])) + " " +
                                std::to_string(int(v[1])) + " " + text);
                  if (what == "origin") return {at[0], at[1], at[2]};
                  if (what == "teleport") {
                      memcpy(at, v, 24);
                      return {1};
                  }
                  if (what == "zombies") return zombies;
                  if (what == "alive") return {1};
                  if (what == "health") return {40, 100};
                  if (what == "type") return {2};
                  if (what == "angles") return {0, 90, 0};
                  if (what == "hurt" && again) {
                      again = false;
                      e.Hurt("player_hurt", 2, 1, v[0]);
                  }
                  return {1};
              },
              [] { return std::vector<std::string>{"Machete"}; },
              [] { return std::vector<std::string>{"Farm", "Pottsville", "Broadway"}; },
              [&](const std::string& n, const std::string&) { added.push_back(n); },
              [&](const std::string& l) {
                  cheats.push_back(l);
                  return true;
              },
              [&](const void* o, int id, const std::string& t, const std::vector<std::string>& i) {
                  owner = o;
                  menuId = id;
                  title = t;
                  items = i;
              }};
    auto load = [&] { e.Load({{"test", dir, dir / "data"}}); };
    auto put = [&](const char* n, const std::string& s) { std::ofstream(dir / n, std::ios::binary) << s; };
    auto has = [](std::vector<std::string>& v, const std::string& t) {
        for (auto& s : v)
            if (s.find(t) != std::string::npos) return true;
        return false;
    };
    fs::copy_file(fs::path(argv[2]) / "examples" / "showcase" / "server" / "welcome.luau", dir / "a_welcome.luau");
    put("b.luau", R"(local ticks, once = 0, 0
Every(1, function() ticks += 1 end); After(1, function() once += 1 end)
AddCommand("T", function(p, a) p:Print(ticks .. " " .. once .. " [" .. a .. "]") end)
On("player_say", function(e) return string.find(e.text, "secret") ~= nil end)
AddCommand("up", function(p) p:SetOrigin(p:GetOrigin() + Vector(0, 0, 100)) end); AddCommand("cv", function() SetSetting("sv_x", GetSetting("sv_x") * 2) end); AddCommand("lvl", function(p, a) OpenMap(a) end)
AddCommand("save", function() SaveData({ ["k\tey"] = "line\nbreak\\", n = 42, f = 1.5, b = true }) end)
AddCommand("load", function(p) local d = LoadData(); p:Print(if d["k\tey"] == "line\nbreak\\" and d.n == 42 and d.f == 1.5 and d.b == true then "same" else "different") end))");
    put("c_broken.luau", "local x = ;\n");
    put("d_loop.luau",
        "AddCommand(\"loop\", function() while true do pcall(function() while true do end end) end end)\nEvery(1, "
        "function() while true do end end)");
    put("e_error.luau",
        "AddCommand(\"oops\", function()\n  local t = {}\n  t.nothing()\nend)\nOn(\"player_say\", function() "
        "error(\"bad\") end)");
    put("f_deep.luau", "local function r(n) return r(n + 1) + 1 end\nAddCommand(\"deep\", function() r(0) end)");
    put("g_escape.luau",
        "for _, n in { \"io\", \"os\", \"debug\", \"package\", \"dofile\", \"loadfile\", \"loadstring\", "
        "\"load\", \"getfenv\", \"setfenv\" } do if _G[n] ~= nil then Log(\"ESCAPE \" .. n) end end");
    load();
    Check(e.Count() == 6, "good scripts load, a broken one does not");
    Check(has(log, "c_broken.luau:1:"), "a syntax error names file and line");
    Check(!has(log, "ESCAPE"), "scripts cannot reach files or programs");
    e.Fire("player_connect", 2);
    Check(has(said, "0|Bob \"%s\" joined") && has(said, "2|Welcome to the server, Bob"), "greeting");
    Check(e.Command(2, "!players") && has(said, "Players: Alice, Bob"), "!players");
    Check(e.Command(2, "/kick alice") && has(said, "Admins only") && kicked.empty(), "only admins kick");
    Check(e.Command(1, "!kick bob") && kicked == "2An admin kicked you", "an admin kicks by part of a name");
    Check(!e.Command(1, "hello there") && !e.Command(1, "!nothing"), "ordinary chat is left alone");
    Check(e.Fire("player_say", 2, "a secret") && !e.Fire("player_say", 2, "hi"),
          "a script can hide a line, even when another one fails");
    for (clock = 0; clock < 3.5; clock += 0.25) e.Tick();
    e.Command(1, "!t  a b ");
    Check(has(said, "1|3 1 [a b ]"), "timers");
    Check(has(log, "d_loop.luau:2: script ran for too long"), "an endless timer is stopped");
    e.Command(1, "!up");
    Check(at[2] == 103, "teleport");
    e.Command(1, "!cv");
    Check(cvar == 20, "settings");
    e.Command(1, "!lvl Farm");
    Check(map == "Farm", "map change");
    e.Command(1, "!save");
    e.Command(1, "!load");
    Check(has(said, "1|same"), "saved data comes back");
    const auto t0 = std::chrono::steady_clock::now();
    e.Command(1, "!loop");
    const auto ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    printf("     endless loop stopped after %d ms\n", int(ms));
    Check(ms < 1500, "an endless loop that catches its own errors is stopped");
    e.Command(1, "!oops");
    Check(has(log, "e_error.luau:3:"), "a runtime error names file and line");
    e.Command(1, "!deep");
    Check(has(log, "f_deep.luau"), "endless recursion is stopped");
    said.clear();
    Check(e.Command(1, "!players") && !said.empty(), "other scripts still work afterwards");
    e.Unload();
    Check(e.Count() == 0 && !e.Command(1, "!players"), "unload");
    {
        fs::remove_all(dir);
        fs::create_directories(dir);
        put("a.luau",
            R"(On("player_hurt", function(e) e.damage = e.damage / 2; if IsZombie(e.attacker) then Log("bitten by a " .. e.attacker) end end); On("zombie_hurt", function(e) if e.attacker and e.attacker.id == 2 then return true end end)
On("zombie_death", function(e) Log(`{e.attacker} killed {e.victim} head {e.headshot} {e.reason}`) end); On("zombie_spawn", function(e) Log(`new {e.zombie} {e.player == nil}`) end)
AddCommand("z", function(p) for _, z in GetZombies() do z:Hurt(5, p) end SpawnZombie("Runner", p:GetOrigin() + p:GetForward() * 100); p:Give("Machete"); p:SetVelocity(Vector(0, 0, 500)); Log(`{#GetZombies()} {p:GetHealth()}/{p:GetMaxHealth()} {GetItems()[1]}`) end)
AddCommand("nested", function() local l = { function() After(0, function() Log("nested ran") end) end }; l[1]() end)
AddCommand("forever", function(p) while true do p:Hurt(1) end end)
AddCommand("bad", function(p) p:Hurt(1e30) end))");
        put("b.luau",
            "On(\"player_hurt\", function(e) e.damage -= 1 end); On(\"zombie_hurt\", function() error(\"x\") end)");
        put("c.luau", "On(\"player_hurt\", function(e) e.damage = \"lots\" end)");
        log.clear();
        did.clear();
        load();
        Check(e.Count() == 3 && e.Hurt("player_hurt", 1, -7, 20) == 9 && has(log, "bitten by a runner"),
              "scripts change damage in turn, nonsense is ignored");
        Check(e.Hurt("zombie_hurt", -7, 2, 20) == 0 && e.Hurt("zombie_hurt", -7, 1, 20) == 20, "or block it");
        e.Death("zombie_death", -7, 1, true, "damage");
        Check(has(log, "Alice killed runner head true damage"), "deaths");
        e.Fire("zombie_spawn", -9);
        Check(has(log, "new runner true"), "zombies appearing");
        zombies = {};
        e.Command(1, "!z");
        Check(has(log, "0 40/100 Machete"), "no zombies");
        zombies = {-7};
        did.clear();
        e.Command(1, "!z");
        Check(has(log, "1 40/100") && has(did, "-7 hurt 5 1 ") && has(did, "0 spawn") && has(did, " runner") &&
                  has(did, "itemspawn") && has(did, "1 launch 0 0"),
              "one zombie, items, spawning, pushing");
        e.Command(1, "!nested");
        clock += 1;
        e.Tick();
        Check(has(log, "nested ran"), "timers from inside a list or class");
        again = true;
        did.clear();
        e.Command(1, "!forever");
        Check(has(log, "ran for too long"), "hurting in an endless loop is stopped");
        log.clear();
        did.clear();
        e.Command(1, "!bad");
        Check(has(log, "out of range") && did.empty(), "absurd numbers are refused");
        e.Unload();
    }
    {

        struct T {
            std::string name;
            double p[3];
            bool hidden = false, gone = false;
        };

        std::map<int, T> things;
        int next = 1;
        std::map<int, std::vector<std::string>> bag;
        std::vector<std::string> lines;
        int props = 0;
        std::string style;
        double slots = 12, aim = 80;
        const auto was = e.host;
        fs::remove_all(dir);
        fs::create_directories(dir);
        const fs::path from = fs::path(argv[2]) / "plugins" / "backpack";
        fs::copy_file(from / "server" / "backpack.luau", dir / "backpack.luau");
        fs::copy_file(from / "shared" / "item.luau", dir / "item.luau");
        log.clear();
        said.clear();
        owner = nullptr;
        bool fits = true;
        e.host.getCvar = [&](const std::string& n, double* d) {
            *d = n == "BackpackSlots" ? slots : n == "BackpackCount" ? 1 : 0;
            return true;
        };
        e.host.define = [&](const std::string& i, const std::string& n, const std::string&, const std::string&,
                            const std::string&, const std::string&, double) { style = i + "=" + n; };
        e.host.say = [&](const std::string& s) { return e.Command(1, s); };
        std::vector<std::string> mine;
        e.host.grid = [&](const void* o, int id, const std::vector<std::string>& l) {
            owner = o;
            menuId = id;
            title.clear();
            lines.clear();
            mine.clear();
            int g = 0;
            for (auto& x : l)
                if (x[0] == '#') {
                    if (!g++) title = x;
                } else
                    (g < 4 ? lines : mine).push_back(x);
        };
        e.host.text = [&](int id, const std::string& what) {
            if (what.starts_with("named ")) return what.substr(6);
            if (what == "carried") {
                std::string r;
                for (auto& s : bag[id]) r += s + "\n";
                return r;
            }
            return things.count(id) ? things[id].name : std::string();
        };
        e.host.act = [&](int who, const std::string& what, const double* v,
                         const std::string& text) -> std::vector<double> {
            if (what == "alive") return {1};
            if (what == "origin") return {0, 0, 0};
            if (what == "angles") return {aim, 0, 0};
            if (what == "box") {
                ++props;
                return {double(props)};
            }
            if (what == "wear") return {1};
            if (what == "unbox") {
                --props;
                return {1};
            }
            if (what == "itemspawn") {
                things[next] = {text, {v[0], v[1], v[2]}};
                return {double(next++)};
            }
            if (what == "itemdrop") {
                auto& b = bag[who];
                const auto i = std::find(b.begin(), b.end(), text);
                if (i == b.end()) return {};
                b.erase(i);
                things[next] = {text, {50, 0, 0}};
                e.Item("item_drop", who, next++);
                return {1};
            }
            const auto i = things.find(who);
            if (i == things.end() || i->second.gone) return {};
            T& t = i->second;
            if (what == "itemalive") return {1};
            if (what == "itemhidden") return {t.hidden ? 1. : 0.};
            if (what == "itemorigin") return {t.p[0], t.p[1], t.p[2]};
            if (what == "itemmove") {
                std::copy(v, v + 3, t.p);
                return {1};
            }
            if (what == "itemhide") {
                t.hidden = v[0] != 0;
                return {1};
            }
            if (what == "itemfits") return {fits ? 1. : 0.};
            if (what == "itemgive") {
                t.hidden = false;
                t.p[0] = t.p[1] = t.p[2] = 0;
                if (fits) {
                    bag[int(v[0])].push_back(t.name);
                    t.gone = true;
                }
                return {1};
            }
            return {};
        };
        std::function<void(double)> run = [&](double s) {
            for (const double to = clock + s; clock < to; clock += 0.1) e.Tick();
        };
        auto pick = [&](int n) {
            e.Gridded(owner, menuId, n);
            run(0.5);
        };
        auto wear = [&](int who, int id) {
            if (e.Item("item_use", who, id, "Pickup")) return false;
            if (fits) {
                bag[who].push_back(things[id].name);
                things[id].gone = true;
            }
            run(0.3);
            return true;
        };
        auto toss = [&](int who, const char* n, double x) {
            things[next] = {n, {x, 0, 0}};
            e.Item("item_drop", who, next);
            return next++;
        };
        load();
        Check(e.Count() == 2 && style == "Gear_PowerCable=Backpack", "backpack: loads");
        e.Fire("player_spawn", 1);
        e.Fire("player_spawn", 2);
        run(1.5);
        Check(things.size() == 1 && things[1].name == "Gear_PowerCable", "backpack: one on the map");
        Check(e.Item("item_use", 1, 1, "OpenHeld") && title == "#8 Weapons" && lines.empty(),
              "backpack: using it opens it");
        const int far = toss(1, "Melee_Crowbar", 900), bat = toss(1, "Melee_BaseballBat", 130);
        run(3);
        Check(things[bat].hidden && !things[far].hidden, "backpack: takes what is dropped on it, not what is far away");
        aim = -30;
        const int pills = toss(2, "Med_Pills", 900);
        aim = 80;
        run(1);
        Check(things[pills].hidden, "backpack: takes what is dropped while looking at it");
        Check(!e.Item("item_use", 1, far), "backpack: other things are picked up as always");
        e.Item("item_use", 1, 1, "OpenHeld");
        Check(title == "#8 Weapons" && lines == std::vector<std::string>({"Melee_BaseballBat", "Med_Pills"}),
              "backpack: shows what is inside");
        Check(wear(1, 1) && things[1].gone && bag[1].size() == 1 && props == 1 && things[bat].hidden,
              "backpack: put on, with everything inside");
        run(10);
        e.Fire("item_select", 1, "Melee_Crowbar");
        title.clear();
        e.Fire("item_select", 1, "Gear_PowerCable");
        Check(title == "#8 Weapons", "backpack: opens from the wheel");
        pick(1000);
        Check(things[pills].gone && bag[1].back() == "Med_Pills" && lines.size() == 1 &&
                  mine == std::vector<std::string>({"Med_Pills"}),
              "backpack: something out of it");
        pick(3000);
        Check(lines.size() == 2 && lines[1] == "Med_Pills" && mine.empty() && things[next - 1].hidden,
              "backpack: and back in, while worn");
        pick(1000);
        {
            auto& b1 = bag[1];
            b1.erase(std::find(b1.begin(), b1.end(), "Gear_PowerCable"));
            things[next] = {"Gear_PowerCable", {50, 0, 0}};
            e.Item("item_drop", 1, next++);
        }
        run(0.5);
        const int down = next - 1;
        Check(!things[down].gone && things[down].name == "Gear_PowerCable" && props == 0, "backpack: taken off");
        std::string mailed;
        e.host.mail = [&](int id, const std::string& s) {
            if (id == 2) mailed += s;
        };
        e.Fire("player_ready", 2);
        e.Item("item_use", 2, down, "OpenHeld");
        run(0.5);
        const size_t g = mailed.find("[\"grid\",");
        Check(g != mailed.npos && mailed.find("Weapons") != mailed.npos &&
                  mailed.find("Melee_BaseballBat") != mailed.npos,
              "backpack: a guest gets the squares too");
        const std::string to = g == mailed.npos ? "" : mailed.substr(g, mailed.find(",[", g) - g);
        e.Fire("screen", 2, to + ",1,9]");
        Check(bag[2].empty(), "backpack: a square that is not there is no answer");
        e.Fire("screen", 2, "nonsense");
        e.Fire("screen", 2, "[\"grid\"]");
        e.Item("item_use", 2, down, "OpenHeld");
        mailed.clear();
        run(0.5);
        const size_t h = mailed.find("[\"grid\",");
        e.Fire("screen", 2, mailed.substr(h, mailed.find(",[", h) - h) + ",1,1]");
        Check(bag[2].size() == 1 && things[bat].gone, "backpack: and answers there");
        slots = 1;
        const int a = toss(1, "A", 50);
        run(1);
        const int b = toss(1, "B", 50);
        run(1);
        Check(things[a].hidden && !things[b].hidden, "backpack: full");
        fits = false;
        wear(1, down);
        run(6);
        e.Item("item_use", 1, down, "OpenHeld");
        Check(lines.size() == 1, "backpack: too heavy to put on, nothing is lost");
        const size_t before = bag[1].size();
        for (int k = 0; k < 3; ++k) pick(k * 1000);
        Check(things[a].hidden && !things[a].gone && bag[1].size() == before && lines.size() == 1,
              "backpack: no room, it stays in the bag");
        fits = true;
        wear(1, down);
        const int other = toss(2, "Gear_PowerCable", 0);
        Check(!wear(1, other), "backpack: one each");
        bag[1].clear();
        run(6);
        Check(!things[a].hidden && !things[a].gone, "backpack: spills when its wearer is gone");
        {
            bool bad = false;
            for (auto& l : log)
                if (const auto spot = l.find(".luau:"); spot != l.npos && isdigit(uint8_t(l[spot + 6]))) {
                    bad = true;
                    printf("     %s\n", l.c_str());
                }
            Check(!bad, "backpack: no errors");
        }
        e.Unload();
        e.host = was;
    }
    {
        fs::remove_all(dir);
        fs::create_directories(dir / "assets");
        std::ofstream(dir / "assets" / "here.txt") << "mine";
        put("x.luau",
            "if not pcall(ReadAsset, \"../x.txt\") then Log(\"no way out\") end Log(\"none \" .. "
            "tostring(ReadAsset(\"nothere.txt\") == nil)) Log(\"own \" .. tostring(ReadAsset(\"here.txt\")))");
        log.clear();
        load();
        Check(has(log, "no way out") && has(log, "none true") && has(log, "own mine"), "assets: only the mod's own");
        e.Unload();
    }
    {
        fs::remove_all(dir);
        fs::create_directories(dir);
        fs::copy_file(fs::path(argv[2]) / "examples" / "showcase" / "server" / "showcase.luau", dir / "showcase.luau");
        double gravity = 800;
        e.host.getCvar = [&](const std::string& n, double* d) {
            *d = gravity;
            return n == "sv_gravity";
        };
        e.host.setCvar = [&](const std::string&, double d) {
            gravity = d;
            return true;
        };
        said.clear();
        log.clear();
        load();
        Check(e.Count() == 1, "showcase loads");
        e.Fire("map_start", 0, "Farm");
        e.Fire("player_connect", 1);
        e.Fire("player_connect", 1);
        Check(has(said, "1|Visit #2"), "showcase: saved visits");
        auto run = [&](double s) {
            for (const double to = clock + s; clock < to;) {
                clock += 0.1;
                at[0] += 50;
                e.Tick();
            }
        };
        for (auto* c : {"!demo", "!info", "!cp", "!best"}) e.Command(1, c);
        Check(has(said, "1|Farm, 2 playing, gravity 800") && has(said, "1|No record yet"), "showcase: info");
        const double x = at[0];
        at[0] += 900;
        e.Command(1, "!tp");
        Check(at[0] == x, "showcase: checkpoint");
        const double z = at[2];
        e.Command(1, "!up 9999");
        Check(at[2] == z + 250, "showcase: up, within limits");
        e.Command(1, "!run 5");
        run(6);
        e.Command(1, "!best");
        Check(has(said, "0|New record: Alice with 5.0 m/s") && has(said, "1|Alice, 5.0 m/s"),
              "showcase: timed run and record");
        e.Fire("player_say", 2, "GG");
        Check(has(said, "says good game!"), "showcase: chat");
        e.Command(2, "!lowgrav");
        Check(gravity == 800, "showcase: admins only");
        e.Command(1, "!lowgrav 5");
        Check(gravity == 200, "showcase: low gravity");
        run(6);
        Check(gravity == 800, "showcase: and back");
        e.Command(1, "!lowgrav");
        load();
        Check(gravity == 800, "showcase: and back when the map ends first");
        for (auto* c : {"!look", "!doors", "!lamp"}) e.Command(1, c);
        Check(has(said, "1|Nothing there") && has(said, "1|0 doors open"), "showcase: look, doors, lamp");
        did.clear();
        e.Command(1, "!horde 7 runner");
        Check(std::count_if(did.begin(), did.end(),
                            [](auto& d) { return d.find("0 spawn") == 0 && d.find("runner") != d.npos; }) == 7 &&
                  has(said, "1|7 on their way"),
              "showcase: horde");
        for (int i = 0; i < 25; ++i) e.Death("zombie_death", -7, 1, false, "damage");
        e.Command(1, "!kills");
        Check(has(said, "0|Alice has 25 kills") && has(said, "1|25 kills"), "showcase: kills");
        Check(e.Hurt("player_hurt", 1, -7, 10) == 10, "showcase: normal damage");
        e.Command(2, "!vampire");
        e.Command(1, "!vampire");
        did.clear();
        Check(e.Hurt("player_hurt", 1, -7, 10) == 15 && e.Hurt("zombie_hurt", -7, 1, 50) == 50 && has(did, "1 heal 5"),
              "showcase: vampire");
        did.clear();
        zombies = {-7, -8};
        for (auto* c : {"!horde", "!wipe", "!leap"}) e.Command(1, c);
        Check(has(did, "-8 kill") && has(did, "1 launch") && has(said, "1|2 gone"), "showcase: wipe, leap");
        zombies.clear();
        e.Command(1, "!countdown 2");
        run(5);
        Check(has(said, "0|2...") && has(said, "0|1...") && std::count(said.begin(), said.end(), "0|Go!") == 1,
              "showcase: countdown");
        e.Fire("player_disconnect", 1);
        bool clean = true;
        for (auto& l : log)
            if (l.find("luau:") != std::string::npos && l.find("showcase running") == std::string::npos &&
                l.find(": loaded") == std::string::npos) {
                clean = false;
                printf("     %s\n", l.c_str());
            }
        Check(clean, "showcase: no script errors");
        e.Unload();
    }
    {
        const auto was = e.host;
        fs::remove_all(dir);
        fs::create_directories(dir);
        std::vector<std::string> asked;
        Value given;
        double open = 0;
        int gone = 0;
        auto show = [](auto& self, const Value& v) -> std::string {
            switch (v.kind) {
                case Value::Bool:
                    return v.n != 0 ? "true" : "false";
                case Value::Int:
                    return std::to_string(int(v.n));
                case Value::Float: {
                    char b[40];
                    snprintf(b, sizeof b, "%g", v.n);
                    return b;
                }
                case Value::Text:
                    return "'" + v.s + "'";
                case Value::Vec: {
                    char b[80];
                    snprintf(b, sizeof b, "(%g %g %g)", v.v[0], v.v[1], v.v[2]);
                    return b;
                }
                case Value::Object:
                    return "#" + std::to_string(int(v.n));
                case Value::List: {
                    std::string r = "[";
                    for (auto& x : v.list) r += self(self, x) + " ";
                    return r + "]";
                }
                case Value::Table: {
                    std::string r = "{";
                    for (size_t i = 0; i < v.list.size(); ++i) r += v.keys[i] + "=" + self(self, v.list[i]) + " ";
                    return r + "}";
                }
                default:
                    return "null";
            }
        };
        e.host.engine = [&](const std::string& what, int id, const std::string& name,
                            const std::vector<Value>& a) -> Value {
            std::string l = what + " " + std::to_string(id) + " " + name;
            for (auto& x : a) l += " " + show(show, x);
            asked.push_back(l);
            Value r;
            const auto thing = [](int n, int w = 0) {
                Value v;
                v.kind = Value::Object;
                v.n = n;
                v.who = w;
                return v;
            };
            const auto num = [](double n) {
                Value v;
                v.kind = Value::Float;
                v.n = n;
                return v;
            };
            if (what == "find") {
                r.kind = Value::List;
                if (name == "KDoorBase") r.list = {thing(7), thing(8, 1), thing(9, -7)};
                return r;
            }
            if (what == "body") {
                r.kind = Value::Int;
                r.n = 100 + id;
                return r;
            }
            if (what == "unhook") {
                ++gone;
                return r;
            }
            if (what == "hook") {
                r.kind = Value::Int;
                r.n = 5;
                return r;
            }
            if (what == "class") {
                r.kind = Value::Text;
                r.s = "BP_Door_C";
                return r;
            }
            if (what == "get" && name == "Openable") return thing(70);
            if (what == "get" && name == "Open") return num(open);
            if (what == "get" && name == "Bad") {
                r.kind = Value::Error;
                r.s = "BP_Door_C has no Bad";
                return r;
            }
            if (what == "get" && name == "Where") {
                r.kind = Value::Vec;
                r.v[0] = 1;
                r.v[1] = 2;
                r.v[2] = 3;
                return r;
            }
            if (what == "call" && name == "IsOpen") {
                r.kind = Value::Bool;
                r.n = open;
                return r;
            }
            if (what == "set") {
                given = a[0];
                r.kind = Value::Bool;
                r.n = 1;
            }
            return r;
        };
        put("a.luau",
            R"(local l = FindActors("KDoorBase"); Log(`{#l} {l[1].id == 7}{IsPlayer(l[2])}{IsZombie(l[3])} {l[2]} {l[1]}`)
local d = GetDoors()[1]; d:Open(l[2]); d:Set("Spot", Vector(1, 2, 3)); d:Set("All", { list = { 1, 2.5, "x", false, true }, who = l[3] }); Log("at " .. d:Get("Where") + Vector(1, 1, 1))
local ok, x = pcall(d.Get, d, "Bad"); Log(`caught {x}`); d:Get("Openable"); d:Call("Three", 1, nil, 3)
On("door_open", function(e) Log(`door {e.value} {e.entity}`) end); d:Watch("Open", function(now, old) Log(`watch {old} to {now}`) end)
HookFunction("KDoorBase", "Fall", function(c) Log(`hook {c.args.How} {c.entity}`); return true end)
local v = Vector(3, 4, 0); Log(string.format("%g %g %.1f %g", v:Length(), v:Dot(Vector(1, 1, 1)), v:Normalize().x, v:Cross(Vector(0, 0, 1)).x) .. ` {Vector(0, 5, 0):ToAngles()} {-v} {v / 2} {v == Vector(3, 4)}`)
for i = 1, 500 do local n, f = RandomInt(3, 5), RandomFloat(1, 2); if n < 3 or n > 5 or f < 1 or f > 2 then Log("random is wrong") end end
local s = { a = { 1, 2.5, "q\"\n", { c = false } }, n = -7, v = Vector(1, 2, 3) }; local j = FromJson(ToJson(s)); Log(`json {j.a[3] == s.a[3]}{j.a[4].c == false}{j.a[2] == 2.5}{j.n == -7}{type(j.a[1])}{j.v.y}`); for _, t in { "{", "[1,]", "nope", "\"x", "1 2", "{\"a\" 1}" } do if pcall(FromJson, t) then Log("took " .. t) end end
SaveData({ list = { 1, 2, { 3 } }, t = { x = 1.5 } }); local b = LoadData(); Log(`saved {b.list[3][1]} {b.t.x}`)
Log(`same {l[1] == FindActors("KDoorBase")[1]}{GetPlayer(1) == GetPlayers()[1]}{GetPlayer(1) == GetPlayer(2)}{l[1] == GetPlayer(1)}`)
local deep = {}; deep[1] = deep; Log(`deep {pcall(ToJson, deep)}`); Log(`frozen {pcall(function() Vector = 1; string.find = nil end)} {pcall(table.insert, getmetatable(d), 1)}`))");
        log.clear();
        asked.clear();
        load();
        Check(has(log, "3 truetruetrue Alice BP_Door_C"), "entities: players and zombies come back as such");
        Check(has(asked, "call 70 Open #101"), "entities: calls, with a player as a value");
        Check(has(asked, "set 7 Spot (1 2 3)") && has(asked, "set 7 All {") && has(asked, "[1 2.5 'x' false true ]") &&
                  has(asked, "who=#93"),
              "entities: every kind of value");
        Check(has(log, "at 2 3 4"), "entities: vectors come back");
        Check(has(log, "caught BP_Door_C has no Bad"), "entities: errors reach the script");
        Check(has(asked, "call 7 Three 1 null 3"), "entities: nil among the values keeps its place");
        Check(has(log, "same truetruefalsefalse"), "entities: the same thing is equal");
        Check(has(log, "frozen false"), "what scripts start with is read-only");
        Check(has(log, "5 7 0.6 4 0 90 0 -3 -4 -0 2 2 0 true"), "vectors");
        Check(!has(log, "random is wrong"), "random numbers");
        Check(has(log, "json truetruetruetruenumber2") && !has(log, "took "),
              "JSON, there and back, and nonsense is refused");
        Check(has(log, "saved 3 1.5"), "tables and lists are saved");
        Check(has(log, "deep false"), "a list inside itself does no harm");
        const auto until = [&](double s) {
            for (const double end = clock + s; clock < end; clock += 0.1) e.Tick();
        };
        until(1.5);
        open = 1;
        log.clear();
        until(1.5);
        Check(has(log, "door true BP_Door_C") && has(log, "watch 0 to 1"), "changes are noticed");
        Value who2, how;
        who2.kind = Value::Object;
        who2.n = 7;
        how.kind = Value::Table;
        how.keys = {"How"};
        Value slow;
        slow.kind = Value::Text;
        slow.s = "slowly";
        how.list = {slow};
        Check(e.Called(5, who2, how) && has(log, "hook slowly BP_Door_C") && !e.Called(6, who2, how), "hooks");
        e.Unload();
        Check(gone == 1, "hooks end with the script");
        e.host = was;
    }
    {
        fs::remove_all(dir);
        fs::create_directories(dir);
        const auto was = e.host;
        e.host.addNative = [&](const std::string& n) { return n != "taken.x" && !e.HasNative(n); };
        e.host.hasNative = [&](const std::string& n) { return e.HasNative(n); };
        e.host.callNative = [&](const std::string& n, const std::string& t) { return e.Native(n, t); };
        e.host.forward = [&](const std::string& n, const std::string& t) { e.Forward(n, t); };
        put("a.luau", R"(AddNative("a.twice", function(t) return t .. t end) AddNative("a.nil", function() end)
AddNative("a.bad", function() error("oops") end) AddNative("a.loop", function(t) return CallNative("a.loop", t) end)
OnForward("b.hi", function(t) Log("heard " .. t) end)
Log(`taken {pcall(AddNative, "taken.x", print)}`))");
        put("b.luau",
            R"(Log(`got {CallNative("a.twice", "ab")} {CallNative("a.nil")} {CallNative("a.bad")} {CallNative("no.no")}`)
Log(`second {pcall(AddNative, "a.twice", print)}`) Log(`has {HasNative("a.twice")} {HasNative("no.no")} loop {CallNative("a.loop", "x")}`) Forward("b.hi", 5))");
        log.clear();
        load();
        Check(e.Count() == 2 && has(log, "got abab nil nil nil") && has(log, "has true false loop nil"), "natives");
        Check(has(log, "heard 5") && has(log, "taken false"), "forwards");
        Check(has(log, "second false"), "a name has one owner");
        Check(has(log, "oops"), "an error in a native is that script's");
        e.host = was;
        log.clear();
    }
    {
        fs::remove_all(dir);
        fs::create_directories(dir / "lib");
        fs::create_directories(dir / "scripts");
        std::ofstream(dir / "lib" / "util.luau")
            << "count = (count or 0) + 1\nreturn { double = function(n) return n * "
               "2 end }";
        std::ofstream(dir / "lib" / "self.luau") << "return require('self')";
        const auto was = e.host;
        const auto people = who;
        who = {{1, "Alice", "1", true, true}, {2, "Bob", "2", false, false}};
        std::vector<std::string> drawn, asked, acts, here;
        Engine c;
        std::string to, menu;
        int ask = 0;
        const void* by = nullptr;
        e.host.client = false;
        e.host.mail = [&](int id, const std::string& s) {
            if (id == 2 && s[0] == 2) c.Fire("screen", 0, s.substr(1));
            if (id == 2 && s[0] != 2) c.Fire("message", 0, s);
        };
        e.host.hud = [&](const std::string& n, const std::string& t, double, double, double, int) {
            here.push_back(n + "=" + t);
        };
        c.host = was;
        c.host.client = true;
        c.host.clients = [] { return std::vector<Client>{{1, "", "", false, false}}; };
        c.host.hud = [&](const std::string& n, const std::string& t, double, double, double, int) {
            drawn.push_back(n + "=" + t);
        };
        const auto act = was.act;
        c.host.act = [&](int id, const std::string& what, const double* v, const std::string& t) {
            if (what != "alive") acts.push_back(what + " " + t);
            if (what == "box") return std::vector<double>{7};
            if (what == "key") return std::vector<double>{here.empty() ? 0. : 1.};
            return act(id, what, v, t);
        };
        c.host.menu = [&](const void* o, int id, const std::string& t, const std::vector<std::string>& l) {
            by = o;
            ask = id;
            menu = t;
            for (auto& x : l) menu += "|" + x;
        };
        c.host.answer = [&](const std::string& s) {
            asked.push_back(s);
            if (s == "\2hello")
                e.Fire("player_ready", 2);
            else if (s[0] == 2)
                e.Fire("screen", 2, s.substr(1));
            else
                e.Fire("client_message", 2, s);
            return true;
        };
        c.builtin = kScreen;
        std::ofstream(dir / "scripts" / "s.luau") << R"(
local function why(...) return select(2, pcall(...)) end
local util = require("util") require("util")
Log(`lib {util.double(4)} {count} {why(require, "none")} {why(require, "../x")} {why(require, "self")}`)
Everyone:SetHudText("late", "for later", 0.5, 0.5)
local box = CreateBox(Vector(1, 2, 3), Vector(10, 10, 10), "grid")
box:SetOrigin(Vector(4, 5, 6))
box:SetSolid(false)
On("player_ready", function(e)
    if e.player.id ~= 2 then return end
    e.player.data.seen = true
    e.player:SetHudText("one", "just you")
    e.player:ShowMessage("Hi", 1)
    Log(`kept {GetPlayer(2).data.seen} {pcall(function() e.player.score = 1 end)}`)
    e.player:ShowMenu("Pick", { "A", "B" }, function(n) Log(`picked {n}`) end)
end)
On("client_message", function(e) Log(`{e.player.name} says {e.text}`) end)
OnKey("G", function(p, down) Log(`key {p.name} {down}`) end)
AddCommand("gone", function() box:Remove() Everyone:RemoveHud("late") end)
AddCommand("vote", function() StartVote("V", { "x", "y" }, 5, function(w, n) Log(`vote {w} {n[1]}{n[2]}`) end) end)
Async(function() Log("wait 1") Wait(2) Log("wait 2") error("late trouble") end)
Log(why(Wait, 1))
Log(table.concat(SplitArgs('give  "fire axe" 2 "open'), "+"))
Log(`{Remap(5, 0, 10, 0, 100)} {Approach(1, 9, 3)} {AngleDifference(350, 10)}`)
local z = CreateZone(Vector(0, 0, 0), 50)
z:OnEnter(function(p) Log(`in {p.name}`) end):OnLeave(function(p) Log(`out {p.name}`) end)
local function f() Log("not off") end
On("client_message", f) Log(`off {Off("client_message", f)} {Off("client_message", f)}`)
)";
        std::ofstream(dir / "c.luau") << "On('message', function(e) Log('plain ' .. e.text) end) AddCommand('hey', "
                                         "function() SendToServer('hey') end)";
        log.clear();
        here.clear();
        const double origin[3] = {at[0], at[1], at[2]};
        at[0] = at[1] = at[2] = 0;
        c.Load({{"test", dir, dir / "data"}});
        e.Load({{"test", dir / "scripts", dir / "data"}});
        Check(c.Count() == 1 && e.Count() == 1, "ours is not counted");
        auto both = [&](double s) {
            for (const double until = clock + s; clock < until; clock += 0.25) {
                c.Tick();
                c.Frame(0.01);
                e.Tick();
            }
        };
        Check(has(log, "lib 8 1 require: no lib/none") && has(log, "without .luau") && has(log, "needs itself"),
              "modules run once, and only those of the mod");
        both(1);
        Check(has(drawn, ":late=for later") && has(drawn, ":one=just you") && has(drawn, "message=Hi"),
              "text on another screen, also for those who come later");
        Check(has(acts, "box 10") && has(acts, "boxmove") && has(acts, "boxghost"), "boxes and what became of them");
        Check(has(log, "kept true false"), "data stays with a player, other fields are refused");
        Check(menu == "Pick|A|B", "a real menu for a guest");
        c.Picked(by, ask, 1);
        Check(has(log, "picked 2"), "and the choice comes back");
        both(2);
        Check(has(drawn, "message=") && drawn.back().ends_with("="), "a message goes away");
        Check(has(log, "key Bob true"), "keys of guests");
        c.Command(1, "!hey");
        Check(has(log, "Bob says hey"), "client scripts write to the server");
        Check(has(log, "wait 1") && has(log, "wait 2") && has(log, "late trouble") && has(log, "Wait: only"),
              "waiting");
        Check(has(log, "give+fire axe+2+open") && has(log, "50 4 -20"), "small helpers");
        at[0] = 500;
        both(1);
        Check(has(log, "in Alice") && has(log, "out Bob"), "zones");
        Check(has(log, "off true false") && !has(log, "not off"), "listeners can go");
        e.Command(1, "!vote");
        both(0.5);
        Check(menu == "V|x|y" && title == "V", "a vote for everybody");
        c.Picked(by, ask, 0);
        both(6);
        Check(has(log, "vote 1 10"), "ends with the time");
        acts.clear();
        e.Command(1, "!gone");
        both(0.5);
        Check(has(acts, "unbox") && drawn.back().ends_with(":late="), "and everything can go again");
        for (auto* bad : {"[]", "[1]", "{}", "[\"menu\"]", "[\"menu\",\"test/s.luau\",{},1e99]", "[\"key\",\"G\"]",
                          "[\"key\",7,true]", "[\"grid\",\"test/s.luau\",1,1,1]", "\1\2"})
            e.Fire("screen", 2, bad);
        e.Fire("player_disconnect", 2);
        std::copy_n(origin, 3, at);
        int wrong = 0;
        for (auto& l : log)
            if (const size_t p = l.find(".luau:");
                p != l.npos && isdigit(uint8_t(l[p + 6])) && l.find("late trouble") == l.npos)
                ++wrong, printf("     %s\n", l.c_str());
        Check(!wrong, "no errors, whatever a guest answers");
        c.Unload();
        e.Unload();
        e.host = was;
        who = people;
        title.clear();
        log.clear();
    }
    {
        fs::remove_all(dir);
        fs::create_directories(dir);
        fs::copy_file(fs::path(argv[2]) / "plugins" / "map-vote" / "server" / "map-vote.luau", dir / "v.luau");
        fs::copy_file(fs::path(argv[2]) / "plugins" / "cheats" / "client" / "cheats.luau", dir / "c.luau");
        fs::copy_file(fs::path(argv[2]) / "plugins" / "cheats" / "server" / "players.luau", dir / "p.luau");
        e.host.getCvar = [](const std::string& n, double* d) {
            *d = n == "MapsInVote" ? 5 : 20;
            return true;
        };
        map = "Pottsville";
        said.clear();
        log.clear();
        added.clear();
        auto pick = [&](int n) { e.Picked(owner, menuId, n); };
        auto wait = [&](double s) {
            for (const double to = clock + s; clock < to; clock += 0.25) e.Tick();
        };
        std::string more = "kz_x\nFarm", loaded;
        bool there = true;
        e.host.callNative = [&](const std::string& n, const std::string& t) -> std::optional<std::string> {
            if (!there) return {};
            if (n == "source-maps.load") loaded = t;
            return n == "source-maps.list" ? more : "1";
        };
        there = false;
        load();
        Check(e.Count() == 3 && has(added, "rtv") && has(added, "noclip") && added.size() == 19,
              "vote and cheats add their commands");
        e.Command(1, "noclip", true);
        e.Command(1, "!give crowbar");
        Check(has(cheats, "noclip") && has(cheats, "give crowbar"), "cheats");
        did.clear();
        e.Command(1, "!goto bob");
        Check(has(did, "1 teleport") && !has(did, "2 teleport"), "goto moves the one who asks");
        did.clear();
        e.Command(1, "!bring bob");
        Check(has(did, "2 teleport") && !has(did, "1 teleport"), "bring moves the other");
        did.clear();
        said.clear();
        e.Command(2, "!bring alice");
        Check(has(said, "2|Admins only") && !has(did, "teleport"), "only admins move players");
        e.Command(1, "!goto alice");
        e.Command(1, "!goto zed");
        Check(has(said, "That is you") && has(said, "No single player matches zed") && !has(did, "teleport"),
              "and only to one other player");
        e.Command(1, "!nominate");
        Check(title == "Nominate" && items.size() == 3, "nominate shows every map");
        pick(1);
        Check(has(said, "Already playing Pottsville"), "but not the one being played");
        Check(!e.Fire("player_say", 2, "Nominate broad") && has(said, "nominated Broadway"),
              "nominate by part of a name, without a !");
        e.Command(2, "!nominate zzz");
        Check(has(said, "2|No map called zzz"), "unknown map");
        title.clear();
        e.Fire("player_say", 1, "rtv is a command");
        e.Fire("player_say", 1, "!rtv");
        Check(title.empty(), "a sentence is no vote, and !rtv does not count twice");
        Check(!e.Fire("player_say", 1, "RTV ") && title == "Next map" && items.size() == 3 && items[0] == "Broadway" &&
                  items[1] == "Farm" && items[2] == "Keep playing",
              "a vote: nominated first, not the current map");
        e.Command(2, "!rtv");
        Check(has(said, "2|Vote in progress"), "one at a time");
        Check(!e.Command(2, "!9") && e.Command(2, "!1") && !e.Command(2, "!1"), "others vote, once");
        pick(0);
        Check(has(said, "0|Next map: Broadway"), "the winner");
        wait(3);
        Check(map == "Pottsville", "after a moment");
        wait(2);
        Check(map == "Broadway", "it opens");
        said.clear();
        e.Command(1, "!rtv");
        pick(int(items.size()) - 1);
        wait(21);
        Check(has(said, "0|Map stays"), "or everybody stays");
        said.clear();
        e.Command(1, "!rtv");
        const int old = menuId;
        wait(21);
        Check(has(said, "0|Map stays") && title.empty(), "nobody votes");
        said.clear();
        e.Picked(owner, old, 0);
        Check(said.empty(), "a closed menu does nothing");
        {
            there = true;
            said.clear();
            map = "Pottsville";
            e.Command(1, "!nominate kz");
            Check(has(said, "nominated kz_x"), "maps of another mod can be nominated");
            e.Command(1, "!rtv");
            Check(items.size() == 4 && items[0] == "kz_x", "and voted for, each once");
            e.Command(2, "!nominate zzz");
            e.Forward("source-maps.changed", "");
            Check(!has(said, "Vote cancelled"), "nothing went away");
            there = false;
            e.Forward("source-maps.changed", "");
            Check(title.empty() && has(said, "0|Vote cancelled"), "without that mod the vote ends");
            wait(21);
            Check(!has(said, "Map stays") && !has(said, "Next map"), "for good");
            said.clear();
            e.Command(2, "!nominate kz");
            Check(has(said, "2|No map called kz"), "and its maps are gone");
            e.Command(1, "!rtv");
            Check(items.size() == 3, "votes go on without them");
            pick(int(items.size()) - 1);
            wait(21);
            there = true;
            e.Command(1, "!nominate kz");
            e.Command(1, "!rtv");
            pick(0);
            wait(21);
            Check(has(said, "0|Next map: kz_x"), "back again");
            there = false;
            e.Forward("source-maps.changed", "");
            wait(5);
            Check(loaded.empty() && has(said, "0|Vote cancelled"), "a winner that goes before it opens");
            there = true;
            e.Command(1, "!nominate kz");
            e.Command(1, "!rtv");
            pick(0);
            wait(25);
            Check(loaded == "kz_x" && map == "Pottsville", "the other mod loads its own");
            there = false;
            title.clear();
        }
        who.push_back({3, "Cy", "3", false, false});
        said.clear();
        e.Command(2, "!rtv");
        Check(has(said, "wants a map vote (1/2)"), "half of the players have to want it");
        e.Fire("player_disconnect", 2);
        e.Command(3, "!rtv");
        Check(title.empty(), "leaving takes the wish back");
        e.Command(1, "!rtv");
        Check(title == "Next map", "enough");
        bool clean = true;
        for (auto& l : log)
            if (l.find("luau:") != std::string::npos && l.find(": loaded") == l.npos) {
                clean = false;
                printf("     %s\n", l.c_str());
            }
        Check(clean, "no script errors");
        e.Unload();
    }
    {
        fs::remove_all(dir);
        fs::create_directories(dir);
        std::string next;
        const auto was = e.host;
        e.host.nextMap = [&](const std::string& m) {
            next = m;
            return true;
        };
        e.builtin = kVotes;
        who = {{1, "Alice", "1", true, true}, {2, "Bob", "2", false, false}};
        map = "Farm";
        added.clear();
        log.clear();
        load();
        Check(!e.Count() && has(added, "callvote"), "every server has votes");
        auto pick = [&](int n) { e.Picked(owner, menuId, n); };
        auto wait = [&](double s) {
            for (const double to = clock + s; clock < to; clock += 0.25) e.Tick();
        };
        e.Command(1, "!callvote");
        Check(title == "Call vote", "a menu of what to vote on");
        pick(1);
        Check(title == "Map", "and of the maps");
        pick(1);
        Check(title == "Play Pottsville next?", "everybody gets asked");
        pick(0);
        said.clear();
        e.Command(1, "!callvote restart");
        Check(has(said, "already running"), "one at a time");
        wait(21);
        Check(next.empty() && has(said, "Vote failed"), "one of two is not enough");
        e.Command(1, "!callvote nextmap Broadway");
        Check(has(said, "one vote a minute"), "nobody can spam them");
        who.pop_back();
        wait(60);
        e.Command(1, "!callvote nextmap broadway");
        pick(0);
        wait(21);
        Check(next == "Broadway" && map == "Farm", "the next map");
        wait(60);
        e.Command(1, "!callvote map Broadway");
        pick(1);
        wait(21);
        Check(map == "Farm", "a no");
        wait(60);
        e.Command(1, "!callvote map Broadway");
        pick(0);
        wait(21);
        Check(map == "Broadway", "a map right away");
        wait(60);
        map = "Farm";
        said.clear();
        e.Command(1, "!callvote map Narnia");
        Check(has(said, "No map is called Narnia"), "only maps there are");
        e.Command(1, "!callvote restart");
        pick(0);
        wait(21);
        Check(has(said, "Vote passed") &&
                  std::none_of(log.begin(), log.end(),
                               [](auto& l) { return l.find("luau:") != l.npos || l.find("votes:") != l.npos; }),
              "a restart, and no errors");
        e.Unload();
        e.builtin.clear();
        e.host = was;
    }
    {  // three steps: Q_A, Q_B, Q_C
        for (auto& f : fs::directory_iterator(dir))
            if (f.path().extension() == ".luau") fs::remove(f);
        const auto old = e.host.engine;
        std::vector<std::string> did2;
        std::map<std::string, std::string> state{{"Q_A", "InProgress"}, {"Q_B", "NotStarted"}, {"Q_C", "Success"}};
        const auto text = [](const std::string& t) {
            Value v;
            v.kind = Value::Text;
            v.s = t;
            return v;
        };
        const auto of = [](Value::Kind k, double n) {
            Value v;
            v.kind = k;
            v.n = n;
            return v;
        };
        const auto list = [&](std::vector<double> ids) {
            Value v;
            v.kind = Value::List;
            for (double i : ids) v.list.push_back(of(Value::Object, i));
            return v;
        };
        const auto table = [](std::vector<std::pair<std::string, Value>> l) {
            Value v;
            v.kind = Value::Table;
            for (auto& [k, x] : l) {
                v.keys.push_back(k);
                v.list.push_back(x);
            }
            return v;
        };
        const std::string steps[] = {"Q_A", "Q_B", "Q_C"};
        int quests = 0, taps = 0;
        std::map<std::string, int> tap;
        // 1 manager, 2 its component, 3 main group, 11.. nodes, 21.. their quests, 50.. what we started, 90 its line
        e.host.engine = [&](const std::string& what, int id, const std::string& name,
                            const std::vector<Value>& a) -> Value {
            if (what == "find") return list(name == "KQuestManager" ? std::vector<double>{1} : std::vector<double>{});
            if (what == "hook") {
                tap[a.empty() ? "" : a[0].s] = ++taps;
                return of(Value::Int, taps);
            }
            if (what == "class") return text("x");
            if (what == "isa") return of(Value::Bool, id == 40 && name == "KQuestScript_Objective");
            if (what == "name") return text(id >= 21 && id <= 23 ? steps[id - 21] : "?");
            if (what == "get") {
                if (name == "GlobalQuestComponent") return of(Value::Object, 2);
                if (name == "QuestAsset") return of(Value::Object, id + 10);
                if (name == "SubScripts") return list({40});
                if (name == "PostedObjectiveLogFiles") return list({90});
                if (name == "Objective.DisplayedObjective") return text("Do it");
                if (name == "CompletedQuests") return list({});
                return {};
            }
            if (what == "call" && name == "GetMainQuest") return of(Value::Object, 3);
            if (what == "call" && name == "GetAllQuestNodes") return list({11, 12, 13});
            if (what == "call" && name == "GetQuestState")
                return text(a[0].kind == Value::Object ? state[steps[int(a[0].n) - 21]] : "NotStarted");
            did2.push_back(what + " " + std::to_string(id) + " " + name + (a.empty() ? "" : " " + a[0].s));
            if (what == "dress")
                for (auto& x : a[0].list) did2.back() += " " + x.s;
            if (what == "hold") return of(Value::Int, 77);
            if (what == "call" && name == "BP_StartQuest")
                return table({{"bStarted", of(Value::Bool, 1)}, {"Quest", of(Value::Object, 50 + quests++)}});
            return {};
        };
        put("a.luau", R"(On("step_end", function(e) Log(`ended {e.step} {e.value}`) end)
local c = GetObjectiveChain()
for _, s in c:GetSteps() do Log(`step {s.name} {s.title} {s.state}`) end
Log(`late {c:InsertAfter("Q_C", { title = "x" })} {pcall(c.Skip, c, "Q_X")} {pcall(c.Add, c, {})}`)
local one = c:InsertAfter("q_a", { title = "One", count = 2, start = function(s) Log("begun " .. s.title) s:SetCount(9) Log("count " .. s.count) end })
local two = c:InsertAfter("Q_A", { title = "Two" })
Log(`skip {c:Skip("Q_A")} {c:Skip("Q_B")} {c:Skip("Q_C")}`)
AddCommand("x", function() Log(`over {one:Complete()} {one:Complete()}`) end)
AddCommand("y", function() Log(`over {two:Fail()} {two.state}`) end))");
        log.clear();
        load();
        const auto until = [&](double s) {
            for (const double end = clock + s; clock < end; clock += 0.1) e.Tick();
        };
        const auto count = [&](const std::string& t) {
            return std::count_if(did2.begin(), did2.end(), [&](auto& l) { return l.starts_with(t); });
        };
        Check(has(log, "step Q_A Do it active") && has(log, "step Q_B Do it waiting") && has(log, "step Q_C Do it done"),
              "chain: lists the steps");
        Check(has(log, "late nil false") && has(log, "skip true true false"), "chain: what is over stays over");
        Check(count("call 2 FinishQuest") == 1, "chain: skips what runs");
        Value node = of(Value::Object, 11);
        Check(e.Called(tap["OnQuestFinished"], node, table({{"Result", text("Success")}})), "chain: holds the map");
        until(0.5);
        Check(has(log, "ended Q_A done") && has(log, "begun One") && has(log, "count 2"), "chain: then ours starts");
        Check(count("dress") == 1 && has(did2, " One") && !has(did2, "letgo"), "chain: with our text, one at a time");
        e.Command(1, "!x");
        until(0.5);
        Check(has(log, "over true false") && count("dress") == 2 && !has(did2, "letgo"), "chain: the second waits");
        e.Command(1, "!y");
        until(0.5);
        Check(has(log, "over true failed") && count("letgo") == 1, "chain: the map goes on after the last");
        Check(!e.Called(tap["OnQuestFinished"], node, table({{"Result", text("Success")}})), "chain: only once");
        const auto finished = count("call 2 FinishQuest");
        const std::string path = "/Game/Data/Quests/Q_B";
        const Value started = table(
            {{"Quest", table({{"AssetPath", table({{"AssetPath", table({{"PackageName", text(path)}})}})}})}});
        e.Called(tap["OnQuestStarted_Internal"], of(Value::Object, 1), started);
        e.Called(tap["OnQuestStarted_Internal"], of(Value::Object, 1), started);
        Check(count("call 2 FinishQuest") == finished + 1, "chain: skips what starts later, once");
        did2.clear();
        e.Unload();
        Check(count("unhook") == 2, "chain: a script that goes takes its hooks along");
        e.host.engine = old;
    }
    {  // a script can cause a reload while it runs
        for (auto& f : fs::directory_iterator(dir))
            if (f.path().extension() == ".luau") fs::remove(f);
        put("a.luau",
            "AddCommand(\"x\", function() RunCommand(\"again\") local t = {} for i = 1, 1000 do t[i] = { i } end "
            "Log(\"still here \" .. #t) end)\nOn(\"player_say\", function() Log(\"heard\") end)");
        put("b.luau",
            "On(\"player_say\", function() Log(\"heard\") end)\nLog(FromJson(\"\\\"\\\\ud83d\\\\ude00\\\\ud83d!"
            "\\\"\"))");
        load();
        Check(has(log, "\xF0\x9F\x98\x80\xEF\xBF\xBD!"), "JSON pairs, and half of one");
        auto old = std::exchange(e.host.command, [&](const std::string&) {
            load();
            return true;
        });
        log.clear();
        e.Command(1, "!x");
        Check(has(log, "still here 1000") && e.Count() == 2, "a script survives the reload it caused");
        e.Tick();
        log.clear();
        e.Fire("player_say", 1, "hi");
        Check(std::count_if(log.begin(), log.end(), [](auto& l) { return l.ends_with("heard"); }) == 2,
              "and only the new ones hear events");
        std::vector<std::string> out;
        auto type = [&](const char* l) {
            out.clear();
            e.Do(l, [&](const std::string& s) { out.push_back(s); }, dir / "data");
        };
        type("x = \"a;b\" print(x, 1 + 1)");
        Check(out == std::vector<std::string>{"a;b 2"}, "a line from the console answers there");
        type("print(x) On(\"player_say\", function() print(\"me too\") end)");
        Check(out == std::vector<std::string>{"a;b"}, "globals stay for the next line");
        e.Fire("player_say", 1, "hi");
        Check(has(out, "me too"), "and it hears events");
        type("print(");
        Check(out.size() == 1 && out[0].starts_with("console:1: "), "a typo says so");
        type("nothing.x()");
        Check(out.size() == 1 && out[0].starts_with("console:1: "), "so does an error");
        type("while true do end");
        Check(has(out, "too long"), "an endless line is stopped");
        type("print(x)");
        Check(out == std::vector<std::string>{"a;b"}, "and the next one works");
        load();
        type("print(x)");
        Check(out == std::vector<std::string>{"nil"}, "a reload starts it afresh");
        e.Unload();
    }
    {  // global attribute API forwarding and server-only guard
        for (auto& f : fs::directory_iterator(dir))
            if (f.path().extension() == ".luau") fs::remove(f);
        std::vector<std::string> seen;
        auto old = e.host.engine;
        e.host.engine = [&](const std::string& what, int, const std::string& name,
                            const std::vector<Value>& a) -> Value {
            std::string entry = what + ":" + name;
            for (const auto& v : a) {
                entry += "|";
                if (v.Number())
                    entry += std::to_string(int(v.n));
                else if (v.kind == Value::Text)
                    entry += v.s;
                else if (v.kind == Value::Null)
                    entry += "nil";
            }
            seen.push_back(entry);
            if (what == "global_get") {
                Value row;
                row.kind = Value::Table;
                row.keys = {"base", "current", "vanilla"};
                row.list = {Value{Value::Float, 1.6}, Value{Value::Float, 12.8}, Value{Value::Float, 1.6}};
                Value tbl;
                tbl.kind = Value::Table;
                tbl.keys = {"ZombieSpawnRateModifier"};
                tbl.list = {row};
                return tbl;
            }
            Value yes;
            yes.kind = Value::Bool;
            yes.n = 1;
            return yes;
        };
        put("global.luau", R"(
AddCommand("g", function()
    local ok1 = SetGlobalAttribute("ZombieSpawnRateModifier", 8, "mul")
    local ok2 = SetGlobalAttribute("AmmoSpawnAmountMultiplier", 1, "set")
    local ok3 = SetGlobalAttribute("AmmoSpawnAmountMultiplier", nil)
    local ok4 = SetGlobalAttribute(nil)
    local attrs = GetGlobalAttributes()
    local z = attrs.ZombieSpawnRateModifier
    Log(`g:{ok1}:{ok2}:{ok3}:{ok4}:{z.base}:{z.current}:{z.vanilla}`)
end)
)");
        log.clear();
        load();
        e.Command(1, "!g");
        Check(has(log, "g:true:true:true:true:1.6:12.8:1.6"), "global attrs: server forwards and reads table");
        Check(seen.size() == 5 && seen[0] == "global_set:ZombieSpawnRateModifier|8|mul" &&
                  seen[1] == "global_set:AmmoSpawnAmountMultiplier|1|set" &&
                  seen[2] == "global_set:AmmoSpawnAmountMultiplier|nil|nil" && seen[3] == "global_set:" &&
                  seen[4] == "global_get:",
              "global attrs: exact bridge arguments forwarded");
        e.Unload();

        Engine ce;
        ce.host = e.host;
        ce.host.client = true;
        ce.host.kick = nullptr;
        log.clear();
        ce.Load({{"client", dir, dir / "cdata"}});
        ce.Command(1, "!g");
        Check(has(log, "only for server scripts"), "global attrs: client scripts refused");
        ce.Unload();
        e.host.engine = old;
    }
    printf("script: %d failures\n", fails);
    return fails != 0;
}
