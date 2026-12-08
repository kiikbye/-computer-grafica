"""Verify actual captured lighting experiments. Run both --capture commands first."""
from pathlib import Path
from PIL import Image,ImageChops,ImageStat
import math
root=Path(__file__).resolve().parents[1]
checks=[]
def check(label,value):
 checks.append(bool(value));print(('PASS ' if value else 'FAIL ')+label)
def im(w,name):return Image.open(root/f'week{w}/screenshots/{name}.png').convert('RGB').crop((0,150,1280,730))
def bright(a):return sum(ImageStat.Stat(a).mean)
def different(w,a,b):check(f'week{w}: {a} vs {b}, actual scene pixels',ImageChops.difference(im(w,a),im(w,b)).getbbox() is not None)
for w,mincount in [(13,15),(14,21)]:
 files=list((root/f'week{w}/screenshots').glob('*.png'));check(f'week{w}: all mandatory and supplementary screenshots',len(files)>=mincount)
 for p in files:
  with Image.open(p) as image:check(f'week{w}/{p.name}: PNG 1280x800',image.format=='PNG' and image.size==(1280,800))
 log=(root/f'week{w}/screenshots/run.log').read_text(encoding='utf-8-sig')
 check(f'week{w}: renderer, mesh, dt and clamp checks','clamps: PASS' in log and 'FAIL' not in log and 'GL error' not in log)
 check(f'week{w}: normal vectors match hand calculation','0.371391,0.928477' in log and '0.928477,0.371391' in log and '46.3972' in log)
for a,b in [('04-wrong-normal','05-right-normal'),('08-gouraud','09-phong'),('02-light-moving','02b-light-moving'),('03-no-max','03a-with-max')]:different(13,a,b)
check('week13: ambient 0 < 0.1 < 0.5',bright(im(13,'06-ambient-0'))<bright(im(13,'06b-ambient-01'))<bright(im(13,'07-ambient-05')))
check('week13: max protects ambient',bright(im(13,'03-no-max'))<bright(im(13,'03a-with-max')))
check('week13: fragment lighting recovers central maximum',bright(im(13,'09-phong'))>bright(im(13,'08-gouraud')))
for a,b in [('02-phong','03-blinn'),('04-shin-2','06-shin-256'),('07-light-moving','07b-light-moving'),('07b-light-moving','07c-light-moving'),('09b-with-specmap','10-no-specmap'),('10-no-specmap','11-inverted-specmap')]:different(14,a,b)
check('week14: attenuation 7 < 20 < 100',bright(im(14,'08-att-7'))<bright(im(14,'08b-att-20'))<bright(im(14,'09-att-100')))
check('week14: mask removal increases reflected light',bright(im(14,'10-no-specmap'))>bright(im(14,'09b-with-specmap')))
check('hand calculation normal angle',abs(math.degrees(math.acos(2*2.5/(1+2.5**2)))-46.397181)<1e-5)
print(f'\n{sum(checks)}/{len(checks)} checks passed')
raise SystemExit(0 if all(checks) else 1)
