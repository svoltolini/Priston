"""Render Sunwell's British English readings offline with kokoro-onnx 0.6.1."""
import re
import sys
from pathlib import Path
import numpy as np
import soundfile as sf
from kokoro_onnx import Kokoro

ROOT = Path(__file__).resolve().parents[1]
SPEAKERS = {
    "Mira": ("bf_emma", 1.0),
    "Rowan": ("bm_fable", 1.02),
    "Oswin": ("bm_daniel", .96),
    "Aldren": ("bm_george", .98),
    "Tobin": ("bm_lewis", .98),
    "Anselm": ("bm_george", .92),
    "Silvan": ("bm_fable", 1.04),
    "Reto": ("bm_daniel", 1.05),
    "Lukas": ("bm_lewis", .94),
}


def main(folder, residents=()):
    unknown = set(residents) - SPEAKERS.keys()
    if unknown:
        raise ValueError(f"Unknown residents {unknown}")
    engine = Kokoro(str(folder / "kokoro-v1.0.onnx"), str(folder / "voices-v1.0.bin"))
    output = ROOT / "Saved/Voice/en_GB"
    output.mkdir(parents=True, exist_ok=True)
    source = (ROOT / "Source/Priston/SunwellCast.cpp").read_text()
    lines = re.findall(r'LOCTEXT\("(\w+)_(Day|Night)","([^"]+)"\)', source)
    assert len(lines) == 2 * len(SPEAKERS)
    for name, period, text in lines:
        if residents and name not in residents:
            continue
        speaker, speed = SPEAKERS[name]
        if name == "Rowan":
            speaker = .65*engine.get_voice_style(speaker) + .35*engine.get_voice_style("bm_daniel")
        elif name == "Anselm":
            speaker = .57*engine.get_voice_style(speaker) + .43*engine.get_voice_style("bm_lewis")
        elif name == "Silvan":
            speaker = .54*engine.get_voice_style(speaker) + .46*engine.get_voice_style("bm_george")
        elif name == "Reto":
            speaker = .64*engine.get_voice_style(speaker) + .36*engine.get_voice_style("bm_george")
        elif name == "Lukas":
            speaker = .61*engine.get_voice_style(speaker) + .39*engine.get_voice_style("bm_daniel")
        samples, rate = engine.create(text, voice=speaker, speed=speed, lang="en-gb",
                                      sentence_pause=.22, clause_pause=.09)
        samples -= samples.mean()
        # Keep natural pauses. Measure only voiced windows for level matching.
        size = rate // 50
        frames = samples[:len(samples)//size*size].reshape(-1, size)
        power = np.mean(frames ** 2, axis=1)
        level = np.sqrt(np.mean(power[power > power.max()*.006]))
        samples *= min(.115 / level, .91 / np.max(np.abs(samples)))
        edge = np.linspace(0, 1, rate // 125)
        samples[:len(edge)] *= edge
        samples[-len(edge):] *= edge[::-1]
        samples = np.pad(samples, (rate//20, rate//6))
        path = output / f"VO_{name}_{period}.wav"
        sf.write(path, samples, rate, subtype="PCM_16")
        print(path.name, round(len(samples)/rate, 2), "seconds", flush=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]), sys.argv[2:])
