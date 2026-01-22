import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../../core/constants/app_enums.dart';
import '../../providers/telemetry_provider.dart';

/// Widget displaying real-time telemetry data from the flight controller
class TelemetryPanel extends StatelessWidget {
  const TelemetryPanel({Key? key}) : super(key: key);

  @override
  Widget build(BuildContext context) {
    return Consumer<TelemetryProvider>(
      builder: (context, telemetry, child) {
        if (!telemetry.isReceivingData) {
          return _buildNoDataView();
        }

        return Container(
          padding: const EdgeInsets.all(12.0),
          decoration: BoxDecoration(
            color: AppColors.backgroundDark,
            borderRadius: BorderRadius.circular(8.0),
            border: Border.all(
              color: AppColors.primary.withOpacity(0.3),
              width: 1.0,
            ),
          ),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.stretch,
            children: [
              // Header row
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [
                  Text('TELEMETRY', style: AppTextStyles.heading2),
                  _buildDataQualityIndicator(telemetry.dataQuality),
                ],
              ),
              const SizedBox(height: 12),
              
              // Orientation section
              _buildSectionTitle('Orientation'),
              const SizedBox(height: 6),
              Row(
                children: [
                  Expanded(child: _buildValueCard('Roll', telemetry.roll, '°')),
                  const SizedBox(width: 8),
                  Expanded(child: _buildValueCard('Pitch', telemetry.pitch, '°')),
                  const SizedBox(width: 8),
                  Expanded(child: _buildValueCard('Yaw', telemetry.yaw, '°')),
                ],
              ),
              const SizedBox(height: 12),
              
              // Rates section
              _buildSectionTitle('Angular Rates'),
              const SizedBox(height: 6),
              Row(
                children: [
                  Expanded(child: _buildValueCard('Roll', telemetry.rollRate, '°/s', decimals: 0)),
                  const SizedBox(width: 8),
                  Expanded(child: _buildValueCard('Pitch', telemetry.pitchRate, '°/s', decimals: 0)),
                  const SizedBox(width: 8),
                  Expanded(child: _buildValueCard('Yaw', telemetry.yawRate, '°/s', decimals: 0)),
                ],
              ),
              const SizedBox(height: 12),
              
              // Motors section
              _buildSectionTitle('Motors'),
              const SizedBox(height: 6),
              Row(
                children: [
                  Expanded(child: _buildMotorBar('M1', telemetry.motor1)),
                  const SizedBox(width: 8),
                  Expanded(child: _buildMotorBar('M2', telemetry.motor2)),
                  const SizedBox(width: 8),
                  Expanded(child: _buildMotorBar('M3', telemetry.motor3)),
                  const SizedBox(width: 8),
                  Expanded(child: _buildMotorBar('M4', telemetry.motor4)),
                ],
              ),
              const SizedBox(height: 12),
              
              // Status row
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [
                  _buildStatusChip(
                    telemetry.armed ? 'ARMED' : 'DISARMED',
                    telemetry.armed ? AppColors.danger : AppColors.success,
                  ),
                  _buildBatteryIndicator(telemetry.batteryPercent, telemetry.batteryStatus),
                ],
              ),
              const SizedBox(height: 8),
              
              // System info row
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [
                  _buildInfoText('Uptime: ${telemetry.uptime}'),
                  _buildLoopTimeIndicator(telemetry.loopTimeUs, telemetry.loopMargin),
                ],
              ),
            ],
          ),
        );
      },
    );
  }

  Widget _buildNoDataView() {
    return Container(
      padding: const EdgeInsets.all(24.0),
      decoration: BoxDecoration(
        color: AppColors.backgroundDark,
        borderRadius: BorderRadius.circular(8.0),
        border: Border.all(color: AppColors.textSecondary.withOpacity(0.3)),
      ),
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(Icons.signal_cellular_off, size: 48, color: AppColors.textSecondary),
          const SizedBox(height: 12),
          Text('No telemetry data', style: AppTextStyles.body1),
          Text('Waiting for connection...', style: AppTextStyles.body2),
        ],
      ),
    );
  }

  Widget _buildSectionTitle(String title) {
    return Text(
      title.toUpperCase(),
      style: AppTextStyles.heading3.copyWith(color: AppColors.textSecondary),
    );
  }

  Widget _buildValueCard(String label, double value, String unit, {int decimals = 1}) {
    return Container(
      padding: const EdgeInsets.symmetric(vertical: 8, horizontal: 6),
      decoration: BoxDecoration(
        color: AppColors.background,
        borderRadius: BorderRadius.circular(6),
      ),
      child: Column(
        children: [
          Text(label, style: AppTextStyles.body2),
          const SizedBox(height: 2),
          Text(
            '${value.toStringAsFixed(decimals)}$unit',
            style: AppTextStyles.telemetryValue,
          ),
        ],
      ),
    );
  }

  Widget _buildMotorBar(String label, int value) {
    final normalized = (value / 1000.0).clamp(0.0, 1.0);
    
    return Column(
      children: [
        Text(label, style: AppTextStyles.body2),
        const SizedBox(height: 4),
        Container(
          height: 60,
          decoration: BoxDecoration(
            color: AppColors.background,
            borderRadius: BorderRadius.circular(4),
          ),
          child: Stack(
            alignment: Alignment.bottomCenter,
            children: [
              // Background
              Container(
                decoration: BoxDecoration(
                  color: AppColors.background,
                  borderRadius: BorderRadius.circular(4),
                ),
              ),
              // Fill
              FractionallySizedBox(
                heightFactor: normalized,
                child: Container(
                  decoration: BoxDecoration(
                    color: _getMotorColor(normalized),
                    borderRadius: BorderRadius.circular(4),
                  ),
                ),
              ),
              // Value text
              Center(
                child: Text(
                  value.toString(),
                  style: AppTextStyles.telemetryValue.copyWith(fontSize: 10),
                ),
              ),
            ],
          ),
        ),
      ],
    );
  }

  Color _getMotorColor(double normalized) {
    if (normalized < 0.2) return AppColors.textSecondary;
    if (normalized < 0.5) return AppColors.success;
    if (normalized < 0.8) return AppColors.warning;
    return AppColors.danger;
  }

  Widget _buildStatusChip(String text, Color color) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
      decoration: BoxDecoration(
        color: color.withOpacity(0.2),
        borderRadius: BorderRadius.circular(12),
        border: Border.all(color: color, width: 1),
      ),
      child: Text(
        text,
        style: AppTextStyles.body2.copyWith(
          color: color,
          fontWeight: FontWeight.bold,
        ),
      ),
    );
  }

  Widget _buildBatteryIndicator(int percent, String status) {
    Color color;
    switch (status) {
      case 'excellent':
        color = AppColors.success;
        break;
      case 'good':
        color = AppColors.success;
        break;
      case 'medium':
        color = AppColors.warning;
        break;
      case 'low':
        color = AppColors.warning;
        break;
      case 'critical':
        color = AppColors.danger;
        break;
      default:
        color = AppColors.textSecondary;
    }

    return Row(
      children: [
        Icon(Icons.battery_std, color: color, size: 20),
        const SizedBox(width: 4),
        Text(
          '$percent%',
          style: AppTextStyles.body1.copyWith(color: color),
        ),
      ],
    );
  }

  Widget _buildLoopTimeIndicator(int loopTimeUs, double margin) {
    Color color;
    if (margin > 40) {
      color = AppColors.success;
    } else if (margin > 20) {
      color = AppColors.success.withOpacity(0.7);
    } else if (margin > 0) {
      color = AppColors.warning;
    } else {
      color = AppColors.danger;
    }

    return Row(
      children: [
        Icon(Icons.speed, color: color, size: 16),
        const SizedBox(width: 4),
        Text(
          'Loop: ${loopTimeUs}µs',
          style: AppTextStyles.body2.copyWith(color: color),
        ),
      ],
    );
  }

  Widget _buildDataQualityIndicator(double quality) {
    Color color;
    IconData icon;
    
    if (quality >= 0.8) {
      color = AppColors.success;
      icon = Icons.signal_cellular_4_bar;
    } else if (quality >= 0.5) {
      color = AppColors.warning;
      icon = Icons.signal_cellular_alt_2_bar;
    } else if (quality > 0.0) {
      color = AppColors.danger;
      icon = Icons.signal_cellular_alt_1_bar;
    } else {
      color = AppColors.textSecondary;
      icon = Icons.signal_cellular_off;
    }

    return Icon(icon, color: color, size: 20);
  }

  Widget _buildInfoText(String text) {
    return Text(
      text,
      style: AppTextStyles.body2.copyWith(color: AppColors.textSecondary),
    );
  }
}
