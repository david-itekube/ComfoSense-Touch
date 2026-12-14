"""Local preview server for ComfoSense-Touch internal web UI (src/ota/ota.cpp)."""
import http.server
import json
import re
import urllib.parse
from pathlib import Path

OTA_CPP = Path(__file__).resolve().parent.parent / "src" / "ota" / "ota.cpp"

config_state = {
    "mqtt_host": "192.168.1.50",
    "mqtt_port": 1883,
    "mqtt_user": "comfoair",
    "can_tx_gpio": 2,
    "can_rx_gpio": 1,
}

matter_state = {
    "commissioned": False,
    "manual_code": "34970112332",
    "qr_payload": "MT:Y.K9042C00KA0648G00",
}

SAMPLE_LOGS = "\n".join([
    "13:40:01 - Board: M5Stack NanoC6 (CAN-MQTT Bridge)",
    "13:40:02 - WiFi connected: 192.168.1.42",
    "13:40:02 - mDNS: http://comfoesp32-a1b2c3.local/",
    "13:40:03 - MQTT connected to 192.168.1.50:1883",
    "13:40:03 - Matter: Manual pairing code: 34970112332",
    "13:40:05 - [CAN] rx=12 in 10s (1.2/sec)",
    "13:40:05 - extract_air_temp = 21.4",
    "13:40:05 - outdoor_air_temp = 8.2",
    "13:40:05 - fan_speed = 2",
])


def extract_server_index() -> str:
    src = OTA_CPP.read_text(encoding="utf-8")
    m = re.search(r"const\s+char\*\s+serverIndex\s*=\s*(.*?);\s*\n\s*WebServer\s+server", src, re.S)
    if not m:
        return "<h1>Could not extract serverIndex from src/ota/ota.cpp</h1>"
    parts = re.findall(r'"((?:\\.|[^"\\])*)"', m.group(1))
    html = "".join(parts)
    return html.replace('\\"', '"').replace("\\'", "'").replace("\\\\", "\\")


def make_mock_qr_svg(payload: str) -> bytes:
    size = 25
    scale = 8
    quiet = 2
    dim = (size + quiet * 2) * scale
    rects = []
    # Finder patterns
    for fx, fy in ((0, 0), (size - 7, 0), (0, size - 7)):
        for y in range(7):
            for x in range(7):
                if x in (0, 6) or y in (0, 6) or (2 <= x <= 4 and 2 <= y <= 4):
                    rects.append(f"<rect x='{(fx+x+quiet)*scale}' y='{(fy+y+quiet)*scale}' width='{scale}' height='{scale}' fill='#000'/>")
    # Deterministic mock data modules from payload hash
    seed = sum(ord(c) * (i + 1) for i, c in enumerate(payload))
    for y in range(size):
        for x in range(size):
            if (x < 8 and y < 8) or (x >= size - 8 and y < 8) or (x < 8 and y >= size - 8):
                continue
            if ((x * 31 + y * 17 + seed) % 3) == 0:
                rects.append(f"<rect x='{(x+quiet)*scale}' y='{(y+quiet)*scale}' width='{scale}' height='{scale}' fill='#000'/>")
    svg = (
        f"<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 {dim} {dim}' shape-rendering='crispEdges'>"
        f"<rect width='100%' height='100%' fill='#fff'/>"
        + "".join(rects)
        + "</svg>"
    )
    return svg.encode("utf-8")


class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        path = urllib.parse.urlparse(self.path).path
        if path == "/":
            body = extract_server_index().encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.end_headers()
            self.wfile.write(body)
        elif path == "/config":
            body = json.dumps(config_state).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(body)
        elif path == "/matter/info":
            body = json.dumps(matter_state).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(body)
        elif path == "/matter/qrcode.svg":
            body = make_mock_qr_svg(matter_state["qr_payload"])
            self.send_response(200)
            self.send_header("Content-Type", "image/svg+xml")
            self.end_headers()
            self.wfile.write(body)
        elif path == "/logs":
            self.send_response(200)
            self.send_header("Content-Type", "text/plain; charset=utf-8")
            self.end_headers()
            self.wfile.write(SAMPLE_LOGS.encode("utf-8"))
        else:
            self.send_error(404)

    def do_POST(self):
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length).decode("utf-8", errors="replace")
        path = urllib.parse.urlparse(self.path).path
        if path == "/config":
            form = urllib.parse.parse_qs(raw)
            for k in ("mqtt_host", "mqtt_user"):
                if k in form:
                    config_state[k] = form[k][0]
            for k in ("mqtt_port", "can_tx_gpio", "can_rx_gpio"):
                if k in form:
                    config_state[k] = int(form[k][0])
            self._text("OK")
        elif path == "/matter/reset":
            matter_state["commissioned"] = False
            self._text("Matter reset (mock)")
        elif path == "/restart":
            self._text("Restarting (mock)...")
        elif path == "/update":
            self._text("OK (mock)")
        else:
            self.send_error(404)

    def _text(self, msg: str):
        self.send_response(200)
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.end_headers()
        self.wfile.write(msg.encode("utf-8"))


if __name__ == "__main__":
    addr = ("127.0.0.1", 8080)
    print(f"ComfoSense web preview running at http://{addr[0]}:{addr[1]}/")
    http.server.ThreadingHTTPServer(addr, Handler).serve_forever()
