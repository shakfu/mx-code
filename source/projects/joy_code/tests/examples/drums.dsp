# drums.dsp -- synthetic drums and Euclidean sequencing
#
# Load via: "load drums.dsp" (works alongside prelude.dsp)
#
# Drum voices take a trigger and return audio. Triggers should be
# single-sample impulses, as produced by clock and euclid.


# ------- clock and sequencing -------

# step clock: bpm steps_per_beat clock -> one impulse per step
# 120 4 clock = 16th notes at 120 BPM
def clock let | d b | b 60 / d * impulse

# Euclidean rhythm: clock steps pulses rotate euclid -> trigger on onset steps
# Spreads pulses evenly over steps: step i is an onset when (i * pulses) mod steps < pulses.
# rotate (0..steps) shifts the pattern later by that many steps.
# Step 0 is always an onset at rotate 0. This can be a rotation of the form in
# published tables: 8 5 0 euclid is x.x.xx.x; 8 5 6 euclid gives x.xx.xx.
def euclid let | r k n c | c n counter n + r - n mod k * n mod k lt c *


# ------- drum voices: trigger -> audio -------

# kick: sine with a fast downward pitch sweep, saturated
def kick let | t | t 0.04 decay 120 * 45 + sinosc t 0.35 decay * 1.5 * tanh

# snare: 185 Hz body plus high-passed noise
def snare let | t | t 0.06 decay 185 sinosc * 0.4 * noise 1200 hp1 t 0.18 decay * 0.45 * +

# metallic source: six detuned square waves (808 hat/cymbal frequencies)
def metal 205.3 0.5 pulse 304.4 0.5 pulse + 369.6 0.5 pulse + 522.7 0.5 pulse + 540 0.5 pulse + 800 0.5 pulse + 0.16 *

# closed and open hi-hat
def hat let | t | metal 8000 0.707 svfhp t 0.04 decay * 1.5 *
def openhat let | t | metal 8000 0.707 svfhp t 0.35 decay * 1.5 *

# clap: three noise bursts 10 ms apart, then a short tail
def clap let | t | noise 1200 2 svfbp t t 10 ms delay + t 20 ms delay + 0.01 decay t 30 ms delay 0.2 decay 0.7 * max * 1.2 *

# tom: trigger freq tom -> pitched sine with a short sweep
def tom let | f t | t 0.05 decay f * f + sinosc t 0.25 decay * 0.8 *

# cowbell: two detuned squares through a band-pass
def cowbell let | t | 540 0.5 pulse 800 0.5 pulse + 0.5 * 800 2 svfbp t 0.25 decay * 0.4 *

# rimshot: short band-passed click
def rim let | t | 1800 0.5 pulse 3000 2 svfbp t 0.008 decay * 0.6 *
