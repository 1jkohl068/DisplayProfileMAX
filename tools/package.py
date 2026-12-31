"""Package a clean source tree plus the corresponding Windows build."""
from hashlib import sha256
from pathlib import Path
import re
import sys
import zipfile


def metadata(src):
    header = (src / "release.h").read_text()
    match = re.search(r'currentVersion\[\] = "((?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*))(?:-rc\.([1-9][0-9]{0,4}))?"', header)
    if not match:
        raise ValueError("Invalid release.h version")
    version = match[1]
    rc = int(match[2] or 0)
    if rc > 65535:
        raise ValueError("Invalid candidate number")
    full = version + (f"-rc.{rc}" if rc else "")
    numeric = version + "." + str(rc)
    beta = not rc and version.startswith("0.")
    title = ("Beta " if beta else "") + version + (f" RC{rc}" if rc else "")
    for name, marker in [
        ("ui.rc", 'VALUE "ProductVersion","' + title + '"'),
        ("ui.rc", 'VALUE "FileVersion","' + (numeric if rc else version) + '"'),
        ("ui.rc", "FILEVERSION " + numeric.replace(".", ",")),
        ("ui.rc", "PRODUCTVERSION " + numeric.replace(".", ",")),
        ("app.manifest", 'version="' + numeric + '"'),
        ("editor.cpp", "DisplayProfile MAX " + title),
        ("setup.rc", "DisplayProfile MAX " + title + " Setup"),
        ("updater.h", 'DisplayProfileMAX/' + full + '"'),
        ("diagnostics.h", 'Core ' + full + ' started'),
    ]:
        if marker not in (src / name).read_text():
            raise ValueError("Check version metadata in " + name)
    notes = "RELEASE-" + full + ".md"
    if not (src / notes).read_text().strip():
        raise ValueError("Empty release notes")
    return "v" + full + ("-beta" if beta else ""), title, notes


def archive(path, files):
    with zipfile.ZipFile(path, "w") as z:
        for name, data in sorted(files.items()):
            entry = zipfile.ZipInfo(name, (2000, 1, 1, 0, 0, 0))
            entry.create_system = 3
            entry.external_attr = 0o100644 << 16
            z.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(path) as z:
        if z.testzip() or set(z.namelist()) != set(files):
            raise ValueError("Archive verification failed")


def package(src, build, out):
    tag, title, notes = metadata(src)
    out.mkdir()
    prefix = "DisplayProfileMAX-" + title.replace(" ", "-")
    installer = "DisplayProfileMAXSetup.exe"
    apps = ["DisplayProfileMAX.exe", "DisplayProfileMAX.UI.exe"]
    binaries = {name: (build / name).read_bytes() for name in [installer, *apps]}
    for name, payload in binaries.items():
        if not payload.startswith(b"MZ") or title.encode("utf-16le") not in payload:
            raise ValueError("Check binary version in " + name)
        if name in apps and binaries[installer].count(payload) != 1:
            raise ValueError("Installer payload mismatch for " + name)
        (out / name).write_bytes(payload)
    sources = {"source/" + p.relative_to(src).as_posix(): p.read_bytes()
               for p in src.rglob("*") if p.is_file()}
    docs = {f: sources["source/" + f] for f in
            ["README.md", "LICENSE", "NOTICE", "SECURITY.md", "PERMISSIONS.md", "BUILDING.md", notes]}
    archive(out / (prefix + "-source.zip"), sources)
    archive(out / (prefix + "-win64.zip"), {**docs, **sources, installer: binaries[installer]})
    archive(out / (prefix + "-portable-win64.zip"),
            {**docs, "Portable.txt": (src / "Portable.txt").read_bytes(),
             **{name: binaries[name] for name in apps}})
    manifest = "".join(sha256(p.read_bytes()).hexdigest() + "  " + p.name + "\n"
                       for p in sorted(out.iterdir()))
    (out / "SHA256SUMS").write_text(manifest)
    print(tag, manifest, sep="\n")


if __name__ == "__main__":
    if sys.argv[1:] == ["--tag"]:
        print(metadata(Path("."))[0])
    else:
        package(*(Path(arg) for arg in sys.argv[1:]))
