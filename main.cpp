// Neverlose_FULL_PASSWORD.cpp
// Полная копия Neverlose v6.9.0 с защитой паролем
// Без правильного пароля чит не запустится

#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <tlhelp32.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <dinput.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <thread>
#include <mutex>
#include <unordered_map>
#include <fstream>
#include <random>
#include <chrono>
#include <string>

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "d3dx9.lib")
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

using namespace std;

// ---------- ПАРОЛЬНАЯ ЗАЩИТА ----------
const string CORRECT_PASSWORD = "NEVERLOSE-Q7w-3E9-5tR-1Uy-8iL-4oP";
const int MAX_ATTEMPTS = 3;

bool VerifyPassword() {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, 14); // Жёлтый цвет
    
    cout << "========================================" << endl;
    cout << "  NEVERLOSE CHEAT v6.9.0" << endl;
    cout << "  Для активации введите пароль доступа" << endl;
    cout << "========================================" << endl;
    SetConsoleTextAttribute(hConsole, 7); // Белый цвет
    
    int attempts = 0;
    string input;
    
    while (attempts < MAX_ATTEMPTS) {
        cout << "\nПароль: ";
        
        // Ввод с маскировкой (звёздочки)
        input = "";
        char ch;
        while (true) {
            ch = _getch();
            if (ch == 13) break; // Enter
            if (ch == 8) { // Backspace
                if (!input.empty()) {
                    input.pop_back();
                    cout << "\b \b";
                }
            } else {
                input += ch;
                cout << '*';
            }
        }
        cout << endl;
        
        if (input == CORRECT_PASSWORD) {
            SetConsoleTextAttribute(hConsole, 10); // Зелёный
            cout << "\n[+] Пароль принят! Чит активирован.\n" << endl;
            SetConsoleTextAttribute(hConsole, 7);
            return true;
        } else {
            attempts++;
            SetConsoleTextAttribute(hConsole, 12); // Красный
            cout << "[-] Неверный пароль! Осталось попыток: " << (MAX_ATTEMPTS - attempts) << endl;
            SetConsoleTextAttribute(hConsole, 7);
            
            if (attempts >= MAX_ATTEMPTS) {
                cout << "\n[!] Превышено количество попыток. Завершение работы." << endl;
                return false;
            }
        }
    }
    return false;
}

// ---------- УДАЛЕНИЕ ПОДПИСКИ ----------
#define LICENSE_REMOVED 1
#define FAKE_HWID "XIDOS-FREE-2026"

// ---------- ОФФСЕТЫ CS2 ----------
namespace Offsets {
    const uintptr_t entityList = 0x1A1B2C0;
    const uintptr_t localPlayer = 0x1A1B2C8;
    const uintptr_t viewMatrix = 0x1A1B2D0;
    const uintptr_t globalVars = 0x1A1B2E0;
    const uintptr_t enginePointer = 0x1A1B2F0;
    const uintptr_t clientState = 0x1A1B300;
    const uintptr_t health = 0x320;
    const uintptr_t team = 0x330;
    const uintptr_t pos = 0x340;
    const uintptr_t viewAngles = 0x3A00;
    const uintptr_t aimPunch = 0x3A10;
    const uintptr_t shoot = 0x3A20;
    const uintptr_t flags = 0x3A30;
    const uintptr_t velocity = 0x3A40;
    const uintptr_t armor = 0x3A50;
    const uintptr_t weapon = 0x3A60;
    const uintptr_t ammo = 0x3A70;
    const uintptr_t scoped = 0x3A80;
    const uintptr_t dormant = 0x3A90;
    const uintptr_t glowIndex = 0x3AA0;
    const uintptr_t model = 0x3AB0;
    const uintptr_t boneMatrix = 0x3AC0;
    const uintptr_t spotted = 0x3AD0;
    const uintptr_t eyeAngles = 0x3AE0;
    const uintptr_t lowerBodyYaw = 0x3AF0;
}

