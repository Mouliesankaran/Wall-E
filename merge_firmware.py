Import("env")
import os

def merge_bin(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    bootloader = os.path.join(build_dir, "bootloader.bin")
    partitions = os.path.join(build_dir, "partitions.bin")
    firmware = os.path.join(build_dir, "firmware.bin")
    littlefs = os.path.join(build_dir, "littlefs.bin")
    merged = os.path.join(build_dir, "firmware.merged.bin")

    framework_dir = env.PioPlatform().get_package_dir("framework-arduinoespressif32")
    boot_app0 = os.path.join(framework_dir, "tools", "partitions", "boot_app0.bin")

    esptool_dir = env.PioPlatform().get_package_dir("tool-esptoolpy")
    esptool = os.path.join(esptool_dir, "esptool.py")

    cmd = [
        env.subst("$PYTHONEXE"), esptool,
        "--chip", "esp32",
        "merge_bin",
        "-o", merged,
        "--flash_mode", "dio",
        "--flash_freq", "40m",
        "--flash_size", "4MB",
        "0x1000", bootloader,
        "0x8000", partitions,
        "0xe000", boot_app0,
        "0x10000", firmware,
    ]

    if os.path.exists(littlefs):
        cmd.extend(["0x290000", littlefs])
        print("[Wokwi] Including littlefs.bin at 0x290000 in firmware.merged.bin")
    else:
        print("[Wokwi] Note: littlefs.bin not found yet; run 'pio run -e wokwi -t buildfs' then 'pio run -e wokwi'")

    env.Execute(" ".join(f'"{c}"' if " " in c else c for c in cmd))

env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_bin)
