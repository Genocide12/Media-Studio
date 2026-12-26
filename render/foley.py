"""Generate original preview effects offline, without publishing any audio packs."""
from array import array
import math
import random
import sys
import wave

SR = 44100
rng = random.Random(7)
track = [0.] * (SR * 5)

def hit(at, weight=1., pitch=1.):
    # Key travel and spring return, with a damped plastic case resonance.
    for delay, level in [(0, weight), (.048, weight * .44)]:
        start = round((at + delay) * SR)
        for i in range(round(SR * .09)):
            t = i / SR
            phi = math.tau * t * pitch
            shell = .48*math.sin(335*phi) + .27*math.sin(939*phi) + .15*math.sin(1671*phi)
            snap = rng.uniform(-1, 1) * math.exp(-600*t)
            track[start+i] += level * (snap + shell * math.exp(-132*t))

def meow(at, pitch, length, level):
    # One curved pitch contour with a moving vocal-tract resonance.
    phi = 0.
    for i in range(round(length * SR)):
        u = i / (length * SR)
        freq = pitch * (.75 + .38 * math.sin(math.pi * u**.62) - .18*u + .009*math.sin(u*31))
        phi += math.tau * freq / SR
        env = min(1., u * 13, (1-u)*5) * (.8 + .17*math.sin(5*u))
        jaw = math.sin(math.pi * u**.72)
        v = .47 * math.sin(phi)
        for n in range(2, 10):
            formant = math.exp(-((n*freq - 630 - 615*jaw)/380)**2)
            v += (formant + .32*math.exp(-((n*freq - 2710 + 800*u)/500)**2)) * math.sin(phi*n) / n
        track[round(at*SR)+i] += level * env * v

def puff(at):
    filtered = 0.
    for i in range(round(.24 * SR)):
        u = i / (.24 * SR)
        filtered += (.016 + .14*u) * (rng.uniform(-1, 1)-filtered)
        track[round(at*SR)+i] += .55 * filtered * math.sin(math.pi*u)**2

puff(.005)
for i in range(18):
    hit(.17 + i*.12 + rng.random()*.045, rng.uniform(.14,.28), rng.uniform(.88,1.26))
hit(2.49,.47,.8)
for at in [3.125,4.375]:
    puff(at)
    hit(at+.295,.36,.53)
meow(3.46, 580, .49, .49)
meow(4.68, 754, .309, .45)
with wave.open(sys.argv[1], 'wb') as out:
    out.setparams((1,2,SR,0,'NONE',''))
    samples = array('h', (int(max(-1,min(1,v))*32000) for v in track))
    if sys.byteorder != 'little':
        samples.byteswap()
    out.writeframes(samples.tobytes())
