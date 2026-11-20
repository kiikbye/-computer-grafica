from PIL import Image, ImageDraw, ImageFont, ImageFilter
from pathlib import Path
import math, random

root=Path(__file__).resolve().parents[1]
fontpath='C:/Windows/Fonts/arialbd.ttf'
random.seed(11)
im=Image.new('RGB',(512,512)); p=im.load()
for y in range(512):
    for x in range(512):
        grain=8*math.sin(y*.15+4*math.sin(x*.015))+random.randrange(-8,9)
        p[x,y]=tuple(int(max(0,min(255,c+grain))) for c in (146,91,49))
d=ImageDraw.Draw(im)
for y in [0,128,256,384,511]: d.line((0,y,512,y),fill=(66,40,26),width=5)
for b in [(8,8,504,48),(8,464,504,504),(8,8,48,504),(464,8,504,504)]:
    d.rectangle(b,fill=(184,126,68),outline=(74,46,26),width=4)
d.line((46,464,464,48),fill=(71,43,24),width=50)
d.line((46,464,464,48),fill=(195,135,76),width=38)
for x in (28,484):
    for y in (28,144,368,484):
        d.ellipse((x-6,y-6,x+6,y+6),fill=(40,44,46),outline=(210,210,203),width=2)
d.rounded_rectangle((141,168,389,300),10,fill=(236,224,186),outline=(57,50,39),width=4)
d.text((162,180),'OPENGL',font=ImageFont.truetype(fontpath,39),fill=(48,49,41))
d.text((163,228),'CARGO 11 / 12',font=ImageFont.truetype(fontpath,22),fill=(65,62,44))
d.text((177,262),'TOP  ^  UV',font=ImageFont.truetype(fontpath,18),fill=(65,62,44))
container=im
pattern=Image.new('RGB',(512,512),(15,74,96));d=ImageDraw.Draw(pattern)
for y in range(-64,576,64):
    for x in range(-64,576,64):
        col=(24,168,181) if ((x+y)//64)%2==0 else (240,176,70)
        d.polygon([(x+32,y+3),(x+61,y+32),(x+32,y+61),(x+3,y+32)],fill=col)
        d.ellipse((x+24,y+24,x+40,y+40),fill=(15,74,96))
scale=4
logo=Image.new('RGBA',(512*scale,512*scale),(0,0,0,0));d=ImageDraw.Draw(logo)
def poly(points,color): d.polygon([(x*scale,y*scale) for x,y in points],fill=color)
poly([(256,70),(410,345),(102,345)],(248,243,223,255))
poly([(256,101),(256,300),(128,330)],(36,203,215,255))
poly([(256,101),(384,330),(256,300)],(246,171,67,255))
poly([(128,330),(256,300),(384,330),(256,419)],(105,97,226,255))
d.text((185*scale,433*scale),'PRISM',font=ImageFont.truetype(fontpath,36*scale),fill=(255,255,255,255))
logo=logo.filter(ImageFilter.GaussianBlur(1.8*scale)).resize((512,512),Image.Resampling.LANCZOS)
for week in (11,12):
    dest=root/f'week{week}'/'assets';dest.mkdir(parents=True,exist_ok=True)
    container.save(dest/'container.png')
    if week==11: logo.save(dest/'custom.png')
    else:
        pattern.save(dest/'pattern.png');logo.save(dest/'logo.png')
print('Assets generated: RGB container/pattern; RGBA custom/logo, 512x512')
