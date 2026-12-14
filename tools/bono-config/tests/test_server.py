import http.client
import json
import os
import sys
import threading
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

    def test_apply_reports_unrunnable_esptool(self):
        with mock.patch.object(server, "find_esptool", return_value=["/bad/esptool"]), \
                mock.patch("subprocess.run", side_effect=FileNotFoundError("no such file")):
            ok, output = server.apply_to_device({}, "/dev/cu.usbmodem1")
        self.assertFalse(ok)
        self.assertTrue(output.startswith("No se pudo ejecutar esptool:"))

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

    def test_profile_name_with_trailing_newline_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            store = server.ProfileStore(Path(directory))
            with self.assertRaises(ValueError):
                store.save("a\n", dict(bono_image.DEFAULTS))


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


class HttpContentTypeTest(unittest.TestCase):
    def _request(self, httpd, method, path, body, content_type):
        port = httpd.server_address[1]
        connection = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
        connection.request(method, path, body=body,
                           headers={"Content-Type": content_type, "Host": f"127.0.0.1:{port}"})
        response = connection.getresponse()
        status, data = response.status, json.loads(response.read())
        connection.close()
        return status, data

    def setUp(self):
        self.httpd = server.make_server(0)
        server.ConfigRequestHandler.allowed_hosts = frozenset(
            {f"127.0.0.1:{self.httpd.server_address[1]}"})
        threading.Thread(target=self.httpd.serve_forever, daemon=True).start()

    def tearDown(self):
        self.httpd.shutdown()
        self.httpd.server_close()

    def test_post_with_text_plain_returns_415_and_skips_apply(self):
        with mock.patch.object(server, "apply_to_device") as apply_mock:
            status, data = self._request(self.httpd, "POST", "/api/apply",
                                         '{"config":{},"port":"x"}', "text/plain")
        self.assertEqual(status, 415)
        self.assertIn("error", data)
        apply_mock.assert_not_called()

    def test_post_with_json_charset_is_accepted(self):
        with mock.patch.object(server, "list_serial_ports", return_value=[]):
            status, data = self._request(self.httpd, "POST", "/api/apply",
                                         '{"config":{},"port":"x"}',
                                         "Application/JSON; charset=utf-8")
        self.assertEqual(status, 400)


class StaticScriptsTest(unittest.TestCase):
    def setUp(self):
        self.httpd = server.make_server(0)
        self.port = self.httpd.server_address[1]
        server.ConfigRequestHandler.allowed_hosts = frozenset({f"127.0.0.1:{self.port}"})
        threading.Thread(target=self.httpd.serve_forever, daemon=True).start()

    def tearDown(self):
        self.httpd.shutdown()
        self.httpd.server_close()

    def _get(self, path):
        connection = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        connection.request("GET", path, headers={"Host": f"127.0.0.1:{self.port}"})
        response = connection.getresponse()
        result = response.status, response.getheader("Content-Type"), response.read()
        connection.close()
        return result

    def test_preview_scripts_are_served_as_javascript(self):
        for path in ("/preview_engine.js", "/preview_render.js"):
            status, content_type, body = self._get(path)
            self.assertEqual(status, 200)
            self.assertEqual(content_type, "application/javascript; charset=utf-8")
            self.assertTrue(body)

    def test_unknown_path_and_traversal_return_404(self):
        for path in ("/nope.js", "/../server.py", "/preview_engine.js/../server.py"):
            self.assertEqual(self._get(path)[0], 404)


if __name__ == "__main__":
    unittest.main()
