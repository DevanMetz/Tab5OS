"""Check a Tab5 OS USB app update. Only --write-slot permits a write."""

import argparse
import binascii
from io import BytesIO
import json
import os
from pathlib import Path
import struct
import sys

import esptool
from esptool.bin_image import LoadFirmwareImage
from esptool.targets.esp32p4 import ESP32P4ROM

ROOT = Path(__file__).resolve().parents[1]
TABLE_OFFSET = 0x8000
SECTOR = 0x1000
SLOTS = ("ota_0", "ota_1")
# esp_ota_select_entry_t and esp_ota_img_states_t in ESP-IDF 5.4.2.
OTA_ENTRY = struct.Struct("<I20xII")
NEW, PENDING_VERIFY, VALID, INVALID, ABORTED = range(5)
UNDEFINED = 0xFFFFFFFF


def selected_slot(data):
    """Only accept unambiguous, settled boot metadata for the two-slot layout."""
    if len(data) != 2 * SECTOR:
        raise ValueError("Incomplete OTA data read")
    sequences = []
    for offset in (0, SECTOR):
        sector = data[offset:offset + SECTOR]
        if sector == b"\xff" * SECTOR:
            continue
        seq, state, crc = OTA_ENTRY.unpack_from(sector)
        if seq in (0, UNDEFINED) or crc != binascii.crc32(sector[:4], 0xFFFFFFFF):
            raise ValueError("Damaged OTA selection record")
        if state in (NEW, PENDING_VERIFY):
            raise ValueError("OTA update unsettled. Boot the tablet and let validation finish first")
        if state in (INVALID, ABORTED):
            continue
        if state not in (VALID, UNDEFINED) or seq in sequences:
            raise ValueError("Ambiguous OTA selection record")
        sequences.append(seq)
    if not sequences:
        raise ValueError("No confirmed OTA selection. Check the boot log and System before recovery")
    return SLOTS[(max(sequences) - 1) % len(SLOTS)]


def elf_prefix(header, source):
    # Image header + first segment header, then esp_app_desc_t.
    desc = header[32:288]
    if (len(desc) != 256 or header[0] != 0xE9
            or int.from_bytes(header[12:14], "little") != ESP32P4ROM.IMAGE_CHIP_ID
            or desc[:4] != struct.pack("<I", 0xABCD5432)
            or desc[48:80].split(b"\0", 1)[0] != b"tab5_os"):
        raise ValueError(f"{source} is not an ESP32-P4 tab5_os application")
    return desc[144:176].hex()[:9]  # Same prefix as System on the pinned build.


def load_build(build):
    if not esptool.__version__.startswith("4.") or not os.environ.get("IDF_PATH"):
        raise ValueError("Activate ESP-IDF 5.4.2 with its bundled esptool 4.x")
    sys.path.insert(0, str(Path(os.environ["IDF_PATH"]) / "components/partition_table"))
    try:
        import gen_esp32part as partitions
    finally:
        sys.path.pop(0)

    partitions.offset_part_table = TABLE_OFFSET
    table = partitions.PartitionTable.from_csv((ROOT / "partitions.csv").read_text(encoding="utf-8"))
    table.verify()
    apps = [(p.name, p.subtype) for p in table if p.type == partitions.APP_TYPE]
    if (apps != [("ota_0", 0x10), ("ota_1", 0x11)]
            or (table["otadata"].type, table["otadata"].subtype) != (partitions.DATA_TYPE, 0)):
        raise ValueError("App-only updates require the Tab5 OS two-slot layout")
    # The table itself does not encode where the firmware will look for it.
    config = json.loads((build / "flasher_args.json").read_text(encoding="utf-8"))
    if int(config.get("partition-table", {}).get("offset", "0"), 0) != TABLE_OFFSET:
        raise ValueError("Build does not use the Tab5 OS partition table at 0x8000")
    if (build / "partition_table/partition-table.bin").read_bytes() != table.to_binary():
        raise ValueError("Build partition table differs from partitions.csv. Rebuild before flashing")

    path = build / "tab5_os.bin"
    capacity = min(table[name].size for name in SLOTS)
    with path.open("rb") as file:
        image = file.read(capacity + 1)
    if not image or len(image) > capacity:
        raise ValueError(f"Empty app or image exceeds the {capacity}-byte slot")
    prefix = elf_prefix(image, "Local image")
    app = LoadFirmwareImage("esp32p4", BytesIO(image))
    if (not app.append_digest or app.data_length + 32 != len(image)
            or app.stored_digest != app.calc_digest or app.checksum != app.calculate_checksum()):
        raise ValueError("Local app length, checksum or digest failed validation")
    print(f"Local tab5_os.bin  {len(image)} bytes  ELF {prefix}")
    return table, image, app