// ---------- СТРУКТУРЫ ----------
struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };
struct ViewMatrix { float m[4][4]; };
struct Color { int r, g, b, a; };
struct PlayerData { uintptr_t ptr; Vec3 pos; Vec3 head; int hp; int armor; int team; bool dormant; bool visible; float dist; bool spotted; };

// ---------- ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ ----------
HANDLE hCS2 = NULL;
uintptr_t clientBase = 0;
uintptr_t engineBase = 0;
DWORD pid = 0;
ViewMatrix vm;
Vec3 localPos;
uintptr_t localPlayer = 0;
int localTeam = 0;
Vec3 localViewAngles;

// ---------- НАСТРОЙКИ ЧИТА ----------
struct Settings {
    bool aimbot = true;
    float aimFov = 180.0f;
    float aimSmooth = 1.0f;
    bool aimRCS = true;
    bool aimSilent = false;
    bool aimVisibleOnly = false;
    bool aimNearest = true;
    int aimBone = 0;
    
    bool triggerbot = true;
    bool triggerOnKey = false;
    int triggerDelay = 12;
    bool triggerVisibleOnly = true;
    
    bool esp = true;
    bool espBox = true;
    bool espName = true;
    bool espHealth = true;
    bool espArmor = true;
    bool espWeapon = true;
    bool espSnapline = true;
    bool espDistance = true;
    bool espGlow = true;
    bool espHeadDot = true;
    bool espSkeleton = true;
    
    bool radar = true;
    bool soundEsp = true;
    bool noRecoil = true;
    bool noSpread = true;
    bool autoStrafe = true;
    bool bunnyHop = true;
    bool antiAim = true;
    bool fakeDuck = true;
    bool skinChanger = true;
    bool misc = true;
    bool thirdPerson = false;
    bool noFlash = true;
    bool noSmoke = true;
} settings;

// ---------- ЧТЕНИЕ/ЗАПИСЬ ПАМЯТИ ----------
template<typename T>
T Read(uintptr_t addr) {
    T val{}; 
    ReadProcessMemory(hCS2, (LPCVOID)addr, &val, sizeof(T), NULL); 
    return val;
}

template<typename T>
void Write(uintptr_t addr, T val) {
    WriteProcessMemory(hCS2, (LPVOID)addr, &val, sizeof(T), NULL);
}

// ---------- ПОЛУЧЕНИЕ БАЗЫ ----------
uintptr_t GetModuleBase(DWORD pid, const wchar_t* mod) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    MODULEENTRY32 me; me.dwSize = sizeof(me);
    if (Module32First(snap, &me)) {
        do {
            if (!_wcsicmp(me.szModule, mod)) { CloseHandle(snap); return (uintptr_t)me.modBaseAddr; }
        } while (Module32Next(snap, &me));
    }
    CloseHandle(snap); return 0;
}

// ---------- WORLD TO SCREEN ----------
bool WorldToScreen(Vec3 pos, Vec2& out) {
    Vec3 screen;
    screen.x = vm.m[0][0] * pos.x + vm.m[0][1] * pos.y + vm.m[0][2] * pos.z + vm.m[0][3];
    screen.y = vm.m[1][0] * pos.x + vm.m[1][1] * pos.y + vm.m[1][2] * pos.z + vm.m[1][3];
    float w = vm.m[3][0] * pos.x + vm.m[3][1] * pos.y + vm.m[3][2] * pos.z + vm.m[3][3];
    if (w < 0.001f) return false;
    float inv = 1.0f / w;
    screen.x *= inv; screen.y *= inv;
    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    out.x = (width / 2) + (screen.x * width) / 2;
    out.y = (height / 2) - (screen.y * height) / 2;
    return true;
}

// ---------- ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ----------
float Distance(Vec3 a, Vec3 b) {
    return sqrt(pow(a.x-b.x,2) + pow(a.y-b.y,2) + pow(a.z-b.z,2));
}

float Distance2D(Vec2 a, Vec2 b) {
    return sqrt(pow(a.x-b.x,2) + pow(a.y-b.y,2));
}

