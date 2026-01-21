import 'package:flutter/material.dart';
import 'dart:async';
import 'network.dart';

void main() {
  runApp(const BeeFlightControlApp());
}

class BeeFlightControlApp extends StatelessWidget {
  const BeeFlightControlApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Bee Flight Control',
      theme: ThemeData(
        brightness: Brightness.dark,
        primarySwatch: Colors.amber,
        scaffoldBackgroundColor: const Color(0xFF1A1A1A),
      ),
      home: const FlightControlScreen(),
    );
  }
}

class FlightControlScreen extends StatefulWidget {
  const FlightControlScreen({super.key});

  @override
  State<FlightControlScreen> createState() => _FlightControlScreenState();
}

class _FlightControlScreenState extends State<FlightControlScreen> {
  final FlightControllerNetwork _network = FlightControllerNetwork();
  Timer? _sendTimer;
  
  // Flight control state
  double _throttle = 0.0;     // 0.0 to 1.0
  double _roll = 0.0;         // -1.0 to +1.0
  double _pitch = 0.0;        // -1.0 to +1.0
  double _yaw = 0.0;          // -1.0 to +1.0
  bool _armed = false;
  
  // Telemetry state
  TelemetryData? _telemetry;
  DateTime? _lastTelemetryTime;
  
  @override
  void initState() {
    super.initState();
    _connectToFlightController();
    _startSendTimer();
  }
  
  @override
  void dispose() {
    _sendTimer?.cancel();
    _network.dispose();
    super.dispose();
  }
  
  void _connectToFlightController() async {
    await _network.connect();
    _network.onTelemetryReceived = (telemetry) {
      setState(() {
        _telemetry = telemetry;
        _lastTelemetryTime = DateTime.now();
      });
    };
  }
  
  void _startSendTimer() {
    // Send commands at 50Hz (20ms intervals)
    _sendTimer = Timer.periodic(const Duration(milliseconds: 20), (timer) {
      _sendFlightCommand();
    });
  }
  
  void _sendFlightCommand() {
    final command = FlightCommand(
      throttle: (_throttle * 1000).toInt(),
      roll: (_roll * 1000).toInt(),
      pitch: (_pitch * 1000).toInt(),
      yaw: (_yaw * 1000).toInt(),
      armDisarm: _armed,
    );
    _network.sendFlightCommand(command);
  }
  
  void _toggleArm() {
    if (_armed) {
      // Disarm
      setState(() {
        _armed = false;
        _throttle = 0.0;
      });
    } else {
      // Arm
      setState(() {
        _armed = true;
      });
    }
  }
  
  void _emergencyStop() {
    setState(() {
      _armed = false;
      _throttle = 0.0;
      _roll = 0.0;
      _pitch = 0.0;
      _yaw = 0.0;
    });
  }
  
