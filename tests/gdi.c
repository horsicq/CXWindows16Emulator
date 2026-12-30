/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <string.h>

#define RED RGB(238, 31, 51)
#define BLUE RGB(12, 72, 196)
#define BLACK RGB(0, 0, 0)
#define WHITE RGB(255, 255, 255)
#define INVALID ((COLORREF)0xffffffffL)

static int paths(HDC dc)
{
    POINT points[3] = {{8, 8}, {56, 8}, {32, 54}};
    HBRUSH red = CreateSolidBrush(RED);
    HBRUSH old = SelectObject(dc, red);
    HPEN pen = CreatePen(PS_SOLID, 1, BLUE);
    HPEN oldpen = SelectObject(dc, pen);
    if (!red || !pen || !old || !oldpen) return 10;
    if (!PatBlt(dc, 0, 0, 64, 64, BLACKNESS) || !Ellipse(dc, 8, 8, 56, 56)) return 11;
    if (GetPixel(dc, 32, 32) != RED || GetPixel(dc, 32, 8) != BLUE ||
        GetPixel(dc, 8, 8) != BLACK || GetPixel(dc, 56, 32) != BLACK) return 12;
    if (!RoundRect(dc, 8, 8, 56, 56, 12, 12) || GetPixel(dc, 8, 8) != BLACK ||
        GetPixel(dc, 12, 12) != RED || GetPixel(dc, 12, 8) != BLUE) return 13;
    if (!PatBlt(dc, 0, 0, 64, 64, BLACKNESS) || !Arc(dc, 8, 8, 56, 56, 56, 32, 32, 8)) return 14;
    if (GetPixel(dc, 32, 8) != BLUE || GetPixel(dc, 31, 8) != BLACK ||
        GetPixel(dc, 55, 31) != BLUE || GetPixel(dc, 40, 20) != BLACK) return 15;
    if (!Pie(dc, 8, 8, 56, 56, 56, 32, 32, 8) || GetPixel(dc, 40, 20) != RED ||
        GetPixel(dc, 20, 40) != BLACK || GetPixel(dc, 40, 31) != BLUE) return 16;
    if (!PatBlt(dc, 0, 0, 64, 64, BLACKNESS) || !Polygon(dc, points, 3) ||
        GetPixel(dc, 32, 28) != RED || GetPixel(dc, 32, 8) != BLUE || GetPixel(dc, 10, 48) != BLACK) return 17;
    if (!PatBlt(dc, 0, 0, 64, 64, BLACKNESS) || !Polyline(dc, points, 3) ||
        GetPixel(dc, 32, 28) != BLACK || GetPixel(dc, 32, 8) != BLUE || GetPixel(dc, 20, 31) != BLACK) return 18;
    SelectObject(dc, old);
    SelectObject(dc, oldpen);
    if (!DeleteObject(red) || !DeleteObject(pen)) return 19;
    pen = CreatePen(PS_SOLID, 3, BLUE);
    oldpen = SelectObject(dc, pen);
    PatBlt(dc, 0, 0, 64, 64, BLACKNESS);
    SetROP2(dc, R2_XORPEN);
    if (!Polyline(dc, points, 2) || GetPixel(dc, 8, 8) != BLUE || GetPixel(dc, 32, 7) != BLUE ||
        GetPixel(dc, 32, 6) != BLACK || GetPixel(dc, 56, 8) != BLACK) return 7;
    if (!Polyline(dc, points, 2) || GetPixel(dc, 8, 8) != BLACK || GetPixel(dc, 32, 7) != BLACK) return 8;
    SetROP2(dc, R2_COPYPEN);
    SelectObject(dc, oldpen);
    if (!DeleteObject(pen)) return 9;
    return 0;
}

