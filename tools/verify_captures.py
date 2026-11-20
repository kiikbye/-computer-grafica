"""Check actual renderer output; run both C++ --capture commands first. Requires Pillow."""
from pathlib import Path
from PIL import Image, ImageChops, ImageStat
import sys

ROOT=Path(__file__).resolve().parents[1]
checks=[]
def load(week,name):
    with Image.open(ROOT/f'week{week}/screenshots/{name}.png') as im:
        return im.convert('RGB')
def check(label,condition):
    checks.append(bool(condition));print(('PASS ' if condition else 'FAIL ')+label)
def close(label,a,b,tolerance=1,mask=None):
    diff=ImageChops.difference(a,b)
    if mask is not None: diff=Image.composite(diff,Image.new('RGB',a.size),mask)
    maximum=max(hi for lo,hi in diff.getextrema())
    check(f'{label} (max channel error={maximum})',maximum<=tolerance)

for week,minimum in [(11,20),(12,19)]:
    files=list((ROOT/f'week{week}/screenshots').glob('*.png'))
    check(f'week{week}: at least {minimum} actual captures',len(files)>=minimum)
    for file in files:
        with Image.open(file) as im:
            check(f'{file.parent.parent.name}/{file.name}: PNG 1280x800',im.format=='PNG' and im.size==(1280,800))

a=load(12,'01-blend-0');b=load(12,'03-blend-1');half=load(12,'02-blend-05')
close('mix(a,b,0.5)',half,Image.blend(a,b,.5),1)
close('broken units at blend=0 gives pattern',load(12,'04-broken-units'),b,0)
close('wrong ID at blend=1 equals empty-unit black result',load(12,'05-wrong-id'),load(12,'04b-broken-units-blend-1'),0)
close('LDR add and clamp-add agree',load(12,'07-add'),load(12,'07b-clamp-add'),0)
background=Image.new('RGB',a.size,a.getpixel((0,0)))
mask=ImageChops.difference(a,background).convert('L').point(lambda p:255 if p else 0)
close('multiply arithmetic on cube',load(12,'06-multiply'),ImageChops.multiply(a,b),2,mask)
close('add arithmetic on cube',load(12,'07-add'),ImageChops.add(a,b),2,mask)
black=Image.composite(Image.new('RGB',a.size),background,mask)
close('empty unit renders a black cube',load(12,'04b-broken-units-blend-1'),black,0)
base=load(11,'01-basic')
close('invalid MAG leaves texture unchanged',load(11,'10a-invalid-mag-actual'),base,0)
close('fix restores original texture',load(11,'10b-fixed'),base,0)
close('incomplete mipmap renders a black cube',load(11,'10-black-cube'),black,0)
for week,x,y in [(11,'06-nearest','07-linear'),(11,'08-no-mipmap','09-mipmap'),(11,'16-floor-no-aniso','17-floor-aniso'),(11,'14-flow-time-0','15-flow-time-5'),(12,'09-gradient','10-smoothstep')]:
    check(f'week{week} {x} differs from {y}',ImageChops.difference(load(week,x),load(week,y)).getbbox() is not None)
for week,name,mode in [(11,'container','RGB'),(11,'custom','RGBA'),(12,'container','RGB'),(12,'pattern','RGB'),(12,'logo','RGBA')]:
    with Image.open(ROOT/f'week{week}/assets/{name}.png') as im:
        check(f'week{week}/{name}: 512x512 {mode}',im.size==(512,512) and im.mode==mode)
        if mode=='RGBA':
            hist=im.getchannel('A').histogram();check(f'{name}: transparent, opaque and intermediate alpha',hist[0]>0 and hist[255]>0 and sum(hist[1:255])>0)
for week in [11,12]:
    log=(ROOT/f'week{week}/screenshots/run.log').read_text(encoding='utf-8-sig')
    check(f'week{week}: C++ controls and renderer checks passed','Controls: 30 vs 144 FPS, UV/blend rate and clamps: PASS' in log and 'captures: PASS' in log)
    check(f'week{week}: no unexpected errors','FAIL' not in log and 'GL error' not in log)
print(f'\n{sum(checks)}/{len(checks)} checks passed')
sys.exit(0 if all(checks) else 1)
