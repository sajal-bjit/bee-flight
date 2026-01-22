import 'dart:typed_data';

/// Telemetry data received from flight controller
class TelemetryData {
  final double roll;
  final double pitch;
  final double yaw;
  final double rollRate;
  final double pitchRate;
  final double yawRate;
  final int motor1;
  final int motor2;
  final int motor3;
  final int motor4;
  final int batteryPercent;
  final bool armed;
  final int uptimeMs;
  final int loopTimeUs;
  final DateTime receivedAt;

  TelemetryData({
    required this.roll,
    required this.pitch,
    required this.yaw,
    required this.rollRate,
    required this.pitchRate,
    required this.yawRate,
    required this.motor1,
    required this.motor2,
    required this.motor3,
    required this.motor4,
    required this.batteryPercent,
    required this.armed,
    required this.uptimeMs,
    required this.loopTimeUs,
    DateTime? receivedAt,
  }) : receivedAt = receivedAt ?? DateTime.now();

  /// Parse telemetry from raw UDP bytes (46 bytes total)
  factory TelemetryData.fromBytes(Uint8List bytes) {
    if (bytes.length < 46) {
      throw ArgumentError('Telemetry packet too small: ${bytes.length} bytes');
    }

    final data = ByteData.sublistView(bytes);

    return TelemetryData(
      // Orientation (28 bytes)
      roll: data.getFloat32(0, Endian.little),
      pitch: data.getFloat32(4, Endian.little),
      yaw: data.getFloat32(8, Endian.little),
      rollRate: data.getFloat32(12, Endian.little),
      pitchRate: data.getFloat32(16, Endian.little),
      yawRate: data.getFloat32(20, Endian.little),
      // timestamp skipped (offset 24, 4 bytes)
      
      // Motor speeds (8 bytes, offset 28)
      motor1: data.getInt16(28, Endian.little),
      motor2: data.getInt16(30, Endian.little),
      motor3: data.getInt16(32, Endian.little),
      motor4: data.getInt16(34, Endian.little),
      
      // Status (offset 36)
      batteryPercent: data.getUint8(36),
      armed: data.getUint8(37) == 1,
      uptimeMs: data.getUint32(38, Endian.little),
      loopTimeUs: data.getUint32(42, Endian.little),
    );
  }

  /// Create a copy with updated fields
  TelemetryData copyWith({
    double? roll,
    double? pitch,
    double? yaw,
    double? rollRate,
    double? pitchRate,
    double? yawRate,
    int? motor1,
    int? motor2,
    int? motor3,
    int? motor4,
    int? batteryPercent,
    bool? armed,
    int? uptimeMs,
    int? loopTimeUs,
    DateTime? receivedAt,
  }) {
    return TelemetryData(
      roll: roll ?? this.roll,
      pitch: pitch ?? this.pitch,
      yaw: yaw ?? this.yaw,
      rollRate: rollRate ?? this.rollRate,
      pitchRate: pitchRate ?? this.pitchRate,
      yawRate: yawRate ?? this.yawRate,
      motor1: motor1 ?? this.motor1,
      motor2: motor2 ?? this.motor2,
      motor3: motor3 ?? this.motor3,
      motor4: motor4 ?? this.motor4,
      batteryPercent: batteryPercent ?? this.batteryPercent,
      armed: armed ?? this.armed,
      uptimeMs: uptimeMs ?? this.uptimeMs,
      loopTimeUs: loopTimeUs ?? this.loopTimeUs,
      receivedAt: receivedAt ?? this.receivedAt,
    );
  }

  /// Get uptime as formatted string
  String get uptimeFormatted {
    final seconds = (uptimeMs ~/ 1000) % 60;
    final minutes = (uptimeMs ~/ 60000) % 60;
    final hours = uptimeMs ~/ 3600000;
    return '${hours.toString().padLeft(2, '0')}:${minutes.toString().padLeft(2, '0')}:${seconds.toString().padLeft(2, '0')}';
  }

  /// Get control loop margin
  double get loopMargin => 2000.0 / loopTimeUs;

  @override
  String toString() {
    return 'TelemetryData(roll: ${roll.toStringAsFixed(1)}°, '
        'pitch: ${pitch.toStringAsFixed(1)}°, '
        'yaw: ${yaw.toStringAsFixed(1)}°, '
        'battery: $batteryPercent%, '
        'armed: $armed, '
        'loop: ${loopTimeUs}μs)';
  }
}
