
#include <U8g2lib.h>
#include <EEPROM.h>

// Display ST7920 modo serial (3 wires)
U8G2_ST7920_128X64_F_SW_SPI u8g2(U8G2_R0, 9, 10, 8, U8X8_PIN_NONE);

// Entradas
#define PULSO       2
#define B_ROJO      17
#define B_AMARILLO1 16
#define B_AMARILLO2 15
#define B_VERDE     14

// --- Multiusuario ---
#define TOTAL_USERS 4

#define EEPROM_LASTUSER  200   // cualquier dirección libre


// Nombres fijos de usuarios
const char* nombresUsuarios[] = {
  "Fernando",
  "Analia",
  "Sofia",
  "Invitado"
};

const int cantidadUsuarios = sizeof(nombresUsuarios) / sizeof(nombresUsuarios[0]);




byte usuarioActual = 0;   // 0,1,2 → Usuario 1,2,3

byte pantallaactiva = 1;

// obtiene dirección en EEPROM según usuario
#define EEPROM_PASOS(u)   ((u)*16 + 0)
#define EEPROM_TIEMPO(u)  ((u)*16 + 4)
#define EEPROM_PASOS_ODOM(u)     ((u)*16 + 8)
#define EEPROM_TIEMPO_ODOM(u)    ((u)*16 + 12)



// variables odometro

unsigned long pasosOdom = 0;
unsigned long tiempoOdom = 0;



// Variables contadores
volatile unsigned long pasos = 0;
volatile unsigned long lastPulseMicros = 0;
volatile unsigned long prevPulseMicros = 0;

const unsigned long DEBOUNCE_US = 50000UL;

// Control tiempo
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
  // Primero guardar datos del usuario actual
  guardarUsuario(usuarioActual);

  // Cambiar al siguiente
  usuarioActual++;
  if (usuarioActual >= TOTAL_USERS) usuarioActual = 0;

  // Guardar último usuario seleccionado
  EEPROM.put(EEPROM_LASTUSER, usuarioActual);

  // Cargar datos del nuevo usuario
  cargarUsuario(usuarioActual);
}


void resetUsuario() {

 bloqueoGuardado = true;

  // sumar sesión al odómetro
  pasosOdom  += pasos;
  tiempoOdom += tiempoTotal;

  // reset sesión
  pasos = 0;
  tiempoTotal = 0;
  prevPulseMicros = 0;
  lastPulseMicros = 0;

  guardarUsuario(usuarioActual);

  bloqueoGuardado = false;  // ✔ habilitar de nuevo


}

void setup() {
  pinMode(PULSO, INPUT_PULLUP);
  pinMode(B_ROJO, INPUT_PULLUP);
  pinMode(B_AMARILLO1, INPUT_PULLUP);
  pinMode(B_AMARILLO2, INPUT_PULLUP);
  pinMode(B_VERDE, INPUT_PULLUP);

  // carga usuario 0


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

  // --- Control del tiempo ---
  tiempoActivo = (ahora - ultimoPulso < 5000);
  if (tiempoActivo) tiempoTotal += (ahora - ultimoUpdate);
  ultimoUpdate = ahora;

  // --- Velocidad ---
  periodo = 0;
  noInterrupts();
  periodo = lastPulseMicros - prevPulseMicros;
  interrupts();

  vel_h = 0;
  if (periodo > 0) {
    vel_h = (unsigned long)(60.0 * 2000000.0 / periodo);
  }

  // Guardar cuando se detiene 5s
  if (!bloqueoGuardado && pantallaactiva == 1 && !tiempoActivo && (ahora - ultimoPulso) >= 5000) {
  guardarUsuario(usuarioActual);
}

  
  // --- Botón rojo: borrar usuario ---
  if (digitalRead(B_ROJO) == LOW) {
    resetUsuario();
    delay(300);
  }

  // --- Botón verde: cambiar usuario ---
  if (digitalRead(B_VERDE) == LOW) {
    cambiarUsuario();
    delay(300);
  }


 if (digitalRead(B_AMARILLO1) == LOW)
   { pantallaactiva = 1;
     borradoHecho = false;
    if (digitalRead(B_AMARILLO2) == LOW)
      {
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
// ----------- PANTALLA PRINCIPAL ----------
  u8g2.clearBuffer();
  

  // Usuario
  
  //u8g2.setFont(u8g2_font_8x13_tf);
  //u8g2.drawStr(0,14, "U:");
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(0,14,nombresUsuarios[usuarioActual]);

  // PASOS
  u8g2.setFont(u8g2_font_8x13_tf);
  u8g2.drawStr(0, 30, "Pasos:");
   u8g2.setFont(u8g2_font_ncenB14_tr);
  snprintf(txt, sizeof(txt), "%lu", pasos);
  u8g2.drawStr(128 - u8g2.getStrWidth(txt), 30, txt);

  // VELOCIDAD
  u8g2.setFont(u8g2_font_8x13_tf);
  u8g2.drawStr(0, 46, "Velocidad:");
  u8g2.setFont(u8g2_font_ncenB14_tr);
  snprintf(txt, sizeof(txt), "%lu", vel_h);
  u8g2.drawStr(128 - u8g2.getStrWidth(txt), 46, txt);

  // TIEMPO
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
// ----------- PANTALLA ODOMETRO ----------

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

    // tiempo hh:mm
    ss = (tOdo + tOdoa) / 1000;
    hh  = ss / 3600;
    mm  = (ss % 3600) / 60;

    // línea: Nombre  pasos  hh:mm
    snprintf(txt, sizeof(txt),"%-9s %5lu %02lu:%02lu", nombresUsuarios[u], (pOdo + pOdoa), hh, mm );
    u8g2.drawStr(0, 12 + u * 13, txt);

   }

  u8g2.sendBuffer();


}


void borrarOdometroUsuarioActual()
{
  bloqueoGuardado = true;

  // borrar EEPROM solo del usuario actual
  EEPROM.put(EEPROM_PASOS(usuarioActual), 0UL);
  EEPROM.put(EEPROM_TIEMPO(usuarioActual), 0UL);
  EEPROM.put(EEPROM_PASOS_ODOM(usuarioActual), 0UL);
  EEPROM.put(EEPROM_TIEMPO_ODOM(usuarioActual), 0UL);

  // limpiar RAM
  pasos = 0;
  tiempoTotal = 0;
  pasosOdom = 0;
  tiempoOdom = 0;

  prevPulseMicros = 0;
  lastPulseMicros = 0;

  bloqueoGuardado = false;

  // mensaje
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

  // limpiar RAM del usuario actual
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





// ----------- ISR -------------
void isrPaso() {
  unsigned long t = micros();

  if (t - lastPulseMicros > DEBOUNCE_US) {
    prevPulseMicros = lastPulseMicros;
    pasos++;
    lastPulseMicros = t;
    ultimoPulso = millis();
  }
}
