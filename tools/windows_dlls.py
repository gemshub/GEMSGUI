"""Copies the DLL files that a Windows package of GEM-Selektor needs into its bin folder.

Usage: python windows_dlls.py <Gems3-app folder> <folder with DLL files> [more folders] [--system <folder>]

It reads the import tables of all .exe and .dll files of the package. A DLL that is not in the package and not part
of Windows is copied from the given folders, and its own needs are checked too. A DLL that is not found stops the
script with exit code 1, if the program or a file in the bin or platforms folder needs it. For other plugins it is a warning.
"""
import os
import re
import shutil
import struct
import sys

# These files come with the Visual C++ runtime, not with Windows. A build machine has them, a user's PC can lack them.
RUNTIME = re.compile(r"(vcruntime|msvcp|concrt|vcomp)\d+.*\.dll$")


def imported_dlls(path):
    """Names of the DLLs in the import table and in the delay-import table of a 64-bit or 32-bit file."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:2] != b"MZ":
        return set()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    n_sections, header_size = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    optional = pe + 24
    directories = optional + (112 if struct.unpack_from("<H", data, optional)[0] == 0x20B else 96)
    sections = [struct.unpack_from("<IIII", data, optional + header_size + 40 * i + 8) for i in range(n_sections)]

    def offset(address):
        for virtual_size, virtual_address, raw_size, raw_pointer in sections:
            if virtual_address <= address < virtual_address + max(virtual_size, raw_size):
                return address - virtual_address + raw_pointer
        raise ValueError(f"{path}: address {address:#x} is outside all sections")

    names = set()
    for index, entry_size, name_field in ((1, 20, 12), (13, 32, 4)):   # import table, delay-import table
        table = struct.unpack_from("<I", data, directories + 8 * index)[0]
        if not table:
            continue
        entry = offset(table)
        while name := struct.unpack_from("<I", data, entry + name_field)[0]:
            start = offset(name)
            names.add(data[start:data.index(b"\0", start)].decode("ascii").lower())
            entry += entry_size
    return names


def main(args):
    system = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32")
    if "--system" in args:
        i = args.index("--system")
        system = args[i + 1]
        del args[i:i + 2]
    if len(args) < 2:
        sys.exit(__doc__)
    app, sources = args[0], args[1:]
    bin_dir = os.path.join(app, "bin")

    in_system = {f.lower() for f in os.listdir(system)}
    available = {}
    for folder in reversed(sources):   # the first folder has priority
        available.update({f.lower(): os.path.join(folder, f) for f in os.listdir(folder) if f.lower().endswith(".dll")})
    todo = [os.path.join(r, f) for r, _, files in os.walk(app) for f in files if f.lower().endswith((".exe", ".dll"))]
    if not todo:
        sys.exit(f"no program files in {app}")
    in_package = {os.path.basename(p).lower() for p in todo}

    failed = False
    while todo:
        path = todo.pop()
        for name in sorted(imported_dlls(path) - in_package):
            if name.startswith(("api-ms-", "ext-ms-")) or (name in in_system and not RUNTIME.match(name)):
                continue
            user = os.path.relpath(path, app)
            if name in available:
                target = os.path.join(bin_dir, os.path.basename(available[name]))
                shutil.copy2(available[name], target)
                in_package.add(name)
                todo.append(target)
                print(f"copied {name} (for {user})")
            elif os.path.basename(os.path.dirname(path)).lower() in ("bin", "platforms"):
                print(f"ERROR: {name} not found (for {user})")
                failed = True
            else:
                print(f"warning: {name} not found (for {user}); this plugin does not work")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
