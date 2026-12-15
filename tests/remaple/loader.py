"""Local fault injection on a dedicated origin. Run from the site root."""
from pathlib import Path
from http.server import ThreadingHTTPServer
from serve import Handler

class Faults(Handler):
    failures=0
    def do_GET(self):
        if self.path in ('/test.js','/session.js','/coverage.js','/performance.js'):
            self.send_response(200)
            self.send_header('Content-Type','text/javascript')
            self.end_headers()
            self.wfile.write(Path('tests/remaple', 'loader.js' if self.path=='/test.js' else self.path[1:]).read_bytes())
        elif self.path.endswith('/Base.wz.zst') and Faults.failures<2:
            Faults.failures+=1
            if Faults.failures==1:
                self.send_error(503)
            else:
                self.send_response(200)
                self.end_headers()
                self.wfile.write(b'broken')
        else:
            super().do_GET()

ThreadingHTTPServer(('127.0.0.1',8917),Faults).serve_forever()
