from pathlib import Path
import shutil, subprocess
root = Path(__file__).resolve().parent
dst = root / 'firmware'
if dst.exists():
    raise SystemExit('firmware already exists. Use a clean checkout.')
rev = '275a70764fb24fb7c9bd0e2aee5112d51a313902'
subprocess.run(['git','clone','--depth','1','--branch','v2.6.1','https://github.com/78/xiaozhi-esp32.git',str(dst)],check=True)
if subprocess.check_output(['git','rev-parse','HEAD'],cwd=dst,text=True).strip()!=rev:
    raise SystemExit('Unexpected upstream revision')
shutil.copytree(root/'overlay',dst,dirs_exist_ok=True)
shutil.copyfile(root/'board.defaults',dst/'board.defaults')
