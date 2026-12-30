/* SPDX-License-Identifier: MIT */
#define STRICT
#include <windows.h>

static HWND main_window;
static int found, stopping, created, callbacks;
static CATCHBUF first, second;
static DWORD bits[16][80];

LONG FAR PASCAL __export Handler(HWND window, UINT message, WPARAM w, LPARAM l)
{
    return DefWindowProc(window, message, w, l);
}

BOOL FAR PASCAL __export Window(HWND window, LPARAM value)
{
    if (window == main_window && value == 0x12345678L) ++found;
    return !stopping;
}

LRESULT FAR PASCAL __export Monitor(int code, WPARAM window, LPARAM l)
{
    if (code == HCBT_CREATEWND && window && l) ++created;
    return 0;
}

BOOL FAR PASCAL __export Output(HDC dc, LPARAM data, int length)
{
    if (data != 0x1234abcdL || length != 1) return FALSE;
    ++callbacks;
    return TextOut(dc, 0, 0, "X", 1);
}

static void nested(void)
{
    Throw(second, 4);
}

static int paint(HWND window)
{
    HDC screen = GetDC(window), dc = CreateCompatibleDC(screen);
    HBITMAP image = CreateBitmap(80, 16, 1, 32, NULL);
    HBITMAP old = SelectObject(dc, image);
    HBRUSH black = GetStockObject(BLACK_BRUSH);
    RECT full = {0, 0, 80, 16};
    int tabs[2] = {20, 40};
    int x, y, ink = 0;
    if (!dc || !image || !old) return 20;
    if (TabbedTextOut(dc, 2, 0, "A\tB\tC", 5, 2, tabs, 2) != MAKELONG(48, 16)) return 21;
    if (TabbedTextOut(dc, 2, 0, "A\tB\tC", 5, 1, tabs, 2) != MAKELONG(48, 16)) return 22;
    if (TabbedTextOut(dc, 0, 0, "A\tB", 3, 0, NULL, 0) != MAKELONG(72, 16)) return 23;
    if (!FillRect(dc, &full, GetStockObject(WHITE_BRUSH))) return 24;
    if (!GrayString(dc, black, NULL, (LPARAM)(LPCSTR)"X", 0, 0, 0, 0, 0)) return 25;
    if (!GrayString(dc, black, Output, 0x1234abcdL, 1, 16, 0, 8, 16) || callbacks != 1) return 26;
    if (GrayString(dc, black, Output, 0, 1, 32, 0, 8, 16)) return 27;
    if (GetBitmapBits(image, sizeof(bits), bits) != sizeof(bits)) return 28;
    for (y = 0; y < 16; ++y) {
        for (x = 0; x < 8; ++x) {
            if (bits[y][x] != bits[y][16 + x]) return 29;
            if (!(bits[y][x] & 0x00ffffffUL)) ++ink;
            if (!(bits[y][32 + x] & 0x00ffffffUL)) return 30;
        }
    }
    if (!ink || ink > 64) return 31;
    SelectObject(dc, old);
    DeleteObject(image);
    DeleteDC(dc);
    ReleaseDC(window, screen);
    return 0;
}

int PASCAL WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR cmd, int show)
{
    WNDCLASS wc = {0};
    POINT pt;
    HHOOK hook;
    int caught, result;
    (void)previous;
    (void)cmd;
    Yield();
    caught = Catch(first);
    if (!caught) {
        caught = Catch(second);
        if (!caught) nested();
        if (caught != 4) return 1;
        Throw(first, 77);
        return 2;
    }
    if (caught != 77) return 3;
    wc.hInstance = instance;
    wc.lpfnWndProc = Handler;
    wc.lpszClassName = "Demo";
    if (!RegisterClass(&wc)) return 4;
    hook = SetWindowsHook(WH_CBT, Monitor);
    if (!hook) return 5;
    main_window = CreateWindow("Demo", "Title", WS_OVERLAPPEDWINDOW, 10, 10, 220, 160, NULL, NULL, instance, 0);
    if (!main_window || created != 1) return 6;
    if (!UnhookWindowsHook(WH_CBT, Monitor) || UnhookWindowsHook(WH_CBT, Monitor)) return 7;
    ShowWindow(main_window, show);
    if (!EnumWindows(Window, 0x12345678L) || found != 1) return 8;
    stopping = 1;
    if (EnumWindows(Window, 0x12345678L) || found != 2) return 9;
    SetScrollRange(main_window, SB_HORZ, -5, 12, FALSE);
    SetScrollPos(main_window, SB_HORZ, -3, FALSE);
    if (GetScrollPos(main_window, SB_HORZ) != -3 || GetScrollPos(main_window, SB_VERT)) return 10;
    SetScrollPos(main_window, SB_HORZ, 20, FALSE);
    if (GetScrollPos(main_window, SB_HORZ) != 12) return 11;
    if (EmptyClipboard() || !OpenClipboard(main_window) || !EmptyClipboard() ||
        GetClipboardOwner() != main_window || !CloseClipboard() || EmptyClipboard()) return 12;
    if (!OpenClipboard(NULL) || !EmptyClipboard() || GetClipboardOwner() || !CloseClipboard()) return 13;
    CreateCaret(main_window, NULL, 1, 14);
    SetCaretPos(3, 19);
    ShowCaret(main_window);
    GetCaretPos(&pt);
    if (pt.x != 3 || pt.y != 19) return 14;
    HideCaret(main_window);
    DestroyCaret();
    result = FlashWindow(main_window, TRUE);
    if (result == FlashWindow(main_window, FALSE)) return 15;
    result = paint(main_window);
    DestroyWindow(main_window);
    return result;
}
