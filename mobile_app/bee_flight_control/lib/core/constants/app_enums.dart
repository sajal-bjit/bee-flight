import 'package:flutter/material.dart';

/// Command types for communication with flight controller
enum CommandType {
  flight(0),
  pidSave(1),
  pidUpdate(2),
  betaUpdate(3),
  magCalStart(4),
  magCalSave(5),
  configSave(6),
  calibrate(7);

  const CommandType(this.value);
  final int value;
}

/// Connection status enumeration
enum ConnectionStatus {
  disconnected,
  connecting,
  connected,
  error,
}

/// Flight modes
enum FlightMode {
  manual,
  stabilize,
  altitudeHold,
  gpsHold,
}

/// App theme colors
class AppColors {
  // Primary colors
  static const Color primary = Color(0xFFFFC107); // Amber
  static const Color primaryDark = Color(0xFFFFA000);
  static const Color accent = Color(0xFF03A9F4); // Light Blue
  
  // Status colors
  static const Color success = Color(0xFF4CAF50);
  static const Color warning = Color(0xFFFF9800);
  static const Color error = Color(0xFFF44336);
  static const Color danger = Color(0xFFF44336); // Alias for error
  static const Color info = Color(0xFF2196F3);
  
  // Background colors
  static const Color background = Color(0xFF121212); // Main background
  static const Color backgroundDark = Color(0xFF1A1A1A);
  static const Color backgroundCard = Color(0xFF2A2A2A);
  static const Color backgroundLight = Color(0xFF3A3A3A);
  
  // Text colors
  static const Color textPrimary = Colors.white;
  static const Color textSecondary = Color(0xFFB0B0B0);
  static const Color textDisabled = Color(0xFF707070);
  
  // Armed/Disarmed
  static const Color armed = Color(0xFFD32F2F); // Dark Red
  static const Color disarmed = Color(0xFF616161); // Grey
}

/// App text styles
class AppTextStyles {
  static const TextStyle heading1 = TextStyle(
    fontSize: 24,
    fontWeight: FontWeight.bold,
    color: AppColors.textPrimary,
  );
  
  static const TextStyle heading2 = TextStyle(
    fontSize: 20,
    fontWeight: FontWeight.bold,
    color: AppColors.textPrimary,
  );
  
  static const TextStyle heading3 = TextStyle(
    fontSize: 18,
    fontWeight: FontWeight.w600,
    color: AppColors.textPrimary,
  );
  
  static const TextStyle body1 = TextStyle(
    fontSize: 16,
    color: AppColors.textPrimary,
  );
  
  static const TextStyle body2 = TextStyle(
    fontSize: 14,
    color: AppColors.textSecondary,
  );
  
  static const TextStyle caption = TextStyle(
    fontSize: 12,
    color: AppColors.textSecondary,
  );
  
  static const TextStyle telemetryValue = TextStyle(
    fontSize: 20,
    fontWeight: FontWeight.bold,
    color: AppColors.primary,
  );
  
  static const TextStyle telemetryLabel = TextStyle(
    fontSize: 12,
    color: AppColors.textSecondary,
  );
}
