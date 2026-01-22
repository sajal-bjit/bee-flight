import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../../core/constants/app_enums.dart';
import '../../providers/flight_controller_provider.dart';

/// Widget containing ARM/DISARM and EMERGENCY STOP buttons
class ControlButtons extends StatelessWidget {
  const ControlButtons({Key? key}) : super(key: key);

  @override
  Widget build(BuildContext context) {
    return Consumer<FlightControllerProvider>(
      builder: (context, controller, child) {
        return Container(
          padding: const EdgeInsets.all(16.0),
          child: Row(
            mainAxisAlignment: MainAxisAlignment.spaceEvenly,
            children: [
              // ARM/DISARM Button
              Expanded(
                child: _buildArmButton(context, controller),
              ),
              const SizedBox(width: 16),
              
              // EMERGENCY STOP Button
              Expanded(
                child: _buildEmergencyStopButton(context, controller),
              ),
            ],
          ),
        );
      },
    );
  }

  Widget _buildArmButton(BuildContext context, FlightControllerProvider controller) {
    final isArmed = controller.armed;
    
    return ElevatedButton(
      onPressed: () {
        _showArmConfirmation(context, controller);
      },
      style: ElevatedButton.styleFrom(
        backgroundColor: isArmed ? AppColors.danger : AppColors.success,
        foregroundColor: Colors.white,
        padding: const EdgeInsets.symmetric(vertical: 20),
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(12),
        ),
        elevation: 4,
      ),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          Icon(
            isArmed ? Icons.lock_open : Icons.lock,
            size: 32,
          ),
          const SizedBox(height: 8),
          Text(
            isArmed ? 'DISARM' : 'ARM',
            style: const TextStyle(
              fontSize: 18,
              fontWeight: FontWeight.bold,
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildEmergencyStopButton(BuildContext context, FlightControllerProvider controller) {
    return ElevatedButton(
      onPressed: () {
        _showEmergencyStopConfirmation(context, controller);
      },
      style: ElevatedButton.styleFrom(
        backgroundColor: AppColors.danger,
        foregroundColor: Colors.white,
        padding: const EdgeInsets.symmetric(vertical: 20),
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(12),
        ),
        elevation: 8,
        shadowColor: AppColors.danger.withOpacity(0.5),
      ),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: const [
          Icon(
            Icons.stop_circle,
            size: 32,
          ),
          SizedBox(height: 8),
          Text(
            'EMERGENCY\nSTOP',
            textAlign: TextAlign.center,
            style: TextStyle(
              fontSize: 16,
              fontWeight: FontWeight.bold,
            ),
          ),
        ],
      ),
    );
  }

  void _showArmConfirmation(BuildContext context, FlightControllerProvider controller) {
    final isArmed = controller.armed;
    
    if (isArmed) {
      // Disarming - no confirmation needed
      controller.disarm();
      return;
    }
    
    // Arming - show confirmation
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        backgroundColor: AppColors.backgroundDark,
        title: Row(
          children: const [
            Icon(Icons.warning, color: AppColors.warning),
            SizedBox(width: 8),
            Text('ARM Flight Controller?'),
          ],
        ),
        content: Column(
          mainAxisSize: MainAxisSize.min,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Text(
              'Safety Checklist:',
              style: AppTextStyles.heading3,
            ),
            const SizedBox(height: 8),
            _buildChecklistItem('Throttle is at zero'),
            _buildChecklistItem('Propellers are clear'),
            _buildChecklistItem('Area is safe for flight'),
            _buildChecklistItem('Telemetry is receiving data'),
            const SizedBox(height: 16),
            Text(
              'Motors will be enabled after arming.',
              style: AppTextStyles.body2.copyWith(color: AppColors.danger),
            ),
          ],
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.of(context).pop(),
            child: const Text('CANCEL'),
          ),
          ElevatedButton(
            onPressed: () {
              controller.arm();
              Navigator.of(context).pop();
              _showArmedSnackbar(context);
            },
            style: ElevatedButton.styleFrom(
              backgroundColor: AppColors.success,
            ),
            child: const Text('ARM'),
          ),
        ],
      ),
    );
  }

  void _showEmergencyStopConfirmation(BuildContext context, FlightControllerProvider controller) {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        backgroundColor: AppColors.backgroundDark,
        title: Row(
          children: const [
            Icon(Icons.stop_circle, color: AppColors.danger),
            SizedBox(width: 8),
            Text('Emergency Stop?'),
          ],
        ),
        content: Text(
          'This will immediately:\n'
          '• Cut all motors\n'
          '• Disarm the flight controller\n'
          '• Reset all control inputs',
          style: AppTextStyles.body1,
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.of(context).pop(),
            child: const Text('CANCEL'),
          ),
          ElevatedButton(
            onPressed: () {
              controller.emergencyStop();
              Navigator.of(context).pop();
              _showEmergencyStopSnackbar(context);
            },
            style: ElevatedButton.styleFrom(
              backgroundColor: AppColors.danger,
            ),
            child: const Text('EMERGENCY STOP'),
          ),
        ],
      ),
    );
  }

  Widget _buildChecklistItem(String text) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 4),
      child: Row(
        children: [
          const Icon(Icons.check_circle_outline, size: 16, color: AppColors.success),
          const SizedBox(width: 8),
          Text(text, style: AppTextStyles.body2),
        ],
      ),
    );
  }

  void _showArmedSnackbar(BuildContext context) {
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(
        content: Row(
          children: const [
            Icon(Icons.warning, color: Colors.white),
            SizedBox(width: 8),
            Text('FLIGHT CONTROLLER ARMED - Motors enabled'),
          ],
        ),
        backgroundColor: AppColors.danger,
        duration: const Duration(seconds: 3),
      ),
    );
  }

  void _showEmergencyStopSnackbar(BuildContext context) {
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(
        content: Row(
          children: const [
            Icon(Icons.stop_circle, color: Colors.white),
            SizedBox(width: 8),
            Text('EMERGENCY STOP ACTIVATED'),
          ],
        ),
        backgroundColor: AppColors.danger,
        duration: const Duration(seconds: 3),
      ),
    );
  }
}
