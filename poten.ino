#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "Makabe21";
const char* password = "makabe212121";

WebServer server(80);

const int potPin = 34;

int leds[] = {2, 4, 5, 18, 19};
int totalLeds = 5;

int valorPot = 0;
int umbral = 2000;
bool alarma = false;

unsigned long tiempoAnterior = 0;
bool estadoLed = false;

String paginaWeb() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <title>Monitor ESP32</title>
  <style>
    body {
      font-family: Arial;
      text-align: center;
      background: #f2f2f2;
    }
    .card {
      background: white;
      padding: 20px;
      margin: 40px auto;
      width: 350px;
      border-radius: 12px;
      box-shadow: 0 0 10px #999;
    }
    input, button {
      padding: 10px;
      margin: 5px;
      width: 80%;
    }
    .alarma {
      color: red;
      font-weight: bold;
    }
    .normal {
      color: green;
      font-weight: bold;
    }
  </style>
</head>
<body>
  <div class="card">
    <h2>Monitor de Potenciómetro ESP32</h2>

    <h3>Valor actual:</h3>
    <h1 id="valor">0</h1>

    <h3>Umbral:</h3>
    <input type="number" id="umbral" value="2000">
    <button onclick="guardarUmbral()">Guardar umbral</button>

    <h3>Estado:</h3>
    <h2 id="estado" class="normal">Normal</h2>
  </div>

<script>
function actualizarDatos() {
  fetch("/datos")
    .then(response => response.json())
    .then(data => {
      document.getElementById("valor").innerHTML = data.valor;
      document.getElementById("estado").innerHTML = data.estado;

      if (data.estado == "Alarma") {
        document.getElementById("estado").className = "alarma";
      } else {
        document.getElementById("estado").className = "normal";
      }
    });
}

function guardarUmbral() {
  let nuevoUmbral = document.getElementById("umbral").value;

  fetch("/umbral?valor=" + nuevoUmbral)
    .then(response => response.text())
    .then(data => {
      alert("Umbral actualizado");
    });
}

setInterval(actualizarDatos, 1000);
</script>
</body>
</html>
)rawliteral";

  return html;
}

void manejarInicio() {
  server.send(200, "text/html", paginaWeb());
}

void manejarDatos() {
  valorPot = analogRead(potPin);

  if (valorPot > umbral) {
    alarma = true;
  } else {
    alarma = false;
  }

  String estado = alarma ? "Alarma" : "Normal";

  String json = "{";
  json += "\"valor\":" + String(valorPot) + ",";
  json += "\"estado\":\"" + estado + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

void manejarUmbral() {
  if (server.hasArg("valor")) {
    umbral = server.arg("valor").toInt();
    server.send(200, "text/plain", "Umbral actualizado");
  } else {
    server.send(400, "text/plain", "Falta valor");
  }
}

void controlarAlarma() {
  valorPot = analogRead(potPin);
  alarma = valorPot > umbral;

  if (alarma) {
    int intervalo = map(valorPot, umbral, 4095, 600, 80);
    intervalo = constrain(intervalo, 80, 600);

    if (millis() - tiempoAnterior >= intervalo) {
      tiempoAnterior = millis();
      estadoLed = !estadoLed;

      for (int i = 0; i < totalLeds; i++) {
        digitalWrite(leds[i], estadoLed);
      }
    }
  } else {
    for (int i = 0; i < totalLeds; i++) {
      digitalWrite(leds[i], LOW);
    }
  }
}

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < totalLeds; i++) {
    pinMode(leds[i], OUTPUT);
  }

  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Conectado");
  Serial.print("IP del ESP32: ");
  Serial.println(WiFi.localIP());

  server.on("/", manejarInicio);
  server.on("/datos", manejarDatos);
  server.on("/umbral", manejarUmbral);

  server.begin();
}

void loop() {
  server.handleClient();
  controlarAlarma();
}