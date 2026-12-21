/* SPDX-License-Identifier: MIT */
#include <windows.h>

int PASCAL WinMain(HINSTANCE current, HINSTANCE previous, LPSTR command, int show)
{
    HBITMAP numbered, named;
    HGDIOBJ default_bitmap;
    HDC memory, other;
    BITMAP details;
    (void)previous;
    (void)command;
    (void)show;

    if (LoadBitmap(current, MAKEINTRESOURCE(101)) ||
        LoadBitmap(current, MAKEINTRESOURCE(102)) ||
        LoadBitmap(current, "MISSING_BITMAP") ||
        LoadBitmap((HINSTANCE)0x7777, MAKEINTRESOURCE(100))) return 10;

    numbered = LoadBitmap(current, MAKEINTRESOURCE(100));
    named = LoadBitmap(current, "named_bitmap");
    if (!numbered || !named || numbered == named) return 11;
    if (GetObject(named, sizeof(details), &details) != sizeof(details) ||
        details.bmType != 0 || details.bmWidth != 2 || details.bmHeight != 2 ||
        details.bmWidthBytes != 2 || details.bmPlanes != 1 || details.bmBitsPixel != 4 || details.bmBits) return 20;

    memory = CreateCompatibleDC((HDC)0);
    other = CreateCompatibleDC((HDC)0);
    if (!memory || !other || memory == other) return 12;

    default_bitmap = SelectObject(memory, numbered);
    if (!default_bitmap || default_bitmap == numbered || default_bitmap == named) return 13;
    if (SelectObject(other, numbered) || DeleteObject(numbered)) return 14;

    if (SelectObject(memory, named) != numbered || !DeleteObject(numbered)) return 15;
    if (DeleteObject(numbered) || SelectObject(memory, numbered)) return 16;
    if (SelectObject(memory, default_bitmap) != named || !DeleteObject(named)) return 17;
    if (!DeleteDC(other) || !DeleteDC(memory)) return 18;

    return MessageBox((HWND)0, "Win16 bitmap loading, selection, and deletion verified.",
                      "CXWindows16Emulator bitmap", MB_OK) == IDOK ? 0 : 19;
}
