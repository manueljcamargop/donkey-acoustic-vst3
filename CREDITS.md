# Credits & Licenses — Don-Key Acoustic

**Don-Key Acoustic** is a free, open-source photorealistic acoustic guitar VST3 / AU / Standalone instrument plugin created for the **Don-Key Plugins** collection (**© 2026 Manuel Camargo**) and released under the **GNU General Public License v3.0 (GPLv3)**.

## Open-Source Legal Sound Libraries (CC0 1.0 Universal — Public Domain)

All embedded audio samples are 100% legal, royalty-free, and dedicated to the public domain under **Creative Commons CC0 1.0 Universal**:

1. **Meta Steel Guitar** — [`facebookincubator/Meta-open-sound`](https://github.com/facebookincubator/Meta-open-sound/tree/main/systems/instruments/meta-steel-guitar)
   - 135 chromatic Ogg Vorbis samples (E2–C6, 6 string zones, 3 discrete velocity layers).
   - License: **CC0 1.0 Universal** (see `assets/samples/steel/LICENSE-CC0.txt`).

2. **Meta Nylon Guitar** — [`facebookincubator/Meta-open-sound`](https://github.com/facebookincubator/Meta-open-sound/tree/main/systems/instruments/meta-nylon-guitar)
   - 132 chromatic Ogg Vorbis samples (E2–B5, 6 string zones, fingerstyle & picked dynamic layers).
   - License: **CC0 1.0 Universal** (see `assets/samples/nylon/LICENSE-CC0.txt`).

## Frameworks & Third-Party Components

- **JUCE 9** — Cross-platform C++ audio framework (`juce.com`), licensed under **GPLv3**.
- **Steinberg VST3 SDK** — Bundled with JUCE (MIT / GPLv3). *VST is a trademark of Steinberg Media Technologies GmbH.*
- **Ogg Vorbis** — BSD-licensed decoder via `juce_audio_formats`.
- **Stereo Reverb** — Implemented via `juce::dsp::Reverb` (based on Jezar's public-domain Freeverb).
