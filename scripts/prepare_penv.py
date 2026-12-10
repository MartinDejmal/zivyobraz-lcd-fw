"""
Prepare PlatformIO's Python environment (.platformio/penv) for pioarduino
BEFORE `pio run` starts. Called by build_firmware.bat with the penv python.

Why: the pioarduino platform checks its Python dependencies at the start of
every build and installs what is missing with `uv pip install`. On Windows
that runs while pio.exe from the same penv is running, so locked files
(pio.exe, loaded .pyd modules) cannot be replaced - the build stops with
"Failed to install Python dependencies into penv" and the penv can be left
half-installed. Doing the same check and install here, while pio is not
running, avoids that.

The dependency list and the check are taken from the installed platform
itself (builder/penv_setup.py), so this keeps working when the platform
version changes. Before the platform is downloaded (very first build) a
built-in list for pioarduino 55.03.313 is used.

Exit codes: 0 = nothing to do, 10 = installed something, 1 = failed.
"""

import glob
import json
import os
import re
import shutil
import subprocess
import sys

FALLBACK_DEPS = {  # pioarduino 55.03.313, builder/penv_setup.py python_deps
    "pioarduino": ">=6.2.0",
    "littlefs-python": ">=0.16.0",
    "fatfs-ng": ">=0.1.14",
    "pyyaml": ">=6.0.2",
    "rich-click": ">=1.8.6",
    "zopfli": ">=0.2.2",
    "intelhex": ">=2.3.0",
    "rich": ">=14.0.0",
    "cryptography": ">=46.0.7,<47.0.0",
    "certifi": ">=2025.8.3",
    "ecdsa": ">=0.19.1",
    "bitstring": ">=4.3.1",
    "reedsolo": ">=1.5.3,<1.8",
    "esp-idf-size": ">=2.3.1",
    "esp-coredump": ">=1.17.1",
    "pyelftools": ">=0.32",
}
EXTRA_DEPS = {"pio-lock": ">=0.4.3", "charset-normalizer": ">=3.0"}  # also installed by the platform / needed by requests

PENV = os.path.dirname(os.path.dirname(os.path.abspath(sys.executable)))
SCRIPTS = os.path.join(PENV, "Scripts" if os.name == "nt" else "bin")
UV = os.path.join(SCRIPTS, "uv.exe" if os.name == "nt" else "uv")
PIO_HOME = os.path.dirname(PENV)


def find_penv_setup(platform_version):
    """builder/penv_setup.py of the installed espressif32 platform matching the version."""
    for pj in glob.glob(os.path.join(PIO_HOME, "platforms", "espressif32*", "platform.json")):
        try:
            with open(pj, encoding="utf-8") as f:
                version = json.load(f).get("version", "")
        except (OSError, ValueError):
            continue
        if platform_version and version != platform_version:
            continue
        candidate = os.path.join(os.path.dirname(pj), "builder", "penv_setup.py")
        if os.path.isfile(candidate):
            return candidate, version
    return None, None


def platform_deps_and_check(path):
    """python_deps and get_packages_to_install() exactly as the platform defines them."""
    src = open(path, encoding="utf-8").read()
    ns = {"__file__": path, "__name__": "penv_setup_probe"}
    head = src.split("\ndef ", 1)[0]  # imports + module constants incl. python_deps
    exec(compile(head, path, "exec"), ns)
    m = re.search(r"\ndef get_packages_to_install\(.*?(?=\ndef )", src, re.S)
    exec(compile(m.group(0), path, "exec"), ns)
    return dict(ns["python_deps"]), ns["get_packages_to_install"]


def platform_version_from_ini():
    ini = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "platformio.ini")
    try:
        m = re.search(r"releases/download/([0-9][0-9.\-]*)/platform-espressif32", open(ini, encoding="utf-8").read())
        return m.group(1) if m else ""
    except OSError:
        return ""


