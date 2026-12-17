"""Build a linear RGBA mask from Windbell's four Designer outputs. Python, Pillow and NumPy."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

def read(name):
    a=np.array(Image.open(Path(sys.argv[1])/(name+".png")),float)
    if a.ndim==3:a=a[:,:,0]
    print(name,a.shape,a.min(),a.max(),a.std())
    a=(a-a.mean())/max(.001,a.std())
    return np.clip(a,-3,3)

oak,oxide,scree,silt=map(read,['SplitOak','Oxide','Scree','Silt'])
y,x=np.indices(oak.shape)
# Irregular growth bands. Wrap the distortion in both directions.
j=(y+4*silt+2*oxide+5*np.sin(x*np.pi/256)).astype(int)%len(y)
v=silt[(y*4)%len(y),(x*4)%len(y)]
grain=.52*oak[j,x]+.32*np.sin(j*np.pi/8+.9*silt)+.25*oxide+.18*v
masks=[grain,.8*oxide+.25*silt,scree,.85*silt+.32*v]
image=np.stack([np.clip(a*48+128,1,254) for a in masks],axis=-1).astype('uint8')
Image.fromarray(image).save(Path(sys.argv[2])/'T_Bellwood.tga')
