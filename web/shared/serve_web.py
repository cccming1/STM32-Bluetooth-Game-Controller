"""Serve web/ to this Mac only, without caching so edited pages always reload."""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import quote, urlsplit
import sys

# Short addresses, so links stay the same wherever the pages are stored.
SHORT = {'/game.html': '/forest-runner/game.html', '/test.html': '/controller-test/test.html'}

class Handler(SimpleHTTPRequestHandler):
    def do_GET(self):
        url = urlsplit(self.path)
        if url.path not in SHORT: return super().do_GET()
        self.send_response(302)
        self.send_header('Location', quote(SHORT[url.path]) + ('?' + url.query if url.query else ''))
        self.send_header('Content-Length', '0')
        self.end_headers()

    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()

root = Path(__file__).resolve().parents[1]
server = ThreadingHTTPServer(('127.0.0.1', int(sys.argv[1])), partial(Handler, directory=str(root)))
try: server.serve_forever()
except KeyboardInterrupt: print('\nStopped.')
