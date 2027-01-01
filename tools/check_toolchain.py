"""Is this folder the compiler that made Petz 4.exe?  Only reads files; runs none of them.

    python tools/check_toolchain.py [folder]        (default: toolchain)

The folder and everything below it is searched, so copied CDs can be checked as they are.
Exit code 0: all that is needed is there and right.  1: something is wrong or missing.
2: the folder itself cannot be read.

Wanted: Visual C++ 6.0 Professional or Enterprise with Service Pack 3 (Rich header build 8447).
Sources of the numbers: docs/toolchain.md. 'git' is the git blob id: sha1(b"blob <size>\\0" + bytes).
"""
import hashlib
import os
import struct
import sys

SP3, RTM = "Service Pack 3", "original 1998 release, without service pack"
STATUS = {"ok": "RIGHT", "version": "LIKELY", "wrong": "WRONG", "unknown": "UNSURE", "missing": "MISSING"}
SKIP_DIRS = {".git", "node_modules", "$recycle.bin"}

# name: (what it is, right version or None, [(hash kind, hash, whose, is it right?)])
MUST = {
    "cl.exe": ("compiler driver", "12.0.8168.0", [
        ("sha256", "d9220fdfaf355c81f26e7b03c5dc628ec72ff81c99dc38ed98b1ad4bdbbb309c", "same file in both releases", True),
        ("git", "b6acabe67e8869f093e9697fa45c59965d3619ae", "same file in both releases", True)]),
    "c1.dll": ("C front end", "12.0.8472.0", [
        ("sha256", "d1b25d84da1d3d0d460996ea298488cb183b857e1b90628147983114ac4ab55f", SP3, True),
        ("git", "d30b9e38509cfaad149e0e375b361d3741c23b4b", SP3, True),
        ("sha256", "ee14a2603a1339f95db2e396751f7e51b50e421731229fb2416a01f974689d80", RTM, False)]),
    "c1xx.dll": ("C++ front end", "12.0.8472.0", [
        ("sha256", "28c355499c2f8090910624734faff31fe719a69a8aac7dd44b2ce64addf96ee2", SP3, True),
        ("git", "162a457e1f53f666f6dbde11023bb63b1bee1522", SP3, True),
        ("sha256", "4095e9e8de5ac4b13dbfe310abb8de711475b1a92c5f94375919947937f3237e", RTM, False)]),
    "c2.dll": ("code generator, the most important file", "12.0.8447.0", [
        ("sha256", "a0cc45f83fd0ed009aa4f43df5598105a1049ad9675de0b1089be7cce7d3c153", SP3, True),
        ("git", "2208e0c835c5c3690ea399c02a90aa3e2ed822c0", SP3, True),
        ("sha256", "45187b0b6288240f73272a7c61e6329c50048a76e57db3bb87b6f0229e09e27d", RTM, False)]),
    "link.exe": ("linker", "6.0.8447.0", [
        ("sha256", "9672e578fdfaa43bdb8e9c16071682988665cb90bba2904bf02f6a5576d8ffbc", SP3, True),
        ("git", "4a7f8fe052bc4775468abcfca448614b0954dbbe", SP3, True),
        ("sha256", "08d3a4c9701c8f6c871b2c48bd74d07422aa1f86e5d9a4ddb2c9bd6a88b857e7", RTM, False)]),
    "cvtres.exe": ("resource converter", "5.0.1736.1", [
        ("sha256", "83b602ed8e69e979fc9557f482a4a4c6c9a97b4ad67b879aedeacd2b09e5b20b", SP3, True),
        ("git", "e029f908976cb54510a081f32141191308f6878a", SP3, True),
        ("sha256", "5e8377423582f57a94432209405fc3a96615e1799cbfab62787bed6ff40f8fe5", RTM, False)]),
    "mspdb60.dll": ("helper of compiler and linker (on the CD in COMMON\\MSDEV98\\BIN)", "6.0.8168.0", [
        ("sha256", "7c90b80d42914562332e28c253415e72a80c6651003d08a9ffdc4ba6e27fc37c", "same file in both releases", True),
        ("git", "3d05a9bc645259c1b4b4aceee572e268325ff403", "same file in both releases", True)]),
    "msvcrt.lib": ("C runtime library", None, [
        ("git", "cf8dca4ab4ed809aa7ac59d7c43c58ccda802c54", SP3, True),
        ("git", "ebbb4847cb449c9da72b7614025b8a3c3f8ecbdb", RTM, False)]),
    "msvcirt.lib": ("old iostream library", None, [
        ("git", "c02a36ba4eb5c0c8e6563ae753f956d1633e478c", "same file in both releases", True)]),
    "oldnames.lib": ("old names of C functions", None, [
        ("git", "5632efd99a4e52c9b53c4464b6f940f6325031b7", "same file in both releases", True)]),
    "kernel32.lib": ("Windows library", None, [
        ("git", "5558c7ce0616314910fbf48078bab3dfa93450e2", "same file in both releases", True)]),
    "dxguid.lib": ("DirectX identifiers", None, [
        ("git", "0a31406325c95ffe4e94d680b22998149b81753d", "same file in both releases", True)]),
}
# No published hash that we know of: only whether the file is there.
HEADERS = {"windows.h": "Windows headers", "stdio.h": "C headers", "iostream.h": "old iostream headers",
           "dsound.h": "DirectSound header", "msacm.h": "sound compression header"}
