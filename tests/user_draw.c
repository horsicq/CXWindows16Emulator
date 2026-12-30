/* SPDX-License-Identifier: MIT */
#include <windows.h>

enum { SIDE = 40 };
static DWORD pixels[SIDE * SIDE];

static DWORD pixel(int x, int y)
{
    return pixels[y * SIDE + x] & 0x00ffffffUL;
}

static int read_pixels(HBITMAP bitmap)
{
    return GetBitmapBits(bitmap, sizeof(pixels), pixels) == sizeof(pixels);
}

LONG FAR PASCAL __export UserDrawProc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    return DefWindowProc(window, message, w, l);
}

int PASCAL WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR cmd, int show)
{
    WNDCLASS wc = {0};
    HWND window, child;
    HDC screen, memory;
    HBITMAP bitmap, old;
    HBRUSH white = (HBRUSH)GetStockObject(WHITE_BRUSH);
    HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);
    HICON icon;
    RECT all, box, clip, damage, before, after;
    int x, y, changed = 0;
    (void)previous;
    (void)cmd;
    (void)show;
    wc.hInstance = instance;
    wc.lpfnWndProc = (WNDPROC)UserDrawProc;
    wc.hbrBackground = white;
    wc.lpszClassName = "DrawProbe";
    if (!RegisterClass(&wc)) return 1;
    window = CreateWindow("DrawProbe", "Probe", WS_OVERLAPPED, 0, 0, 128, 112, 0, 0, instance, 0);
    if (!window) return 2;
    screen = GetDC(window);
    memory = CreateCompatibleDC(screen);
    bitmap = CreateBitmap(SIDE, SIDE, 1, 32, NULL);
    if (!screen || !memory || !bitmap) return 3;
    old = (HBITMAP)SelectObject(memory, bitmap);
    SetRect(&all, 0, 0, SIDE, SIDE);
    SetRect(&box, 3, 5, 15, 20);
    if (!old || !FillRect(memory, &all, white) || !FrameRect(memory, &box, black)) return 4;
    if (!read_pixels(bitmap) || pixel(3, 5) || pixel(14, 19) || !pixel(7, 10) || !pixel(15, 19)) return 5;
    InvertRect(memory, &box);
    if (!read_pixels(bitmap) || !pixel(3, 5) || pixel(7, 10) || !pixel(7, 20)) return 6;
    InvertRect(memory, &box);
    if (!read_pixels(bitmap) || pixel(3, 5) || !pixel(7, 10)) return 7;

    icon = LoadIcon(0, IDI_HAND);
    if (!icon || !FillRect(memory, &all, white) || !DrawIcon(memory, 4, 4, icon)) return 8;
    if (DrawIcon(memory, 0, 0, (HICON)0) || !read_pixels(bitmap)) return 9;
    for (y = 0; y < SIDE; ++y) {
        for (x = 0; x < SIDE; ++x) {
            if (pixel(x, y) == 0x00ffffffUL) continue;
            if (x < 4 || x >= 36 || y < 4 || y >= 36) return 10;
            ++changed;
        }
    }
    if (!changed) return 11;
    DestroyIcon(icon);

    child = CreateWindow("DrawProbe", "Child", WS_CHILD, 50, 40, 20, 20, window, 0, instance, 0);
    if (!child) return 12;
    GetWindowRect(child, &before);
    FillRect(screen, &all, white);
    FillRect(screen, &box, black);
    SetRect(&clip, 0, 0, 20, 30);
    ValidateRect(window, NULL);
    ScrollWindow(window, 4, 0, &all, &clip);
    GetWindowRect(child, &after);
    if (after.left != before.left || after.top != before.top) return 13;
    if (!GetUpdateRect(window, &damage, FALSE) || damage.left != 0 || damage.top != 0 ||
        damage.right != 4 || damage.bottom != 30) return 14;
    if (!BitBlt(memory, 0, 0, SIDE, SIDE, screen, 0, 0, SRCCOPY) || !read_pixels(bitmap)) return 15;
    if (!pixel(6, 8) || pixel(7, 8) || pixel(18, 8) || !pixel(19, 8)) return 16;

    ValidateRect(window, NULL);
    ScrollWindow(window, -2, 3, NULL, NULL);
    GetWindowRect(child, &after);
    if (after.left != before.left - 2 || after.top != before.top + 3) return 17;
    if (!BitBlt(memory, 0, 0, SIDE, SIDE, screen, 0, 0, SRCCOPY) || !read_pixels(bitmap)) return 18;
    if (!pixel(4, 8) || pixel(5, 8) || pixel(16, 22) || !pixel(16, 23)) return 19;
    ValidateRect(window, NULL);
    SetRect(&box, 8, 8, 17, 15);
    InvalidateRect(window, &box, FALSE);
    ScrollWindow(window, 0, 5, &all, NULL);
    if (!GetUpdateRect(window, &damage, FALSE) || damage.top != 0 || damage.bottom != 20) return 20;
    SelectObject(memory, old);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(window, screen);
    DestroyWindow(window);
    return 0;
}
