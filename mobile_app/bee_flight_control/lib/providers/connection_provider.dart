import 'dart:async';
import 'package:flutter/foundation.dart';
import '../core/constants/app_enums.dart';
import '../data/services/udp_service.dart';

/// Provider for managing WiFi connection lifecycle and health monitoring
class ConnectionProvider extends ChangeNotifier {
  final UdpService _udpService = UdpService();
  
  ConnectionStatus _status = ConnectionStatus.disconnected;
  DateTime? _lastHeartbeat;
  Timer? _healthCheckTimer;
  StreamSubscription<ConnectionStatus>? _connectionSubscription;
  String? _errorMessage;
  
  // Getters
  ConnectionStatus get status => _status;
  bool get isConnected => _status == ConnectionStatus.connected;
  bool get isConnecting => _status == ConnectionStatus.connecting;
  bool get hasError => _status == ConnectionStatus.error;
  String? get errorMessage => _errorMessage;
  DateTime? get lastHeartbeat => _lastHeartbeat;
  
  /// Connection quality based on heartbeat freshness
  /// Returns 0.0 (dead) to 1.0 (excellent)
  double get connectionQuality {
    if (_lastHeartbeat == null || _status != ConnectionStatus.connected) {
      return 0.0;
    }
    
    final timeSinceHeartbeat = DateTime.now().difference(_lastHeartbeat!);
    if (timeSinceHeartbeat.inMilliseconds < 100) {
      return 1.0; // Excellent
    } else if (timeSinceHeartbeat.inMilliseconds < 500) {
      return 0.7; // Good
    } else if (timeSinceHeartbeat.inMilliseconds < 1000) {
      return 0.4; // Fair
    } else if (timeSinceHeartbeat.inMilliseconds < 2000) {
      return 0.2; // Poor
    } else {
      return 0.0; // Dead
    }
  }
  
  /// Time since last received data
  String get timeSinceLastData {
    if (_lastHeartbeat == null) return 'Never';
    
    final diff = DateTime.now().difference(_lastHeartbeat!);
    if (diff.inSeconds < 1) {
      return '${diff.inMilliseconds}ms ago';
    } else if (diff.inSeconds < 60) {
      return '${diff.inSeconds}s ago';
    } else {
      return '${diff.inMinutes}m ago';
    }
  }
  
  ConnectionProvider() {
    _init();
  }
  
  void _init() {
    // Listen to connection status changes from UDP service
    _connectionSubscription = _udpService.connectionStream.listen(
      (newStatus) {
        _updateStatus(newStatus);
      },
      onError: (error) {
        _updateStatus(ConnectionStatus.error);
        _errorMessage = error.toString();
        notifyListeners();
      },
    );
  }
  
  /// Connect to the ESP32 flight controller
  Future<void> connect() async {
    if (_status == ConnectionStatus.connecting) {
      debugPrint('[ConnectionProvider] Already connecting, ignoring request');
      return;
    }
    
    _updateStatus(ConnectionStatus.connecting);
    _errorMessage = null;
    
    try {
      await _udpService.connect();
      _updateStatus(ConnectionStatus.connected);
      _startHealthCheck();
      debugPrint('[ConnectionProvider] Connected successfully');
    } catch (e) {
      _updateStatus(ConnectionStatus.error);
      _errorMessage = 'Connection failed: $e';
      debugPrint('[ConnectionProvider] Connection failed: $e');
      notifyListeners();
    }
  }
  
  /// Disconnect from the flight controller
  Future<void> disconnect() async {
    _stopHealthCheck();
    
    try {
      await _udpService.disconnect();
      _updateStatus(ConnectionStatus.disconnected);
      _lastHeartbeat = null;
      _errorMessage = null;
      debugPrint('[ConnectionProvider] Disconnected');
    } catch (e) {
      debugPrint('[ConnectionProvider] Error during disconnect: $e');
    }
  }
  
  /// Update the heartbeat timestamp (called when telemetry is received)
  void updateHeartbeat() {
    _lastHeartbeat = DateTime.now();
    
    // If we were in error state but received data, recover
    if (_status == ConnectionStatus.error) {
      _updateStatus(ConnectionStatus.connected);
      _errorMessage = null;
    }
    
    notifyListeners();
  }
  
  /// Start periodic connection health checks
  void _startHealthCheck() {
    _stopHealthCheck(); // Stop existing timer if any
    
    _healthCheckTimer = Timer.periodic(
      const Duration(milliseconds: 500),
      (timer) {
        _checkConnectionHealth();
      },
    );
  }
  
  /// Stop health check timer
  void _stopHealthCheck() {
    _healthCheckTimer?.cancel();
    _healthCheckTimer = null;
  }
  
  /// Check connection health based on heartbeat freshness
  void _checkConnectionHealth() {
    if (_status != ConnectionStatus.connected) return;
    
    if (_lastHeartbeat == null) {
      // No data received yet, but we're "connected"
      final now = DateTime.now();
      if (_status == ConnectionStatus.connected) {
        // Give it 2 seconds before marking as error
        // This is just a safety check since we should get telemetry immediately
      }
      return;
    }
    
    final timeSinceHeartbeat = DateTime.now().difference(_lastHeartbeat!);
    
    // If no data for 2 seconds, mark as error
    if (timeSinceHeartbeat.inMilliseconds > 2000) {
      _updateStatus(ConnectionStatus.error);
      _errorMessage = 'No telemetry data for ${timeSinceHeartbeat.inSeconds}s';
      notifyListeners();
    }
  }
  
  /// Update connection status
  void _updateStatus(ConnectionStatus newStatus) {
    if (_status != newStatus) {
      _status = newStatus;
      debugPrint('[ConnectionProvider] Status changed to: $newStatus');
      notifyListeners();
    }
  }
  
  @override
  void dispose() {
    _stopHealthCheck();
    _connectionSubscription?.cancel();
    _udpService.dispose();
    super.dispose();
  }
}
