import 'dart:async';
import 'package:flutter/foundation.dart';
import '../data/models/telemetry_data.dart';
import '../data/services/udp_service.dart';
import 'connection_provider.dart';

/// Provider for managing telemetry data from the flight controller
class TelemetryProvider extends ChangeNotifier {
  final UdpService _udpService = UdpService();
  final ConnectionProvider _connectionProvider;
  
  TelemetryData? _currentTelemetry;
  StreamSubscription<TelemetryData>? _telemetrySubscription;
  
  // Statistics
  int _packetCount = 0;
  DateTime? _firstPacketTime;
  DateTime? _lastPacketTime;
  Timer? _statsTimer;
  double _currentPacketRate = 0.0;
  int _packetsInLastSecond = 0;
  
  // Getters
  TelemetryData? get currentTelemetry => _currentTelemetry;
  bool get isReceivingData => _currentTelemetry != null;
  DateTime? get lastUpdateTime => _currentTelemetry?.receivedAt;
  int get totalPackets => _packetCount;
  double get packetRate => _currentPacketRate;
  
  /// Connection quality indicator (based on packet rate)
  /// Expected: 10Hz nominal, so 8-12Hz is good
  double get dataQuality {
    if (!isReceivingData) return 0.0;
    
    if (_currentPacketRate >= 8.0 && _currentPacketRate <= 12.0) {
      return 1.0; // Excellent
    } else if (_currentPacketRate >= 5.0 && _currentPacketRate < 8.0) {
      return 0.7; // Good
    } else if (_currentPacketRate >= 2.0 && _currentPacketRate < 5.0) {
      return 0.4; // Fair
    } else if (_currentPacketRate > 0.0) {
      return 0.2; // Poor
    } else {
      return 0.0; // No data
    }
  }
  
  // Individual telemetry getters for easy UI access
  double get roll => _currentTelemetry?.roll ?? 0.0;
  double get pitch => _currentTelemetry?.pitch ?? 0.0;
  double get yaw => _currentTelemetry?.yaw ?? 0.0;
  double get rollRate => _currentTelemetry?.rollRate ?? 0.0;
  double get pitchRate => _currentTelemetry?.pitchRate ?? 0.0;
  double get yawRate => _currentTelemetry?.yawRate ?? 0.0;
  int get motor1 => _currentTelemetry?.motor1 ?? 0;
  int get motor2 => _currentTelemetry?.motor2 ?? 0;
  int get motor3 => _currentTelemetry?.motor3 ?? 0;
  int get motor4 => _currentTelemetry?.motor4 ?? 0;
  int get batteryPercent => _currentTelemetry?.batteryPercent ?? 0;
  bool get armed => _currentTelemetry?.armed ?? false;
  String get uptime => _currentTelemetry?.uptimeFormatted ?? '00:00:00';
  int get loopTimeUs => _currentTelemetry?.loopTimeUs ?? 0;
  double get loopMargin => _currentTelemetry?.loopMargin ?? 0.0;
  
  /// Battery status indicator
  /// Returns: 'critical', 'low', 'medium', 'good', 'excellent'
  String get batteryStatus {
    if (batteryPercent >= 80) return 'excellent';
    if (batteryPercent >= 60) return 'good';
    if (batteryPercent >= 40) return 'medium';
    if (batteryPercent >= 20) return 'low';
    return 'critical';
  }
  
  /// Control loop health indicator
  /// Returns: 'excellent', 'good', 'warning', 'critical'
  String get loopHealth {
    if (loopMargin > 40.0) return 'excellent';
    if (loopMargin > 20.0) return 'good';
    if (loopMargin > 0.0) return 'warning';
    return 'critical';
  }
  
  TelemetryProvider(this._connectionProvider) {
    _init();
  }
  
  void _init() {
    // Listen to telemetry stream from UDP service
    _telemetrySubscription = _udpService.telemetryStream.listen(
      (telemetryData) {
        _handleTelemetryData(telemetryData);
      },
      onError: (error) {
        debugPrint('[TelemetryProvider] Stream error: $error');
      },
    );
    
    // Start statistics calculation timer (every 1 second)
    _statsTimer = Timer.periodic(
      const Duration(seconds: 1),
      (timer) {
        _updateStatistics();
      },
    );
  }
  
  /// Handle incoming telemetry data
  void _handleTelemetryData(TelemetryData data) {
    _currentTelemetry = data;
    _packetCount++;
    _packetsInLastSecond++;
    
    // Track timing
    final now = DateTime.now();
    _firstPacketTime ??= now;
    _lastPacketTime = now;
    
    // Update connection provider heartbeat
    _connectionProvider.updateHeartbeat();
    
    notifyListeners();
  }
  
  /// Update packet rate statistics
  void _updateStatistics() {
    _currentPacketRate = _packetsInLastSecond.toDouble();
    _packetsInLastSecond = 0;
    
    // Only notify if someone is listening
    if (hasListeners) {
      notifyListeners();
    }
  }
  
  /// Reset all telemetry data and statistics
  void reset() {
    _currentTelemetry = null;
    _packetCount = 0;
    _packetsInLastSecond = 0;
    _currentPacketRate = 0.0;
    _firstPacketTime = null;
    _lastPacketTime = null;
    notifyListeners();
  }
  
  /// Get average packet rate since first packet
  double getAveragePacketRate() {
    if (_firstPacketTime == null || _lastPacketTime == null) return 0.0;
    
    final duration = _lastPacketTime!.difference(_firstPacketTime!);
    if (duration.inSeconds == 0) return 0.0;
    
    return _packetCount / duration.inSeconds;
  }
  
  /// Get formatted statistics string for display
  String getStatsString() {
    return 'Packets: $_packetCount | '
           'Rate: ${_currentPacketRate.toStringAsFixed(1)} Hz | '
           'Avg: ${getAveragePacketRate().toStringAsFixed(1)} Hz';
  }
  
  @override
  void dispose() {
    _telemetrySubscription?.cancel();
    _statsTimer?.cancel();
    super.dispose();
  }
}
