"""Dye the silk panels of the supplied robe while preserving the original UV seams."""
from pathlib import Path
import numpy as np
from PIL import Image

folder = Path(__file__).resolve().parents[2] / "ArtSource/Quality/XiakeWardrobe"
original = Image.open(folder / "T_Xiake_shangyi_Color.png").convert("RGBA")
pixels = np.asarray(original) / 255.0
rgb = pixels[:, :, :3]
light = rgb.mean(axis=2)
chroma = rgb.max(axis=2) - rgb.min(axis=2)
silk = np.clip((light - .52) / .16, 0, 1) * np.clip((.25 - chroma) / .12, 0, 1)
y, x = np.indices(light.shape)
# Interlocking lozenges with a small plum blossom woven into each repeat.
u = ((x + 19) % 88 - 44) / 44
v = ((y + 11) % 88 - 44) / 44
diamond = np.exp(-((abs(u) + abs(v) - .94) / .055)**2)
radius = np.hypot(u, v)
flower = np.exp(-((radius - .29 - .095*np.cos(5*np.arctan2(v,u))) / .05)**2)
pattern = np.maximum(diamond, flower)
for name, ground, thread in [
    ("Hero", (.80,.92,.95), (1.04,.83,.49)),
    ("Warden", (.23,.34,.42), (.41,.49,.51)),
]:
    dye = np.array(ground) + (np.array(thread)-ground) * pattern[:,:,None] * .85
    result = pixels.copy()
    result[:,:,:3] = rgb * (1 + silk[:,:,None] * (dye - 1))
    Image.fromarray((result.clip(0,1)*255+.5).astype('uint8')).save(folder / ('T_Brocade'+name+'.png'))
