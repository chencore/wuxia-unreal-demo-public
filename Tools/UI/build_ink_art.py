"""Generate original lacquer and paper textures for the Wuxia HUD."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import numpy as np

OUT=Path(__file__).resolve().parents[2]/'ArtSource/UI'
OUT.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(919)

def noise(w,h,step):
    raw=rng.integers(0,256,(max(2,h//step),max(2,w//step)),dtype=np.uint8)
    return np.asarray(Image.fromarray(raw).resize((w,h),Image.Resampling.BICUBIC)).astype(float)/255-.5

def surface(name,w,h,tint,grain,worn,paper=False):
    yy,xx=np.mgrid[:h,:w]
    edge=(abs(xx/(w-1)-.5)*2)**2.5+(abs(yy/(h-1)-.5)*2)**3
    fibers=noise(w,h,2)*grain+noise(w,h,26)*grain*.65+noise(w,h,94)*grain*.85
    value=np.array(tint)[None,None,:]+fibers[:,:,None]-worn*edge[:,:,None]
    rgb=Image.fromarray(np.clip(value,0,255).astype('uint8'),'RGB').convert('RGBA')
    if paper:
        wash=Image.new('RGBA',(w,h))
        d=ImageDraw.Draw(wash)
        # Quiet wash in the lower right, lifted from a simple mountain silhouette.
        for i,alpha in enumerate((22,28,31)):
            x0=660+i*62
            y0=181+i*16
            points=[(x0,h),(x0+18,y0+10),(x0+85,y0-24),(x0+138,y0+17),
                    (x0+197,y0-42),(x0+273,y0+10),(x0+324,y0-12),(w,h)]
            d.polygon(points,fill=(105,113,97,alpha))
        wash=wash.filter(ImageFilter.GaussianBlur(5))
        rgb=Image.alpha_composite(rgb,wash)
        d=ImageDraw.Draw(rgb)
        for i in range(17):
            x=int(rng.uniform(790,1020)); y=int(rng.uniform(220,255))
            d.line((x,y,x+int(rng.uniform(1,7)),y-4),fill=(136,127,103,255))
    rgb.convert('RGB').save(OUT/(name+'.png'),optimize=True)

surface('T_JianghuLacquer',512,256,(29,35,32),9,5)
surface('T_JianghuPaper',1024,256,(234,221,187),11,13,True)
