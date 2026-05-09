# clicker-linux

Autoclicker tipo **HOLD** para Linux pensado para Minecraft pot PvP.

- Solo afecta al **click izquierdo**.
- Modo **hold**: clickea solo mientras mantengas presionado el click izquierdo.
  Al soltar, los clicks se cortan al instante (latencia << 1 ms), así que podés
  abrir inventario, potearte, etc. sin lag.
- Tecla de toggle: **B** (prende/apaga el autoclicker globalmente).
- CPS aleatorio dentro de un rango configurable (por defecto **14–19**).
- GUI sencilla en Qt para ajustar el rango (útil para servidores con cap de CPS).

## Cómo funciona

- Lee los eventos crudos del mouse/teclado vía **evdev** (`/dev/input/event*`).
- Inyecta los clicks vía **uinput** (`/dev/uinput`) en un dispositivo virtual
  llamado `clicker-linux-virtual`. Esto funciona tanto en X11 como en Wayland
  (XWayland), y es independiente del compositor o del entorno gráfico.
- Detecta toggle/hold con `poll()` sobre los descriptores de los devices, y un
  `eventfd` para despertar el thread; la latencia de corte ronda los microsegundos.

## Dependencias de build

- C++17, CMake ≥ 3.16
- Qt6 (o Qt5 ≥ 5.12) — paquete `qt6-base-dev` / `qtbase5-dev`
- Kernel headers con `linux/uinput.h` (vienen con cualquier distro estándar)

Ejemplos de instalación:

```bash
# Debian / Ubuntu
sudo apt install build-essential cmake qt6-base-dev

# Arch
sudo pacman -S base-devel cmake qt6-base

# Fedora
sudo dnf install gcc-c++ cmake qt6-qtbase-devel
```

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

El binario queda en `build/clicker-linux`.

## Permisos (importante)

El programa necesita acceso a `/dev/input/event*` (lectura) y `/dev/uinput`
(escritura). La forma correcta y persistente es:

```bash
# 1) Tu usuario en el grupo input (lectura de eventos del teclado/mouse)
sudo usermod -aG input $USER

# 2) Regla udev para que /dev/uinput sea accesible al grupo input
sudo cp 99-uinput-clicker.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger
```

Después **cerrá sesión y volvé a entrar** (o reiniciá) para que el grupo
nuevo aplique. Verificá con `groups` que aparezca `input`.

Alternativa rápida (no persistente entre reboots):

```bash
sudo chmod 660 /dev/uinput
sudo chown root:input /dev/uinput
```

Como último recurso podés correrlo con `sudo`, pero no es recomendable porque
la GUI corre como root.

## Uso

```bash
./build/clicker-linux
```

1. Ajustá el rango Min/Max de CPS en la GUI (por defecto 14–19).
2. Presioná **B** para activar (la GUI muestra **ACTIVO** en verde).
3. Mientras esté activo, mantené presionado el click izquierdo: el autoclicker
   genera clicks dentro del rango. Soltá para parar al instante.
4. **B** de nuevo para desactivarlo.

La tecla **B** es global (la lee del teclado vía evdev), funciona aunque la
ventana de la GUI no tenga el foco — perfecto para usar mientras estás en
Minecraft.

## ¿Y si arranca solo al prender la PC y no puedo pararlo?

Duda razonable. **No puede pasar**, y acá está el porqué punto por punto:

1. **No se autoinicia nunca.** El binario solo corre cuando ejecutás
   `./build/clicker-linux` a mano. La regla `99-uinput-clicker.rules` solo
   cambia los **permisos** de `/dev/uinput`; no instala servicio systemd,
   no agrega autostart, no toca cron. Si reiniciás, el clicker queda
   apagado.
2. **Arranca en estado APAGADO.** `toggleActive_` empieza en `false`. La
   GUI lo muestra en rojo. No clickea hasta que presiones **B**.
3. **Aunque esté ON, es modo hold.** Solo inyecta clicks mientras
   mantengas el click izquierdo físicamente apretado. Si no tocás el
   mouse, no clickea.
4. **No hago grab del mouse físico.** Solo leo eventos y agrego clicks
   por un device virtual aparte. Si el clicker falla, tu mouse sigue
   funcionando normal.

### Si igual querés saber cómo cortarlo "de emergencia"

De menos a más bruto:

1. Soltar el click izquierdo — corte instantáneo.
2. Apretar **B** — apaga el toggle.
3. Cerrar la ventana de la GUI.
4. Desde otra terminal:
   ```bash
   pkill clicker-linux
   # si está colgado:
   pkill -9 clicker-linux
   ```
5. Cambiar a una TTY (`Ctrl+Alt+F2`), loguearte y `pkill -9 clicker-linux`.
6. Reset físico de la máquina (último recurso).

### Garantía a nivel kernel: el botón nunca queda "trabado"

Cuando el proceso muere por **cualquier** razón (crash, SIGKILL, OOM,
corte de luz), el kernel cierra el fd de `/dev/uinput` automáticamente
y **destruye el dispositivo virtual**. Sin dispositivo, no quedan clicks
"pendientes" — el sistema deja de ver eventos de esa fuente al instante.
Además, en el shutdown limpio el código llama a `releaseLeft()` antes
de salir como red de seguridad.

### Si por algún motivo dudás del estado del sistema

Verificá que no haya un device virtual nuestro vivo:

```bash
# Lista los input devices y filtrá por nuestro nombre.
# Si no aparece nada, no hay clicker corriendo.
grep -l clicker-linux-virtual /sys/class/input/event*/device/name 2>/dev/null

# O usá libinput para ver dispositivos activos:
libinput list-devices 2>/dev/null | grep -A1 clicker-linux-virtual
```

Si encontrás un device huérfano (no debería pasar nunca), basta con:

```bash
sudo pkill -9 -f clicker-linux
# Como fallback extremo, recargar el módulo uinput descarta cualquier
# device virtual creado por procesos muertos:
sudo modprobe -r uinput && sudo modprobe uinput
```

## Notas técnicas

- El intervalo entre clicks se sortea uniformemente dentro del rango. La
  duración de cada press se sortea entre 3–15 ms (acotada a la mitad del
  período) para que parezca más humano.
- El thread de clicks duerme con `condition_variable::wait_for` y se despierta
  apenas el reader detecta soltar el click izquierdo o un toggle de B; nunca
  duerme más allá del próximo click programado.
- En el shutdown se garantiza que el botón virtual quede liberado para no
  dejarlo "trabado".
- El reader filtra el propio dispositivo virtual (`clicker-linux-virtual`)
  para evitar feedback.
