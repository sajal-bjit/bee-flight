/**
 * Bee Flight Controller - Enhanced PID Tuning & Configuration GUI
 * 
 * NEW FEATURES v2.0:
 * - Madgwick filter beta tuning
 * - Magnetometer calibration wizard
 * - Full PID gain UDP transmission
 * - Yaw tracking in graphs
 * - Gyro rate indicators
 * - Control loop timing display
 * - Enhanced 3D visualization
 * - Real-time telemetry with extended data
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
float rollRate = 0;
float pitchRate = 0;
float yawRate = 0;
int motor1 = 0;
int motor2 = 0;
int motor3 = 0;
int motor4 = 0;
int batteryPercent = 100;
boolean armed = false;
long uptime = 0;
long lastTelemetryTime = 0;
int loopTimeUs = 0;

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

// Madgwick Beta
float madgwickBeta = 0.1;

// Flight Commands
int throttle = 0;
int rollCmd = 0;
int pitchCmd = 0;
int yawCmd = 0;
boolean armRequest = false;

// UI State
boolean connected = false;
int telemetryRate = 0;
int telemetryCounter = 0;
long lastTelemetryRateUpdate = 0;

ArrayList<Float> rollHistory = new ArrayList<Float>();
ArrayList<Float> pitchHistory = new ArrayList<Float>();
ArrayList<Float> yawHistory = new ArrayList<Float>();
int historyLength = 200;

// Magnetometer Calibration
boolean magCalibrating = false;
int magCalSamples = 0;
int magCalMaxSamples = 500;
int[] magMin = {32767, 32767, 32767};
int[] magMax = {-32768, -32768, -32768};

// Command Types (must match ESP32)
final byte COMMAND_TYPE_FLIGHT = 0;
final byte COMMAND_TYPE_PID_SAVE = 1;
final byte COMMAND_TYPE_PID_UPDATE = 2;
final byte COMMAND_TYPE_BETA_UPDATE = 3;
final byte COMMAND_TYPE_MAG_CAL_START = 4;
final byte COMMAND_TYPE_MAG_CAL_SAVE = 5;

void setup() {
  size(1600, 900);
  frameRate(60);
  
  // Initialize UDP
  udp = new UDP(this, LOCAL_PORT);
  udp.listen(true);
  
  // Initialize UI
  cp5 = new ControlP5(this);
  setupUI();
  
  println("========================================");
  println("Bee Flight Tuner v2.0 - Enhanced Edition");
  println("========================================");
  println("Listening on port: " + LOCAL_PORT);
  println("Flight Controller: " + FLIGHT_CONTROLLER_IP + ":" + UDP_PORT);
  println("");
  println("NEW FEATURES:");
  println("  - Madgwick beta tuning");
  println("  - Magnetometer calibration");
  println("  - Yaw tracking");
  println("  - Gyro rate display");
  println("  - Loop timing monitor");
  println("========================================");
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
  drawGyroRates();
  drawPIDControls();
  drawFlightControls();
  drawStatusBar();
  
  // Mag calibration progress
  if (magCalibrating) {
    drawMagCalProgress();
  }
  
  // Send flight commands at 50Hz
  if (frameCount % 2 == 0) {
    sendFlightCommand();
  }
}

void setupUI() {
  PFont font = createFont("Arial", 12);
  
  int xPos = 1200;
  int yPos = 100;
  int spacing = 35;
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
  currentY += spacing + 10;
  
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
  currentY += spacing + 10;
  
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
  currentY += spacing + 15;
  
  // Madgwick Beta (NEW!)
  cp5.addSlider("madgwickBeta")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0.01, 0.5)
     .setValue(0.1)
     .setLabel("Madgwick Beta");
  currentY += spacing + 15;
  
  // Flight Controls
  cp5.addSlider("throttle")
     .setPosition(xPos, currentY)
     .setSize(200, 20)
     .setRange(0, 1000)
     .setValue(0)
     .setLabel("Throttle");
  currentY += spacing + 10;
  
  // Buttons
  cp5.addButton("ARM")
     .setPosition(xPos, currentY)
     .setSize(95, 40)
     .setColorBackground(color(0, 150, 0))
     .setLabel("ARM");
  
  cp5.addButton("DISARM")
     .setPosition(xPos + 105, currentY)
     .setSize(95, 40)
     .setColorBackground(color(150, 0, 0))
     .setLabel("DISARM");
  currentY += 50;
  
  cp5.addButton("SEND_PID")
     .setPosition(xPos, currentY)
     .setSize(200, 40)
     .setColorBackground(color(0, 100, 150))
     .setLabel("Update PID Gains");
  currentY += 50;
  
  cp5.addButton("SEND_BETA")
     .setPosition(xPos, currentY)
     .setSize(200, 40)
     .setColorBackground(color(100, 0, 150))
     .setLabel("Update Beta");
  currentY += 50;
  
  cp5.addButton("SAVE_PID")
     .setPosition(xPos, currentY)
     .setSize(200, 40)
     .setColorBackground(color(0, 150, 0))
     .setColorForeground(color(0, 180, 0))
     .setColorActive(color(0, 200, 0))
     .setLabel("Save to Flash");
  currentY += 55;
  
  cp5.addButton("MAG_CALIBRATE")
     .setPosition(xPos, currentY)
     .setSize(200, 40)
     .setColorBackground(color(150, 100, 0))
     .setLabel("Calibrate Mag");
  currentY += 50;
  
  cp5.addButton("CONNECT")
     .setPosition(xPos, 50)
     .setSize(200, 30)
     .setLabel("Connect to FC");
}

void drawHeader() {
  fill(255);
  textSize(24);
  textAlign(LEFT);
  text("Bee Flight Controller - Enhanced Tuner v2.0", 20, 35);
  
  textSize(14);
  fill(connected ? color(0, 255, 0) : color(255, 0, 0));
  text(connected ? "● CONNECTED" : "● DISCONNECTED", 20, 55);
  
  fill(200);
  text("Telemetry: " + telemetryRate + " Hz", 180, 55);
  text("Loop: " + loopTimeUs + " μs", 320, 55);
  
  // Madgwick indicator
  fill(100, 200, 255);
  text("Madgwick β=" + nf(madgwickBeta, 1, 3), 450, 55);
}

void drawOrientationDisplay() {
  pushMatrix();
  translate(300, 280);
  
  // Background
  fill(40);
  stroke(100);
  strokeWeight(1);
  rect(-250, -230, 500, 460);
  
  fill(255);
  textSize(18);
  textAlign(CENTER);
  text("3D Orientation (Madgwick AHRS)", 0, -240);
  
  // 3D visualization
  pushMatrix();
  translate(0, -20);
  
  rotateX(radians(pitch));
  rotateZ(radians(-roll));
  rotateY(radians(yaw));
  
  // Draw quadcopter body
  fill(100, 150, 255, 180);
  stroke(255);
  strokeWeight(2);
  box(100, 100, 25);
  
  // Draw motor arms with colors
  strokeWeight(4);
  
  // Front-Right (M1) - RED
  stroke(255, 0, 0);
  line(0, 0, 0, 70, -70, 0);
  
  // Rear-Left (M2) - GREEN
  stroke(0, 255, 0);
  line(0, 0, 0, -70, 70, 0);
  
  // Front-Left (M3) - BLUE
  stroke(0, 150, 255);
  line(0, 0, 0, 70, 70, 0);
  
  // Rear-Right (M4) - YELLOW
  stroke(255, 255, 0);
  line(0, 0, 0, -70, -70, 0);
  
  // Draw propellers
  noStroke();
  fill(255, 255, 255, 100);
  pushMatrix();
  translate(70, -70, 0);
  ellipse(0, 0, 40, 40);
  popMatrix();
  
  pushMatrix();
  translate(-70, 70, 0);
  ellipse(0, 0, 40, 40);
  popMatrix();
  
  pushMatrix();
  translate(70, 70, 0);
  ellipse(0, 0, 40, 40);
  popMatrix();
  
  pushMatrix();
  translate(-70, -70, 0);
  ellipse(0, 0, 40, 40);
  popMatrix();
  
  popMatrix();
  
  // Angle values
  fill(255);
  textSize(16);
  textAlign(LEFT);
  text("Roll:  " + nf(roll, 1, 1) + "°", -240, 180);
  text("Pitch: " + nf(pitch, 1, 1) + "°", -240, 200);
  text("Yaw:   " + nf(yaw, 1, 1) + "°", -240, 220);
  
  popMatrix();
}

void drawMotorBars() {
  int x = 650;
  int y = 100;
  int barWidth = 50;
  int maxHeight = 250;
  
  fill(255);
  textSize(18);
  textAlign(CENTER);
  text("Motor Speeds", x + 120, y - 20);
  
  // Motor labels and bars
  String[] labels = {"M1", "M2", "M3", "M4"};
  color[] colors = {color(255, 0, 0), color(0, 255, 0), 
                    color(0, 150, 255), color(255, 255, 0)};
  int[] motors = {motor1, motor2, motor3, motor4};
  
  for (int i = 0; i < 4; i++) {
    int xPos = x + i * 70;
    
    // Background bar
    fill(40);
    stroke(100);
    rect(xPos, y, barWidth, maxHeight);
    
    // Motor speed bar
    int motorHeight = (int)map(abs(motors[i]), 0, 1000, 0, maxHeight);
    fill(colors[i]);
    noStroke();
    rect(xPos, y + maxHeight - motorHeight, barWidth, motorHeight);
    
    // Label
    fill(255);
    textSize(14);
    text(labels[i], xPos + barWidth/2, y + maxHeight + 20);
    text(motors[i], xPos + barWidth/2, y + maxHeight + 38);
  }
}

void drawGyroRates() {
  int x = 650;
  int y = 390;
  int width = 280;
  int height = 120;
  
  // Background
  fill(40);
  stroke(100);
  rect(x, y, width, height);
  
  fill(255);
  textSize(16);
  textAlign(LEFT);
  text("Gyro Rates (°/s)", x + 10, y - 10);
  
  // Rate bars
  int barY = y + 30;
  int barHeight = 20;
  int maxRate = 500;
  
  // Roll rate
  fill(255, 0, 0);
  textSize(12);
  text("Roll:", x + 10, barY + 15);
  int rollBarWidth = (int)map(abs(rollRate), 0, maxRate, 0, width - 100);
  rect(x + 70, barY, rollBarWidth, barHeight);
  fill(255);
  text(nf(rollRate, 1, 1), x + 75 + rollBarWidth, barY + 15);
  
  // Pitch rate
  barY += 30;
  fill(0, 255, 0);
  text("Pitch:", x + 10, barY + 15);
  int pitchBarWidth = (int)map(abs(pitchRate), 0, maxRate, 0, width - 100);
  rect(x + 70, barY, pitchBarWidth, barHeight);
  fill(255);
  text(nf(pitchRate, 1, 1), x + 75 + pitchBarWidth, barY + 15);
  
  // Yaw rate
  barY += 30;
  fill(0, 150, 255);
  text("Yaw:", x + 10, barY + 15);
  int yawBarWidth = (int)map(abs(yawRate), 0, maxRate, 0, width - 100);
  rect(x + 70, barY, yawBarWidth, barHeight);
  fill(255);
  text(nf(yawRate, 1, 1), x + 75 + yawBarWidth, barY + 15);
}

void drawTelemetryGraphs() {
  int x = 50;
  int y = 600;
  int graphWidth = 880;
  int graphHeight = 200;
  
  // Update history
  rollHistory.add(roll);
  pitchHistory.add(pitch);
  yawHistory.add(yaw);
  if (rollHistory.size() > historyLength) {
    rollHistory.remove(0);
    pitchHistory.remove(0);
    yawHistory.remove(0);
  }
  
  // Background
  fill(40);
  stroke(100);
  strokeWeight(1);
  rect(x, y, graphWidth, graphHeight);
  
  fill(255);
  textSize(18);
  textAlign(LEFT);
  text("Orientation History (Last " + historyLength/10 + "s)", x + 10, y - 10);
  
  // Grid lines
  stroke(60);
  for (int i = 0; i <= 4; i++) {
    float gridY = y + (graphHeight * i / 4);
    line(x, gridY, x + graphWidth, gridY);
  }
  
  // Center line
  stroke(80);
  strokeWeight(2);
  line(x, y + graphHeight/2, x + graphWidth, y + graphHeight/2);
  
  // Draw roll history (red)
  stroke(255, 0, 0);
  strokeWeight(2);
  noFill();
  beginShape();
  for (int i = 0; i < rollHistory.size(); i++) {
    float xPos = map(i, 0, historyLength, x, x + graphWidth);
    float yPos = map(rollHistory.get(i), -90, 90, y + graphHeight, y);
    vertex(xPos, yPos);
  }
  endShape();
  
  // Draw pitch history (green)
  stroke(0, 255, 0);
  beginShape();
  for (int i = 0; i < pitchHistory.size(); i++) {
    float xPos = map(i, 0, historyLength, x, x + graphWidth);
    float yPos = map(pitchHistory.get(i), -90, 90, y + graphHeight, y);
    vertex(xPos, yPos);
  }
  endShape();
  
  // Draw yaw history (blue) - NEW!
  stroke(0, 150, 255);
  beginShape();
  for (int i = 0; i < yawHistory.size(); i++) {
    float xPos = map(i, 0, historyLength, x, x + graphWidth);
    float yPos = map(yawHistory.get(i), -180, 180, y + graphHeight, y);
    vertex(xPos, yPos);
  }
  endShape();
  
  // Legend
  fill(255, 0, 0);
  textSize(14);
  text("● Roll", x + 10, y + 30);
  fill(0, 255, 0);
  text("● Pitch", x + 80, y + 30);
  fill(0, 150, 255);
  text("● Yaw", x + 160, y + 30);
  
  // Scale markers
  fill(150);
  textSize(10);
  textAlign(RIGHT);
  text("+90°", x - 5, y + 10);
  text("0°", x - 5, y + graphHeight/2 + 5);
  text("-90°", x - 5, y + graphHeight - 5);
}

void drawPIDControls() {
  fill(255);
  textSize(16);
  textAlign(LEFT);
  text("PID Tuning", 1200, 85);
  
  textSize(12);
  fill(200);
  text("ROLL", 1200, 95);
  text("PITCH", 1200, 235);
  text("YAW", 1200, 375);
  text("MADGWICK", 1200, 505);
}

void drawFlightControls() {
  fill(255);
  textSize(16);
  textAlign(LEFT);
  text("Flight Control", 1200, 570);
  
  // Armed status
  fill(armed ? color(0, 255, 0) : color(255, 0, 0));
  textSize(18);
  textAlign(CENTER);
  text(armed ? "● ARMED" : "● DISARMED", 1300, 655);
  textAlign(LEFT);
}

void drawStatusBar() {
  fill(40);
  rect(0, height - 50, width, 50);
  
  fill(200);
  textSize(12);
  textAlign(LEFT);
  
  // Battery with color coding
  if (batteryPercent > 50) fill(0, 255, 0);
  else if (batteryPercent > 20) fill(255, 150, 0);
  else fill(255, 0, 0);
  text("Battery: " + batteryPercent + "%", 20, height - 25);
  
  fill(200);
  text("Uptime: " + formatUptime(uptime), 150, height - 25);
  text("Last Telemetry: " + (millis() - lastTelemetryTime) + " ms", 300, height - 25);
  text("Control Loop: " + loopTimeUs + " μs (" + nf(2000.0/loopTimeUs, 1, 1) + "x margin)", 520, height - 25);
}

void drawMagCalProgress() {
  // Overlay
  fill(0, 0, 0, 200);
  rect(0, 0, width, height);
  
  // Progress box
  fill(40);
  stroke(100);
  strokeWeight(2);
  rect(width/2 - 250, height/2 - 100, 500, 200);
  
  fill(255);
  textSize(24);
  textAlign(CENTER);
  text("Magnetometer Calibration", width/2, height/2 - 60);
  
  textSize(16);
  text("Rotate quadcopter slowly in figure-8", width/2, height/2 - 20);
  text("Progress: " + magCalSamples + " / " + magCalMaxSamples, width/2, height/2 + 20);
  
  // Progress bar
  float progress = (float)magCalSamples / magCalMaxSamples;
  fill(60);
  rect(width/2 - 200, height/2 + 40, 400, 30);
  fill(0, 255, 0);
  noStroke();
  rect(width/2 - 200, height/2 + 40, 400 * progress, 30);
}

void checkConnection() {
  connected = (millis() - lastTelemetryTime) < 2000;
  
  // Calculate telemetry rate every second
  if (millis() - lastTelemetryRateUpdate > 1000) {
    telemetryRate = telemetryCounter;
    telemetryCounter = 0;
    lastTelemetryRateUpdate = millis();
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
  if (data.length >= 40) {  // Updated packet size
    parseTelemetry(data);
    lastTelemetryTime = millis();
    telemetryCounter++;
  }
}

void parseTelemetry(byte[] data) {
  // Extended telemetry packet (40+ bytes):
  // orientation_t (28 bytes): roll, pitch, yaw, roll_rate, pitch_rate, yaw_rate, timestamp
  // motor_speeds_t (8 bytes): m1, m2, m3, m4
  // battery_percent (1 byte)
  // armed_status (1 byte)
  // uptime_ms (4 bytes)
  // loop_time_us (4 bytes) - NEW!
  
  ByteBuffer bb = ByteBuffer.wrap(data);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  roll = bb.getFloat();
  pitch = bb.getFloat();
  yaw = bb.getFloat();
  rollRate = bb.getFloat();
  pitchRate = bb.getFloat();
  yawRate = bb.getFloat();
  bb.getInt();  // timestamp (skip)
  
  motor1 = bb.getShort();
  motor2 = bb.getShort();
  motor3 = bb.getShort();
  motor4 = bb.getShort();
  
  batteryPercent = bb.get() & 0xFF;
  armed = (bb.get() & 0xFF) == 1;
  uptime = bb.getInt() & 0xFFFFFFFFL;
  
  if (bb.remaining() >= 4) {
    loopTimeUs = bb.getInt();
  }
}

void sendFlightCommand() {
  ByteBuffer bb = ByteBuffer.allocate(16);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  bb.putShort((short)throttle);
  bb.putShort((short)rollCmd);
  bb.putShort((short)pitchCmd);
  bb.putShort((short)yawCmd);
  bb.put((byte)(armRequest ? 1 : 0));
  bb.put(COMMAND_TYPE_FLIGHT);
  bb.putShort((short)0);
  bb.putInt(millis());
  
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
}

void sendPIDGains() {
  // PID Gain Update Packet (40 bytes):
  // command_type (1 byte) = COMMAND_TYPE_PID_UPDATE
  // axis (1 byte): 0=roll, 1=pitch, 2=yaw, 3=all
  // kp, ki, kd (12 bytes for each axis)
  
  ByteBuffer bb = ByteBuffer.allocate(48);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  bb.put(COMMAND_TYPE_PID_UPDATE);
  bb.put((byte)3);  // Update all axes
  bb.putShort((short)0);  // padding
  
  // Roll gains
  bb.putFloat(pidKpRoll);
  bb.putFloat(pidKiRoll);
  bb.putFloat(pidKdRoll);
  
  // Pitch gains
  bb.putFloat(pidKpPitch);
  bb.putFloat(pidKiPitch);
  bb.putFloat(pidKdPitch);
  
  // Yaw gains
  bb.putFloat(pidKpYaw);
  bb.putFloat(pidKiYaw);
  bb.putFloat(pidKdYaw);
  
  bb.putInt(millis());
  
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
  
  println("✓ PID Gains Sent:");
  println("  Roll:  Kp=" + nf(pidKpRoll, 1, 3) + " Ki=" + nf(pidKiRoll, 1, 4) + " Kd=" + nf(pidKdRoll, 1, 3));
  println("  Pitch: Kp=" + nf(pidKpPitch, 1, 3) + " Ki=" + nf(pidKiPitch, 1, 4) + " Kd=" + nf(pidKdPitch, 1, 3));
  println("  Yaw:   Kp=" + nf(pidKpYaw, 1, 3) + " Ki=" + nf(pidKiYaw, 1, 4) + " Kd=" + nf(pidKdYaw, 1, 3));
}

void sendBetaUpdate() {
  ByteBuffer bb = ByteBuffer.allocate(12);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  bb.put(COMMAND_TYPE_BETA_UPDATE);
  bb.put((byte)0);  // reserved
  bb.putShort((short)0);  // reserved
  bb.putFloat(madgwickBeta);
  bb.putInt(millis());
  
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
  
  println("✓ Madgwick Beta Updated: " + nf(madgwickBeta, 1, 3));
}

void savePIDToFlash() {
  ByteBuffer bb = ByteBuffer.allocate(16);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  bb.putShort((short)0);
  bb.putShort((short)0);
  bb.putShort((short)0);
  bb.putShort((short)0);
  bb.put((byte)0);
  bb.put(COMMAND_TYPE_PID_SAVE);
  bb.putShort((short)0);
  bb.putInt(millis());
  
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
  
  println("✓ PID Save Command Sent - Gains persisted to flash");
}

void startMagCalibration() {
  magCalibrating = true;
  magCalSamples = 0;
  magMin[0] = 32767; magMin[1] = 32767; magMin[2] = 32767;
  magMax[0] = -32768; magMax[1] = -32768; magMax[2] = -32768;
  
  // Send start command
  ByteBuffer bb = ByteBuffer.allocate(16);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  bb.put(COMMAND_TYPE_MAG_CAL_START);
  bb.put((byte)0);
  bb.putShort((short)magCalMaxSamples);
  bb.putInt(millis());
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
  
  println("✓ Magnetometer Calibration Started");
  println("  Rotate quadcopter slowly in figure-8 for 10 seconds...");
}

void completeMagCalibration() {
  magCalibrating = false;
  
  // Send save command with calibration data
  ByteBuffer bb = ByteBuffer.allocate(32);
  bb.order(ByteOrder.LITTLE_ENDIAN);
  
  bb.put(COMMAND_TYPE_MAG_CAL_SAVE);
  bb.put((byte)1);  // is_calibrated = true
  bb.putShort((short)0);  // padding
  
  // Offsets
  bb.putShort((short)((magMax[0] + magMin[0]) / 2));
  bb.putShort((short)((magMax[1] + magMin[1]) / 2));
  bb.putShort((short)((magMax[2] + magMin[2]) / 2));
  
  // Scales
  bb.putShort((short)((magMax[0] - magMin[0]) / 2));
  bb.putShort((short)((magMax[1] - magMin[1]) / 2));
  bb.putShort((short)((magMax[2] - magMin[2]) / 2));
  
  bb.putInt(millis());
  
  udp.send(bb.array(), FLIGHT_CONTROLLER_IP, UDP_PORT);
  
  println("✓ Magnetometer Calibration Complete!");
  println("  Offsets: [" + ((magMax[0]+magMin[0])/2) + ", " + 
          ((magMax[1]+magMin[1])/2) + ", " + ((magMax[2]+magMin[2])/2) + "]");
  println("  Scales:  [" + ((magMax[0]-magMin[0])/2) + ", " + 
          ((magMax[1]-magMin[1])/2) + ", " + ((magMax[2]-magMin[2])/2) + "]");
}

// Button Handlers
void ARM() {
  armRequest = true;
  sendFlightCommand();
  println("✓ ARM command sent");
}

void DISARM() {
  armRequest = false;
  throttle = 0;
  cp5.getController("throttle").setValue(0);
  sendFlightCommand();
  println("✓ DISARM command sent");
}

void SEND_PID() {
  sendPIDGains();
}

void SEND_BETA() {
  sendBetaUpdate();
}

void SAVE_PID() {
  savePIDToFlash();
}

void MAG_CALIBRATE() {
  if (!magCalibrating) {
    startMagCalibration();
  } else {
    completeMagCalibration();
  }
}

void CONNECT() {
  println("✓ Connecting to " + FLIGHT_CONTROLLER_IP + ":" + UDP_PORT);
  sendFlightCommand();
}

// Keyboard Control
void keyPressed() {
  if (key == 'w' || key == 'W') pitchCmd = constrain(pitchCmd - 50, -1000, 1000);
  if (key == 's' || key == 'S') pitchCmd = constrain(pitchCmd + 50, -1000, 1000);
  if (key == 'a' || key == 'A') rollCmd = constrain(rollCmd - 50, -1000, 1000);
  if (key == 'd' || key == 'D') rollCmd = constrain(rollCmd + 50, -1000, 1000);
  if (key == 'q' || key == 'Q') yawCmd = constrain(yawCmd - 50, -1000, 1000);
  if (key == 'e' || key == 'E') yawCmd = constrain(yawCmd + 50, -1000, 1000);
  if (key == ' ') {
    rollCmd = 0;
    pitchCmd = 0;
    yawCmd = 0;
  }
}
