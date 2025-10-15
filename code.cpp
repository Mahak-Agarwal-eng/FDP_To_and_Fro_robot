#include <ESP8266WiFi.h>

// Wi-Fi credentials
const char* ssid = "Redmi";
const char* password = "98712308";

// Motor pins (using const int for better type safety)
const int ENA_PIN = D0;
const int IN1_PIN = D2;
const int IN2_PIN = D1;
const int IN3_PIN = D4;
const int IN4_PIN = D3;
const int ENB_PIN = D5;

// Motor Speeds (0-255 if analogWriteRange(255) is used, or 0-1023 by default)
// These values might need calibration for your specific motors
const int SPEED_A_FORWARD = 255; // Speed for motor A (adjust if needed)
const int SPEED_B_FORWARD = 250; // Speed for motor B (adjust if needed)
const int SPEED_A_BACKWARD = 252;
const int SPEED_B_BACKWARD = 250;
const int SPEED_A_TURN = 252;
const int SPEED_B_TURN = 255;

// Durations (milliseconds)
const int DURATION_MOVE = 800;
const int DURATION_TURN_90 = 600;
const int DURATION_TURN_180 = 1250; // Adjust for accurate 180°

WiFiServer server(80);
String pathHistory = "";
const int MAX_PATH_LENGTH = 50; // Example: Limit path history to 50 moves

void stopMotors() {
  digitalWrite(ENA_PIN, LOW);
  digitalWrite(ENB_PIN, LOW);
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, LOW);
  Serial.println("Motors Stopped");
}

void moveForward() {
  Serial.println("Moving Forward");
  analogWrite(ENA_PIN, SPEED_A_FORWARD);
  analogWrite(ENB_PIN, SPEED_B_FORWARD);
  digitalWrite(IN1_PIN, HIGH); digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, HIGH); digitalWrite(IN4_PIN, LOW);
  delay(DURATION_MOVE);
  stopMotors();
}

void moveBackward() {
  Serial.println("Moving Backward");
  analogWrite(ENA_PIN, SPEED_A_BACKWARD);
  analogWrite(ENB_PIN, SPEED_B_BACKWARD);
  digitalWrite(IN1_PIN, LOW); digitalWrite(IN2_PIN, HIGH);
  digitalWrite(IN3_PIN, LOW); digitalWrite(IN4_PIN, HIGH);
  delay(DURATION_MOVE);
  stopMotors();
}

void turnLeft() {
  Serial.println("Turning Left");
  analogWrite(ENA_PIN, SPEED_A_TURN);  // Motor A forward (or slower reverse depending on wiring for pivot)
  analogWrite(ENB_PIN, SPEED_B_TURN);  // Motor B reverse
  digitalWrite(IN1_PIN, HIGH); digitalWrite(IN2_PIN, LOW); // Motor A Forward
  digitalWrite(IN3_PIN, LOW); digitalWrite(IN4_PIN, HIGH); // Motor B Backward
  delay(DURATION_TURN_90);
  stopMotors();
}

void turnRight() {
  Serial.println("Turning Right");
  analogWrite(ENA_PIN, SPEED_A_TURN);  // Motor A reverse
  analogWrite(ENB_PIN, SPEED_B_TURN);  // Motor B forward
  digitalWrite(IN1_PIN, LOW); digitalWrite(IN2_PIN, HIGH); // Motor A Backward
  digitalWrite(IN3_PIN, HIGH); digitalWrite(IN4_PIN, LOW); // Motor B Forward
  delay(DURATION_TURN_90);
  stopMotors();
}

void turnaround() {
  Serial.println("Turning Around (180)");
  // Assuming turnLeft motors configuration for a longer duration achieves 180
  analogWrite(ENA_PIN, SPEED_A_TURN);
  analogWrite(ENB_PIN, SPEED_B_TURN);
  digitalWrite(IN1_PIN, HIGH); digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, LOW); digitalWrite(IN4_PIN, HIGH);
  delay(DURATION_TURN_180);
  stopMotors();
}

void appendToPath(char move) {
  if (pathHistory.length() < MAX_PATH_LENGTH) {
    pathHistory += move;
  } else {
    Serial.println("Path history full! Cannot add more moves.");
    // Optional: notify client somehow, or just log
  }
}

void retracePath() {
  if (pathHistory.length() == 0) {
    Serial.println("Path history is empty, nothing to retrace.");
    return;
  }
  Serial.println("Retracing path...");
  turnaround(); // Face back along the path

  for (int i = pathHistory.length() - 1; i >= 0; i--) {
    char move = pathHistory[i];
    Serial.print("Retracing step: "); Serial.println(move);
    if (move == 'F') moveForward();    // Original forward means move forward when retracing (now facing opposite)
    else if (move == 'B') moveBackward();  // Original backward means move backward
    else if (move == 'L') turnRight();     // Original left turn becomes a right turn relative to current reversed heading
    else if (move == 'R') turnLeft();      // Original right turn becomes a left turn
  }
  Serial.println("Retracing complete.");
}