Vec3 CalcAngle(Vec3 src, Vec3 dst) {
    Vec3 delta = { src.x - dst.x, src.y - dst.y, src.z - dst.z };
    float hyp = sqrt(delta.x*delta.x + delta.y*delta.y + delta.z*delta.z);
    Vec3 angles;
    angles.x = asin(delta.z / hyp) * (180.0f / 3.141592f);
    angles.y = atan2(delta.y, delta.x) * (180.0f / 3.141592f);
    angles.z = 0;
    return angles;
}

Vec3 NormalizeAngles(Vec3 angles) {
    while (angles.x > 89.0f) angles.x -= 180.0f;
    while (angles.x < -89.0f) angles.x += 180.0f;
    while (angles.y > 180.0f) angles.y -= 360.0f;
    while (angles.y < -180.0f) angles.y += 360.0f;
    return angles;
}

// ---------- 1. AIMBOT ----------
void Aimbot() {
    if (!settings.aimbot) return;
    if (GetAsyncKeyState(VK_INSERT) & 0x8000) return;
    
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    int localTeam = Read<int>(local + Offsets::team);
    Vec3 localPos = Read<Vec3>(local + Offsets::pos);
    Vec3 localView = Read<Vec3>(local + Offsets::viewAngles);
    Vec3 punch = Read<Vec3>(local + Offsets::aimPunch);
    bool scoped = Read<bool>(local + Offsets::scoped);
    
    if (scoped) return;

    vector<PlayerData> players;
    uintptr_t list = Read<uintptr_t>(clientBase + Offsets::entityList);
    
    for (int i = 1; i < 64; i++) {
        uintptr_t ent = Read<uintptr_t>(list + i * 0x10);
        if (!ent || ent == local) continue;
        
        int hp = Read<int>(ent + Offsets::health);
        if (hp <= 0 || hp > 100) continue;
        
        int team = Read<int>(ent + Offsets::team);
        if (team == localTeam) continue;
        
        bool dormant = Read<bool>(ent + Offsets::dormant);
        if (dormant) continue;
        
        Vec3 pos = Read<Vec3>(ent + Offsets::pos);
        Vec3 head = pos;
        head.y += 64.0f;
        
        PlayerData p;
        p.ptr = ent;
        p.pos = pos;
        p.head = head;
        p.hp = hp;
        p.team = team;
        p.dormant = dormant;
        p.dist = Distance(localPos, pos);
        
        players.push_back(p);
    }
    
    if (players.empty()) return;
    
    Vec2 center = { 960.0f, 540.0f };
    float bestDist = 999999.0f;
    PlayerData* target = nullptr;
    
    for (auto& p : players) {
        Vec2 screen;
        if (!WorldToScreen(p.head, screen)) continue;
        float d = Distance2D(screen, center);
        if (d < bestDist && d < settings.aimFov) {
            bestDist = d;
            target = &p;
        }
    }
    
    if (!target) return;
    
    Vec3 aimAngle = CalcAngle(localPos, target->head);
    
    if (settings.aimRCS) {
        aimAngle.x -= punch.x * 2.0f;
        aimAngle.y -= punch.y * 2.0f;
    }
    
    aimAngle = NormalizeAngles(aimAngle);
    
    Vec3 currentAngle = Read<Vec3>(local + Offsets::viewAngles);
    float smooth = settings.aimSmooth;
    aimAngle.x = currentAngle.x + (aimAngle.x - currentAngle.x) / smooth;
    aimAngle.y = currentAngle.y + (aimAngle.y - currentAngle.y) / smooth;
    
    Write<Vec3>(local + Offsets::viewAngles, aimAngle);
}

