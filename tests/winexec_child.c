/* SPDX-License-Identifier: MIT */
#include <windows.h>

int PASCAL WinMain(HINSTANCE current, HINSTANCE previous, LPSTR command, int show)
{
    static const char expected[] = "alpha \"two words\"";
    unsigned count = 0;
    HFILE output;
    UINT written;

    if (!current || previous || show != SW_SHOWNORMAL) return 9;
    while (count < sizeof(expected) && command[count] == expected[count] && expected[count]) ++count;
    if (count != sizeof(expected) - 1 || command[count]) return 10;

    if (MessageBox(0, "Allow the guest child to write its payload?", "WinExec child fixture",
                   MB_YESNO | MB_DEFBUTTON2) != IDYES) return 7;
    output = _lcreat("CHILD.TXT", 0);
    if (output == HFILE_ERROR) return 11;
    written = _lwrite(output, command, count);
    if (_lclose(output) || written != count) return 12;
    return 0;
}
