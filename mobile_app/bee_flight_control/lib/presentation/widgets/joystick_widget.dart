import 'dart:math';
import 'package:flutter/material.dart';
import '../../core/constants/app_enums.dart';

/// Custom joystick widget for flight control input
/// 
/// Returns normalized values:
/// - x: -1.0 (left) to +1.0 (right)
/// - y: -1.0 (down) to +1.0 (up)
class JoystickWidget extends StatefulWidget {
  final String label;
  final Function(double x, double y) onChanged;
  final bool springBack;
  final double deadzone;
  final double size;

  const JoystickWidget({
    Key? key,
    required this.label,
    required this.onChanged,
    this.springBack = true,
    this.deadzone = 0.1,
    this.size = 200.0,
  }) : super(key: key);

  @override
  State<JoystickWidget> createState() => _JoystickWidgetState();
}

class _JoystickWidgetState extends State<JoystickWidget> {
  double _x = 0.0; // -1.0 to 1.0
  double _y = 0.0; // -1.0 to 1.0

  @override
  Widget build(BuildContext context) {
    return Column(
      children: [
        Text(
          widget.label,
          style: AppTextStyles.heading3,
        ),
        const SizedBox(height: 8),
        GestureDetector(
          onPanStart: _handlePanStart,
          onPanUpdate: _handlePanUpdate,
          onPanEnd: _handlePanEnd,
          child: Container(
            width: widget.size,
            height: widget.size,
            decoration: BoxDecoration(
              color: AppColors.backgroundDark,
              shape: BoxShape.circle,
              border: Border.all(
                color: AppColors.primary.withOpacity(0.5),
                width: 2,
              ),
            ),
            child: Stack(
              alignment: Alignment.center,
              children: [
                // Deadzone circle
                Container(
                  width: widget.size * widget.deadzone * 2,
                  height: widget.size * widget.deadzone * 2,
                  decoration: BoxDecoration(
                    color: AppColors.textSecondary.withOpacity(0.1),
                    shape: BoxShape.circle,
                  ),
                ),
                
                // Crosshair
                _buildCrosshair(),
                
                // Joystick knob
                Transform.translate(
                  offset: Offset(
                    _x * (widget.size / 2 - 20),
                    -_y * (widget.size / 2 - 20), // Invert Y for screen coordinates
                  ),
                  child: Container(
                    width: 40,
                    height: 40,
                    decoration: BoxDecoration(
                      color: AppColors.primary,
                      shape: BoxShape.circle,
                      boxShadow: [
                        BoxShadow(
                          color: AppColors.primary.withOpacity(0.5),
                          blurRadius: 8,
                          spreadRadius: 2,
                        ),
                      ],
                    ),
                  ),
                ),
                
                // Value display
                Positioned(
                  bottom: 8,
                  child: Container(
                    padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                    decoration: BoxDecoration(
                      color: AppColors.background.withOpacity(0.8),
                      borderRadius: BorderRadius.circular(4),
                    ),
                    child: Text(
                      'X: ${_x.toStringAsFixed(2)} Y: ${_y.toStringAsFixed(2)}',
                      style: AppTextStyles.body2,
                    ),
                  ),
                ),
              ],
            ),
          ),
        ),
      ],
    );
  }

  Widget _buildCrosshair() {
    return Stack(
      alignment: Alignment.center,
      children: [
        // Horizontal line
        Container(
          width: widget.size * 0.6,
          height: 1,
          color: AppColors.textSecondary.withOpacity(0.3),
        ),
        // Vertical line
        Container(
          width: 1,
          height: widget.size * 0.6,
          color: AppColors.textSecondary.withOpacity(0.3),
        ),
      ],
    );
  }

  void _handlePanStart(DragStartDetails details) {
    _updatePosition(details.localPosition);
  }

  void _handlePanUpdate(DragUpdateDetails details) {
    _updatePosition(details.localPosition);
  }

  void _handlePanEnd(DragEndDetails details) {
    if (widget.springBack) {
      setState(() {
        _x = 0.0;
        _y = 0.0;
      });
      widget.onChanged(0.0, 0.0);
    }
  }

  void _updatePosition(Offset localPosition) {
    final center = widget.size / 2;
    final radius = widget.size / 2;

    // Calculate relative position from center
    double dx = (localPosition.dx - center) / radius;
    double dy = -(localPosition.dy - center) / radius; // Invert Y

    // Clamp to circular boundary
    final distance = sqrt(dx * dx + dy * dy);
    if (distance > 1.0) {
      dx /= distance;
      dy /= distance;
    }

    // Apply deadzone
    double finalX = dx.abs() < widget.deadzone ? 0.0 : dx;
    double finalY = dy.abs() < widget.deadzone ? 0.0 : dy;

    setState(() {
      _x = finalX;
      _y = finalY;
    });

    widget.onChanged(_x, _y);
  }
}

