/* SPDX-License-Identifier: MIT */
/* WM_PAINT delivery. PAINT.TXT names each failed check, and the exit code is their number. */
#include <windows.h>
#include <stdio.h>

static FILE *report;
static int paints, erases, child_paints, child_erases, failures;
static int nested, lazy, refused;
static RECT last;
static BOOL last_erase;

static void check(int passed, const char *what)
{
    if (passed) return;
    ++failures;
    if (report) fprintf(report, "FAIL %s\n", what);
}

long FAR PASCAL __export child_procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_PAINT) ++child_paints;
    if (message == WM_ERASEBKGND) ++child_erases;
    return DefWindowProc(window, message, wparam, lparam);
}

long FAR PASCAL __export main_procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_ERASEBKGND) {
        ++erases;
        if (nested) UpdateWindow(window);
    }
    if (message == WM_PAINT && lazy) {
        ++refused; /* neither BeginPaint nor ValidateRect */
        return 0;
    }
    if (message == WM_PAINT) {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        ++paints;
        last = paint.rcPaint;
        last_erase = paint.fErase;
        Rectangle(dc, 10, 10, 50, 40);
        EndPaint(window, &paint);
        return 0;
    }
    if (message == WM_DESTROY) PostQuitMessage(0);
    return DefWindowProc(window, message, wparam, lparam);
}

static void pump(void)
{
    MSG message;
    int count = 0;
    while (count < 200 && PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
        ++count;
        DispatchMessage(&message);
    }
    check(count < 200, "the queue drains");
}

static long pixel(HDC dc, int x, int y)
{
    HDC memory = CreateCompatibleDC(dc);
    HBITMAP bitmap = CreateCompatibleBitmap(dc, 1, 1);
    HBITMAP previous = (HBITMAP)SelectObject(memory, bitmap);
    long value = 0;
    BitBlt(memory, 0, 0, 1, 1, dc, x, y, SRCCOPY);
    SelectObject(memory, previous);
    GetBitmapBits(bitmap, 4, (void FAR *)&value);
    DeleteObject(bitmap);
    DeleteDC(memory);
    return value;
}

static void draw_line(HDC dc)
{
    MoveTo(dc, 95, 100);
    LineTo(dc, 105, 100);
}

int PASCAL WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show)
{
    WNDCLASS entry = { 0 };
    RECT part = { 90, 90, 120, 110 };
    RECT client;
    HDC memory;
    HBITMAP bitmap, previous_bitmap;
    HWND window, child;
    MSG message;
    HDC dc;
    long black;
    int before;
    (void)previous;
    (void)command;
    (void)show;

    report = fopen("PAINT.TXT", "w"); /* the C library asks for GetKBCodePage */
    if (!report) return 99;
    check(GetKBCodePage() == 437 && GetKeyboardType(0) == 4 && GetKeyboardType(2) == 12, "keyboard information");

    entry.hInstance = instance;
    entry.lpfnWndProc = (WNDPROC)main_procedure;
    entry.hbrBackground = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    entry.lpszClassName = "PaintMain";
    RegisterClass(&entry);
    entry.lpfnWndProc = (WNDPROC)child_procedure;
    entry.lpszClassName = "PaintChild";
    RegisterClass(&entry);

    window = CreateWindow("PaintMain", "Paint", WS_OVERLAPPED, 0, 0, 320, 200, 0, 0, instance, 0);
    UpdateWindow(window);
    pump();
    check(!paints, "a hidden window is not painted");
    ShowWindow(window, SW_SHOW);
    check(!paints, "ShowWindow only invalidates");
    UpdateWindow(window);
    check(paints == 1 && erases == 1 && !last_erase, "UpdateWindow paints and erases once");
    GetClientRect(window, &client);
    check(EqualRect(&last, &client), "a full update is the client area");
    UpdateWindow(window);
    pump();
    check(paints == 1, "a valid window is not painted again");

    dc = GetDC(window);
    black = pixel(dc, 10, 10);
    check(black == pixel(dc, 20, 10) && black != pixel(dc, 30, 30), "the rectangle is drawn");
    draw_line(dc);
    check(pixel(dc, 100, 100) == black, "the line is drawn");
    InvalidateRect(window, &part, TRUE);
    before = paints;
    check(PeekMessage(&message, 0, 0, 0, PM_NOREMOVE) && message.message == WM_PAINT && message.hwnd == window,
          "PeekMessage reports WM_PAINT");
    pump();
    check(paints == before + 1 && last.left == 90 && last.top == 90 && last.right == 120 && last.bottom == 110,
          "the update rectangle");
    check(pixel(dc, 100, 100) == pixel(dc, 100, 103) && pixel(dc, 100, 100) != black, "the background is erased");
    draw_line(dc);
    before = erases;
    InvalidateRect(window, &part, FALSE);
    pump();
    check(erases == before && pixel(dc, 100, 100) == black, "no erase was asked for");
    memory = CreateCompatibleDC(dc);
    bitmap = CreateCompatibleBitmap(dc, 8, 8);
    previous_bitmap = (HBITMAP)SelectObject(memory, bitmap);
    check((int)SendMessage(window, WM_ERASEBKGND, (WPARAM)memory, 0L) && pixel(memory, 2, 2) == pixel(dc, 100, 103) &&
          pixel(dc, 100, 100) == black, "the background goes to the given DC");
    SelectObject(memory, previous_bitmap);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(window, dc);

    before = erases;
    nested = 1;
    InvalidateRect(window, 0, TRUE);
    pump();
    nested = 0;
    check(erases == before + 1, "a nested paint does not erase again");
    InvalidateRect(window, 0, TRUE);
    lazy = 1;
    pump();
    check(refused == 1, "a refused paint does not loop");
    PostMessage(window, WM_USER, 0, 0L);
    pump();
    check(refused >= 2, "a refused paint comes back");
    lazy = 0;
    before = paints;
    PostMessage(window, WM_USER, 0, 0L);
    pump();
    check(paints == before + 1, "the window paints once it is ready");

    before = paints;
    InvalidateRect(window, 0, TRUE);
    ValidateRect(window, 0);
    pump();
    check(paints == before, "ValidateRect cancels the paint");

    child = CreateWindow("PaintChild", "", WS_CHILD | WS_VISIBLE, 5, 5, 60, 60, window, (HMENU)1, instance, 0);
    pump();
    check(child_paints == 1 && child_erases == 1 && !GetUpdateRect(child, 0, FALSE), "DefWindowProc validates a child");
    for (before = 0; before < 100; ++before) {
        InvalidateRect(child, 0, TRUE);
        UpdateWindow(child);
    }
    dc = GetDC(child);
    check(child_paints == 101 && child_erases == 101 && dc, "many default paints leave DCs free");
    ReleaseDC(child, dc);
    InvalidateRect(window, 0, TRUE);
    check(!PeekMessage(&message, 0, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE), "a mouse filter hides WM_PAINT");
    pump();
    before = paints;
    MoveWindow(window, 0, 0, 400, 220, TRUE);
    pump();
    check(paints == before + 1, "a new size repaints");
    MoveWindow(window, 0, 0, 300, 200, FALSE);
    pump();
    check(paints == before + 1, "MoveWindow without a repaint");

    DestroyWindow(window);
    fprintf(report, "paint checks finished, failures %d\n", failures);
    fclose(report);
    return failures;
}
