"""Bake the game's mechanical effects on a PC with Python and NumPy.

The source is the original kart pulse, exhaust pipe, tyre and impact model.
Rebuild package/sfx.pcm and src/sfx_pcm.h. No external assets.
"""
import argparse
from pathlib import Path
import numpy as np

RATE = 16000
ENGINE_N = 6400
ENGINE_COUNT = 16
BASE_RPM = 1000
RPM_DELTA = 400
REVOLUTIONS = 20  # Ten complete 720-degree cycles per PCM row
NOISE_N = 9600
PADS = 768

def response(hz, bass_db=6):
    # Cosine shoulders keep the impulse short. Both passbands are flat.
    knots = [(0, 0), (80, 0), (200, bass_db), (400, bass_db), (700, 0),
             (900, -5), (1100, -5), (1600, 0), (RATE//2, 0)]
    db = np.zeros_like(hz, dtype=np.float64)
    for (a, lo), (b, hi) in zip(knots, knots[1:]):
        t = np.clip((hz-a)/(b-a), 0., 1.)
        db += (hi-lo) * (.5-.5*np.cos(np.pi*t))
    return 10**(db/20)

def virtual_bass(spec, freq):
    """Reinforce low exhaust orders on small speakers, before motor EQ."""
    # Retain each order's timing by multiplying phase along with frequency.
    # Integer bins wrap on the original crank loop and avoid cross products.
    src = np.flatnonzero((freq>=50) & (freq<=164))
    low = spec[src]
    phase = low/np.maximum(np.abs(low), 1e-12)
    low *= np.interp(freq[src], [50, 75, 134, 164], [0, 1, 1, 0])
    enhanced = spec.copy()
    enhanced[2*src] += .13*low*phase
    enhanced[3*src] += .075*low*phase**2
    return enhanced

def noise(seed, n):
    r = 0x9f382b17 ^ (seed*1234567)
    for _ in range(n):
        r ^= (r << 13) & 0xffffffff
        r ^= r >> 17
        r ^= (r << 5) & 0xffffffff
        yield (r >> 18)-8192

def engine(rpm):
    """Two unequal cross-plane exhaust paths, recorded in crank-angle space.

    Every row has the *same* 80 exhaust events and stochastic pressure history.
    Only the physical durations of the resonances and gas flow vary with RPM.
    This lets the player interpolate banks without adding another firing rate.
    """
    sample_rate = ENGINE_N * rpm / (60 * REVOLUTIONS)
    freq = np.fft.rfftfreq(ENGINE_N, 1/sample_rate)
    omega = 2j*np.pi*freq
    load = (rpm-BASE_RPM)/(RPM_DELTA*(ENGINE_COUNT-1))
    rnd = np.random.default_rng(734911)
    firing = np.zeros((2,ENGINE_N))
    n = 4*REVOLUTIONS
    interval = ENGINE_N/n
    for i in range(n):
        # Cylinder arrivals on the left: 270, 180, 90, 180 crank degrees.
        bank = (0,1,1,0,1,0,0,1)[i%8]
        delay = (0.,.31,-.20,-.39,.28,-.11,-.29,.26)[i%8]
        time = i*interval + delay + rnd.normal()*(5.0-2.3*load)
        at = int(np.floor(time))
        amplitude = (1.,.90,1.08,.83,1.,1.23,.81,1.09)[i%8]*(1+rnd.normal()*.19)
        firing[bank,at % ENGINE_N] += amplitude*(1-time+at)
        firing[bank,(at+1) % ENGINE_N] += amplitude*(time-at)
    left,right = np.fft.rfft(firing,axis=1)
    # The second manifold arrives later and the near side dominates.
    delay = np.exp(-omega*(.00195-.00029*load))
    burn = (left + .46*right*delay)
    def chamber(center,q):
        z = 1j*freq/center
        return z/(q*(1.+z*z)+z)
    # Rapid blowdown followed by a broader negative exhaust reflection.
    # All impulse responses wrap around the ring, including the last event.
    shape = 1/((1+omega*.00026)*(1+omega*(.00145-.00059*load)))
    reflection = 1-.47*np.exp(-omega*.0046)/(1+omega*.00039)
    runner = (.44+1.1*chamber(88,1.28)+1.21*chamber(143,1.64)
              +.36*chamber(253,1.65)+.58*chamber(546,1.38))
    exhaust = burn*shape*reflection*runner
    # Broadband induction rasp and the uneven hiss of individual valves.
    pressure = np.fft.irfft(burn/(1+omega*.00135))
    turbulent = rnd.normal(size=ENGINE_N)*(.10+pressure/np.mean(pressure))
    airflow = np.fft.rfft(turbulent)
    intake = (.34*chamber(123,1.04)+.16*chamber(357,1.33)
              +.46*chamber(765,1.23)+.44*chamber(1850,1.6))
    signal = exhaust + airflow*intake*(.042+.06*load)
    signal *= (omega/(omega+2*np.pi*38))**2
    # Protect the 16 kHz output when either neighbouring bank is sped up.
    limit = min(.435*sample_rate,5300.)
    signal *= np.clip((limit-freq)/(.18*limit),0.,1.)
    dry = np.fft.irfft(signal)
    dry *= (1740.+380.*load)/np.std(dry)
    return dry,sample_rate

def mechanism(kind, size, seed):
    mid = low = tyre = flex = dc = body = 0
    impact = 8800
    blast = 3900
    pcm = []
    for i, rnd in enumerate(noise(seed,size)):
        mid += (rnd-mid)>>2
        low += (rnd-low)>>5
        hiss = rnd-mid
        if kind == "air":
            mixed = ((mid+3*low)*940)>>12
        elif kind == "jet":
            mixed = ((mid+2*low+(hiss>>3))*2240)>>12
        elif kind in ("rubber", "skid"):
            k = (1320 if kind == "rubber" else 2260)+(low>>3)
            tyre += (flex*k)>>12
            flex += ((hiss-tyre-(flex>>2))*k)>>12
            mixed = ((flex+(hiss>>1))*1760)>>12
        elif kind == "scrape":
            mixed = ((hiss+low*2)*(2140+((low*2140)>>13)))>>12
        elif kind in ("crash", "barrier"):
            body += (((rnd*impact)>>12)-body)>>3
            mixed = body*2+((hiss*impact)>>14)
            impact -= (impact+511)>>9
        else:
            level = dict(click=3000, select=4400, relay=5100, start=6200)[kind]
            t = i if i<143 else i-143
            envelope = (128-t)**2 if t<128 else 0
            amp = (envelope*level)>>(14 if i<143 else 15)
            if t<8:
                amp = amp*t>>3
            mixed = (rnd+(3000 if t<12 else -300))*amp>>13
            if kind == "start":
                mixed += ((mid+hiss)*blast)>>13
                blast -= (blast+1023)>>10
        dc += (mixed-dc+64)>>7
        pcm.append(mixed-dc)
    return np.asarray(pcm, dtype=np.float64)

def render(name, size, seed, loop, hz, report):
    sr = RATE
    if name=="motor":
        dry,sr = engine(hz)
    elif loop:
        # Take a steady-state slice. The last crossfade reaches the previous
        # sample of the next period before the circular FFT is applied.
        raw = mechanism(name, size+2*PADS, seed)[PADS:]
        dry = raw[:size].copy()
        t = np.linspace(0, np.pi/2, PADS)
        dry[:PADS] = raw[:PADS]*np.sin(t)+raw[size:]*np.cos(t)
    else:
        dry = np.pad(mechanism(name, size, seed), (64, 128))
    freq = np.fft.rfftfreq(len(dry), 1/sr)
    spec = np.fft.rfft(dry)
    if name=="motor":
        shaped = virtual_bass(spec, freq) * response(freq, bass_db=9)
    else:
        shaped = spec * response(freq)
    wet = np.fft.irfft(shaped, n=len(dry))
    if not loop:
        wet[:32] *= np.linspace(0, 1, 32)
        wet[-96:] *= np.linspace(1, 0, 96)
    if np.max(np.abs(wet))>=32767:
        raise ValueError(f"Insufficient headroom for {name}")
    pcm = np.rint(wet).astype('<i2')
    if report:
        measured = np.fft.rfft(pcm)
        gains = []
        for a,b in [(200,400), (900,1100), (1800,7000)]:
            idx = (freq>=a)&(freq<=b)
            gains.append(20*np.log10(np.linalg.norm(measured[idx])/np.linalg.norm(spec[idx])))
        unit="RPM" if name=="motor" else "   "
        print(f"{name:9s} {hz:4d}{unit} n={len(pcm):4d} peak={abs(pcm).max():5d} "
              + " ".join(f"{gain:+.3f}" for gain in gains))
    return pcm

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report",action="store_true",help="Compare dry and final PCM band energy")
    parser.add_argument("--out",type=Path,default=Path(__file__).resolve().parents[1]/"src/sfx_pcm.h")
    parser.add_argument("--bank",type=Path,default=Path(__file__).resolve().parents[1]/"package/sfx.pcm")
    args=parser.parse_args()
    if args.report:
        print("Motor EQ +9 dB with virtual bass. Other effects +6 dB. All at -5 dB near 1 kHz.")
        print("Level change dB: 200-400 Hz, 900-1100 Hz, 1800-7000 Hz")
    out = ["/* Generated by tools/bake_sfx.py. PCM16 mono. Engine rows span ENGINE_REVS turns, other clips 16 kHz. EQ baked in. */",
           "#pragma once", "#include <stdint.h>",
           f"enum {{ ENGINE_BASE_RPM={BASE_RPM}, ENGINE_STEP_RPM={RPM_DELTA}, ENGINE_REVS={REVOLUTIONS} }};",
           f"enum {{ ENGINE_N={ENGINE_N}, ENGINE_COUNT={ENGINE_COUNT}, NOISE_N={NOISE_N} }};"]
    bank=bytearray()
    out.extend(["typedef struct {","    int16_t pcm_engine[ENGINE_COUNT][ENGINE_N];"])
    for i in range(ENGINE_COUNT):
        bank.extend(render("motor", ENGINE_N, i, True, BASE_RPM+RPM_DELTA*i, args.report).tobytes())
    for seed,name in enumerate(("air","jet","rubber","skid","scrape","crash","barrier","click","select","relay","start"),20):
        oneshot = dict(crash=3200,barrier=3400,click=272,select=272,relay=272,start=5350)
        pcm=render(name,oneshot.get(name,NOISE_N),seed,name not in oneshot,0,args.report)
        out.append(f"    int16_t pcm_{name}[{len(pcm)}];")
        bank.extend(pcm.tobytes())
    out.extend(["} SfxBank;","extern SfxBank *sfx_bank;"])
    args.bank.write_bytes(bank)
    args.out.write_bytes(("\n".join(out)+"\n").encode("ascii"))
    print(f"PCM bytes: {len(bank)}")

if __name__=="__main__":
    main()
