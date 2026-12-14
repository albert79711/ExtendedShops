#!/usr/bin/env python3
"""Makes docs/images/social-preview.png (1280 x 640), the picture GitHub shows when the repository is linked
somewhere: the logo between the two cut-out figures of the README banner, important things 40 px from the edges.
It is uploaded by hand: repository Settings > Social preview > Edit > Upload an image. Needs Pillow and Inter."""
from PIL import Image, ImageDraw, ImageFilter, ImageFont
SS=2; W,H=1280*SS,640*SS
GROUND,TEXT,TEXT2,ACCENT=(20,20,21),(237,237,237),(190,190,196),(219,39,119)
def font(w,s,display=False):
    return ImageFont.truetype(f"/usr/share/fonts/opentype/inter/Inter{'Display' if display else ''}-{w}.otf", s*SS)
def cover(path,cw,ch,fx=.5,fy=.5,zoom=1.0):
    p=Image.open(path).convert("RGB"); sh=p.size[1]*zoom; sw=sh*cw/ch
    if sw>p.size[0]: sw,sh=p.size[0],p.size[0]*ch/cw
    x0=min(max(p.size[0]*fx-sw/2,0),p.size[0]-sw); y0=min(max(p.size[1]*fy-sh/2,0),p.size[1]-sh)
    return p.crop((round(x0),round(y0),round(x0+sw),round(y0+sh))).resize((cw,ch),Image.LANCZOS)
def make(out):
    im=Image.new("RGB",(W,H),GROUND)
    bg=cover("docs/images/shots/bg-palms.jpg",W,H).filter(ImageFilter.GaussianBlur(4*SS))
    im=Image.blend(im,bg,0.55)
    glow=Image.new("RGB",(W,H),GROUND); d=ImageDraw.Draw(glow)
    d.ellipse([-200*SS,150*SS,420*SS,760*SS],fill=ACCENT); d.ellipse([900*SS,-120*SS,1450*SS,380*SS],fill=(124,58,237))
    im=Image.blend(im,glow.filter(ImageFilter.GaussianBlur(160*SS)),0.38)
    def fig(name,fh,cx,top):
        f=Image.open(f"docs/images/cutouts/{name}.png").convert("RGBA")
        f=f.resize((round(f.size[0]*fh*SS/f.size[1]),fh*SS),Image.LANCZOS)
        sh=Image.new("RGBA",(W,H),(0,0,0,0)); sh.paste((0,0,0,150),(cx*SS-f.size[0]//2+10*SS,top*SS+10*SS),f.getchannel("A"))
        im.paste(Image.new("RGB",(W,H),(0,0,0)),(0,0),sh.filter(ImageFilter.GaussianBlur(18*SS)).getchannel("A"))
        im.paste(f,(cx*SS-f.size[0]//2,top*SS),f)
    fig("lucia-black",640,235,70); fig("jason-orange",600,1040,80)
    # fade to ground at the bottom, dark band in the middle
    m=Image.new("L",(1,H),0); fade=150*SS
    m.putdata([0]*(H-fade)+[round(235*(y/fade)**1.4) for y in range(fade)])
    im.paste(Image.new("RGB",(W,H),GROUND),(0,0),m.resize((W,H)))
    e=Image.new("L",(W,1),0); half,soft=170*SS,200*SS
    e.putdata([round(150*min(1,max(0,1-(abs(x-W/2)-half)/soft))) for x in range(W)])
    im.paste(Image.new("RGB",(W,H),GROUND),(0,0),e.resize((W,H)))
    logo=Image.open("docs/images/banner_src/logo.png").convert("RGBA"); logo=logo.crop(logo.getbbox())
    lh=330*SS; logo=logo.resize((round(logo.size[0]*lh/logo.size[1]),lh),Image.LANCZOS)
    im.paste(logo,((W-logo.size[0])//2,58*SS),logo)
    d=ImageDraw.Draw(im)
    def centre(t,f,y,fill):
        d.text(((W-d.textlength(t,font=f))/2,y*SS),t,font=f,fill=fill)
    centre("Every style. Every shop.",font("SemiBold",38,True),410,TEXT)
    d.rounded_rectangle([W/2-28*SS,468*SS,W/2+28*SS,472*SS],2*SS,fill=ACCENT)
    centre("A GTA VI mod for Jason and Lucia",font("Regular",22),490,TEXT2)
    centre("5,000+ unlocked NPC styles · no trainer menu",font("Regular",22),522,TEXT2)
    im.resize((1280,640),Image.LANCZOS).save(out)
make("docs/images/social-preview.png")