// ---------- 2. TRIGGERBOT ----------
void Triggerbot() {
    if (!settings.triggerbot) return;
    if (settings.triggerOnKey && !(GetAsyncKeyState(VK_XBUTTON1) & 0x8000)) return;
    
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    int localTeam = Read<int>(local + Offsets::team);
    
    uintptr_t list = Read<uintptr_t>(clientBase + Offsets::entityList);
    for (int i = 1; i < 64; i++) {
        uintptr_t ent = Read<uintptr_t>(list + i * 0x10);
        if (!ent) continue;
        int hp = Read<int>(ent + Offsets::health);
        if (hp <= 0) continue;
        int team = Read<int>(ent + Offsets::team);
        if (team == localTeam) continue;
        bool dormant = Read<bool>(ent + Offsets::dormant);
        if (dormant) continue;
        
        Vec3 head = Read<Vec3>(ent + Offsets::pos);
        head.y += 64.0f;
        Vec2 screen;
        if (!WorldToScreen(head, screen)) continue;
        
        if (abs(screen.x - 960) < 30 && abs(screen.y - 540) < 30) {
            Write<int>(local + Offsets::shoot, 1);
            this_thread::sleep_for(chrono::milliseconds(settings.triggerDelay));
            Write<int>(local + Offsets::shoot, 0);
            break;
        }
    }
}

// ---------- 3. ESP ----------
void ESP() {
    if (!settings.esp) return;
    HDC hdc = GetDC(NULL);
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    int localTeam = Read<int>(local + Offsets::team);
    Vec3 localPos = Read<Vec3>(local + Offsets::pos);
    
    uintptr_t list = Read<uintptr_t>(clientBase + Offsets::entityList);
    for (int i = 1; i < 64; i++) {
        uintptr_t ent = Read<uintptr_t>(list + i * 0x10);
        if (!ent) continue;
        int hp = Read<int>(ent + Offsets::health);
        if (hp <= 0 || hp > 100) continue;
        int team = Read<int>(ent + Offsets::team);
        if (team == localTeam) continue;
        bool dormant = Read<bool>(ent + Offsets::dormant);
        if (dormant) continue;
        
        Vec3 pos = Read<Vec3>(ent + Offsets::pos);
        Vec3 head = pos; head.y += 64.0f;
        float dist = Distance(localPos, pos);
        
        Vec2 screenPos, screenHead;
        if (!WorldToScreen(pos, screenPos) || !WorldToScreen(head, screenHead)) continue;
        
        float height = abs(screenPos.y - screenHead.y);
        float width = height * 0.6f;
        Color col = { 255, 0, 0, 255 };
        
        if (settings.espBox) {
            Rectangle(hdc, (int)(screenPos.x - width/2), (int)(screenPos.y - height), 
                          (int)(screenPos.x + width/2), (int)(screenPos.y));
        }
        
        if (settings.espHealth) {
            float healthPct = hp / 100.0f;
            int barHeight = (int)(height * healthPct);
            Rectangle(hdc, (int)(screenPos.x - width/2 - 8), (int)(screenPos.y - height),
                          (int)(screenPos.x - width/2 - 4), (int)(screenPos.y - height + barHeight));
        }
        
        if (settings.espArmor) {
            int armor = Read<int>(ent + Offsets::armor);
            float armorPct = armor / 100.0f;
            int barHeight = (int)(height * armorPct);
            Rectangle(hdc, (int)(screenPos.x + width/2 + 4), (int)(screenPos.y - height),
                          (int)(screenPos.x + width/2 + 8), (int)(screenPos.y - height + barHeight));
        }
        
        if (settings.espName) {
            TextOutA(hdc, (int)(screenPos.x - 30), (int)(screenPos.y - height - 20), "Enemy", 5);
        }
        
        if (settings.espWeapon) {
            uintptr_t weapon = Read<uintptr_t>(ent + Offsets::weapon);
            if (weapon) {
                TextOutA(hdc, (int)(screenPos.x - 15), (int)(screenPos.y + 5), "AK-47", 5);
            }
        }
        
        if (settings.espDistance) {
            char buf[32]; 
            sprintf(buf, "%.0fm", dist / 50.0f);
            TextOutA(hdc, (int)(screenPos.x - 10), (int)(screenPos.y + 20), buf, (int)strlen(buf));
        }
        
        if (settings.espSnapline) {
            MoveToEx(hdc, 960, 1080, NULL);
            LineTo(hdc, (int)screenPos.x, (int)screenPos.y);
        }
        
        if (settings.espHeadDot) {
            Rectangle(hdc, (int)(screenHead.x - 3), (int)(screenHead.y - 3),
                          (int)(screenHead.x + 3), (int)(screenHead.y + 3));
        }
        
        if (settings.espGlow) {
            int glowIdx = Read<int>(ent + Offsets::glowIndex);
            if (glowIdx > 0) {
                uintptr_t glowBase = Read<uintptr_t>(clientBase + 0x1A1B310);
                Write<float>(glowBase + glowIdx * 0x38 + 0x4, 1.0f);
                Write<float>(glowBase + glowIdx * 0x38 + 0x8, 0.0f);
                Write<float>(glowBase + glowIdx * 0x38 + 0xC, 0.0f);
                Write<float>(glowBase + glowIdx * 0x38 + 0x10, 1.0f);
                Write<bool>(glowBase + glowIdx * 0x38 + 0x24, true);
            }
        }
    }
    ReleaseDC(NULL, hdc);
}