/// Specialized joystick for throttle/yaw control
/// Throttle: vertical only (0.0 to 1.0, no spring back)
/// Yaw: horizontal only (-1.0 to 1.0, spring back)
class ThrottleYawJoystick extends StatefulWidget {
  final Function(double throttle, double yaw) onChanged;
  final double size;

  const ThrottleYawJoystick({
    Key? key,
    required this.onChanged,
    this.size = 200.0,
  }) : super(key: key);

  @override
  State<ThrottleYawJoystick> createState() => _ThrottleYawJoystickState();
}

class _ThrottleYawJoystickState extends State<ThrottleYawJoystick> {
  double _throttle = 0.0; // 0.0 to 1.0
  double _yaw = 0.0; // -1.0 to 1.0

  @override
  Widget build(BuildContext context) {
    return Column(
      children: [
        Text('THROTTLE / YAW', style: AppTextStyles.heading3),
        const SizedBox(height: 8),
        GestureDetector(
          onPanStart: _handlePanStart,
          onPanUpdate: _handlePanUpdate,
          onPanEnd: _handlePanEnd,
          child: Container(
            width: widget.size,
            height: widget.size,
            decoration: BoxDecoration(
              color: AppColors.backgroundDark,
              shape: BoxShape.circle,
              border: Border.all(
                color: AppColors.primary.withOpacity(0.5),
                width: 2,
              ),
            ),
            child: Stack(
              alignment: Alignment.center,
              children: [
                _buildCrosshair(),
                Transform.translate(
                  offset: Offset(
                    _yaw * (widget.size / 2 - 20),
                    -_throttle * (widget.size / 2 - 20) + (widget.size / 2 - 20),
                  ),
                  child: Container(
                    width: 40,
                    height: 40,
                    decoration: BoxDecoration(
                      color: AppColors.primary,
                      shape: BoxShape.circle,
                      boxShadow: [
                        BoxShadow(
                          color: AppColors.primary.withOpacity(0.5),
                          blurRadius: 8,
                          spreadRadius: 2,
                        ),
                      ],
                    ),
                  ),
                ),
                Positioned(
                  bottom: 8,
                  child: Container(
                    padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                    decoration: BoxDecoration(
                      color: AppColors.background.withOpacity(0.8),
                      borderRadius: BorderRadius.circular(4),
                    ),
                    child: Text(
                      'T: ${(_throttle * 100).toStringAsFixed(0)}% Y: ${_yaw.toStringAsFixed(2)}',
                      style: AppTextStyles.body2,
                    ),
                  ),
                ),
              ],
            ),
          ),
        ),
      ],
    );
  }

  Widget _buildCrosshair() {
    return Stack(
      alignment: Alignment.center,
      children: [
        Container(
          width: widget.size * 0.6,
          height: 1,
          color: AppColors.textSecondary.withOpacity(0.3),
        ),
        Container(
          width: 1,
          height: widget.size * 0.6,
          color: AppColors.textSecondary.withOpacity(0.3),
        ),
      ],
    );
  }

  void _handlePanStart(DragStartDetails details) {
    _updatePosition(details.localPosition);
  }

  void _handlePanUpdate(DragUpdateDetails details) {
    _updatePosition(details.localPosition);
  }

  void _handlePanEnd(DragEndDetails details) {
    // Yaw springs back to center, throttle stays
    setState(() {
      _yaw = 0.0;
    });
    widget.onChanged(_throttle, 0.0);
  }

  void _updatePosition(Offset localPosition) {
    final center = widget.size / 2;
    final radius = widget.size / 2;

    double dx = (localPosition.dx - center) / radius;
    double dy = -(localPosition.dy - center) / radius;

    // Clamp to circular boundary
    final distance = sqrt(dx * dx + dy * dy);
    if (distance > 1.0) {
      dx /= distance;
      dy /= distance;
    }

    // Throttle: 0.0 (bottom) to 1.0 (top)
    // dy ranges from -1 (bottom) to +1 (top), convert to 0-1
    final throttle = ((dy + 1.0) / 2.0).clamp(0.0, 1.0);

    setState(() {
      _throttle = throttle;
      _yaw = dx.clamp(-1.0, 1.0);
    });

    widget.onChanged(_throttle, _yaw);
  }
}

/// Specialized joystick for roll/pitch control
/// Both axes spring back to center
class RollPitchJoystick extends StatelessWidget {
  final Function(double roll, double pitch) onChanged;
  final double size;

  const RollPitchJoystick({
    Key? key,
    required this.onChanged,
    this.size = 200.0,
  }) : super(key: key);

  @override
  Widget build(BuildContext context) {
    return JoystickWidget(
      label: 'ROLL / PITCH',
      size: size,
      springBack: true,
      deadzone: 0.1,
      onChanged: (x, y) {
        onChanged(x, y); // x = roll, y = pitch
      },
    );
  }
}
