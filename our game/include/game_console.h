#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <vector>

class ConsoleKeyboard {
public:
    explicit ConsoleKeyboard(bool enabled) {
        if (!enabled) return;
        input = GetStdHandle(STD_INPUT_HANDLE);
        if (!GetConsoleMode(input, &oldMode)) {
            input = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                OPEN_EXISTING, 0, nullptr);
            if (input == INVALID_HANDLE_VALUE) return;
            ownsHandle = true;
            if (!GetConsoleMode(input, &oldMode)) return;
        }
        available = true;
        changedMode = SetConsoleMode(input, (oldMode | ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT) &
            ~(ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT)) != 0;
    }
    ~ConsoleKeyboard() {
        if (changedMode) SetConsoleMode(input, oldMode);
        if (ownsHandle) CloseHandle(input);
    }
    ConsoleKeyboard(const ConsoleKeyboard&) = delete;
    ConsoleKeyboard& operator=(const ConsoleKeyboard&) = delete;

    bool Available() const { return available; }
    bool Held(int key) const { return held[key] && !suppressed[key]; }
    bool Pressed(int key) const { return pressed[key]; }
    bool AnyPressed() const { return std::ranges::any_of(pressed,[](bool down) { return down; }); }
    void SuppressHeld() { suppressed = held; pressed.fill(false); }

    void Poll() {
        pressed.fill(false);
        if (!available) return;
        DWORD waiting = 0;
        if (!GetNumberOfConsoleInputEvents(input, &waiting) || waiting == 0) return;
        INPUT_RECORD events[64];
        DWORD received = 0;
        const DWORD capacity = static_cast<DWORD>(std::size(events));
        if (!ReadConsoleInputW(input, events, std::min(waiting, capacity), &received)) return;
        for (DWORD i = 0; i < received; ++i) {
            const auto& event = events[i];
            if (event.EventType == FOCUS_EVENT && !event.Event.FocusEvent.bSetFocus) {
                held.fill(false);
                pressed.fill(false);
                suppressed.fill(false);
            }
            if (event.EventType != KEY_EVENT) continue;
            const auto& key = event.Event.KeyEvent;
            const auto code = key.wVirtualKeyCode;
            if (code == 0 || code >= held.size()) continue;
            if (!key.bKeyDown) suppressed[code] = false;
            if (key.bKeyDown && !held[code] && !suppressed[code]) pressed[code] = true;
            held[code] = key.bKeyDown != FALSE;
        }
    }
private:
    HANDLE input = INVALID_HANDLE_VALUE;
    DWORD oldMode = 0;
    bool available = false, ownsHandle = false, changedMode = false;
    std::array<bool, 256> held{}, pressed{}, suppressed{};
};

// 在独立的输入循环中操作，游戏循环在面板关闭前不会推进。
class GmPanel {
public:
    void Toggle(const wchar_t* name, bool& value);
    void Speed(int& rate);
    void Action(const wchar_t* name, std::function<void()> apply);
    void Choice(const wchar_t* name, std::function<std::wstring()> value,
                std::function<void(int)> change, std::function<void()> apply);
    void Show(ConsoleKeyboard& keys);

private:
    struct Item {
        std::wstring name;
        std::function<std::wstring()> value;
        std::function<void(int)> change;
        std::function<void()> apply;
    };
    std::vector<Item> items;
};
