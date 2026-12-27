#include "guard.h"
#include "version.h"
#include <windows.h>
#include "plugin_log.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <vector>

// Offsets for Proper Vehicle Damage 0.4. We compare the code at every hook
// address first, and leave any other version alone.
constexpr const char* kModName = "Proper Vehicle Damage.asi";
constexpr int kStolen = 6;
struct HookPoint { uint32_t offset; uint8_t start[13]; };
constexpr HookPoint kUpdateMesh = {0x68770, {0x53, 0x8B, 0xDC, 0x83, 0xEC, 0x08, 0x83, 0xE4, 0xF0, 0x83, 0xC4, 0x04, 0x55}};
constexpr HookPoint kSaveShape = {0x1DE60, {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x56, 0x8B, 0xF1, 0x8D, 0x45, 0xFF, 0x57}};
constexpr HookPoint kRestoreShape = {0x1B630, {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x56, 0x57, 0x8B, 0x7D, 0x08, 0x8B, 0xF1}};
constexpr uint32_t kCarFrame = 0x724;
constexpr uint32_t kFrameRest = 0x24, kFrameCentre = 0x48, kFrameCap = 0x29C, kFrameNow = 0x2CC, kFrameLinks = 0x2F0;
constexpr uint32_t kCarSaved = 0x760, kSavedLengths = 0x00, kSavedIntact = 0x0C, kSavedNodes = 0x24, kSavedFilled = 0x3C;

static Limits g_limits;
static bool g_enabled = true, g_log = true;
static char g_ini[MAX_PATH], g_logPath[MAX_PATH];
static HMODULE g_mod;

static void logLine(const char* format, ...)
{
    if (!g_log) return;
    va_list args;
    va_start(args, format);
    plugin_log_v(g_logPath, format, args);
    va_end(args);
}

template <class T> struct Span { T* begin; T* end; int size() const { return int(end - begin); } };
template <class T> static Span<T> span(uint8_t* frame, uint32_t offset)
{
    return *reinterpret_cast<Span<T>*>(frame + offset);
}

// The last dent we logged for a car, so that we log a car again only when its
// dents grow.
struct Logged { void* frame; float dent; };
static Logged g_logged[16];
static int g_nextLogged;

static Logged& loggedFor(void* frame)
{
    for (Logged& l : g_logged) if (l.frame == frame) return l;
    Logged& l = g_logged[g_nextLogged++ % 16];
    l = {frame, 0};
    return l;
}

static int modelOf(uint8_t* car)
{
    uint8_t* vehicle = *reinterpret_cast<uint8_t**>(car);
    return vehicle ? *reinterpret_cast<uint16_t*>(vehicle + 0x22) : -1;
}

extern "C" void __cdecl guardCar(uint8_t* car)
{
    if (!car) return;
    uint8_t* frame = *reinterpret_cast<uint8_t**>(car + kCarFrame);
    if (!frame) return;
    auto rest = span<RestNode>(frame, kFrameRest);
    auto now = span<Node>(frame, kFrameNow);
    auto cap = span<float>(frame, kFrameCap);
    auto centre = span<uint8_t>(frame, kFrameCentre);
    const int count = rest.size();
    if (count <= 0 || count > 4096 || now.size() != count || cap.size() != count || centre.size() < count) return;

    const GuardResult r = limitFrame(now.begin, rest.begin, cap.begin, centre.begin, count, g_limits);
    if (!g_log) return;
    Logged& last = loggedFor(frame);
    if (r.largestDent < last.dent - 0.1f) last.dent = r.largestDent;
    const bool stopped = r.broken || r.worst > 0.05f;
    if (r.largestDent < last.dent + 0.1f && !r.broken) return;
    last.dent = r.largestDent;

    float left = 0, right = 0;
    for (int i = 0; i < count; i++) {
        if (rest.begin[i].x < left) left = rest.begin[i].x;
        if (rest.begin[i].x > right) right = rest.begin[i].x;
    }
    logLine("model %d: %s, dent %.2f m, narrowest side %.0f%%, moved back %d points (up to %.2f m), broken points %d, undamaged sides %.2f and %.2f",
            modelOf(car), stopped ? "LIMITED" : "ok", r.largestDent, r.width * 100, r.moved, r.worst, r.broken, left, right);
}

