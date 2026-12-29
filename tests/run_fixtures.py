#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run the authored NE fixtures through the Windows 16-bit console frontend."""

import argparse
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


PAYLOAD = b"This payload was written by a Windows 16-bit guest.\r\n"
CHILD_TAIL = b'alpha "two words"'
ALIAS_FIXTURE = "module_alias_fixture"
CATALOG_NAME = "99_catalog_prefix_for_windows16_INSTALLER.EXE"
COLLISION_BYTES = b"CX: a real file already owns this short name.\r\n"
DOS_EXECUTABLE = re.compile(rb"C:\\([A-Z0-9!#$%&'()@^_`{}~+-]{1,8}\.EXE)", re.IGNORECASE)
CASES = (
    ("messagebox_name", b"\r", 0, "Hello from a linked 16-bit guest.", "fixture", None),
    ("messagebox_ordinal", b"\r", 0, "Hello from a linked 16-bit guest.", "fixture", None),
    ("watcom_fixture", b"\r", 0, "WinMain with standard Watcom startup.", "Watcom", None),
    ("messagebox_choice", b"y", 0, "Choose Yes to continue or No to exit.", "choice", None),
    ("messagebox_choice", b"n", 7, "Choose Yes to continue or No to exit.", "choice", None),
    ("messagebox_choice", b"\r", 7, "Choose Yes to continue or No to exit.", "choice", None),
    ("fixture_setup", b"y", 0, "Install the Win16 fixture payload?", "Setup", PAYLOAD),
    ("fixture_setup", b"n", 7, "Install the Win16 fixture payload?", "Setup", None),
    ("video_bios", b"\r", 0, "Win16 VGA BIOS and Windows multiplex queries verified.", "video BIOS", None),
    ("bitmap_fixture", b"\r", 0, "Win16 bitmap loading, selection, and deletion verified.", "bitmap", None),
)


def run_guest(emulator, fixtures, work, name, keys=None, script_args=(), *, guest_name=None, guest_arguments=()):
    work.mkdir(exist_ok=True)
    source = fixtures / f"{name}.exe"
    guest = work / (guest_name or source.name)
    shutil.copyfile(source, guest)
    return subprocess.run(
        [str(emulator), "--workdir", str(work), *script_args, str(guest), *guest_arguments],
        cwd=work,
        input=keys,
        stdin=subprocess.DEVNULL if keys is None else None,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=60,
        check=False,
    )


def check_payload(work, expected, name="fixture.txt"):
    outputs = [entry for entry in work.iterdir() if entry.name.casefold() == name]
    if expected is None:
        return not outputs
    return len(outputs) == 1 and outputs[0].is_file() and outputs[0].read_bytes() == expected


def check_winexec(emulator, fixtures, temporary):
    script = (Path(__file__).parents[2] / "_mylibs" / "xxdebugscript" / "debugscripts" / "NE" / "test_winexec_dialog.ds").resolve(strict=True)
    child = fixtures / "winexec_child.exe"
    script_args = ("--script", str(script))
    cases = (
        ("console-yes", "winexec_parent", b"y", (), CHILD_TAIL),
        ("script-no", "winexec_parent", None, script_args, None),
        ("script-yes", "winexec_parent", None, (*script_args, "--script-options", "INSTALL=true"), CHILD_TAIL),
        ("cooperative", "winexec_cooperative", b"y", (), CHILD_TAIL),
        ("cooperative-timer", "winexec_timer_parent", b"y", (), CHILD_TAIL),
    )
    passed_all = True
    for mode, fixture, keys, args, expected in cases:
        work = temporary / ("winexec-" + mode)
        tools = work / "TOOLS"
        tools.mkdir(parents=True)
        shutil.copyfile(child, tools / "CHILD.EXE")
        result = run_guest(emulator, fixtures, work, fixture, keys, args)
        console = result.stdout.decode("utf-8", errors="replace")
        passed = (
            result.returncode == 0
            and "WinExec child fixture" in console
            and "Allow the guest child to write its payload?" in console
            and check_payload(work, expected, "child.txt")
            and check_payload(tools, None, "child.txt")
        )
        print(f"{'PASS' if passed else 'FAIL'} WinExec {mode} exit={result.returncode}")
        if not passed:
            print(console)
            passed_all = False

    outside = temporary / "winexec-traversal"
    outside.mkdir()
    work = outside / "sandbox"
    shutil.copyfile(child, outside / "CHILD.EXE")
    result = run_guest(emulator, fixtures, work, "winexec_traversal")
    passed = (
        result.returncode == 0
        and b"WinExec child fixture" not in result.stdout
        and check_payload(work, None, "child.txt")
        and check_payload(outside, None, "child.txt")
    )
    print(f"{'PASS' if passed else 'FAIL'} WinExec traversal refusal exit={result.returncode}")
    if not passed:
        print(result.stdout.decode("utf-8", errors="replace"))
    return passed_all and passed


