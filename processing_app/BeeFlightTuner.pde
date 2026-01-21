/**
 * Bee Flight Controller - PID Tuning & Configuration GUI
 * 
 * Features:
 * - Real-time telemetry visualization
 * - PID gain tuning with live update
 * - Flight control (throttle, arm/disarm)
 * - Motor speed monitoring
 * - 3D orientation display
 * - UDP communication with ESP32-C6
 */

import hypermedia.net.*;
import controlP5.*;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

// UDP Communication
UDP udp;
String FLIGHT_CONTROLLER_IP = "192.168.4.1";  // ESP32 AP default IP
int UDP_PORT = 8888;
int LOCAL_PORT = 9999;

// ControlP5 UI Library
ControlP5 cp5;

// Telemetry Data
float roll = 0;
float pitch = 0;
float yaw = 0;
int motor1 = 0;
int motor2 = 0;
int motor3 = 0;
int motor4 = 0;
int batteryPercent = 100;
boolean armed = false;
long uptime = 0;
long lastTelemetryTime = 0;

// PID Gains
float pidKpRoll = 1.0;
float pidKiRoll = 0.0;
float pidKdRoll = 0.1;
float pidKpPitch = 1.0;
float pidKiPitch = 0.0;
float pidKdPitch = 0.1;
float pidKpYaw = 2.0;
float pidKiYaw = 0.0;
float pidKdYaw = 0.0;

// Flight Commands
int throttle = 0;
int rollCmd = 0;
int pitchCmd = 0;
int yawCmd = 0;
boolean armRequest = false;

// UI State
boolean connected = false;
int telemetryRate = 0;
ArrayList<Float> rollHistory = new ArrayList<Float>();
ArrayList<Float> pitchHistory = new ArrayList<Float>();
int historyLength = 200;

void setup() {
  size(1400, 900);
  frameRate(60);
  
  // Initialize UDP
  udp = new UDP(this, LOCAL_PORT);
  udp.listen(true);
  
  // Initialize UI
  cp5 = new ControlP5(this);
  setupUI();
  
  println("Bee Flight Tuner Started");
  println("Listening on port: " + LOCAL_PORT);
  println("Flight Controller IP: " + FLIGHT_CONTROLLER_IP + ":" + UDP_PORT);
}

void draw() {
  background(20);
  
  // Update connection status
  checkConnection();
  
  // Draw sections
  drawHeader();
  drawOrientationDisplay();
  drawMotorBars();
  drawTelemetryGraphs();
  drawPIDControls();
  drawFlightControls();
  drawStatusBar();
}

void setupUI() {
  PFont font = createFont("Arial", 12);
  
  int xPos = 950;
  int yPos = 100;
  int spacing = 35;  // Reduced from 45 to fit everything
  int currentY = yPos;
  
  // Roll PID Gains
  cp5.addSlider("pidKpRoll")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 5)
     .setValue(1.0)
     .setLabel("Roll Kp");
  currentY += spacing;
  
  cp5.addSlider("pidKiRoll")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 2)
     .setValue(0.0)
     .setLabel("Roll Ki");
  currentY += spacing;
  
  cp5.addSlider("pidKdRoll")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 1)
     .setValue(0.1)
     .setLabel("Roll Kd");
  currentY += spacing + 10;  // Extra space between sections
  
  // Pitch PID Gains
  cp5.addSlider("pidKpPitch")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 5)
     .setValue(1.0)
     .setLabel("Pitch Kp");
  currentY += spacing;
  
  cp5.addSlider("pidKiPitch")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 2)
     .setValue(0.0)
     .setLabel("Pitch Ki");
  currentY += spacing;
  
  cp5.addSlider("pidKdPitch")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 1)
     .setValue(0.1)
     .setLabel("Pitch Kd");
  currentY += spacing + 10;  // Extra space between sections
  
  // Yaw PID Gains
  cp5.addSlider("pidKpYaw")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 5)
     .setValue(2.0)
     .setLabel("Yaw Kp");
  currentY += spacing;
  
  cp5.addSlider("pidKiYaw")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 2)
     .setValue(0.0)
     .setLabel("Yaw Ki");
  currentY += spacing;
  
  cp5.addSlider("pidKdYaw")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 1)
     .setValue(0.0)
     .setLabel("Yaw Kd");
  currentY += spacing + 15;  // Extra space before flight controls
  
  // Flight Controls
  cp5.addSlider("throttle")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 1000)
     .setValue(0)
     .setLabel("Throttle");
  currentY += spacing + 10;
  
  cp5.addButton("ARM")
     .setPosition(xPos, currentY)
     .setSize(95, 40)
     .setLabel("ARM");
  
  cp5.addButton("DISARM")
     .setPosition(xPos + 105, currentY)
     .setSize(95, 40)
     .setLabel("DISARM");
  currentY += 50;  // Button height + spacing
  
  cp5.addButton("SEND_PID")
     .setPosition(xPos, currentY)
     .setSize(200, 40)
     .setLabel("Update PID Gains");
  currentY += 50;  // Button height + spacing
  
  cp5.addButton("SAVE_PID")
     .setPosition(xPos, currentY)
     .setSize(200, 40)
     .setColorBackground(color(0, 150, 0))
     .setColorForeground(color(0, 180, 0))
     .setColorActive(color(0, 200, 0))
     .setLabel("Save PID to Flash");
  currentY += 55;  // Button height + spacing
  
  cp5.addButton("CONNECT")
     .setPosition(xPos, 50)
     .setSize(200, 30)
     .setLabel("Connect to FC");
}
}

