/* SPDX-License-Identifier: MIT */
#include <windows.h>

int PASCAL WinMain(HINSTANCE i, HINSTANCE p, LPSTR cmd, int show)
{
    static const UINT types[] = {META_CREATEBRUSHINDIRECT, META_SELECTOBJECT, META_SETPIXEL,
        META_ELLIPSE, META_POLYGON, META_TEXTOUT, 0};
    static const UINT sizes[] = {7, 4, 7, 7, 10, 8, 3};
    POINT triangle[3] = {{8, 8}, {56, 8}, {32, 54}};
    HDC dc = CreateMetaFile(NULL);
    HBRUSH brush = CreateHatchBrush(HS_VERTICAL, RGB(7, 8, 9));
    HMETAFILE file;
    HGLOBAL bits;
    METAHEADER FAR *header;
    METARECORD FAR *record;
    UINT index;
    if (!dc || !brush || !SelectObject(dc, brush)) return 1;
    if (SetPixel(dc, 2, 3, RGB(7, 8, 9)) != RGB(7, 8, 9) ||
        !Ellipse(dc, 1, 2, 11, 12) || !Polygon(dc, triangle, 3) || !TextOut(dc, 5, 6, "abc", 3)) return 2;
    file = CloseMetaFile(dc);
    if (!file || !DeleteObject(brush)) return 3;
    bits = GetMetaFileBits(file);
    if (!bits) return 4;
    header = (METAHEADER FAR *)GlobalLock(bits);
    if (!header || header->mtType != 1 || header->mtHeaderSize != 9 || header->mtVersion != 0x0300 ||
        header->mtSize != 55 || header->mtMaxRecord != 10 || header->mtNoObjects != 1 || header->mtNoParameters) return 5;
    record = (METARECORD FAR *)(header + 1);
    for (index = 0; index < sizeof(types) / sizeof(types[0]); ++index) {
        UINT FAR *args = record->rdParm;
        if (record->rdFunction != types[index] || record->rdSize != sizes[index]) return 10 + index;
        if (index == 0 && (args[0] != BS_HATCHED || args[1] != 0x0807 || args[2] != 9 || args[3] != HS_VERTICAL)) return 20;
        if (index == 2 && (args[0] != 0x0807 || args[1] != 9 || args[2] != 3 || args[3] != 2)) return 21;
        if (index == 4 && (args[0] != 3 || args[3] != 56 || args[6] != 54)) return 22;
        if (index == 5 && (args[0] != 3 || args[1] != 0x6261 || args[2] != 'c' || args[3] != 6 || args[4] != 5)) return 23;
        record = (METARECORD FAR *)((UINT FAR *)record + sizes[index]);
    }
    GlobalUnlock(bits);
    if (GlobalFree(bits) || !DeleteMetaFile(file)) return 24;

    dc = CreateMetaFile("shapes.wmf");
    if (!dc || SetPixel(dc, 2, 3, RGB(7, 8, 9)) != RGB(7, 8, 9) || !Ellipse(dc, 1, 2, 11, 12)) return 25;
    file = CloseMetaFile(dc);
    if (!file || !DeleteMetaFile(file)) return 26;
    return 0;
}
