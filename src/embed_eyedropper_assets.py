from PIL import Image
from pathlib import Path
import sys
p=Path(sys.argv[1])
b=(p/'eyedropper-button.png').read_bytes()
im=Image.open(p/'eyedropper-cursor.png').convert('RGBA')
pixels=[]
for r,g,b,a in im.getdata(): pixels += [b*a//255,g*a//255,r*a//255,a]
text='#pragma once\nstatic const unsigned char eye_button_png[]={'+','.join(map(str,(p/'eyedropper-button.png').read_bytes()))+'};\nstatic const unsigned char eye_cursor_bgra[]={'+','.join(map(str,pixels))+'};\nstatic constexpr int eye_cursor_width='+str(im.width)+',eye_cursor_height='+str(im.height)+';\n'
(p/'eyedropper_assets.h').write_text(text)