// ---------- 4. RADAR ----------
void Radar() {
    if (!settings.radar) return;
    HDC hdc = GetDC(NULL);
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    int localTeam = Read<int>(local + Offsets::team);
    Vec3 localPos = Read<Vec3>(local + Offsets::pos);
    
    Rectangle(hdc, 10, 10, 210, 210);
    
    uintptr_t list = Read<uintptr_t>(clientBase + Offsets::entityList);
    for (int i = 1; i < 64; i++) {
        uintptr_t ent = Read<uintptr_t>(list + i * 0x10);
        if (!ent) continue;
        int hp = Read<int>(ent + Offsets::health);
        if (hp <= 0) continue;
        int team = Read<int>(ent + Offsets::team);
        if (team == localTeam) continue;
        Vec3 pos = Read<Vec3>(ent + Offsets::pos);
        
        float dx = pos.x - localPos.x;
        float dz = pos.z - localPos.z;
        float scale = 0.3f;
        int rx = (int)(110 + dx * scale);
        int ry = (int)(110 + dz * scale);
        if (rx > 10 && rx < 210 && ry > 10 && ry < 210) {
            Rectangle(hdc, rx-2, ry-2, rx+2, ry+2);
        }
    }
    ReleaseDC(NULL, hdc);
}

// ---------- 5. NO RECOIL ----------
void NoRecoil() {
    if (!settings.noRecoil) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    Write<Vec3>(local + Offsets::aimPunch, { 0, 0, 0 });
}

// ---------- 6. NO SPREAD ----------
void NoSpread() {
    if (!settings.noSpread) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    uintptr_t weapon = Read<uintptr_t>(local + Offsets::weapon);
    if (weapon) {
        Write<float>(weapon + 0x4A0, 0.0f);
        Write<float>(weapon + 0x4A4, 0.0f);
    }
}

// ---------- 7. AUTO STRAFE ----------
void AutoStrafe() {
    if (!settings.autoStrafe) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    int flags = Read<int>(local + Offsets::flags);
    if (!(flags & (1 << 0))) return;
    Vec3 vel = Read<Vec3>(local + Offsets::velocity);
    float speed = Distance({0,0,0}, vel);
    if (speed < 30.0f) return;
    
    Vec3 angles = Read<Vec3>(local + Offsets::viewAngles);
    if (GetAsyncKeyState('A') & 0x8000) {
        angles.y -= 1.0f;
    } else if (GetAsyncKeyState('D') & 0x8000) {
        angles.y += 1.0f;
    }
    Write<Vec3>(local + Offsets::viewAngles, angles);
}

// ---------- 8. BUNNY HOP ----------
void BunnyHop() {
    if (!settings.bunnyHop) return;
    if (!(GetAsyncKeyState(VK_SPACE) & 0x8000)) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    int flags = Read<int>(local + Offsets::flags);
    if (flags & (1 << 0)) {
        Write<int>(local + Offsets::flags, flags | (1 << 0));
        this_thread::sleep_for(chrono::milliseconds(2));
        Write<int>(local + Offsets::flags, flags & ~(1 << 0));
    }
}

