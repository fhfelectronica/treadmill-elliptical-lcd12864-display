/*
 * El Taller de FHF - Pantalla para eliptico / Elliptical display
 * Arduino Nano (ATmega328P), LCD ST7920 128x64, U8g2, EEPROM.
 *
 * PERSONALIZAR / CUSTOMIZE:
 * Editar nombresUsuarios mas abajo. Mantener cuatro nombres cortos
 * (hasta 9 caracteres ASCII; sin tildes para estas fuentes).
 * Edit nombresUsuarios below. Keep four short names (up to 9 ASCII
 * characters; avoid accented letters with the selected fonts).
 * Changing a name does not erase the counters stored for that slot.
 * Cambiar un nombre no borra los contadores de esa posicion.
 *
 * CONEXIONES / WIRING:
 * LCD E/SCLK -> D9; R/W/SID -> D10; RS/CS -> D8.
 * Reed switch: D2 to GND. Buttons: A3 red, A2 yellow 1,
 * A1 yellow 2, A0 green; each button closes to GND (INPUT_PULLUP).
 * LCD power: 5V and common GND. See the wiring diagram for
 * contrast, backlight and the remaining display connections.
 *
 * CONTROLES / CONTROLS:
 * Verde / Green: siguiente usuario / next user.
 * Rojo / Red: acumular y reiniciar sesion / add session to totals and reset.
 * Amarillo 1 / Yellow 1: sesion / session screen.
 * Amarillo 2 / Yellow 2: acumulados / totals screen.
 * Amarillo 2 + rojo / Yellow 2 + red: borrar usuario / clear user counters.
 * Ambos amarillos / Both yellow buttons: TEST, +100 pulses and +60 seconds.
 *
 * El contador suma un paso por pulso aceptado. La relacion con el movimiento
 * depende del sensor. La cifra "Velocidad" no esta calibrada en km/h.
 * One step is counted per accepted pulse. Its relation to movement depends
 * on the sensor. The value labelled "Velocidad" is not calibrated in km/h.
 * This version retains the last speed value after movement stops.
 * Esta version conserva la ultima velocidad al detenerse.
 */
#include <U8g2lib.h>
#include <EEPROM.h>

// ST7920 serie / serial: rotation, clock D9, data D10, CS D8, no MCU reset pin.
U8G2_ST7920_128X64_F_SW_SPI u8g2(U8G2_R0, 9, 10, 8, U8X8_PIN_NONE);

// Entradas / Inputs (Nano: 17=A3, 16=A2, 15=A1, 14=A0).
#define PULSO       2
#define B_ROJO      17
#define B_AMARILLO1 16
#define B_AMARILLO2 15
#define B_VERDE     14

// --- Cuatro usuarios / Four user slots ---
#define TOTAL_USERS 4

#define EEPROM_LASTUSER  200   // Last-user byte; separate from user records at addresses 0..63.

// CAMBIAR NOMBRES AQUI / EDIT USER NAMES HERE (keep four entries).
const char* nombresUsuarios[] = {
  "Usuario 1",
  "Usuario 2",
  "Usuario 3",
  "Invitado"
};

const int cantidadUsuarios = sizeof(nombresUsuarios) / sizeof(nombresUsuarios[0]);

byte usuarioActual = 0;   // Indices 0..3 / User indices 0..3.

byte pantallaactiva = 1;

// EEPROM: 16 bytes per user, four 32-bit counters; times are milliseconds.
#define EEPROM_PASOS(u)   ((u)*16 + 0)
#define EEPROM_TIEMPO(u)  ((u)*16 + 4)
#define EEPROM_PASOS_ODOM(u)     ((u)*16 + 8)
#define EEPROM_TIEMPO_ODOM(u)    ((u)*16 + 12)

// Acumulados de sesiones anteriores / Totals from previous sessions.

unsigned long pasosOdom = 0;
unsigned long tiempoOdom = 0;

// Contadores compartidos con la ISR / Counters shared with the pulse ISR.
volatile unsigned long pasos = 0;
volatile unsigned long lastPulseMicros = 0;
volatile unsigned long prevPulseMicros = 0;

const unsigned long DEBOUNCE_US = 50000UL;

// Tiempo de sesion / Session timing (milliseconds).
unsigned long tiempoTotal = 0;
unsigned long ultimoUpdate = 0;
volatile unsigned long ultimoPulso = 0;
bool tiempoActivo = false;

unsigned long totalSec = 0;
unsigned long hh = 0;
unsigned long mm = 0;
unsigned long ss = 0;

unsigned long pOdo = 0;
unsigned long tOdo = 0;

unsigned long pOdoa = 0;
unsigned long tOdoa = 0;

unsigned long ahora = 0;
unsigned long periodo = 0;

unsigned long vel_h = 0;

char txt[22];

bool bloqueoGuardado = false;

bool borradoHecho = false;