void setup() {
  Serial.begin(115200);
  delay(100); // Wait for serial to initialize

  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);
  pinMode(ENB_PIN, OUTPUT);

  // Set PWM range to 0-255 (8-bit) if you prefer thinking in these values.
  // Default is 0-1023 for ESP8266. If you use this, your SPEED constants
  // should be scaled accordingly (e.g., 255 becomes 1023 for full speed).
  analogWriteRange(255); 
  Serial.println("PWM Range set to 0-255");

  stopMotors(); // Ensure motors are off at start

  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    Serial.println("\nNew client connected");
    String currentLine = ""; // Stores the current line of the HTTP request
    unsigned long timeout = millis() + 1000; // Timeout for client connection

    while (client.connected() && millis() < timeout) { // Check for timeout
      if (client.available()) {
        char c = client.read();
        // Serial.write(c); // Uncomment for debugging the raw request
        if (c == '\n') { // End of a line
          // Check if the line is the GET request line (usually the first one)
          if (currentLine.startsWith("GET /")) {
            Serial.print("Request: ");
            Serial.println(currentLine);

            if (currentLine.startsWith("GET /forward")) {
              moveForward();
              appendToPath('F');
            } else if (currentLine.startsWith("GET /backward")) {
              moveBackward();
              appendToPath('B');
            } else if (currentLine.startsWith("GET /left")) {
              turnLeft();
              appendToPath('L');
            } else if (currentLine.startsWith("GET /right")) {
              turnRight();
              appendToPath('R');
            } else if (currentLine.startsWith("GET /stop")) {
              stopMotors();
              // No path history for stop
            } else if (currentLine.startsWith("GET /retrace")) {
              retracePath();
            } else if (currentLine.startsWith("GET /clear")) {
              Serial.println("Path cleared");
              pathHistory = "";
            }
            // No 'else' here, we always send the HTML page after a command

            // Send HTML page
            client.println(F("HTTP/1.1 200 OK"));
            client.println(F("Content-Type: text/html"));
            client.println(F("Connection: close")); // Will close the connection after response
            client.println(); // Empty line required
            client.println(F("<!DOCTYPE html><html><head><title>GROUP 7 Robot Control</title>"));
            client.println(F("<style>"));
            client.println(F("body {font-family: 'Verdana', sans-serif; margin: 30px; background-color: #f0f4f8; text-align: center;}"));
            client.println(F("h1 {color: #2c3e50; font-size: 2.5em; margin-bottom: 20px;}"));
            client.println(F(".container {max-width: 600px; margin: auto; padding: 20px; background: #ffffff; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.1);}"));
            client.println(F(".button {padding: 15px 30px; margin: 10px; font-size: 18px; cursor: pointer; border: none; border-radius: 5px; transition: background 0.3s;}"));
            client.println(F(".button:hover {opacity: 0.9;}"));
            client.println(F(".forward {background-color: #3498db; color: white;}"));
            client.println(F(".backward {background-color: #e67e22; color: white;}"));
            client.println(F(".left {background-color: #2ecc71; color: white;}"));
            client.println(F(".right {background-color: #2ecc71; color: white;}"));
            client.println(F(".stop {background-color: #e74c3c; color: white;}"));
            client.println(F(".retrace {background-color: #9b59b6; color: white;}"));
            client.println(F(".clear {background-color: #7f8c8d; color: white;}"));
            client.println(F(".path {margin-top: 20px; font-size: 1.2em; color: #34495e; border-top: 1px solid #ccc; padding-top: 10px;}"));
            client.println(F("</style>"));
            client.println(F("</head><body>"));
            client.println(F("<div class=\"container\">"));
            client.println(F("<h1>GROUP 7: Robot Control Interface</h1>"));
            client.println(F("<form action=\"/forward\" method=\"get\"><button type=\"submit\" class=\"button forward\">Forward</button></form>"));
            client.println(F("<form action=\"/left\" method=\"get\"><button type=\"submit\" class=\"button left\">Right</button></form>"));
            client.println(F("<form action=\"/right\" method=\"get\"><button type=\"submit\" class=\"button right\">Left</button></form>"));
            client.println(F("<form action=\"/backward\" method=\"get\"><button type=\"submit\" class=\"button backward\">Backward</button></form>"));
            client.println(F("<form action=\"/stop\" method=\"get\"><button type=\"submit\" class=\"button stop\">Stop</button></form>"));
            client.println(F("<form action=\"/retrace\" method=\"get\"><button type=\"submit\" class=\"button retrace\">Retrace Path</button></form>"));
            client.println(F("<form action=\"/clear\" method=\"get\"><button type=\"submit\" class=\"button clear\">Clear Path</button></form>"));
            client.print(F("<div class=\"path\">Path History: "));
            client.print(pathHistory);
            client.println(F("</div>"));
            client.println(F("</div>"));
            client.println(F("</body></html>"));
            break; // Break from the while loop after sending response
          }
          // If it's not a GET request line or an empty line after headers, clear for next line
          currentLine = "";
        } else if (c != '\r') { // Ignore carriage return, build the line
          currentLine += c;
        }

        // If the line is empty, it means we've received all headers
        if (currentLine.length() == 0 && c == '\n') {
            // This typically means end of headers, but we are processing line by line for GET.
            // If no GET command was found by now, we might send a 404 or just the default page.
            // For simplicity, our current structure sends the page after any recognized command.
        }
      }
    }
    delay(1); // Give the web browser time to receive the data
    client.stop();
    Serial.println("Client disconnected");
  }
}