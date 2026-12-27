[Amadeus ESP32](../README.md) / Build guide

# Build and customize Amadeus

This repository tracks the files that differ from upstream. [prepare.py](../prepare.py) clones xiaozhi-esp32 v2.6.1, verifies commit `275a70764fb24fb7c9bd0e2aee5112d51a313902` and copies [overlay](../overlay) over the checkout. It stops if a firmware directory already exists. Keep your changes in the overlay if you want them tracked here.

## Compile

Use Git, Python 3.12 and an activated ESP-IDF 6.1.1 shell. Run these commands from the repository root.

~~~sh
python prepare.py
cd firmware
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;board.defaults" set-target esp32s3
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;board.defaults" build
~~~

The application is written to `firmware/build/xiaozhi.bin`. Use [the installation guide](setup.md) for the partition layout. The standard build does not generate the separate portrait pack.

## Where to make changes

| Area | Entry point |
| --- | --- |
| Personality, reply language and voice choices | [ama_mode.h](../overlay/main/ama_mode.h) |
| Touch events, animation, captions and API calls | [direct.cc](../overlay/main/direct.cc) |
| Local journal, ranking and replacement | [ama_journal.h](../overlay/main/ama_journal.h) |
| Serial configuration | [amadeus_usb.py](../overlay/scripts/amadeus_usb.py) |
| Portrait frames and RGB565 packing | [build_hd_kurisu.py](../build_hd_kurisu.py) |

## Portrait assets

The 8 MiB assets partition starts at `0x800000`. The firmware maps the portrait pack at relative offset `0x300000`, giving an absolute flash address of `0xB00000`. Check both file sizes before flashing a custom build.

| Image | Absolute offset | Maximum bytes |
| --- | --- | ---: |
| generated_assets.bin | 0x800000 | 3,145,728 |
| hd_kurisu.bin | 0xB00000 | 5,242,880 |

For the stock appearance, use the pack in the [v3.0.5 release](https://github.com/Stopheles/Amadeus-ESP32/releases/tag/v3.0.5). To create a compatible pack, install NumPy, Pillow and FFmpeg. Set `KURISU_SOURCE` to a directory containing the expected `video` tree and run `python build_hd_kurisu.py` from the repository root. The script expects specific clip names and frame indices. Adapt those selections for your own footage. Source videos are not included.

## Checking animation timing

The serial command `TIMING` reads and resets the animation counters. In one 18-second idle test, the board recorded 574 timer callbacks, about 32 per second. Most callbacks leave the image unchanged. Measuring display frame rate requires a separate test.