def check_module_alias_case(emulator, fixtures, temporary, mode, guest_name, collision=None):
    work = temporary / ("module-name-" + mode)
    tools = work / "TOOLS"
    tools.mkdir(parents=True)
    source = fixtures / f"{ALIAS_FIXTURE}.exe"
    original = source.read_bytes()
    child = tools / "CHILD.EXE"
    child.write_bytes(original)
    if collision:
        (work / collision).write_bytes(COLLISION_BYTES)
    result = run_guest(emulator, fixtures, work, ALIAS_FIXTURE, guest_name=guest_name,
                       guest_arguments=(collision,) if collision else ())

    marker = next((entry for entry in work.iterdir() if entry.name.casefold() == "alias.txt"), None)
    reported_path = marker.read_bytes() if marker and marker.is_file() else b""
    match = DOS_EXECUTABLE.fullmatch(reported_path)
    alias = match.group(1).decode("ascii") if match else None
    expected_names = {guest_name.casefold(), "tools", "alias.txt", "child.txt"}
    if collision:
        expected_names.add(collision.casefold())
    passed = (
        result.returncode == 0
        and alias is not None
        and (mode != "short" or alias.casefold() == guest_name.casefold())
        and (not collision or (alias.casefold() != collision.casefold() and (work / collision).is_file() and
                               (work / collision).read_bytes() == COLLISION_BYTES))
        and check_payload(work, reported_path, "child.txt")
        and {entry.name.casefold() for entry in work.iterdir()} == expected_names
        and (work / guest_name).is_file() and (work / guest_name).read_bytes() == original
        and child.is_file() and child.read_bytes() == original
    )
    print(f"{'PASS' if passed else 'FAIL'} Win16 module name {mode} path={reported_path!r} exit={result.returncode}")
    if not passed:
        print(result.stdout.decode("utf-8", errors="replace"))
    return passed, alias


def check_module_alias(emulator, fixtures, temporary):
    short_passed, _ = check_module_alias_case(emulator, fixtures, temporary, "short", "PLAIN.EXE")
    alias_passed, alias = check_module_alias_case(emulator, fixtures, temporary, "catalog", CATALOG_NAME)
    if alias is None:
        print("FAIL Win16 module name collision needs a short catalog alias")
        return False
    collision_passed, _ = check_module_alias_case(emulator, fixtures, temporary, "collision", CATALOG_NAME, alias)
    return short_passed and alias_passed and collision_passed


