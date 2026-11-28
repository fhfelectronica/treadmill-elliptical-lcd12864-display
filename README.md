# Pantalla para elíptico con Arduino Nano

**El Taller de FHF · Fernando**

[English below](#english)

Una pantalla que hice para mi elíptico, aprovechando la carcasa, los botones y el sensor magnético del equipo. Utiliza un Arduino Nano y un LCD gráfico ST7920 de 128 × 64.

Comparto el código y el esquema como referencia de mi proyecto. Puede servir como punto de partida para otro elíptico o una bicicleta fija, adaptando el sensor y los cálculos al equipo.

## Qué muestra

- Cuatro usuarios con contadores independientes.
- Pulsos del sensor, indicados en pantalla como «Pasos».
- Un indicador de ritmo, rotulado «Velocidad», y tiempo de sesión.
- Contadores acumulados guardados en EEPROM.

**La cifra «Velocidad» no está calibrada en km/h.** La relación entre pulsos, vueltas y movimiento depende de cada máquina. Esta versión conserva el último valor de velocidad cuando se detiene el movimiento. Los textos de la pantalla están en español.

## Componentes de este montaje

- Arduino Nano clásico, ATmega328P, lógica de 5 V.
- LCD gráfico 128 × 64 con controlador ST7920, usado en modo serie.
- Sensor magnético reed switch, normalmente abierto.
- Cuatro pulsadores normalmente abiertos.
- Preset de 5 kΩ para contraste.
- Resistencia de 220 Ω para la luz de fondo, en este display.
- Fuente de 12 V CC conectada a VIN y GND del Nano. El LCD recibe 5 V del Nano.

El esquema muestra también una resistencia de 10 kΩ entre RST del LCD y 5 V. Las etiquetas y requisitos de alimentación pueden variar entre módulos: respetar la documentación del display utilizado. Esta alimentación describe mi montaje; comprobar el consumo del LCD y la temperatura del regulador del Nano al adaptarlo.

## Conexiones

![Esquema bilingüe de conexiones](docs/wiring-es-en.png)

| Arduino Nano | LCD / entrada |
| --- | --- |
| 5 V | VCC del LCD |
| GND | GND del LCD y masa común |
| D9 | E / SCLK |
| D10 | R/W / SID |
| D8 | RS / CS |
| D2 | Reed switch hacia GND |
| A3 | Pulsador rojo hacia GND |
| A2 | Pulsador amarillo 1 hacia GND |
| A1 | Pulsador amarillo 2 hacia GND |
| A0 | Pulsador verde hacia GND |

PSB va a GND para seleccionar el modo serie. Los extremos del preset van a 5 V y GND, y el cursor a V0. La luz de fondo A/BLA recibe 5 V mediante 220 Ω; K/BLK va a GND. DB0–DB7 no se usan en este modo. Sensor y pulsadores utilizan las resistencias internas `INPUT_PULLUP`.

## Cargar el programa

1. Descargar este repositorio con **Code → Download ZIP** y descomprimirlo.
2. Abrir `eliptico00/eliptico00.ino` en Arduino IDE, conservando el nombre de la carpeta.
3. Instalar la biblioteca **U8g2**, de Oliver Kraus, desde el gestor de bibliotecas. `EEPROM` viene con el núcleo AVR de Arduino.
4. Seleccionar Arduino Nano, ATmega328P y el puerto correspondiente. Algunos Nano compatibles requieren la opción **ATmega328P (Old Bootloader)**.
5. Cargar el programa. No necesita monitor serie.

## Botones

| Botón | Función |
| --- | --- |
| Verde | Guardar y pasar al siguiente usuario |
| Rojo | Sumar la sesión al acumulado y reiniciar la sesión |
| Amarillo 1 | Mostrar la sesión |
| Amarillo 2 | Mostrar los acumulados |
| Amarillo 2 + rojo | Borrar los contadores del usuario actual |
| Ambos amarillos | Prueba: agregar 100 pulsos y 60 segundos; no es una medición real |

Para volver a habilitar el borrado después de usarlo, pulsar amarillo 1. La combinación de prueba puede repetirse si se mantienen los botones apretados.

El tiempo sigue contando hasta unos cinco segundos después del último pulso. Para guardar antes de apagar, volver a la pantalla de sesión y esperar al menos cinco segundos sin movimiento. También se guarda al cambiar de usuario o reiniciar la sesión; no se guarda cada pulso instantáneamente.

## Cambiar los nombres

Editar `nombresUsuarios` al comienzo del programa. Mantener cuatro entradas y usar nombres cortos, de hasta nueve caracteres ASCII, sin tildes. Por defecto son `Usuario 1`, `Usuario 2`, `Usuario 3` e `Invitado`. Cambiar un nombre no borra los contadores de esa posición.

## Sobre esta versión

Se preparó para compartir el proyecto con nombres genéricos y comentarios en español e inglés. Estos cambios no modifican la lógica del programa original. No se realizó una nueva prueba de compilación ni de hardware para esta edición documentada. Es un proyecto personal, no un instrumento de medición calibrado.

Licencia: MIT, según el archivo `LICENSE` del repositorio.

---

## English

# Arduino Nano display for an elliptical trainer

**El Taller de FHF · Fernando**

I built this display for my elliptical trainer, reusing its enclosure, buttons and magnetic sensor. It uses a classic Arduino Nano and a 128 × 64 ST7920 graphic LCD.

The code and wiring diagram document my own project. They can provide a starting point for another elliptical trainer or stationary bike, with the sensor and calculations adapted to that machine.

### Features and limitations

- Four user profiles with separate counters.
- Sensor pulses, displayed as “Pasos” (steps).
- A movement-rate indicator labelled “Velocidad” and a session timer.
- Accumulated counters stored in EEPROM.

**The “Velocidad” value is not calibrated in km/h.** The relationship between pulses, revolutions and movement depends on the machine. This version retains the last speed value after movement stops. Display labels remain in Spanish.

### Hardware and wiring

Use a classic ATmega328P Arduino Nano with 5 V logic, an ST7920 128 × 64 LCD in serial mode, a normally open reed switch and four normally open buttons. This build uses a 5 kΩ contrast trimmer and a 220 Ω backlight resistor. A 12 V DC supply feeds Nano VIN and GND; the LCD is powered by the Nano 5 V output.

See the bilingual diagram above. It also shows a 10 kΩ pull-up from LCD RST to 5 V. Module labels and power requirements may vary: check your display documentation. This describes my build; check LCD current consumption and Nano regulator temperature when adapting it.

| Arduino Nano | LCD / input |
| --- | --- |
| 5 V | LCD VCC |
| GND | LCD GND and common ground |
| D9 | E / SCLK |
| D10 | R/W / SID |
| D8 | RS / CS |
| D2 | Reed switch to GND |
| A3 | Red button to GND |
| A2 | Yellow button 1 to GND |
| A1 | Yellow button 2 to GND |
| A0 | Green button to GND |

Connect PSB to GND for serial mode. Connect the contrast trimmer ends to 5 V and GND, with its wiper to V0. Connect backlight A/BLA to 5 V through 220 Ω and K/BLK to GND. DB0–DB7 are unused in serial mode. The sensor and buttons use internal `INPUT_PULLUP` resistors.

### Uploading the sketch

1. Choose **Code → Download ZIP** in this repository and extract it.
2. Open `eliptico00/eliptico00.ino` in Arduino IDE, keeping the folder name.
3. Install **U8g2** by Oliver Kraus through Library Manager. `EEPROM` is included in the Arduino AVR core.
4. Select Arduino Nano, ATmega328P and the appropriate port. Some compatible boards need **ATmega328P (Old Bootloader)**.
5. Upload. No Serial Monitor is required.

### Controls

| Button | Action |
| --- | --- |
| Green | Save and switch to the next user |
| Red | Add the session to totals and reset the session |
| Yellow 1 | Session screen |
| Yellow 2 | Totals screen |
| Yellow 2 + red | Clear the current user's counters |
| Both yellow buttons | Test: add 100 pulses and 60 seconds; these are synthetic values |

Press yellow 1 to re-enable clearing after a previous clear. Holding both yellow buttons can repeat the test addition.

The timer continues for approximately five seconds after the last pulse. Before powering off, return to the session screen and wait at least five seconds without movement so the counters can be saved. Switching users or resetting a session also saves data; individual pulses are not saved immediately.

### Customizing user names

Edit `nombresUsuarios` near the top of the sketch. Keep four entries, each up to nine ASCII characters. Default names are `Usuario 1`, `Usuario 2`, `Usuario 3` and `Invitado`. Renaming a slot does not erase its stored counters.

### About this version

This edition adds generic names and bilingual comments without changing the original program logic. No new compilation or hardware test was performed for this documented edition. It is a personal project, not a calibrated measuring instrument.

License: MIT, as stated in the repository's `LICENSE` file.