extern "C" void* g_original = nullptr;

// Keep every register, because the compiler of the mod can rely on registers
// that this function normally leaves unchanged.
extern "C" __attribute__((naked)) void hookUpdateMesh()
{
    __asm__(
        "pushal\n"
        "pushfl\n"
        "movl %esp, %ebp\n"
        "movl 40(%ebp), %eax\n"
        "subl $144, %esp\n"
        "andl $-16, %esp\n"
        "movaps %xmm0, 16(%esp)\n movaps %xmm1, 32(%esp)\n movaps %xmm2, 48(%esp)\n movaps %xmm3, 64(%esp)\n"
        "movaps %xmm4, 80(%esp)\n movaps %xmm5, 96(%esp)\n movaps %xmm6, 112(%esp)\n movaps %xmm7, 128(%esp)\n"
        "movl %eax, (%esp)\n"
        "call _guardCar\n"
        "movaps 16(%esp), %xmm0\n movaps 32(%esp), %xmm1\n movaps 48(%esp), %xmm2\n movaps 64(%esp), %xmm3\n"
        "movaps 80(%esp), %xmm4\n movaps 96(%esp), %xmm5\n movaps 112(%esp), %xmm6\n movaps 128(%esp), %xmm7\n"
        "movl %ebp, %esp\n"
        "popfl\n"
        "popal\n"
        "jmp *_g_original\n");
}

// The shape of each frame at the time it was saved, by the address of the
// saved shape. In the mod, only the dented positions are saved.
static std::unordered_map<uint8_t*, FrameShape> g_shapes;

using ShapeFunction = void(__thiscall*)(uint8_t* frame, uint8_t* saved);
static ShapeFunction g_saveShape, g_restoreShape;

static void remember(uint8_t* frame, uint8_t* saved)
{
    auto rest = span<RestNode>(frame, kFrameRest);
    auto links = span<Link>(frame, kFrameLinks);
    FrameShape& shape = g_shapes[saved];
    shape.rest.assign(rest.begin, rest.end);
    shape.links.assign(links.begin, links.end);
}

static void __fastcall hookSaveShape(uint8_t* frame, void*, uint8_t* saved)
{
    g_saveShape(frame, saved);
    remember(frame, saved);
}

static void __fastcall hookRestoreShape(uint8_t* frame, void*, uint8_t* saved)
{
    const auto found = g_shapes.find(saved);
    auto rest = span<RestNode>(frame, kFrameRest);
    auto links = span<Link>(frame, kFrameLinks);
    auto nodes = span<Node>(saved, kSavedNodes);
    auto lengths = span<float>(saved, kSavedLengths);
    auto intact = span<uint8_t>(saved, kSavedIntact);
    const bool corrected = saved[kSavedFilled] && found != g_shapes.end() && rest.size() == nodes.size() &&
                           int(found->second.rest.size()) == nodes.size() &&
                           links.size() == lengths.size() && links.size() == intact.size();
    if (corrected) {
        moveLinksToNewShape(lengths.begin, intact.begin, links.begin, links.size(), found->second);
        const float difference = moveToNewShape(nodes.begin, found->second.rest, rest.begin);
        if (difference > 0.05f)
            logLine("model %d: kept only the dents of a saved shape, because the undamaged shape differs by up to %.2f m (for example, a door was open)",
                    modelOf(saved - kCarSaved), difference);
    }
    g_restoreShape(frame, saved);
    if (corrected) remember(frame, saved);
}

static void writeJump(uint8_t* at, const void* to)
{
    at[0] = 0xE9;
    const int32_t distance = int32_t(reinterpret_cast<const uint8_t*>(to) - (at + 5));
    memcpy(at + 1, &distance, 4);
}