def check_drive_mounts(emulator, fixtures, temporary):
    root = temporary / "drive-mounts"
    work = root / "c"
    first = root / "d"
    second = root / "e"
    (first / "SUB").mkdir(parents=True)
    second.mkdir()
    (first / "SUB" / "SOURCE.TXT").write_bytes(b"D")
    (second / "SECOND.TXT").touch()
    (root / "OUTSIDE.TXT").write_bytes(b"outside the guest")

    baseline = run_guest(emulator, fixtures, work, "drive_mount_fixture")
    if baseline.returncode != 0:
        print(baseline.stdout.decode("utf-8", errors="replace"))
        print(f"FAIL Win16 default drive isolation exit={baseline.returncode}")
        return False
    print("PASS Win16 default drive isolation")

    args = ("--mount", f"D={first}", "--mount", f"E={second}")
    mounted = run_guest(emulator, fixtures, work, "drive_mount_fixture", script_args=args)
    passed = (
        mounted.returncode == 0
        and check_payload(first / "SUB", b"D", "copied.txt")
        and check_payload(work, None, "copied.txt")
        and check_payload(second, None, "copied.txt")
        and (root / "OUTSIDE.TXT").read_bytes() == b"outside the guest"
    )
    print(f"{'PASS' if passed else 'FAIL'} Win16 mounted drives exit={mounted.returncode}")
    if not passed:
        print(mounted.stdout.decode("utf-8", errors="replace"))
    return passed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("emulator", type=Path, help="CXWindows16Emulator console executable")
    parser.add_argument("fixtures", type=Path, help="output directory from build_fixtures.ps1")
    options = parser.parse_args()
    emulator = options.emulator.resolve(strict=True)
    fixtures = options.fixtures.resolve(strict=True)
    failed = False
    with tempfile.TemporaryDirectory(prefix="cxwindows16-fixtures-") as temporary:
        for index, (name, keys, status, message, title, payload) in enumerate(CASES):
            work = Path(temporary) / str(index)
            if name == "video_bios":
                work.mkdir()
                for filename in ("DTAC1.TXT", "DTAC2.TXT", "DTAN.DAT"):
                    (work / filename).touch()
            result = run_guest(emulator, fixtures, work, name, keys)
            console = result.stdout.decode("utf-8", errors="replace")
            passed = (
                result.returncode == status
                and f"CXWindows16Emulator {title}" in console
                and message in console
                and check_payload(work, payload)
            )
            print(f"{'PASS' if passed else 'FAIL'} {name} {keys!r} exit={result.returncode}")
            if not passed:
                print(console)
                failed = True

        script = (Path(__file__).parents[2] / "_mylibs" / "xxdebugscript" / "debugscripts" / "NE" / "test_install_fixture.ds").resolve(strict=True)
        for install in (False, True):
            work = Path(temporary) / ("script-install" if install else "script-decline")
            args = ["--script", str(script)]
            if install:
                args.extend(("--script-options", "INSTALL=true"))
            result = run_guest(emulator, fixtures, work, "fixture_setup", script_args=args)
            passed = result.returncode == 0 and check_payload(work, PAYLOAD if install else None)
            print(f"{'PASS' if passed else 'FAIL'} fixture_setup script INSTALL={install} host exit={result.returncode}")
            if not passed:
                print(result.stdout.decode("utf-8", errors="replace"))
                failed = True
        if not check_winexec(emulator, fixtures, Path(temporary)):
            failed = True
        if not check_module_alias(emulator, fixtures, Path(temporary)):
            failed = True
        if not check_drive_mounts(emulator, fixtures, Path(temporary)):
            failed = True

        script = (Path(__file__).parents[2] / "_mylibs" / "xxdebugscript" / "debugscripts" / "NE" / "test_resource_fixture.ds").resolve(strict=True)
        work = Path(temporary) / "resource-dialog"
        result = run_guest(emulator, fixtures, work, "resource_fixture", script_args=("--script", str(script)))
        print(f"{'PASS' if result.returncode == 0 else 'FAIL'} Resource dialog headless exit={result.returncode}")
        if result.returncode != 0:
            print(result.stdout.decode("utf-8", errors="replace"))
            failed = True

        work = Path(temporary) / "paint"
        result = run_guest(emulator, fixtures, work, "paint_fixture")
        passed = result.returncode == 0 and check_payload(work, b"paint checks finished, failures 0\r\n", "paint.txt")
        print(f"{'PASS' if passed else 'FAIL'} Window painting exit={result.returncode}")
        if not passed:
            for entry in work.glob("[Pp][Aa][Ii][Nn][Tt].[Tt][Xx][Tt]"):
                print(entry.read_text(errors="replace"))
            failed = True

        work = Path(temporary) / "resource-dialog-enter"
        result = run_guest(emulator, fixtures, work, "resource_fixture", b"\r")
        # Without the scripted edit the guest receives Continue and rejects the empty destination.
        passed = result.returncode == 11 and all(text in result.stdout for text in (
            b"Win16 destination fixture", b"Select the guest destination.", b"[100] Edit field", b"[10] Continue",
        ))
        print(f"{'PASS' if passed else 'FAIL'} Resource dialog console Enter exit={result.returncode}")
        if not passed:
            print(result.stdout.decode("utf-8", errors="replace"))
            failed = True
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
