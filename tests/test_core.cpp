// the real dlls against a fake game
#define UNCHAINED_TEST
#include "../core/core.cpp"
#include "../engine/bridge.h"
#include <set>

static int g_fail;

static void Check(bool ok, const char* what) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    g_fail += !ok;
}

static void FakeTick(void*, float, bool) {}

static void Pump(int ms) {
    const ULONGLONG end = GetTickCount64() + ms;
    MSG m;
    while (GetTickCount64() < end) {
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        At<void (*)(void*, float, bool)>(Base(), off::EngineTick.vtable + off::EngineTick.offset)(nullptr, 0.005f, false);
        Sleep(5);
    }
}

static std::string g_url;
static char g_emptyWorld[0x900];
static void* g_world = g_emptyWorld;

static void* FakeWorld(void*, void*, int) { return g_world; }

static int g_sent;

static void FakeSend(void*, const void*) { ++g_sent; }

static std::vector<std::pair<std::wstring, int>> g_mounts;

static void* FakeMount(void* self, void* const* path, int order) {
    g_mounts.push_back({static_cast<const wchar_t*>(path[0]), order});
    return g_mounts.back().first.ends_with(L"bad.pak") ? nullptr : self;
}

namespace fake {
static int clicked;

static void Clicked(void*) { ++clicked; }
}

static int g_origCalc, g_keysSeen, g_hosted;

static void FakeCalc(void*, float, float, bool, float) { ++g_origCalc; }

static void FakeMove(void*, const Vec3*, float) {}

static float FakeSpeed(void*) { return 600; }

static std::vector<std::string> g_names;

static void* FakeName(uint64_t* n, const char* url, int) {
    g_url = url;
    g_names.push_back(url);
    *n = g_names.size();
    return n;
}

static uint64_t g_loaded;
static int FakeLoadPackage(void*, const uint64_t* path, uint64_t, void*, uint32_t, int, int, void*, uint32_t) {
    g_loaded = *path;
    return 1;
}

#include "../engine/models/rig.h"
#include "../plugins/all-runners/src/kinds.h"

namespace fake {
struct alignas(16) Xf {
    double rot[4]{0, 0, 0, 1};
    Vec3 pos{};
    double p = 0;
    Vec3 scale{1, 1, 1};
    double p2 = 0;
};

static void* vt[0x1000 / 8];
static char body[0x2000], extra[0x1000], mesh[0x1000], root[0x1000], cam[0x1000], pc[0x1000], cls[0x100];
static void* chain[1];
static void* kids[3];
static int created, updated, colours;
static void* view;
static Vec3 camAt;
static bool finite = true;

struct Arr {
    void* data;
    int num, max;
};

static void* Class() { return cls; }

static void* New(void*, void*, uint64_t, int, void*, bool, void*, void*) { return mesh; }

static void Nop() {}

static void Flag(void* c, bool on, uint8_t bit) {
    auto& f = At<uint8_t>(c, off::OwnerSeeFlags);
    f = uint8_t(on ? f | bit : f & ~bit);
}

static void NoSee(void* c, bool on) { Flag(c, on, 1); }

static void OnlySee(void* c, bool on) { Flag(c, on, 2); }

static int Bone(void* c, uint64_t) { return c == body ? 3 : -1; }

static void* Socket(void*, Xf* out, uint64_t name, uint8_t) {
    *out = {};
    for (int j = 0; j < rig::JointCount; ++j)
        if (g_names[name - 1] == rig::JointName(j)) out->pos = rig::PlayerRest()[j];
    return out;
}

static void Create(void*, int, const Arr* v, const Arr* t, const Arr*, const Arr*, const Arr*, const Arr*, const Arr*,
                   const Arr*, const Arr*, bool) {
    ++created;
    for (int i = 0; i < t->num; ++i) finite &= static_cast<int*>(t->data)[i] < v->num;
}

static void Update(void*, int, const Arr* v, const Arr* n, const Arr*, const Arr*, const Arr*, const Arr*, const Arr*,
                   const Arr*) {
    ++updated;
    finite &= v->num > 0 && v->num == n->num;
    for (int i = 0; i < v->num; ++i) finite &= std::abs(static_cast<Vec3*>(v->data)[i].z) < 400;
}

static void* Load(void*, void*, const wchar_t*, const wchar_t*, uint32_t, void*, bool, void*) { return cls; }

static void* Mid(void*, int, void*, uint64_t) { return cls; }

static void Colour(void*, const void*, const float* c) {
    ++colours;
    finite &= c[0] >= 0 && c[0] <= 1;
}

static int spawned;

static void* Spawn(void*, void*, const void*, void*) {
    ++spawned;
    return cam;
}

static void* Params(void* p) { return p; }

static bool Trace(void*, const Vec3*, const Vec3*, uint8_t, bool, const void*, int, void*, bool, const float*,
                  const float*, float) {
    return false;
}

static bool Teleport(void*, const Vec3* at, const Vec3*, bool, bool) {
    camAt = *at;
    return true;
}

static void SetView(void*, void* a, float, uint8_t, float, bool) { view = a; }

static char tex[0x400], platform[0x40];
static void* mips[1];
static char* mip0[1];
static std::vector<char> pixels(64 << 20);
static int textures, uploads, destroyed, moved, hiddenParts, shapes, materials;

static void* Texture(int, int, uint8_t, uint64_t, const void*) {
    ++textures;
    mips[0] = mip0;
    At<void*>(tex, off::TexturePlatformData) = platform;
    At<Arr>(platform, off::PlatformMips) = {mips, 1, 1};
    At<void*>(tex, 0) = vt;
    return tex;
}

static void* MipNew(void* m, int, int, int) { return m; }

static void* Lock(void*, uint32_t) { return pixels.data(); }

static void* Grow(void*, int64_t n, int64_t) {
    finite &= n > 0 && n <= int64_t(pixels.size());
    return pixels.data();
}

static void Upload(void* t) {
    ++uploads;
    auto& a = At<Arr>(platform, off::PlatformMips);
    finite &= a.num >= 1 && a.num <= a.max && (At<uint8_t>(t, off::TextureFlags) & 1);
}

static float brightest;

static void Light(void*, const void*, const float* c) {
    ++colours;
    for (int i = 0; i < 4; ++i) {
        finite &= std::isfinite(c[i]) && c[i] >= 0;
        brightest = std::max(brightest, c[i]);
    }
}

static void Destroy(void*, bool) { ++destroyed; }

static void Move(void*, const Vec3* p, const Vec3* r, bool, void*, uint8_t) {
    ++moved;
    finite &= std::isfinite(p->x + p->y + p->z + r->x + r->y + r->z);
}

static void Visible(void*, bool on, bool) { hiddenParts += !on; }

static void SetMaterial(void*, int, void* m) {
    ++materials;
    finite &= m != nullptr;
}

static int scripts;

static void* Function(void*, uint64_t) { return cls; }

static void Event(void*, void*, void*) { ++scripts; }

static bool traceHit;

static bool TraceReal(void*, const Vec3*, const Vec3*, uint8_t, bool, const void*, int, void* h, bool, const float*,
                      const float*, float) {
    At<float>(h, 4) = 1;
    return traceHit;
}

static Vec3 poseAt;

static void Pose(void* c, const Vec3* p, const Vec3*, bool, void*, uint8_t) {
    poseAt = *p;
    if (c == root) At<Vec3>(root, off::ComponentLocation) = *p;
}

static float healthSet, staminaSet;
static int targetOff, damageOn = 1, cheatsMade;
static std::wstring given, engineLine;

static void SetHealthF(void*, float v) { healthSet = v; }

static void SetStaminaF(void*, float v) { staminaSet = v; }

static void NoTarget(void*, bool on) { targetOff += on ? 1 : -1; }

static void SpawnItem(void*, const Arr* s) { given = static_cast<const wchar_t*>(s->data); }

static void Damageable(void*, bool on) { damageOn = on; }

static bool Yes(void*, void*) { return true; }

static void Clamp(void*, const void*, float*) {}

static void* Make(void*, void*, uint64_t, int, void*, bool, void*, void*) {
    ++cheatsMade;
    return cam;
}

static uint64_t typeName = 77;
static Arr types{&typeName, 1, 1};

static void* Types() { return &types; }

static void* Manager() { return pc; }

static bool Ids(void*, uint64_t, Arr* out, int) {
    static uint64_t ids[4]{77, 1, 77, 2};
    *out = {ids, 2, 2};
    return true;
}

static void Event2(void*, void*, void* p) {
    ++scripts;
    const uint64_t n = At<uint64_t>(p, 0);
    static wchar_t text[3][20] = {L"Item", L"Crowbar", L"Fire Axe"};
    const int i = n == 77 ? 0 : int(n);
    if (n == 77 || n == 1 || n == 2) At<Arr>(p, 8) = {text[i], int(wcslen(text[i])) + 1, 20};
}

static bool ConsoleInput(void*, const wchar_t* t, void* ar, void*) {
    engineLine = t;
    if (wcsncmp(t, L"r.", 2)) return false;

    struct O {
        void** vt;
    };

    reinterpret_cast<void (*)(void*, const wchar_t*, int, const void*)>(static_cast<O*>(ar)->vt[1])(ar, L"r.Test = 5",
                                                                                                    0, nullptr);
    return true;
}

static int litUpdates, channelled;
static float litMost;

static void Lit(void* l) {
    ++litUpdates;
    litMost = std::max(litMost, At<float>(l, off::LightIntensity));
    finite &= std::isfinite(At<float>(l, off::LightIntensity));
}

static void Channels(void*, bool a, bool b, bool c) { channelled += a && b && !c; }

static std::wstring toldText, preError;
static int told, preCalls, posts, logouts, kicks, chatSent, steamEnded, returned;
static char remote[0x1000], remoteChar[0x2000], remoteRoot[0x1000], chatHost[0x200], chatRemote[0x200];
static int steamAnswer;
static uint64_t steamMe = 76561190000000001ull;

struct TextObj {
    void* vt;
    std::wstring s;
};

static void* textVt[4];

static uint32_t ReleaseText(void* o) {
    delete static_cast<TextObj*>(o);
    return 0;
}

static void* MakeText(void* out, const FString* s) {
    textVt[2] = (void*)ReleaseText;
    At<void*>(out, 0) = new TextObj{textVt, FromF(s)};
    At<void*>(out, 8) = nullptr;
    return out;
}

static const FString* ReadText(const void* t) { return static_cast<const FString*>(t); }

static void PreLogin(void*, const FString*, const FString*, const void*, FString*) { ++preCalls; }

static void* LoginF(void*, void*, int, const FString*, const FString*, const void*, FString*) { return remote; }

static void PostLogin(void*, void*) { ++posts; }

static void Logout(void*, void*) { ++logouts; }

static void ClientChat(void*, void*, const void* t, uint64_t, float opacity) {
    ++told;
    toldText = static_cast<TextObj*>(At<void*>(const_cast<void*>(t), 0))->s;
    if (toldText.starts_with(bridge::kNotice)) toldText.erase(0, wcslen(bridge::kNotice));
    finite &= opacity == 1;
}

static void ServerSay(void*, const void*) { ++chatSent; }

static void KickEvent(void*, void*, void*) { ++kicks; }

static void Returned(void*, const void*) { ++returned; }

static void* SUser() { return cls; }

static uint64_t SId(void*) { return steamMe; }

static const char* SName(void*) { return "Alice"; }

static uint32_t STicket(void*, void* b, int, uint32_t* n, const void*) {
    memcpy(b, "tick", 4);
    *n = 4;
    return 5;
}

static void SCancel(void*, uint32_t) {}

static void SEnd(void*, uint64_t) { ++steamEnded; }

static steam::Callback* steamSays;
static int steamVerdict;

static int SBegin(void*, const void* t, int n, uint64_t id) {
    const int r = n == 4 && !memcmp(t, "tick", 4) ? steamAnswer : 1;
    steam::Result said{id, steamVerdict, id};
    if (!r && steamSays) steamSays->Run(&said);
    return r;
}

static void SRegister(void* c, int) { steamSays = static_cast<steam::Callback*>(c); }

static bool TeleportReal(void* who, const Vec3* at, const Vec3* rot, bool, bool) {
    camAt = *at;
    if (void* r = At<void*>(who, off::RootComponent)) At<Xf>(r, off::ComponentToWorld).pos = *at;
    finite &= std::isfinite(rot->y);
    return true;
}
}

namespace menu {
static char pool[96][0x700], items[96 * 0x18];
static char* chunks[1]{items};
static int used;
static void* vt[0x100];
static std::map<std::string, int> calls;
static void* map;
static uint8_t level;

struct Level {
    void* v = vt;
    std::wstring path;
};

static void* Find(void*, uint64_t name) {
    static uint64_t kept[64];
    static int n;
    kept[n] = name;
    return &kept[n++ % 63];
}

static void SetPath(void* p, std::wstring& s) {
    *static_cast<FString*>(p) = {s.data(), int(s.size()) + 1, int(s.size()) + 1};
}

static void Call(void* self, void* f, void* p) {
    const uint64_t n = At<uint64_t>(f, 0);
    for (auto* t : {"SetVisibility", "SetIsEnabled", "SetActiveWidgetIndex"})
        if (native::N(t) == n) ++calls[t];
    if (n == native::N("GetAsset")) At<void*>(p, 0) = At<void*>(self, 0x100);
    if (n == native::N("GetMap")) At<void*>(p, 0) = map;
    if (n == native::N("SetMap")) map = At<void*>(p, 0);
    if (n == native::N("GetDifficulty")) At<uint8_t>(p, 0) = level;
    if (n == native::N("GetLevelPath")) SetPath(p, static_cast<Level*>(self)->path);
}

static char* Add(uint64_t name, const char* cls, void* outer) {
    char* c = pool[used++];
    At<uint64_t>(c, off::ObjectName) = native::N(cls);
    At<void*>(c, off::ObjectClass) = c;
    char* o = pool[used];
    At<void*>(items + used++ * 0x18, 0) = o;
    At<void*>(o, 0) = vt;
    At<uint64_t>(o, off::ObjectName) = name;
    At<void*>(o, off::ObjectClass) = c;
    At<void*>(o, off::ObjectOuter) = outer;
    At<char**>(g_fakeBase, off::ObjectChunks) = chunks;
    At<int>(g_fakeBase, off::ObjectCount) = used;
    return o;
}
}

static void FakeOpen(void*, uint64_t, bool, void*) { ++g_hosted; }

static LRESULT CALLBACK GameProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_KEYDOWN) ++g_keysSeen;
    return DefWindowProcW(w, m, a, b);
}

