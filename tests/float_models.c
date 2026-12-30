/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <math.h>

volatile double a = 2.0;

int PASCAL WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show)
{
    return (int)(sqrt(a) * 10.0);
}