void drawHeader() {
  fill(255);
  textSize(24);
  textAlign(LEFT);
  text("Bee Flight Controller - PID Tuner", 20, 35);
  
  textSize(14);
  fill(connected ? color(0, 255, 0) : color(255, 0, 0));
  text(connected ? "CONNECTED" : "DISCONNECTED", 20, 55);
  
  fill(200);
  text("Telemetry: " + telemetryRate + " Hz", 150, 55);
}

void drawOrientationDisplay() {
  pushMatrix();
  translate(250, 250);
  
  // 3D Orientation Cube
  fill(40);
  stroke(100);
  strokeWeight(1);
  rect(-200, -200, 400, 400);
  
  fill(255);
  textSize(16);
  textAlign(CENTER);
  text("3D Orientation", 0, -220);
  
  // Draw coordinate system
  pushMatrix();
  rotateX(radians(pitch));
  rotateZ(radians(-roll));
  rotateY(radians(yaw));
  
  // Draw cube representing quadcopter
  fill(100, 150, 255, 150);
  stroke(255);
  strokeWeight(2);
  box(80, 80, 20);
  
  // Draw arms (front in red)
  stroke(255, 0, 0);
  line(0, 0, 0, 60, 0, 0);  // Front arm (red)
  stroke(255);
  line(0, 0, 0, -60, 0, 0); // Rear arm
  line(0, 0, 0, 0, 60, 0);  // Left arm
  line(0, 0, 0, 0, -60, 0); // Right arm
  
  popMatrix();
  
  // Display angle values
  fill(255);
  textSize(14);
  textAlign(LEFT);
  text("Roll:  " + nf(roll, 1, 1) + "°", -190, 160);
  text("Pitch: " + nf(pitch, 1, 1) + "°", -190, 180);
  text("Yaw:   " + nf(yaw, 1, 1) + "°", -190, 200);
  
  popMatrix();
}

void drawMotorBars() {
  int x = 550;
  int y = 100;
  int barWidth = 40;
  int maxHeight = 200;
  
  fill(255);
  textSize(16);
  textAlign(CENTER);
  text("Motor Speeds", x + 100, y - 20);
  
  // Motor labels and bars
  String[] labels = {"M1", "M2", "M3", "M4"};
  int[] motors = {motor1, motor2, motor3, motor4};
  
  for (int i = 0; i < 4; i++) {
    int xPos = x + i * 60;
    
    // Draw background bar
    fill(40);
    stroke(100);
    rect(xPos, y, barWidth, maxHeight);
    
    // Draw motor speed bar
    int motorHeight = (int)map(abs(motors[i]), 0, 1000, 0, maxHeight);
    fill(motors[i] > 0 ? color(0, 255, 0) : color(255, 0, 0));
    noStroke();
    rect(xPos, y + maxHeight - motorHeight, barWidth, motorHeight);
    
    // Label
    fill(255);
    textSize(12);
    text(labels[i], xPos + barWidth/2, y + maxHeight + 20);
    text(motors[i], xPos + barWidth/2, y + maxHeight + 35);
  }
}

