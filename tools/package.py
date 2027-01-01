
from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

VERSION = "1.0.0"
SDK = Path(__file__).resolve().parent.parent
OUTPUT = SDK.parent
BIN = SDK / "out" / "sd"
FILES = ("RKEDEMO", "VIDEO", "GFX", "SPRITES", "MAP", "SOUND", "RANDOM", "PROFILE", "SDFILE", "HELLO")
SOURCE_DIRS = ("src", "include", "examples", "tools", "doc", "tmpl")
SD_README = """RK ENGINE 1.0 / Radio-86RK / Morozov SD BIOS
Author: Maksim Pashkevich.

Copy these RK files into one SD folder; start RKEDEMO.RK.
UP/DOWN selects a mode, ENTER starts it, AR2 goes back.
The demo stores score in RKE0.SAV and RKE1.SAV.
SDFILE.RK checks the BIOS in this folder using RKECHK.TMP
and RKECHK.DAT. PROFILE.RK uses the shared /PROFILE folder.

The developer kit includes source code and the Russian manual.
Credit: Made with RK Engine by Maksim Pashkevich.
"""

def payload(name):
    file = BIN / (name + ".RK")
    data = file.read_bytes()
    start = int.from_bytes(data[:2], "big")
    end = int.from_bytes(data[2:4], "big")
    if start != 0 or len(data) != (end - start + 1) + 9 or end >= 0x71F3:
        raise ValueError(f"Bad RK image: {file}")
    return file

def checked_zip(file, write):
    with ZipFile(file, "w", ZIP_DEFLATED, compresslevel=9) as archive:
        write(archive)
    with ZipFile(file) as archive:
        if archive.testzip() is not None:
            raise ValueError(f"Bad ZIP: {file}")
    print(f"{file.name}  {file.stat().st_size} bytes  SHA256 {sha256(file.read_bytes()).hexdigest()}")

def developer(archive):
    prefix = f"RK-Engine-{VERSION}"
    paths = [SDK / "README.md", SDK / "LICENSE.md"]
    for part in SOURCE_DIRS:
        paths += sorted(p for p in (SDK / part).rglob("*") if p.is_file() and "__pycache__" not in p.parts)
    paths += sorted(p for p in (SDK / "out" / "x80cc").iterdir() if p.suffix in {".h", ".asm"})
    for f in paths:
        archive.write(f, Path(prefix) / f.relative_to(SDK))

def sd(archive):
    for name in FILES:
        f = payload(name)
        archive.write(f, f.name)
    archive.writestr("README.TXT", SD_README.replace("\n", "\r\n"))
    archive.write(SDK / "LICENSE.md", "LICENSE.md")

if __name__ == "__main__":
    checked_zip(OUTPUT / f"RK-ENGINE-{VERSION}-SDK.zip", developer)
    checked_zip(OUTPUT / f"RK-ENGINE-{VERSION}-SD.zip", sd)