void cargarUsuario(byte u) {
  
  EEPROM.get(EEPROM_PASOS(u), pasos);
  EEPROM.get(EEPROM_TIEMPO(u), tiempoTotal);
  EEPROM.get(EEPROM_PASOS_ODOM(u), pasosOdom);
  EEPROM.get(EEPROM_TIEMPO_ODOM(u), tiempoOdom);

  if (pasos > 10000000UL) pasos = 0;
  if (tiempoTotal > 24UL * 3600UL * 1000UL) tiempoTotal = 0;
  if (pasosOdom > 100000000UL) pasosOdom = 0;
  if (tiempoOdom > 1000UL * 3600UL * 1000UL) tiempoOdom = 0;

}

void guardarUsuario(byte u) {

  EEPROM.put(EEPROM_PASOS(u), pasos);
  EEPROM.put(EEPROM_TIEMPO(u), tiempoTotal);
  EEPROM.put(EEPROM_PASOS_ODOM(u), pasosOdom);
  EEPROM.put(EEPROM_TIEMPO_ODOM(u), tiempoOdom);

}

void cambiarUsuario() {
  // Guardar usuario actual / Save current user before switching.
  guardarUsuario(usuarioActual);

  // Siguiente usuario / Next user, wrapping around after the last slot.
  usuarioActual++;
  if (usuarioActual >= TOTAL_USERS) usuarioActual = 0;

  // Recordar seleccion / Remember the last selected user.
  EEPROM.put(EEPROM_LASTUSER, usuarioActual);

  // Cargar contadores / Load counters for the new user.
  cargarUsuario(usuarioActual);
}

void resetUsuario() {

 bloqueoGuardado = true;

  // Sumar sesion a acumulados / Add current session to totals.
  pasosOdom  += pasos;
  tiempoOdom += tiempoTotal;

  // Reiniciar sesion / Reset session counters and pulse timestamps.
  pasos = 0;
  tiempoTotal = 0;
  prevPulseMicros = 0;
  lastPulseMicros = 0;

  guardarUsuario(usuarioActual);

  bloqueoGuardado = false;  // Reanudar guardado / Allow saving again.

}

void setup() {
  pinMode(PULSO, INPUT_PULLUP);
  pinMode(B_ROJO, INPUT_PULLUP);
  pinMode(B_AMARILLO1, INPUT_PULLUP);
  pinMode(B_AMARILLO2, INPUT_PULLUP);
  pinMode(B_VERDE, INPUT_PULLUP);

  // Restaurar ultimo usuario; usar 0 si no es valido / Restore last valid user.

EEPROM.get(EEPROM_LASTUSER, usuarioActual);
  if (usuarioActual >= TOTAL_USERS) usuarioActual = 0;

  cargarUsuario(usuarioActual);

  attachInterrupt(digitalPinToInterrupt(PULSO), isrPaso, FALLING);

  u8g2.begin();
  ultimoUpdate = millis();
  ultimoPulso  = millis() - 10000;
}

void loop() {

  ahora = millis();

  // Tiempo activo hasta 5 s despues del pulso / Active for 5 s after a pulse.
  tiempoActivo = (ahora - ultimoPulso < 5000);
  if (tiempoActivo) tiempoTotal += (ahora - ultimoUpdate);
  ultimoUpdate = ahora;

  // Indicador derivado del intervalo / Pulse-interval rate; factor 2 retained.
  periodo = 0;
  noInterrupts();
  periodo = lastPulseMicros - prevPulseMicros;
  interrupts();

  vel_h = 0;
  if (periodo > 0) {
    vel_h = (unsigned long)(60.0 * 2000000.0 / periodo);
  }

  // Save while stopped on screen 1; EEPROM.put updates only changed bytes.
  if (!bloqueoGuardado && pantallaactiva == 1 && !tiempoActivo && (ahora - ultimoPulso) >= 5000) {
  guardarUsuario(usuarioActual);
}

// Rojo: acumular y reiniciar sesion / Red: save totals and reset session.
  if (digitalRead(B_ROJO) == LOW) {
    resetUsuario();
    delay(300);
  }

  // Verde: siguiente usuario / Green: next user.
  if (digitalRead(B_VERDE) == LOW) {
    cambiarUsuario();
    delay(300);
  }

if (digitalRead(B_AMARILLO1) == LOW)
   { pantallaactiva = 1;
     borradoHecho = false;
    if (digitalRead(B_AMARILLO2) == LOW)
      {
       // Prueba manual / Manual test: adds synthetic counts, not sensor data.
       pasos = pasos + 100;
       tiempoTotal = tiempoTotal + 60000;
       delay (1000);
      }

   }

 if (digitalRead(B_AMARILLO2) == LOW)
  {
    pantallaactiva = 2;
  } 

if (digitalRead(B_AMARILLO2) == LOW && digitalRead(B_ROJO) == LOW)
   {

    if (!borradoHecho)
     {
      //borrarTodosLosOdomentros();
      borrarOdometroUsuarioActual();

      borradoHecho = true;
     }

    delay(500);

   }

if (pantallaactiva == 1) pantallaprincipal();

 if (pantallaactiva == 2) pantallaodometro();

}

