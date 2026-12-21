/* SPDX-License-Identifier: MIT */
#include <dos.h>
#include <fcntl.h>
#include <string.h>
#include <windows.h>

static BOOL has_dos_directory_entry(const char *path)
{
    struct find_t found;
    const char *name = strrchr(path, '\\');
    return name && !_dos_findfirst(path, _A_NORMAL, &found) && !lstrcmpi(found.name, name + 1);
}

static BOOL has_dos_signature(const char *path, char first, char second)
{
    char signature[2];
    int handle;
    unsigned size, error;
    if (_dos_open(path, O_RDONLY, &handle)) return FALSE;
    error = _dos_read(handle, signature, sizeof(signature), &size);
    return !_dos_close(handle) && !error && size == sizeof(signature) &&
           signature[0] == first && signature[1] == second;
}

static BOOL write_result(LPCSTR path, LPCSTR value)
{
    UINT length = lstrlen(value), written;
    HFILE output = _lcreat(path, 0);
    if (output == HFILE_ERROR) return FALSE;
    written = _lwrite(output, value, length);
    return !_lclose(output) && written == length;
}

int PASCAL WinMain(HINSTANCE current, HINSTANCE previous, LPSTR command, int show)
{
    static const char child_prefix[] = "TOOLS\\CHILD.EXE @";
    char path[128];
    char start_child[sizeof(path) + sizeof(child_prefix)];
    UINT length;
    (void)previous;
    (void)show;

    if (command[0] == '@') {
        if (lstrlen(command + 1) >= sizeof(path)) return 24;
        lstrcpy(path, command + 1);
        if (!has_dos_directory_entry(path)) return 28;
        if (!has_dos_signature(path, 'M', 'Z')) return 25;
        return write_result("CHILD.TXT", path) ? 0 : 26;
    }

    if (command[0]) {
        if (lstrlen(command) >= sizeof(path)) return 21;
        lstrcpy(path, command);
        if (!has_dos_signature(path, 'C', 'X')) return 21;
    }

    length = GetModuleFileName(current, path, sizeof(path));
    if (!length || length >= sizeof(path) || path[length]) return 20;
    if (!has_dos_signature(path, 'M', 'Z')) return 22;
    if (!write_result("ALIAS.TXT", path)) return 23;
    lstrcpy(start_child, child_prefix);
    lstrcpy(start_child + sizeof(child_prefix) - 1, path);
    return WinExec(start_child, SW_SHOWNORMAL) > 31 ? 0 : 27;
}
