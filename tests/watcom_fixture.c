/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <string.h>

static BOOL check_text_metrics(void)
{
    static const char original[] = "A&B CDE FGH";
    char text[] = "A&B CDE FGH";
    RECT wrapped = { -16, -12, 8, 0 };
    RECT bounded = { -16, -12, 64, 0 };
    UINT flags = DT_CALCRECT | DT_NOPREFIX | DT_WORDBREAK;
    DWORD base_units = GetDialogBaseUnits();
    TEXTMETRIC metrics;
    BOOL have_metrics;
    int wrapped_height, bounded_height;
    HDC dc;
    if (base_units != 0x00100008UL) return FALSE;
    dc = GetDC((HWND)0);
    if (!dc) return FALSE;

    have_metrics = GetTextMetrics(dc, &metrics);
    /* Each word uses three 8-pixel cells and a 16-pixel line. */
    wrapped_height = DrawText(dc, text, -1, &wrapped, flags);
    if (memcmp(text, original, sizeof(text)) != 0) {
        ReleaseDC((HWND)0, dc);
        return FALSE;
    }
    bounded_height = DrawText(dc, text, 3, &bounded, flags);
    return ReleaseDC((HWND)0, dc) == 1 && memcmp(text, original, sizeof(text)) == 0 &&
           have_metrics && base_units == MAKELONG(metrics.tmAveCharWidth, metrics.tmHeight) &&
           wrapped_height == 48 && wrapped.left == -16 && wrapped.top == -12 &&
           wrapped.right == 8 && wrapped.bottom == 36 &&
           bounded_height == 16 && bounded.left == -16 && bounded.top == -12 &&
           bounded.right == 8 && bounded.bottom == 4;
}

int PASCAL WinMain(HINSTANCE current, HINSTANCE previous, LPSTR command, int show)
{
    struct {
        volatile DWORD before;
        RECT rectangle;
        volatile DWORD after;
    } bounds = { 0x11223344UL, { 1, 2, 3, 4 }, 0xaabbccddUL };
    (void)current;
    (void)previous;
    (void)command;
    (void)show;

    SetRect(&bounds.rectangle, 32767, 16384, -32767 - 1, -7);
    if (sizeof(bounds.rectangle) != 8 || bounds.rectangle.left != 32767 ||
        bounds.rectangle.top != 16384 || bounds.rectangle.right != -32767 - 1 ||
        bounds.rectangle.bottom != -7 || bounds.before != 0x11223344UL ||
        bounds.after != 0xaabbccddUL) return 2;
    if (!check_text_metrics()) return 3;

    return MessageBox((HWND)0, "WinMain with standard Watcom startup.",
                      "CXWindows16Emulator Watcom", MB_OK) == IDOK ? 0 : 1;
}
