<p align="center">
  <img src="assets/branding/don-key-icon-256.png" width="96" alt="Don-Key Plugins Icon" />
</p>

<h1 align="center">Don-Key Acoustic</h1>

<p align="center">
  <strong>Instrumento VST3 / AU / Standalone fotorrealista de guitarra acústica (cuerdas de acero y nylon) con sonidos Open Source 100% legales (CC0-1.0)</strong><br/>
  © 2026 Manuel Camargo — <a href="https://github.com/manueljcamargop">Don-Key Plugins</a>
</p>

<p align="center">
  <img src="docs/ui-preview.png" width="840" alt="Don-Key Acoustic Photorealistic UI" />
</p>

---

## Características principales

- **Interfaz Fotorrealista de Lutier (1140 × 760, escalable 3:2)**:
  - Tapa armónica de pícea Sitka (*Sitka Spruce*), puente de ébano, roseta de abulón, golpeador de palosanto y consola superior/inferior en nogal con perillas moleteadas de latón envejecido y ébano.
  - **6 cuerdas interactivas con física de vibración en tiempo real**: pulsa o rasguea directamente con el ratón sobre la boca o el diapasón; cambian visualmente entre **bronce fosforado / acero** (Dreadnought) y **nylon clásico**.
  - **Display OLED Ámbar** con detector de acordes en tiempo real, LEDs por cuerda (`E A D G B e`) y telemetría de perillas.
  - **Insignia oficial de Don-Key** interactiva en la esquina superior izquierda + modal de **Créditos y Licencias CC0**.
- **Dos guitarras acústicas reales multi-muestreadas (267 muestras CC0-1.0)**:
  - **Steel Dreadnought**: 135 grabaciones cromáticas (`E2–C6`) en 3 capas dinámicas (`Vel01`, `Vel02`, `Vel03`).
  - **Nylon Classical**: 132 grabaciones cromáticas (`E2–B5`) con capas *Fingerstyle* y *Pick*.
- **Motor DSP de alta fidelidad (C++20 / JUCE 9.0.7)**:
  - Modo realista **6-String Choke** (cada cuerda corta naturalmente la nota anterior al volver a pulsarla, o polifonía libre).
  - **Body Resonance**: banco de resonancias acústicas de madera y cavidad Helmholtz (~98 Hz, ~212 Hz, ~445 Hz).
  - **Pluck Attack**, **Sustain/Release**, **Tone Shelf**, **Acoustic Chorus estéreo**, **Studio Reverb** y **Stereo Width** por cuerda.
  - **4 Presets de fábrica**, soporte completo de Pedal de Sustain (`CC64`) y Pitch Bend (`±2 semitonos`).
  - **Strip de audición integrado**: 6 botones de rasgueo de acordes (`Em`, `Am`, `C`, `G`, `D`, `F`) + teclado interactivo `E2–E4`.

## Créditos y Licencias Legales (Open Source)

- **Plugin y código fuente**: **GNU General Public License v3.0 (GPLv3)** — © 2026 Manuel Camargo (`Don-Key Plugins`).
  - La música y grabaciones que produzcas con este instrumento son 100% tuyas sin restricciones.
- **Librerías de sonido (Dominio Público Legal — CC0 1.0 Universal)**:
  - [**Meta Steel Guitar**](https://github.com/facebookincubator/Meta-open-sound/tree/main/systems/instruments/meta-steel-guitar) (`facebookincubator/Meta-open-sound`) — Licencia **CC0-1.0**.
  - [**Meta Nylon Guitar**](https://github.com/facebookincubator/Meta-open-sound/tree/main/systems/instruments/meta-nylon-guitar) (`facebookincubator/Meta-open-sound`) — Licencia **CC0-1.0**.
- **Frameworks**: [JUCE 9](https://juce.com) (GPLv3) y Steinberg VST3 SDK.

Consulta [`CREDITS.md`](CREDITS.md) y [`assets/branding/CREDITS.txt`](assets/branding/CREDITS.txt) para el detalle completo.

## Compilación desde el código fuente

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
```

El artefacto VST3 compilado se genera en:
`build/DonKeyAcoustic_artefacts/Release/VST3/Don Key Acoustic.vst3`

### Instalador macOS (.pkg)

```bash
tools/make-mac-pkg.sh            # usa ./build por defecto
```

Genera `dist/Don-Key-Acoustic-<versión>-macOS.pkg`, que instala el VST3 (universal arm64 + x86_64, firma ad-hoc) en `/Library/Audio/Plug-Ins/VST3`.
