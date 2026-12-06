import argparse
import json
from pathlib import Path
import re
import subprocess
import sys


def readelf(path, *options):
    return subprocess.check_output(["readelf", "-W", *options, str(path)], text=True)


def symbols(path):
    result = []
    for line in readelf(path, "--dyn-syms").splitlines():
        parts = line.split()
        if len(parts) >= 8 and parts[0].endswith(":") and parts[0][:-1].isdigit():
            result.append((parts[4], parts[6], parts[7].split("@", 1)[0]))
    return result


def main():
    parser = argparse.ArgumentParser(description="Check ARM64 native imports against an Android NDK API surface.")
    parser.add_argument("library", type=Path)
    parser.add_argument("--ndk", required=True, type=Path)
    parser.add_argument("--api", type=int, default=28)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if "AArch64" not in readelf(args.library, "-h"):
        parser.error("Expected an ARM64 Android shared library")
    dynamic = readelf(args.library, "-d")
    dependencies = re.findall(r"\(NEEDED\).*\[([^]]+)\]", dynamic)
    stubs = args.ndk / "toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android" / str(args.api)
    exports = set()
    missing_libraries = []
    for name in dependencies:
        stub = stubs / name
        if not stub.is_file():
            missing_libraries.append(name)
            continue
        exports.update(name for bind, section, name in symbols(stub)
                       if section != "UND" and bind in ("GLOBAL", "WEAK"))
    imports = {name for bind, section, name in symbols(args.library)
               if section == "UND" and bind == "GLOBAL"}
    missing_symbols = sorted(imports - exports)
    text_relocations = "(TEXTREL)" in dynamic or re.search(r"\(FLAGS\).*TEXTREL", dynamic) is not None
    passed = not missing_libraries and not missing_symbols and not text_relocations
    report = {"library": str(args.library), "abi": "arm64-v8a", "api": args.api,
              "needed": dependencies, "strong_imports": len(imports),
              "missing_libraries": missing_libraries, "missing_symbols": missing_symbols,
              "text_relocations": text_relocations, "passed": passed}
    encoded = json.dumps(report, indent=2) + "\n"
    if args.output:
        args.output.write_text(encoded)
    print(encoded, end="")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