// the image only reserves memory, so commit pages where the fake game needs them
static void* Page(uint32_t rva) {
    VirtualAlloc(g_fakeBase + rva, 16, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    return g_fakeBase + rva;
}

static void Stub(uint32_t rva, void* fn) {  // jmp fn
    unsigned char c[12] = {0x48, 0xb8};
    memcpy(c + 2, &fn, 8);
    c[10] = 0xff;
    c[11] = 0xe0;
    memcpy(Page(rva), c, 12);
}

static void SlotAt(const off::Slot& s) { *static_cast<void**>(Page(s.vtable + s.offset)) = g_fakeBase + s.expected; }

int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* e) -> LONG {
        printf("FAIL crash %08lx at exe+%llx, fake+%llx, address %llx\n", e->ExceptionRecord->ExceptionCode,
               (char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleW(nullptr),
               (char*)e->ExceptionRecord->ExceptionAddress - g_fakeBase, e->ExceptionRecord->ExceptionInformation[1]);
        TerminateProcess(GetCurrentProcess(), 1);
        return 0;
    });
    const int part =
        argc > 2 ? _wtoi(argv[2]) : 0;  // 1 and 2 can run at the same time, in folders of their own. 0 is everything
    g_root = argv[1];                   // prepared by build.bat: a throwaway Unchained folder
    WritePrivateProfileStringW(L"Mods", L"source-movement", L"1", MainIni().c_str());
    WritePrivateProfileStringW(L"Mods", L"showcase-arena", L"0", MainIni().c_str());
    WritePrivateProfileStringW(L"Mods", L"map-vote", L"1", MainIni().c_str());
    WritePrivateProfileStringW(L"Mods", L"hatsune-miku", L"1", MainIni().c_str());
    for (auto* id : {L"source-maps", L"all-runners"})  // the player has allowed these
        WritePrivateProfileStringW(L"Native", id, addon::Hash(g_root + L"\\mods\\" + id + L"\\mod.dll").c_str(),
                                   MainIni().c_str());
    WritePrivateProfileStringW(L"LocalServer", L"Map", L"/Game/Maps/Test", MainIni().c_str());
    {
        const std::wstring miku = g_root + L"\\mods\\hatsune-miku\\";
        std::ofstream(miku + L"mod.ini", std::ios::app) << "\n[Setting.Behind]\nLabel=Behind\nType=bool\nDefault=0\n";
        std::ofstream(miku + L"client\\behind.luau")
            << "On(\"settings_changed\", function()\n"
               "    SetCamera(if GetSetting(\"Behind\") == 1 then \"behind\" else nil)\nend)\n";
    }
    const std::wstring cfg = g_root + L"\\mods\\source-movement\\config.ini";
    DeleteFileW(cfg.c_str());

    Unchained_Image = g_fakeBase =
        static_cast<char*>(VirtualAlloc(nullptr, off::SizeOfImage, MEM_RESERVE, PAGE_NOACCESS));
    for (auto* s : {&off::DamageTick,    &off::PlayerEvents,    &off::ZombieEvents,  &off::GetGravityZ,
                    &off::DoJump,        &off::CalcVelocity,    &off::GetAirControl, &off::ControlledCharacterMove,
                    &off::EngineTick,    &off::LoadMap,         &off::Jump,          &off::StopJumping,
                    &off::HintConstruct, &off::SendChat,        &off::DeployClicked, &off::ClearClicked,
                    &off::WeaponTrace,   &off::MeleeTraceBegin, &off::ItemEffect,    &off::HealthEffect,
                    &off::HealthCurrent, &off::HealthBase,      &off::StaminaEffect, &off::StaminaCurrent,
                    &off::StaminaBase,   &off::GlobalCurrent,   &off::GlobalBase,    &off::LoadPackage})
        SlotAt(*s);
    Stub(off::CalcVelocity.expected, (void*)FakeCalc);
    Stub(off::ControlledCharacterMove.expected, (void*)FakeMove);
    Stub(off::EngineTick.expected, (void*)FakeTick);
    Stub(off::LoadMap.expected, (void*)fake::Nop);
    Stub(off::LoadPackage.expected, (void*)FakeLoadPackage);
    Stub(off::WorldFromContext, (void*)FakeWorld);
    Stub(off::WeaponTrace.expected, (void*)FakeMove);
    Stub(off::MeleeTraceBegin.expected, (void*)FakeMove);
    Stub(off::GlobalCurrent.expected,
         (void*)+[](void*, const void*, float* v) {
             if (v) *v = std::clamp(*v, 0.01f, 2.0f);
         });
    Stub(off::GlobalBase.expected, (void*)fake::Nop);
    Stub(off::SendChat.expected, (void*)FakeSend);
    Stub(off::FNameCtor, (void*)FakeName);
    Stub(off::OpenLevel, (void*)FakeOpen);
    Stub(off::MountPak, (void*)FakeMount);
    {
        static void* bound[5]{nullptr, nullptr, nullptr, bound, g_fakeBase + off::MountPak};
        *reinterpret_cast<void**>(Page(off::MountPakDelegate)) = bound;
    }
    *static_cast<void**>(Page(off::MoveVt + off::GetMaxSpeedSlot)) = (void*)FakeSpeed;
    *static_cast<void**>(Page(off::MoveVt + off::VtProcessEvent)) = (void*)fake::Nop;
    {
        using namespace fake;
        for (uint32_t c2 : {off::StaticMeshClass, off::ProcMeshClass, off::SkinnedMeshClass, off::PrimitiveClass,
                            off::MaterialClass, off::MeshActorClass})
            Stub(c2, (void*)Class);
        Stub(off::NewObject, (void*)New);
        Stub(off::PostCreateComponent, (void*)Nop);
        Stub(off::FinishAddComponent, (void*)Nop);
        Stub(off::FinishSpawning, (void*)Nop);
        Stub(off::SetOwnerNoSee, (void*)NoSee);
        Stub(off::SetOnlyOwnerSee, (void*)OnlySee);
        Stub(off::GetBoneIndex, (void*)Bone);
        Stub(off::CreateSection, (void*)Create);
        Stub(off::UpdateSection, (void*)Update);
        Stub(off::StaticLoadObject, (void*)Load);
        Stub(off::SetMidVector, (void*)Colour);
        Stub(off::SpawnActor, (void*)Spawn);
        Stub(off::SpawnParamsCtor, (void*)Params);
        Stub(off::LineTrace, (void*)Trace);
        for (auto& f : vt) f = (void*)Nop;
        vt[off::VtGetSocketTransform / 8] = (void*)Socket;
        vt[off::VtCreateMid / 8] = (void*)Mid;
        vt[off::VtTeleportTo / 8] = (void*)Teleport;
        vt[off::VtSetViewTarget / 8] = (void*)SetView;
        chain[0] = cls + off::ClassChain;
        At<void**>(cls, off::ClassChain) = chain;
        for (char* o : {body, extra, mesh, cam, pc, root}) {
            At<void*>(o, 0) = vt;
            At<void*>(o, off::ObjectClass) = cls;
        }
        for (char* o : {body, extra}) At<uint8_t>(o, off::AnimTickOption) = 3;
    }
    for (auto list : {std::pair{std::pair{off::GameModesA, std::size(off::GameModesA)}, off::LogoutA},
                      {{off::GameModesC, std::size(off::GameModesC)}, off::LogoutC}})
        for (size_t i = 0; i < list.first.second; ++i)
            for (auto [o, f] : {std::pair{off::VtPreLogin, off::PreLoginA},
                                {off::VtLogin, off::LoginA},
                                {off::VtPostLogin, off::PostLoginA},
                                {off::VtLogout, list.second},
                                {off::VtLeaveMap, off::LeaveMap}})
                SlotAt({list.first.first[i], uint32_t(o), f});
    for (uint32_t v : off::GameModesB)
        for (auto [o, f] : {std::pair{off::VtPreLogin, off::PreLoginB},
                            {off::VtLogin, off::LoginB},
                            {off::VtPostLogin, off::PostLoginB},
                            {off::VtLogout, off::LogoutB}})
            SlotAt({v, uint32_t(o), f});
    SlotAt(off::ServerChat);
    SlotAt(off::LayersProcess);
    Stub(off::LayersProcess.expected, (void*)fake::Nop);
    SlotAt(off::ReturnToMenu);
    SlotAt(off::LocalPlayerId);
    SlotAt(off::LoginAccount);
    *static_cast<void**>(Page(off::SendChat.vtable + off::VtClientChat)) = (void*)fake::ClientChat;
    Page(off::ChatTag);
    for (uint32_t f : {off::PreLoginA, off::PreLoginB}) Stub(f, (void*)fake::PreLogin);
    for (uint32_t f : {off::LoginA, off::LoginB}) Stub(f, (void*)fake::LoginF);
    for (uint32_t f : {off::PostLoginA, off::PostLoginB}) Stub(f, (void*)fake::PostLogin);
    for (uint32_t f : {off::LogoutA, off::LogoutB, off::LogoutC}) Stub(f, (void*)fake::Logout);
    Stub(off::ServerChat.expected, (void*)fake::ServerSay);
    Stub(off::TextFromString, (void*)fake::MakeText);
    Stub(off::TextToString, (void*)fake::ReadText);
    Page(off::ObjectChunks);
    SlotAt(off::ConsoleCommand);
    SlotAt(off::PickupEvents);
    SlotAt(off::BonyPickupEvents);
    SlotAt(off::PickupUse);
    SlotAt(off::BonyPickupUse);
    SlotAt(off::ConsoleSuggest);
    Page(off::ConsoleManager);
    Stub(off::DeployClicked.expected, (void*)fake::Clicked);
    static char engine[0x2000];
    At<void*>(engine, off::GameViewport) = engine;
    static uint8_t game[0x40], local[0x40];
    static void* players[]{local};
    At<void*>(engine, off::GameInstance) = game;
    At<void*>(game, off::LocalPlayers) = players;
    At<void*>(local, off::PlayerController) = fake::pc;
    *static_cast<void**>(Page(off::GEngine)) = engine;

    WNDCLASSW wc{};
    wc.lpfnWndProc = GameProc;
    wc.lpszClassName = L"UnrealWindow";
    wc.hInstance = GetModuleHandleW(nullptr);
    RegisterClassW(&wc);
    HWND w = CreateWindowExW(WS_EX_NOACTIVATE, wc.lpszClassName, L"", WS_POPUP, 0, 0, 1600, 900, nullptr, nullptr,
                             wc.hInstance, nullptr);

    const auto &h = off::HintConstruct, &c = off::ControlledCharacterMove;
    Check(
        HookSlot(h.vtable, h.offset, h.expected, (void*)hkHintConstruct, (void**)&oHintConstruct) &&
            HookSlot(c.vtable, c.offset, c.expected, (void*)hkMove, (void**)&oMove) &&
            HookSlot(off::SendChat.vtable, off::SendChat.offset, off::SendChat.expected, (void*)hkSend, (void**)&oSend),
        "core hooks install");
    Check(!HookSlot(c.vtable, c.offset + 8, 0x1234, (void*)hkMove, (void**)&oMove), "unexpected game code is refused");
    {
        const std::wstring own = L"https://v22-characters.prod.nmrih2.tbsgameservices.io",
                           pf = L"https://C0F32.playfabapi.com";
        SlotAt(off::SetRequestUrl);
        static std::wstring sent;
        Stub(off::SetRequestUrl.expected, (void*)+[](void*, const FString* u) { sent = FromF(u); });
        Check(guard::Install(), "account guard installs");
        {  // this program stands in for the game: what it starts goes through the same table
            char* const self = reinterpret_cast<char*>(GetModuleHandleW(nullptr));
            Check(crashes::Keep(self), "the crash reporter can be stopped");
            auto start = [](const wchar_t* app, std::wstring cmd) {
                STARTUPINFOW si{sizeof si};
                PROCESS_INFORMATION pi{};
                if (!CreateProcessW(app, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si,
                                    &pi))
                    return false;
                WaitForSingleObject(pi.hProcess, 5000);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
                return true;
            };
            wchar_t shell[MAX_PATH];
            GetEnvironmentVariableW(L"ComSpec", shell, MAX_PATH);
            const std::wstring copy = g_root + L"\\CrashReportClient.exe";
            CopyFileW(shell, copy.c_str(), FALSE);
            Check(!start(nullptr, L"\"" + copy + L"\" /c exit") && !start(copy.c_str(), L"x /c exit") &&
                      !start(nullptr, L"\"" + std::wstring(shell) +
                                          L"\" /c rem ../../../Engine/Binaries/Win64/crashreportclient.EXE") &&
                      crashes::g_kept == 3,
                  "it never starts, however it is asked");
            Check(start(shell, L"x /c exit"), "other programs do");
            DeleteFileW(copy.c_str());
            Check(!imports::Replace(self, "KERNEL32.dll", "NoSuchFunction", nullptr),
                  "a function that is not used is noticed");
        }
        auto ask = [](std::wstring u) {
            const FString f{u.data(), int(u.size()) + 1, int(u.size()) + 1};
            reinterpret_cast<guard::SetUrlFn>(
                At<void*>(g_fakeBase, int(off::SetRequestUrl.vtable + off::SetRequestUrl.offset)))(nullptr, &f);
            return sent;
        };
        Check(ask(own + L"/client/KillCharacter") == L"http://127.0.0.1:9/" &&
                  ask(own + L"/client/GetAllCharacters") == L"http://127.0.0.1:9/" &&
                  ask(L"HTTPS://X.PlayFabApi.com/Client/LoginWithSteam") == L"http://127.0.0.1:9/" &&
                  ask(L"https://playfabapi.com") == L"http://127.0.0.1:9/" &&
                  ask(L"https://a.playfab.com/x") == L"http://127.0.0.1:9/" &&
                  ask(L"https://Zombie.bugsplat.com/post/ue4/Client-Release/546650") == L"http://127.0.0.1:9/" &&
                  ask(L"https://example.com/a?tbsgameservices.io") == L"https://example.com/a?tbsgameservices.io",
              "without a save nothing goes to the publisher, and crash reports never do");
        {
            using namespace detach;
            static int through;
            oLookup = [](const char*, const char*, const addrinfo*, addrinfo**) -> int { return ++through, 0; };
            oLookupEx = [](PCWSTR, PCWSTR, DWORD, LPGUID, const ADDRINFOEXW*, PADDRINFOEXW*, timeval*, LPOVERLAPPED,
                           LPLOOKUPSERVICE_COMPLETION_ROUTINE, LPHANDLE) -> int { return ++through, 0; };
            oConnect = [](HINTERNET, LPCWSTR, INTERNET_PORT, DWORD) -> HINTERNET { return ++through, &through; };
            addrinfo* a = nullptr;
            for (auto* n :
                 {"api.epicgames.dev", "x.playfabapi.com", "example.com", "localhost.example.com", "1.2.3.4.com"})
                Check(Lookup(n, "443", nullptr, &a) == WSAHOST_NOT_FOUND && !a, n);
            Check(LookupEx(L"party.playfab.com", L"443", 0, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                           nullptr) == WSAHOST_NOT_FOUND &&
                      !Connect(nullptr, L"party.playfab.com", 443, 0) &&
                      GetLastError() == ERROR_WINHTTP_NAME_NOT_RESOLVED && !through,
                  "the game finds nobody outside");
            for (auto* n : {"127.0.0.1", "192.168.1.5", "::1", "localhost"}) Lookup(n, "7777", nullptr, &a);
            Lookup(nullptr, "7777", nullptr, &a);
            Check(Connect(nullptr, L"127.0.0.1", 80, 0) && through == 6, "but addresses and this PC still work");
        }
        guard::OpenSave(g_root + L"\\progress");
        Check(!guard::g_local, "and without tables there is no save");
        CreateDirectoryW((g_root + L"\\progress").c_str(), nullptr);
        disk::Save(g_root + L"\\progress\\tables.json", R"({"title":{},"shop":{}})");
        guard::OpenSave(g_root + L"\\progress");
        const std::wstring here = ask(own + L"/client/GetAllCharacters");
        Check(guard::g_local && here.starts_with(L"http://127.0.0.1:") &&
                  here.ends_with(L"/v22-characters.prod.nmrih2.tbsgameservices.io/client/GetAllCharacters") &&
                  ask(pf + L"/Client/LoginWithSteam").starts_with(L"http://127.0.0.1:") &&
                  ask(L"wss://a.playfabapi.com/x") == L"http://127.0.0.1:9/",
              "with one they are answered here");
        {
            static int me, someone;
            const auto answer = [](const char* call, const char* question) -> const char* {
                static std::string t;
                t = std::string("{\"was\":\"") + call + "\",\"q\":" + question + "}";
                return strcmp(call, "echo") ? t.c_str() : nullptr;
            };
            const auto say = [](const char* call) {
                return guard::g_save.Answer({"POST", "", "{\"a\":1}", "a.tbsgameservices.io", call}).body;
            };
            Check(guard::Keep(&me, answer) && !guard::Keep(&someone, answer) && guard::g_keeper == &me,
                  "one mod answers for the responders");
            Check(say("/client/GetAllCharacters").find(R"("Data":{"was":"getallcharacters","q":{"a":1}})") !=
                          std::string::npos &&
                      say("/client/Echo").find("false") != std::string::npos,
                  "with its own words");
            Check(!guard::Keep(&someone, nullptr) && guard::g_keeper == &me && !guard::Keep(&me, nullptr) &&
                      !guard::g_keeper && !guard::g_save.other,
                  "and only it can give that back");
            guard::g_hold = GetTickCount64() + 300;
            const ULONGLONG from = GetTickCount64();
            guard::g_local->answer({"POST", "", "{}", "a.tbsgameservices.io", "/client/Echo"});
            Check(GetTickCount64() - from >= 250 && guard::g_asked, "the first question waits for the mods");
            Check(!guard::Keep(&me, answer), "after it, nobody else can");
        }
        static char items[2 * 0x18];
        static char* chunk[1]{items};
        char* page = static_cast<char*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        At<int>(page, off::ObjectIndex) = 1;
        At<void*>(items + 0x18, 0) = page;
        At<char**>(g_fakeBase, off::ObjectChunks) = chunk;
        At<int>(g_fakeBase, off::ObjectCount) = 2;
        Ref a;
        a = page;
        Check(static_cast<void*>(a) == page, "a living object is found");
        At<int>(items + 0x18, 8) = 0x200000;
        Check(!a, "a dying one is not");
        VirtualFree(page, 0, MEM_RELEASE);
        At<void*>(items + 0x18, 0) = nullptr;
        Check(!a, "nor a deleted one");
        At<char**>(g_fakeBase, off::ObjectChunks) = nullptr;
        At<int>(g_fakeBase, off::ObjectCount) = 0;
    }
    InstallCommunity();
    native::Install();
    Check(!native::g_menuFailed, "menu hooks install");
    Check(g_canHost, "hosting hooks install");
    CreateThread(nullptr, 0, WaitForWindow, nullptr, 0, nullptr);
    Pump(900);

    auto find = [](const wchar_t* id) {
        for (auto& m : g_mods)
            if (m.id == id) return &m;
        return static_cast<Mod*>(nullptr);
    };
    Mod *move = find(L"source-movement"), *arena = find(L"showcase-arena");
    if (!move || !arena) {
        Check(false, "both mods found");
        return 1;
    }
    Check(move->loaded && move->enabled, "enabled mod loads");
    Check(!arena->loaded, "disabled mod's code is not loaded");
    Check(move->settings.size() >= 10, "settings are read from mod.ini");

    static char comp[0x2000], owner[0x2000];
    At<void*>(comp, 0) = g_fakeBase + off::MoveVt;
    At<void*>(comp, off::CharacterOwner) = owner;
    At<void*>(comp, off::UpdatedComponent) = owner;
    At<uint8_t>(owner, off::LocalRole) = 3;
    At<uint8_t>(comp, off::MovementMode) = 1;
    At<float>(comp, off::AnalogInputModifier) = 1;
    At<Vec3>(comp, off::Acceleration) = {2000, 0, 0};
    auto call = [&] {
        At<Vec3>(comp, off::Velocity) = {0, 0, 0};
        const Vec3 in{1, 0, 0};
        (*reinterpret_cast<ControlledMoveFn*>(g_fakeBase + c.vtable + c.offset))(comp, &in, 0.01f);
        (*reinterpret_cast<void (**)(void*, float, float, bool, float)>(
            g_fakeBase + off::CalcVelocity.vtable + off::CalcVelocity.offset))(comp, 0.01f, 8, false, 2048);
        return At<Vec3>(comp, off::Velocity).x;
    };
    At<void*>(owner, off::PawnController) = fake::pc;
    {  // a dead player's body that got up: the ai moves it, with the movement of players
        static char body[0x2000], move2[0x2000], brain[0x400], kind[0x80], base[0x80];
        At<void*>(kind, off::StructSuper) = base;
        At<void*>(brain, off::ObjectClass) = kind;
        At<void*>(body, off::PawnController) = brain;
        At<uint8_t>(body, off::LocalRole) = 3;
        At<void*>(move2, off::CharacterOwner) = body;
        const Vec3 in{};
        hkMove(comp, &in, 0.01f);
        Check(g_player == owner, "our own player is known by its movement");
        Walking(fake::pc);
        At<uint64_t>(base, off::ObjectName) = g_aiName;
        hkMove(move2, &in, 0.01f);
        Check(g_player == owner && g_playerMove == comp, "a player who came back as a zombie is not us");
        At<void*>(body, off::PawnController) = fake::pc;
        hkMove(move2, &in, 0.01f);
        Check(g_player == body, "a new body of ours is");
        hkMove(comp, &in, 0.01f);
    }
    Stub(off::FindFunction, (void*)+[](void*, uint64_t) -> void* { return nullptr; });
    auto stand = [&] {
        for (int i = 0; i < 6; ++i) {
            call();
            Pump(260);
        }
    };
    stand();
    g_origCalc = 0;  // the engine notices the host, then the scripts start
    const double v1 = call();
    printf("     speed %.2f, original calls %d\n", v1, g_origCalc);
    Check(std::abs(v1 - 60) < 1 && !g_origCalc, "movement mod drives the player");  // 10 * 600 * 0.01
    void *pc, *pm;
    Check(ApiPlayer(&pc, &pm) && pc == owner && pm == comp, "mods can find the player");

    WritePrivateProfileStringW(L"Settings", L"sv_accelerate", L"5", cfg.c_str());  // as the launcher does
    Pump(700);
    Check(std::abs(call() - 30) < 1, "launcher setting applies live");
    g_origCalc = 0;
    WritePrivateProfileStringW(L"Mods", L"source-movement", L"0", MainIni().c_str());
    Pump(700);
    call();
    Check(g_origCalc == 1, "launcher toggle off restores the game's movement");
    auto key = [&](int vk) {
        const int before = g_keysSeen;
        SendMessageW(w, WM_KEYDOWN, vk, 0);
        return g_keysSeen == before;
    };  // true = kept from the game
    Check(!key('W') && !key(VK_F8), "keys are the game's");
    Click(ui::TabMods);
    const int row = int(
        std::distance(g_mods.begin(), std::find_if(g_mods.begin(), g_mods.end(), [&](Mod& m) { return &m == move; })));
    Click(ui::Mod + row);
    if (!move->enabled) Click(ui::ModCheck + row);
    Check(move->enabled && WantEnabled(*move), "switching a mod on works and is saved");
    Check(std::all_of(g_mods.begin(), g_mods.end(), [](auto& m) { return !m.thumb.empty(); }),
          "every built-in mod has a thumbnail");
    move->locked = true;
    Click(ui::ModCheck + row);
    Check(move->enabled, "a mod set by the server stays");
    move->locked = false;
    Click(ui::ModCheck + 900);
    stand();
    g_origCalc = 0;
    call();
    Check(!g_origCalc, "movement is active again");
    {
        const auto air = std::find_if(move->settings.begin(), move->settings.end(),
                                      [](auto& t) { return t.key == L"sv_airaccelerate"; });
        WriteSetting(*move, *air, 15);
        Check(Num(Ini(cfg, L"Settings", L"sv_airaccelerate"), 0) == 15, "a change is saved");
        Click(ui::ModReset);
        Check(Num(Ini(cfg, L"Settings", L"sv_airaccelerate"), 0) == 10, "and reset");
    }
    Click(ui::HostList);
    Check(g_ui.s.asList && Ini(MainIni(), L"LocalServer", L"MapList", L"") == L"1", "maps as a list, remembered");
    Click(ui::HostGrid);
    Check(!g_ui.s.asList && Ini(MainIni(), L"LocalServer", L"MapList", L"") == L"0", "and as pictures again");
    Click(ui::TabServers);
    g_ui.s.address = L"bad address?";
    Click(ui::Add);
    Check(g_ui.known.empty() && !g_ui.s.status.empty(), "a bad address is refused with a hint");
    g_ui.s.address.clear();
    Pump(1100);  // the player has left: the arena must decline and leave the engine alone
    SetEnabled(*arena, true);
    Check(arena->loaded && !arena->native, "a script mod loads on demand");
    key(VK_F9);
    Check(g_hosted == 0, "F9 does nothing during a match");
    static uint8_t home[0x40];
    AtTitle();  // looks up the name of the home screen's level
    At<uint64_t>(home, off::ObjectName) = g_titleName;
    void* const match = std::exchange(g_world, home);
    key(VK_F9);
    g_world = match;
    Check(g_hosted == 1 && g_url == "/Game/Maps/Test?listen?DifficultyOverride=1", "F9 opens the last map");

    auto chat = [&](const wchar_t* t) {
        struct {
            const wchar_t* d;
            int n, m;
        } fs{t, int(wcslen(t)) + 1, 0};
        (*reinterpret_cast<void (**)(void*, const void*)>(g_fakeBase + off::SendChat.vtable + off::SendChat.offset))(
            comp, &fs);
    };
    SetEnabled(*find(L"map-vote"), true);
    stand();
    chat(L"hello");
    Check(g_sent == 1 && !key('1'), "ordinary chat is sent and opens nothing");
    chat(L"!nominate broadway");
    chat(L"!rtv");
    Check(g_sent == 3, "! commands still appear in chat");
    Check(key('1'), "number keys go to the vote");
    Check(!key('1'), "and back to the game after voting");
    Pump(4600);
    Check(g_hosted == 2 && g_url == "/Game/Maps/Broadway/NMO_Broadway_WP?listen?DifficultyOverride=1",
          "winning map opens");
    stand();
    chat(L"/rtv");
    Check(g_sent == 3, "/ commands are silent");
    key('0');
    {
        const int seen = g_keysSeen;
        SendMessageW(w, WM_KEYDOWN, 'W', 1 << 30);
        Check(g_keysSeen == seen + 1, "held keys reach the game");
    }
    bridge::runConsole(L"rtv");
    Check(key('9') && key('0') && !key('0'), "the console starts a vote, 0 declines it");
    if (part != 2) {
        Mod* model = find(L"hatsune-miku");
        Check(model && model->loaded && !model->native, "Miku is a script");
        if (model && GetFileAttributesW((model->dir + L"\\models\\Hatsune Miku\\miku_v2.pmd").c_str()) !=
                         INVALID_FILE_ATTRIBUTES) {
            using namespace fake;
            auto behind = [&](double on) {
                WriteSetting(*model, model->settings[0], on);
                SettingsChanged(*model);
            };
            auto hidden = [](char* c) { return (At<uint8_t>(c, off::OwnerSeeFlags) & 2) != 0; };
            kids[0] = body;
            kids[1] = extra;
            At<Arr>(root, off::AttachChildren) = {kids, 2, 2};
            At<void*>(body, off::ObjectOuter) = At<void*>(extra, off::ObjectOuter) = owner;
            At<Xf>(root, off::ComponentToWorld) = Xf{};
            At<void*>(owner, off::RootComponent) = root;
            At<void*>(owner, off::PawnController) = fake::pc;
            At<void*>(owner, off::CharacterMesh) = body;
            {
                SetEnabled(*arena, true);
                void* const wasChar = At<void*>(fake::pc, off::ControllerCharacter);
                void* const wasMesh = At<void*>(cam, off::MeshComponent);
                At<void*>(fake::pc, off::ControllerCharacter) = owner;
                At<void*>(cam, off::MeshComponent) = mesh;
                stand();
                void* const vtWas = At<void*>(owner, 0);
                At<void*>(owner, 0) = vt;
                spawned = 0;
                chat(L"!arena");
                Check(spawned == 121, "!arena builds its 121 boxes");
                chat(L"!arena");
                Check(spawned == 121, "and only once");
                At<void*>(owner, 0) = vtWas;
                At<void*>(fake::pc, off::ControllerCharacter) = wasChar;
                At<void*>(cam, off::MeshComponent) = wasMesh;
                SetEnabled(*arena, false);
                stand();
            }
            call();
            Check(!created && !hidden(body) && view != cam, "nothing to show in first person");
            behind(1);
            call();
            Check(view == cam && camAt.x < -200, "the camera looks from behind");
            Check(created > 5 && colours == created && finite, "the model is built with colours");
            Check(hidden(body) && hidden(extra) && (At<uint8_t>(mesh, off::OwnerSeeFlags) & 3) == 1,
                  "the game's body is hidden");
            Check(At<uint8_t>(body, off::AnimTickOption) == 0, "animations keep running");
            const int parts = created;
            call();
            Check(updated == parts && created == parts && finite, "the model moves every frame without being rebuilt");
            At<Arr>(root, off::AttachChildren).num = 1;
            memset(extra, 0xdd, sizeof extra);
            call();
            behind(0);
            call();
            Check(view == owner, "and goes back to the player's eyes");
            behind(1);
            call();
            Check(view == cam && hidden(body), "and behind again");
            behind(0);
            call();
            Check(view == owner, "and back");
            {  // from outside, the arms that only the player sees make way
                memset(extra, 0, sizeof extra);
                At<void*>(extra, 0) = At<void*>(body, 0);
                At<void*>(extra, off::ObjectClass) = At<void*>(body, off::ObjectClass);
                At<uint8_t>(extra, off::FirstPersonType) = 1;
                // lights and sounds hang there too. they are smaller, and memory may end right behind them
                static char plain[0x400];
                At<int>(plain, off::ClassDepth) = -1;
                char* const page = static_cast<char*>(VirtualAlloc(nullptr, 0x2000, MEM_RESERVE, PAGE_NOACCESS));
                VirtualAlloc(page, 0x1000, MEM_COMMIT, PAGE_READWRITE);
                char* const little = page + 0x1000 - 0x240;
                At<void*>(little, off::ObjectClass) = plain;
                At<void*>(little, off::ObjectOuter) = owner;
                kids[2] = little;
                At<Arr>(root, off::AttachChildren).num = 3;
                const int had = created;
                call();
                Check(created == had && view == owner && !hidden(extra), "first person stays the game's own");
                behind(1);
                call();
                Check(view == cam && hidden(extra) && hidden(body), "from behind only the model is left");
                behind(0);
                call();
                Check(view == owner && !hidden(extra), "and the arms return");
                At<Arr>(root, off::AttachChildren).num = 1;
                VirtualFree(page, 0, MEM_RELEASE);
                memset(extra, 0xdd, sizeof extra);
                call();
            }
            SetEnabled(*model, false);
            Pump(300);
            Check(view == owner && !hidden(body), "switching the mod off undoes everything");
            Check(At<uint8_t>(extra, off::OwnerSeeFlags) == 0xdd, "a body part that is gone is never touched");
            At<void*>(owner, off::RootComponent) = nullptr;
        }
        {
            using namespace kinds;
            const char* const names[] = {"Runner_Any", "Runner_Adult_Prime", "Walker_Any", "Walker_Adult_Prime"};
            const auto name = [&](const char* s) {
                for (uint64_t i = 0; i < 4; ++i)
                    if (!strcmp(names[i], s)) return i + 1;
                return uint64_t(99);
            };
            Pick picks[4][2]{};
            Row rows[4]{};
            Entry entries[4]{};
            for (int i = 0; i < 4; ++i) {
                for (auto& p : picks[i]) p = {1, nullptr, 0, nullptr, uint64_t(50 + i), 0.5f};
                rows[i].picks = {picks[i], 2, 2};
                entries[i] = {uint64_t(i + 1), &rows[i], -1, 0};
            }
            Rows all{entries, 4, 4};
            int table = 0;
            const auto was = Swap(&table, all, name);
            Check(was.size() == 4 && picks[2][1].type == 0 && picks[2][1].table == &table && picks[2][1].row == 1 &&
                      picks[2][1].weight == 0.5f && picks[3][0].row == 2 && picks[0][0].type == 1 &&
                      picks[1][0].type == 1,
                  "slow zombies become runners, armoured ones armoured");
            Undo(all, was);
            Check(picks[2][1].type == 1 && picks[2][1].body == 52 && picks[3][0].body == 53, "and back");
            Mod* fast = find(L"all-runners");
            Check(fast && fast->side == Mod::Host && fast->native && !fast->enabled, "All Runners is off at first");
            if (fast) {
                SetEnabled(*fast, true);
                Pump(300);
                Check(fast->enabled && fast->loaded, "and starts without a game to change");
                SetEnabled(*fast, false);
            }
            Mod* levels = find(L"progression");
            Check(levels && !levels->enabled && !Synced(*levels),
                  "levels are off at first, and nobody else's business");
            if (levels) {
                const int at = ui::ModCheck +
                               int(std::distance(g_mods.begin(), std::find_if(g_mods.begin(), g_mods.end(),
                                                                              [&](Mod& m) { return &m == levels; })));
                Click(at);
                Check(levels->enabled && levels->loaded && g_ui.s.modStatus == L"Restart to apply" && !guard::g_keeper,
                      "switched on in the middle, they wait for the next start");
                Click(at);
                Check(!levels->enabled && g_ui.s.modStatus.empty(), "or not");
            }
        }
        // a real nmrih 1 map from an installed copy
        Mod* maps = find(L"source-maps");
        Check(maps != nullptr, "source maps mod is found");
        if (maps) {
            SetEnabled(*maps, true);
            Check(maps->loaded, "source maps loads");
            using namespace fake;
            static char hero[0x100];
            memset(hero, 0, sizeof hero);
            Stub(off::CreateTexture, (void*)Texture);
            Stub(off::FindFunction, (void*)Function);
            Stub(off::SetCastShadow, (void*)Nop);
            Stub(off::SetRenderOpacity, (void*)Nop);
            Stub(off::LineTrace, (void*)TraceReal);
            for (uint32_t c3 : {off::ObjectiveIndicatorClass, off::ObjectiveLogClass, off::HeightFogClass})
                Stub(c3, (void*)Class);
            Stub(off::Malloc, (void*)malloc);
            Stub(off::Free, (void*)Nop);
            Stub(off::MipCtor, (void*)MipNew);
            Stub(off::BulkLock, (void*)Lock);
            Stub(off::BulkRealloc, (void*)Grow);
            Stub(off::BulkUnlock, (void*)Nop);
            Stub(off::SetMidVector, (void*)Light);
            Stub(off::PointLightClass, (void*)Class);
            Stub(off::PrimitiveClass, (void*)Class);
            Stub(off::SetLightColor, (void*)Nop);
            Stub(off::UpdateBrightness, (void*)Lit);
            Stub(off::SetLightShadows, (void*)Nop);
            Stub(off::SetLightingChannels, (void*)Channels);
            Stub(off::SetMidTexture, (void*)Nop);
            Stub(off::SetMidScalar, (void*)Nop);
            Stub(off::SetVisibility, (void*)Visible);
            Stub(off::SetWorldPose, (void*)Move);
            Stub(off::ItemTypes, (void*)+[]() -> void* { return nullptr; });
            At<void*>(cls, 0) = vt;
            static void* before[0x1000 / 8];
            memcpy(before, vt, sizeof vt);
            vt[off::VtUpdateResource / 8] = (void*)Upload;
            vt[off::VtProcessEvent / 8] = (void*)Event;
            vt[off::VtDestroyComponent / 8] = (void*)Destroy;
            vt[off::VtSetMaterial / 8] = (void*)SetMaterial;
            vt[off::VtTeleportTo / 8] = (void*)TeleportReal;
            void* oldVt = At<void*>(owner, 0);
            At<void*>(owner, 0) = vt;
            At<void*>(owner, off::RootComponent) = root;
            At<void*>(owner, off::PawnController) = fake::pc;
            At<Xf>(root, off::ComponentToWorld) = Xf{};
            At<Arr>(root, off::AttachChildren) = {kids, 0, 2};
            finite = true;
            created = 0;
            colours = 0;
            call();
            chat(L"!bsp nosuchmap");
            call();
            Check(!created, "an unknown map builds nothing");
            chat(L"!bsp nmo_cabin");
            for (int i = 0; i < 1500 && camAt.z < 30000; ++i) {
                call();
                Pump(10);
            }
            if (camAt.z >= 30000) {
                printf("     %d sections, %d textures, %d shared materials, %d moves, brightest colour %.2f\n", created,
                       textures, materials, moved, brightest);
                Check(created > 500 && finite && brightest <= 3, "an NMRiH 1 map is built with valid geometry");
                Check(textures > 100 && uploads == textures, "every texture is uploaded");
                Check(moved > 100 && hiddenParts > 100, "entities are placed, collision is invisible");
                call();
                Check(scripts >= 3, "the level's own objectives and fog are looked up");
                Check(litUpdates > 0 && litMost > 0.02f && channelled > 0,
                      "the player is lit like the map around them");
                const auto shoot = [&] {
                    (*reinterpret_cast<void (**)(void*, void*, void*, void*)>(g_fakeBase + off::WeaponTrace.vtable +
                                                                              off::WeaponTrace.offset))(
                        nullptr, nullptr, nullptr, nullptr);
                    call();
                };
                {
                    const Vec3 at0 = At<Xf>(root, off::ComponentToWorld).pos;
                    const int was = created;
                    for (int yaw = 0; yaw < 360; yaw += 3)
                        for (int pitch : {-30, -10, 0, 10}) {
                            At<Vec3>(fake::pc, off::ControlRotation) = {double(pitch), double(yaw), 0};
                            shoot();
                            shoot();
                        }
                    printf("     %d pieces after shooting all around\n", created - was);
                    Check(created > was && finite, "shot things come apart");
                    At<Xf>(root, off::ComponentToWorld).pos = at0;
                }
                const Vec3 spawn = camAt;
                At<Xf>(root, off::ComponentToWorld).pos.z = 20000;
                call();
                Check(camAt.z == spawn.z || camAt.z > 30000, "falling out of the map brings the player back");
                for (int i = 0; i < 60; ++i) {
                    chat(L"!next");
                    call();
                }
                Check(finite, "all objectives can be played to the end");
                chat(L"!restart");
                call();
                chat(L"!objective");
                call();
                chat(L"!bsp nmo_cabin");
                destroyed = 0;
                for (int i = 0; i < 1500 && destroyed < 300; ++i) {
                    call();
                    Pump(10);
                }
                Check(destroyed > 300 && camAt.z < 1000, "changing maps, the player waits on the level");
                for (int i = 0; i < 1500 && camAt.z < 30000; ++i) {
                    call();
                    Pump(10);
                }
                Check(camAt.z > 30000, "and then goes to the new map");
                chat(L"!bsp");
                Check(key('8') || key('1'), "!bsp opens the map list");
                key('0');
                destroyed = 0;
                chat(L"!bsp off");
                Check(destroyed > 300 && camAt.z < 1000, "!bsp off removes it and returns the player");
            } else
                printf("     NMRiH 1 is not installed or did not load in time; map test skipped\n");
            {
                namespace fs = std::filesystem;
                const fs::path d = fs::path(g_root) / L"mods" / L"m-pack";
                fs::create_directories(d / L"maps");
                std::ofstream(d / L"maps/kz_x.bsp") << "x";
                Mod& pack = g_mods.emplace_back();
                pack.id = pack.name = L"m-pack";
                pack.dir = d.wstring();
                const auto list = [&] {
                    const char* t = ApiCallNative(&pack, "source-maps.list", "");
                    return std::string(t ? t : "none");
                };
                Check(list().empty(), "it has a native, and no maps of mods");
                Apply(pack, true);
                Check(list() == "kz_x", "then one");
                Check(!ApiCallNative(&pack, "source-maps.load", "other"), "loads none that is not there");
                Apply(pack, false);
                Check(list().empty(), "gone with the mod");
                SetEnabled(*maps, false);
                Check(list() == "none", "and the native with its own");
                SetEnabled(*maps, true);
                Check(list().empty(), "until it is back");
                g_mods.pop_back();
                fs::remove_all(d);
            }
            SetEnabled(*maps, false);
            memcpy(vt, before, sizeof vt);
            At<void*>(owner, 0) = oldVt;
            At<void*>(owner, off::RootComponent) = nullptr;
        }
        Mod* cons = find(L"cheats");
        Check(cons != nullptr, "cheats mod is found");
        if (cons) {
            using namespace fake;
            DeleteFileW((g_root + L"\\cfg\\config.cfg").c_str());
            SetEnabled(*cons, true);
            Check(cons->loaded, "cheats load");
            Pump(600);
            static void* before[0x1000 / 8];
            memcpy(before, vt, sizeof vt);
            At<void*>(cls, 0) = vt;
            static void* mgr[1];
            mgr[0] = vt;
            At<void*>(Page(off::ConsoleManager), 0) = mgr;
            void* oldVt = At<void*>(owner, 0);
            At<void*>(owner, off::RootComponent) = root;
            At<void*>(owner, off::PawnController) = fake::pc;
            At<Vec3>(fake::pc, off::ControlRotation) = {0, 90, 0};
            At<void*>(fake::pc, off::OwnCheatManager) = At<void*>(fake::pc, off::CheatManager) = nullptr;
            for (auto [slot, f] : {std::pair{off::VtSetHealth, (void*)SetHealthF},
                                   {off::VtSetStamina, (void*)SetStaminaF},
                                   {off::VtNoTarget, (void*)NoTarget},
                                   {off::VtSpawnItem, (void*)SpawnItem},
                                   {off::VtProcessEvent, (void*)Event2},
                                   {off::VtAssetIdList, (void*)Ids},
                                   {off::VtConsoleInput, (void*)ConsoleInput}})
                vt[slot / 8] = f;
            Stub(off::NewObject, (void*)Make);
            Stub(off::CheatManagerClass, (void*)Class);
            Stub(off::SetCanBeDamaged, (void*)Damageable);
            Stub(off::HealthEffect.expected, (void*)Yes);
            for (auto e : {off::HealthBase.expected, off::StaminaCurrent.expected, off::StaminaBase.expected})
                Stub(e, (void*)Clamp);
            Stub(off::AssetManager, (void*)Manager);
            Stub(off::ItemTypes, (void*)Types);
            Stub(off::Free, (void*)Nop);
            Stub(off::FindFunction, (void*)Function);
            Stub(off::SetWorldPose, (void*)Pose);
            At<Vec3>(root, off::ComponentLocation) = {0, 0, 0};
            auto type = [&](const wchar_t* t) { bridge::runConsole(t); };
            call();
            Check(!key('N'), "keys are the game's before a bind");
            type(L"bind n noclip");
            type(L"sv_airaccelerate 100");
            Check(Num(Ini(cfg, L"Settings", L"sv_airaccelerate"), 0) == 100,
                  "sv_airaccelerate 100 changes the movement mod and is saved");
            Check(key('N'), "n is noclip now");
            call();
            const double y1 = At<Vec3>(root, off::ComponentLocation).y, x1 = At<Vec3>(root, off::ComponentLocation).x;
            for (int i = 0; i < 100; ++i) call();
            const Vec3 p1 = At<Vec3>(root, off::ComponentLocation);
            Check(p1.x - x1 > 800 && std::abs(p1.y - y1) < 1 && p1.z == 0, "noclip flies the way the player pushes");
            Check(key('N'), "n again");
            call();
            call();
            Check(At<Vec3>(root, off::ComponentLocation).x < p1.x + 1, "and it stops");
            static char gunSet[0x100], round[0x40], shot[0x18], ammo[0x80];
            At<void*>(gunSet, off::ObjectOuter) = owner;
            At<void*>(shot, 8) = round;
            At<void*>(round, off::AttributeProperty) = ammo;
            At<int>(ammo, off::PropertyOffset) = off::CurrentAmmo;
            const auto uses = [&](float n) {
                At<float>(round, off::EffectMagnitude) = n;
                return (*reinterpret_cast<bool (**)(void*, void*)>(g_fakeBase + off::ItemEffect.vtable +
                                                                   off::ItemEffect.offset))(gunSet, shot);
            };
            Check(uses(-1), "a shot takes a round");
            chat(L"!infinite_ammo");
            Check(!uses(-1), "infinite ammo");
            Check(uses(10), "reloading still works");
            At<int>(ammo, off::PropertyOffset) = 0x38;
            Check(uses(-1), "other values of a gun still go down");
            At<int>(ammo, off::PropertyOffset) = off::CurrentAmmo;
            At<void*>(gunSet, off::ObjectOuter) = remoteChar;
            Check(uses(-1), "other players still use up theirs");
            At<void*>(gunSet, off::ObjectOuter) = owner;
            chat(L"!infinite_ammo 0");
            Check(uses(-1), "and back");
            static char set[0x100], other[0x100], prop[0x80], attr[0x40];
            for (char* q : {set, other}) {
                At<float>(q, 0x40) = 80;
                At<float>(q, 0x44) = 80;
            }
            At<void*>(set, off::ObjectOuter) = owner;
            At<void*>(attr, off::AttributeProperty) = prop;
            At<int>(prop, off::PropertyOffset) = 0x38;
            const auto hurt = [&](char* q) {
                float v = 10;
                (*reinterpret_cast<void (**)(void*, const void*, float*)>(g_fakeBase + off::HealthBase.vtable +
                                                                          off::HealthBase.offset))(q, attr, &v);
                return v;
            };
            Check(hurt(set) == 10, "damage works normally");
            chat(L"!god");
            Check(hurt(set) == 80 && healthSet > 1000 && !damageOn && cheatsMade == 1, "god keeps health");
            Check(hurt(other) == 10, "zombies can still be hurt");
            static char effect[0x40], data[0x18];
            At<void*>(data, 8) = effect;
            At<float>(effect, off::EffectMagnitude) = -5;
            const auto apply = [&](char* q) {
                return (*reinterpret_cast<bool (**)(void*, void*)>(g_fakeBase + off::HealthEffect.vtable +
                                                                   off::HealthEffect.offset))(q, data);
            };
            Check(!apply(set) && apply(other), "damage effects are refused for the player only");
            chat(L"!god");
            Check(hurt(set) == 10 && damageOn, "god off");
            chat(L"!notarget");
            Pump(600);
            Check(targetOff == 1, "notarget is applied once");
            chat(L"!notarget");
            Check(targetOff == 0, "and taken back");
            chat(L"!give crow");
            Check(given == L"Item:Crowbar", "give finds an item by part of its name");
            given.clear();
            chat(L"!give r");
            Check(given.empty(), "but asks when several fit");
            type(L"r.Fog 0");
            Check(engineLine == L"r.Fog 0", "engine variables can be changed at home");
            type(L"r.Test");
            Check(engineLine == L"r.Test", "engine variables reach the engine");
            engineLine.clear();
            type(L"open 1.2.3.4");
            Check(engineLine.empty(), "joining servers does not");
            type(L"rtv");
            Check(g_sent > 0 && chat::g_panelOwner, "commands of other mods work");
            key('0');
            At<uint8_t>(owner, off::LocalRole) = 2;
            chat(L"!god");
            chat(L"!noclip");
            Check(hurt(set) == 10 && damageOn, "no cheats in someone else's game");
            At<uint8_t>(owner, off::LocalRole) = 3;
            Pump(600);
            {
                FILE* f = nullptr;
                _wfopen_s(&f, (g_root + L"\\cfg\\config.cfg").c_str(), L"rb");
                char b[400]{};
                if (f) {
                    fread(b, 1, 399, f);
                    fclose(f);
                }
                Check(strstr(b, "bind \"n\" \"noclip\"") != nullptr, "binds are saved");
            }
            chat(L"!god");
            chat(L"!noclip");
            SetEnabled(*cons, false);
            Check(damageOn && hurt(set) == 10, "switched off, nothing is left");
            {  // UKAttributeSet_Global reflection hook & Luau API (Option B)
                static void* prevEvent = vt[off::VtProcessEvent / 8];
                static std::wstring nameBuf;
                vt[off::VtProcessEvent / 8] = (void*)+[](void*, void*, void* p) {
                    if (!p) return;
                    const uint64_t n = At<uint64_t>(p, 0);
                    if (n >= 1 && n <= g_names.size()) {
                        const std::string& s = g_names[size_t(n) - 1];
                        nameBuf.assign(s.begin(), s.end());
                        At<Arr>(p, 8) = {nameBuf.data(), int(nameBuf.size()) + 1, int(nameBuf.capacity()) + 1};
                    }
                };
                static char itemsBuf[0x18 * 4];
                static char* chunksBuf[1]{itemsBuf};
                memset(itemsBuf, 0, sizeof itemsBuf);
                auto makeName = [](const char* s) {
                    uint64_t n = 0;
                    FakeName(&n, s, 1);
                    return n;
                };
                static char structClass[0x80], dataStruct[0x80], globalClass[0x80], propClass[0x80];
                static char propThreat[0x80], propSpawn[0x80], propAmmo[0x80];
                static char attrObj[0x40], globalSet[0x300], freshSet[0x300];
                memset(structClass, 0, sizeof structClass);
                memset(dataStruct, 0, sizeof dataStruct);
                memset(globalClass, 0, sizeof globalClass);
                memset(propClass, 0, sizeof propClass);
                memset(propThreat, 0, sizeof propThreat);
                memset(propSpawn, 0, sizeof propSpawn);
                memset(propAmmo, 0, sizeof propAmmo);
                memset(globalSet, 0, sizeof globalSet);
                memset(freshSet, 0, sizeof freshSet);
                At<uint64_t>(propClass, 0) = makeName("StructProperty");
                At<uint64_t>(dataStruct, off::ObjectName) = makeName("GameplayAttributeData");
                auto initProp = [&](char* pr, const char* nm, int offVal, void* next) {
                    At<void*>(pr, 8) = propClass;
                    At<void*>(pr, off::PropertyNext) = next;
                    At<uint64_t>(pr, off::PropertyName) = makeName(nm);
                    At<int>(pr, off::PropertyOffset) = offVal;
                    At<void*>(pr, off::PropertyStruct) = dataStruct;
                };
                initProp(propAmmo, "AmmoSpawnAmountMultiplier", 0x1c8, nullptr);
                initProp(propSpawn, "ZombieSpawnRateModifier", 0x088, propAmmo);
                initProp(propThreat, "GreenMaxThreatLevelModifier", 0x048, propSpawn);
                At<void*>(globalClass, off::StructProperties) = propThreat;
                auto initSet = [&](char* s, int idx) {
                    At<void*>(s, 0) = g_fakeBase + off::GlobalCurrent.vtable;
                    At<int>(s, off::ObjectIndex) = idx;
                    At<void*>(s, off::ObjectClass) = globalClass;
                    At<float>(s, 0x048 + 8) = 2.0f;
                    At<float>(s, 0x048 + 12) = 2.0f;
                    At<float>(s, 0x088 + 8) = 1.6f;
                    At<float>(s, 0x088 + 12) = 1.6f;
                    At<float>(s, 0x1c8 + 8) = 0.5f;
                    At<float>(s, 0x1c8 + 12) = 0.5f;
                    At<void*>(itemsBuf + size_t(idx) * 0x18, 0) = s;
                    At<int>(itemsBuf + size_t(idx) * 0x18, off::ObjectSerial) = idx;
                };
                initSet(globalSet, 1);
                At<char**>(g_fakeBase, off::ObjectChunks) = chunksBuf;
                At<int>(g_fakeBase, off::ObjectCount) = 2;
                auto callCur = [&](void* s, void* pr, float v) {
                    At<void*>(attrObj, off::AttributeProperty) = pr;
                    (*reinterpret_cast<void (**)(void*, const void*, float*)>(g_fakeBase + off::GlobalCurrent.vtable +
                                                                              off::GlobalCurrent.offset))(s, attrObj,
                                                                                                          &v);
                    At<float>(s, At<int>(pr, off::PropertyOffset) + 12) = v;
                    return v;
                };
                auto callBase = [&](void* s, void* pr, float v) {
                    At<void*>(attrObj, off::AttributeProperty) = pr;
                    (*reinterpret_cast<void (**)(void*, const void*, float*)>(g_fakeBase + off::GlobalBase.vtable +
                                                                              off::GlobalBase.offset))(s, attrObj, &v);
                    At<float>(s, At<int>(pr, off::PropertyOffset) + 8) = v;
                };
                auto nearF = [](float a, float b) { return std::fabs(a - b) < 1e-3f; };

                bridge::runLua(L"SetGlobalAttribute('AmmoSpawnAmountMultiplier', 1, 'set')");
                bridge::runLua(L"SetGlobalAttribute('ZombieSpawnRateModifier', 8, 'mul')");
                bridge::runLua(L"SetGlobalAttribute('GreenMaxThreatLevelModifier', 3, 'add')");
                Check(nearF(At<float>(globalSet, 0x1c8 + 12), 1.0f) && nearF(At<float>(globalSet, 0x1c8 + 8), 0.5f),
                      "global api: set overrides CurrentValue without touching BaseValue");
                Check(nearF(At<float>(globalSet, 0x088 + 12), 12.8f) && nearF(At<float>(globalSet, 0x088 + 8), 1.6f),
                      "global api: mul bypasses vanilla upper clamp");
                Check(nearF(At<float>(globalSet, 0x048 + 12), 5.0f), "global api: add adjusts CurrentValue");

                bridge::runLua(L"SetGlobalAttribute('ZombieSpawnRateModifier', 4, 'mul')");
                Check(nearF(At<float>(globalSet, 0x088 + 12), 6.4f), "global api: repeated update has no drift");
                bridge::runLua(L"SetGlobalAttribute('ZombieSpawnRateModifier', 8, 'mul')");
                Check(nearF(At<float>(globalSet, 0x088 + 12), 12.8f), "global api: update back to 8x gives 12.8");

                Check(nearF(callCur(globalSet, propSpawn, 1.8f), 14.4f),
                      "global api: mid-match hook intercepts CurrentValue");

                initSet(freshSet, 2);
                At<int>(g_fakeBase, off::ObjectCount) = 3;
                callBase(freshSet, propSpawn, 1.6f);
                callCur(freshSet, propSpawn, 1.6f);
                Check(nearF(At<float>(freshSet, 0x1c8 + 12), 1.0f) && nearF(At<float>(freshSet, 0x048 + 12), 5.0f),
                      "global api: hkBase firing first still applies untouched attributes");

                bridge::runLua(
                    L"local a = GetGlobalAttributes(); "
                    L"local z = a.ZombieSpawnRateModifier; "
                    L"local ok = z and math.abs(z.base - 1.6) < 0.01 and math.abs(z.current - 14.4) < 0.01 and "
                    L"math.abs(z.vanilla - 1.8) < 0.01; "
                    L"Share('test.global', ok and 'ok' or 'bad')");
                Check(ApiShared("test.global") && std::string(ApiShared("test.global")) == "ok",
                      "global api: GetGlobalAttributes returns base/current/vanilla");
                bridge::runLua(L"Share('test.global', nil)");

                bridge::runLua(L"SetGlobalAttribute('AmmoSpawnAmountMultiplier', nil)");
                Check(nearF(At<float>(globalSet, 0x1c8 + 12), 0.5f) &&
                          nearF(At<float>(globalSet, 0x088 + 12), 14.4f),
                      "global api: nil value restores single attribute");

                g_session.on = true;
                Check(nearF(callCur(globalSet, propSpawn, 1.5f), 1.5f), "global api: joined client is untouched");
                g_session.on = false;

                bridge::runLua(L"SetGlobalAttribute()");
                Check(nearF(At<float>(globalSet, 0x088 + 12), 1.5f) && nearF(At<float>(globalSet, 0x048 + 12), 2.0f),
                      "global api: nil name restores all attributes");

                vt[off::VtProcessEvent / 8] = prevEvent;
                At<char**>(g_fakeBase, off::ObjectChunks) = nullptr;
                At<int>(g_fakeBase, off::ObjectCount) = 0;
            }
            memcpy(vt, before, sizeof vt);
            At<void*>(owner, 0) = oldVt;
            At<void*>(owner, off::RootComponent) = nullptr;
            WritePrivateProfileStringW(L"Settings", L"sv_airaccelerate", L"10", cfg.c_str());
        }
    }
    SetEnabled(*find(L"map-vote"), false);
    Pump(600);
    chat(L"!rtv");
    Check(!key('1'), "switched off, it does nothing");

    if (part == 1) {
        printf("core: %d failures\n", g_fail);
        fflush(stdout);
        TerminateProcess(GetCurrentProcess(), g_fail != 0);
    }
    {
        using namespace fake;
        auto f = [](const wchar_t* t) {
            return FString{const_cast<wchar_t*>(t), int(wcslen(t)) + 1, int(wcslen(t)) + 1};
        };
        auto log = [](const char* t) {
            FILE* x = nullptr;
            _wfopen_s(&x, (g_root + L"\\unchained.log").c_str(), L"rb");
            std::string all;
            char b[4096];
            size_t n;
            while (x && (n = fread(b, 1, sizeof b, x))) all.append(b, n);
            if (x) fclose(x);
            return all.find(t) != std::string::npos;
        };
        steam::g_fake = {{"SteamAPI_SteamUser_v021", (void*)SUser},
                         {"SteamAPI_SteamFriends_v017", (void*)SUser},
                         {"SteamAPI_ISteamUser_GetSteamID", (void*)SId},
                         {"SteamAPI_ISteamFriends_GetPersonaName", (void*)SName},
                         {"SteamAPI_ISteamUser_GetAuthSessionTicket", (void*)STicket},
                         {"SteamAPI_ISteamUser_CancelAuthTicket", (void*)SCancel},
                         {"SteamAPI_ISteamUser_EndAuthSession", (void*)SEnd},
                         {"SteamAPI_ISteamUser_BeginAuthSession", (void*)SBegin},
                         {"SteamAPI_RegisterCallback", (void*)SRegister}};
        void* keepVt[0x1000 / 8];
        memcpy(keepVt, vt, sizeof vt);
        vt[off::VtProcessEvent / 8] = (void*)KickEvent;
        vt[off::VtConsoleInput / 8] = (void*)ConsoleInput;
        static void* lines[1];
        lines[0] = vt;
        At<void*>(Page(off::ConsoleManager), 0) = lines;
        vt[off::VtReturnToMenu / 8] = (void*)Returned;
        vt[off::VtTeleportTo / 8] = (void*)Teleport;
        Stub(off::FindFunction, (void*)Function);
        Stub(off::Malloc, (void*)malloc);
        Stub(off::Free, (void*)Nop);
        auto gone = [&] { SendMessageW(w, WM_TIMER, kTimer, 0); };
        At<void*>(owner, off::PawnController) = fake::pc;
        At<uint8_t>(owner, off::LocalRole) = 3;
        At<void*>(remote, 0) = vt;
        At<void*>(remoteChar, 0) = vt;
        At<void*>(remote, off::ControllerCharacter) = remoteChar;
        At<void*>(remoteChar, off::RootComponent) = remoteRoot;
        At<Vec3>(remoteRoot, off::ComponentLocation) = {100, 200, 300};
        At<void*>(remote, off::ChatComponent) = chatRemote;
        for (auto [comp2, who] : {std::pair{chatHost, (void*)fake::pc}, {chatRemote, (void*)remote}}) {
            At<void*>(comp2, 0) = Base() + off::SendChat.vtable;
            At<void*>(comp2, off::ComponentOwner) = who;
        }
        Mod* plug = find(L"showcase");
        if (!plug) {
            Check(false, "script mod found");
            return 1;
        }
        SetEnabled(*plug, true);
        SetEnabled(*move, true);
        FString error{};
        auto pre = [&](const std::wstring& options) {
            error = {};
            const FString o = f(options.c_str()), a = f(L"127.0.0.1");
            At<PreLoginFn>(Page(off::GameModesA[2] + off::VtPreLogin), 0)(owner, &o, &a, nullptr, &error);
            return FromF(&error);
        };
        Check(pre(L"?Name=x") == L"This game is private" && !preCalls, "nobody gets into a private game");
        g_ui.s.isPublic = true;
        g_ui.s.hostName = L"Test server";
        g_ui.s.hostPassword = L"pw";
        Check(g_ui.s.viaSteam && !g_ui.s.open, "Steam networking is on and client mods are off by default");
        Check(!g_ui.s.direct, "direct connections are off by default");
        for (int i = 0; i < 2; ++i) Click(ui::HostTime);
        Check(g_ui.s.minutes == 60 && TimeLimit() == 60, "time limit");
        Click(ui::HostTime);
        Check(!g_ui.s.minutes && !TimeLimit(), "none");
        for (int i = 0; i < 2; ++i) Click(ui::HostTime);
        Check(g_ui.s.minutes == 30, "and around");
        Click(ui::HostDirect);
        Check(g_ui.s.direct && Ini(MainIni(), L"LocalServer", L"DirectConnections") == L"1", "and can be allowed");
        Click(ui::HostDirect);
        Check(!g_ui.s.direct && Ini(MainIni(), L"LocalServer", L"DirectConnections") == L"0", "and taken back");
        g_ui.s.viaSteam = false;
        Click(ui::HostStart);
        Check(!g_host.viaSteam && log("Steam networking is off"), "a server by address only");
        g_ui.s.viaSteam = true;
        Check(g_host.running && g_url.find("?listen?DifficultyOverride=1?MaxPlayers=8") != std::string::npos,
              "hosting opens the map for others");
        Check(g_autoHost && g_autoTries == 1, "and opens it again if the title screen comes back");
        call();
        gone();
        gone();
        Check(g_clients.size() == 1 && g_clients[0].host && log("welcome.luau: loaded") && !log("does not exist"),
              "the host is a player and scripts run");
        net::Info info;
        std::string err;
        auto join = [&](const char* pw, const char* id, std::string version) {
            net::Client q;
            if (!q.Ask("127.0.0.1", 7777, info, err)) return std::string();
            net::Join j;
            j.steam = id;
            j.name = "Bob";
            j.ticket = net::Hex(reinterpret_cast<const uint8_t*>("tick"), 4);
            for (auto& m : info.mods) {
                j.mods.push_back({m.id, m.id == "source-movement" ? version : m.version});
                j.hashes[m.id] = m.hash;
            }
            err.clear();
            return q.Enter(info, pw, j, err);
        };
        const std::string ver = Narrow(move->version), bob = "76561190000000002";
        std::string token = join("pw", bob.c_str(), ver);
        Check(token.size() == 32 && info.name == "Test server" && info.mods.size() == 2 &&
                  info.mods[0].id == "hatsune-miku" && info.mods[0].settings.empty() &&
                  info.mods[1].id == "source-movement" && info.mods[1].settings.size() > 5,
              "a player gets a pass, and all mods but those of the host alone are listed");
        {
            g_host.open = true;
            UpdateInfo();
            net::Info i;
            {
                std::lock_guard l(g_shared);
                i = g_info;
            }
            Check(i.open && i.mods.size() == 1 && i.mods[0].id == "source-movement",
                  "with client mods allowed, nobody needs those of the host");
            Mod* mc = find(L"hatsune-miku");
            move->needs.push_back({L"hatsune-miku", L""});
            Check(Listed(*mc), "unless a shared mod needs them");
            move->needs.pop_back();
            g_host.open = false;
            UpdateInfo();
        }
        {
            namespace fs = std::filesystem;
            const fs::path at = fs::path(g_root) / L"taken";
            std::error_code ec;
            fs::remove_all(at, ec);
            share::Progress now;
            const auto none = [](const std::string&) { return std::vector<fs::path>(); };
            const auto where = [](int& p) {
                p = 7777;
                return std::string("127.0.0.1");
            };
            Check(share::TakeAll(info.mods, "nope", at, none, where, now) == "Wrong password",
                  "mods are sent only to those with the password");
            const auto why = share::TakeAll(info.mods, "pw", at, none, where, now);
            const auto had = share::Have(at, "source-movement", info.mods[1].hash);
            Check(why.empty() && had && had->bytes == info.mods[1].size && !fs::exists(had->dir / "config.ini"),
                  "our server sends its mods");
            fs::remove_all(at, ec);
        }
        Check(join("no", bob.c_str(), ver).empty() && err == "Wrong password" && join("pw", bob.c_str(), "0").empty() &&
                  err.starts_with("You need Source Movement"),
              "wrong password, wrong mod");
        Check(join("pw", std::to_string(steam::Id()).c_str(), ver).empty() && err == "Already connected",
              "the host's own account cannot join too");
        steamAnswer = 1;
        Check(join("pw", bob.c_str(), ver).empty() && err.starts_with("Steam could not"), "Steam says no");
        steamAnswer = 0;
        steamVerdict = 2;
        Check(join("pw", bob.c_str(), ver).empty() && err.starts_with("Steam could not"),
              "also when it takes a moment");
        steamVerdict = 0;
        Check(steamEnded == 1, "and that ends what it began");
        steamEnded = 0;
        Check(pre(L"?uctoken=0123").starts_with(L"Join with") &&
                  pre(L"?uctoken=" + std::wstring(32, L'a')).starts_with(L"Your pass"),
              "without a real pass the game says no");
        Check(pre(L"?Name=x?uctoken=" + Wide(token)).empty() && preCalls == 1, "with it the game's own checks run");
        const std::wstring opts = L"?uctoken=" + Wide(token);
        const FString o = f(opts.c_str());
        FString e2{};
        told = 0;
        void* got = At<LoginFn>(Page(off::GameModesA[2] + off::VtLogin), 0)(owner, nullptr, 1, &o, &o, nullptr, &e2);
        At<PostLoginFn>(Page(off::GameModesA[2] + off::VtPostLogin), 0)(owner, got);
        Check(posts == 1 && Online() == 2 && told >= 1 && toldText.starts_with(L"Welcome to the server, Bob"),
              "the player is in and a script greets them");
        Check(pre(opts).starts_with(L"Your pass"), "a pass does not work twice");
        auto say = [&](void* comp2, const wchar_t* t) {
            const FString s2 = f(t);
            At<ServerSayFn>(Page(off::ServerChat.vtable + off::ServerChat.offset), 0)(comp2, &s2);
        };
        toldText.clear();
        chatSent = 0;
        say(chatRemote, L"!where");
        Check(toldText == L"You are at 100 200 300" && chatSent == 1, "a remote player uses a script command");
        chatSent = 0;
        say(chatRemote, L"/players");
        Check(toldText.find(L"Alice, Bob") != std::wstring::npos && chatSent == 0, "/ commands stay out of the chat");
        say(chatRemote, L"!kick alice");
        Check(toldText.starts_with(L"Admins only") && !kicks, "not an admin");
        chat(L"!kick bob");
        Check(kicks == 1 && join("pw", bob.c_str(), ver).empty() && err.starts_with("The host kicked you"),
              "the host kicks, and it lasts a minute");
        At<PostLoginFn>(Page(off::GameModesA[2] + off::VtLogout), 0)(owner, remote);
        Check(logouts == 1 && Online() == 1 && steamEnded == 1, "a player leaves");
        g_cooling.clear();
        token = join("pw", bob.c_str(), ver);
        pre(L"?uctoken=" + Wide(token));
        const std::wstring o3 = L"?uctoken=" + Wide(token);
        const FString o4 = f(o3.c_str());
        got = At<LoginFn>(Page(off::GameModesC[0] + off::VtLogin), 0)(owner, nullptr, 1, &o4, &o4, nullptr, &e2);
        At<PostLoginFn>(Page(off::GameModesC[0] + off::VtPostLogin), 0)(owner, got);
        static char arms[0x1000];
        static void* armsVt[off::VtTickEnabled / 8 + 1];
        static int ticking;
        armsVt[off::VtTickEnabled / 8] = (void*)+[](void*, bool on) { ticking += on; };
        At<void*>(arms, 0) = armsVt;
        At<void*>(remoteChar, off::Mesh1P) = arms;
        At<uint8_t>(arms, off::AnimTickOption) = 4;
        KeepArms();
        Check(!ticking && At<uint8_t>(arms, off::AnimTickOption) == 4, "only a player's body has arms");
        At<void*>(remoteChar, 0) = Base() + off::CharVt;
        const auto tick = At<void (*)(void*, float, bool)>(Base(), off::EngineTick.vtable + off::EngineTick.offset);
        tick(nullptr, 0.005f, false);
        tick(nullptr, 0.005f, false);
        Check(ticking == 1 && At<uint8_t>(arms, off::AnimTickOption) == 2, "the arms of who joined keep moving");
        At<uint8_t>(arms, off::AnimTickOption) = 0;
        KeepArms();
        Check(ticking == 1 && At<uint8_t>(arms, off::AnimTickOption) == 0, "arms the host is watching stay as they are");
        At<void*>(remoteChar, 0) = vt;
        auto typed = [](const wchar_t* t) {
            dedicated::g_waiting.clear();
            dedicated::Command(t);
            return dedicated::g_waiting;
        };
        const auto status = typed(L" STATUS ");
        Check(status.find(bob) != std::string::npos && status.find("2/") != std::string::npos,
              "the server's console: who plays");
        Check(typed(L"kick nobody").starts_with("No player") && typed(L"ban").starts_with("ban <") && Online() == 2,
              "nobody is sent away by mistake");
        Check(typed(L"help").find("quit") != std::string::npos && typed(L"  ").empty(), "help");
        dedicated::Show("a\x1b[2Jb\nc");
        Check(dedicated::g_waiting == "a[2Jbc\r\n", "names cannot write to the console what they like");
        typed((L"ban " + Wide(bob)).c_str());
        g_cooling.clear();
        Check(kicks == 2 && join("pw", bob.c_str(), ver).empty() && err.starts_with("The host banned you") &&
                  ReadIds(L"bans.txt").count(bob),
              "a ban is remembered");
        for (auto& x : g_clients)
            if (x.kicked) x.kicked = 1;
        chatSent = 0;
        say(chatRemote, L"still here");
        Evict();
        Check(kicks == 3 && chatSent == 0, "who stays after that is ignored and loses the connection");
        At<PostLoginFn>(Page(off::GameModesC[0] + off::VtLogout), 0)(owner, remote);
        {
            static uint8_t world[0x900], mode[0x400], match[0x400];
            static std::wstring travel;
            static int leaves;
            void* const was = std::exchange(g_world, world);
            const std::wstring map = g_host.map;
            At<void*>(world, off::WorldMode) = mode;
            At<void*>(world, off::WorldMatch) = match;
            At<float>(match, off::MatchTimeLeft) = 5;
            At<uint64_t>(mode, off::ModeState) = At<uint64_t>(Page(off::WaitingPostMatch), 0) = 77;
            At<uint8_t>(mode, off::ModeBits) = 0xff;
            Stub(
                off::ServerTravel, (void*)+[](void*, const FString* url, bool, bool) {
                    travel = url->data;
                    return true;
                });
            oLeaveMap = [](void*) { ++leaves; };
            auto leave = [&] {
                travel.clear();
                At<void (*)(void*)>(Page(off::GameModesC[0] + off::VtLeaveMap), 0)(mode);
                return travel.substr(0, travel.find(L'?'));
            };
            Check(leave().empty() && leaves == 1, "leaving before the countdown ends is the game's business");
            At<float>(match, off::MatchTimeLeft) = 0;
            Check(leave() == map && leaves == 1 && At<uint8_t>(mode, off::ModeBits) == 0xfe,
                  "the next match starts on the same map");
            Check(ApiNextMap(nullptr, "/Game/Maps/N/N") && leave() == L"/Game/Maps/N/N" && g_host.next.empty(),
                  "a map can be picked for it");
            Check(leave() == L"/Game/Maps/N/N", "and stays");
            g_host.running = false;
            Check(leave().empty() && leaves == 2, "alone, the game goes home after a match");
            Check(ApiNextMap(nullptr, "/Game/Maps/N/N"), "a map can be picked alone too");
            leave();
            Check(leaves == 2 && g_host.next.empty(), "and opens instead");
            const std::string here = std::exchange(g_map, {});
            Check(!ApiNextMap(nullptr, "/Game/Maps/N/N") && g_host.next.empty(), "not on somebody else's server");
            g_map = here;
            g_host.running = true;
            g_host.since = GetTickCount64() - 31 * 60000;
            const std::wstring other = leave();
            Check(!other.empty() && other != L"/Game/Maps/N/N", "another one after half an hour");
            WritePrivateProfileStringW(L"LocalServer", L"TimeLimit", L"0", MainIni().c_str());
            g_host.since = 0;
            Check(leave() == other, "or never");
            WritePrivateProfileStringW(L"LocalServer", L"TimeLimit", nullptr, MainIni().c_str());
            uint8_t package[0x20]{};
            At<void*>(world, off::ObjectOuter) = package;
            At<uint64_t>(package, off::ObjectName) = 900001;
            g_gameThread = GetCurrentThreadId();
            auto load = [](uint64_t path, uint64_t as) {
                const uint64_t p[] = {path, 0};
                At<LoadPackageFn>(Page(off::LoadPackage.vtable + off::LoadPackage.offset), 0)(nullptr, p, as, nullptr,
                                                                                              0, 0, 0, nullptr, 0);
                return g_loaded;
            };
            Check(load(900002, 0) == 900002, "other packages load");
            Check(load(900001, 900003) == 900001, "so does a copy of the map under another name");
            Check(load(900001, 0) != 900001 && g_names.back() == "/Game/Missing", "the map in play loads only once");
            g_world = was;
        }
        StopHosting();
        Check(!g_host.running && pre(L"") == L"This game is private", "stop");
        DeleteFileW((g_root + L"\\bans.txt").c_str());
        gone();
        net::Server other;
        net::Info theirs;
        theirs.name = "Theirs";
        theirs.map = "Bunker";
        theirs.build = std::to_string(kGameBuild);
        theirs.max = 8;
        theirs.mods = {{"source-movement",
                        "Source Movement",
                        ver,
                        "",
                        {{"sv_airaccelerate", "77"}, {"sv_gravity", "1e99"}, {"no_such", "1"}}}};
        std::mutex tl;
        other.info = [&] {
            std::lock_guard l(tl);
            return theirs;
        };
        other.check = [](const net::Join&) { return std::string(); };
        Check(other.Start(37791, "", false), "their server");
        auto air = [&] {
            for (auto& t : move->settings)
                if (t.key == L"sv_airaccelerate") return t.value;
            return -1.0;
        };
        SetEnabled(*move, false);
        const double mine = air();
        g_ui.s.tab = ui::TabServers;
        g_ui.s.address = L"127.0.0.1:37791";
        Click(ui::Add);
        Pump(500);
        Check(g_ui.known.size() >= 1 && g_ui.s.canJoin && g_ui.s.serverTitle == L"Theirs", "added and answered");
        Mod* own = find(L"hatsune-miku");
        const bool ownWas = own->enabled;
        SetEnabled(*own, true);
        call();
        bridge::runConsole(L"r.Fog 0");
        Check(engineLine == L"r.Fog 0", "at home the console may change it");
        g_hosted = 0;
        Click(ui::JoinIt);
        Check(std::any_of(g_ui.plan.disable.begin(), g_ui.plan.disable.end(),
                          [](auto& r) { return r.id == L"hatsune-miku"; }),
              "a client mod the server does not have is switched off too");
        Check(g_ui.s.dialogTitle == L"SYNC MODS" && !g_hosted && !move->enabled,
              "the player is asked before anything changes");
        {
            const auto& q = g_ui.plan;
            Check(
                g_ui.syncing && q.get.empty() && q.enable.size() == 1 && q.enable[0].id == L"source-movement" &&
                    q.disable.size() == q.off.size() && int(q.change.size()) == q.values &&
                    std::any_of(q.change.begin(), q.change.end(), [](auto& r) { return r.right.ends_with(L" > 77"); }),
                "the window lists every change");
        }
        Click(ui::No);
        Check(!g_session.on && !move->enabled, "no means no");
        Click(ui::JoinIt);
        Click(ui::Yes);
        Pump(700);
        Check(g_session.on && g_hosted == 1 && g_url.starts_with("127.0.0.1:37791?uctoken=") && g_url.size() == 24 + 32,
              "joins with a pass");
        Check(move->enabled && air() == 77 && move->locked && !plug->enabled && std::isfinite(move->settings[0].value),
              "their mods and values, kept within limits");
        Check(Num(Ini(cfg, L"Settings", L"sv_airaccelerate"), 0) == mine && !WantEnabled(*move),
              "nothing of it is saved");
        {
            g_api.set_cvar(nullptr, L"sv_airaccelerate", 5);
            Check(air() == 77, "the server decides");
        }
        Check(!own->enabled && own->locked, "only the server's mods run");
        {
            size_t k = 0;
            for (auto& m : g_mods) {
                if (&m == own) break;
                ++k;
            }
            Click(ui::ModCheck + int(k));
            Check(!own->enabled, "and others cannot be switched on");
            const net::Info strict = g_session.info;
            net::Info open = strict;
            open.open = true;
            const auto off = [&](const net::Info& i) {
                const auto p = Compare(i);
                return std::any_of(p.disable.begin(), p.disable.end(), [](auto& r) { return r.id == L"hatsune-miku"; });
            };
            g_session.info = open;
            ApplySession(open);
            Check(own->enabled && !own->locked && move->locked && move->enabled && air() == 77 && !off(open) &&
                      off(strict),
                  "a server may allow the player's own client mods, and nothing else");
            Click(ui::ModCheck + int(k));
            Check(!own->enabled, "which can be switched there");
            Click(ui::ModCheck + int(k));
            own->conflicts = {{L"source-movement", L""}};
            ApplyWanted();
            Check(!own->enabled && move->enabled, "a mod of the server wins over one of the player");
            own->conflicts.clear();
            ApplyWanted();
            own->needs = {{L"map-vote", L""}};
            Check(off(open), "one that needs what the server lacks goes off");
            own->needs.clear();
            g_session.info = strict;
            ApplySession(strict);
            Check(!own->enabled && own->locked, "back on a server that does not");
            Mod* keeper = find(L"all-runners");
            keeper->locked = false;
            SetEnabled(*keeper, true);
            guard::g_keeper = keeper;
            ApplySession(strict);
            Check(keeper->enabled && !keeper->locked, "what keeps the player's responders stays on");
            guard::g_keeper = nullptr;
            ApplySession(strict);
            Check(!keeper->enabled && keeper->locked, "another mod that only hosts use goes off");
        }
        engineLine.clear();
        {
            static uint8_t titleWorld[0x40], playWorld[0x40];
            At<uint64_t>(titleWorld, off::ObjectName) = 7;
            At<uint64_t>(playWorld, off::ObjectName) = 8;
            void* keep = g_world;
            const int before = g_hosted;
            g_openedFrom = playWorld;
            g_titleName = 7;
            g_world = playWorld;
            Pump(3600);
            Check(g_hosted == before, "a map that is loading is left alone");
            g_world = titleWorld;
            Pump(4300);
            Check(g_hosted == before + 1 && g_session.on && g_session.again == 1,
                  "pulled back to the title screen, it joins again");
            g_session.again = 3;
            g_openedFrom = playWorld;
            Pump(3600);
            Check(g_hosted == before + 1, "but not for ever");
            g_world = keep;
            g_introName = 9;
            static uint8_t introWorld[0x40];
            At<uint64_t>(introWorld, off::ObjectName) = 9;
            g_world = introWorld;
            g_url.clear();
            GoTo("a_map");
            Pump(600);
            Check(g_url != "/Game/Maps/GameFlow/MainMenu" && g_next == "a_map",
                  "from the intro it waits for the login attempt to end");
            Stub(off::FindFunction, (void*)menu::Find);
            Stub(off::SetRenderOpacity, (void*)fake::Nop);
            menu::vt[off::VtProcessEvent / 8] = (void*)menu::Call;
            {
                using native::N;
                char *sky = menu::Add(N("Sky"), "DataLayerAsset", nullptr),
                     *quest = menu::Add(N("Quest"), "DataLayerAsset", nullptr),
                     *skyLayer = menu::Add(N("SkyLayer"), "DataLayerInstanceWithAsset", nullptr),
                     *questLayer = menu::Add(N("QuestLayer"), "DataLayerInstanceWithAsset", nullptr),
                     *piece = menu::Add(N("Piece"), "WorldPartitionRuntimeLevelStreamingCell", nullptr),
                     *sent = menu::Add(N("Layers"), "WorldDataLayers", nullptr);
                At<void*>(skyLayer, 0x100) = sky;
                At<void*>(questLayer, 0x100) = quest;
                At<uint8_t>(sky, off::LayerFilter) = 1;
                At<uint8_t>(piece, off::PieceOnlyPlayers) = 1;
                uint64_t names[4][2];
                auto write = [&] {
                    for (int i = 0; i < 4; ++i) {
                        names[i][0] = N("SkyLayer");
                        names[i][1] = N("QuestLayer");
                        At<void*>(sent, off::SentLayers[i]) = names[i];
                        At<int>(sent, off::SentLayers[i] + 8) = 2;
                    }
                };
                auto clean = [&] {
                    bool ok = true;
                    for (int i = 0; i < 4; ++i)
                        ok &= At<int>(sent, off::SentLayers[i] + 8) == 1 && names[i][0] == N("QuestLayer");
                    return ok;
                };
                native::OpenLayers();
                Check(!At<uint8_t>(sky, off::LayerFilter) && !At<uint8_t>(piece, off::PieceOnlyPlayers),
                      "the host loads the sky while the map opens");
                write();
                native::CloseLayers();
                Check(At<uint8_t>(sky, off::LayerFilter) == 1 && !At<uint8_t>(quest, off::LayerFilter),
                      "after that the layer is only for players again");
                Check(clean(), "the host's sky is not sent to the others");
                const bool was = std::exchange(g_host.running, true);
                write();
                native::hkLayersProcess(sent, nullptr, nullptr);
                Check(clean(), "nor when another layer changes");
                g_host.running = false;
                write();
                native::hkLayersProcess(sent, nullptr, nullptr);
                Check(At<int>(sent, off::SentLayers[0] + 8) == 2, "on another server the lists stay as they are");
                g_host.running = was;
                native::g_hostLayers.clear();
            }
            const uint64_t num = 5ull << 32;
            menu::Add(native::N("W_SimplePopup_C") | num, "W_SimplePopup_C", nullptr);
            Pump(400);
            Check(g_url == "/Game/Maps/GameFlow/MainMenu", "the sign-in popup sends it on to the title screen");
            g_world = titleWorld;
            Pump(2500);
            Check(g_url != "a_map", "lets it settle");
            Pump(3500);
            Check(g_url == "a_map" && g_next.empty(), "and then opens the map");
            {
                void* screen = menu::Add(native::N("WBP_HomeScreen_New_C") | num, "WBP_HomeScreen_New_C", nullptr);
                Pump(900);
                Check(native::g_menuFailed, "a home screen that looks different keeps our own button");
                native::g_menu = {};
                menu::used -= 2;
                screen = menu::Add(native::N("WBP_HomeScreen_New_C") | num, "WBP_HomeScreen_New_C", nullptr);
                void *tree = menu::Add(1 << 30, "WidgetTree", screen),
                     *deploy = menu::Add(native::N("W_Button_Deploy"), "W_Button_Deploy_C", tree),
                     *solo = menu::Add(native::N("W_SoloMode_Option"), "W_SoloMode_Option_C", tree),
                     *options =
                         menu::Add(native::N("W_Options_PrivateLobbies"), "W_Options_PrivateLobbies_New_C", tree);
                void* check = menu::Add(native::N("W_Button_Clear"), "W_Button_Clear_C", solo);
                menu::Add(native::N("WS_Selection"), "WidgetSwitcher", solo);
                menu::Add(native::N("OptionsSwitcher"), "WidgetSwitcher", tree);
                void* table = menu::Add(native::N("Panel_OptionTable"), "Border", options);
                void *weekly = menu::Add(native::N("W_ChallengeLogPanel"), "W_ChallengeLogPanel_C", tree),
                     *news = menu::Add(native::N("W_MessageOfTheDay"), "W_MessageOfTheDay_C", tree),
                     *skill = menu::Add(native::N("Overlay_NextSkillUnlock"), "Overlay", tree);
                void* socialClass =
                    menu::Add(native::N("WBP_SocialOptionsScreen_C"), "WidgetBlueprintGeneratedClass", nullptr);
                menu::Add(native::N("Panel_WeeklyAssignments"), "Overlay",
                          menu::Add(1 << 30, "WidgetTree", socialClass));
                native::g_looked = 0;
                native::Tick();
                Check(!native::g_menuFailed && menu::calls["SetVisibility"] && menu::calls["SetIsEnabled"] &&
                          menu::calls["SetActiveWidgetIndex"] == 2,
                      "the home screen starts our own matches");
                {
                    auto hidden = [](void* o) {
                        return std::count(native::g_menu.gone.begin(), native::g_menu.gone.end(), o) == 1;
                    };
                    Check(hidden(weekly) && !hidden(news) && hidden(table) && !hidden(skill) &&
                              menu::calls["SetVisibility"] == int(native::g_menu.gone.size()) + 1,
                          "no weekly assignments, on the social screen either");
                    guard::g_keeper = weekly;
                    native::g_menu = {};
                    native::g_looked = 0;
                    native::Tick();
                    Check(!hidden(weekly) && hidden(table), "unless a mod answers for the responders");
                    guard::g_keeper = nullptr;
                    native::g_menu = {};
                    native::g_looked = 0;
                    native::Tick();
                }
                {
                    static int found;
                    static char header[0x500];
                    const auto was = std::exchange(page::g_selectTab, [](void* h, void*, void*) {
                        found = At<int>(h, off::TabsRegistered + 8);
                    });
                    const auto until = std::exchange(page::g_stayHome, GetTickCount64() + 60000);
                    At<int>(header, off::TabsRegistered + 8) = 5;
                    page::hkSelectTab(header, nullptr, nullptr);
                    Check(!found && At<int>(header, off::TabsRegistered + 8) == 5, "the game stays on HOME at first");
                    page::g_stayHome = 0;
                    page::hkSelectTab(header, nullptr, nullptr);
                    Check(found == 5, "and may change tabs later");
                    page::g_stayHome = until;
                    page::g_selectTab = was;
                }
                {
                    const auto had = g_ui.known;
                    g_ui.known.clear();
                    auto add = [](const char* name, const char* map, int players, int ping, bool ok) {
                        g_ui.known.push_back({});
                        auto& k = g_ui.known.back();
                        k.ok = ok;
                        k.info.name = name;
                        k.info.map = map;
                        k.info.players = players;
                        k.info.ping = ping;
                    };
                    add("beta", "C", 5, 90, true);
                    add("dead", "", 0, 0, false);
                    add("Alpha", "B", 9, 20, true);
                    add("gamma", "A", 1, 50, true);
                    using V = std::vector<int>;
                    namespace sv = page::servers;
                    auto by = [](int what, bool down) {
                        g_ui.s.sort = what;
                        g_ui.s.down = down;
                        return sv::Order();
                    };
                    Check(by(ui::SortPing, false) == V{2, 3, 0, 1} && by(ui::SortPing, true) == V{0, 3, 2, 1} &&
                              by(ui::SortName, false) == V{2, 0, 3, 1} && by(ui::SortMap, false) == V{3, 2, 0, 1} &&
                              by(ui::SortPlayers, true) == V{2, 0, 3, 1},
                          "servers sort by any column, silent ones last");
                    by(ui::SortPing, false);
                    g_ui.known = had;
                }
                auto click = [](void* b) {
                    reinterpret_cast<void (*)(void*)>(
                        At<void*>(g_fakeBase, int(off::DeployClicked.vtable + off::DeployClicked.offset)))(b);
                };
                const bool wasPublic = g_ui.s.isPublic;
                click(check);
                Check(g_ui.s.isPublic != wasPublic && !fake::clicked, "PLAY SOLO is whether others may join");
                click(check);
                Check(g_ui.s.isPublic == wasPublic, "and back");
                click(deploy);
                Check(native::g_menu.start && !fake::clicked, "DEPLOY does not look for a match online");
                native::g_menu.start = false;
                click(solo);
                Check(fake::clicked == 1, "other buttons are left alone");
                menu::used = 0;
                At<int>(g_fakeBase, off::ObjectCount) = 0;
                native::g_menu = {};
                At<char**>(g_fakeBase, off::ObjectChunks) = nullptr;
            }
            g_world = keep;
            g_hosted = before;
            g_url = "127.0.0.1:37791?uctoken=";
        }
        {
            static wchar_t sent[64];
            const auto keepSend = oSend;
            oSend = [](void*, const FStringView* v) { wcsncpy_s(sent, v->data, 63); };
            void* const wasPlayer = g_player;
            void* const wasMove = g_playerMove;
            const ULONGLONG wasTick = g_playerTick;
            g_player = owner;
            g_playerMove = comp;
            g_playerTick = GetTickCount64();
            void* const wasComp = At<void*>(fake::pc, off::ChatComponent);
            At<void*>(fake::pc, off::ChatComponent) = chatHost;
            At<void*>(owner, off::PawnController) = fake::pc;
            const uint8_t role = At<uint8_t>(fake::pc, off::LocalRole);
            At<uint8_t>(fake::pc, off::LocalRole) = 2;
            Check(SayToServer(L"!where") && !wcscmp(sent, L"!where"), "the console reaches the server's scripts");
            At<uint8_t>(fake::pc, off::LocalRole) = 3;
            Check(!SayToServer(L"!where"), "but not in our own game");
            At<uint8_t>(fake::pc, off::LocalRole) = role;
            At<void*>(fake::pc, off::ChatComponent) = wasComp;
            oSend = keepSend;
            g_player = wasPlayer;
            g_playerMove = wasMove;
            g_playerTick = wasTick;
        }
        At<uint8_t>(owner, off::LocalRole) = 2;
        At<LoadMapFn>(Page(off::LoadMap.vtable + off::LoadMap.offset), 0)(nullptr, nullptr, nullptr, nullptr, nullptr);
        stand();
        g_origCalc = 0;
        call();
        gone();
        Check(g_session.played && !g_origCalc, "movement works on a server that has it");
        Check(log("r.fog is 5 again"), "engine variables changed before are put back");
        engineLine.clear();
        for (auto* l : {L"r.Fog 0", L"show fog", L"stat fps | show fog", L"showflag.fog 0"}) bridge::runConsole(l);
        Check(engineLine.empty(), "nor fog and light changed from the console");
        bridge::runConsole(L"t.MaxFPS 60");
        Check(engineLine == L"t.MaxFPS 60", "the frame rate limit is fine");
        Check(!bridge::runLua(L"x = 1"), "no lua from the console on somebody else's server");
        {
            std::lock_guard l(tl);
            theirs.map = "Flooded";
            theirs.round = 2;
        }
        g_player = nullptr;
        g_session.seen -= 9000;
        gone();
        Pump(900);
        Check(g_hosted == 1 && g_session.on, "being dead for long is not leaving");
        static uint8_t backAtTitle[0x40];
        At<uint64_t>(backAtTitle, off::ObjectName) = g_titleName;
        void* const playing = std::exchange(g_world, backAtTitle);
        g_session.seen -= 9000;
        gone();
        Pump(900);
        Check(g_hosted == 2 && g_session.on && g_session.info.map == "Flooded" && g_session.moved,
              "follows the server to its next map");
        {
            std::lock_guard l(tl);
            theirs.round = 3;
        }
        g_session.played = true;
        g_session.tries = 0;
        g_session.retry = 0;
        g_session.seen = GetTickCount64() - 9000;
        g_player = nullptr;
        gone();
        Pump(900);
        Check(g_hosted == 3 && g_session.on && g_session.info.round == 3, "and when it starts the same map again");
        g_hosted = 2;
        call();
        gone();
        g_player = nullptr;
        g_session.seen -= 9000;
        g_session.retry = 0;
        gone();
        Pump(500);
        g_world = playing;
        Check(!g_session.on && g_hosted == 2, "but not after leaving");
        Check(!move->enabled && air() == mine && !move->locked && plug->enabled, "own mods and values are back");
        Check(own->enabled && !own->locked, "client mods too");
        SetEnabled(*own, ownWas);
        SetEnabled(*find(L"hatsune-miku"), false);
        {
            std::lock_guard l(tl);
            theirs.mods.push_back({"other-mod", "Other Mod", "3", "https://example.com", {}});
        }
        RefreshServers();
        Pump(400);
        Click(ui::JoinIt);
        Check(g_ui.s.dialogTitle == L"MODS MISSING" && !g_session.on, "a mod the host cannot send is named");
        Check(g_ui.syncing && g_ui.plan.core.size() == 1 && g_ui.plan.core[0].name == L"Other Mod" &&
                  g_ui.plan.core[0].right == L"example.com" && g_ui.plan.core[0].bad && g_ui.s.dialogYes.empty(),
              "and shown in the window");
        Click(ui::No);
        {
            std::lock_guard l(tl);
            theirs.mods.clear();
        }
        RefreshServers();
        Pump(400);
        Click(ui::JoinIt);
        Pump(500);
        Check(g_session.on, "joins without a question when nothing differs");
        call();
        gone();
        Click(ui::Leave);
        Check(returned == 1 && !g_session.on, "leave");
        SetEnabled(*find(L"hatsune-miku"), true);
        {  // mods we lack, and another make of one we have
            namespace fs = std::filesystem;
            const fs::path theirDir = fs::path(g_root) / L"far";
            std::error_code ec;
            fs::remove_all(theirDir, ec);
            fs::remove_all(fs::path(g_root) / L"synced", ec);
            auto put = [](const fs::path& p, const std::string& t) {
                fs::create_directories(p.parent_path());
                std::ofstream(p, std::ios::binary) << t;
            };
            put(theirDir / "tag/mod.ini",
                "[Mod]\nId=tag\nName=Tag\nVersion=2\nSide=both\n[Setting.Speed]\nType=number\nDefault=5\nMin=0\nMax="
                "10\n");
            put(theirDir / "tag/client/tag.luau", "Log(\"tag is here\")\n");
            put(theirDir / "tag/assets/list.txt", std::string(3 << 20, 'x'));
            fs::copy(move->dir, theirDir / "source-movement", fs::copy_options::recursive);
            fs::remove(theirDir / "source-movement/config.ini", ec);
            put(theirDir / "source-movement/shared/zz.luau", "Log(\"their movement\")\n");
            const auto tag = share::Scan(theirDir / "tag"), theirMove = share::Scan(theirDir / "source-movement");
            share::Host files;
            files.Offer({tag, theirMove});
            net::Server far2;
            net::Info x;
            x.name = "Far mods";
            x.map = "Bunker";
            x.build = std::to_string(kGameBuild);
            x.max = 8;
            x.mods = {{"source-movement",
                       "Source Movement",
                       ver,
                       "",
                       {{"sv_airaccelerate", "55"}},
                       theirMove->hash,
                       theirMove->bytes},
                      {"tag", "Tag", "2", "", {{"Speed", "8"}}, tag->hash, tag->bytes}};
            far2.info = [&] { return x; };
            std::string came;
            far2.check = [&](const net::Join& j) {
                came = j.name;
                return std::string();
            };
            far2.files = [&](SOCKET s, const std::string& h, const std::string&, const std::function<bool()>& stop) {
                files.Serve(s, h, stop);
            };
            Check(far2.Start(37792, "", false), "a server with mods to send");
            const size_t had = g_mods.size();
            SetEnabled(*move, true);
            g_ui.s.address = L"127.0.0.1:37792";
            Click(ui::Add);
            Pump(500);
            Click(ui::JoinIt);
            const auto& q = g_ui.plan;
            Check(g_ui.syncing && q.fetch.size() == 2 && q.get.size() == 2 && q.missing.empty() &&
                      q.get[1].name == L"Tag" && q.get[1].right == L"3.0 MB" && g_ui.s.dialogYes == L"SYNC & JOIN" &&
                      !fs::exists(fs::path(g_root) / L"synced"),
                  "what would be downloaded is shown, with its size, and nothing is until yes");
            files.limit = 1 << 20;
            Click(ui::Yes);
            Check(g_ui.down && g_ui.s.dialogTitle == L"DOWNLOADING" && g_ui.s.dialogNo == L"CANCEL", "it downloads");
            x.mods[1].settings[0].second = "8";
            {
                const auto d = g_ui.down;
                Click(ui::No);
                Pump(600);
                Check(d->cancel && !g_ui.down && !g_session.on && g_ui.s.dialogTitle.empty() && files.Busy() == 0,
                      "and can be cancelled");
            }
            files.limit = 0;
            fs::remove_all(fs::path(g_root) / L"synced", ec);
            Click(ui::JoinIt);
            Click(ui::Yes);
            for (int k = 0; k < 40 && !g_session.on; ++k) Pump(100);
            Mod* t = find(L"tag");
            Mod* m2 = find(L"source-movement");
            Check(g_session.on && came == "Alice", "then it joins");
            Check(t && t->enabled && t->locked && t->dir.find(L"synced") != std::wstring::npos &&
                      t->settings[0].value == 8,
                  "with the server's mod and value");
            Check(m2 && m2 != move && m2->enabled && m2->dir.find(L"synced") != std::wstring::npos &&
                      g_mods.size() == had + 1,
                  "their make of a mod stands in for ours");
            Pump(600);
            Check(log("their movement") || log("tag is here"), "its scripts run");
            {
                const auto runs = [&] {
                    std::set<std::wstring> r;
                    g_api.mods(nullptr, &r, [](void* p, const wchar_t* id, const wchar_t*, bool) {
                        static_cast<std::set<std::wstring>*>(p)->insert(id);
                    });
                    return r;
                };
                Check(runs() == std::set<std::wstring>{L"source-movement", L"tag"}, "exactly the server's list");
                const fs::path added = fs::path(t->dir) / "client/bright.luau";
                put(added, "Log(\"bright\")\n");
                Check(!runs().count(L"tag"), "a script added during the visit stops its mod");
                fs::remove(added);
                Check(runs().count(L"tag") == 1, "until it is gone");
            }
            Check(!fs::exists(fs::path(g_root) / L"mods" / L"tag") &&
                      !fs::exists(fs::path(g_root) / L"mods" / L"source-movement" / L"shared" / L"zz.luau"),
                  "the player's own mods folder is untouched");
            EndSession("test");
            Check(g_mods.size() == had && !find(L"tag") && find(L"source-movement") == move && move->enabled &&
                      !move->locked && move->dir.find(L"synced") == std::wstring::npos,
                  "afterwards all is as before");
            Click(ui::JoinIt);
            Check(g_ui.syncing && g_ui.plan.fetch.empty() && g_ui.plan.enable.size() == 2,
                  "next time nothing is downloaded");
            Click(ui::Yes);
            Pump(800);
            Check(g_session.on, "and it joins at once");
            EndSession("test");
            SetEnabled(*move, false);
            far2.Stop();
            Click(ui::Pin);
            fs::remove_all(theirDir, ec);
            g_ui.s.server = 0;
            UpdateState();
        }
        {
            auto& v = g_ui.known;
            const size_t had = v.size();
            const int mine2 = g_ui.s.server;
            auto listed = [](uint64_t id, const char* name, bool part) {
                p2p::Found f;
                f.id = id;
                f.part = part;
                f.info.name = name;
                f.info.map = "Pottsville";
                f.info.build = std::to_string(kGameBuild);
                f.info.max = 8;
                f.info.ping = 40;
                return f;
            };
            auto pick = [&](const char* name) {
                for (size_t i = 0; i < v.size(); ++i)
                    if (v[i].info.name == name) {
                        Click(ui::Server + int(i));
                        return true;
                    }
                return false;
            };
            {
                using page::servers::Order;
                auto& s = g_ui.s;
                const auto before = std::exchange(v, {});
                const auto was = s;
                auto a = listed(76561198000000101, "Beta", false), b = listed(76561198000000102, "alpha", false),
                     c = listed(76561198000000103, "Gamma", false);
                a.info.players = 3;
                b.info.players = 8;
                b.info.ping = 120;
                c.info.password = true;
                c.info.map = "Lighthouse";
                c.info.ping = 9;
                Listed({a, b, c});
                auto names = [&] {
                    std::string r;
                    for (int i : Order()) r += v[size_t(i)].info.name.substr(0, 1);
                    return r;
                };
                Check(names() == "GBa", "servers by ping");
                Click(ui::SortPing);
                Check(names() == "aBG", "and the other way round");
                Click(ui::SortPlayers);
                Check(names() == "aBG", "the fullest come first");
                Click(ui::SortName);
                Check(names() == "aBG" && !s.down, "by name");
                Click(ui::FilterFull);
                Check(names() == "BG", "full ones hidden");
                Click(ui::FilterEmpty);
                Check(names() == "B", "empty ones too");
                Click(ui::FilterFull);
                Click(ui::FilterEmpty);
                Click(ui::FilterLocked);
                Check(names() == "aB", "and those with a password");
                Click(ui::FilterLocked);
                Click(ui::FilterPing);
                Check(names() == "BG" && s.maxPing == 50, "and slow ones");
                for (int want : {100, 150, 250, 0}) {
                    Click(ui::FilterPing);
                    Check(s.maxPing == want, "the next limit");
                }
                s.search = L"light";
                Check(names() == "G", "search looks at the map");
                s.search = L"ALPHA";
                Check(names() == "a", "and the name");
                s.search.clear();
                pick("Beta");
                Click(ui::Pin);
                Check(names() == "BaG", "a pinned one is on top");
                Click(ui::SortName);
                Check(names() == "BGa", "however they are sorted");
                Listed({});
                Pump(300);
                UpdateState();
                Check(v.size() == 1 && !v[0].ok && TitleOf(v[0]) == L"Beta", "it stays when it's off, by name");
                v.clear();
                LoadServers();
                Check(v.size() == 1 && v[0].saved && TitleOf(v[0]) == L"Beta" &&
                          v[0].a.host == p2p::Host(76561198000000101),
                      "and after a restart");
                std::ofstream(HostFile(L"servers.txt")) << "# old\n10.0.0.1:7777\r\n\nnonsense?\n";
                v.clear();
                LoadServers();
                Check(v.size() == 1 && v[0].saved && TitleOf(v[0]) == L"10.0.0.1", "files of older versions still work");
                const auto wide = page::servers::Moved({230, 260, 130, 100}, 1, -50);
                Check(wide[0] == 180 && wide[1] == 310 && wide[2] == 130, "an edge moves only its two columns");
                Check(page::servers::Moved({230, 260, 130, 100}, 2, 500)[2] == ui::kNarrow &&
                          page::servers::Moved({230, 260, 130, 100}, 0, -900)[0] == 510,
                      "and stops before one disappears");
                v = before;
                s = was;
                SaveServers();
                for (auto* k : {L"Sort", L"Descending", L"MaxPing", L"NotFull", L"HasPlayers", L"NoPassword"})
                    WritePrivateProfileStringW(L"Browser", k, nullptr, MainIni().c_str());
            }
            Listed({listed(76561198000000101, "Far", false), listed(76561198000000102, "Long", true)});
            UpdateState();
            Check(v.size() == had + 2 && g_ui.s.server == mine2 && ShowAddress(v.back().a) == L"Steam",
                  "servers on Steam join the list, and the choice stays");
            Check(pick("Far") && g_ui.s.canJoin && g_ui.s.serverTitle == L"Far", "and can be joined");
            Check(pick("Long") && !g_ui.s.canJoin, "one with more to say is asked first");
            Pump(300);
            Check(!g_ui.s.canJoin && !g_ui.s.serverAbout.empty(), "and says so if it does not answer");
            pick("Far");
            Listed({listed(76561198000000102, "Long", false), listed(76561198000000101, "Far away", false)});
            UpdateState();
            Check(v.size() == had + 2 && g_ui.s.serverTitle == L"Far away", "news about them arrives");
            auto open = listed(76561198000000101, "Far", false);
            open.direct = true;
            Listed({open});
            Check(v.back().direct, "a direct connection is known before joining");
            WritePrivateProfileStringW(L"LocalServer", L"RelayOnly", L"1", MainIni().c_str());
            Listed({open});
            Check(!v.back().direct, "and never made with RelayOnly");
            WritePrivateProfileStringW(L"LocalServer", L"RelayOnly", nullptr, MainIni().c_str());
            Listed({});
            UpdateState();
            Check(v.size() == had && g_ui.s.server == -1, "a closed one goes away");
            int at = 5;
            Check(Reach({"127.0.0.1", 99}, at) == "127.0.0.1" && at == 99 &&
                      Reach({p2p::Host(76561198000000101)}, at).empty(),
                  "addresses work without Steam's network");
            g_ui.s.server = mine2;
            UpdateState();
        }
        other.Stop();
        Click(ui::Pin);
        At<uint8_t>(owner, off::LocalRole) = 3;
        SetEnabled(*plug, false);
        SetEnabled(*move, true);
        memcpy(vt, keepVt, sizeof vt);
        Check(finite, "all values make sense");
    }

    {  // windows' own tar makes the zips
        namespace fs = std::filesystem;
        const fs::path dl = fs::path(g_root) / L"downloads";
        fs::remove_all(dl);
        fs::create_directories(dl / L"m" / L"My Mod");
        auto write = [](const fs::path& p, const std::string& t) { std::ofstream(p, std::ios::binary) << t; };
        auto run = [&](const std::wstring& args, const wchar_t* in) {
            const std::wstring c =
                L"cd /d \"" + (dl / in).wstring() + L"\" && %SystemRoot%\\System32\\tar.exe -a -cf " + args;
            _wsystem(c.c_str());
        };
        const std::string ini =
            "[Mod]\nId=my-mod\nName=My Mod\nVersion=1\n[Setting.Power]\nType=number\nDefault=5\nMin=0\nMax=10\n";
        auto pack = [&](const wchar_t* zip, const std::string& text, const char* dll) {
            write(dl / L"m" / L"My Mod" / L"mod.ini", text);
            write(dl / L"m" / L"My Mod" / dll, "x");
            run(std::wstring(L"..\\") + zip + L" \"My Mod\"", L"m");
            fs::remove(dl / L"m" / L"My Mod" / dll);
        };
        pack(L"good.zip", ini, "a.luau");
        pack(L"evil-id.zip", std::regex_replace(ini, std::regex("my-mod"), "..\\evil"), "a.luau");
        pack(L"builtin.zip", std::regex_replace(ini, std::regex("my-mod"), "progression"), "a.luau");
        pack(L"dll.zip", ini, "mod.dll");
        pack(L"pak.zip", ini, "x.PAK");
        write(dl / L"m" / L"readme.txt", "x");
        run(L"..\\holiday.zip readme.txt", L"m");
        write(dl / L"broken.zip", "PK nothing");
        write(dl / L"out.txt", "x");
        fs::create_directories(dl / L"m" / L"n");
        write(dl / L"m" / L"n" / L"mod.ini", ini);
        run(L"..\\..\\slip.zip -P mod.ini ../../out.txt", L"m\\n");
        run(L"..\\two.tar \"My Mod\"", L"m");  // a tar that is also a zip
        {
            auto whole = [](const fs::path& p) {
                std::ifstream f(p, std::ios::binary);
                return std::string((std::istreambuf_iterator<char>(f)), {});
            };
            const std::string tar = whole(dl / L"two.tar");
            std::string zip = whole(dl / L"good.zip");
            const size_t e = zip.rfind("PK\5\6");
            uint32_t at;
            memcpy(&at, zip.data() + e + 16, 4);
            at += uint32_t(tar.size());
            memcpy(zip.data() + e + 16, &at, 4);
            write(dl / L"two.zip", tar + zip);
        }
        Click(ui::TabMods);
        static fs::path picked;
        addon::g_browse = [](HWND) { return picked; };
        auto add = [&](const wchar_t* zip) {
            picked = zip ? dl / zip : fs::path();
            g_ui.s.dialogTitle.clear();
            Click(ui::ModAdd);
            Pump(300);
        };
        add(nullptr);
        Check(g_ui.s.dialogTitle.empty() && g_ui.s.modStatus.empty(), "closing the file window does nothing");
        for (auto [zip, why] : {std::pair{L"holiday.zip", L"Not a mod"}, {L"broken.zip", L"Not a zip"},
                                {L"slip.zip", L"Unsafe zip"}}) {
            add(zip);
            Check(g_ui.s.dialogTitle.empty() && g_ui.s.modStatus == why, "a zip that is no mod says why");
        }
        Check(addon::Inspect(dl / L"slip.zip") == L"Unsafe zip", "a zip that writes outside its folder is refused");
        std::wstring id;
        for (auto* z :
             {L"evil-id.zip", L"builtin.zip", L"dll.zip", L"pak.zip", L"slip.zip", L"holiday.zip", L"two.zip"}) {
            const auto why = addon::Install(g_root, dl / z, id);
            Check(!why.empty() && id.empty(), Narrow(std::wstring(z) + L": " + why).c_str());
        }
        const auto before = g_mods.size();
        add(L"good.zip");
        Check(g_ui.s.dialogTitle == L"INSTALL MOD" && g_ui.s.dialog[0] == L"good" && g_mods.size() == before,
              "asks first");
        Click(ui::Yes);
        for (int i = 0; i < 40 && g_mods.size() == before; ++i) Pump(100);
        auto mine = [] {
            return std::find_if(g_mods.begin(), g_mods.end(), [](auto& m) { return m.id == L"my-mod"; });
        };
        auto m = mine();
        Check(m != g_mods.end() && !m->enabled && !m->loaded && m->settings.size() == 1 &&
                  &*std::next(g_mods.begin(), g_ui.s.mod) == &*m,
              "installed, chosen and switched off");
        if (m != g_mods.end()) {
            WriteSetting(*m, m->settings[0], 7);
            id.clear();
            Check(addon::Install(g_root, dl / L"good.zip", id).empty() && id == L"my-mod", "updates");
            ReadSettings(*m);
            Check(m->settings[0].value == 7, "and keeps your settings");
            Click(ui::Mod + int(std::distance(g_mods.begin(), m)));
            Click(ui::ModRemove);
            Check(g_ui.s.dialogTitle == L"REMOVE MOD", "asks before removing");
            Click(ui::Yes);
            Check(mine() == g_mods.end() && !fs::exists(fs::path(g_root) / L"mods" / L"my-mod"), "removed");
        }
        {
            const fs::path mods = fs::path(g_root) / L"mods", away = dl / L"linked";
            const auto count = g_mods.size();
            NoticeMods();
            NoticeMods();
            Check(g_mods.size() == count, "nothing new, nothing added");
            fs::create_directories(mods / L"by-hand");
            write(mods / L"by-hand" / L"notes.txt", "x");
            NoticeMods();
            NoticeMods();
            Check(g_mods.size() == count, "a folder without mod.ini is no mod");
            WritePrivateProfileStringW(L"Mods", L"by-hand", L"1", MainIni().c_str());
            write(mods / L"by-hand" / L"mod.ini", "[Mod]\nId=by-hand\nName=By hand\nVersion=1\n");
            Click(ui::Mod + 1);
            const std::wstring chosen = ChosenId();
            NoticeMods();
            Check(!needs::Find(L"by-hand"), "a new folder may still be copying");
            write(mods / L"by-hand" / L"more.txt", "more");
            NoticeMods();
            Check(!needs::Find(L"by-hand"), "and is left alone while it grows");
            g_session.on = true;
            NoticeMods();
            g_session.on = false;
            Check(!needs::Find(L"by-hand"), "or while on a server");
            NoticeMods();
            Mod* hand = needs::Find(L"by-hand");
            Check(hand && !hand->enabled && !WantEnabled(*hand) && g_mods.size() == count + 1,
                  "then it shows up, switched off");
            Check(ChosenId() == chosen, "and the chosen mod stays chosen");
            NoticeMods();
            NoticeMods();
            Check(g_mods.size() == count + 1, "only once");
            fs::create_directories(away);
            write(away / L"mod.ini", "[Mod]\nId=linked\nName=Linked\nVersion=1\n");
            _wsystem((L"mklink /J \"" + (mods / L"linked").wstring() + L"\" \"" + away.wstring() + L"\" >nul").c_str());
            NoticeMods();
            NoticeMods();
            Mod* link = needs::Find(L"linked");
            Check(link && share::Scan(link->dir), "a link to a folder elsewhere works too");
            Check(addon::Recycle((mods / L"linked").wstring()) && fs::exists(away / L"mod.ini"),
                  "and removing it leaves that folder alone");
            g_mods.remove_if([](auto& x) { return x.id == L"by-hand" || x.id == L"linked"; });
            fs::remove_all(mods / L"by-hand");
            for (auto* x : {L"by-hand", L"linked"}) WritePrivateProfileStringW(L"Mods", x, nullptr, MainIni().c_str());
        }
        {
            const fs::path from = dl / L"m" / L"Pak", at = fs::path(g_root) / L"mods" / L"pak-mod";
            fs::create_directories(from / L"paks");
            write(from / L"mod.ini", "[Mod]\nId=pak-mod\nName=Pak mod\nVersion=1\nSide=both\n");
            write(from / L"paks" / L"b.pak", "one");
            write(from / L"paks" / L"b.ucas", "two");
            write(from / L"paks" / L"b_s1.ucas", "three");
            write(from / L"paks" / L"a_P.pak", "four");
            run(L"..\\paks.zip Pak", L"m");
            id.clear();
            bool dll = false, paks = false, none = false;
            addon::Inspect(dl / L"paks.zip", &dll, &paks);
            addon::Inspect(dl / L"good.zip", &none, &none);
            Check(paks && !dll && !none,
                  "a pak mod is told apart");
            Check(addon::Install(g_root, dl / L"paks.zip", id).empty() && id == L"pak-mod", "it installs by hand");
            ReadMod(id);
            Mod* pak = needs::Find(L"pak-mod");
            Check(pak && pak->paks.size() == 2 && pak->Guarded() && !pak->native && !pak->allowed, "not allowed yet");
            Check(!PackageOf(*pak, true), "and never sent to anybody");
            auto spot = [&] {
                int n = 0;
                for (auto& x : g_mods) {
                    if (&x == pak) break;
                    ++n;
                }
                return ui::ModCheck + n;
            };
            Apply(*pak, true);
            Check(g_mounts.empty() && !pak->enabled, "nothing is mounted without permission");
            net::Info with;
            with.build = std::to_string(kGameBuild);
            with.mods = {{"pak-mod", "Pak mod", "1", "", {}}};
            {
                const Plan q = Compare(with);
                Check(q.enable.empty() && q.fetch.empty() && q.core.size() == 1 && q.core[0].bad && !q.missing.empty(),
                      "a server can neither send it nor switch it on");
            }
            Click(spot());
            Check(g_ui.s.dialogTitle == L"PAK MOD" && g_mounts.empty(), "the player is asked");
            Click(ui::No);
            Check(!pak->allowed && g_mounts.empty(), "no means no");
            for (auto* f : {L"b_s1.ucas", L"b.ucas", L"a_P.pak"}) {
                AllowNative(*pak);
                Check(pak->allowed && Allowed(*pak), "allowed");
                write(at / L"paks" / f, "changed it");
                Check(!Allowed(*pak), "a change in any of its files asks again");
                pak->allowed = false;
            }
            write(at / L"paks" / L"extra.utoc", "x");
            Click(spot());
            Click(ui::Yes);
            Check(pak->enabled && pak->loaded && pak->mounted && g_mounts.size() == 2 &&
                      g_mounts[0].first.ends_with(L"/paks/a_P.pak") && g_mounts[1].second > g_mounts[0].second &&
                      g_mounts[0].first.find(L'\\') == std::wstring::npos,
                  "yes mounts them in order");
            Check(Compare(with).missing.empty(), "and servers with it are fine");
            Click(spot());
            Check(!pak->enabled && pak->mounted && g_ui.s.modStatus == L"Restart to apply", "off needs a restart");
            with.mods.clear();
            Check(!Compare(with).missing.empty(), "servers without it want that restart");
            pak->side = Mod::Host;
            Check(!Compare(with).missing.empty(), "even for one that only hosts use");
            pak->side = Mod::Client;
            with.open = true;
            Check(Compare(with).missing.empty(), "unless they allow client mods");
            Click(spot());
            Check(pak->enabled && g_mounts.size() == 2, "back on without mounting twice");
            {
                const HANDLE held = CreateFileW((at / L"paks" / L"b.pak").c_str(), GENERIC_READ, FILE_SHARE_READ,
                                                nullptr, OPEN_EXISTING, 0, nullptr);
                id.clear();
                Check(!addon::Install(g_root, dl / L"paks.zip", id).empty() && fs::exists(at / L"paks" / L"extra.utoc"),
                      "no update while the game holds the files");
                CloseHandle(held);
                Check(addon::Install(g_root, dl / L"paks.zip", id).empty() && !fs::exists(at / L"paks" / L"extra.utoc"),
                      "later it leaves no old paks behind");
            }
            SetEnabled(*pak, false);
            g_mods.remove_if([](auto& x) { return x.id == L"pak-mod"; });
            write(at / L"paks" / L"bad.pak", "x");
            ReadMod(L"pak-mod");
            pak = needs::Find(L"pak-mod");
            AllowNative(*pak);
            SetEnabled(*pak, true);
            Check(!pak->loaded && pak->error == L"Broken pak", "one that does not load says so");
            g_mods.remove_if([](auto& x) { return x.id == L"pak-mod"; });
            fs::remove_all(at);
            for (auto* s : {L"Mods", L"Native"}) WritePrivateProfileStringW(s, L"pak-mod", nullptr, MainIni().c_str());
        }
        {
            const auto real = fs::path(g_root) / L"mods" / L"source-maps" / L"mod.dll";
            const std::string nat =
                std::regex_replace(ini, std::regex("Version=1"), "Version=1\nSide=both\nNative=mod.dll");
            write(dl / L"m" / L"My Mod" / L"mod.ini", nat);
            fs::copy_file(real, dl / L"m" / L"My Mod" / L"mod.dll");
            run(L"..\\core.zip \"My Mod\"", L"m");
            fs::create_directories(dl / L"m" / L"My Mod" / L"sub");
            fs::rename(dl / L"m" / L"My Mod" / L"mod.dll", dl / L"m" / L"My Mod" / L"sub" / L"mod.dll");
            run(L"..\\deep.zip \"My Mod\"", L"m");
            fs::remove_all(dl / L"m" / L"My Mod" / L"sub");
            id.clear();
            bool dll = false, none = false;
            addon::Inspect(dl / L"core.zip", &dll);
            addon::Inspect(dl / L"good.zip", &none);
            Check(dll && !none,
                  "a core mod is told apart before it is installed");
            Check(!addon::Install(g_root, dl / L"deep.zip", id).empty(), "a DLL anywhere else is refused");
            Check(addon::Install(g_root, dl / L"core.zip", id).empty() && id == L"my-mod",
                  "a core mod installs by hand");
            ReadMod(id);
            auto cell = mine();
            const int at = int(std::distance(g_mods.begin(), cell));
            Check(cell->native && !cell->allowed, "and is not allowed yet");
            net::Info theirs;
            theirs.build = std::to_string(kGameBuild);
            theirs.mods = {{"my-mod", "My Mod", "1", "", {}}};
            {
                const Plan q = Compare(theirs);
                Check(q.enable.empty() && q.core.size() == 1 && q.core[0].bad && !q.missing.empty(),
                      "a server cannot switch it on");
                {
                    ApiShare(nullptr, "all.map.name", "kz_a");
                    Check(g_notesNew && ApiShared("all.map.name") == std::string("kz_a"), "a text for everybody");
                    g_session.on = true;
                    ApiShare(nullptr, "all.map.name", "kz_b");
                    Check(ApiShared("all.map.name") == std::string("kz_a"), "on a server only the host sets those");
                    g_session.on = false;
                    net::Info i;
                    i.notes = {{"all.x", "1"}};
                    TakeNotes(&i);
                    Check(!ApiShared("all.map.name") && ApiShared("all.x"), "the host's texts replace the old ones");
                    TakeNotes(nullptr);
                    Check(!ApiShared("all.x"), "and go when we leave");
                    g_notesNew = false;
                }
            }
            Apply(*cell, true);
            Check(!cell->loaded && !cell->enabled, "nor does anything else");
            Click(ui::ModCheck + at);
            Check(g_ui.s.dialogTitle == L"C++ MOD" && !cell->loaded, "the player is asked");
            Click(ui::No);
            Check(!cell->loaded && !cell->allowed, "no means no");
            Click(ui::ModCheck + at);
            Click(ui::Yes);
            Check(cell->allowed && cell->enabled && cell->loaded, "yes runs it");
            SetEnabled(*cell, false);
            {
                std::ofstream f(cell->dir + L"\\x.dll", std::ios::binary);
                f << "changed";
            }
            MoveFileExW((cell->dir + L"\\mod.dll").c_str(), (cell->dir + L"\\mod.old").c_str(), 0);
            MoveFileW((cell->dir + L"\\x.dll").c_str(), (cell->dir + L"\\mod.dll").c_str());
            Check(!Allowed(*cell), "a changed file has to be allowed again");
            g_mods.erase(cell);
            WritePrivateProfileStringW(L"Native", L"my-mod", nullptr, MainIni().c_str());
        }
        {
            Check(needs::Compare(L"1.10", L"1.9") > 0 && !needs::Compare(L"1.0", L"1") &&
                      needs::Compare(L"0.9.9", L"1") < 0 && needs::GoodVersion(L"1.2.3") &&
                      !needs::GoodVersion(L"1.x") && !needs::GoodVersion(L""),
                  "versions");
            {
                std::vector<Need> n;
                Check(needs::Read(L" a-lib >= 1.2 , other", n, true) && n.size() == 2 && n[0].id == L"a-lib" &&
                          n[0].least == L"1.2" && n[1].least.empty() && needs::Read(L"", n, true),
                      "requirements are read");
                for (auto* bad : {L"a >", L"a b", L"../x", L"a,,b", L"a >= x", L"A"})
                    Check(!needs::Read(bad, n, true), "or refused");
            }
            auto make = [&](const char* name, const std::string& more, const char* version = "1.0") {
                const fs::path d = fs::path(g_root) / "mods" / name;
                write((fs::create_directories(d), d / "mod.ini"),
                      std::string("[Mod]\nId=") + name + "\nName=" + name + "\nVersion=" + version + "\n" + more);
                ReadMod(fs::path(name).wstring());
                return needs::Find(fs::path(name).wstring());
            };
            Mod *app = make("a-app", "Requires=z-lib >= 1.2, m-mid\nAuthor=Mi\xc3\xb1o\n"),
                *mid = make("m-mid", "Requires=z-lib\n");
            auto rowOf = [&](Mod* m) {
                int n = 0;
                for (auto& x : g_mods) {
                    if (&x == m) break;
                    ++n;
                }
                return ui::ModCheck + n;
            };
            auto off = [&] {
                for (Mod* m : {needs::Find(L"a-app"), needs::Find(L"m-mid"), needs::Find(L"z-lib")})
                    if (m && m->enabled) SetEnabled(*m, false);
            };
            Check(app->author == L"Mi\u00f1o", "names keep their accents");
            Check(needs::Lacks(*app) == L"Needs z-lib 1.2" && needs::Lacks(*mid) == L"Needs z-lib",
                  "what is missing is named");
            Click(rowOf(app));
            Check(!app->enabled && !WantEnabled(*app), "without it a mod stays off");
            Mod* lib = make("z-lib", "", "1.1");
            Check(!needs::Lacks(*app).empty() && needs::Lacks(*mid).empty(), "too old a version does not do");
            lib->version = L"1.10";
            Click(rowOf(app));
            Check(app->enabled && mid->enabled && lib->enabled && WantEnabled(*lib), "what a mod needs comes with it");
            {
                std::vector<std::wstring> order;
                ApiMods(nullptr, &order, [](void* p, const wchar_t* id, const wchar_t*, bool) {
                    static_cast<std::vector<std::wstring>*>(p)->push_back(id);
                });
                auto at = [&](const wchar_t* id) { return std::find(order.begin(), order.end(), id) - order.begin(); };
                Check(at(L"z-lib") < at(L"m-mid") && at(L"m-mid") < at(L"a-app") && at(L"a-app") < int(order.size()),
                      "and loads first");
            }
            {
                const auto place = [&](Mod* m) { return rowOf(m) - ui::ModCheck; };
                const auto saved = [](const wchar_t* id) { return Num(Ini(MainIni(), L"Order", id), 0); };
                SortMods();
                Check(place(lib) < place(mid) && place(mid) < place(app), "the list shows the loading order");
                MoveMod(L"a-app", 0);
                Check(place(lib) < place(mid) && place(mid) < place(app) && g_ui.s.mod == place(app),
                      "a mod stays below those it needs, and stays selected");
                Mod* other = needs::Find(L"map-vote");
                MoveMod(L"map-vote", 0);
                Check(!place(other) && saved(L"map-vote") == 1, "a mod moves to the top");
                SortMods();
                Check(!place(other), "and is there again next time");
                MoveMod(L"map-vote", 9999);
                Check(place(other) == int(g_mods.size()) - 1, "or to the end");
                g_session.on = true;
                MoveMod(L"map-vote", 0);
                g_session.on = false;
                Check(place(other) == int(g_mods.size()) - 1, "on a server the order is the server's");
                page::drag::Mouse(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(300, 400));
                page::drag::Mouse(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(300, 500));
                Check(page::drag::g_now.down && page::drag::g_now.at - page::drag::g_now.from == 100, "a drag");
                page::drag::Mouse(WM_MOUSEMOVE, 0, MAKELPARAM(300, 510));
                Check(!page::drag::g_now.down && page::drag::g_now.up, "ends even if the button was let go elsewhere");
                page::drag::g_now = {};
                Check(page::drag::Target(2, 100, 5) == 3 && page::drag::Target(2, -39, 5) == 2 &&
                          page::drag::Target(2, -900, 5) == 0 && page::drag::Target(2, 900, 5) == 4,
                      "and lands on the nearest row");
                for (auto& mod : g_mods) {
                    mod.place = 1 << 30;
                    WritePrivateProfileStringW(L"Order", mod.id.c_str(), nullptr, MainIni().c_str());
                }
                SortMods();
            }
            Click(rowOf(lib));
            Check(!app->enabled && !mid->enabled && !lib->enabled && !WantEnabled(*app),
                  "what needs a mod goes with it");
            SetEnabled(*app, true);
            ApplyWanted();
            Check(!app->enabled, "one switched on by hand without the others does not run");
            for (Mod* mod : {lib, mid}) WritePrivateProfileStringW(L"Mods", mod->id.c_str(), L"1", MainIni().c_str());
            ApplyWanted();
            Check(app->enabled && mid->enabled && lib->enabled, "all of them do");
            Mod* foe = make("b-foe", "Conflicts=z-lib\n");
            Click(rowOf(foe));
            Check(g_ui.s.dialogTitle == L"CONFLICTING MODS" && g_ui.s.dialog.size() == 3 && !foe->enabled,
                  "a conflict is asked about");
            Click(ui::No);
            Check(!foe->enabled && app->enabled, "no changes nothing");
            Click(rowOf(foe));
            Click(ui::Yes);
            Check(foe->enabled && !app->enabled && !mid->enabled && !lib->enabled, "yes switches the others off");
            Click(rowOf(app));
            Check(g_ui.s.dialogTitle == L"CONFLICTING MODS" && g_ui.s.dialog == std::vector<std::wstring>{L"b-foe"},
                  "also when only the other one says so");
            Click(ui::Yes);
            Check(!foe->enabled && app->enabled, "and back");
            WritePrivateProfileStringW(L"Mods", L"b-foe", L"1", MainIni().c_str());
            ApplyWanted();
            Check(int(foe->enabled) + int(lib->enabled) == 1, "both switched on by hand: only one runs");
            SetEnabled(*foe, false);
            ApplyWanted();
            off();
            Mod *x = make("x-one", "Requires=x-two\n"), *y = make("x-two", "Requires=x-one\n");
            Click(rowOf(x));
            Check(x->enabled && y->enabled, "two that need each other");
            Click(rowOf(y));
            Check(!x->enabled && !y->enabled, "and off again");
            Mod* self = make("x-self", "Requires=z-lib, b-foe\n");
            Check(needs::Lacks(*self).find(L"conflicts with") != std::wstring::npos,
                  "needing two that conflict cannot work");
            Check(make("x-new", "Unchained=99.1\n")->error == L"Needs Unchained 99.1" &&
                      make("x-old", "Unchained=1.0\n")->error.empty() &&
                      make("x-odd", "Requires=??\n")->error == L"Invalid Requires",
                  "mods for a newer Unchained, and mistakes, say so");
            for (auto* name : {L"a-app", L"m-mid", L"z-lib", L"b-foe", L"x-one", L"x-two", L"x-self", L"x-new",
                               L"x-old", L"x-odd"}) {
                if (Mod* mod = needs::Find(name)) {
                    if (mod->enabled) SetEnabled(*mod, false);
                    const std::wstring wide = name;
                    g_mods.remove_if([&](auto& q) { return q.id == wide; });
                }
                fs::remove_all(fs::path(g_root) / L"mods" / name);
                WritePrivateProfileStringW(L"Mods", name, nullptr, MainIni().c_str());
            }
        }
        g_ui.s.mod = int(std::distance(g_mods.begin(), std::find_if(g_mods.begin(), g_mods.end(),
                                                                    [](auto& m) { return m.id == L"progression"; })));
        Click(ui::ModRemove);
        Check(g_ui.s.dialogTitle.empty(), "built-in mods stay");
        bool left = false;
        for (auto& f : fs::directory_iterator(g_root)) left |= f.path().filename().wstring().starts_with(L"tmp-");
        Check(!left, "no temporary files are left");
        g_ui.s.difficulty = 1;
        Click(ui::HostDifficulty);
        Check(Difficulty() == 2, "difficulty");
        for (int i = 0; i < 4; ++i) Click(ui::HostDifficulty);
        Check(Difficulty() == 1, "all five and around");
        {
            const std::wstring was = Ini(MainIni(), L"LocalServer", L"Map", kDefaultMap);
            const auto known = g_ui.maps;
            const auto state = g_ui.s;
            static menu::Level maps[2]{{menu::vt, L"/Game/Maps/A/A.A"}, {menu::vt, L"/Game/Maps/B/B_WP.B_WP"}};
            static void* list[2]{&maps[0], &maps[1]};
            menu::used = 0;
            char* const options = menu::Add(1 << 20, "W_Options_PrivateLobbies_New_C", nullptr);
            native::g_menu.options = options;
            menu::map = &maps[1];
            menu::level = 3;
            g_ui.s.isPublic = false;
            g_url.clear();
            native::Deploy();
            Check(g_url.starts_with("/Game/Maps/B/B_WP?listen?DifficultyOverride=3") && !g_host.running,
                  "DEPLOY opens the map and difficulty that were picked");
            At<void*>(options, off::LobbyMaps) = list;
            At<int>(options, off::LobbyMaps + 8) = 2;
            g_ui.maps = {{L"A", L"/Game/Maps/A/A"}};
            g_ui.s.map = 0;
            native::ChooseLast();
            Check(menu::map == &maps[1] && !native::g_menu.chosen, "a closed home screen is left alone");
            At<void*>(options, off::LobbyChoice) = list;
            native::ChooseLast();
            Check(menu::map == &maps[0] && native::g_menu.chosen, "and they start with the last map");
            {
                static std::string heard;
                Mod &one = g_mods.emplace_back(), &two = g_mods.emplace_back();
                one.id = one.name = L"m-one";
                two.id = two.name = L"m-two";
                one.enabled = one.loaded = two.enabled = two.loaded = true;
                two.event = [](int ev, intptr_t arg) {
                    if (ev == UC_FORWARD)
                        heard += std::string(reinterpret_cast<const UnchainedForward*>(arg)->name) + "=" +
                                 reinterpret_cast<const UnchainedForward*>(arg)->text + " ";
                    return false;
                };
                one.event = two.event;
                const UnchainedNative say = [](const char*, const char* t) { return *t == 'x' ? t : nullptr; };
                Check(!ApiHasNative(&two, "m-one.say") && !ApiCallNative(&two, "m-one.say", "x"), "no native at first");
                Check(ApiAddNative(&one, "m-one.say", say) && !ApiAddNative(&two, "m-one.say", say) &&
                          !ApiAddNative(&two, "m-one.say", nullptr) && !ApiAddNative(&one, "", say),
                      "one mod has it");
                Check(ApiHasNative(&two, "m-one.say") && ApiCallNative(&two, "m-one.say", "xy") == std::string("xy") &&
                          !ApiCallNative(&two, "m-one.say", "no"),
                      "others call it");
                ApiForward(&one, "m-one.went", "far");
                Check(heard == "m-one.went=far ", "the others hear a forward, once");
                Apply(one, false);
                Check(!ApiHasNative(&two, "m-one.say") && g_natives.count("m-one.say") == 0, "off with the mod");
                g_mods.remove_if([](auto& m) { return m.id.starts_with(L"m-"); });
            }
            native::g_menu = {};
            menu::used = 0;
            At<int>(g_fakeBase, off::ObjectCount) = 0;
            At<char**>(g_fakeBase, off::ObjectChunks) = nullptr;
            g_autoHost = false;
            g_ui.maps = known;
            g_ui.s = state;
            WritePrivateProfileStringW(L"LocalServer", L"Map", was.c_str(), MainIni().c_str());
            WritePrivateProfileStringW(L"LocalServer", L"Difficulty", L"1", MainIni().c_str());
        }
    }
    // opened, thrown back to a menu, opened again, then left alone once the player exists
    g_player = nullptr;
    g_autoHost = true;
    g_autoTries = 0;
    g_autoFirst = g_autoLast = 0;
    g_hosted = 0;
    Pump(4500);
    Check(g_hosted == 0, "automatic start waits for the game to settle");
    Pump(2500);
    Check(g_hosted == 1, "automatic start opens the map");
    static uint8_t slowWorld[0x40], menuWorld[0x40];
    At<uint64_t>(slowWorld, off::ObjectName) = 800000;
    At<uint64_t>(menuWorld, off::ObjectName) = g_titleName = 700000;
    g_world = slowWorld;
    Pump(15500);
    Check(g_hosted == 1, "a map that is slow to start is left alone");
    g_world = menuWorld;
    Pump(10800);
    Check(g_hosted == 2, "tries again if the game went back to its menu");
    static uint8_t seat[0x400];
    g_seat = seat;
    Check(!ApiWorld(), "a server without a character has no world at the title");
    Pump(600);
    Check(g_autoHost, "and has not started there");
    g_world = slowWorld;
    Check(ApiWorld() == seat, "in a map, whoever keeps it open stands for the world");
    static uint8_t host[off::ControllerBits + 1], intro[off::FlowDone + 1];
    Stub(off::PlayerFlow, (void*)+[](void*) -> void* { return intro; });
    SeatIsIn(host);
    Check(host[off::ControllerBits] == off::HasSpawned && intro[off::FlowDone] == 1,
          "and the match can end without a character for it");
    Pump(600);
    Check(g_autoHost, "a host who plays along is not in before the character is");
    g_dedicated = true;
    Pump(600);
    Check(!g_autoHost, "stops once the server is in");
    g_dedicated = false;
    g_seat = nullptr;
    g_autoHost = true;
    call();
    Pump(600);
    Check(!g_autoHost && ApiWorld() == g_player, "stops once the player is in");
    printf("core: %d failures\n", g_fail);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), g_fail != 0);
}
