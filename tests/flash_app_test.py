"""Exercise the ESP-IDF build and esptool writer against an in-memory Tab5."""

import argparse
import binascii
from contextlib import redirect_stdout
import hashlib
import io
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import MagicMock, patch
import zlib

from serial import SerialException

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import flash_app

BUILD = ROOT / "build"
ERASED = b"\xff" * 4096


def record(seq, state=2):
    crc = binascii.crc32(struct.pack("<I", seq), 0xFFFFFFFF)
    return struct.pack("<I20sII", seq, b"\xff" * 20, state, crc) + ERASED[32:]


class FlashTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = (BUILD / "tab5_os.bin").read_bytes()
        cls.table = (BUILD / "partition_table/partition-table.bin").read_bytes()

    def setUp(self):
        self.regions = {
            0x8000: self.table, 0xF000: record(1) + ERASED,
            0x20000: self.image[:288], 0x620000: self.image[:288],
        }
        # Only the serial boundary is simulated. Keep esptool's image parsing,
        # revision checks, compression, block writer and digest comparison.
        esp = self.esp = MagicMock(CHIP_NAME="ESP32-P4", IMAGE_CHIP_ID=18,
                                   FLASH_SECTOR_SIZE=4096, FLASH_WRITE_SIZE=16384,
                                   IS_STUB=True, secure_download_mode=False)
        esp.get_secure_boot_enabled.return_value = False
        esp.get_flash_encryption_enabled.return_value = False
        esp.get_encrypted_download_disabled.return_value = False
        esp.get_chip_revision.return_value = 103
        esp.flash_id.return_value = 0x1840EF
        esp.read_flash.side_effect = lambda addr, length: self.regions[addr][:length]
        esp.flash_defl_begin.side_effect = lambda size, packed, addr, **kw: (packed + 16383) // 16384
        self.blocks = bytearray()
        esp.flash_defl_block.side_effect = lambda block, seq, **kw: self.blocks.extend(block)
        esp.flash_md5sum.side_effect = lambda addr, size: hashlib.md5(zlib.decompress(self.blocks)).hexdigest()

        connection = MagicMock()
        connection.__enter__.return_value = esp
        self.connection = connection
        detect = patch.object(flash_app.esptool, "detect_chip", return_value=connection)
        self.detect = detect.start()
        self.addCleanup(detect.stop)
        output = redirect_stdout(io.StringIO())
        self.output = output.__enter__()
        self.addCleanup(output.__exit__, None, None, None)

    def assert_no_write(self):
        self.esp.flash_defl_begin.assert_not_called()
        self.esp.flash_begin.assert_not_called()
        self.esp.erase_flash.assert_not_called()
        self.esp.erase_region.assert_not_called()
        self.assertEqual(self.blocks, b"")

    def assert_update(self, slot, offset):
        flash_app.flash("test-port", BUILD, slot)
        self.detect.assert_called_once_with("test-port")
        self.esp.flash_defl_begin.assert_called_once()
        size, _, addr = self.esp.flash_defl_begin.call_args.args
        self.assertEqual((size, addr), (len(self.image), offset))
        self.assertEqual(zlib.decompress(self.blocks), self.image)
        self.esp.flash_md5sum.assert_called_once_with(offset, len(self.image))
        self.assertEqual(self.esp.WRITE_FLASH_ATTEMPTS, 1)
        self.esp.erase_flash.assert_not_called()
        self.esp.hard_reset.assert_called_once()
        self.connection.__exit__.assert_called_once()

    def test_slot_zero(self):
        # Independent known ESP-IDF CRC for sequence 1.
        self.assertEqual(self.regions[0xF000][28:32], bytes.fromhex("9a984347"))
        self.assert_update("ota_0", 0x20000)

    def test_slot_one_newest_first(self):
        self.regions[0xF000] = record(8) + record(7)
        rom = MagicMock(CHIP_NAME="ESP32-P4", IS_STUB=False, secure_download_mode=False)
        rom.get_secure_boot_enabled.return_value = False
        rom.get_flash_encryption_enabled.return_value = False
        rom.get_chip_revision.return_value = 103
        rom.run_stub.return_value = self.esp
        self.connection.__enter__.return_value = rom
        self.assert_update("ota_1", 0x620000)
        rom.run_stub.assert_called_once()

    def test_rollback_skips_invalid_and_aborted(self):
        for rejected in (3, 4):
            self.assertEqual(flash_app.selected_slot(record(3) + record(4, rejected)), "ota_0")
        self.assertEqual(flash_app.selected_slot(ERASED + record(2, 0xFFFFFFFF)), "ota_1")

    def test_check_only_reports_selection_and_identity(self):
        self.regions[0xF000] = record(1) + record(2)
        flash_app.flash("test-port", BUILD)
        self.assertIn("ota_1 @ 0x620000", self.output.getvalue())
        self.assertIn(self.image[176:181].hex()[:9], self.output.getvalue())
        self.assert_no_write()
        self.esp.hard_reset.assert_called_once()
        self.connection.__exit__.assert_called_once()

    def test_wrong_slot(self):
        self.regions[0xF000] = record(1) + record(2)
        with self.assertRaisesRegex(ValueError, "OTA selects ota_1"):
            flash_app.flash("test-port", BUILD, "ota_0")
        self.assert_no_write()
        self.connection.__exit__.assert_called_once()

    def test_reject_bad_or_unsettled_metadata(self):
        bad_crc = bytearray(record(2))
        bad_crc[28] ^= 1
        for data in (b"", record(1), 2 * ERASED, record(0) + ERASED,
                     record(1) + bad_crc, record(1) + record(1),
                     record(1) + record(2, 0), record(1, 1) + record(2),
                     record(1) + record(2, 99), record(1, 3) + record(2, 4)):
            with self.subTest(size=len(data), first=data[:32], second=data[4096:4128]):
                self.regions[0xF000] = data
                with self.assertRaisesRegex(ValueError, "^(Incomplete|Damaged|Ambiguous|No confirmed|OTA update)"):
                    flash_app.flash("test-port", BUILD, "ota_0")
                self.assert_no_write()

    def test_legacy_table_rejected_before_further_reads(self):
        # Legacy factory partition where ota_0 is in the current layout.
        legacy = self.table[:96] + struct.pack("<2sBBII16sI", b"\xaa\x50", 0, 0,
                                              0x20000, 0x400000, b"factory", 0)
        self.regions[0x8000] = legacy.ljust(len(self.table), b"\xff")
        with self.assertRaisesRegex(ValueError, "Installed partition table"):
            flash_app.flash("test-port", BUILD, "ota_0")
        self.esp.read_flash.assert_called_once_with(0x8000, len(self.table))
        self.assert_no_write()

    def test_wrong_application_and_short_header(self):
        for header in (self.image[:100], self.image[:80] + b"TabOS\0" + self.image[86:288]):
            self.regions[0x20000] = header
            with self.assertRaisesRegex(ValueError, "Selected app"):
                flash_app.flash("test-port", BUILD, "ota_0")
            self.assert_no_write()

    def test_wrong_device_or_protected_flash(self):
        for attr, value in (("CHIP_NAME", "ESP32-S3"), ("secure_download_mode", True),
                            ("get_secure_boot_enabled", MagicMock(return_value=True)),
                            ("get_flash_encryption_enabled", MagicMock(return_value=True)),
                            ("flash_id", MagicMock(return_value=0x1740EF))):
            with self.subTest(attr=attr), patch.object(self.esp, attr, value):
                with self.assertRaises(ValueError):
                    flash_app.flash("test-port", BUILD, "ota_0")
                self.esp.read_flash.assert_not_called()
                self.assert_no_write()

    def test_unsupported_chip_revision_fails_even_in_check_mode(self):
        self.esp.get_chip_revision.return_value = 300
        with self.assertRaisesRegex(ValueError, "revision 3.0"):
            flash_app.flash("test-port", BUILD)
        self.esp.read_flash.assert_not_called()
        self.assert_no_write()

    def test_failed_read_aborts_without_retry(self):
        self.esp.read_flash.side_effect = OSError("USB disconnected")
        with self.assertRaisesRegex(OSError, "USB disconnected"):
            flash_app.flash("test-port", BUILD, "ota_0")
        self.detect.assert_called_once()
        self.connection.__exit__.assert_called_once()
        self.assert_no_write()

    def test_bad_build_never_connects(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            (build / "partition_table").mkdir()
            table = build / "partition_table/partition-table.bin"
            table.write_bytes(self.table)
            config = build / "flasher_args.json"
            config.write_bytes((BUILD / "flasher_args.json").read_bytes())
            app = build / "tab5_os.bin"
            for image in (b"", b"\xff" * (0x600000 + 1), self.image[:-1],
                          self.image + b"\0", self.image[:12] + b"\0" + self.image[13:],
                          self.image[:-1] + bytes([self.image[-1] ^ 1])):
                app.write_bytes(image)
                with self.assertRaises(ValueError):
                    flash_app.flash("test-port", build, "ota_0")
            app.write_bytes(self.image)
            table.write_bytes(self.table[:-1])
            with self.assertRaisesRegex(ValueError, "Build partition table"):
                flash_app.flash("test-port", build, "ota_0")
            table.write_bytes(self.table)
            config.write_text('{"partition-table":{"offset":"0x7000"}}', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "at 0x8000"):
                flash_app.flash("test-port", build, "ota_0")
            self.detect.assert_not_called()

    def test_interrupted_write_never_reconnects(self):
        self.esp.flash_defl_block.side_effect = SerialException("disconnected")
        with self.assertRaisesRegex(SerialException, "disconnected"):
            flash_app.flash("test-port", BUILD, "ota_0")
        self.esp.flash_defl_begin.assert_called_once()
        self.esp.connect.assert_not_called()
        self.esp.hard_reset.assert_not_called()
        self.connection.__exit__.assert_called_once()

    def test_write_verification_failure_does_not_reboot(self):
        self.esp.flash_md5sum.side_effect = None
        self.esp.flash_md5sum.return_value = "0" * 32
        with self.assertRaisesRegex(flash_app.esptool.FatalError, "MD5"):
            flash_app.flash("test-port", BUILD, "ota_0")
        self.esp.hard_reset.assert_not_called()
        self.connection.__exit__.assert_called_once()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=BUILD)
    args, remaining = parser.parse_known_args()
    BUILD = args.build
    unittest.main(argv=[sys.argv[0], *remaining])