NICE = {"lib.exe": "makes libraries", "rc.exe": "resource compiler (COMMON\\MSDEV98\\BIN)",
        "rcdll.dll": "part of rc.exe", "dumpbin.exe": "shows object files",
        "mfc42.lib": "MFC, only for Publisher.exe", "afxwin.h": "MFC headers, only for Publisher.exe"}
C2_BUILDS = {8168: RTM, 8447: SP3, 8799: "Service Pack 4", 8876: "Service Pack 4 with a test Processor Pack",
             8943: "Service Pack 4 with Processor Pack", 8966: "Service Pack 5",
             9044: "Service Pack 5 with Processor Pack", 9782: "Service Pack 6"}
MAJOR = {10: "Visual C++ 4", 11: "Visual C++ 5.0", 13: "Visual C++ .NET 2002/2003 or the Processor Pack",
         14: "Visual C++ 2005", 15: "Visual C++ 2008", 16: "Visual C++ 2010", 17: "Visual C++ 2012",
         18: "Visual C++ 2013", 19: "Visual C++ 2015 or later"}
RANK = ["ok", "version", "unknown", "wrong"]


def file_version(data):
    """The version number in the file's resources as text, or None. (VS_FIXEDFILEINFO.)"""
    at = data.find(struct.pack("<II", 0xFEEF04BD, 0x00010000))
    if data[:2] != b"MZ" or at < 0 or at + 16 > len(data):
        return None
    high, low = struct.unpack_from("<II", data, at + 8)
    return "%d.%d.%d.%d" % (high >> 16, high & 0xFFFF, low >> 16, low & 0xFFFF)


def describe_wrong(name, version):
    major, _, build, _ = (int(x) for x in version.split("."))
    if name == "c2.dll" and build in C2_BUILDS:
        return "this is from: " + C2_BUILDS[build]
    if name in ("cl.exe", "c1.dll", "c1xx.dll", "c2.dll") and major != 12:
        return "this is from: " + MAJOR.get(major, "another compiler")
    if name == "link.exe" and major != 6:
        return "this is not the linker of Visual C++ 6.0"
    if build == 8168 or (name == "cvtres.exe" and build == 1720):
        return "this is from: " + RTM
    if name == "cl.exe" and build == 8804:
        return "this is from Service Pack 4, 5 or 6"
    return "another version"


def judge(name, path):
    """(state, version, size, sha256, remark) of one file, compared with the entry in MUST."""
    with open(path, "rb") as f:
        data = f.read()
    version, sha = file_version(data), hashlib.sha256(data).hexdigest()
    have = {"sha256": sha, "git": hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()}
    _, wanted, known = MUST[name]
    for kind, value, whose, good in known:
        if have[kind] == value:
            return ("ok" if good else "wrong"), version, len(data), sha, "hash known: " + whose
    if wanted is None:
        return "unknown", version, len(data), sha, "hash not among the known ones"
    if version is None:
        return "wrong", version, len(data), sha, "no version number inside: not the genuine program"
    if version != wanted:
        return "wrong", version, len(data), sha, "wanted %s; %s" % (wanted, describe_wrong(name, version))
    return "version", version, len(data), sha, "version is right, but the hash is not the published one"


