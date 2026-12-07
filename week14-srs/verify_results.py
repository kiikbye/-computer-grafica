"""Check the submitted artifacts, GPU results, rendered mode changes and actual MP4."""
from pathlib import Path
from PIL import Image,ImageChops,ImageStat
import csv,math,json,subprocess,shutil
base=Path(__file__).resolve().parent
results=[]
def check(name,value):
    results.append(bool(value));print(('PASS ' if value else 'FAIL ')+name)
names=['01-stand','02-phong','03-blinn','04-no-specmap','05-no-attenuation','06-spotlight','07-closeup-E']
images={}
check('exactly seven required PNG screenshots',len(list((base/'screenshots').glob('*.png')))==7)
for name in names:
    with Image.open(base/'screenshots'/f'{name}.png') as im:
        check(f'{name}: PNG, 1280x800',im.format=='PNG' and im.size==(1280,800))
        images[name]=im.convert('RGB')
close=ImageChops.difference(images['01-stand'],images['03-blinn']).getbbox() is None
check('overview equals Blinn baseline at identical time/camera',close)
region=(0,160,1280,700)
baseline=images['03-blinn'].crop(region)
for name in ['02-phong','04-no-specmap','05-no-attenuation','06-spotlight']:
    delta=ImageChops.difference(images[name].crop(region),baseline)
    check(f'{name}: actual geometry pixels change outside HUD',delta.getbbox() is not None and sum(ImageStat.Stat(delta).mean)>.01)
brightness=lambda im:sum(ImageStat.Stat(im).mean)
check('attenuation OFF increases scene brightness',brightness(images['05-no-attenuation'].crop(region))>brightness(baseline))
check('spotlight dims direct light outside cone',brightness(images['06-spotlight'].crop(region))<brightness(baseline))
check('specular map OFF increases reflected intensity',brightness(images['04-no-specmap'].crop(region))>brightness(baseline))
with (base/'verification/gpu-math.csv').open() as f: rows=list(csv.DictReader(f))
check('18 GPU math comparisons',len(rows)==18)
for row in rows:
    expected=float(row['expected']);gpu=float(row['gpu']);inp=float(row['input']);name=row['experiment']
    if name=='shininess': independent=.9**inp
    elif name=='attenuation': independent=1/(1+.09*inp+.032*inp*inp)
    elif name=='spotlight':
        a=math.cos(math.radians(12.5));b=math.cos(math.radians(17.5));independent=max(0,min(1,(math.cos(math.radians(inp))-b)/(a-b)))
    else: independent=expected
    check(f'{name}({inp:g}): independent reference',abs(independent-expected)<1e-10)
    check(f'{name}({inp:g}): actual GPU value',math.isfinite(gpu) and abs(expected-gpu)<=max(1e-6,abs(expected)*1e-4))
for name in ['container','container_specular']:
    with Image.open(base/'assets'/f'{name}.png') as im: check(f'{name}: RGB 512x512',im.mode=='RGB' and im.size==(512,512))
mask=Image.open(base/'assets/container_specular.png').convert('L')
check('specular map distinguishes metal and wood',mask.getpixel((25,250))>220 and mask.getpixel((256,350))<15)
log=(base/'verification/run.log').read_text(encoding='utf-8-sig')
check('C++ GPU/mesh/toggle/FPS checks passed','scale: PASS' in log and 'FAIL' not in log and 'GL error' not in log)
video=base/'demo.mp4'
probe=shutil.which('ffprobe')
metadata=json.loads(subprocess.check_output([probe,'-v','error','-show_entries','format=duration,size:stream=codec_name,width,height,r_frame_rate,nb_frames','-of','json',str(video)]))
s=metadata['streams'][0]
check('video: H.264 1280x800',s['codec_name']=='h264' and s['width']==1280 and s['height']==800)
check('video: 36 seconds, 24 fps, 864 frames',abs(float(metadata['format']['duration'])-36)<.05 and s['r_frame_rate']=='24/1' and s['nb_frames']=='864')
print(f'\n{sum(results)}/{len(results)} checks passed')
raise SystemExit(0 if all(results) else 1)
