import argparse
import glob
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bono_image

BASE_DIR = Path(__file__).resolve().parent
PROFILES_DIR = BASE_DIR / "profiles"
INDEX_PATH = BASE_DIR / "index.html"
STATIC_SCRIPTS = {
    "/preview_engine.js": BASE_DIR / "preview_engine.js",
    "/preview_render.js": BASE_DIR / "preview_render.js",
}
DEFAULT_PORT = 8765
APPLY_TIMEOUT_S = 60
PROFILE_NAME_PATTERN = re.compile(r"[A-Za-z0-9 _-]{1,40}")
MAX_BODY_BYTES = 1 << 20

BUSY_MESSAGE = ("No se pudo abrir el puerto serie. Cierra `idf.py monitor` (o cualquier "
                "programa que use el puerto) y vuelve a intentarlo.")
CONNECT_MESSAGE = ("No se pudo conectar con Bono. Revisa el cable USB y pulsa el boton "
                   "de reset antes de reintentar.")


def list_serial_ports():
    return sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/cu.usbserial*"))


def _esptool_python_candidates():
    pattern = str(Path.home() / ".espressif" / "python_env" / "*" / "bin" / "python")
    return sorted(glob.glob(pattern), key=os.path.getmtime, reverse=True)


def find_esptool():
    override = os.environ.get("BONO_ESPTOOL")
    if override:
        return shlex.split(override)
    candidates = _esptool_python_candidates()
    if candidates:
        return [candidates[0], "-m", "esptool"]
    found = shutil.which("esptool.py")
    if found:
        return [found]
    raise RuntimeError("No se encontro esptool. Instala ESP-IDF o define BONO_ESPTOOL "
                       "con el comando de esptool.")


def build_apply_command(esptool, port, image_path):
    return [*esptool, "--chip", "esp32s3", "-p", port, "-b", "460800",
            "write-flash", hex(bono_image.PARTITION_OFFSET), image_path]


def _readable_failure(output):
    if any(text in output for text in ("Could not open", "Resource busy", "Permission denied")):
        return BUSY_MESSAGE
    if "Failed to connect" in output:
        return CONNECT_MESSAGE
    return None


def apply_to_device(config, port):
    image = bono_image.build_image(config)
    try:
        esptool = find_esptool()
    except RuntimeError as error:
        return False, str(error)
    with tempfile.TemporaryDirectory() as directory:
        image_path = os.path.join(directory, "bono_cfg.bin")
        with open(image_path, "wb") as handle:
            handle.write(image)
        try:
            result = subprocess.run(build_apply_command(esptool, port, image_path),
                                    capture_output=True, text=True, timeout=APPLY_TIMEOUT_S)
        except subprocess.TimeoutExpired:
            return False, "esptool tardo mas de 60 segundos. Revisa la conexion e intentalo de nuevo."
        except OSError as error:
            return False, f"No se pudo ejecutar esptool: {error}"
    output = (result.stdout or "") + (result.stderr or "")
    if result.returncode == 0:
        return True, output
    readable = _readable_failure(output)
    return False, f"{readable}\n\n{output}" if readable else output


