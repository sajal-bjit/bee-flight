import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../../core/constants/app_constants.dart';
import '../../core/constants/app_enums.dart';
import '../../providers/connection_provider.dart';
import '../../providers/telemetry_provider.dart';

/// Status bar widget showing connection status and telemetry rate
class StatusBar extends StatelessWidget {
  const StatusBar({Key? key}) : super(key: key);

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
      decoration: BoxDecoration(
        color: AppColors.backgroundDark,
        border: Border(
          bottom: BorderSide(
            color: AppColors.primary.withOpacity(0.3),
            width: 1,
          ),
        ),
      ),
      child: SafeArea(
        child: Row(
          children: [
            // Connection status
            Expanded(
              child: _buildConnectionStatus(),
            ),
            
            // Telemetry rate
            _buildTelemetryRate(),
            
            const SizedBox(width: 16),
            
            // Connect/Disconnect button
            _buildConnectionButton(),
          ],
        ),
      ),
    );
  }

  Widget _buildConnectionStatus() {
    return Consumer<ConnectionProvider>(
      builder: (context, connection, child) {
        final status = connection.status;
        final quality = connection.connectionQuality;
        
        Color statusColor;
        IconData statusIcon;
        String statusText;
        
        switch (status) {
          case ConnectionStatus.connected:
            statusColor = AppColors.success;
            statusIcon = Icons.wifi;
            statusText = 'Connected';
            break;
          case ConnectionStatus.connecting:
            statusColor = AppColors.warning;
            statusIcon = Icons.wifi_tethering;
            statusText = 'Connecting...';
            break;
          case ConnectionStatus.error:
            statusColor = AppColors.danger;
            statusIcon = Icons.wifi_off;
            statusText = 'Error';
            break;
          case ConnectionStatus.disconnected:
          default:
            statusColor = AppColors.textSecondary;
            statusIcon = Icons.wifi_off;
            statusText = 'Disconnected';
            break;
        }
        
        return Row(
          children: [
            Icon(statusIcon, color: statusColor, size: 20),
            const SizedBox(width: 8),
            Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              mainAxisSize: MainAxisSize.min,
              children: [
                Text(
                  statusText,
                  style: AppTextStyles.body1.copyWith(
                    color: statusColor,
                    fontWeight: FontWeight.bold,
                  ),
                ),
                if (status == ConnectionStatus.connected) ...[
                  Text(
                    '${AppConstants.esp32IpAddress}:${AppConstants.esp32Port}',
                    style: AppTextStyles.body2.copyWith(
                      color: AppColors.textSecondary,
                    ),
                  ),
                ],
                if (status == ConnectionStatus.error && connection.errorMessage != null) ...[
                  Text(
                    connection.errorMessage!,
                    style: AppTextStyles.body2.copyWith(
                      color: AppColors.danger,
                    ),
                    maxLines: 1,
                    overflow: TextOverflow.ellipsis,
                  ),
                ],
              ],
            ),
            if (status == ConnectionStatus.connected) ...[
              const SizedBox(width: 8),
              _buildConnectionQualityIndicator(quality),
            ],
          ],
        );
      },
    );
  }

  Widget _buildTelemetryRate() {
    return Consumer<TelemetryProvider>(
      builder: (context, telemetry, child) {
        if (!telemetry.isReceivingData) {
          return Row(
            children: [
              Icon(
                Icons.show_chart,
                color: AppColors.textSecondary,
                size: 16,
              ),
              const SizedBox(width: 4),
              Text(
                '-- Hz',
                style: AppTextStyles.body2.copyWith(
                  color: AppColors.textSecondary,
                ),
              ),
            ],
          );
        }
        
        final rate = telemetry.packetRate;
        Color rateColor;
        
        if (rate >= 8 && rate <= 12) {
          rateColor = AppColors.success;
        } else if (rate >= 5) {
          rateColor = AppColors.warning;
        } else {
          rateColor = AppColors.danger;
        }
        
        return Row(
          children: [
            Icon(
              Icons.show_chart,
              color: rateColor,
              size: 16,
            ),
            const SizedBox(width: 4),
            Text(
              '${rate.toStringAsFixed(1)} Hz',
              style: AppTextStyles.body2.copyWith(
                color: rateColor,
              ),
            ),
          ],
        );
      },
    );
  }

  Widget _buildConnectionButton() {
    return Consumer<ConnectionProvider>(
      builder: (context, connection, child) {
        final isConnected = connection.status == ConnectionStatus.connected;
        final isConnecting = connection.status == ConnectionStatus.connecting;
        
        return ElevatedButton(
          onPressed: isConnecting
              ? null
              : () {
                  if (isConnected) {
                    connection.disconnect();
                  } else {
                    connection.connect();
                  }
                },
          style: ElevatedButton.styleFrom(
            backgroundColor: isConnected ? AppColors.danger : AppColors.success,
            foregroundColor: Colors.white,
            padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
            minimumSize: const Size(100, 36),
          ),
          child: Text(
            isConnecting
                ? 'Connecting...'
                : isConnected
                    ? 'Disconnect'
                    : 'Connect',
            style: const TextStyle(fontSize: 12),
          ),
        );
      },
    );
  }

  Widget _buildConnectionQualityIndicator(double quality) {
    int bars = (quality * 4).round();
    
    return Row(
      children: List.generate(4, (index) {
        final isActive = index < bars;
        return Container(
          width: 4,
          height: 8 + (index * 2).toDouble(),
          margin: const EdgeInsets.symmetric(horizontal: 1),
          decoration: BoxDecoration(
            color: isActive
                ? AppColors.success
                : AppColors.textSecondary.withOpacity(0.3),
            borderRadius: BorderRadius.circular(1),
          ),
        );
      }),
    );
  }
}
