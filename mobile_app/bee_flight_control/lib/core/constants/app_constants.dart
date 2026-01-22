/// Application-wide constants
class AppConstants {
  // Networking
  static const String flightControllerIp = '192.168.4.1';
  static const int flightControllerPort = 8888;
  static const int localUdpPort = 9999;
  
  // Network configuration aliases (for compatibility)
  static const String esp32IpAddress = flightControllerIp;
  static const int esp32Port = flightControllerPort;
  
  // Connection
  static const Duration connectionTimeout = Duration(seconds: 2);
  static const Duration telemetryTimeout = Duration(milliseconds: 2000);
  
  // Command sending
  static const Duration commandSendInterval = Duration(milliseconds: 20); // 50Hz
  static const int commandSendIntervalMs = 20; // 50Hz
  static const Duration telemetryUpdateInterval = Duration(milliseconds: 100); // 10Hz
  
  // Flight control limits
  static const double throttleMin = 0.0;
  static const double throttleMax = 1.0;
  static const double controlMin = -1.0;
  static const double controlMax = 1.0;
  
  // Packet sizes
  static const int telemetryPacketSize = 46; // Updated with loop_time_us
  static const int flightCommandPacketSize = 16;
  
  // Command scaling
  static const int commandScale = 1000; // Convert -1.0/+1.0 to -1000/+1000
  static const int commandScaling = commandScale; // Alias for compatibility
  
  // UI
  static const double joystickDeadzone = 0.05;
  static const Duration debounceDelay = Duration(milliseconds: 100);
}
