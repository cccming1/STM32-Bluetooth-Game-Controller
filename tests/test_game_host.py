"""Run the game rule and interface tests in headless Chrome.
No window, separate empty profile, simulated controller; real Bluetooth is not used.
Each page posts its own result when it has finished."""
from functools import partial
from http.server import SimpleHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from urllib.parse import quote
import subprocess,sys,tempfile,threading
root=Path(__file__).resolve().parents[1]
chrome='/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
pages=['test_game.html','test_game_ui.html']
results={};finished=threading.Event()
class Handler(SimpleHTTPRequestHandler):
    def log_message(self,*args): pass
    def do_POST(self):
        results[self.path.rsplit('/',1)[-1]]=self.rfile.read(int(self.headers['Content-Length'])).decode()
        self.send_response(204);self.end_headers()
        if len(results)==len(pages): finished.set()
server=ThreadingHTTPServer(('127.0.0.1',0),partial(Handler,directory=str(root)))
threading.Thread(target=server.serve_forever,daemon=True).start()
running=[]
with tempfile.TemporaryDirectory(prefix='motionpad-web-',ignore_cleanup_errors=True) as temp:
    try:
        for name in pages:
            running.append(subprocess.Popen([chrome,'--headless=new','--disable-gpu','--no-first-run',f'--user-data-dir={temp}/{name}','--window-size=1400,900','--remote-debugging-port=0',f'http://127.0.0.1:{server.server_port}/{quote("tests")}/tests_web/{name}'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL))
        finished.wait(120)
    finally:
        for p in running: p.terminate()
        for p in running: p.wait(10)
for name in pages: print(name+'\n'+results.get(name,'NO RESULT within 120 s')+'\n')
sys.exit(0 if all('DONE 0 failed' in results.get(n,'') for n in pages) else 1)
