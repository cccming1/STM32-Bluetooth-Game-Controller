"""Host tests: real ST register driver + fake bus; no physical GPIO emulation."""
from pathlib import Path
import subprocess,sys,tempfile
root=Path(__file__).resolve().parents[1]
imu=root/'Core/Src/IMU'
mock=root/'tests/tests_imu'
out=Path(tempfile.mkdtemp(prefix='motionpad-imu-test-'))/'test_imu'
subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-U__weak','-D__weak=__attribute__((weak))','-fsanitize=address,undefined','-I'+str(mock),'-I'+str(imu),str(mock/'test_imu.c'),str(imu/'imu.c'),str(imu/'imu_math.c'),str(imu/'lsm6dsv16x_reg.c'),'-lm','-o',str(out)],check=True)
subprocess.run([str(out)],check=True,timeout=15)
# Real software I2C driver against a bit-level sensor model.
bus=root/'tests/tests_imu_bus'
bus_out=out.with_name('test_imu_bus')
bus_source=Path(sys.argv[1]) if len(sys.argv)>1 else imu/'imu_bus.c'
subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(bus),'-I'+str(imu),str(bus/'test_imu_bus.c'),str(bus_source),'-o',str(bus_out)],check=True)
subprocess.run([str(bus_out)],check=True,timeout=60)
