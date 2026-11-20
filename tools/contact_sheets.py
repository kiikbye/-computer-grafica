"""Create labeled thumbnails of the unmodified OpenGL captures. Requires Pillow."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import math
root=Path(__file__).resolve().parents[1]
try: font=ImageFont.truetype('C:/Windows/Fonts/arial.ttf',17)
except OSError: font=ImageFont.load_default()
for week in (11,12):
    folder=root/f'week{week}/screenshots';files=sorted(folder.glob('*.png'))
    sheet=Image.new('RGB',(4*340,math.ceil(len(files)/4)*245+55),(16,23,34));d=ImageDraw.Draw(sheet)
    d.text((18,15),f'WEEK {week} | actual OpenGL framebuffer captures',font=font,fill=(238,244,250))
    for i,file in enumerate(files):
        im=Image.open(file).convert('RGB');im.thumbnail((328,205))
        x=(i%4)*340+6;y=(i//4)*245+55;sheet.paste(im,(x,y))
        d.text((x+3,y+208),file.name,font=font,fill=(201,213,227))
    sheet.save(folder/'contact-sheet.jpg',quality=92)