def search(folder, names):
    """{lower-case name: [paths]} for the names, anywhere below the folder."""
    found = {n: [] for n in names}
    for root, dirs, files in os.walk(folder):
        dirs[:] = sorted(d for d in dirs if d.lower() not in SKIP_DIRS)
        for f in files:
            if f.lower() in found:
                found[f.lower()].append(os.path.join(root, f))
    return found


def check(folder, out=print):
    found = search(folder, [*MUST, *HEADERS, *NICE, "msvcep.dll", "ml.exe", "vs6sp3_1.exe"])
    states, places = {}, {}

    out("Folder: " + os.path.abspath(folder))
    out("\nMust have:")
    for name, (what, _, _) in MUST.items():
        results = [(judge(name, p), p) for p in found[name]]
        if not results:
            states[name] = "missing"
            out("  %-8s %s: %s" % (STATUS["missing"], name, what))
            continue
        results.sort(key=lambda r: RANK.index(r[0][0]))
        states[name] = results[0][0][0]
        places[name] = {os.path.dirname(p) for r, p in results if r[0] == states[name]}
        seen = set()
        for (state, version, size, sha, remark), path in results:
            if sha in seen:
                continue
            seen.add(sha)
            out("  %-8s %s: %s" % (STATUS[state], name, what))
            out("           %s" % os.path.relpath(path, folder))
            out("           %s, %d bytes, sha256 %s" % ("version " + version if version else "no version number", size, sha))
            out("           " + remark)

    out("\nHeaders (only: are they there):")
    for name, what in HEADERS.items():
        states[name] = "ok" if found[name] else "missing"
        out("  %-8s %s: %s" % ("found" if found[name] else STATUS["missing"], name, what))

    out("\nNice to have (only: are they there):")
    for name, what in NICE.items():
        out("  %-8s %s: %s" % ("found" if found[name] else "not here", name, what))
    out("  %-8s ml.exe: assembler; the evidence says that it is not needed" % ("found" if found["ml.exe"] else "not here"))

    hints = []
    for path in found["msvcep.dll"]:
        # Service packs carry the code generator of the Professional and Enterprise editions under this name.
        state, version, _, _, remark = judge("c2.dll", path)
        text = "%s is the code generator under its name in the service pack (version %s; %s)." % (
            os.path.relpath(path, folder), version, remark)
        if state in ("ok", "version") and states["c2.dll"] not in ("ok", "version"):
            text += " This is the right one: copy it into the folder of cl.exe and call it c2.dll."
        hints.append(text)
    if found["vs6sp3_1.exe"] and states["c2.dll"] != "ok":
        hints.append("%s is the web edition of Service Pack 3, still packed. The missing c2.dll is in it as msvcep.dll."
                     % os.path.relpath(found["vs6sp3_1.exe"][0], folder))
    if states["c2.dll"] == "version":
        hints.append("c2.dll has the right version but unknown content. It may come from the Standard edition, which "
                     "does not optimise. A test compile tells: Rich ids 10 and 11 are right, 21 and 22 are Standard.")
    programs = ["cl.exe", "c1.dll", "c1xx.dll", "c2.dll", "link.exe", "cvtres.exe", "mspdb60.dll"]
    bad = [n for n, s in states.items() if s in ("wrong", "missing")]
    unsure = [n for n, s in states.items() if s in ("unknown", "version")]
    if not any(n in bad for n in programs) and not set.intersection(*(places[n] for n in programs)):
        hints.append("The right programs are here, but not together in one folder. They have to be, before compiling.")
    if hints:
        out("\nNotes:")
        for h in hints:
            out("  - " + h)

    out("")
    if bad:
        out("RESULT: NOT the compiler we need, or not complete. Wrong or missing: " + ", ".join(bad))
    elif unsure:
        out("RESULT: PROBABLY right, but not proven for: " + ", ".join(unsure))
    else:
        out("RESULT: RIGHT. All needed files are there.")
    return not bad and not unsure


def main(args):
    if len(args) > 1 or args[:1] in (["-h"], ["--help"]):
        print(__doc__)
        return 0 if len(args) == 1 else 2
    folder = args[0] if args else "toolchain"
    if not os.path.isdir(folder):
        print("No such folder: " + os.path.abspath(folder))
        return 2
    return 0 if check(folder) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