static int hatches(HDC dc)
{
    int style;
    for (style = HS_HORIZONTAL; style <= HS_DIAGCROSS; ++style) {
        HBRUSH brush = CreateHatchBrush(style, RED);
        HBRUSH old = SelectObject(dc, brush);
        int x, y, red = 0, blue = 0;
        if (!brush || !old) return 20;
        SetBkColor(dc, BLUE);
        SetBkMode(dc, OPAQUE);
        if (!PatBlt(dc, 0, 0, 8, 8, PATCOPY)) return 21;
        for (y = 0; y < 8; ++y) {
            for (x = 0; x < 8; ++x) {
                COLORREF pixel = GetPixel(dc, x, y);
                if (pixel == RED) ++red;
                if (pixel == BLUE) ++blue;
            }
        }
        if (red + blue != 64 || red != (style == HS_CROSS ? 15 : style == HS_DIAGCROSS ? 14 : 8)) return 22;
        if (style == HS_FDIAGONAL && (GetPixel(dc, 1, 1) != RED || GetPixel(dc, 1, 7) != BLUE)) return 25;
        if (style == HS_BDIAGONAL && (GetPixel(dc, 1, 7) != RED || GetPixel(dc, 1, 1) != BLUE)) return 26;
        SetBkMode(dc, TRANSPARENT);
        PatBlt(dc, 0, 0, 8, 8, BLACKNESS);
        PatBlt(dc, 0, 0, 8, 8, PATCOPY);
        if (GetPixel(dc, 0, 0) != RED || GetPixel(dc, 1, 2) != BLACK) return 23;
        SelectObject(dc, old);
        if (!DeleteObject(brush)) return 24;
    }
    SetBkMode(dc, OPAQUE);
    return 0;
}

static int clipping(HDC dc)
{
    HRGN a = CreateEllipticRgn(4, 4, 44, 44);
    HRGN b = CreateRectRgn(24, 4, 54, 44);
    HRGN c = CreateRectRgn(0, 0, 0, 0);
    RECT r;
    if (!a || !b || !c || GetClipBox(dc, &r) != SIMPLEREGION || r.right != 64 || r.bottom != 64) return 30;
    PatBlt(dc, 0, 0, 64, 64, BLACKNESS);
    if (IntersectClipRect(dc, 4, 5, 54, 44) != SIMPLEREGION ||
        ExcludeClipRect(dc, 8, 9, 40, 30) != COMPLEXREGION || GetClipBox(dc, &r) != COMPLEXREGION ||
        r.left != 4 || r.top != 5 || r.right != 54 || r.bottom != 44) return 31;
    if (SetPixel(dc, 9, 12, RED) != INVALID || GetPixel(dc, 9, 12) != INVALID ||
        SetPixel(dc, 5, 12, RED) != RED || !SaveDC(dc)) return 32;
    if (IntersectClipRect(dc, 10, 10, 14, 15) != NULLREGION ||
        GetClipBox(dc, &r) != NULLREGION || !RestoreDC(dc, -1)) return 33;
    if (!PatBlt(dc, 0, 0, 64, 64, WHITENESS) || !SelectClipRgn(dc, NULL) ||
        GetPixel(dc, 9, 12) != BLACK || GetPixel(dc, 5, 12) != WHITE) return 34;
    if (CombineRgn(c, a, b, RGN_AND) != COMPLEXREGION || SelectClipRgn(dc, c) != COMPLEXREGION ||
        GetPixel(dc, 25, 24) == INVALID || GetPixel(dc, 23, 24) != INVALID) return 35;
    if (CombineRgn(c, a, b, RGN_OR) != COMPLEXREGION || GetPixel(dc, 23, 24) != INVALID ||
        SelectClipRgn(dc, c) != COMPLEXREGION || GetPixel(dc, 23, 24) == INVALID || GetPixel(dc, 4, 4) != INVALID) return 36;
    if (CombineRgn(c, a, b, RGN_XOR) != COMPLEXREGION || !SelectClipRgn(dc, c) ||
        GetPixel(dc, 23, 24) == INVALID || GetPixel(dc, 25, 24) != INVALID || GetPixel(dc, 48, 24) == INVALID) return 37;
    if (CombineRgn(a, a, b, RGN_DIFF) != COMPLEXREGION || CombineRgn(c, a, NULL, RGN_COPY) != COMPLEXREGION ||
        !SelectClipRgn(dc, c) || !DeleteObject(c) || !DeleteObject(a) || !DeleteObject(b)) return 38;
    if (GetClipBox(dc, &r) != COMPLEXREGION || r.left != 4 || r.right != 24 ||
        GetPixel(dc, 23, 24) == INVALID || GetPixel(dc, 25, 24) != INVALID) return 39;
    return SelectClipRgn(dc, NULL) ? 0 : 40;
}