class ProfileStore:
    def __init__(self, directory):
        self.directory = Path(directory)

    def _path_for(self, name):
        if not isinstance(name, str) or not PROFILE_NAME_PATTERN.fullmatch(name):
            raise ValueError("Nombre de perfil no valido (1-40 letras, numeros, espacio, _ o -).")
        return self.directory / f"{name}.json"

    def list_names(self):
        if not self.directory.is_dir():
            return []
        return sorted(path.stem for path in self.directory.glob("*.json")
                      if PROFILE_NAME_PATTERN.fullmatch(path.stem))

    def load(self, name):
        with open(self._path_for(name), "r", encoding="utf-8") as handle:
            return bono_image.normalize(json.load(handle))

    def save(self, name, config):
        path = self._path_for(name)
        self.directory.mkdir(parents=True, exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(bono_image.normalize(config), handle, indent=2)

    def delete(self, name):
        self._path_for(name).unlink()


def defaults_payload():
    ranges = {key: [low, high] for key, (low, high, _) in bono_image.NUMERIC_RANGES.items()}
    return {"defaults": bono_image.DEFAULTS, "ranges": ranges}


class ConfigRequestHandler(BaseHTTPRequestHandler):
    store = ProfileStore(PROFILES_DIR)
    allowed_hosts = frozenset()

    def log_message(self, format, *args):
        pass

    def _send_json(self, status, body):
        data = json.dumps(body).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _has_json_content_type(self):
        media_type = (self.headers.get("Content-Type") or "").split(";")[0].strip().lower()
        return media_type == "application/json"

    def _read_json_body(self):
        length = int(self.headers.get("Content-Length") or 0)
        if length > MAX_BODY_BYTES:
            raise ValueError("Cuerpo demasiado grande.")
        try:
            return json.loads(self.rfile.read(length) or b"{}")
        except json.JSONDecodeError:
            raise ValueError("JSON no valido.")

    def _profile_name(self):
        return unquote(self.path[len("/api/profiles/"):])

    def _dispatch(self, handler):
        if self.headers.get("Host") not in self.allowed_hosts:
            self._send_json(403, {"error": "Host no permitido."})
            return
        if self.command in ("POST", "PUT") and not self._has_json_content_type():
            self._send_json(415, {"error": "Content-Type debe ser application/json."})
            return
        try:
            handler()
        except ValueError as error:
            self._send_json(400, {"error": str(error)})
        except FileNotFoundError:
            self._send_json(404, {"error": "Perfil no encontrado."})
        except Exception as error:
            self._send_json(500, {"error": str(error)})

    def do_GET(self):
        self._dispatch(self._handle_get)

    def do_PUT(self):
        self._dispatch(self._handle_put)

    def do_DELETE(self):
        self._dispatch(self._handle_delete)

    def do_POST(self):
        self._dispatch(self._handle_post)

    def _handle_get(self):
        if self.path == "/":
            data = INDEX_PATH.read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        elif self.path in STATIC_SCRIPTS:
            data = STATIC_SCRIPTS[self.path].read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "application/javascript; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        elif self.path == "/api/defaults":
            self._send_json(200, defaults_payload())
        elif self.path == "/api/ports":
            self._send_json(200, {"ports": list_serial_ports()})
        elif self.path == "/api/profiles":
            self._send_json(200, {"profiles": self.store.list_names()})
        elif self.path.startswith("/api/profiles/"):
            self._send_json(200, {"config": self.store.load(self._profile_name())})
        else:
            self._send_json(404, {"error": "No encontrado."})

    def _handle_put(self):
        if not self.path.startswith("/api/profiles/"):
            self._send_json(404, {"error": "No encontrado."})
            return
        body = self._read_json_body()
        self.store.save(self._profile_name(), body.get("config", body))
        self._send_json(200, {"ok": True})

    def _handle_delete(self):
        if not self.path.startswith("/api/profiles/"):
            self._send_json(404, {"error": "No encontrado."})
            return
        self.store.delete(self._profile_name())
        self._send_json(200, {"ok": True})

    def _handle_post(self):
        if self.path != "/api/apply":
            self._send_json(404, {"error": "No encontrado."})
            return
        body = self._read_json_body()
        port = body.get("port")
        if not isinstance(port, str) or port not in list_serial_ports():
            raise ValueError("Selecciona un puerto serie valido.")
        ok, output = apply_to_device(body.get("config") or {}, port)
        self._send_json(200, {"ok": ok, "log": output})


def make_server(port):
    ConfigRequestHandler.allowed_hosts = frozenset(
        {f"127.0.0.1:{port}", f"localhost:{port}"})
    return ThreadingHTTPServer(("127.0.0.1", port), ConfigRequestHandler)


def main():
    parser = argparse.ArgumentParser(description="Configurador local de Bono")
    parser.add_argument("--port", type=int, default=DEFAULT_PORT)
    parser.add_argument("--no-browser", action="store_true")
    args = parser.parse_args()
    httpd = make_server(args.port)
    url = f"http://127.0.0.1:{args.port}"
    print(f"Configurador de Bono en {url} (Ctrl+C para salir)")
    if not args.no_browser:
        webbrowser.open(url)
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        httpd.server_close()


if __name__ == "__main__":
    main()
