import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import bono_image
import server


class BuildApplyCommandTest(unittest.TestCase):
    def test_build_apply_command_writes_only_bono_offset(self):
        command = server.build_apply_command(["esptool.py"], "/dev/cu.usbmodem1", "/tmp/x.bin")
        self.assertEqual(command.count("0x10000"), 1)
        offsets = [part for part in command if part.startswith("0x")]
        self.assertEqual(offsets, ["0x10000"])
        self.assertEqual(command[-1], "/tmp/x.bin")
        self.assertIn("write-flash", command)


class ApplyToDeviceTest(unittest.TestCase):
    def test_apply_uses_4096_byte_image(self):
        seen = {}

        def fake_run(command, **kwargs):
            path = command[-1]
            with open(path, "rb") as handle:
                data = handle.read()
            seen["size"] = len(data)
            seen["magic"] = data[:4]
            seen["timeout"] = kwargs.get("timeout")
            return mock.Mock(returncode=0, stdout="done", stderr="")

        with mock.patch.object(server, "find_esptool", return_value=["esptool.py"]), \
                mock.patch("subprocess.run", side_effect=fake_run):
            ok, output = server.apply_to_device(dict(bono_image.DEFAULTS), "/dev/cu.usbmodem1")
        self.assertTrue(ok)
        self.assertEqual(seen["size"], 4096)
        self.assertEqual(seen["magic"], b"BONO")
        self.assertEqual(seen["timeout"], 60)
        self.assertIn("done", output)

    def test_apply_reports_port_busy_readably(self):
        result = mock.Mock(returncode=2, stdout="", stderr="Could not open /dev/cu.usbmodem1: Resource busy")
        with mock.patch.object(server, "find_esptool", return_value=["esptool.py"]), \
                mock.patch("subprocess.run", return_value=result):
            ok, output = server.apply_to_device({}, "/dev/cu.usbmodem1")
        self.assertFalse(ok)
        self.assertIn("idf.py monitor", output)

    def test_apply_reports_connection_failure_readably(self):
        result = mock.Mock(returncode=2, stdout="Failed to connect to ESP32-S3", stderr="")
        with mock.patch.object(server, "find_esptool", return_value=["esptool.py"]), \
                mock.patch("subprocess.run", return_value=result):
            ok, output = server.apply_to_device({}, "/dev/cu.usbmodem1")
        self.assertFalse(ok)
        self.assertIn("cable", output)

    def test_apply_failure_returns_false(self):
        result = mock.Mock(returncode=1, stdout="boom", stderr="")
        with mock.patch.object(server, "find_esptool", return_value=["esptool.py"]), \
                mock.patch("subprocess.run", return_value=result):
            ok, output = server.apply_to_device({}, "/dev/cu.usbmodem1")
        self.assertFalse(ok)
        self.assertIn("boom", output)


class ProfileStoreTest(unittest.TestCase):
    def test_profile_roundtrip_and_name_validation(self):
        with tempfile.TemporaryDirectory() as directory:
            store = server.ProfileStore(Path(directory))
            config = dict(bono_image.DEFAULTS, eye_gap_px=20)
            store.save("Mi perfil", config)
            self.assertEqual(store.list_names(), ["Mi perfil"])
            self.assertEqual(store.load("Mi perfil")["eye_gap_px"], 20)
            store.delete("Mi perfil")
            self.assertEqual(store.list_names(), [])
            for bad in ("../x", "", "a/b", "x" * 41):
                with self.assertRaises(ValueError):
                    store.save(bad, config)
            with self.assertRaises(FileNotFoundError):
                store.load("missing")


class PortsAndEsptoolTest(unittest.TestCase):
    def test_ports_listing_uses_glob(self):
        def fake_glob(pattern):
            return {"/dev/cu.usbmodem*": ["/dev/cu.usbmodem1"],
                    "/dev/cu.usbserial*": ["/dev/cu.usbserial2"]}[pattern]

        with mock.patch("glob.glob", side_effect=fake_glob):
            self.assertEqual(server.list_serial_ports(), ["/dev/cu.usbmodem1", "/dev/cu.usbserial2"])

    def test_find_esptool_prefers_env(self):
        with mock.patch.dict(os.environ, {"BONO_ESPTOOL": "python3 -m esptool"}):
            self.assertEqual(server.find_esptool(), ["python3", "-m", "esptool"])

    def test_find_esptool_raises_when_missing(self):
        with mock.patch.dict(os.environ, {}, clear=False), \
                mock.patch("glob.glob", return_value=[]), \
                mock.patch("shutil.which", return_value=None):
            os.environ.pop("BONO_ESPTOOL", None)
            with self.assertRaises(RuntimeError):
                server.find_esptool()


class DefaultsPayloadTest(unittest.TestCase):
    def test_defaults_payload_exposes_ranges(self):
        payload = server.defaults_payload()
        self.assertEqual(payload["ranges"]["eye_gap_px"], [6, 30])
        self.assertEqual(payload["defaults"]["eye_color"], "#7DF9FF")


if __name__ == "__main__":
    unittest.main()
