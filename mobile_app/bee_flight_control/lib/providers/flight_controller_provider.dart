import 'dart:async';
import 'package:flutter/foundation.dart';
import '../core/constants/app_constants.dart';
import '../core/constants/app_enums.dart';
import '../data/models/flight_command.dart';
import '../data/services/udp_service.dart';

/// Provider for managing flight control state and command sending
class FlightControllerProvider extends ChangeNotifier {
  final UdpService _udpService = UdpService();
  
  // Flight control values (normalized: 0.0 to 1.0 for throttle, -1.0 to 1.0 for others)
  double _throttle = 0.0;
  double _roll = 0.0;
  double _pitch = 0.0;
  double _yaw = 0.0;
  
  // Control state
  bool _armed = false;
  bool _isSending = false;
  Timer? _commandTimer;
  
  // Statistics
  int _commandsSent = 0;
  DateTime? _lastCommandTime;
  
  // Getters - Control values
  double get throttle => _throttle;
  double get roll => _roll;
  double get pitch => _pitch;
  double get yaw => _yaw;
  
  // Getters - State
  bool get armed => _armed;
  bool get isSending => _isSending;
  int get commandsSent => _commandsSent;
  DateTime? get lastCommandTime => _lastCommandTime;
  
  // Getters - Scaled values (for display)
  int get throttleScaled => (_throttle * AppConstants.commandScaling).round();
  int get rollScaled => (_roll * AppConstants.commandScaling).round();
  int get pitchScaled => (_pitch * AppConstants.commandScaling).round();
  int get yawScaled => (_yaw * AppConstants.commandScaling).round();
  
  /// Update throttle value (0.0 to 1.0)
  void updateThrottle(double value) {
    assert(value >= 0.0 && value <= 1.0, 'Throttle must be 0.0-1.0');
    _throttle = value.clamp(0.0, 1.0);
    notifyListeners();
  }
  
  /// Update roll value (-1.0 to 1.0)
  void updateRoll(double value) {
    assert(value >= -1.0 && value <= 1.0, 'Roll must be -1.0 to 1.0');
    _roll = value.clamp(-1.0, 1.0);
    notifyListeners();
  }
  
  /// Update pitch value (-1.0 to 1.0)
  void updatePitch(double value) {
    assert(value >= -1.0 && value <= 1.0, 'Pitch must be -1.0 to 1.0');
    _pitch = value.clamp(-1.0, 1.0);
    notifyListeners();
  }
  
  /// Update yaw value (-1.0 to 1.0)
  void updateYaw(double value) {
    assert(value >= -1.0 && value <= 1.0, 'Yaw must be -1.0 to 1.0');
    _yaw = value.clamp(-1.0, 1.0);
    notifyListeners();
  }
  
  /// Update all control values at once (useful for joystick input)
  void updateControls({
    double? throttle,
    double? roll,
    double? pitch,
    double? yaw,
  }) {
    bool changed = false;
    
    if (throttle != null && throttle != _throttle) {
      _throttle = throttle.clamp(0.0, 1.0);
      changed = true;
    }
    if (roll != null && roll != _roll) {
      _roll = roll.clamp(-1.0, 1.0);
      changed = true;
    }
    if (pitch != null && pitch != _pitch) {
      _pitch = pitch.clamp(-1.0, 1.0);
      changed = true;
    }
    if (yaw != null && yaw != _yaw) {
      _yaw = yaw.clamp(-1.0, 1.0);
      changed = true;
    }
    
    if (changed) {
      notifyListeners();
    }
  }
  
  /// Toggle armed state
  void toggleArm() {
    if (_armed) {
      disarm();
    } else {
      arm();
    }
  }
  
  /// Arm the flight controller
  void arm() {
    if (_armed) {
      debugPrint('[FlightController] Already armed');
      return;
    }
    
    // Safety: ensure throttle is zero before arming
    if (_throttle > 0.01) {
      debugPrint('[FlightController] Cannot arm: throttle must be zero');
      return;
    }
    
    _armed = true;
    debugPrint('[FlightController] ARMED');
    
    // Send immediate arm command
    _sendCommand();
    
    notifyListeners();
  }
  
  /// Disarm the flight controller
  void disarm() {
    if (!_armed) {
      debugPrint('[FlightController] Already disarmed');
      return;
    }
    
    _armed = false;
    
    // Zero throttle when disarming for safety
    _throttle = 0.0;
    
    debugPrint('[FlightController] DISARMED');
    
    // Send immediate disarm command
    _sendCommand();
    
    notifyListeners();
  }
  
  /// Emergency stop - immediately disarm and zero all controls
  void emergencyStop() {
    debugPrint('[FlightController] EMERGENCY STOP');
    
    _armed = false;
    _throttle = 0.0;
    _roll = 0.0;
    _pitch = 0.0;
    _yaw = 0.0;
    
    // Send immediate stop command
    final stopCommand = FlightCommand.zero();
    _udpService.sendCommand(stopCommand);
    
    notifyListeners();
  }
  
  /// Start sending commands at 50Hz (20ms interval)
  void startSending() {
    if (_isSending) {
      debugPrint('[FlightController] Already sending commands');
      return;
    }
    
    _isSending = true;
    
    _commandTimer = Timer.periodic(
      const Duration(milliseconds: AppConstants.commandSendIntervalMs),
      (timer) {
        _sendCommand();
      },
    );
    
    debugPrint('[FlightController] Started sending commands at 50Hz');
    notifyListeners();
  }
  
  /// Stop sending commands
  void stopSending() {
    if (!_isSending) {
      return;
    }
    
    _isSending = false;
    _commandTimer?.cancel();
    _commandTimer = null;
    
    debugPrint('[FlightController] Stopped sending commands');
    notifyListeners();
  }
  
  /// Send current control values as a flight command
  void _sendCommand() {
    final command = FlightCommand.fromNormalized(
      throttle: _throttle,
      roll: _roll,
      pitch: _pitch,
      yaw: _yaw,
      armDisarm: _armed,
      commandType: CommandType.flight,
    );
    
    _udpService.sendCommand(command);
    
    _commandsSent++;
    _lastCommandTime = DateTime.now();
    
    // Don't notify listeners on every command send (50Hz would be too much)
    // UI can poll commandsSent if needed for stats display
  }
  
  /// Send a one-time command (for non-flight commands like PID save)
  Future<void> sendSpecialCommand(CommandType commandType) async {
    final command = FlightCommand(
      throttle: 0,
      roll: 0,
      pitch: 0,
      yaw: 0,
      armDisarm: false,
      commandType: commandType,
    );
    
    await _udpService.sendCommand(command);
    debugPrint('[FlightController] Sent special command: $commandType');
  }
  
  /// Reset all controls to zero
  void resetControls() {
    _throttle = 0.0;
    _roll = 0.0;
    _pitch = 0.0;
    _yaw = 0.0;
    notifyListeners();
  }
  
  /// Get command send rate (commands per second)
  double getCommandRate() {
    if (!_isSending) return 0.0;
    return 1000.0 / AppConstants.commandSendIntervalMs;
  }
  
  @override
  void dispose() {
    stopSending();
    super.dispose();
  }
}