static int surfaces(HDC dc)
{
    static const int depths[] = {1, 4, 8, 16, 24, 32};
    unsigned index;
    RECT rect;
    HDC window = GetDC(NULL);
    HBRUSH white = GetStockObject(WHITE_BRUSH);
    if (!window || SetPixel(window, 27, 8, BLUE) != BLUE || GetPixel(window, 27, 8) != BLUE) return 50;
    if (!BitBlt(dc, 0, 0, 32, 16, window, 0, 0, SRCCOPY) || GetPixel(dc, 27, 8) != BLUE) return 51;
    ReleaseDC(NULL, window);
    for (index = 0; index < sizeof(depths) / sizeof(depths[0]); ++index) {
        HBITMAP image = CreateBitmap(13, 9, 1, depths[index], NULL);
        HBITMAP saved = SelectObject(dc, image);
        COLORREF actual = SetPixel(dc, 12, 8, RED);
        if (!image || !saved || actual == INVALID || GetPixel(dc, 12, 8) != actual) return 52;
        if (depths[index] >= 24 && actual != RED) return 53;
        if (!PatBlt(dc, 0, 0, 13, 9, BLACKNESS) || ExcludeClipRect(dc, 3, 0, 6, 9) != COMPLEXREGION) return 54;
        SetRect(&rect, 0, 0, 13, 9);
        if (!FillRect(dc, &rect, white) || !SelectClipRgn(dc, NULL) ||
            GetPixel(dc, 2, 1) != WHITE || GetPixel(dc, 4, 1) != BLACK || GetPixel(dc, 6, 1) != WHITE) return 55;
        SelectObject(dc, saved);
        if (!DeleteObject(image)) return 56;
    }
    return 0;
}

static int user_clip(HDC dc)
{
    RECT rect;
    SetRect(&rect, 0, 0, 64, 64);
    if (!PatBlt(dc, 0, 0, 64, 64, BLACKNESS) || ExcludeClipRect(dc, 4, 0, 12, 64) != COMPLEXREGION) return 60;
    InvertRect(dc, &rect);
    if (!SelectClipRgn(dc, NULL) || GetPixel(dc, 7, 8) != BLACK || GetPixel(dc, 14, 8) != WHITE) return 61;
    if (ExcludeClipRect(dc, 4, 0, 12, 64) != COMPLEXREGION) return 62;
    SetBkColor(dc, RED);
    SetTextColor(dc, RED);
    if (!TextOut(dc, 0, 0, "abc", 3)) return 63;
    if (!SelectClipRgn(dc, NULL) || GetPixel(dc, 7, 8) != BLACK || GetPixel(dc, 14, 8) != RED) return 64;
    SetViewportOrg(dc, 4, 5);
    if (SetPixel(dc, 2, 3, BLUE) != BLUE) return 65;
    SetViewportOrg(dc, 0, 0);
    if (GetPixel(dc, 6, 8) != BLUE) return 66;
    return 0;
}

int PASCAL WinMain(HINSTANCE i, HINSTANCE p, LPSTR cmd, int show)
{
    HDC dc = CreateCompatibleDC(0);
    HBITMAP image, old;
    int result, widths[4] = {0, 0, 0, 0};
    int query = GETTECHNOLOGY;
    char technology[64];
    if (!dc || SetPixel(dc, 0, 0, BLACK) != BLACK || GetPixel(dc, 0, 0) != BLACK ||
        SetPixel(dc, 0, 0, WHITE) != WHITE || GetPixel(dc, 0, 0) != WHITE || GetPixel(dc, 1, 0) != INVALID) return 1;
    image = CreateBitmap(64, 64, 1, 32, NULL);
    old = SelectObject(dc, image);
    if (!image || !old || SetPixel(dc, 23, 40, RED) != RED || GetPixel(dc, 23, 40) != RED ||
        GetPixel(dc, -1, 0) != INVALID) return 2;
    if (!GetCharWidth(dc, 'A', 'C', widths) || widths[0] != 8 || widths[1] != 8 || widths[2] != 8 || widths[3]) return 3;
    if (Escape(dc, QUERYESCSUPPORT, 2, (LPCSTR)&query, NULL) <= 0 ||
        Escape(dc, GETTECHNOLOGY, 0, NULL, technology) <= 0 || strcmp(technology, "DISPLAY")) return 4;
    query = STARTDOC;
    if (Escape(dc, QUERYESCSUPPORT, 2, (LPCSTR)&query, NULL) || Escape(dc, STARTDOC, 0, NULL, NULL)) return 5;
    result = paths(dc);
    if (!result) result = hatches(dc);
    if (!result) result = clipping(dc);
    if (!result) result = surfaces(dc);
    if (!result) result = user_clip(dc);
    SelectObject(dc, old);
    if (!DeleteObject(image) || !DeleteDC(dc)) return 6;
    return result;
}
