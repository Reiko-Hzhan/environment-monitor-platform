package com.environment.backend.service;

import com.environment.backend.dto.response.EnvironmentDashboardResponse;
import com.environment.backend.entity.EnvironmentData;
import java.util.List;

public interface EnvironmentDataService {
    void saveData(String deviceId, String payload);
    List<EnvironmentData> getRecentByDeviceId(String deviceId, int limit);
    EnvironmentDashboardResponse getDeviceDashboard(String deviceId, Long userId, String range);
}