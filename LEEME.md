# CHILLING DRAGON VST3

## Compilar en Windows
1. Instala Visual Studio 2022 Community (carga "Desarrollo para el escritorio con C++"), CMake y Git.
2. Descomprime en una ruta corta (ej. `C:\CD`) y haz doble clic en `compilar_windows.bat`
   (la primera vez descarga JUCE y tarda varios minutos).
3. Copia la carpeta **completa** `build\ChillingDragon_artefacts\Release\VST3\Chilling Dragon.vst3`
   a `C:\Program Files\Common Files\VST3\`.
4. FL Studio: Options > Manage plugins > Find installed plugins.

Sin instalar nada: sube el proyecto (incluida la carpeta `.github`) a un repositorio de GitHub,
abre Actions y descarga el artefacto `ChillingDragon-Windows`.

## Uso
- Teclado dividido (notas MIDI): Bass hasta 47, Cello 48-64, Violin desde 65. LAYER hace sonar las tres a la vez.
- CC1 vibrato, CC11 expresión, CC64 sustain, pitch bend ±2 semitonos.
- TIME = tamaño de la reverb. FILTER GRID = 4 presets favoritos (x vacía, clic en vacío guarda).
- SAMPLES: importa SFZ o WAV por sección, o abre un preset `.cdpreset`.

## Sonidos
Muestras reales de VSCO 2 Community Edition (CC0): contrabajo solista, ensamble de cellos y de violines,
solo articulación sostenida con vibrato (recortadas a 6 s, con bucle). Si faltan, el plugin usa un sonido
SINTÉTICO de respaldo y lo indica bajo el teclado.

## Limitaciones
- No hay legato real, spiccato, pizzicato ni round-robin. Los 12 presets cambian el procesamiento, no las muestras.
- El lector SFZ cubre los opcodes básicos (sample, rangos de nota y velocidad, volume, tune, loop).
- Filtro, EQ y efectos son globales.
- El arte de fondo es tu imagen; los controles, la lista y el teclado son reales y van encima.
- Compilado y probado en Linux; falta verificar en Windows y FL Studio.
- JUCE es AGPLv3 o licencia comercial: revísalo antes de vender el plugin.
