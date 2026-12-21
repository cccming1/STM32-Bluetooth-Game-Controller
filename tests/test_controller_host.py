from pathlib import Path
import subprocess,tempfile,sys
root=Path(__file__).resolve().parents[1]
screen=root/'Core/Src/Screen'
out=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(tempfile.mkdtemp(prefix='motionpad-ui-'))
out.mkdir(parents=True,exist_ok=True)
exe=out/'controller_test'
subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-DSCREEN_PORT_H','-I'+str(root/'tests/tests_imu'),'-I'+str(screen),'-I'+str(root/'Core/Src/IMU'),'-I'+str(root/'Core/Src/BLE'),str(root/'tests/tests_controller/test_controller.c'),str(screen/'controller_ui.c'),str(screen/'controller_draw.c'),str(screen/'controller_font.c'),'-lm','-o',str(exe)],check=True)
subprocess.run([str(exe),str(out)],check=True,timeout=15)
print('PREVIEWS',out)
