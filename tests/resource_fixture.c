/* SPDX-License-Identifier: MIT */
#include <windows.h>

static HWND released_control;
static HDC released_dc;
static unsigned list_notices;
static FARPROC previous_list_proc;
static BOOL list_blurred;

static const char indirect_template[] =
    "\x80\x00\xc8\x80\x02"             /* Dialog style and two controls. */
    "\x08\x00\x08\x00\x82\x00\x32\x00" /* Dialog coordinates. */
    "\0\0" "Win16 indirect fixture\0"     /* Default menu and class. */
    "\x08\x00\x08\x00\x70\x00\x0a\x00" /* Label coordinates. */
    "\x65\x00\x00\x00\x00\x50\x82"     /* ID 101, visible child STATIC. */
    "Guest-owned template text.\0\0"
    "\x2a\x00\x1c\x00\x20\x00\x0e\x00" /* Button coordinates. */
    "\x01\x00\x01\x00\x01\x50\x80"     /* IDOK, visible default BUTTON. */
    "OK\0\0";

static BOOL paint_indirect_label(HWND label)
{
    HDC dc = GetDC(label);
    HBRUSH brush = CreateSolidBrush(RGB(36, 80, 224));
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(210, 20, 81));
    HGDIOBJ previous_brush, previous_pen;
    BOOL painted;
    if (!dc || !brush || !pen) return FALSE;
    previous_brush = SelectObject(dc, brush);
    previous_pen = SelectObject(dc, pen);
    painted = previous_brush && previous_pen && Rectangle(dc, 16, 2, 35, 12);
    SelectObject(dc, previous_pen);
    SelectObject(dc, previous_brush);
    return painted && DeleteObject(pen) && DeleteObject(brush) && ReleaseDC(label, dc);
}

static BOOL FAR PASCAL close_indirect(HWND dialog, UINT message, WPARAM command, LPARAM parameter)
{
    if (message == WM_INITDIALOG) {
        HWND label = GetDlgItem(dialog, 101);
        HWND okay = GetDlgItem(dialog, IDOK);
        if (parameter != 0x13572468L || !label || !okay || GetDlgCtrlID(label) != 101 ||
            GetDlgCtrlID(okay) != IDOK || GetDlgCtrlID((HWND)0x08ff) || !paint_indirect_label(label)) EndDialog(dialog, 25);
        return TRUE;
    }
    if (message != WM_COMMAND || command != IDOK) return FALSE;
    EndDialog(dialog, 24);
    return TRUE;
}

static int check_indirect_dialog(HINSTANCE instance)
{
    HGLOBAL handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, 4);
    char FAR *bytes;
    unsigned index;
    int result;
    if (!handle) return 17;
    result = DialogBoxIndirectParam(instance, handle, (HWND)0, (DLGPROC)close_indirect, 0x13572468L);
    if (GlobalFree(handle) || result != -1) return 18;

    handle = GlobalAlloc(GMEM_MOVEABLE, sizeof(indirect_template));
    if (!handle) return 19;
    bytes = GlobalLock(handle);
    if (!bytes) {
        GlobalFree(handle);
        return 20;
    }
    for (index = 0; index < sizeof(indirect_template); ++index) bytes[index] = indirect_template[index];
    GlobalUnlock(handle);
    result = DialogBoxIndirectParam(instance, handle, (HWND)0, (DLGPROC)close_indirect, 0x13572468L);
    return !GlobalFree(handle) && result == 24 ? 0 : 21;
}

static BOOL check_paint(HWND control)
{
    static const char word[] = "CXE";
    struct {
        volatile DWORD before;
        PAINTSTRUCT state;
        volatile DWORD after;
    } paint = { 0x11223344UL, { 0 }, 0xaabbccddUL };
    RECT dirty = { -4, 1, 21, 17 };
    RECT update;
    HDC dc;
    InvalidateRect(control, &dirty, TRUE);
    if (!GetUpdateRect(control, NULL, FALSE) || !GetUpdateRect(control, &update, FALSE) ||
        update.left || update.top != 1 || update.right != 21 || update.bottom != 17) return FALSE;
    dc = BeginPaint(control, &paint.state);
    if (sizeof(paint.state) != 32 || !dc || paint.state.hdc != dc || !paint.state.fErase ||
        paint.state.rcPaint.left != 0 || paint.state.rcPaint.top != 1 ||
        paint.state.rcPaint.right != 21 || paint.state.rcPaint.bottom != 17 ||
        paint.before != 0x11223344UL || paint.after != 0xaabbccddUL ||
        GetTextExtent(dc, word, sizeof(word) - 1) != MAKELONG(24, 16)) return FALSE;
    EndPaint(control, &paint.state);
    if (GetTextExtent(dc, word, sizeof(word) - 1)) return FALSE;
    if (GetUpdateRect(control, &update, FALSE) || update.left || update.top || update.right || update.bottom)
        return FALSE;

    dc = BeginPaint(control, &paint.state);
    if (!dc || paint.state.hdc != dc || paint.state.fErase ||
        paint.state.rcPaint.left || paint.state.rcPaint.top ||
        paint.state.rcPaint.right || paint.state.rcPaint.bottom) return FALSE;
    EndPaint(control, &paint.state);
    return TRUE;
}

