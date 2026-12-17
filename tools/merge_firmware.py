# PlatformIO extra script (post): merge bootloader + partition table + app
# into one full flash image, .pio/build/<env>/firmware.merged.bin.
#
# Used by the *_sim environments for Wokwi. The Heltec V3 has 8 MB of flash
# and the default_8MB.csv partition table: an application-only firmware.bin
# would run in Wokwi with Wokwi's own bootloader, its default partition table
# and 4 MB of flash, i.e. not the layout of the real board. The merged image
# uses the same images, offsets and flash settings as `pio run -t upload`.
# Approach from the Wokwi docs ("ESP32: application image vs. full image").
Import("env")
from os.path import join


def merge_firmware(source, target, env):
    board = env.BoardConfig()
    build_dir = env.subst("$BUILD_DIR")
    merged = join(build_dir, "firmware.merged.bin")
    esptool = join(env.PioPlatform().get_package_dir("tool-esptoolpy"), "esptool.py")
    images = [(offset, env.subst(path)) for offset, path in env.get("FLASH_EXTRA_IMAGES", [])]
    images.append((env.subst("$ESP32_APP_OFFSET"), str(target[0])))
    cmd = [
        '"$PYTHONEXE"', '"%s"' % esptool,
        "--chip", board.get("build.mcu", "esp32"),
        "merge_bin", "-o", '"%s"' % merged,
        "--flash_mode", board.get("build.flash_mode", "dio"),
        "--flash_size", board.get("upload.flash_size", "4MB"),
    ]
    for offset, path in images:
        cmd += [offset if isinstance(offset, str) else hex(offset), '"%s"' % path]
    # Plain Execute with the image list printed, so the offsets are visible
    # in a normal (non -v) build log.
    print("Merging firmware images: %s" % ", ".join("%s=%s" % (o if isinstance(o, str) else hex(o), p.split("/")[-1]) for o, p in images))
    print("Merging firmware images into %s" % merged)
    if env.Execute(" ".join(cmd)) != 0:
        env.Exit(1)


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_firmware)
