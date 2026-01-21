import 'dart:io';
import 'dart:typed_data';
import 'dart:convert';
import 'package:flutter/material.dart';

/// UDP Network Manager for Flight Controller Communication
class FlightControllerNetwork {
  static const String fcIpAddress = '192.168.4.1';
  static const int fcPort = 8888;
  static const int localPort = 9999;
  
  RawDatagramSocket? _socket;
  bool _isConnected = false;
  Function(TelemetryData)? onTelemetryReceived;
  
  bool get isConnected => _isConnected;
  
  Future<void> connect() async {
    try {
      _socket = await RawDatagramSocket.bind(InternetAddress.anyIPv4, localPort);
      _socket!.listen(_handleData);
      _isConnected = true;
      print('UDP socket bound to port $localPort');
    } catch (e) {
      print('Failed to bind UDP socket: $e');
      _isConnected = false;
    }
  }
  
  void _handleData(RawSocketEvent event) {
    if (event == RawSocketEvent.read) {
      final datagram = _socket!.receive();
      if (datagram != null && datagram.data.length >= 26) {
        final telemetry = TelemetryData.fromBytes(datagram.data);
        onTelemetryReceived?.call(telemetry);
      }
    }
  }
  
  void sendFlightCommand(FlightCommand command) {
    if (_socket == null) return;
    
    final bytes = command.toBytes();
    _socket!.send(
      bytes,
      InternetAddress(fcIpAddress),
      fcPort,
    );
  }
  
  void dispose() {
    _socket?.close();
  }
}

/// Telemetry Data from Flight Controller
class TelemetryData {
  final double roll;
  final double pitch;
  final double yaw;
  final int motor1;
  final int motor2;
  final int motor3;
  final int motor4;
  final int batteryPercent;
  final bool armed;
  final int uptimeMs;
  
  TelemetryData({
    required this.roll,
    required this.pitch,
    required this.yaw,
    required this.motor1,
    required this.motor2,
    required this.motor3,
    required this.motor4,
    required this.batteryPercent,
    required this.armed,
    required this.uptimeMs,
  });
  
  factory TelemetryData.fromBytes(Uint8List bytes) {
    final data = ByteData.sublistView(bytes);
    
    return TelemetryData(
      roll: data.getFloat32(0, Endian.little),
      pitch: data.getFloat32(4, Endian.little),
      yaw: data.getFloat32(8, Endian.little),
      motor1: data.getInt16(12, Endian.little),
      motor2: data.getInt16(14, Endian.little),
      motor3: data.getInt16(16, Endian.little),
      motor4: data.getInt16(18, Endian.little),
      batteryPercent: data.getUint8(20),
      armed: data.getUint8(21) == 1,
      uptimeMs: data.getUint32(22, Endian.little),
    );
  }
}

/// Flight Command to send to Flight Controller
class FlightCommand {
  final int throttle;  // 0-1000
  final int roll;      // -1000 to +1000
  final int pitch;     // -1000 to +1000
  final int yaw;       // -1000 to +1000
  final bool armDisarm;
  
  FlightCommand({
    required this.throttle,
    required this.roll,
    required this.pitch,
    required this.yaw,
    required this.armDisarm,
  });
  
  Uint8List toBytes() {
    final bytes = ByteData(13);
    bytes.setInt16(0, throttle, Endian.little);
    bytes.setInt16(2, roll, Endian.little);
    bytes.setInt16(4, pitch, Endian.little);
    bytes.setInt16(6, yaw, Endian.little);
    bytes.setUint8(8, armDisarm ? 1 : 0);
    bytes.setUint32(9, DateTime.now().millisecondsSinceEpoch, Endian.little);
    return bytes.buffer.asUint8List();
  }
}
