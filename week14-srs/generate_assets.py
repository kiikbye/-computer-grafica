"""Original matched diffuse/specular maps. Pillow required; no external images."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import random,math
random.seed(14)
dest=Path(__file__).resolve().parent/'assets';dest.mkdir(exist_ok=True)
im=Image.new('RGB',(512,512));pix=im.load()
for y in range(512):
    for x in range(512):
        grain=7*math.sin(y*.19+3*math.sin(x*.03))+random.randrange(-7,8)
        pix[x,y]=tuple(int(c+grain) for c in (161,100,53))
spec=Image.new('RGB',(512,512),(8,8,8));d=ImageDraw.Draw(im);s=ImageDraw.Draw(spec)
for y in range(0,513,85): d.line((0,y,512,y),fill=(63,36,19),width=5)
for box in [(0,0,512,52),(0,460,512,512),(0,0,52,512),(460,0,512,512)]:
    d.rectangle(box,fill=(167,179,189),outline=(60,72,83),width=4)
    s.rectangle(box,fill=(240,240,240))
for x in (25,487):
    for y in (25,135,377,487):
        d.ellipse((x-7,y-7,x+7,y+7),fill=(57,66,76),outline=(229,233,234),width=2)
        s.ellipse((x-7,y-7,x+7,y+7),fill=(190,190,190))
fontpath='C:/Windows/Fonts/arialbd.ttf'
try:
    f=ImageFont.truetype(fontpath,40);small=ImageFont.truetype(fontpath,20)
except OSError:
    f=small=ImageFont.load_default()
d.rounded_rectangle((128,176,384,294),8,fill=(222,202,154),outline=(82,57,30),width=3)
d.text((157,185),'CARGO',font=f,fill=(62,50,35));d.text((158,242),'MATERIAL LAB',font=small,fill=(62,50,35))
im.save(dest/'container.png');spec.save(dest/'container_specular.png')
print('Created 512x512 RGB diffuse and matching RGB specular map; wood=8/255, metal=240/255')
