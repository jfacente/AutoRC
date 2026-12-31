// Auto RC: control por USB o HC-06 (pines 0 y 1)
// Recibe lineas "velocidad,giro\n"   velocidad: -255..255   giro: -1, 0, 1

const byte DER = 5, IZQ = 6, ATRAS = 9, ADEL = 10;

const int VEL_INICIAL = 50;              // donde arranca la rampa
const int PASO = 3;                      // cuanto sube cada vez
const unsigned long INTERVALO = 20;      // ms entre subidas
const unsigned long PAUSA_TRACCION = 100; // tiempo muerto al invertir
const unsigned long PAUSA_DIRECCION = 20;
const unsigned long SIN_SENAL = 400;     // frena si no llegan datos

int pedidoVel = 0, pedidoGiro = 0;       // lo que pide el control
int sentido = 0, ultimoSentido = 0, vel = 0;
int giro = 0, ultimoGiro = 0;
unsigned long ultimoDato = 0, ultimaRampa = 0, finTraccion = 0, finGiro = 0;

char buffer[16];
byte largo = 0;

void leerSerie() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      buffer[largo] = '\0';
      int v, g;
      if (sscanf(buffer, "%d,%d", &v, &g) == 2) {
        pedidoVel = constrain(v, -255, 255);
        pedidoGiro = constrain(g, -1, 1);
        ultimoDato = millis();
      }
      largo = 0;
    } else if (largo < sizeof(buffer) - 1) {
      buffer[largo++] = c;
    } else {
      largo = 0;                         // linea invalida
    }
  }
}

void actualizarTraccion() {
  int nuevo = (pedidoVel > 0) - (pedidoVel < 0);
  int objetivo = abs(pedidoVel);

  if (sentido != 0 && nuevo != sentido) {  // soltar o invertir
    sentido = 0;
    vel = 0;
    finTraccion = millis();
  }

  bool puede = nuevo != -ultimoSentido || millis() - finTraccion >= PAUSA_TRACCION;
  if (sentido == 0 && nuevo != 0 && puede) {  // arranque
    sentido = ultimoSentido = nuevo;
    vel = VEL_INICIAL;
    ultimaRampa = millis();
  }

  if (sentido != 0) {                      // rampa
    if (millis() - ultimaRampa >= INTERVALO) {
      ultimaRampa = millis();
      vel += PASO;
    }
    if (vel > objetivo) vel = objetivo;
  }

  analogWrite(ADEL,  sentido == 1  ? vel : 0);
  analogWrite(ATRAS, sentido == -1 ? vel : 0);
}

void actualizarDireccion() {
  if (giro != 0 && pedidoGiro != giro) {
    giro = 0;
    finGiro = millis();
  }
  bool puede = pedidoGiro != -ultimoGiro || millis() - finGiro >= PAUSA_DIRECCION;
  if (giro == 0 && pedidoGiro != 0 && puede) {
    giro = ultimoGiro = pedidoGiro;
  }
  digitalWrite(IZQ, giro == -1);
  digitalWrite(DER, giro == 1);
}

void setup() {
  pinMode(ADEL, OUTPUT);
  pinMode(ATRAS, OUTPUT);
  pinMode(DER, OUTPUT);
  pinMode(IZQ, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  leerSerie();
  if (millis() - ultimoDato > SIN_SENAL) {
    pedidoVel = 0;
    pedidoGiro = 0;
  }
  actualizarTraccion();
  actualizarDireccion();
}