def check_target(esp, table):
    expected = table.to_binary()
    if esp.read_flash(TABLE_OFFSET, len(expected)) != expected:
        raise ValueError("Installed partition table differs from partitions.csv. "
                         "Legacy and unknown layouts require separate recovery planning")
    metadata = table["otadata"]
    slot = table[selected_slot(esp.read_flash(metadata.offset, metadata.size))]
    print(f"OTA selection  {slot.name} @ {slot.offset:#x}  {slot.size // 1024} KB")
    prefix = elf_prefix(esp.read_flash(slot.offset, 288), "Selected app")
    print(f"Installed tab5_os ELF {prefix}. Compare with Running app and ELF SHA-256 in System.")
    return slot


def flash(port, build, write_slot=None):
    table, image, app = load_build(build)
    with esptool.detect_chip(port) as chip:
        if chip.CHIP_NAME != "ESP32-P4":
            raise ValueError("Expected an ESP32-P4")
        if (chip.secure_download_mode or chip.get_secure_boot_enabled()
                or chip.get_flash_encryption_enabled()):
            raise ValueError("This wrapper requires a standard unencrypted development device")
        revision = chip.get_chip_revision()
        if not app.min_rev_full <= revision <= app.max_rev_full:
            raise ValueError(f"Local app does not support ESP32-P4 revision {revision // 100}.{revision % 100}")
        esp = chip if chip.IS_STUB else chip.run_stub()
        if esptool.detect_flash_size(esp) != "16MB":
            raise ValueError("Expected a 16 MiB Tab5 flash chip")
        esp.flash_set_parameters(16 * 1024 * 1024)
        slot = check_target(esp, table)
        if write_slot is None:
            print("Check only. No flash writes requested.")
        elif write_slot != slot.name:
            raise ValueError(f"Expected {write_slot}, but OTA selects {slot.name}. "
                             "Check Running app in System before using -RunningSlot")
        else:
            # Keep the checked connection and image. Never reconnect and retry a
            # write on a port that may now belong to another device.
            esp.WRITE_FLASH_ATTEMPTS = 1
            esp.change_baud(460800)
            with BytesIO(image) as file:
                file.name = "tab5_os.bin"
                esptool.write_flash(esp, argparse.Namespace(
                    chip="esp32p4", addr_filename=[(slot.offset, file)], erase_all=False,
                    flash_mode="keep", flash_freq="keep", flash_size="keep",
                    encrypt=False, encrypt_files=None, force=False, no_stub=False,
                    # 4.8 still expects the deprecated extra verify flag. All
                    # supported versions verify the write digest by default.
                    compress=True, no_compress=False, verify=False,
                ))
        esp.hard_reset()


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("--port", required=True)
    parser.add_argument("--write-slot", choices=SLOTS, help="Running app label confirmed in System")
    args = parser.parse_args()
    try:
        flash(args.port, ROOT / "build", args.write_slot)
    except (OSError, ValueError, esptool.FatalError, struct.error, RuntimeError) as exc:
        sys.exit(f"USB app update stopped. {exc}\nSee docs/install-recovery.md before retrying.")


if __name__ == "__main__":
    main()
