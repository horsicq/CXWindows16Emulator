/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <string.h>

LONG FAR PASCAL __export Handler(HWND window, UINT message, WPARAM w, LPARAM l)
{
    return DefWindowProc(window, message, w, l);
}

int PASCAL WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR cmd, int show)
{
    WNDCLASS wc;
    HWND h;
    MSG msg;
    char text[24];
    HMENU bar = CreateMenu(), file = CreatePopupMenu(), other = CreatePopupMenu();
    if (!bar || !file || !other || bar == file) return 1;
    if (!AppendMenu(bar, MF_POPUP, file, "&File") ||
        !InsertMenu(file, 0, MF_BYPOSITION, 12, "&Stop") ||
        !InsertMenu(file, 12, MF_BYCOMMAND, 11, "&Go") ||
        !InsertMenu(file, 0, MF_BYPOSITION | MF_GRAYED, 10, "Locked") ||
        !AppendMenu(file, MF_SEPARATOR, 0, NULL)) return 2;
    if (GetSubMenu(bar, 0) != file || GetSubMenu(file, 0) || GetMenuItemCount(file) != 4 ||
        GetMenuItemID(file, 1) != 11 || GetMenuItemID(bar, 0) != (UINT)-1) return 3;
    if (CheckMenuItem(bar, 11, MF_CHECKED) != 0 ||
        CheckMenuItem(file, 1, MF_BYPOSITION | MF_UNCHECKED) != MF_CHECKED ||
        CheckMenuItem(file, 11, MF_CHECKED) != 0 || !(GetMenuState(bar, 11, 0) & MF_CHECKED)) return 4;
    if (GetMenuString(bar, 11, text, sizeof(text), MF_BYCOMMAND) != 3 || strcmp(text, "&Go")) return 5;
    if (AppendMenu(file, MF_POPUP, bar, "Cycle")) return 6;
    if (!AppendMenu(other, MF_STRING, 20, "Nested") || !AppendMenu(file, MF_POPUP, other, "More") ||
        !RemoveMenu(file, 4, MF_BYPOSITION) || GetMenuItemCount(other) != 1 ||
        !AppendMenu(file, MF_POPUP, other, "More")) return 7;
    memset(&wc, 0, sizeof(wc));
    wc.hInstance = instance;
    wc.lpfnWndProc = Handler;
    wc.lpszClassName = "MenuDemo";
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    if (!RegisterClass(&wc)) return 8;
    h = CreateWindow("MenuDemo", "Test", WS_OVERLAPPEDWINDOW, 40, 40, 320, 180, NULL, bar, instance, 0);
    if (!h || GetMenu(h) != bar) return 9;
    ShowWindow(h, show);
    if (!TrackPopupMenu(file, TPM_LEFTALIGN, 200, 150, 0, h, NULL)) return 10;
    if (!PeekMessage(&msg, h, WM_COMMAND, WM_COMMAND, PM_REMOVE) || msg.wParam != 11 || msg.lParam) return 11;
    if (!TrackPopupMenu(file, TPM_LEFTALIGN, 200, 150, 0, h, NULL)) return 12;
    if (!PeekMessage(&msg, h, WM_COMMAND, WM_COMMAND, PM_REMOVE) || msg.wParam != 20) return 13;
    if (!TrackPopupMenu(file, TPM_RIGHTBUTTON, 200, 150, 0, h, NULL)) return 14;
    if (!PeekMessage(&msg, h, WM_COMMAND, WM_COMMAND, PM_REMOVE) || msg.wParam != 12) return 15;
    if (!TrackPopupMenu(file, TPM_LEFTALIGN, 200, 150, 0, h, NULL)) return 16;
    if (PeekMessage(&msg, h, WM_COMMAND, WM_COMMAND, PM_REMOVE)) return 17;
    if (!DeleteMenu(file, 4, MF_BYPOSITION) || GetMenuItemCount(other) != -1) return 18;
    if (!RemoveMenu(bar, 0, MF_BYPOSITION) || !DestroyMenu(file) || GetMenuItemCount(file) != -1) return 19;
    if (!DestroyWindow(h) || GetMenuItemCount(bar) != -1) return 20;
    return 0;
}
