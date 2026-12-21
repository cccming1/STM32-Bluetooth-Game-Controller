"""Host test: real ble.c + controller_link.c with mocked UART, IMU and UI."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
src=root/'Core/Src'
out=Path(tempfile.mkdtemp(prefix='motionpad-link-'))/'test_link'
subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
    '-I'+str(root/'tests/tests_ble'),'-I'+str(src/'Link'),'-I'+str(src/'BLE'),
    str(root/'tests/tests_link/test_link.c'),str(src/'Link/controller_link.c'),str(src/'BLE/ble.c'),'-o',str(out)],check=True)
subprocess.run([str(out)],check=True,timeout=30)
