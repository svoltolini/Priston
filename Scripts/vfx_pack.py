"""Pack the four private linear fields in the same directory as the Designer export."""
from PIL import Image
import numpy as np
def channel(name):
    pixels=np.asarray(Image.open(name+".png"),float)
    lo,hi=np.percentile(pixels,(1,99))
    assert hi>lo
    print(name,pixels.shape,lo,hi)
    return Image.fromarray(np.uint8(np.clip((pixels-lo)*255/(hi-lo),0,255)))
Image.merge('RGBA',tuple(map(channel,['Mist','Crests','Froth','Curls']))).save('T_Spindrift.tga')