  bool get _isConnected {
    if (_lastTelemetryTime == null) return false;
    final diff = DateTime.now().difference(_lastTelemetryTime!);
    return diff.inMilliseconds < 2000;
  }
  
  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('Bee Flight Control'),
        actions: [
          Padding(
            padding: const EdgeInsets.all(16.0),
            child: Row(
              children: [
                Icon(
                  Icons.wifi,
                  color: _isConnected ? Colors.green : Colors.red,
                ),
                const SizedBox(width: 8),
                Text(
                  _isConnected ? 'CONNECTED' : 'DISCONNECTED',
                  style: TextStyle(
                    color: _isConnected ? Colors.green : Colors.red,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ],
            ),
          ),
        ],
      ),
      body: Column(
        children: [
          // Telemetry Display
          _buildTelemetryPanel(),
          
          // Flight Controls
          Expanded(
            child: Row(
              children: [
                // Left Joystick (Throttle + Yaw)
                Expanded(
                  child: _buildJoystick(
                    'Throttle/Yaw',
                    onChanged: (x, y) {
                      setState(() {
                        _yaw = x;           // X-axis = yaw
                        _throttle = (y + 1) / 2;  // Y-axis = throttle (0-1)
                      });
                    },
                  ),
                ),
                
                // Right Joystick (Roll + Pitch)
                Expanded(
                  child: _buildJoystick(
                    'Roll/Pitch',
                    onChanged: (x, y) {
                      setState(() {
                        _roll = x;   // X-axis = roll
                        _pitch = -y;  // Y-axis = pitch (inverted)
                      });
                    },
                  ),
                ),
              ],
            ),
          ),
          
          // Control Buttons
          _buildControlButtons(),
        ],
      ),
    );
  }
  
  Widget _buildTelemetryPanel() {
    return Container(
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: Colors.black.withOpacity(0.5),
        border: Border(bottom: BorderSide(color: Colors.amber.shade700)),
      ),
      child: Column(
        children: [
          // Orientation
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceEvenly,
            children: [
              _buildTelemetryItem('Roll', _telemetry?.roll ?? 0.0, '°'),
              _buildTelemetryItem('Pitch', _telemetry?.pitch ?? 0.0, '°'),
              _buildTelemetryItem('Yaw', _telemetry?.yaw ?? 0.0, '°'),
            ],
          ),
          const SizedBox(height: 12),
          
          // Motors
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceEvenly,
            children: [
              _buildMotorBar('M1', _telemetry?.motor1 ?? 0),
              _buildMotorBar('M2', _telemetry?.motor2 ?? 0),
              _buildMotorBar('M3', _telemetry?.motor3 ?? 0),
              _buildMotorBar('M4', _telemetry?.motor4 ?? 0),
            ],
          ),
          const SizedBox(height: 12),
          
          // Battery and Status
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceEvenly,
            children: [
              Row(
                children: [
                  Icon(
                    Icons.battery_full,
                    color: (_telemetry?.batteryPercent ?? 100) > 20
                        ? Colors.green
                        : Colors.red,
                  ),
                  const SizedBox(width: 8),
                  Text(
                    '${_telemetry?.batteryPercent ?? 100}%',
                    style: const TextStyle(fontSize: 16),
                  ),
                ],
              ),
              Container(
                padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
                decoration: BoxDecoration(
                  color: (_telemetry?.armed ?? false) ? Colors.red : Colors.grey,
                  borderRadius: BorderRadius.circular(12),
                ),
                child: Text(
                  (_telemetry?.armed ?? false) ? 'ARMED' : 'DISARMED',
                  style: const TextStyle(
                    fontWeight: FontWeight.bold,
                    color: Colors.white,
                  ),
                ),
              ),
            ],
          ),
        ],
      ),
    );
  }
  
  Widget _buildTelemetryItem(String label, double value, String unit) {
    return Column(
      children: [
        Text(
          label,
          style: const TextStyle(fontSize: 12, color: Colors.grey),
        ),
        Text(
          '${value.toStringAsFixed(1)}$unit',
          style: const TextStyle(fontSize: 20, fontWeight: FontWeight.bold),
        ),
      ],
    );
  }
  
  Widget _buildMotorBar(String label, int value) {
    final height = (value.abs() / 1000.0 * 50).clamp(0.0, 50.0);
    return Column(
      children: [
        Container(
          height: 50,
          width: 30,
          decoration: BoxDecoration(
            border: Border.all(color: Colors.amber),
            borderRadius: BorderRadius.circular(4),
          ),
          child: Align(
            alignment: Alignment.bottomCenter,
            child: Container(
              height: height,
              decoration: BoxDecoration(
                color: value > 0 ? Colors.green : Colors.red,
                borderRadius: BorderRadius.circular(2),
              ),
            ),
          ),
        ),
        const SizedBox(height: 4),
        Text(label, style: const TextStyle(fontSize: 10)),
        Text(value.toString(), style: const TextStyle(fontSize: 10)),
      ],
    );
  }
  
  Widget _buildJoystick(String label, {required Function(double, double) onChanged}) {
    return GestureDetector(
      onPanUpdate: (details) {
        final RenderBox box = context.findRenderObject() as RenderBox;
        final localPos = box.globalToLocal(details.globalPosition);
        final size = box.size;
        
        // Calculate normalized coordinates (-1 to +1)
        final x = ((localPos.dx / (size.width / 2)) - 1).clamp(-1.0, 1.0);
        final y = ((localPos.dy / (size.height / 2)) - 1).clamp(-1.0, 1.0);
        
        onChanged(x, -y);  // Invert Y for intuitive control
      },
      onPanEnd: (details) {
        // Return to center (except throttle)
        if (label == 'Roll/Pitch') {
          onChanged(0, 0);
        } else {
          onChanged(0, (_throttle * 2) - 1);  // Keep throttle position
        }
      },
      child: Container(
        margin: const EdgeInsets.all(16),
        decoration: BoxDecoration(
          color: Colors.black.withOpacity(0.3),
          borderRadius: BorderRadius.circular(150),
          border: Border.all(color: Colors.amber, width: 2),
        ),
        child: Center(
          child: Text(
            label,
            style: const TextStyle(
              fontSize: 16,
              fontWeight: FontWeight.bold,
              color: Colors.amber,
            ),
          ),
        ),
      ),
    );
  }
  
  Widget _buildControlButtons() {
    return Container(
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: Colors.black.withOpacity(0.5),
        border: Border(top: BorderSide(color: Colors.amber.shade700)),
      ),
      child: Row(
        mainAxisAlignment: MainAxisAlignment.spaceEvenly,
        children: [
          // ARM/DISARM Button
          ElevatedButton(
            onPressed: _toggleArm,
            style: ElevatedButton.styleFrom(
              backgroundColor: _armed ? Colors.red : Colors.green,
              padding: const EdgeInsets.symmetric(horizontal: 32, vertical: 16),
            ),
            child: Text(
              _armed ? 'DISARM' : 'ARM',
              style: const TextStyle(
                fontSize: 18,
                fontWeight: FontWeight.bold,
              ),
            ),
          ),
          
          // EMERGENCY STOP
          ElevatedButton(
            onPressed: _emergencyStop,
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.red.shade900,
              padding: const EdgeInsets.symmetric(horizontal: 32, vertical: 16),
            ),
            child: const Row(
              children: [
                Icon(Icons.warning, size: 24),
                SizedBox(width: 8),
                Text(
                  'EMERGENCY STOP',
                  style: TextStyle(
                    fontSize: 18,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }
}
