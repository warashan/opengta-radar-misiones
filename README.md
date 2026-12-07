# OpenGTA · Radar de misiones

Variante de [OpenGTA](https://github.com/emdzej/opengta) para jugar al primer Grand Theft Auto con un radar integrado al HUD. El proyecto empezó con una idea sencilla: encontrar el teléfono o el taller sin perderse por Liberty City.

## Capturas

![Partida en Liberty City con el radar en la esquina inferior derecha y un mensaje de misión en español](docs/capturas/juego-liberty-city.png)

*Partida en Liberty City: el radar aparece junto a los mensajes de misión.*

![Detalle del minimapa circular con la ruta celeste y el objetivo en amarillo](docs/capturas/radar-ruta.png)

*Detalle del radar: la línea celeste indica la ruta y el icono amarillo marca el objetivo.*


## Qué incluye

- **Radar de misiones:** muestra los objetivos que conoce el juego. La línea celeste sigue calles y calcula rutas distintas a pie y al volante. Desde la v1.0.1, prioriza la distancia dentro de las rutas transitables y usa los giros y el tipo de vía para desempatar. Si no hay un destino claro, no inventa una ruta.
- **Audio posicional:** conserva música y voces y sitúa efectos como pasos, disparos y motores respecto al jugador.
- **Guardado rápido:** `Mayús + F5` guarda un punto de la partida actual; `Mayús + F9` lo recupera. `F5` sin Mayús sigue cambiando la radio. El punto rápido no reemplaza el guardado normal.

## Cómo jugar

Descarga el ZIP para Windows x64 desde [Releases](https://github.com/warashan/opengta-radar-misiones/releases), extráelo y abre **Jugar.cmd**. La primera vez te pedirá la carpeta de tu copia de GTA. El ZIP trae el módulo y el runner; no incluye el juego original.

Si prefieres usar el runner desde la terminal:
Necesitas el [runner gasm 0.6.0](https://github.com/emdzej/gasm/releases/tag/0.6.0), el módulo compilado y una copia compatible de **GTA para Windows** obtenida por tu cuenta. El módulo puede leer una instalación con `GTADATA` o una carpeta con `data1.cab` y `data2.cab`. Consulta la [guía de datos de OpenGTA](https://opengta.emdzej.pl/guide/game-data) si tu copia no arranca.

Ejemplo en PowerShell, desde la carpeta del runner:

```powershell
.\gasm-run.exe "C:\ruta\opengta.wasm" --asset-dir "C:\ruta\datos-gta" --param minimap=1 --param quickstate=1 --storage-id opengta-misiones
```

Quita `--param quickstate=1` para jugar sin guardado rápido, o agrega `--param route=0` si prefieres el radar sin línea. Usa siempre el mismo `--storage-id` si quieres conservar el mismo perfil de juego.

El proyecto se probó también con menús y mensajes en español cargados desde **una copia local** de los datos. La traducción no forma parte del repositorio. El mod no cambia las voces ni modifica el ejecutable original.

## Compilar y probar

En Linux, macOS o WSL, con Bash, `curl`, `tar` y `unzip`:

```bash
./tools/fetch-gasm-sdk.sh
./tools/build-wasm.sh
./tools/test-radar.sh
```

El módulo queda en `build-gasm/opengta.wasm`. Las pruebas del radar usan un mapa sintético y un compilador de C (`cc`); no necesitan GTA. En Windows se comprobó el trazado hasta el taller y el taxi de la primera misión, la restauración del punto rápido y que guardar no active el cambio de radio.

## Límites

El guardado rápido es **experimental y de sesión**: hay un solo punto, se reemplaza cada vez que guardas y no se conserva al volver al menú o cerrar el juego. El radar solo guía hacia destinos que el juego puede identificar; no todos los pasos de todas las misiones tienen ruta.

## Créditos y licencia

Basado en [OpenGTA de emdzej y sus colaboradores](https://github.com/emdzej/opengta/tree/77c97f60bc2fa8723f164e9aab0b7ed19632d819). Este proyecto no está afiliado a Rockstar Games ni a los autores de OpenGTA. Consulta [LICENSE](LICENSE) para la licencia GPL v3 del código.

No se distribuyen el juego, sus mapas, archivos de audio, traducciones de terceros, partidas ni instaladores.