static BOOL check_dialog_control(HWND dialog)
{
    static const char word[3] = { 'C', 'X', 'E' };
    POINT point = { -4, 17 };
    RECT dirty = { -4, 1, 21, 17 };
    HWND control = GetDlgItem(dialog, 100);
    HDC screen_dc = GetDC((HWND)0);
    HDC control_dc = GetDC(control);
    HGDIOBJ fixed_font = GetStockObject(SYSTEM_FIXED_FONT);
    HGDIOBJ system_font = GetStockObject(SYSTEM_FONT);
    if (!control || !screen_dc || !control_dc || control_dc == screen_dc || !fixed_font || !system_font) return FALSE;
    if (GetParent(control) != dialog || GetParent(dialog) || GetParent((HWND)0x08ff)) return FALSE;
    if (GetDC((HWND)0x08ff) || ReleaseDC(dialog, control_dc)) return FALSE;
    if (SelectObject(control_dc, fixed_font) != system_font ||
        SelectObject(screen_dc, system_font) != system_font ||
        SelectObject(control_dc, system_font) != fixed_font) return FALSE;
    if (GetTextExtent(control_dc, word, sizeof(word)) != MAKELONG(24, 16)) return FALSE;
    if (!LPtoDP(control_dc, &point, 1) || point.x != -4 || point.y != 17) return FALSE;
    if (ReleaseDC(control, control_dc) != 1 || ReleaseDC(control, control_dc) != 0 ||
        GetTextExtent(control_dc, word, sizeof(word)) != 0) return FALSE;

    if (!check_paint(control)) return FALSE;
    InvalidateRect(control, &dirty, TRUE);
    InvalidateRect(control, NULL, FALSE);
    if (dirty.left != -4 || dirty.top != 1 || dirty.right != 21 || dirty.bottom != 17) return FALSE;
    UpdateWindow(control);
    InvalidateRect(dialog, NULL, FALSE);
    released_control = control;
    released_dc = GetDC(control);
    return released_dc && ReleaseDC((HWND)0, screen_dc) == 1;
}

static LRESULT FAR PASCAL track_list_focus(HWND list, UINT message, WPARAM next, LPARAM parameter)
{
    if (message == WM_KILLFOCUS)
        list_blurred = (HWND)next == GetDlgItem(GetParent(list), 10) && GetFocus() == (HWND)next &&
                       SendMessage(list, LB_GETSELCOUNT, 0, 0) == 2;
    return CallWindowProc(previous_list_proc, list, message, next, parameter);
}

static BOOL setup_listboxes(HWND dialog)
{
    HWND single = GetDlgItem(dialog, 110);
    HWND multiple = GetDlgItem(dialog, 111);
    previous_list_proc = (FARPROC)SetWindowLong(multiple, GWL_WNDPROC, (LONG)(WNDPROC)track_list_focus);
    return previous_list_proc &&
           SendMessage(single, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)"First") == 0 &&
           SendMessage(single, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)"Second") == 1 &&
           SendMessage(single, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)"Ambiguous") == 2 &&
           SendMessage(single, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)"Ambiguous") == 3 &&
           SendMessage(multiple, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)"Default") == 0 &&
           SendMessage(multiple, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)"Optional") == 1 &&
           SendMessage(multiple, LB_SETSEL, 1, 0) == 0;
}

static BOOL check_list_notice(HWND dialog, WPARAM command, LPARAM parameter)
{
    HWND list = GetDlgItem(dialog, command);
    if (HIWORD(parameter) != LBN_SELCHANGE || (HWND)LOWORD(parameter) != list) return FALSE;
    if (command == 110 && list_notices == 0 && SendMessage(list, LB_GETCURSEL, 0, 0) == 1) {
        ++list_notices;
        SetDlgItemText(dialog, 112, "Single selected");
        return TRUE;
    }
    if (command == 111 && list_notices == 1 && SendMessage(list, LB_GETSELCOUNT, 0, 0) == 2 &&
        SendMessage(list, LB_GETSEL, 0, 0) == 1 && SendMessage(list, LB_GETSEL, 1, 0) == 1) {
        ++list_notices;
        SetDlgItemText(dialog, 112, "Multiple selected");
        return TRUE;
    }
    return FALSE;
}

static BOOL FAR PASCAL select_destination(HWND dialog, UINT message, WPARAM command, LPARAM parameter)
{
    static const char expected[] = "C:\\GUEST";
    char destination[32];
    unsigned index;
    if (message == WM_INITDIALOG) {
        if (!setup_listboxes(dialog)) EndDialog(dialog, 27);
        return TRUE;
    }
    if (message != WM_COMMAND) return FALSE;
    if (command == 110 || command == 111) {
        if (!check_list_notice(dialog, command, parameter)) EndDialog(dialog, 28);
        return TRUE;
    }
    if (command != 10) return FALSE;
    if (list_notices == 2 && !list_blurred) {
        EndDialog(dialog, 29);
        return TRUE;
    }

    if (GetDlgItemText(dialog, 100, destination, sizeof(destination)) != sizeof(expected) - 1) {
        EndDialog(dialog, 11);
        return TRUE;
    }
    for (index = 0; index < sizeof(expected); ++index) {
        if (destination[index] != expected[index]) {
            EndDialog(dialog, 12);
            return TRUE;
        }
    }
    EndDialog(dialog, check_dialog_control(dialog) ? 23 : 14);
    return TRUE;
}

int PASCAL WinMain(HINSTANCE current, HINSTANCE previous, LPSTR command, int show)
{
    int result;
    (void)previous;
    (void)command;
    (void)show;
    result = DialogBox(current, MAKEINTRESOURCE(100), (HWND)0, (DLGPROC)select_destination);
    if (result == 23) {
        if (GetParent(released_control)) return 16;
        if (ReleaseDC(released_control, released_dc)) return 15;
        return check_indirect_dialog(current);
    }
    return result == 11 || result == 12 || result == 14 ? result : 13;
}
