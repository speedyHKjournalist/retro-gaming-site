"""Run from site root. Only expose the launcher and its resources on loopback."""
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
class Handler(SimpleHTTPRequestHandler):
    def translate_path(self,path):
        p=Path(super().translate_path(path)).resolve()
        if p in [Path(x).resolve() for x in ('ReMaple.html','styles.css','images/maplestory.jpeg','game.html','index.html','library.js','game-assets.js','app.js','libv86.js','v86-bochs-vga.js','v86.wasm','v86-e1000.js','bios/seabios.bin','bios/vgabios.bin')] or p.is_relative_to(Path('remaple').resolve()):
            return str(p)
        return '/dev/null/not-found'
    def end_headers(self):
        self.send_header('Cross-Origin-Opener-Policy','same-origin')
        self.send_header('Cross-Origin-Embedder-Policy','require-corp')
        self.send_header('Cache-Control','no-store')
        super().end_headers()
if __name__=='__main__': ThreadingHTTPServer(('127.0.0.1',8916),Handler).serve_forever()
