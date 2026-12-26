"""Generate the public edition's synthesized effects. No source recordings."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent / 'Runtime'))
import numpy as np
import wave
root = Path(__file__).resolve().parents[1] / 'Intermediate' / 'Foley'
root.mkdir(exist_ok=True,parents=True)
rate = 48000
rng = np.random.default_rng(1801)
loops = {'core':58,'intake':330,'wind':1230,'cabin':91,'road':127,'rain':4240,
         'air':720,'Turbine':206,'Slipstream':561,'JetField':173,'AirBuffet':42}
events = {'blast':45,'latch':674,'lock':483,'hydraulic':841,'DoorDrive':169,'Detach':286,
          'SparkJet':262,'FlyRush':322,'LatchBass':71,'PlumeBass':58,'BurnerLight':39,'PressureWave':61}
for name,hz in {**loops,**events}.items():
    loop = name in loops
    n = (6 if loop else 2)*rate
    t = np.arange(n)/rate
    freq = np.fft.rfftfreq(n,1/rate)
    def band(center,width):
        density = np.exp(-.5*((freq-center)/width)**2)
        x = np.fft.irfft(np.fft.rfft(rng.standard_normal(n))*density)
        return x/x.std()
    x = .54*band(hz,.61*hz)+.31*band(hz*2.1,1.8*hz)
    if loop:
        if name in ('core','Turbine','JetField','intake'):
            x += .37*band(65,31)+.14*np.sin(2*np.pi*t*(hz*3+124))+ .09*band(1840,55)
        if name=='rain':
            x *= .62 + .27*np.abs(band(54,41))
        x *= .87+.073*band(1.5,.61)
    else:
        weight = 2.4 if name in ('SparkJet','FlyRush','DoorDrive','hydraulic') else 10.
        x += .52*band(1803,1561)*np.exp(-8*t)
        x += .87*np.sin(2*np.pi*hz*(.7*t+.039*(1.-np.exp(-14*t))))
        x *= np.minimum(1.,t*420.)*np.exp(-weight*t)
        if name=='PressureWave': x += .79*np.roll(x,round(.129*rate))
        x *= np.minimum(1.,(2.-t)*12.)
    pcm = (x*min(.68/max(abs(x)),.09/x.std())*32767.).astype('<i2')
    with wave.open(str(root/(name+'.wav')), 'wb') as f:
        f.setparams((1,2,rate,n,'NONE','NONE'))
        f.writeframes(pcm.tobytes())
