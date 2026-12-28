# AutoMix Stage Suite (2 Plugins Independientes: Track + Master)

Arquitectura limpia con **dos VST3 separados** (sin switch de modo, cero alteración del motor de audio), conectados en tiempo real mediante memoria compartida de Windows:

1. **`AutoMix Stage Track.vst3`** — Se inserta en **cada pista individual** (`Voz principal`, `VIENTOS`, `BAJO`, `BATERIA`, `CORO L`, `CORO R`, etc.). Procesa el audio (Pan, Fader, Reverb, EQ 3 bandas) con el motor limpio original.
2. **`AutoMix Stage Master.vst3`** — Se inserta **solo en el Master o Bus General**. Es **100% transparente** (no altera el audio) y sirve exclusivamente para ver todas las pistas a la vez, pulsar **`AUTO ALL`** para posicionar todo según el estilo musical, o arrastrar cualquier nodo y ajustar su Channel Strip de forma remota.

## Instalación en REAPER
1. Sube el contenido de `AUTOMIX_STAGE_SUITE/` a un repositorio nuevo en GitHub (asegurándote de incluir `.github/workflows/build-windows.yml`).
2. Descarga el Artifact **`AutoMix-Stage-Suite-VST3-Windows-x64`** desde **Actions**.
3. Copia **ambos** archivos (`AutoMix Stage Track.vst3` y `AutoMix Stage Master.vst3`) a:
   ```
   C:\Program Files\Common Files\VST3\
   ```
4. Haz **Re-scan** en REAPER (`Options → Preferences → Plug-ins → VST`).