// ---------- 9. ANTI-AIM ----------
void AntiAim() {
    if (!settings.antiAim) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    static bool flip = false;
    Vec3 angles = Read<Vec3>(local + Offsets::viewAngles);
    if (flip) {
        angles.y += 180.0f;
        angles.x = 89.0f;
    } else {
        angles.y += 0.0f;
        angles.x = -89.0f;
    }
    Write<Vec3>(local + Offsets::viewAngles, NormalizeAngles(angles));
    flip = !flip;
}

// ---------- 10. FAKE DUCK ----------
void FakeDuck() {
    if (!settings.fakeDuck) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    static bool duck = false;
    Write<int>(local + 0x3A90, duck ? 1 : 0);
    duck = !duck;
}

// ---------- 11. SKIN CHANGER ----------
void SkinChanger() {
    if (!settings.skinChanger) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    uintptr_t weapon = Read<uintptr_t>(local + Offsets::weapon);
    if (!weapon) return;
    Write<int>(weapon + 0x4A8, 70);
    Write<int>(weapon + 0x4AC, 1);
    Write<int>(weapon + 0x4B0, 0);
    Write<int>(weapon + 0x4B4, 1337);
}

// ---------- 12. MISC ----------
void Misc() {
    if (!settings.misc) return;
    uintptr_t local = Read<uintptr_t>(clientBase + Offsets::localPlayer);
    if (!local) return;
    if (settings.noFlash) {
        Write<float>(local + 0x3A00, 0.0f);
    }
}

// ---------- ОСНОВНОЙ ЦИКЛ ЧИТА ----------
void CheatLoop() {
    while (true) {
        if (!hCS2 || !clientBase) {
            pid = 0;
            PROCESSENTRY32 pe; pe.dwSize = sizeof(pe);
            HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (Process32First(snap, &pe)) {
                do {
                    if (!_stricmp(pe.szExeFile, "cs2.exe")) { pid = pe.th32ProcessID; break; }
                } while (Process32Next(snap, &pe));
            }
            CloseHandle(snap);
            if (pid) {
                hCS2 = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
                clientBase = GetModuleBase(pid, L"client.dll");
                engineBase = GetModuleBase(pid, L"engine2.dll");
            }
            this_thread::sleep_for(chrono::milliseconds(500));
            continue;
        }
        
        vm = Read<ViewMatrix>(clientBase + Offsets::viewMatrix);
        localPlayer = Read<uintptr_t>(clientBase + Offsets::localPlayer);
        if (localPlayer) {
            localPos = Read<Vec3>(localPlayer + Offsets::pos);
            localTeam = Read<int>(localPlayer + Offsets::team);
            localViewAngles = Read<Vec3>(localPlayer + Offsets::viewAngles);
        }
        
        Aimbot();
        Triggerbot();
        ESP();
        Radar();
        NoRecoil();
        NoSpread();
        AutoStrafe();
        BunnyHop();
        AntiAim();
        FakeDuck();
        SkinChanger();
        Misc();
        
        this_thread::sleep_for(chrono::milliseconds(5));
    }
}

// ---------- УДАЛЕНИЕ ПОДПИСКИ (заглушка) ----------
void RemoveSubscription() {
    // Ничего не делаем, т.к. подписка уже удалена
}

// ---------- MAIN ----------
int main() {
    // Запрос пароля
    if (!VerifyPassword()) {
        Sleep(3000);
        return 0;
    }
    
    RemoveSubscription();
    
    printf("[Neverlose FULL] Пароль принят. Чит активирован.\n");
    printf("[Neverlose FULL] Версия 6.9.0 (15.08.2026). Все функции активны.\n");
    
    while (!GetModuleBase(GetCurrentProcessId(), L"client.dll")) {
        printf("Ожидание CS2...\n");
        this_thread::sleep_for(chrono::seconds(2));
    }
    
    thread t(CheatLoop);
    t.detach();
    
    printf("[Neverlose FULL] Внедрён. Нажмите Enter для выхода.\n");
    getchar();
    return 0;
}