void drawTelemetryGraphs() {
  int x = 550;
  int y = 350;
  int graphWidth = 350;
  int graphHeight = 150;
  
  // Update history
  rollHistory.add(roll);
  pitchHistory.add(pitch);
  if (rollHistory.size() > historyLength) {
    rollHistory.remove(0);
    pitchHistory.remove(0);
  }
  
  // Draw graph background
  fill(40);
  stroke(100);
  strokeWeight(1);
  rect(x, y, graphWidth, graphHeight);
  
  fill(255);
  textSize(16);
  textAlign(LEFT);
  text("Orientation History", x + 10, y - 10);
  
  // Draw center line
  stroke(100);
  line(x, y + graphHeight/2, x + graphWidth, y + graphHeight/2);
  
  // Draw roll history (green)
  stroke(0, 255, 0);
  strokeWeight(2);
  noFill();
  beginShape();
  for (int i = 0; i < rollHistory.size(); i++) {
    float xPos = map(i, 0, historyLength, x, x + graphWidth);
    float yPos = map(rollHistory.get(i), -90, 90, y + graphHeight, y);
    vertex(xPos, yPos);
  }
  endShape();
  
  // Draw pitch history (red)
  stroke(255, 0, 0);
  beginShape();
  for (int i = 0; i < pitchHistory.size(); i++) {
    float xPos = map(i, 0, historyLength, x, x + graphWidth);
    float yPos = map(pitchHistory.get(i), -90, 90, y + graphHeight, y);
    vertex(xPos, yPos);
  }
  endShape();
  
  // Legend
  fill(0, 255, 0);
  textSize(12);
  text("Roll", x + 10, y + 20);
  fill(255, 0, 0);
  text("Pitch", x + 60, y + 20);
}

void drawPIDControls() {
  fill(255);
  textSize(16);
  textAlign(LEFT);
  text("PID Tuning", 950, 85);
  
  textSize(12);
  fill(200);
  text("ROLL", 950, 95);
  text("PITCH", 950, 235);
  text("YAW", 950, 375);
}

void drawFlightControls() {
  fill(255);
  textSize(16);
  textAlign(LEFT);
  text("Flight Control", 950, 515);
  
  // Armed status indicator (below ARM/DISARM buttons)
  fill(armed ? color(0, 255, 0) : color(255, 0, 0));
  textSize(14);
  textAlign(CENTER);
  text(armed ? "ARMED" : "DISARMED", 1050, 610);
  textAlign(LEFT);
}

void drawStatusBar() {
  fill(40);
  rect(0, height - 50, width, 50);
  
  fill(200);
  textSize(12);
  textAlign(LEFT);
  text("Battery: " + batteryPercent + "%", 20, height - 25);
  text("Uptime: " + formatUptime(uptime), 150, height - 25);
  text("Last Telemetry: " + (millis() - lastTelemetryTime) + " ms ago", 300, height - 25);
}

void checkConnection() {
  // Connection is considered alive if telemetry received in last 2 seconds
  connected = (millis() - lastTelemetryTime) < 2000;
  
  // Calculate telemetry rate
  if (frameCount % 60 == 0) {
    // Update every second
    telemetryRate = 10; // TODO: Calculate actual rate
  }
}

String formatUptime(long ms) {
  int seconds = (int)(ms / 1000) % 60;
  int minutes = (int)(ms / 60000) % 60;
  int hours = (int)(ms / 3600000);
  return nf(hours, 2) + ":" + nf(minutes, 2) + ":" + nf(seconds, 2);
}

// UDP Receive Handler
void receive(byte[] data, String ip, int port) {
  // Parse telemetry packet
  if (data.length >= 32) {
    parseTelemetry(data);
    lastTelemetryTime = millis();
  }
}

