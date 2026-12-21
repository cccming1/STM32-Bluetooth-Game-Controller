from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
mock=root/'tests/tests_ble'
out=Path(tempfile.mkdtemp(prefix='somnia-ble-host-',dir='/private/tmp'))/'test_ble'
subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(mock),'-I'+str(root/'Core/Src/BLE'),str(mock/'test_ble.c'),str(root/'Core/Src/BLE/ble.c'),'-o',str(out)],check=True)
subprocess.run([str(out)],check=True)
