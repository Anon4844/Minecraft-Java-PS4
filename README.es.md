<img src="images/logo.png" alt="" width="120">

# Atelier Minecraft PS4

[English](README.md) · [Français](README.fr.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [العربية](README.ar.md) · [Deutsch](README.de.md) · **Español**

Minecraft Java Edition funcionando por completo en una PS4, como homebrew. No necesitas ningún ordenador para jugar.

Un proyecto de Jems - L'Archiviste, bajo licencia GPL-2.0 o posterior.

![Pantalla de inicio del launcher](images/launcher-accueil.png)

## Qué es

El juego y el launcher se ejecutan en la consola:

- un launcher escrito en C, que se maneja con el mando;
- una máquina virtual Java con compilación en tiempo de ejecución (Java 8, 17, 21 y 25);
- **HalfBaked**: una traducción de OpenGL al chip gráfico de la PS4;
- el controlador Mesa, usado por defecto a partir de Minecraft 1.21.2, y como reserva cuando se rechaza un shader.

El paquete (PKG) no contiene ningún archivo de Minecraft. El launcher los descarga de Mojang.

## Qué funciona

- Crear, iniciar y borrar instancias, mostradas en cuadrícula o en carrusel.
- Elegir la versión de Minecraft y el cargador de mods.
- Buscar e instalar mods, shaders, paquetes de recursos y modpacks desde Modrinth.
- Actualizar, desactivar o quitar un mod.
- Comprobar los mods de una instancia (dependencias que faltan, duplicados, versión equivocada) y reparar lo que se pueda.
- Cambiar los ajustes del juego (imagen, sonido, comodidad) sin iniciar Minecraft.
- Elegir para cada instancia el motor gráfico, la memoria y los plugins de GoldHEN.
- Jugar con el mando, con sonido.
- Reanudar una descarga interrumpida donde se había quedado.
- Ver el espacio ocupado en el disco y hacer limpieza, sin tocar los mundos ni los mods.
- Tras un fallo, preparar un informe para compartir: un enlace y un código QR, o una copia en una memoria USB. No se envía nada sin tu consentimiento.
- Compartir, si quieres, los datos técnicos de una partida para alimentar los niveles de compatibilidad. Hace falta una cuenta de GitHub, y no se envía nada sin tu consentimiento.
- Activar el plugin GnmScale para el juego, si lo has instalado tú. La compatibilidad con este launcher no se ha verificado.
- Cargar mods que contienen bibliotecas de Linux, como Axiom, Flashback y Distant Horizons.

## Pantalla dividida para dos

Como en la edición Bedrock:

1. El jugador 1 inicia el juego y juega a pantalla completa.
2. Con su mundo ya cargado, el jugador 2 enciende su mando y pulsa OPTIONS (Start).
3. La PS4 le pide que elija su cuenta.
4. La pantalla se divide en dos y el jugador 2 entra en el mundo, sin pasar por los menús.

El sonido sale del jugador 1. El jugador 2 empieza con una distancia de renderizado más corta. No hace falta ningún servidor ni una segunda cuenta de Minecraft: todo queda dentro de la consola. El jugador 2 puede salir desde su menú y volver cuando quiera; el jugador 1 recupera entonces toda la pantalla.

Hacen falta dos mandos y dos usuarios conectados en la PS4. El interruptor está en los ajustes del launcher, para todas las instancias; al principio está apagado. Después, cada instancia puede tener su propia elección.

| Minecraft | Pantalla dividida |
|---|---|
| 1.7.10, 1.8.9, 1.9.4, 1.10.2, 1.12.2 | Vanilla o Forge |
| 1.13.x | Vanilla |
| 1.14 a 1.21.1 | Vanilla, Forge, NeoForge o Fabric |
| 1.21.2 y siguientes, Quilt o instancia con Mesa | Todavía no |

En una consola real, a partir de la 1.13, solo se ha probado Vanilla con dos jugadores. Con mods solo se ha probado en el emulador: los mods se cargan dos veces y a un modpack grande le puede faltar memoria.

## Escribir sin teclado

No necesitas ningún teclado. El teclado de la PS4 se abre solo cuando haces clic en un campo de texto: nombre del mundo, dirección de un servidor, búsqueda, yunque. También se abre con el chat y con los carteles.

| En partida | Acción |
|---|---|
| Cruceta arriba | Chat |
| Cruceta derecha | Menú rápido: comando, F3, captura, trucos… |

En un menú, un clic en el panel táctil abre el teclado en cualquier momento, por ejemplo para escribir en un libro. Si la consola rechaza el suyo, lo sustituye un teclado dibujado por el juego.

## Actualizaciones del launcher

El launcher busca las versiones nuevas en las «Releases» de este repositorio. Mira cada vez que se abre. Con el ajuste «Instalar automáticamente», activado por defecto, descarga la actualización y luego se reinicia solo cuando nadie toca el mando. Sin este ajuste, pregunta antes. Si una versión no arranca, vuelve la anterior. Cada actualización está firmada, y el launcher comprueba la firma.

## Capturas

| Elección de la versión | Elección del cargador |
|---|---|
| ![Versiones](images/launcher-versions.png) | ![Cargadores](images/launcher-chargeurs.png) |

| Mods instalados | Comprobación de los mods |
|---|---|
| ![Mods instalados](images/launcher-mods.png) | ![Comprobación](images/launcher-verification.png) |

| Informe de fallo | Almacenamiento |
|---|---|
| ![Informe de fallo](images/launcher-rapport.png) | ![Almacenamiento](images/launcher-stockage.png) |

| Minecraft 1.8.9 | Minecraft 1.21.1 con Fabric |
|---|---|
| ![Juego 1.8.9](images/jeu-1.8.9.png) | ![Juego 1.21.1](images/jeu-1.21.1-fabric.png) |

Las capturas del launcher se hicieron en un ordenador, con instancias de ejemplo.

## Instalación

Necesitas:

- una PS4 con GoldHEN;
- una conexión de red en la consola.

Las consolas probadas usan el software de sistema 12.00 y 14.00.

1. Descarga el PKG desde la página «Releases» de este repositorio.
   Hay dos versiones. El juego y el launcher son idénticos en ambas:
   - `atelier-ps4.pkg` (unos 530 MB): lo incluye todo, también las correcciones que necesitan algunos mods. Elige esta si dudas o si la consola no siempre está en línea.
   - `atelier-ps4-leger.pkg` (unos 520 MB): más ligera. Las correcciones se descargan una sola vez desde este repositorio, solo cuando un mod las necesita.
2. Cópialo en una memoria USB, o en `/data/pkg` en la consola.
3. Instálalo con el Package Installer de GoldHEN.
4. Inicia «Atelier Minecraft PS4».

## Primer uso

1. Elige «Nueva instancia».
2. Elige la versión de Minecraft.
3. Elige un cargador de mods, o «Vanilla».
4. Elige «Jugar».

La primera vez que inicias una versión, el launcher descarga el juego, las bibliotecas, los sonidos y las texturas. Eso lleva un rato. Las versiones recientes de Forge y NeoForge también construyen sus archivos en ese momento.

El juego arranca en un jugador con el nombre local «Joueur». Los ajustes gráficos ligeros se ponen una sola vez por instancia. Después puedes cambiarlos.

Las instancias usan el formato de Prism Launcher. Los datos del launcher están en `/data/mcps4` en la consola.

## Controles del launcher

| Pantalla | Controles |
|---|---|
| Inicio | Cruz: jugar. Triángulo: buscar por nombre. Cuadrado: opciones y mods. L2: nueva instancia. R2: modpacks. L1 y R1: página. OPTIONS: ajustes. |
| Listas | Arriba y abajo: moverse. Cruz: elegir. Círculo: volver. L1 y R1: saltar. |
| Catálogo de Modrinth | Cruz: ver. Triángulo: buscar. Cuadrado: instalados. L1 y R1: página. L2 y R2: pestaña (mods, shaders, paquetes de recursos, modpacks, comprobación). Izquierda y derecha: categoría. OPTIONS: orden. |
| Ficha de un mod | Cruz: instalar. Cuadrado: quitar. L1 y R1: pestaña. L2 y R2: desplazar. Triángulo: ampliar una imagen. |
| Instalados | Cruz: desactivar o reactivar. Triángulo: ficha. Cuadrado: actualizar. OPTIONS: actualizar todo. R1: quitar. |
| Teclado del launcher | Cruz: escribir. Cuadrado: borrar. Triángulo: buscar. Círculo: cerrar. |

## Controles en el juego

El juego recibe el mando como un teclado y un ratón.

| En partida | Acción |
|---|---|
| Stick izquierdo | Moverse |
| Stick derecho | Mirar |
| Cruz | Saltar |
| R2 | Golpear, romper |
| L2 | Usar, colocar |
| L1 y R1 | Cambiar de objeto en la barra |
| Triángulo | Inventario |
| Cuadrado | Pasar el objeto a la otra mano |
| L3 | Correr (activar y desactivar) |
| R3 | Agacharse (activar y desactivar, o mientras se mantiene) |
| Cruceta arriba | Chat |
| Cruceta abajo | Tirar el objeto, mantener para toda la pila |
| Cruceta izquierda | Coger el bloque apuntado |
| Cruceta derecha | Menú rápido: comando, F3, captura, trucos… |
| Panel táctil (clic) | Cambiar de vista, mantener para la lista de jugadores |
| OPTIONS | Pausa |

| En los menús | Acción |
|---|---|
| Stick izquierdo | Ir de botón en botón; en un inventario, mover el puntero, que se ajusta a las casillas |
| Cruceta | Ir al botón o casilla de al lado |
| Cruz | Clic izquierdo |
| Cuadrado | Clic derecho |
| Triángulo | Mover un objeto de golpe |
| L1 y R1 | Pestaña anterior o siguiente; en un inventario, desplazar |
| L2 y R2 | Desplazar una página |
| Stick derecho | Desplazar |
| L3 | Liberar el puntero |
| Panel táctil (clic) | Abrir el teclado |
| Círculo u OPTIONS | Cerrar |

Los trucos necesitan un mundo creado con los comandos permitidos.

## Versiones y cargadores

Versiones jugadas en consola: 1.7.10, 1.8.9, 1.12.2, 1.13.2, 1.14.4, 1.15.2, 1.16.5, 1.17.1, 1.18.2, 1.19.4, 1.20.1, 1.20.4, 1.20.6, 1.21.1, 1.21.4, 1.21.11, 26.1.2, 26.2, 26.3 y 26.4.1.

El launcher ofrece otras versiones finales, marcadas como sin probar.

| Cargador | Observación |
|---|---|
| Forge | No se ofrece para 1.13.x |
| NeoForge | Versiones recientes |
| Fabric | Legacy Fabric antes de la 1.14, Fabric a partir de la 1.14 |
| Quilt | A partir de la 1.14 |
| Vanilla | El juego original, sin mods |

Que una versión esté «jugada» no quiere decir que funcionen todos sus cargadores. Detalle de las pruebas:

| Versión | Cargador | Resultado | ms por imagen |
|---|---|---|---|
| 1.21.1 | fabric | Oro | 17.2 |
| 1.21.1 | neoforge | Oro | 18.2 |
| 1.21.1 | forge | Oro | 18.1 |
| 1.21.11 | fabric | Oro | 17.1 |
| 1.21.11 | neoforge | Oro | 17.2 |
| 1.20.1 | quilt | Oro | 17.1 |
| 1.20.1 | fabric | Oro | 17.1 |
| 1.20.1 | forge | Oro | 17.0 |
| 1.20.1 | neoforge | Oro | 17.2 |
| 1.20.4 | neoforge | Oro | 17.1 |
| 1.20.6 | fabric | Oro | 17.2 |
| 1.8.9 | forge | Oro | 16.7 |
| 1.12.2 | forge | Oro | 16.7 |
| 1.12.2 | Vanilla | Oro | 16.8 |
| 1.7.10 | forge | Oro | 16.7 |
| 1.7.10 | Vanilla | Oro | 16.8 |
| 1.8.9 | Vanilla | Oro | 16.7 |
| 1.8.9 | fabric | Oro | 16.7 |
| 1.16.5 | Vanilla | Oro | 31.5 |
| 1.16.5 | forge | Oro | 17.3 |
| 1.16.5 | fabric | Oro | 17.3 |
| 1.16.5 | quilt | Oro | 17.4 |
| 1.14.4 | Vanilla | Plata | 20.5 |
| 1.14.4 | forge | Plata | 22.3 |
| 1.15.2 | Vanilla | Plata | 17.3 |
| 1.15.2 | forge | Plata | 23.4 |
| 1.17.1 | Vanilla | Oro | 17.2 |
| 1.18.2 | Vanilla | Oro | 17.0 |
| 1.19.4 | Vanilla | Oro | 17.0 |
| 1.20.1 | Vanilla | Oro | 17.1 |
| 1.20.4 | Vanilla | Oro | 17.1 |
| 1.20.6 | Vanilla | Oro | 17.5 |
| 1.21.1 | Vanilla | Plata | 19 |
| 1.21.4 | Vanilla | Oro | 17.0 |
| 1.21.11 | Vanilla | Oro | 17.3 |
| 26.1.2 | Vanilla | Oro | 17.1 |
| 1.18.2 | forge | Oro | 17.8 |
| 1.19.2 | Vanilla | Oro | 17.1 |
| 26.4.1 | Vanilla | Oro | 16.9 |
| 26.3 | Vanilla | Oro | 16.8 |
| 1.21.8 | Vanilla | Oro | 17.0 |
| 1.21.10 | Vanilla | Oro | 17.2 |
| 1.7.2 | Vanilla | Oro | 17.1 |
| 1.8 | Vanilla | Oro | 16.7 |
| 1.9.4 | Vanilla | Oro | 16.8 |
| 1.10.2 | Vanilla | Oro | 16.8 |
| 1.11.2 | Vanilla | Oro | 16.7 |
| 1.13.2 | Vanilla | Oro | 17.2 |
| 1.16.1 | Vanilla | Oro | 17.2 |
| 1.20.2 | Vanilla | Oro | 17.5 |
| 1.21.3 | Vanilla | Oro | 17.1 |
| 1.21.5 | Vanilla | Oro | 17.5 |
| 1.21.2 | Vanilla | Oro | 17.1 |
| 1.21.6 | Vanilla | Oro | 17.5 |
| 1.21.9 | Vanilla | Oro | 17.3 |
| 1.21 | Vanilla | Oro | 17.4 |
| 1.20.5 | Vanilla | Oro | 17.3 |
| 26.1 | Vanilla | Oro | 16.9 |
| 1.19 | Vanilla | Oro | 17.4 |
| 1.19.3 | Vanilla | Oro | 17.4 |
| 1.18 | Vanilla | Oro | 17.1 |
| 1.16 | Vanilla | Oro | 18.2 |
| 1.16.3 | Vanilla | Oro | 17.5 |
| 1.13 | Vanilla | Oro | 17.3 |
| 1.12 | Vanilla | Oro | 16.8 |
| 1.11 | Vanilla | Oro | 16.7 |
| 1.10 | Vanilla | Oro | 16.8 |
| 1.9 | Vanilla | Oro | 16.8 |
| 1.8.1 | Vanilla | Oro | 16.8 |
| 1.7.4 | Vanilla | Oro | 16.9 |
| 1.7.6 | Vanilla | Oro | 17.7 |

Mediciones hechas el 24 al 28 de diciembre de 2026 en dos PS4 (software de sistema 12.00 y 14.00): una partida nueva por prueba, tiempo medio por imagen girando la cámara, justo después de llegar al mundo. Niveles como en ProtonDB. Platino: 40 imágenes por segundo o más, sin cambiar nada, y jugado de verdad por una persona (las pruebas automáticas llegan como máximo a Oro). Oro: 30 o más, o perfecto tras cambiar ajustes. Plata: defectos menores, 20 o más. Bronce: jugable pero molesto, 10 o más, o cierres inesperados. Roto: no arranca o es injugable. «on shadPS4»: probado solo en el emulador, no en una PS4 real. Una versión que no aparece en la tabla no se ha medido.

## Equipo de pruebas

| Soporte | Software | Disco |
|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | Emulador, en PC | |
| PS4 Fat (Aeolia A2, 0x10300) | 12.00 con GoldHEN | Disco duro, 500 GB |
| PS4 Slim | 14.00 con GoldHEN | Disco duro de 5400 rpm, 250 GB |

La PS4 Pro nunca se ha probado.

## Límites conocidos

- El inicio de sesión con una cuenta de Microsoft está escrito pero todavía no está abierto: falta un identificador de aplicación aceptado por Mojang. Por eso el juego es de un jugador, con un nombre local.
- Pantalla dividida: dos jugadores como máximo, y no en todas las versiones (véase la tabla de arriba).
- No hay CurseForge.
- Shaders: necesitan OptiFine, Iris u Oculus. Iris arranca en la consola con el motor Mesa; todavía no se ha validado ningún paquete de shaders. Los de los modpacks están apagados al principio, porque están hechos para un PC de juegos.
- Un shader o un paquete de recursos instalado se elige después en las opciones del juego.
- Minecraft 1.14.4 y 1.15.2: falta el contorno luminoso de las entidades.
- El primerísimo inicio con Forge puede detenerse durante la instalación. Si pasa, vuelve a iniciar la instancia.
- Sodium y Embeddium necesitan OpenGL 4.5: solo funcionan con el motor Mesa. El launcher lo elige solo con los mods que conoce; si no, elígelo en los ajustes de la instancia.
- Modpacks: cinco se han jugado en consola con todos sus mods (Fabulously Optimized, Remarkably, Dwellers, Vanilla Perfected, Distant Horizons & Iris Shaders). Tienen el nivel Plata. Muchos otros todavía no funcionan.
- Con los modpacks más grandes, la consola puede quedarse sin memoria o sin hilos: el juego se detiene o se congela al entrar en el mundo.
- Algunas combinaciones de versión y cargador no arrancan.
- El primer inicio necesita la red.

## Acceso remoto

La versión publicada no contiene ningún servidor SSH ni ninguna clave de acceso.

Existe un servidor SSH en la versión Debug, compilada sin `PUBLIC=1`. El ajuste «Version Debug» solo aparece en los ajustes si has compilado esa versión y la has puesto tú en `/data/mcps4/debug/` (script `ps4/debug.sh`). El servidor solo arranca si esa versión está en marcha, o si existe el archivo `/data/mcps4/ssh.actif`, y solo acepta la red local y la clave pública integrada al compilar. Esta variante sirve para el desarrollo y no se distribuye: wolfSSL y wolfSSH (GPL-3.0) no se pueden enlazar con HotSpot (solo GPL-2.0).

## Organización del código

Las rutas parten de la carpeta `jvm/`.

| Carpeta | Contenido |
|---|---|
| `ps4/licences/` | Licencias de los componentes de terceros |
| `ps4/lanceur/` | Launcher: pantalla, descargas, instancias, Modrinth |
| `ps4/hotspot*/` | Adaptación de HotSpot (Java 8, 17, 21, 25) a la PS4 |
| `ps4/gfx/`, `ps4/gl/` | Dibujo en el chip gráfico y OpenGL de funciones fijas |
| `ps4/glsl/` | Traductor de shaders GLSL |
| `ps4/mesa/` | Compilación y enlazado del controlador Mesa |
| `ps4/linux/` | Carga de las bibliotecas de Linux de algunos mods |
| `ps4/lwjgl3/`, `ps4/java_lwjgl*/` | Ventana, mando, sonido y OpenGL tal como los ve LWJGL |
| `ps4/son/` | Mezclador de audio |
| `ps4/ssh/`, `ps4/payload/` | Comandos del programa y acceso de desarrollo |
| `ps4/java_forge/`, `ps4/java_fabric/` | Aligeramientos para Minecraft 1.8.9 |
| `jamvm/` | Parches de JamVM, el primer motor probado |
| `src/`, `launcher_ps4/` | Primer prototipo de intérprete |
| `tests/` | Pruebas en PC, emulador y consola |

## Compilación, a grandes rasgos

La compilación se hace en Linux. No está automatizada de principio a fin.

Las fuentes de terceros y las herramientas no están en el repositorio. Los scripts las esperan en `tools/`: toolchain OpenOrbis, LLVM, JDK Temurin 8, 17, 21 y 25, fuentes de OpenJDK del port BSD, Mbed TLS 3.6, TweetNaCl, libwebp, stb, LWJGL, Mesa. La variante de pruebas necesita además wolfSSL, wolfSSH y tu propia clave pública SSH (mira `ps4/build_ps4.sh`).

1. `ps4/mesa/construire.sh`: controlador Mesa.
2. `ps4/fils_java/construire.sh`: las reservas de hilos integradas en el launcher.
3. `ps4/linux/correctifs.sh`: las correcciones para los mods de Linux. Antes, pon `libstdc++.so.6`, `libgcc_s.so.1` y `DejaVuSans.ttf` en `build/linux/libs/`.
4. `PUBLIC=1 MOTEUR=hotspot ps4/build_ps4.sh`, y luego `hotspot17`, `hotspot21` y `hotspot25`.
5. `ps4/jre17.sh`, `ps4/jre21.sh` y `ps4/jre25.sh`: clases Java reducidas.
6. `ps4/lanceur/jars.sh`: archivos Java del launcher.
7. `PUBLIC=1 ps4/build_pkg.sh`: el PKG, en `build/public/`.

## Créditos

Este proyecto se apoya en el trabajo de muchas personas. Otros tres equipos también han llevado Minecraft Java a la PS4: gracias a [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher), a [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) y a Roberix Launcher (Minu Studios). La lista completa está en [CREDITS.es.md](CREDITS.es.md).

## Licencia

El código de este proyecto se distribuye bajo la licencia GPL-2.0 o, a tu elección, cualquier versión posterior (SPDX: `GPL-2.0-or-later`). Los programas compilados contienen HotSpot: se distribuyen bajo GPL-2.0. Los componentes de terceros conservan sus propias licencias, indicadas en [CREDITS.es.md](CREDITS.es.md). Los textos de las licencias y las direcciones de las fuentes están en [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Aviso

Este proyecto no está afiliado, aprobado ni respaldado por Mojang, Microsoft o Sony. Minecraft es una marca de Mojang y Microsoft. PlayStation, PS4 y DualShock son marcas de Sony.

El proyecto no proporciona ningún archivo del juego. El software se ofrece sin garantía. Usar una consola modificada es responsabilidad tuya.

Si no estás de acuerdo con el uso de los LLM, ten en cuenta que este proyecto ha sido desarrollado íntegramente por Silicium. Lo único que yo he aportado en este proceso son mis ideas y consejos.