void pantallaprincipal(void)
{
// ----------- SESION / SESSION SCREEN -----------
  u8g2.clearBuffer();

// Usuario / User name
  
  //u8g2.setFont(u8g2_font_8x13_tf);
  //u8g2.drawStr(0,14, "U:");
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(0,14,nombresUsuarios[usuarioActual]);

  // PASOS / ACCEPTED PULSES
  u8g2.setFont(u8g2_font_8x13_tf);
  u8g2.drawStr(0, 30, "Pasos:");
   u8g2.setFont(u8g2_font_ncenB14_tr);
  snprintf(txt, sizeof(txt), "%lu", pasos);
  u8g2.drawStr(128 - u8g2.getStrWidth(txt), 30, txt);

  // VELOCIDAD / MOVEMENT RATE
  u8g2.setFont(u8g2_font_8x13_tf);
  u8g2.drawStr(0, 46, "Velocidad:");
  u8g2.setFont(u8g2_font_ncenB14_tr);
  snprintf(txt, sizeof(txt), "%lu", vel_h);
  u8g2.drawStr(128 - u8g2.getStrWidth(txt), 46, txt);

  // TIEMPO / SESSION TIME
  totalSec = tiempoTotal / 1000;
  hh = totalSec / 3600;
  mm = (totalSec % 3600) / 60;
  ss = totalSec % 60;

  u8g2.setFont(u8g2_font_8x13_tf);
  u8g2.drawStr(0, 63, "Tiemp:");
  u8g2.setFont(u8g2_font_ncenB14_tr);
  snprintf(txt, sizeof(txt), "%02lu:%02lu:%02lu", hh, mm, ss);
  u8g2.drawStr(128 - u8g2.getStrWidth(txt), 63, txt);

  u8g2.sendBuffer();

}

void pantallaodometro(void)
{
// ----------- ACUMULADOS / TOTALS SCREEN -----------

 u8g2.clearBuffer();

 u8g2.setFont(u8g2_font_6x12_tf);

   for (byte u = 0; u < TOTAL_USERS; u++) 
   {

    pOdo = 0;
    tOdo = 0;

    EEPROM.get(EEPROM_PASOS_ODOM(u), pOdo);
    EEPROM.get(EEPROM_TIEMPO_ODOM(u), tOdo);

    EEPROM.get(EEPROM_PASOS(u), pOdoa);
    EEPROM.get(EEPROM_TIEMPO(u), tOdoa);

    // Tiempo total hh:mm / Total time hh:mm.
    ss = (tOdo + tOdoa) / 1000;
    hh  = ss / 3600;
    mm  = (ss % 3600) / 60;

    // Fila / Row: name, accumulated pulses, time hh:mm.
    snprintf(txt, sizeof(txt),"%-9s %5lu %02lu:%02lu", nombresUsuarios[u], (pOdo + pOdoa), hh, mm );
    u8g2.drawStr(0, 12 + u * 13, txt);

   }

  u8g2.sendBuffer();

}

void borrarOdometroUsuarioActual()
{
  bloqueoGuardado = true;

  // Borrar solo este usuario / Clear EEPROM counters for this user only.
  EEPROM.put(EEPROM_PASOS(usuarioActual), 0UL);
  EEPROM.put(EEPROM_TIEMPO(usuarioActual), 0UL);
  EEPROM.put(EEPROM_PASOS_ODOM(usuarioActual), 0UL);
  EEPROM.put(EEPROM_TIEMPO_ODOM(usuarioActual), 0UL);

  // Limpiar contadores en RAM / Clear counters in RAM.
  pasos = 0;
  tiempoTotal = 0;
  pasosOdom = 0;
  tiempoOdom = 0;

  prevPulseMicros = 0;
  lastPulseMicros = 0;

  bloqueoGuardado = false;

  // Confirmacion en pantalla / On-screen confirmation.
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(0, 20, "USUARIO");
  u8g2.drawStr(0, 40, "BORRADO");
  u8g2.sendBuffer();
  delay(1000);
}

void borrarTodosLosOdomentros()
{

 bloqueoGuardado = true;

  for (byte u = 0; u < TOTAL_USERS; u++) {
    EEPROM.put(EEPROM_PASOS_ODOM(u), 0UL);
    EEPROM.put(EEPROM_TIEMPO_ODOM(u), 0UL);
    EEPROM.put(EEPROM_PASOS(u), 0UL);
    EEPROM.put(EEPROM_TIEMPO(u), 0UL);
  }

  // Limpiar contadores en RAM / Clear counters in RAM. del usuario actual
  pasos = 0;
  tiempoTotal = 0;
  pasosOdom = 0;
  tiempoOdom = 0;

  prevPulseMicros = 0;
  lastPulseMicros = 0;

  bloqueoGuardado = false;

u8g2.clearBuffer();
u8g2.setFont(u8g2_font_ncenB14_tr);
u8g2.drawStr(0, 20, "ODOMETROS");
u8g2.drawStr(0, 40, "BORRADOS");
u8g2.sendBuffer();
delay(1000);

}

// ISR: count falling edges at least 50 ms apart (reed debounce).
void isrPaso() {
  unsigned long t = micros();

  if (t - lastPulseMicros > DEBOUNCE_US) {
    prevPulseMicros = lastPulseMicros;
    pasos++;
    lastPulseMicros = t;
    ultimoPulso = millis();
  }
}
