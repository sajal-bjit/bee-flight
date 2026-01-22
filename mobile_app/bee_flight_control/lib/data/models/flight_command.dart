import 'dart:typed_data';
import '../../core/constants/app_constants.dart';
import '../../core/constants/app_enums.dart';

/// Flight command to send to flight controller
class FlightCommand {
  final int throttle; // 0-1000
  final int roll; // -1000 to +1000
  final int pitch; // -1000 to +1000
  final int yaw; // -1000 to +1000
  final bool armDisarm;
  final CommandType commandType;
  final DateTime timestamp;

  FlightCommand({
    required this.throttle,
    required this.roll,
    required this.pitch,
    required this.yaw,
    required this.armDisarm,
    this.commandType = CommandType.flight,
    DateTime? timestamp,
  }) : timestamp = timestamp ?? DateTime.now() {
    // Validation
    assert(throttle >= 0 && throttle <= AppConstants.commandScale,
        'Throttle must be 0-${AppConstants.commandScale}');
    assert(roll >= -AppConstants.commandScale && roll <= AppConstants.commandScale,
        'Roll must be -${AppConstants.commandScale} to +${AppConstants.commandScale}');
    assert(pitch >= -AppConstants.commandScale && pitch <= AppConstants.commandScale,
        'Pitch must be -${AppConstants.commandScale} to +${AppConstants.commandScale}');
    assert(yaw >= -AppConstants.commandScale && yaw <= AppConstants.commandScale,
        'Yaw must be -${AppConstants.commandScale} to +${AppConstants.commandScale}');
  }

  /// Create command from normalized values (-1.0 to +1.0, 0.0 to 1.0 for throttle)
  factory FlightCommand.fromNormalized({
    required double throttle,
    required double roll,
    required double pitch,
    required double yaw,
    required bool armDisarm,
    CommandType commandType = CommandType.flight,
  }) {
    return FlightCommand(
      throttle: (throttle * AppConstants.commandScale).round().clamp(0, AppConstants.commandScale),
      roll: (roll * AppConstants.commandScale).round().clamp(-AppConstants.commandScale, AppConstants.commandScale),
      pitch: (pitch * AppConstants.commandScale).round().clamp(-AppConstants.commandScale, AppConstants.commandScale),
      yaw: (yaw * AppConstants.commandScale).round().clamp(-AppConstants.commandScale, AppConstants.commandScale),
      armDisarm: armDisarm,
      commandType: commandType,
    );
  }

  /// Convert to bytes for UDP transmission (16 bytes total)
  Uint8List toBytes() {
    final bytes = ByteData(AppConstants.flightCommandPacketSize);
    
    // Flight control values (8 bytes)
    bytes.setInt16(0, throttle, Endian.little);
    bytes.setInt16(2, roll, Endian.little);
    bytes.setInt16(4, pitch, Endian.little);
    bytes.setInt16(6, yaw, Endian.little);
    
    // Control flags (2 bytes)
    bytes.setUint8(8, armDisarm ? 1 : 0);
    bytes.setUint8(9, commandType.value);
    
    // Reserved (2 bytes)
    bytes.setUint16(10, 0, Endian.little);
    
    // Timestamp (4 bytes)
    bytes.setUint32(12, timestamp.millisecondsSinceEpoch, Endian.little);
    
    return bytes.buffer.asUint8List();
  }

  /// Create a zeroed command (emergency stop)
  factory FlightCommand.zero() {
    return FlightCommand(
      throttle: 0,
      roll: 0,
      pitch: 0,
      yaw: 0,
      armDisarm: false,
    );
  }

  /// Copy with updated fields
  FlightCommand copyWith({
    int? throttle,
    int? roll,
    int? pitch,
    int? yaw,
    bool? armDisarm,
    CommandType? commandType,
    DateTime? timestamp,
  }) {
    return FlightCommand(
      throttle: throttle ?? this.throttle,
      roll: roll ?? this.roll,
      pitch: pitch ?? this.pitch,
      yaw: yaw ?? this.yaw,
      armDisarm: armDisarm ?? this.armDisarm,
      commandType: commandType ?? this.commandType,
      timestamp: timestamp ?? this.timestamp,
    );
  }

  @override
  String toString() {
    return 'FlightCommand(throttle: $throttle, roll: $roll, pitch: $pitch, '
        'yaw: $yaw, armed: $armDisarm)';
  }
}
