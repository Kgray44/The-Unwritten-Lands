"""Original mono loops for two spatial emitters on the Windward channel."""
import numpy as np
if __package__:
    from .CoastSound import OUT, RATE, write
else:
    from CoastSound import OUT, RATE, write


def water(fast):
    seconds = 13 if fast else 17
    rng = np.random.default_rng(71254 if fast else 84353)
    n = RATE * seconds
    freq = np.fft.rfftfreq(n, 1/RATE)

    def noise(hz, octaves):
        spectrum = np.fft.rfft(rng.normal(size=n))
        spectrum *= np.exp(-.5 * (np.log2(np.maximum(1., freq)/hz) / octaves)**2)
        spectrum[freq < 50] = 0
        a = np.fft.irfft(spectrum, n=n)
        return a / a.std()

    def swell(knots):
        return np.interp(np.arange(n)*knots/n, np.arange(knots),
                         rng.uniform(.48, 1., knots), period=knots)

    # Slow eddies below the scrape of gravel and small intermittent bright tongues.
    signal = (.95 if fast else .29)*swell(16)*noise(213, .84)
    signal += swell(43)*noise(790 if fast else 1130, .81)*(.87 if fast else .46)
    signal += swell(93)*swell(8)*noise(3300, .68)*(.99 if fast else .28)
    # Bubble collapse. Scatter short chirps into packets and wrap their tails.
    ix = np.arange(int(.073*RATE))
    t = ix/RATE
    for _ in range(seconds*(39 if fast else 15)):
        group = rng.integers(n)
        for _ in range(rng.integers(2, 8)):
            onset = group + rng.integers(RATE//10)
            f = rng.uniform(340, 1350) * rng.uniform(.89, 2.2)
            tone = np.sin(2*np.pi*f*t*(1. + rng.uniform(.5, 5.)*t))
            attack = (1.-np.exp(-t*3500))*np.exp(-t*rng.uniform(102, 250))
            signal[(onset+ix)%n] += rng.uniform(.3, 2.5)*attack*(tone+.31*rng.normal(size=len(ix)))
    signal -= signal.mean()
    return np.tanh(.32*signal/signal.std())


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True, parents=True)
    for name, fast in (("SW_Runnel", False), ("SW_Riffle", True)):
        write(name, [water(fast)], .58)