void parseTelemetry(byte[] data) {
  // Telemetry packet structure (matches C struct):
  // orientation_t (12 bytes): roll(float), pitch(float), yaw(float)
  // motor_speeds_t (8 bytes): m1(int16), m2(int16), m3(int16), m4(int16)
  // battery_percent (1 byte)
  // armed_status (1 byte)
  // uptime_ms (4 bytes)
  
  ByteBuffer bb = ByteBuffer.wrap(data);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  roll = bb.getFloat();
  pitch = bb.getFloat();
  yaw = bb.getFloat();
  
  motor1 = bb.getShort();
  motor2 = bb.getShort();
  motor3 = bb.getShort();
  motor4 = bb.getShort();
  
  batteryPercent = bb.get() & 0xFF;
  armed = (bb.get() & 0xFF) == 1;
  uptime = bb.getInt() & 0xFFFFFFFFL;
}

void sendFlightCommand() {
  // Flight command packet structure (updated with command_type):
  // throttle (int16), roll (int16), pitch (int16), yaw (int16)
  // arm_disarm (uint8), command_type (uint8), reserved (uint16), timestamp_ms (uint32)
  
  ByteBuffer bb = ByteBuffer.allocate(16);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  bb.putShort((short)throttle);
  bb.putShort((short)rollCmd);
  bb.putShort((short)pitchCmd);
  bb.putShort((short)yawCmd);
  bb.put((byte)(armRequest ? 1 : 0));
  bb.put((byte)0);  // command_type = 0 (COMMAND_TYPE_FLIGHT)
  bb.putShort((short)0);  // reserved
  bb.putInt(millis());
  
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
}

void sendPIDGains() {
  // TODO: Implement PID gain update packet
  // Will need to add command type byte to distinguish from flight commands
  println("Sending PID gains:");
  println("Roll: Kp=" + pidKpRoll + " Ki=" + pidKiRoll + " Kd=" + pidKdRoll);
  println("Pitch: Kp=" + pidKpPitch + " Ki=" + pidKiPitch + " Kd=" + pidKdPitch);
  println("Yaw: Kp=" + pidKpYaw + " Ki=" + pidKiYaw + " Kd=" + pidKdYaw);
}

void savePIDToFlash() {
  // Send special command to save current PID gains to NVS flash
  // Command packet structure (same as flight command):
  // throttle (int16), roll (int16), pitch (int16), yaw (int16)
  // arm_disarm (uint8), command_type (uint8), reserved (uint16), timestamp_ms (uint32)
  
  ByteBuffer bb = ByteBuffer.allocate(16);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  bb.putShort((short)0);  // throttle (unused)
  bb.putShort((short)0);  // roll (unused)
  bb.putShort((short)0);  // pitch (unused)
  bb.putShort((short)0);  // yaw (unused)
  bb.put((byte)0);  // arm_disarm (unused)
  bb.put((byte)1);  // command_type = 1 (COMMAND_TYPE_PID_SAVE)
  bb.putShort((short)0);  // reserved
  bb.putInt(millis());
  
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
  
  println("PID Save command sent - gains will be persisted to flash");
}

// Button Handlers
void ARM() {
  armRequest = true;
  sendFlightCommand();
  println("ARM command sent");
}

void DISARM() {
  armRequest = false;
  throttle = 0;
  cp5.getController("throttle").setValue(0);
  sendFlightCommand();
  println("DISARM command sent");
}

void SEND_PID() {
  sendPIDGains();
}

void SAVE_PID() {
  savePIDToFlash();
}

void CONNECT() {
  println("Attempting connection to " + FLIGHT_CONTROLLER_IP + ":" + UDP_PORT);
  sendFlightCommand();
}

// Send flight commands periodically
void keyPressed() {
  // Manual control with keyboard
  if (key == 'w' || key == 'W') pitchCmd = max(pitchCmd - 50, -1000);
  if (key == 's' || key == 'S') pitchCmd = min(pitchCmd + 50, 1000);
  if (key == 'a' || key == 'A') rollCmd = max(rollCmd - 50, -1000);
  if (key == 'd' || key == 'D') rollCmd = min(rollCmd + 50, 1000);
  if (key == 'q' || key == 'Q') yawCmd = max(yawCmd - 50, -1000);
  if (key == 'e' || key == 'E') yawCmd = min(yawCmd + 50, 1000);
  if (key == ' ') {
    rollCmd = 0;
    pitchCmd = 0;
    yawCmd = 0;
  }
}