static bool matches(const HookPoint& point)
{
    const uint8_t* target = reinterpret_cast<uint8_t*>(g_mod) + point.offset;
    MEMORY_BASIC_INFORMATION info;
    return VirtualQuery(target, &info, sizeof info) && info.AllocationBase == g_mod &&
           memcmp(target, point.start, sizeof point.start) == 0;
}

// Put a jump to `replacement` at the hook point. Store the way to call the
// original function in `original` before the jump is active.
template <class T> static bool hook(const HookPoint& point, const void* replacement, T& original)
{
    uint8_t* target = reinterpret_cast<uint8_t*>(g_mod) + point.offset;
    auto* start = static_cast<uint8_t*>(VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    DWORD old;
    if (!start || !VirtualProtect(target, kStolen, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(start, target, kStolen);
    writeJump(start + kStolen, target + kStolen);
    original = reinterpret_cast<T>(start);
    writeJump(target, replacement);
    target[5] = 0x90;
    VirtualProtect(target, kStolen, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, kStolen);
    return true;
}

static bool attach()
{
    g_mod = GetModuleHandleA(kModName);
    if (!g_mod) return false;
    if (!matches(kUpdateMesh) || !matches(kSaveShape) || !matches(kRestoreShape)) {
        logLine("this is not Proper Vehicle Damage 0.4, so the guard is off");
        return true;
    }
    const bool limits = hook(kUpdateMesh, reinterpret_cast<void*>(&hookUpdateMesh), g_original);
    const bool shapes = hook(kSaveShape, reinterpret_cast<void*>(&hookSaveShape), g_saveShape) &&
                        hook(kRestoreShape, reinterpret_cast<void*>(&hookRestoreShape), g_restoreShape);
    logLine("size limits %s: width at least %.0f%%, length %.0f%%, height %.0f%%", limits ? "on" : "FAILED",
            g_limits.minWidth * 100, g_limits.minLength * 100, g_limits.minHeight * 100);
    logLine("saved shape correction %s", shapes ? "on" : "FAILED");
    return true;
}

// Mod Loader can load the mod after this plugin.
static DWORD WINAPI waitForMod(void*)
{
    for (int i = 0; i < 1200; i++) {
        if (attach()) return 0;
        Sleep(100);
    }
    logLine("Proper Vehicle Damage is not loaded, so the guard is off");
    return 0;
}

static float percent(const char* key, int normal, int low, int high)
{
    int v = GetPrivateProfileIntA("Guard", key, normal, g_ini);
    return (v < low ? low : v > high ? high : v) / 100.0f;
}

static void readLimits()
{
    g_limits.minWidth = percent("MinWidth", 75, 30, 100);
    g_limits.minLength = percent("MinLength", 70, 30, 100);
    g_limits.minHeight = percent("MinHeight", 75, 30, 100);
}

/* The App Recipes page in the SleekConfig menu calls this after it writes to our ini. */
extern "C" __declspec(dllexport) void AppRecipes_ReadSettings()
{
    readLimits();
}

BOOL APIENTRY DllMain(HMODULE self, DWORD reason, LPVOID)
{
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    GetModuleFileNameA(self, g_ini, MAX_PATH);
    char* dot = strrchr(g_ini, '.');
    if (!dot) return TRUE;
    strcpy(g_logPath, g_ini);
    strcpy(g_logPath + (dot - g_ini), ".log");
    strcpy(dot, ".ini");

    g_enabled = GetPrivateProfileIntA("Guard", "Enabled", 1, g_ini) != 0;
    g_log = GetPrivateProfileIntA("Guard", "EnableLog", 1, g_ini) != 0;
    readLimits();
    if (!g_enabled) return TRUE;
    if (FILE* f = fopen(g_logPath, "w")) fclose(f);
    logLine("Deformation Guard " GUARD_VERSION);
    if (attach()) return TRUE;
    if (HANDLE thread = CreateThread(nullptr, 0, waitForMod, nullptr, 0, nullptr)) CloseHandle(thread);
    return TRUE;
}
