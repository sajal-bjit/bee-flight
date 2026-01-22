import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../../core/constants/app_enums.dart';
import '../../providers/connection_provider.dart';
import '../../providers/flight_controller_provider.dart';
import '../widgets/status_bar.dart';
import '../widgets/telemetry_panel.dart';
import '../widgets/joystick_widget.dart';
import '../widgets/control_buttons.dart';

/// Main flight control screen
class FlightControlScreen extends StatefulWidget {
  const FlightControlScreen({Key? key}) : super(key: key);

  @override
  State<FlightControlScreen> createState() => _FlightControlScreenState();
}

class _FlightControlScreenState extends State<FlightControlScreen> {
  @override
  void initState() {
    super.initState();
    
    // Auto-connect on startup
    WidgetsBinding.instance.addPostFrameCallback((_) {
      final connectionProvider = context.read<ConnectionProvider>();
      connectionProvider.connect();
      
      // Start sending commands when connected
      final flightController = context.read<FlightControllerProvider>();
      flightController.startSending();
    });
  }

  @override
  void dispose() {
    // Stop sending commands when leaving screen
    final flightController = context.read<FlightControllerProvider>();
    flightController.stopSending();
    
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: AppColors.background,
      body: Column(
        children: [
          // Status bar at top
          const StatusBar(),
          
          // Main content area
          Expanded(
            child: SingleChildScrollView(
              child: Padding(
                padding: const EdgeInsets.all(16.0),
                child: Column(
                  children: [
                    // Telemetry panel
                    const TelemetryPanel(),
                    
                    const SizedBox(height: 24),
                    
                    // Joysticks section
                    _buildJoysticksSection(),
                    
                    const SizedBox(height: 24),
                    
                    // Control buttons
                    const ControlButtons(),
                  ],
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildJoysticksSection() {
    return Consumer<FlightControllerProvider>(
      builder: (context, controller, child) {
        // Determine layout based on screen orientation
        return LayoutBuilder(
          builder: (context, constraints) {
            final isLandscape = constraints.maxWidth > constraints.maxHeight;
            
            if (isLandscape) {
              // Landscape: Side-by-side layout
              return Row(
                mainAxisAlignment: MainAxisAlignment.spaceEvenly,
                crossAxisAlignment: CrossAxisAlignment.center,
                children: [
                  // Left stick: Throttle/Yaw
                  Flexible(
                    child: ThrottleYawJoystick(
                      size: _calculateJoystickSize(constraints, isLandscape),
                      onChanged: (throttle, yaw) {
                        controller.updateControls(
                          throttle: throttle,
                          yaw: yaw,
                        );
                      },
                    ),
                  ),
                  
                  const SizedBox(width: 32),
                  
                  // Right stick: Roll/Pitch
                  Flexible(
                    child: RollPitchJoystick(
                      size: _calculateJoystickSize(constraints, isLandscape),
                      onChanged: (roll, pitch) {
                        controller.updateControls(
                          roll: roll,
                          pitch: pitch,
                        );
                      },
                    ),
                  ),
                ],
              );
            } else {
              // Portrait: Stacked layout
              return Column(
                children: [
                  // Left stick: Throttle/Yaw
                  ThrottleYawJoystick(
                    size: _calculateJoystickSize(constraints, isLandscape),
                    onChanged: (throttle, yaw) {
                      controller.updateControls(
                        throttle: throttle,
                        yaw: yaw,
                      );
                    },
                  ),
                  
                  const SizedBox(height: 24),
                  
                  // Right stick: Roll/Pitch
                  RollPitchJoystick(
                    size: _calculateJoystickSize(constraints, isLandscape),
                    onChanged: (roll, pitch) {
                      controller.updateControls(
                        roll: roll,
                        pitch: pitch,
                      );
                    },
                  ),
                ],
              );
            }
          },
        );
      },
    );
  }

  double _calculateJoystickSize(BoxConstraints constraints, bool isLandscape) {
    if (isLandscape) {
      // In landscape, use height as reference
      return (constraints.maxHeight * 0.35).clamp(150.0, 250.0);
    } else {
      // In portrait, use width as reference
      return (constraints.maxWidth * 0.6).clamp(180.0, 280.0);
    }
  }
}
