import 'dart:io';
import 'dart:async';
import 'dart:typed_data';
import '../../core/constants/app_constants.dart';
import '../../core/constants/app_enums.dart';
import '../models/telemetry_data.dart';
import '../models/flight_command.dart';

/// UDP Network Service for Flight Controller Communication
/// 
/// Handles all UDP communication with the ESP32 flight controller.
/// Implements singleton pattern for app-wide access.
class UdpService {
  // Singleton instance
  static final UdpService _instance = UdpService._internal();
  factory UdpService() => _instance;
  UdpService._internal();

  // Socket and connection state
  RawDatagramSocket? _socket;
  bool _isConnected = false;
  
  // Stream controllers
  final StreamController<TelemetryData> _telemetryController =
      StreamController<TelemetryData>.broadcast();
  final StreamController<ConnectionStatus> _connectionController =
      StreamController<ConnectionStatus>.broadcast();
  
  // Getters
  bool get isConnected => _isConnected;
  Stream<TelemetryData> get telemetryStream => _telemetryController.stream;
  Stream<ConnectionStatus> get connectionStream => _connectionController.stream;

  /// Connect to the flight controller
  /// 
  /// Binds to local UDP port and starts listening for telemetry packets.
  /// Returns true if connection successful, false otherwise.
  Future<bool> connect() async {
    try {
      // Bind to local UDP port
      _socket = await RawDatagramSocket.bind(
        InternetAddress.anyIPv4,
        AppConstants.localUdpPort,
      );
      
      // Set up data listener
      _socket!.listen(_handleDatagramEvent, onError: _handleError);
      
      _isConnected = true;
      _connectionController.add(ConnectionStatus.connected);
      
      print('[UdpService] Connected on port ${AppConstants.localUdpPort}');
      return true;
      
    } catch (e) {
      print('[UdpService] Connection failed: $e');
      _isConnected = false;
      _connectionController.add(ConnectionStatus.error);
      return false;
    }
  }

  /// Handle incoming datagram events
  void _handleDatagramEvent(RawSocketEvent event) {
    if (event == RawSocketEvent.read) {
      final datagram = _socket?.receive();
      
      if (datagram != null) {
        _processTelemetryPacket(datagram.data);
      }
    }
  }

  /// Process incoming telemetry packet
  void _processTelemetryPacket(Uint8List data) {
    try {
      if (data.length >= AppConstants.telemetryPacketSize) {
        final telemetry = TelemetryData.fromBytes(data);
        _telemetryController.add(telemetry);
        
        // Update connection status
        if (!_isConnected) {
          _isConnected = true;
          _connectionController.add(ConnectionStatus.connected);
        }
      } else {
        print('[UdpService] Invalid telemetry packet size: ${data.length}');
      }
    } catch (e) {
      print('[UdpService] Error parsing telemetry: $e');
    }
  }

  /// Handle socket errors
  void _handleError(dynamic error) {
    print('[UdpService] Socket error: $error');
    _isConnected = false;
    _connectionController.add(ConnectionStatus.error);
  }

  /// Send flight command to the flight controller
  /// 
  /// Transmits the command via UDP to the configured flight controller IP and port.
  void sendCommand(FlightCommand command) {
    if (_socket == null) {
      print('[UdpService] Cannot send command: socket not initialized');
      return;
    }

    try {
      final bytes = command.toBytes();
      _socket!.send(
        bytes,
        InternetAddress(AppConstants.flightControllerIp),
        AppConstants.flightControllerPort,
      );
    } catch (e) {
      print('[UdpService] Error sending command: $e');
    }
  }

  /// Disconnect from the flight controller
  void disconnect() {
    _socket?.close();
    _socket = null;
    _isConnected = false;
    _connectionController.add(ConnectionStatus.disconnected);
    print('[UdpService] Disconnected');
  }

  /// Dispose of the service
  /// 
  /// Closes all streams and sockets. Call when the app is terminating.
  void dispose() {
    disconnect();
    _telemetryController.close();
    _connectionController.close();
  }
}
