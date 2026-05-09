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
