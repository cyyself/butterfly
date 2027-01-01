# ButteRFly, a WHAD-compatible firmware for nRF52-based USB dongles

[![C/C++ compilation CI](https://github.com/whad-team/butterfly/actions/workflows/compile.yml/badge.svg)](https://github.com/whad-team/butterfly/actions/workflows/compile.yml)

## Introduction

ButteRFly is a firmware specifically designed to be used with [WHAD](https://github.com/whad-team/whad-client)
that provides the following features:

- Bluetooth Low Energy connection sniffing, scanning, hijacking and PDU injection
- ZigBee sniffing, scanning and packet injection
- Nordic Semiconductor's Enhanced ShockBurst protocol sniffing, scanning and packet injection
- Logitech Unifying sniffing, scanning and packet injection

## Installation 

Follow [WHAD's documentation instructions](https://whad.readthedocs.io/en/stable/device/compat.html#makerdiary-nrf52840-mdk-usb-dongle) to install this firmware on a Makerdiary nRF52 MDK USB dongle
or a Nordic's nRF52 dongle.

## Dawn Receiver 2 chainloader experiment build

The `experiment/dawn-chainloader` branch is the local experiment branch used
for BLE eSIM capture with Dawn Receiver 2 dongles. It contains:

- Dawn Receiver 2 board support with FEM LNA control;
- BLE connection-following and 251-byte payload fixes used for eSIM capture;
- a payload linked at `0x30000` using `config/pca10059/dawn-payload.ld`;
- a `WHAD_DFU` CDC trigger that reboots into the resident chainloader;
- compatible flash layout with the standalone `../nrf-chainloader` project.

This branch is intentionally experimental and is separate from white-box
Dawn/PR48 work in other branches. It targets the chainloader layout documented
in `../nrf-chainloader/README.md` (payload slot `0x30000..0x06FFFF`, maximum
`0x40000` bytes, chainloader installed by DFU once).

### Build from scratch

Requirements:

- nRF5 SDK 17.1.0 (`nRF5_SDK_17.1.0_ddde560`);
- ARM GNU toolchain with newlib-nano (`arm-none-eabi-gcc`,
  `arm-none-eabi-objcopy`, etc.; the toolchain must provide `nano.specs`);
- Python 3 and `pyserial` for `update.py`;
- initialized `whad-lib` (and its recursive submodules such as `nanopb`).

```sh
cd /path/to/butterfly
git submodule update --init --recursive

export SDK_ROOT=/path/to/nRF5_SDK_17.1.0_ddde560
# Set this to the bin/ directory of an ARM GNU toolchain that includes
# newlib-nano (nano.specs). It can also be set in
# $SDK_ROOT/components/toolchain/gcc/Makefile.posix.
export GNU_INSTALL_ROOT=/path/to/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi/bin/

make PLATFORM=BOARD_DAWN_RECEIVER2 \
  SDK_ROOT="$SDK_ROOT" \
  GNU_INSTALL_ROOT="$GNU_INSTALL_ROOT" \
  dist
```

For example, on the test machine this builds successfully with:

```sh
make PLATFORM=BOARD_DAWN_RECEIVER2 \
  SDK_ROOT=/tmp/butterfly_sdk/nRF5_SDK_17.1.0_ddde560 \
  GNU_INSTALL_ROOT=/tmp/arm-gnu/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi/bin/ \
  dist
```

Outputs:

- `dist/butterfly-dawn-app.hex`
- `dist/butterfly-dawn-app.bin` — raw payload for the chainloader
  (currently 167,816 bytes, CRC32 `20d1f835`)

The payload must be flashed through the chainloader, not through DFU directly.

### One-time chainloader installation

If a dongle does not have the chainloader installed yet, install it once via
DFU (hold DFU/PINRESET while entering DFU mode, then flash):

```sh
nrfutil dfu usb-serial \
  -pkg ../nrf-chainloader/dist/chainloader-fwupgrade.zip \
  -p /dev/ttyACMx \
  -b 115200
```

After this one-time step, application firmware updates do not require pressing
the DFU button.

### Flash the application payload

With each dongle in application or chainloader mode (not DFU mode):

```sh
python3 ../nrf-chainloader/update.py \
  --serial <USB_SERIAL> \
  --image dist/butterfly-dawn-app.bin
```

For both dongles at once:

```sh
python3 ../nrf-chainloader/update.py \
  --serial E7DAB408C6BE,F2C812D97EF4 \
  --image dist/butterfly-dawn-app.bin
```

The updater triggers the chainloader via `WHAD_DFU`, uploads and verifies the
payload, commits it to `0x30000`, reboots, and waits for both devices to
enumerate as `WHAD ButteRFly dongle`.

### Run capture

After flashing, use the WHAD sniffer from the `bleeding-esim` repository. For
example, with two dongles covering channels 37 and 38:

```sh
cd /path/to/bleeding-esim/src/keysniffer
export E7=$(readlink -f /dev/serial/by-id/usb-WHAD_ButteRFly_dongle_E7DAB408C6BE-if00)
export F2=$(readlink -f /dev/serial/by-id/usb-WHAD_ButteRFly_dongle_F2C812D97EF4-if00)
# Use the Python environment with whad-client, bleak, pyserial and cryptography installed.
/path/to/venv/bin/python esim_autosniff.py \
  --port "$E7,$F2" \
  --channels 37,38 \
  --timeout 0 \
  --keep-listening
```

Wait for `[ARMED]` on both ports, then trigger a BLE eSIM connection from the
phone app or client. Handshakes and recovered passwords are printed as
`[HANDSHAKE]` and `[CRACK DONE]`.

## Reference

ButteRFly has been initially released as a proof-of-concept by Romain Cayre in his presentation
at IEEE/IFIP International Conference on Dependable Systems and Networks (DSN), Jun 2021, Taipei (virtual), Taiwan.
The related paper is [available here](https://laas.hal.science/hal-03193297v2/file/injectable_final_version.pdf).