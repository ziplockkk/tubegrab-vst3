"""Локальный HTTP-сервер для worker_test: отдаёт файлы из папки, *big* — медленно (для теста отмены)."""
import http.server, os, sys, time, urllib.parse
ROOT = sys.argv[1]
class H(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **k): super().__init__(*a, directory=ROOT, **k)
    def copyfile(self, src, dst):
        slow = 'big' in urllib.parse.unquote(self.path)
        while True:
            b = src.read(16384)
            if not b: break
            dst.write(b)
            if slow: time.sleep(0.2)
http.server.ThreadingHTTPServer(('127.0.0.1', 8765), H).serve_forever()
