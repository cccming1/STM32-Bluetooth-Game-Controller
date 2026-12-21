"""Compile/link the complete firmware without writing into CubeIDE's build dirs."""
from pathlib import Path
import concurrent.futures, json, os, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
bundled=sorted(Path('/Applications/STM32CubeIDE.app/Contents/Eclipse/plugins').glob('*/tools/bin/arm-none-eabi-gcc'))
gcc=os.environ.get('ARM_GCC') or (str(bundled[-1]) if bundled else shutil.which('arm-none-eabi-gcc'))
if not gcc: raise SystemExit('Set ARM_GCC to your arm-none-eabi-gcc executable')
out=Path(tempfile.mkdtemp(prefix='motionpad-build-'))
includes=['Core/Inc','Drivers/STM32F1xx_HAL_Driver/Inc','Drivers/STM32F1xx_HAL_Driver/Inc/Legacy','Drivers/CMSIS/Device/ST/STM32F1xx/Include','Drivers/CMSIS/Include']
base=[gcc,'-mcpu=cortex-m3','-mthumb','-mfloat-abi=soft','-DUSE_HAL_DRIVER','-DSTM32F103xE','--specs=nano.specs']+['-I'+str(root/x) for x in includes]
sources=sorted((root/'Core').rglob('*.c'))+sorted((root/'Drivers/STM32F1xx_HAL_Driver/Src').glob('*.c'))+sorted((root/'Core/Startup').glob('*.s'))
def compile_one(p):
 obj=out/(str(p.relative_to(root)).replace('/','_')+'.o')
 flags=['-std=gnu11','-O0','-g3','-ffunction-sections','-fdata-sections','-Wall','-Wextra'] if p.suffix=='.c' else []
 result=subprocess.run(base+flags+['-c',str(p),'-o',str(obj)],capture_output=True,text=True)
 return obj,result
with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool: results=list(pool.map(compile_one,sources))
log='\n'.join(r.stdout+r.stderr for _,r in results if r.stdout or r.stderr)
(out/'compile.log').write_text(log)
if log: print(log)
if any(r.returncode for _,r in results): raise SystemExit('Compilation failed; see '+str(out))
elf=out/'motionpad.elf'
args=base+['-T'+str(root/'STM32F103ZETX_FLASH.ld'),'--specs=nosys.specs','-Wl,--gc-sections','-Wl,-Map='+str(out/'firmware.map'),'-static','-o',str(elf)]+[str(o) for o,_ in results]+['-Wl,--start-group','-lc','-lm','-Wl,--end-group']
r=subprocess.run(args,text=True,capture_output=True)
(out/'link.log').write_text(r.stdout+r.stderr)
if r.stdout or r.stderr: print(r.stdout+r.stderr)
if r.returncode: raise SystemExit('Link failed; see '+str(out))
size=subprocess.check_output([str(Path(gcc).with_name('arm-none-eabi-size')),str(elf)],text=True)
print(size)
summary={'status':'FULL_BUILD_OK','sources':len(sources),'compiler':gcc,'output':str(out),'size':size,'compiler_diagnostics':log,'link_diagnostics':r.stdout+r.stderr}
(out/'result.json').write_text(json.dumps(summary,indent=2))
print(json.dumps(summary,indent=2))