def broken_or_duplicate():
    """Packages left half-installed by an interrupted install: several *.dist-info
    for one name, a dist-info without METADATA, or a module that does not import."""
    site = os.path.join(PENV, "Lib", "site-packages") if os.name == "nt" else None
    if site is None:
        import sysconfig
        site = sysconfig.get_paths()["purelib"]
    seen, bad = {}, set()
    for d in glob.glob(os.path.join(site, "*.dist-info")):
        base = os.path.basename(d)[: -len(".dist-info")]
        name = re.split(r"-\d", base, maxsplit=1)[0].replace("_", "-").lower()
        if not os.path.isfile(os.path.join(d, "METADATA")):
            # Leftover of an interrupted install: no METADATA (and usually no RECORD),
            # so neither pip nor uv can uninstall it. It is only an empty record - remove it.
            print(f"Mazu poskozeny zaznam balicku: {os.path.basename(d)}")
            shutil.rmtree(d, ignore_errors=True)
            bad.add(name)
            continue
        seen.setdefault(name, []).append(d)
    bad.update(n for n, ds in seen.items() if len(ds) > 1)
    for name, module in (("certifi", "certifi"), ("charset-normalizer", "charset_normalizer")):
        try:
            __import__(module)
        except Exception:
            bad.add(name)
    return sorted(bad)


def installed_packages():
    out = subprocess.run([UV, "pip", "list", f"--python={sys.executable}", "--format=json"],
                         capture_output=True, text=True, encoding="utf-8", timeout=300)
    if out.returncode != 0:
        print(out.stderr.strip())
        return None
    from platformio.package.version import pepver_to_semver
    return {p["name"].lower(): pepver_to_semver(p["version"]) for p in json.loads(out.stdout or "[]")}


def main():
    platform_version = sys.argv[1] if len(sys.argv) > 1 else platform_version_from_ini()
    path, found_version = find_penv_setup(platform_version)

    deps, check = None, None
    if path:
        try:
            deps, check = platform_deps_and_check(path)
        except Exception as exc:  # broken penv (e.g. platformio not importable)
            print(f"prepare_penv: cannot evaluate {path}: {exc}")
    if deps is None:
        deps = dict(FALLBACK_DEPS)
    deps.update(EXTRA_DEPS)

    to_install = None
    if check is not None and os.path.isfile(UV):
        try:
            inst = installed_packages()
            if inst is not None:
                to_install = list(check(deps, inst))
        except Exception as exc:
            print(f"prepare_penv: package check failed: {exc}")
    if to_install is None:
        # Cannot evaluate precisely (first build, broken penv): make sure imports work.
        try:
            import certifi, charset_normalizer, platformio.package.download  # noqa: F401
            import importlib.metadata as md
            missing = [n for n in deps if not _has(md, n)]
        except Exception:
            missing = list(deps)
        to_install = missing

    repair = [n for n in broken_or_duplicate() if n not in to_install]
    if repair:
        print(f"Opravuji poskozene balicky v penv: {', '.join(repair)}")
        if os.path.isfile(UV):
            cmd = [UV, "pip", "install", f"--python={sys.executable}"]
            for n in repair:
                cmd += ["--reinstall-package", n]
            cmd += [f"{n}{deps[n]}" if n in deps else n for n in repair]
        else:
            cmd = [sys.executable, "-m", "pip", "install", "--force-reinstall", "--no-deps"] + repair
        print(" ".join(cmd))
        if subprocess.call(cmd) != 0:
            return 1

    if not to_install:
        return 10 if repair else 0

    specs = [deps[p] if deps[p].startswith(("http://", "https://", "git+", "file://")) else f"{p}{deps[p]}"
             for p in to_install]
    src = f"platform {found_version}" if path else "built-in list"
    print(f"Pripravuji prostredi PlatformIO pro pioarduino ({src}): {', '.join(to_install)}")
    if os.path.isfile(UV):
        cmd = [UV, "pip", "install", f"--python={sys.executable}", "--upgrade"] + specs
    else:
        cmd = [sys.executable, "-m", "pip", "install", "--upgrade"] + specs
    print(" ".join(cmd))
    rc = subprocess.call(cmd)
    return 10 if rc == 0 else 1


def _has(md, name):
    try:
        md.version(name)
        return True
    except md.PackageNotFoundError:
        return False


if __name__ == "__main__":
    sys.exit(main())
