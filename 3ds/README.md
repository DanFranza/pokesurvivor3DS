# PokéSurvivor 3DS

Español · [English](README.en.md) · [Français](README.fr.md)

Port para Nintendo 3DS realizado por **Dan Franza**, basado en el juego original de JPTER78 y sus colaboradores. Disponible en solitario y en cooperativo.

[Descargar el launcher-updater](https://github.com/DanFranza/PokeSurvivor3DSUpdaterLauncher/releases/latest) para iniciar el juego e instalar actualizaciones.

Requisitos: devkitPro (`3ds-dev`), Node y Python con Pillow.

```
cd 3ds
node tools/export_game.js      # datos del juego web -> include/gamedata.h (movimientos, Pokémon, tipos, mejoras)
node tools/export_music.js     # partituras -> include/music.h
python3 tools/make_sprites.py  # romfs/gfx/pNNNN.t3x + include/spritemeta.h (Pokémon de base)
python3 tools/make_modern_sprites.py # formas regionales y megaevoluciones
python3 tools/make_forms.py
python3 tools/make_power_sprites.py
python3 tools/make_primal_sprites.py
python3 tools/make_seasonal_sprites.py
python3 tools/make_cosmetics.py
python3 tools/export_cosmetics.py
python3 tools/make_reward_boxes.py
python3 tools/make_icons.py
python3 tools/make_vfx.py
python3 tools/make_tiles.py    # romfs/gfx/tilesNN.t3x + include/tiles.h (21 biomas)
make                           # -> pokesurvivor3ds.3dsx
```

Para compilar el CIA después de `make`, desde `3ds`:

```sh
makerom -f cia -o distribution/pokesurvivor3ds.cia -elf pokesurvivor3ds.elf -rsf tools/cia.rsf -icon pokesurvivor3ds.smdh -banner assets/cia/banner.bnr -target t
```

`romfs/gfx/` se genera (no está en git). Prueba: Azahar o `3dslink pokesurvivor3ds.3dsx` a la consola.
Para oír la música en consola real hace falta `sdmc:/3ds/dspfirm.cdc` (DSP1); sin él el juego va en silencio.

## v0.5.1 — Boss et traductions

Jefe final: Golpe Cuerpo, ráfagas, regalos, bolas de hielo, Bostezo, incursiones, tres cargas y Descanso interrumpible. Corregida la traducción de logros y misiones antes del formato. Se mantienen los límites Old 3DS. Sin pruebas en consola física.

## v0.5.0 — menú HOME y progresión

- Nuevo [icono](assets/cia/icon.png) y [banner CIA](assets/cia/banner.png) azul y oro, con crédito a Dan Franza. Se conserva el identificador de la aplicación.
- Recompensas de maestría: foto a 10.000 puntos, título a 25.000, marco a 50.000 y aura a 100.000. Nuevo apartado de títulos; marcos de logros desbloqueados por progreso. Las recompensas monetarias anteriores se conservan. Los contadores nuevos empiezan con esta versión cuando no existe historial recuperable.
- Kecleon: renovar las ocho MT por 50.000 monedas, como máximo tres veces al día, con confirmación y reversión si falla el guardado.
- Desafío: selección y condiciones verificadas con 265 casos del código oficial; sin maestría ni prestigio individual para el Pokémon prestado. Ranking, premios e intentos siguen siendo locales.
- Persecución: cadencias por escenario, muros con huecos, hielo, aludes, Voltorb retornables, escondite, inercia, cintas y viento. Normalización de daño de siete segundos y transiciones del jefe en tres fases. Gráficos y ataques finales adaptados al motor nativo, sin equivalencia completa con la web.

Se conserva la configuración Old 3DS, con un máximo de 24 obstáculos. Guardados ampliados sin mover los campos anteriores. Cooperativo oficial de cuatro, amigos y torneos pendientes; se conserva el cooperativo nativo existente. No se ha probado esta actualización en una consola física.

El [launcher](https://github.com/DanFranza/PokeSurvivor3DSUpdaterLauncher/releases/latest) sigue usando las rutas CIA y 3DSX de `3ds/distribution` en `port-3ds-danfranza`.

## v0.4.0 — cosméticos y servicios online

- Vestidor por páginas: 126 skins, 111 marcos y 63 estelas, compras y equipo guardado. Se conservan las variantes de evolución y mega cuando existen; las partículas se adaptan al motor nativo.
- Fotos de perfil: búsqueda por número de Pokédex, expresiones disponibles y variantes shiny. Se descargan de la web oficial mediante Wi-Fi y quedan en la SD para usarlas sin conexión.
- Cuenta web: importación de cosméticos y fotos. **Opciones → Cuenta PokéSurvivor → Servicios online** permite consultar el buzón, recoger regalos y canjear códigos. Los premios van a la cuenta web y se importan a 3DS con confirmación. Las partidas nativas no se envían a los rankings oficiales; la cooperación comunitaria nativa sigue siendo para dos jugadores y usa salas distintas de la web.
- Cajas locales, calendario de adviento de 2026, persecución estacional en solitario, desafío semanal local, Regresiones Primigenias y habilidades/climas de las megas. Los premios e intentos locales son independientes de los de la web. Compras de 1–99 objetos/MT y mejora máxima con precio total antes de confirmar.

Se mantiene Old 3DS con modo Legacy y memoria estándar. Pruebas automáticas y compilación correctas; esta versión no se ha probado en una consola física.

## Actualización de gameplay v0.3.0

- 24 objetos normales, dos megapiedras, consumibles y un cuarto hueco poco frecuente. Los objetos iniciales se compran a Kecleon por 500 monedas (excepto los de experiencia) y se eligen en Pokémon → Detalles → Aspecto → Objeto inicial, tras desbloquear la mejora.
- Hordas de un tipo, hora dorada, Munchlax, altares, manantiales y regalos de Delibird durante la Navidad del juego original. Los premios de evento admiten a ambos jugadores en cooperativo.
- Casino Rocket en solitario en cada tercera visita a la Sentencia: tragaperras, Voltorb escondido, carrera y tres planes para atrapar a Pikachu. El reloj se pausa y las apuestas usan las monedas de la partida guardada de 3DS. Mewtwo Obsidiana se equipa en Aspecto al desbloquearlo.
- Más efectos de habilidades, nuevas curvas de combate y experiencia, mejoras permanentes reequilibradas y cinco vetos. La evolución sigue en los niveles 20 y 40.
- 32 sprites Gigamax, Greninja Ash, fusiones desde sus compañeros y elección del tipo Z/Tera. Los 442 nombres de movimientos y sus evoluciones están disponibles en francés, inglés e italiano.

Se conserva la configuración Old 3DS: memoria estándar, efectos y enemigos limitados, sin exigir una New 3DS. Los ataques, posiciones y minijuegos están adaptados al motor nativo y a las dos pantallas; no se reproducen todas las animaciones del navegador. Se mantienen las partidas guardadas anteriores y se añaden los campos nuevos al final. Las dos consolas deben usar esta versión para jugar juntas. Las pruebas automáticas y la compilación no sustituyen una prueba en consola real.

## Qué incluye
- Tabla de tipos y debilidades (18 tipos, multiplicadores del juego web, avisos «¡Eficaz!/Poco/Inmune»).
- 176 movimientos de 37 tipos de comportamiento, con 4 mejoras cada uno; 73 son técnicas recientes compatibles con este motor. Los ataques exclusivos pueden salir como carta desde el nivel 10.
- 1082 entradas de Pokédex, incluidas formas regionales, y 91 megaevoluciones posibles. Un Pokémon compatible puede encontrar una megapiedra en un cofre y pulsar SELECT durante la partida para transformarse temporalmente.
- Enemigos con comportamientos (perseguidor, embestida, a distancia, tanque, curandero, escudo, invocador, bombardero, rayo, zonas, abanico, saltador, corredor), jefes y oleadas.
- Mapas por bioma con suelo, líquidos que dañan o frenan, árboles, rocas y cofres.
- Cofres con sprites de la web; los grandes se abren quedándose a su lado 3,5 s. Rocas indestructibles en la grieta.
- Bomba (0,6 % de las bajas): daña a todos los enemigos cercanos. Jefes con ataques de la web (embestida, salto, lluvia, rayos, ráfaga, nova) y furia al 50 % de PS. Pokémon shiny salvajes (1/4096): al derrotarlos se desbloquean. PS en número y clima más visible con indicador.
- Ataques evolucionados (solo + coop): con el ataque al nivel máx. y su mejora requerida ya elegida en la partida, aparece una carta dorada que lo evoluciona (nuevo nombre y estadísticas).
- Progresión permanente: mejoras, gacha de 9 generaciones con garantía, colección de Pokémon, vetos y movimiento inicial.
- Música (aldea, bosque, jefe) y efectos sintetizados por software.
- Idiomas: español, inglés, francés, italiano y portugués (BR). Los nombres de Pokémon están disponibles en francés. Textos de `js/lang/*.js` vía `tools/export_lang.js`.
- Tienda de Kecleon (menta, cápsulas de habilidad y 8 MT diarias según la fecha de la consola), naturaleza y habilidad por Pokémon (Pokémon → Detalles: menta, cápsulas y MT), «Segundo movimiento inicial» y cooperativo con espectador del compañero. Habilidades: subconjunto de efectos (`AbTerm` en `gamedata.h`); las demás dan +8 % con su tipo. Sin probar en consola real. Pokédex por regiones, gacha con máquina tragaperras, probabilidades y brillantes (1 %), misiones diarias y semanales.
- Eventos: ladrón de monedas (Meowth; Gholdengo con ticket ×10) grieta con arena de legendario y Pokémon perdido (llévalo a la marca verde; también en cooperativo).
- Pantalla inferior con tres páginas: ataques y barras; objeto y orbes (en solitario, asignables a L/R); y mapa cercano. Desplazamiento con círculo o cruceta; X/Y/B/A cambian el ataque activo (START = pausa/ordenar).
- Vínculo/fusión tras vencer a un legendario en la grieta (fusiona 2 ataques o añade uno a un grupo; se disparan a la vez).
- Mapas adicionales que rotan cada cuatro minutos; tres mapas de Halloween.
- Clima (sol, lluvia, tormenta de arena, nevada, niebla) con bonos/penalizaciones por tipo y por bioma.
- Estilo de la web: fuente pixel original (Pixelify Sans, con ★ ♥ ◀ ▶ propios), iconos pixel-art en los menús, paneles enmarcados, flechas ◀ ▶ para cambiar de página, contador de tickets en el gacha y ticket violeta (= 10 normales; botón propio ×10 violeta). Mejoras permanentes por Pokémon (sólo afectan al compañero elegido) y objetos traducidos.
- **Mercado Negro, exclusivo de la versión 3DS:** épicos (50 000) y legendarios (100 000; Mewtwo y Mew 500 000) con 1/4092 de shiny; el vendedor Meowth reacciona si sale shiny.
- Online comunitario (estilo Minecraft): desde Coop → «Servidores comunitarios»: pseudo, dirección `host:puerto` (por defecto 25570), hasta 6 servidores favoritos, clasificaciones (tiempo, bajas, nivel, victorias) y partidas cooperativas en línea para dos. Los jugadores entran al mismo servidor y pueden crear una sala privada con código de seis caracteres, unirse por código o buscar pareja en una sala pública. La búsqueda pública separa las versiones del juego. El servidor actualizado actúa como relevo TCP. Servidor propio: `node server/server.js [puerto]` (ver `server/`); abre el puerto TCP en tu router/hosting.
- Menú Trofeos: misiones y logros fusionados (se alterna con un botón).
- Amuletos Cromáticos: completar el Pokédex de una región (legendarios incluidos) duplica el % de shiny (1% → 2%) en su banner.
- Juicio de Arceus: Arceus es golpeable pero invencible (daño mínimo y decreciente); lleva una Placa aleatoria que fija su tipo y los ataques le apuntan cuando no quedan legendarios.
- Logros con medallas (colección, supervivencia, combate, grietas, un logro por legendario) con premios automáticos.
- Cooperativo local 3DS↔3DS para 2 jugadores (botón Coop; red inalámbrica local UDS, sin internet ni servidores). Las dos consolas ejecutan la misma simulación y sólo intercambian entradas (lockstep, 30 pasos/s, mismo build en ambas). Sin pausa manual; las mejoras se eligen en la pantalla inferior sin detener el juego; el compañero caído revive al subir de nivel el otro. Grieta: si uno entra, el otro es teletransportado (el legendario tiene más vida). Vínculo/fusión: la partida se pausa hasta que los dos hayan elegido. Sentencia de Arceus adaptada a dos jugadores (Arceus persigue al más cercano; termina cuando caen los dos). No probado en hardware.

## No incluido
Nube, amigos, títulos/perfil, logros de grupo/objetos/arenas. Eternatus Eternamax aparece a los 20 min con tres fases, cuatro núcleos, Rayo Eternamax y elección de poder tras vencerlo. El combate ocurre en el mapa actual, sin arena separada. La Sentencia de Arceus empieza a los 30 min. Objetos equipables: los 11 de la web y 2 megapiedras (cofres 8 %/50 %, jefes siempre; uno por partida).
Guardado en `sdmc:/3ds/pokesurvivor3ds.sav`.

## Efectos de ataque y opciones
- Proyectiles y órbitas usan las mismas formas y paletas que la web (`tools/make_vfx.py` → `romfs/gfx/vfx.t3x` + `include/vfxmeta.h`; ejecutar tras cambiar `js/entities/vfx.js` o los movimientos).
- Menú **Opciones** (menú principal): idioma en la primera página; visualización «Normal» / «Legibilidad mejorada», botón «Música» y opción para desactivar o reactivar la 3D estereoscópica sin gafas en la segunda. El deslizador 3D de la consola la controla por defecto; también se puede cambiar desde la pausa. Este botón permite elegir una pista que suena tanto en los menús como durante las partidas. La legibilidad mejorada muestra 2 elementos por página, con letra más grande, en Kecleon, Trofeos y Mejoras (`Save.bigUI`).
- El jugador anima su ataque como en la web (Attack / Shoot / Charge según el tipo de movimiento): `tools/make_acts.py` → `romfs/gfx/pNNNN{a,h,c}[s].t3x` + `include/actmeta.h` (6 fotogramas por animación; añade ~45 MB al romfs). Sin animación, vuelve a «Walk».

## Test inicial y Halloween
- Primera partida (sin guardado): test de personalidad que propone el Pokémon inicial (`ST_QUIZ`, datos exportados por `tools/export_game.js`).
- Halloween (30-10 al 2-11, según el reloj de la consola; cuenta atrás en el menú principal 14 días antes): mapas nocturnos (3 tilesets extra), calabazas rompibles, 2 fantasmas más por tramo y caramelos (1,25/min de partida como máximo; +60 con Gengar). Una partida empezada en el evento lo sigue hasta el final; se desactiva en cooperativo.
- Al final de la partida, Gengar bruja (placa Fantasma) sustituye a Arceus.
- Banner de gacha «Noche Espectral» (Pokémon Fantasma de todas las regiones, shiny 2 %), sólo durante el evento.
- Kecleon: lleva sombrero de bruja en el evento y vende 3 disfraces (Gengar, Pikachu, Umbreon) por 300 caramelos; se compran sólo durante el evento y se conservan (página «Disfraces»). Sprites `p3900-3903` generados por `tools/make_sprites.py` (ataques con disfraz usan la animación de caminar).
- Música más lenta, en tono menor y con campana grave durante el evento. El fondo de menú sólo recibe un tinte nocturno.

## Música adicional

Las seis pistas añadidas proceden de Pixabay y se han convertido al formato de audio de 3DS. Consulta [sus créditos, fuentes y condiciones](MUSIC-LICENSE.md).

## Reclamaciones de derechos de autor

Para reclamaciones DMCA relacionadas con el port para 3DS, contacta con Dan Franza en [danfranza@proton.me](mailto:danfranza@proton.me).
