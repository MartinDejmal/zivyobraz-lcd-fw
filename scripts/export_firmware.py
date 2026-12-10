"""
Post-build: export the firmware of the current env to firmware/<env>/.

  zivyobraz-lcd_<env>_v<ver>.bin        application only (OTA / web update)
  zivyobraz-lcd_<env>_v<ver>_full.bin   bootloader + partitions + app merged,
                                        flash at offset 0x0 (esptool, web flasher)
  manifest.json                         ESP Web Tools manifest for the _full.bin

Runs automatically after every `pio run`, so `pio run` (all default_envs)
gives one ready-to-flash set per board.
"""

import json
import os
import shutil
import subprocess

Import("env")  # noqa: F821  (provided by PlatformIO/SCons)

FW_PREFIX = "zivyobraz-lcd"

CHIP_FAMILY = {
    "esp32": "ESP32",
    "esp32s2": "ESP32-S2",
    "esp32s3": "ESP32-S3",
    "esp32c3": "ESP32-C3",
    "esp32c6": "ESP32-C6",
}


def _define(name, default=""):
    for item in env.get("CPPDEFINES", []):
        if isinstance(item, (list, tuple)) and len(item) == 2 and item[0] == name:
            return str(item[1]).replace("\\", "").strip('"')
    return default


def _esptool_cmd():
    python = env.subst("$PYTHONEXE")
    legacy = os.path.join(env.subst("$PROJECT_PACKAGES_DIR"), "tool-esptoolpy", "esptool.py")
    if os.path.isfile(legacy):
        return [python, legacy]
    return [python, "-m", "esptool"]  # pioarduino installs esptool into its penv


def export_firmware(source, target, env):
    env_name = env.subst("$PIOENV")
    build_dir = env.subst("$BUILD_DIR")
    project_dir = env.subst("$PROJECT_DIR")
    mcu = env.BoardConfig().get("build.mcu", "esp32").lower()
    version = _define("ZO_FW_VERSION", "dev")

    out_dir = os.path.join(project_dir, "firmware", env_name)
    os.makedirs(out_dir, exist_ok=True)
    base = f"{FW_PREFIX}_{env_name}_v{version}"

    app_src = os.path.join(build_dir, env.subst("${PROGNAME}.bin"))
    app_dst = os.path.join(out_dir, base + ".bin")
    shutil.copyfile(app_src, app_dst)

    # bootloader / partitions / boot_app0 as PlatformIO itself would flash them
    parts = []
    for offset, path in env.get("FLASH_EXTRA_IMAGES", []):
        parts += [env.subst(offset), env.subst(path)]
    parts += [env.subst(env.get("ESP32_APP_OFFSET", "0x10000")), app_src]

    full_name = base + "_full.bin"
    full_dst = os.path.join(out_dir, full_name)
    cmd = _esptool_cmd() + [
        "--chip", mcu, "merge_bin", "-o", full_dst,
        "-fm", "keep", "-ff", "keep", "-fs", "keep",
    ] + parts
    try:
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    except Exception as exc:  # keep the build green, the app .bin is already there
        print(f"export_firmware: merge_bin failed ({exc}); only {os.path.basename(app_dst)} exported")
        full_name = None

    if full_name:
        manifest = {
            "name": f"Živý obraz LCD ({env_name})",
            "version": version,
            "new_install_prompt_erase": True,
            "builds": [{
                "chipFamily": CHIP_FAMILY.get(mcu, mcu.upper()),
                "parts": [{"path": full_name, "offset": 0}],
            }],
        }
        with open(os.path.join(out_dir, "manifest.json"), "w", encoding="utf-8") as f:
            json.dump(manifest, f, ensure_ascii=False, indent=2)

    print(f"Firmware exported -> firmware/{env_name}/{base}[_full].bin")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", export_firmware)
