"""Pack three local Designer outputs for the Unreal masks sampler."""
from pathlib import Path
import numpy as np,sys
from PIL import Image
root=Path(sys.argv[1])
def read(key):
    a=np.asarray(Image.open(root/('ValeHide_Fibre_'+key+'.png')).convert('L'),'f')
    return np.clip((a-a.mean())/max(a.std(),1),-3,3)
fold,pore,flake=map(read,('Fold','Pore','Flake'))
h=.55*fold+.33*pore+.12*flake
def delta(dim): return np.roll(h,-1,axis=dim)-np.roll(h,1,axis=dim)
channels=np.stack((.5-.30*delta(1),.5-.30*delta(0),.5+.19*pore,.5+.17*flake),axis=2)
Image.fromarray(np.clip(channels*255+.5,0,255).astype('uint8')).save(root/'T_DenFibre.tga')
